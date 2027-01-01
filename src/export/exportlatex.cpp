/// \file
/// \brief Serializador a LaTeX (.tex): preámbulo portable, escapado, y el cuerpo con
///        las imágenes traídas junto al .tex para que compile esté donde esté.

#include "blockseparators.h"
#include "codeblock.h"
#include "diagramdoc.h"
#include "diskfile.h"
#include "exporters.h"
#include "exportutil.h"
#include "htmlanchors.h"
#include "latextext.h"
#include "linktargets.h"
#include "literaltext.h"
#include "mathblocks.h"
#include "quotes.h"
#include "rawhtml.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImageReader>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>
#include <QTextTableCell>
#include <QUrl>
#include <algorithm>
#include <climits>
#include <cmath>
#include <iterator>
#include <memory>
#include <numeric>

namespace mdexport {

// --------------------------------------------------------------------------
// LaTeX
// --------------------------------------------------------------------------

namespace {

// Estado para traer las imágenes junto al .tex y así hacer el export
// autocontenido. Con `outDir` vacío (p.ej. en los tests) no se toca nada: las
// imágenes se referencian por su ruta original, como siempre.
struct LatexImages {
    const QTextDocument *doc = nullptr;
    QString outDir;   ///< carpeta del .tex donde escribir las imágenes traídas
    QString stem;     ///< prefijo de nombre de los ficheros (ya saneado, sin puntos)
    int counter = 0;  ///< secuencia para nombres de fichero únicos
    QHash<QString, QByteArray> previous;  ///< las que escribió la exportación anterior, y su huella
    QStringList written;           ///< las de esta, para la siguiente
    QStringList used;              ///< los archivos de imagen del documento, que son del usuario
    std::unique_ptr<QTemporaryDir> staged;  ///< las escritas, hasta que lo esté el .tex
    QStringList pending;           ///< sus nombres
    QHash<QString, ImageData> read;  ///< las que ha habido que leer para saber si están
    LatexIssues *issues = nullptr;
};

// Extensiones que pdflatex (driver pdftex) incluye de forma nativa. Las demás
// (SVG, GIF, BMP, TIFF, WebP…) abortan la compilación con «Unknown graphics
// extension», así que hay que rasterizarlas antes.
const QStringList kPdflatexFormats = {QStringLiteral("pdf"), QStringLiteral("png"),
                                      QStringLiteral("jpg"), QStringLiteral("jpeg")};

bool pdflatexIncludable(const QString &ext)
{
    return kPdflatexFormats.contains(ext);
}

const QString kInclude = QStringLiteral(
    "\\includegraphics[max width=\\linewidth,max height=0.9\\textheight]{%1}");

// Al final del .tex va qué imágenes ha escrito la exportación. Que el .tex cite un archivo no dice de
// quién es: también cita las del usuario que ya están en su sitio.
const QString kWrittenMark = QStringLiteral("% md-editor: ");

QByteArray fingerprint(const QByteArray &bytes)
{
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
}

QHash<QString, QByteArray> writtenBy(const QString &tex)
{
    QHash<QString, QByteArray> files;
    for (QStringView line : QStringView(tex).split(QLatin1Char('\n'))) {
        line = line.trimmed();
        if (!line.startsWith(kWrittenMark))
            continue;
        const QList<QStringView> parts = line.mid(kWrittenMark.size()).split(QLatin1Char(' '));
        if (parts.size() == 2)
            files.insert(parts.at(0).toString(), parts.at(1).toLatin1());
    }
    return files;
}

// ¿Se puede escribir en \p file sin perder nada? Un archivo con ese nombre puede ser del usuario, o
// de otra exportación: solo se sustituye el que puso ahí la anterior de este .tex, si sigue igual.
bool isFree(const LatexImages &images, const QString &file)
{
    const QFileInfo target(images.outDir + QLatin1Char('/') + file);
    if (!target.exists() && !target.isSymLink())
        return true;
    QByteArray there;
    return images.previous.contains(file) && target.isFile() && !target.isSymLink()
           && target.isWritable() && !images.used.contains(target.canonicalFilePath())
           && mdfile::read(target.filePath(), &there)
           && fingerprint(there) == images.previous.value(file);
}

// Prepara el siguiente sidecar (`<stem>-imgN.<ext>`) y devuelve su nombre, o vacío si la escritura
// falla. No llega a su sitio hasta que está escrito el .tex: si algo falla antes, la exportación
// anterior sigue entera.
QString writeSidecar(LatexImages &images, const QString &ext, const QByteArray &bytes)
{
    QString file;
    for (int n = images.counter + 1;; ++n) {
        file = QStringLiteral("%1-img%2.%3").arg(images.stem).arg(n).arg(ext);
        if (isFree(images, file)) {
            images.counter = n;
            break;
        }
        // La misma imagen ya está ahí: es la que usa el documento. La de otra exportación no vale,
        // que puede cambiarla.
        QFile there(images.outDir + QLatin1Char('/') + file);
        if (images.used.contains(QFileInfo(there).canonicalFilePath())
            && there.size() == bytes.size() && there.open(QIODevice::ReadOnly)
            && there.readAll() == bytes) {
            images.counter = n;
            return file;
        }
    }
    if (!images.staged) {
        images.staged = std::make_unique<QTemporaryDir>(images.outDir
                                                        + QStringLiteral("/.md-editor-XXXXXX"));
    }
    if (!images.staged->isValid()
        || !mdfile::write(images.staged->filePath(file), bytes)) {
        --images.counter;
        return QString();
    }
    images.pending << file;
    images.written << file + QLatin1Char(' ') + QString::fromLatin1(fingerprint(bytes));
    return file;
}

// Lleva a su sitio las imágenes preparadas.
void placeSidecars(LatexImages &images)
{
    for (const QString &file : std::as_const(images.pending)) {
        const QString target = images.outDir + QLatin1Char('/') + file;
        QFile::remove(target);
        if (!QFile::rename(images.staged->filePath(file), target))
            ++images.issues->missingImages;
    }
    images.pending.clear();
    images.staged.reset();
}

// Para el nombre de un archivo: no dice nada de la escritura del documento, y no puede partirse.
QString escapedPath(const QString &path)
{
    return latex::escape(path, latex::Place::Prose, latex::Scripts(), nullptr,
                         2 * int(path.size()));
}

QString imagePlaceholder(const QString &name, const QString &alt)
{
    // Marcador visible e inocuo (nunca un `%`, que comentaría el resto de la línea
    // del párrafo) para cuando la imagen no se puede traer.
    return alt.isEmpty() ? QStringLiteral("\\texttt{[imagen: %1]}")
                               .arg(latex::escape(QFileInfo(name).fileName(), latex::Place::Code,
                                                  latex::Scripts(), nullptr))
                         : QStringLiteral("\\texttt{[%1]}").arg(alt);
}

// LaTeX para una imagen, dejando el export AUTOCONTENIDO: toda imagen se copia o
// convierte a un fichero junto al .tex y se referencia por ese nombre, de modo que
// el .tex compila esté donde esté. Las de formato incluible (pdf/png/jpg) se copian
// byte a byte (conservan formato y calidad); las que pdflatex no soporta (SVG, GIF,
// BMP…) —o una incluible que no se pueda leer del disco, p.ej. remota— se
// rasterizan a PNG vía `doc->resource()` (que resuelve la ruta relativa por baseUrl
// y rasteriza el SVG con el mismo plugin que ya lo muestra en el editor). La ruta
// del sidecar se escapa (`%`, `#`, `{`, `}`, `\` romperían el .tex). Sin carpeta de
// salida (tests) se mantiene la conducta previa: referencia directa de las
// incluibles, marcador para el resto.
QString imageLatex(const QString &name, const QString &alt, LatexImages &images)
{
    if (name.isEmpty())
        return QString();
    const QString ext = QFileInfo(name).suffix().toLower();

    if (images.outDir.isEmpty() || !images.doc)
        return pdflatexIncludable(ext) ? kInclude.arg(escapedPath(name))
                                       : imagePlaceholder(name, alt);

    // Los formatos que pdflatex incluye nativos viajan con sus bytes; el resto
    // (SVG, GIF, BMP…) se rasteriza a PNG. De eso se encarga imageData.
    const ImageData image = images.read.contains(name)
                                ? images.read.value(name)
                                : imageData(name, images.doc, kPdflatexFormats);
    if (!image.isNull()) {
        const QString file = writeSidecar(images, image.extension, image.bytes);
        if (!file.isEmpty())
            return kInclude.arg(escapedPath(file));
    }
    ++images.issues->missingImages;
    return imagePlaceholder(name, alt);
}

// ¿Se verá el texto de esta imagen, porque no se puede traer?
bool showsPlaceholder(const QString &name, LatexImages &images)
{
    if (images.outDir.isEmpty() || !images.doc)
        return !pdflatexIncludable(QFileInfo(name).suffix().toLower());
    if (!images.read.contains(name))  // convertirla cuesta: se guarda para cuando toque escribirla
        images.read.insert(name, imageData(name, images.doc, kPdflatexFormats));
    return images.read.value(name).isNull();
}

// Lo que ocupa a lo ancho una imagen, en letras y sin pasar de \p line. LaTeX pone un píxel por
// punto si la imagen no dice otra cosa.
double imageWidth(const QString &name, const LatexImages &images, double line)
{
    constexpr double kLetter = 5.2;  // puntos
    const QString file = localFileFor(name, images.doc->baseUrl());
    const QSize size = file.isEmpty() ? QSize() : QImageReader(file).size();
    return size.isValid() ? qMin(line, size.width() / kLetter) : line;
}

// Los archivos de imagen que usa el documento.
QStringList imageFilesOf(const QTextDocument *doc)
{
    QStringList files;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat format = it.fragment().charFormat();
            if (!format.isImageFormat())
                continue;
            const QString file = localFileFor(format.toImageFormat().name(), doc->baseUrl());
            if (!file.isEmpty())
                files << QFileInfo(file).canonicalFilePath();
        }
    }
    return files;
}

// Lo que se va a escribir del documento, para saber qué letras lleva. No es lo que se ve: de una
// fórmula se escribe su TeX (en pantalla, `\hat{x}` es una x con una tilde suelta, que parecía otra
// escritura), y de una imagen que falta, su descripción.
QString writtenText(LatexImages &images)
{
    QString out;
    for (QTextBlock block = images.doc->begin(); block.isValid(); block = block.next()) {
        QTextCharFormat lastMath;
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat format = it.fragment().charFormat();
            if (format.boolProperty(mdmath::IsMathProperty)) {
                if (!mdmath::sameFormula(lastMath, format))
                    out += latex::formula(format.stringProperty(mdmath::MathTexProperty), {}, nullptr);
                lastMath = format;
                continue;
            }
            lastMath = {};
            if (!format.isImageFormat()) {
                out += it.fragment().text();
                continue;
            }
            const QString name = format.toImageFormat().name();
            QString shown = format.stringProperty(QTextFormat::ImageAltText);
            if (shown.isEmpty())
                shown = QFileInfo(name).fileName();
            // Leer la imagen cuesta: solo si importa.
            if (latex::scriptsIn(shown).any() && showsPlaceholder(name, images))
                out += shown;
        }
        out += QLatin1Char('\n');
    }
    return out;
}

// Los sitios del documento a los que lleva algún enlace a `#x`, con su etiqueta.
struct Targets {
    QHash<QString, QString> labels;  ///< del fragmento a la etiqueta
    QHash<int, QString> blocks;      ///< de la posición de un bloque a la etiqueta que lleva
};

Targets linkTargets(const QTextDocument *doc)
{
    QStringList fragments;
    QSet<QString> seen;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QString href = it.fragment().charFormat().anchorHref();
            if (!href.startsWith(QLatin1Char('#')) || seen.contains(href))
                continue;
            seen << href;
            fragments << href.mid(1);
        }
    }
    const QHash<QString, int> positions = mdanchor::findTargets(doc, fragments);

    Targets targets;
    QSet<QString> used;
    for (const QString &fragment : std::as_const(fragments)) {
        const int position = positions.value(fragment, -1);
        QString &label = targets.labels[QLatin1Char('#') + fragment];
        if (position < 0)
            continue;
        const int start = doc->findBlock(position).position();
        QString &ofBlock = targets.blocks[start];
        if (ofBlock.isEmpty()) {
            // Solo ASCII: una etiqueta con tildes no la admiten todos los motores.
            static const QRegularExpression oddRe(QStringLiteral("[^A-Za-z0-9-]+"));
            QString name = QUrl::fromPercentEncoding(fragment.toUtf8())
                               .normalized(QString::NormalizationForm_D)
                               .remove(oddRe);
            if (name.isEmpty() || used.contains(name))
                name += QStringLiteral("-%1").arg(start);
            used << name;
            ofBlock = name;
        }
        label = ofBlock;
    }
    return targets;
}

// Lo que necesita todo el que escribe una parte del documento.
struct Context {
    LatexImages images;
    latex::Scripts scripts;
    Targets targets;
    LatexIssues *issues = nullptr;

    QString escape(const QString &text, latex::Place place, int longWord = latex::kLongWord,
                   const latex::Neighbours &around = {}) const
    {
        return latex::escape(text, place, scripts, issues, longWord, around);
    }
};

// Lo que hay pegado en su párrafo al trozo de \p text que va de \p start a \p end.
latex::Neighbours neighboursOf(const QString &text, qsizetype start, qsizetype end)
{
    const auto inWord = [&text](qsizetype i) {
        return i >= 0 && i < text.size() && !text.at(i).isSpace()
               && text.at(i) != QChar::ObjectReplacementCharacter;
    };
    constexpr int kEnough = 1000;  // más lejos ya da igual, y se mira en cada trozo
    latex::Neighbours around;
    while (around.before < kEnough && inWord(start - 1 - around.before))
        ++around.before;
    while (around.after < kEnough && inWord(end + around.after))
        ++around.after;
    if (around.before > 0)
        around.previous = text.at(start - 1).unicode();
    return around;
}

// En qué sentido se lee cada carácter del párrafo. Vacío si es todo de izquierda a derecha.
QList<int> directionsOf(const QTextBlock &block, const Context &context, bool displayed)
{
    if (!context.scripts.rightToLeft)
        return {};
    QString text = block.text();
    const bool rightToLeft = text.isRightToLeft();
    QList<std::pair<qsizetype, qsizetype>> apart;  // las fórmulas en su propia línea
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat format = fragment.charFormat();
        const qsizetype start = fragment.position() - block.position();
        const bool math = format.boolProperty(mdmath::IsMathProperty);
        // Una fórmula se lee entera de izquierda a derecha, y el código que no trae letras de esas,
        // también: `f(x)` con sus paréntesis.
        if (math || (format.fontFixedPitch() && !latex::scriptsIn(fragment.text()).rightToLeft))
            text.replace(start, fragment.length(), QString(fragment.length(), QLatin1Char('a')));
        if (math && displayed && format.boolProperty(mdmath::MathBlockProperty))
            apart.emplace_back(start, start + fragment.length());
    }
    QList<int> levels = latex::directionLevels(text, rightToLeft);
    for (const auto &[from, to] : std::as_const(apart))
        std::fill(levels.begin() + from, levels.begin() + to, 0);
    return levels;
}

// Texto en línea de un bloque, con el formato de carácter convertido a comandos LaTeX. `ignoreBold`
// evita el \textbf en los encabezados, que en LaTeX ya van en negrita. `longWord` es a partir de
// cuántas letras puede partirse una palabra: en una columna estrecha son menos. `displayed`, si cabe
// una fórmula en su propia línea.
QString inlineLatex(const QTextBlock &block, Context &context, bool ignoreBold = false,
                    int longWord = latex::kLongWord, bool displayed = true)
{
    QString out;
    QTextCharFormat lastMath;  // sigue el grupo de fórmula abierto (evita repetir)
    QTextCharFormat link;  // el enlace abierto: es uno aunque dentro cambie el formato
    bool open = false;
    const auto openLink = [&](const QTextCharFormat &format) {
        const QTextCharFormat target = mdlink::linkOnly(format);
        if (target == link)
            return;
        if (open)
            out += QLatin1Char('}');
        link = target;
        const QString href = link.anchorHref();
        open = !href.isEmpty();
        if (!open)
            return;
        if (href.startsWith(QLatin1Char('#'))) {
            // A otro sitio del documento; si no existe, no hay enlace que poner.
            const QString label = context.targets.labels.value(href);
            open = !label.isEmpty();
            if (open)
                out += QStringLiteral("\\hyperref[%1]{").arg(label);
            return;
        }
        // Va por latex::url: un `%` crudo rompería el .tex, un `}{\...}` inyectaría comandos, y
        // `\textasciitilde{}` metería llaves dentro de la propia URL.
        out += QStringLiteral("\\href{%1}{").arg(latex::url(href));
    };
    // Lo que cambia de sentido va por fuera de los enlaces y de los formatos: una frase en inglés con
    // una palabra en negrita es un solo tramo, y por trozos saldría con las palabras al revés.
    const QString blockText = block.text();
    const QList<int> levels = directionsOf(block, context, displayed);
    latex::DirectionGroups directions(out);
    const auto turnTo = [&](int level) {
        if (!directions.changesAt(level))
            return;
        openLink(QTextCharFormat());
        directions.moveTo(level);
    };
    for (auto it = block.begin(); it != block.end(); ++it) {
        const QTextFragment frag = it.fragment();
        if (!frag.isValid())
            continue;
        const QTextCharFormat cf = frag.charFormat();
        const qsizetype start = frag.position() - block.position();
        const qsizetype end = start + frag.length();
        // Fórmula: es una secuencia de fragmentos seguidos (los runs de super/subíndice). Se escribe
        // `$tex$`/`$$tex$$` UNA vez por grupo, a partir de la propiedad.
        if (cf.boolProperty(mdmath::IsMathProperty)) {
            const QString tex = cf.property(mdmath::MathTexProperty).toString();
            if (mdmath::sameFormula(lastMath, cf))
                continue;  // mismo grupo abierto: ya emitido
            turnTo(levels.value(start));
            openLink(cf);
            const bool isBlock = cf.boolProperty(mdmath::MathBlockProperty);
            out += latex::mathMode(latex::formula(tex, context.scripts, context.issues), isBlock,
                                   displayed && !open);
            lastMath = cf;
            continue;
        }
        lastMath = {};
        if (cf.isImageFormat()) {
            turnTo(levels.value(start));
            openLink(cf);
            const QString alt = cf.stringProperty(QTextFormat::ImageAltText);
            // Un fragmento puede ser la misma imagen varias veces seguidas.
            for (int i = 0; i < frag.length(); ++i) {
                const QString image =
                    imageLatex(cf.toImageFormat().name(),
                               latex::directedText(alt, latex::Place::Code, context.scripts,
                                                   nullptr, longWord),
                               context.images);
                // Su descripción, con sus corchetes, es un texto aparte.
                const bool turned =
                    levels.value(start) == 1 && image.startsWith(QLatin1String("\\texttt"));
                out += turned ? QStringLiteral("\\textLR{%1}").arg(image) : image;
            }
            continue;
        }
        if (cf.objectType() == mdanchor::AnchorObjectType)
            continue;
        const bool code = cf.fontFixedPitch();
        for (qsizetype from = start; from < end;) {
            const qsizetype to = levels.isEmpty() ? end : latex::directionEnd(levels, from, end);
            const int level = levels.value(from);
            const QString piece = levels.isEmpty()
                                      ? frag.text()
                                      : latex::directionPiece(blockText, levels, from, to);
            QString t = context.escape(piece, code ? latex::Place::Code : latex::Place::Prose, longWord,
                                       neighboursOf(blockText, from, to));
            from = to;
            if (t.isEmpty())
                continue;
            // Super/subíndice que NO viene de una fórmula: los de `x^2^`/`H~2~O` (mdsupsub) y los de las
            // referencias de nota al pie.
            const QTextCharFormat::VerticalAlignment va = cf.verticalAlignment();
            if (va == QTextCharFormat::AlignSuperScript)
                t = QStringLiteral("\\textsuperscript{%1}").arg(t);
            else if (va == QTextCharFormat::AlignSubScript)
                t = QStringLiteral("\\textsubscript{%1}").arg(t);
            if (code)
                t = QStringLiteral("\\texttt{%1}").arg(t);
            if (cf.fontStrikeOut())
                t = QStringLiteral("\\sout{%1}").arg(t);
            if (cf.fontUnderline() && !cf.isAnchor())
                t = QStringLiteral("\\uline{%1}").arg(t);
            if (cf.fontItalic())
                t = QStringLiteral("\\textit{%1}").arg(t);
            if (!ignoreBold && cf.fontWeight() >= QFont::Bold)
                t = QStringLiteral("\\textbf{%1}").arg(t);
            turnTo(level);
            openLink(cf);
            out += t;
        }
    }
    turnTo(0);
    if (open)
        out += QLatin1Char('}');
    // Un salto que es lo primero de su párrafo no tiene línea que terminar, y es un error.
    static const QRegularExpression breakRe(QStringLiteral("^\\s*\\\\newline\\b"));
    if (out.contains(breakRe))
        out.prepend(QStringLiteral("\\leavevmode "));
    return out;
}

// La etiqueta de un bloque al que lleva algún enlace. Un encabezado numerado ya es un sitio al que
// saltar; lo demás no.
QString blockLabel(const QTextBlock &block, const Context &context, bool numbered = false)
{
    const QString label = context.targets.blocks.value(block.position());
    if (label.isEmpty())
        return QString();
    return (numbered ? QString() : QStringLiteral("\\phantomsection"))
           + QStringLiteral("\\label{%1}").arg(label);
}

// Las columnas de una tabla. LaTeX no parte las celdas de una columna corriente, y lo que no cabía
// en la página se perdía por la derecha: si no cabe, cada columna lleva su ancho.
constexpr const char *kTableFonts[] = {"", "\\footnotesize\n",
                                       "\\scriptsize\\setlength{\\tabcolsep}{2pt}\n",
                                       "\\tiny\\setlength{\\tabcolsep}{2pt}\n",
                                       "\\tiny\\setlength{\\tabcolsep}{1pt}\n"};

struct Columns {
    QList<QChar> alignment;    // l, c o r
    QList<double> widths;      // parte de la línea que ocupa cada una; vacío, lo que pida el texto
    QList<int> longWord;       // a partir de cuántas letras se parte una palabra
    int size = 0;              // cuál de kTableFonts: con muchas columnas, letra más pequeña
    bool landscape = false;    // en una página apaisada: de pie habría que partir palabras

    QString width(int from, int count) const
    {
        const double part = std::accumulate(widths.begin() + from, widths.begin() + from + count, 0.0);
        return QStringLiteral("\\dimexpr %1\\linewidth-2\\tabcolsep\\relax").arg(part, 0, 'f', 3);
    }

    QString spec() const
    {
        QString out;
        for (qsizetype c = 0; c < alignment.size(); ++c) {
            if (widths.isEmpty()) {
                out += alignment.at(c);
                continue;
            }
            const QString side = alignment.at(c) == QLatin1Char('c') ? QStringLiteral("\\centering")
                                 : alignment.at(c) == QLatin1Char('r')
                                     ? QStringLiteral("\\raggedleft")
                                     : QStringLiteral("\\raggedright");
            out += QStringLiteral(">{%1\\arraybackslash}p{%2}").arg(side, width(int(c), 1));
        }
        return out;
    }
};

// Lo que ocupa una letra, en letras corrientes de este documento.
double letterWidth(uint cp, const QTextCharFormat &format)
{
    const bool wide = cp == u'm' || cp == u'w' || cp == u'M' || cp == u'W';
    const bool thin = cp == u'i' || cp == u'j' || cp == u'l';
    double width = isCjkScriptChar(cp) || isCjkCompanionChar(cp) ? 2.0
                   : format.fontFixedPitch() || QChar::isDigit(cp) ? 1.1
                   : thin                                        ? 0.7
                   : QChar::isUpper(cp)                          ? (wide ? 1.9 : 1.5)
                                                                 : (wide ? 1.6 : 1.05);
    if (format.fontWeight() >= QFont::Bold && !format.fontFixedPitch())
        width *= 1.15;
    return width;
}

// Lo que pide el contenido de una celda.
struct CellSize {
    double text = 0;       // todo seguido
    double word = 0;       // su palabra más ancha
    int wordLetters = 0;   // las letras de esa palabra
    double image = 0;      // la imagen más ancha
    bool lineBreaks = false;
};

CellSize sizeOf(const QTextTableCell &cell, const LatexImages &images, double line)
{
    CellSize size;
    for (auto block = cell.begin(); !block.atEnd(); ++block) {
        double word = 0;
        int letters = 0;
        const auto endWord = [&] {
            if (word > size.word) {
                size.word = word;
                size.wordLetters = letters;
            }
            word = 0;
            letters = 0;
        };
        const QTextBlock b = block.currentBlock();
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat format = fragment.charFormat();
            if (format.isImageFormat()) {
                endWord();
                const double width = imageWidth(format.toImageFormat().name(), images, line);
                size.image = qMax(size.image, width);
                size.text += width * fragment.length();
                continue;
            }
            const QString text = format.objectType() == mdmath::MathObjectType
                                     ? mdmath::texToUnicode(
                                         format.stringProperty(mdmath::MathTexProperty))
                                     : fragment.text();
            for (const uint cp : text.toUcs4()) {
                const double width = letterWidth(cp, format);
                size.text += width;
                size.lineBreaks = size.lineBreaks || cp == QChar::LineSeparator;
                if (QChar::isSpace(cp) || isCjkScriptChar(cp) || isCjkCompanionChar(cp)) {
                    endWord();
                    continue;
                }
                word += width;
                ++letters;
            }
        }
        endWord();
    }
    return size;
}

// Lo que pide una columna, en letras.
struct ColumnNeeds {
    QChar alignment;
    double natural = 1;  // su texto más largo, todo seguido
    double image = 0;
    double word = 1;     // su palabra más ancha, y las letras que tiene
    int letters = 1;

    // Lo menos que puede medir, si se pueden partir las palabras de más de `longest`.
    double least(double longest) const { return std::max({1.0, image, qMin(word, longest)}); }
};

QList<ColumnNeeds> needsOf(const QTextTable *table, const LatexImages &images, double line,
                           bool *lineBreaks)
{
    constexpr double kImage = 8;  // por debajo de esto, una imagen no se ve
    QList<ColumnNeeds> needs(table->columns());
    const int bodyRow = table->rows() > 1 ? 1 : 0;
    for (int c = 0; c < table->columns(); ++c) {
        ColumnNeeds &column = needs[c];
        const Qt::Alignment a =
            table->cellAt(bodyRow, c).firstCursorPosition().blockFormat().alignment();
        column.alignment = QLatin1Char(a & Qt::AlignHCenter ? 'c' : a & Qt::AlignRight ? 'r' : 'l');
        for (int r = 0; r < table->rows(); ++r) {
            const QTextTableCell cell = table->cellAt(r, c);
            if (cell.column() != c || cell.row() != r)
                continue;
            const CellSize size = sizeOf(cell, images, line);
            *lineBreaks = *lineBreaks || size.lineBreaks;
            column.natural = qMax(column.natural, size.text / cell.columnSpan());
            if (cell.columnSpan() > 1)
                continue;
            if (size.word > column.word) {
                column.word = size.word;
                column.letters = size.wordLetters;
            }
            column.image = qMax(column.image, qMin(size.image, kImage));
        }
    }
    return needs;
}

// Lo que cabe en una línea de este documento (11 puntos), en letras, y lo que se va en separar
// cada columna de la siguiente. Donde no caben las palabras, letra más pequeña y menos separación.
struct TableSize {
    double line;
    double gap;
};
constexpr TableSize kTableSizes[] = {{66, 2.3}, {82, 2.9}, {90, 1.1}, {108, 1.3}, {108, 0.7}};
static_assert(std::size(kTableSizes) == std::size(kTableFonts));
constexpr double kLongestWhole = 30;  // la palabra más larga que no se parte al repartir una tabla
constexpr double kNestedPart = 0.85;  // la sangría de la lista o de la cita

int firstSizeFor(qsizetype columns)
{
    constexpr int kManyColumns = 6;
    return columns > kManyColumns ? 1 : 0;
}

// Con `partSize`, es una de una tabla repartida: de pie, ninguna palabra se parte si cabe y la letra es la de
// las demás. Si no, `*tooWide` dice si ni en una página apaisada caben las palabras.
Columns columnsOf(const QList<ColumnNeeds> &needs, bool lineBreaks, bool nested, bool *tooWide, int partSize = -1)
{
    const auto &sizes = kTableSizes;
    const bool whole = partSize >= 0;
    constexpr double kLongestWord = 16;  // las de más de esto pueden partirse
    constexpr double kLandscape = 1.5;   // cuánto más larga es la línea de una página apaisada
    double part = nested ? kNestedPart : 1;

    Columns columns;
    const int count = int(needs.size());
    QList<double> natural;
    QList<double> least;
    QList<double> word;
    QList<int> letters;
    for (const ColumnNeeds &column : needs) {
        columns.alignment << column.alignment;
        natural << column.natural;
        word << column.word;
        letters << column.letters;
        least << column.least(whole ? kLongestWhole : kLongestWord);
    }
    columns.size = whole ? partSize : 0;
    const TableSize &first = sizes[columns.size];
    const double total = std::accumulate(natural.begin(), natural.end(), first.gap * count);
    if (total <= first.line * part && !lineBreaks)
        return columns;

    const double leastTotal = std::accumulate(least.begin(), least.end(), 0.0);
    if (!whole)
        columns.size = firstSizeFor(count);
    const auto fits = [&](int size) {
        return leastTotal <= sizes[size].line * part - sizes[size].gap * count;
    };
    const int firstSize = columns.size;
    while (columns.size < int(std::size(sizes)) && !fits(columns.size))
        ++columns.size;
    if (columns.size == int(std::size(sizes)) && !whole) {
        columns.landscape = true;
        part = kLandscape;
        for (columns.size = firstSize; columns.size < int(std::size(sizes)) && !fits(columns.size);)
            ++columns.size;
    }
    if (columns.size == int(std::size(sizes))) {  // de ninguna manera
        if (tooWide)
            *tooWide = true;
        // Si falta poco se parten solo las más largas; si no, mejor bien separadas.
        const TableSize &last = sizes[columns.size - 1];
        columns.size -= leastTotal <= 1.15 * (last.line * part - last.gap * count) ? 1 : 2;
    }
    const double gap = sizes[columns.size].gap;
    const double room = qMax(double(count), sizes[columns.size].line * part - gap * count);

    // Las columnas cortas se quedan con lo que piden, y las demás se reparten el resto. A la que
    // tiene mucho más texto le toca más, pero no en proporción: dejaría a las otras sin sitio. Ni
    // aun así sale una más estrecha que su palabra más ancha, si caben todas.
    QList<double> given(count, 0);
    if (leastTotal >= room) {
        // Las de palabras cortas las tienen enteras; las que se parten son las largas.
        double left = room;
        int open = count;
        for (bool settled = true; settled;) {
            settled = false;
            const double share = left / open;
            for (int c = 0; c < count; ++c) {
                if (given.at(c) > 0 || least.at(c) > share)
                    continue;
                given[c] = least.at(c);
                left -= given.at(c);
                --open;
                settled = true;
            }
            settled = settled && open > 0;
        }
        for (int c = 0; c < count; ++c)
            given[c] = given.at(c) > 0 ? given.at(c) : left / open;
    } else {
        double left = room;
        const auto settle = [&](auto wanted) {
            double weight = 0;
            int open = 0;
            for (int c = 0; c < count; ++c) {
                weight += given.at(c) > 0 ? 0 : std::sqrt(natural.at(c));
                open += given.at(c) > 0 ? 0 : 1;
            }
            bool settled = false;
            const double before = left;
            for (int c = 0; c < count; ++c) {
                const double width = given.at(c) > 0 ? 0 : wanted(c, before, open, weight);
                if (width <= 0)
                    continue;
                given[c] = width;
                left -= width;
                settled = true;
            }
            return settled;
        };
        // Lo que se reservan las demás no se puede dar.
        const auto reserved = [&](int except) {
            double sum = 0;
            for (int c = 0; c < count; ++c)
                sum += c == except || given.at(c) > 0 ? 0 : least.at(c);
            return sum;
        };
        while (settle([&](int c, double rest, int open, double) {
            return natural.at(c) <= rest / open && natural.at(c) <= left - reserved(c) ? natural.at(c)
                                                                                      : 0.0;
        })) { }
        while (settle([&](int c, double rest, int, double weight) {
            return rest * std::sqrt(natural.at(c)) / weight < least.at(c) ? least.at(c) : 0.0;
        })) { }
        settle([&](int c, double rest, int, double weight) {
            return rest * std::sqrt(natural.at(c)) / weight;
        });
    }
    const double sum = std::accumulate(given.begin(), given.end(), gap * count);
    for (int c = 0; c < count; ++c) {
        columns.widths << (given.at(c) + gap) / sum;
        const double here = given.at(c) * letters.at(c) / word.at(c);  // letras como las suyas
        columns.longWord << (here >= letters.at(c) - 0.01
                                 ? qMax(letters.at(c), latex::kLongWord)
                                 : qBound(1, int(here * 0.95), latex::kLongWord));
    }
    return columns;
}

// Cómo se reparten las columnas de una tabla que no cabe en varias tablas seguidas, todas con la primera,
// que dice de qué es cada fila. Una sola, si no se puede: el texto de una celda combinada no se reparte.
QList<QList<int>> partsOf(const QTextTable *table, const QList<ColumnNeeds> &needs, bool nested)
{
    const int count = int(needs.size());
    QList<bool> joined(count, false);  // ¿va con la de antes?
    for (int r = 0; r < table->rows(); ++r)
        for (int c = 1; c < count; ++c)
            joined[c] = joined.at(c) || table->cellAt(r, c).column() != c;
    const TableSize size = kTableSizes[firstSizeFor(count)];
    const double line = size.line * (nested ? kNestedPart : 1);
    const auto room = [&](int c) { return needs.at(c).least(kLongestWhole) + size.gap; };

    QList<QList<int>> parts{{0}};
    double used = room(0);
    for (int c = 1; c < count;) {
        QList<int> together{c};
        double width = room(c);
        for (++c; c < count && joined.at(c); ++c) {
            together << c;
            width += room(c);
        }
        if (joined.at(together.first()))  // con la primera
            return {};
        if (used + width > line && parts.last().size() > 1) {
            parts << QList<int>{0};
            used = room(0);
        }
        parts.last() << together;
        used += width;
    }
    return parts;
}

// ¿Es la primera fila una cabecera? Qt solo lo apunta en las páginas web; en las de Markdown lo que
// deja es la negrita.
bool hasHeader(const QTextTable *table)
{
    if (table->rows() < 2)
        return false;
    if (table->format().headerRowCount() > 0)
        return true;
    bool any = false;
    for (int c = 0; c < table->columns(); ++c) {
        const QTextBlock block = table->cellAt(0, c).firstCursorPosition().block();
        if (block.text().trimmed().isEmpty())
            continue;
        if (block.begin().fragment().charFormat().fontWeight() < QFont::Bold)
            return false;
        any = true;
    }
    return any;
}

// El contenido de las celdas ya escrito, una sola vez: con él se escriben también sus imágenes. La
// etiqueta de cada una va aparte, porque en la columna que se repite solo puede estar en una tabla.
struct CellText {
    QString label;
    QString text;
};

// Una `longtable` y no una `tabular`, que no se parte entre páginas: lo que no cabía en la primera
// se perdía por abajo. `which` son las columnas de la tabla que lleva esta parte.
QString longtable(const QTextTable *table, const Columns &columns, const QList<int> &which,
                  const QHash<QPair<int, int>, CellText> &texts, bool nested)
{
    QString out;
    if (columns.landscape)
        out += QStringLiteral("\\begin{landscape}\n");
    // La letra y el margen son solo de esta.
    const bool group = columns.size > 0 || nested || which.size() < table->columns();
    if (group)
        out += QLatin1Char('{') + QLatin1String(kTableFonts[columns.size]);
    if (nested && !columns.landscape)  // longtable va al margen de la página, no al de la lista o la cita
        out += QStringLiteral("\\setlength{\\LTleft}{\\csname @totalleftmargin\\endcsname}\n");
    else if (which.size() < table->columns())  // una tabla repartida, toda con el mismo margen
        out += QStringLiteral("\\setlength{\\LTleft}{0pt}\n");
    out += QStringLiteral("\\begin{longtable}{%1}\n\\hline\n").arg(columns.spec());
    for (int r = 0; r < table->rows(); ++r) {
        QStringList cells;
        for (int i = 0; i < which.size(); ++i) {
            const int c = which.at(i);
            const QTextTableCell cell = table->cellAt(r, c);
            // Celda combinada (solo en páginas web): su texto va una vez, donde empieza.
            if (cell.column() != c)
                continue;
            const CellText content = texts.value({r, c});
            const QString text = c > 0 || which.value(1) <= 1 ? content.label + content.text : content.text;
            const int span = cell.columnSpan();
            const QString spec = columns.widths.isEmpty()
                                     ? QStringLiteral("l")
                                     : QStringLiteral("p{%1}").arg(columns.width(i, span));
            cells << (span > 1 ? QStringLiteral("\\multicolumn{%1}{%2}{%3}")
                                     .arg(QString::number(span), spec, text)
                               : text);
        }
        out += cells.join(QStringLiteral(" & ")) + QStringLiteral(" \\\\\n\\hline\n");
        // La cabecera se repite en cada página.
        if (r == 0 && hasHeader(table))
            out += QStringLiteral("\\endhead\n");
    }
    out += QStringLiteral("\\end{longtable}\n");
    if (group)
        out += QStringLiteral("}\n");
    if (columns.landscape)
        out += QStringLiteral("\\end{landscape}\n");
    return out;
}

QString tableLatex(QTextTable *table, Context &context, bool nested)
{
    bool lineBreaks = false;
    const QList<ColumnNeeds> needs = needsOf(table, context.images, kTableSizes[0].line, &lineBreaks);
    bool tooWide = false;
    QList<int> all(needs.size());
    std::iota(all.begin(), all.end(), 0);
    QList<QList<int>> parts{all};
    QList<Columns> columns{columnsOf(needs, lineBreaks, nested, &tooWide)};
    if (tooWide) {
        if (const QList<QList<int>> split = partsOf(table, needs, nested); split.size() > 1) {
            parts = split;
            columns.clear();
            for (const QList<int> &part : parts) {
                QList<ColumnNeeds> own;
                for (const int c : part)
                    own << needs.at(c);
                columns << columnsOf(own, lineBreaks, nested, nullptr, firstSizeFor(needs.size()));
            }
        }
    }

    QHash<QPair<int, int>, CellText> texts;
    for (int r = 0; r < table->rows(); ++r)
        for (int c = 0; c < table->columns(); ++c) {
            const QTextTableCell cell = table->cellAt(r, c);
            if (cell.column() != c || cell.row() != r)
                continue;
            int longWord = INT_MAX;  // en la parte en la que le toque más estrecha
            for (qsizetype p = 0; p < parts.size(); ++p)
                if (const qsizetype i = parts.at(p).indexOf(c); i >= 0)
                    longWord = qMin(longWord, columns.at(p).longWord.value(i, latex::kLongWord));
            CellText content;
            QStringList pieces;
            for (auto fit = cell.begin(); !fit.atEnd(); ++fit) {
                const QTextBlock b = fit.currentBlock();
                if (!b.isValid())
                    continue;
                content.label += blockLabel(b, context);
                const QString piece = inlineLatex(b, context, false, longWord, /*displayed=*/false);
                if (!piece.isEmpty())
                    pieces << piece;
            }
            // Los párrafos de una celda se separan con un espacio.
            content.text = pieces.join(QLatin1Char(' '));
            texts.insert({r, c}, content);
        }

    QString out;
    for (qsizetype p = 0; p < parts.size(); ++p)
        out += longtable(table, columns.at(p), parts.at(p), texts, nested);
    return out;
}

// Las citas y las listas abiertas, de fuera adentro.
class Containers
{
public:
    explicit Containers(QString &body)
        : m_body(body)
    {
    }

    bool isEmpty() const { return m_open.isEmpty(); }

    void closeAll()
    {
        while (!m_open.isEmpty())
            close();
    }

    /// Una cita que empieza donde acaba otra no es la misma.
    void closeQuotes()
    {
        while (quotes() > 0)
            close();
    }

    /// Deja abierto lo que contiene a un bloque que no es un elemento de lista. Con \p level mayor
    /// que cero es algo más de un elemento: un párrafo, un bloque de código.
    void enter(int level, int quoteLevel)
    {
        while (innermostLevel() > level)
            close();
        quoteLevel = qMin(quoteLevel, kMaxQuotes);
        while (quotes() > quoteLevel)
            close();
        openQuotes(quoteLevel);
        endItemLine();
    }

    /// Abre lo que contiene al elemento \p block de \p list y empieza el elemento.
    void enterItem(const QTextBlock &block, const QTextList *list, int quoteLevel)
    {
        const int level = qMax(1, list->format().indent());
        quoteLevel = qMin(quoteLevel, kMaxQuotes);
        while (innermostLevel() > level)
            close();
        const bool sameList = std::any_of(m_open.begin(), m_open.end(), [list](const Entry &e) {
            return e.list == list;
        });
        if (sameList) {
            // Lo que hubiera dentro del elemento anterior se acaba.
            while (m_open.last().list != list)
                close();
        } else {
            while (innermostLevel() >= level)
                close();
            while (quotes() > quoteLevel)
                close();
            openQuotes(quoteLevel);
            openList(block, list, level);
        }
        if (m_open.isEmpty() || !m_open.last().list) {  // no cabe otra lista
            m_body += QStringLiteral("$\\bullet$ ");
            return;
        }
        m_body += QStringLiteral("\\item ");
        m_itemLine = true;
        if (quotes() < quoteLevel) {
            m_body += QLatin1Char('\n');
            m_itemLine = false;
            openQuotes(quoteLevel);
        }
    }

private:
    struct Entry {
        const QTextList *list = nullptr;  // nulo, una cita
        int level = 0;
        QString environment;
    };

    // LaTeX no admite más de cuatro listas de un tipo ni más de seis entornos, y un bloque de código
    // cuenta como uno: «Too deeply nested» no es un aviso, es un error. De los niveles de más se
    // pierde la sangría, nunca el contenido.
    static constexpr int kMaxOfAKind = 4;
    static constexpr int kMaxOpen = 5;
    static constexpr int kMaxQuotes = 3;

    int quotes() const
    {
        return int(std::count_if(m_open.begin(), m_open.end(),
                                 [](const Entry &e) { return !e.list; }));
    }

    int innermostLevel() const
    {
        for (auto it = m_open.crbegin(); it != m_open.crend(); ++it) {
            if (it->list)
                return it->level;
        }
        return 0;
    }

    int openOf(const QString &environment) const
    {
        return int(std::count_if(m_open.begin(), m_open.end(), [&](const Entry &e) {
            return e.environment == environment;
        }));
    }

    void close()
    {
        m_itemLine = false;
        m_body += QStringLiteral("\\end{%1}\n").arg(m_open.takeLast().environment);
    }

    // El párrafo que sigue a un elemento necesita una línea en blanco: si no, es el mismo.
    void endItemLine()
    {
        if (m_itemLine)
            m_body += QLatin1Char('\n');
        m_itemLine = false;
    }

    void openQuotes(int quoteLevel)
    {
        while (quotes() < quoteLevel && m_open.size() < kMaxOpen) {
            m_itemLine = false;
            m_body += QStringLiteral("\\begin{quote}\n");
            m_open << Entry{nullptr, 0, QStringLiteral("quote")};
        }
    }

    void openList(const QTextBlock &block, const QTextList *list, int level)
    {
        const bool ordered = isOrderedList(list);
        const QString environment = ordered ? QStringLiteral("enumerate") : QStringLiteral("itemize");
        const int depth = openOf(environment);
        if (m_open.size() >= kMaxOpen || depth >= kMaxOfAKind)
            return;
        m_itemLine = false;
        m_body += QStringLiteral("\\begin{%1}\n").arg(environment);
        m_open << Entry{list, level, environment};
        // `5. cinco` empieza en cinco, y una lista que se ha tenido que cerrar por una tabla sigue
        // por donde iba.
        const int number = list->itemNumber(block) + list->format().start();
        if (!ordered || number == 1)
            return;
        static const char *const counters[] = {"enumi", "enumii", "enumiii", "enumiv"};
        m_body += QStringLiteral("\\setcounter{%1}{%2}\n")
                      .arg(QLatin1String(counters[depth]))
                      .arg(number - 1);
    }

    QString &m_body;
    QList<Entry> m_open;
    bool m_itemLine = false;  // ¿lo último es la línea de un `\item`?
};

QString headingCommand(int level, const QString &text, const QString &label)
{
    static const char *const commands[] = {"section", "subsection", "subsubsection", "paragraph",
                                           "subparagraph"};
    if (level > 5)  // LaTeX no tiene un sexto nivel
        return label + QStringLiteral("\\textbf{%1}\n\n").arg(text);
    // Los niveles que no van en su propia línea escriben su entrada del índice cuando empieza el párrafo
    // siguiente. Si eso es dentro de un `\href`, un `\%` del título va sin la barra, y comenta el resto
    // del .aux: el párrafo se empieza aquí.
    const QString start = level > 3 ? QStringLiteral("\\leavevmode") : QString();
    return QStringLiteral("\\%1{%2}%3%4\n")
        .arg(QLatin1String(commands[level - 1]), text, label, start);
}

} // namespace

// Preámbulo del documento LaTeX: desde \documentclass hasta \begin{document} (con
// \maketitle si hay título). Portable entre motores: pdfLaTeX usa inputenc/T1;
// LuaLaTeX y XeLaTeX usan fontspec (Unicode nativo). Así el .tex compila con
// cualquiera. El cuerpo y el \end{document} los añade toLatex.
static QString latexPreamble(const Language &language, const QString &title,
                             const Context &context, const QString &body)
{
    const QString escapedTitle =
        latex::directedText(title, latex::Place::Prose, context.scripts, context.issues);
    // Lo decide lo que TRAE el documento, no el idioma con el que se exporta: un
    // documento marcado como chino pero escrito en pinyin no necesita nada de esto y
    // se queda con el preámbulo portable. Los rótulos que babel pondría en chino
    // («目录», «表») no llegan a aparecer porque este serializador no emite ni
    // \tableofcontents ni \caption; comprobado compilándolo con los dos motores.
    const bool cjk = context.scripts.cjk;

    QString out;
    if (context.scripts.any()) {
        // Con otras escrituras el .tex ya no es portable entre motores, así que lo primero
        // que se ve al abrirlo es con qué se compila.
        out += QStringLiteral(
            "% Este documento contiene texto en un alfabeto que pdflatex no compone.\n"
            "% Compílalo con:  xelatex documento.tex   (o lualatex)\n");
    }
    out += QStringLiteral("\\documentclass[11pt]{article}\n");
    out += QStringLiteral("\\usepackage{iftex}\n");
    if (context.scripts.any()) {
        // ctex (sobre xeCJK) elige por sí solo una fuente con ideogramas de las
        // instaladas en el sistema, que es lo que hace que el .tex compile tal cual
        // en Windows, macOS y Linux sin que el usuario configure nada. Va ANTES que
        // babel para que los rótulos («Índice», «Cuadro») los siga fijando el idioma
        // del documento, no ctex.
        // En pdfTeX no hay nada que hacer —ninguna combinación de inputenc/fontenc
        // compone ideogramas—, así que se aborta con una línea que explique el motivo
        // en vez de dejar el críptico «Unicode character not set up for use with
        // LaTeX». Sin acentos: es un mensaje del propio TeX.
        out += QStringLiteral(
            "\\ifPDFTeX\n"
            "  \\errmessage{Este documento tiene letras que pdflatex no compone:"
            " compilalo con xelatex o lualatex}\n"
            "\\else\n"
            "  \\usepackage{fontspec}\n");
        if (cjk)
            out += QStringLiteral("  \\usepackage[UTF8]{ctex}\n");
        // La fuente de LaTeX solo tiene letras latinas, y lo que no sabe dibujar no sale, sin más
        // aviso que una línea en el registro.
        if (context.scripts.other) {
            out += QStringLiteral(
                "  \\IfFontExistsTF{FreeSerif}{\\setmainfont{FreeSerif}}{%\n"
                "    \\IfFontExistsTF{DejaVu Serif}{\\setmainfont{DejaVu Serif}}{%\n"
                "      \\IfFontExistsTF{Times New Roman}{\\setmainfont{Times New Roman}}{}}}\n"
                "  \\IfFontExistsTF{FreeMono}{\\setmonofont{FreeMono}}{%\n"
                "    \\IfFontExistsTF{DejaVu Sans Mono}{\\setmonofont{DejaVu Sans Mono}}{%\n"
                "      \\IfFontExistsTF{Courier New}{\\setmonofont{Courier New}}{}}}\n");
        }
        out += QStringLiteral("\\fi\n");
    } else {
        out += QStringLiteral("\\ifPDFTeX\n"
                              "  \\usepackage[utf8]{inputenc}\n"
                              "  \\usepackage[T1]{fontenc}\n"
                              "\\else\n"
                              "  \\usepackage{fontspec}\n"
                              "\\fi\n");
    }
    // Sin los atajos de babel, que se comen signos del texto: en español `"a"` salía `.a"`, y en
    // alemán es una «ä». Los de la puntuación francesa se quedan, que solo ponen espacios.
    out += QStringLiteral("\\PassOptionsToPackage{shorthands=:;!?}{babel}\n");
    out += QStringLiteral("\\usepackage[%1]{babel}\n").arg(language.babel);
    if (language.babel == QLatin1String("spanish"))  // si no, `$3.14$` sale 3,14
        out += QStringLiteral("\\spanishdecimal{.}\n");
    out += QStringLiteral("\\usepackage{amsmath}\n");
    out += QStringLiteral("\\usepackage{amssymb}\n");
    out += QStringLiteral("\\usepackage[normalem]{ulem}\n");
    out += QStringLiteral("\\usepackage{textcomp}\n");
    out += QStringLiteral("\\usepackage{pmboxdraw}\n");  // árboles de directorios
    out += QStringLiteral("\\usepackage{array}\n\\usepackage{longtable}\n");
    if (body.contains(QLatin1String("\\begin{landscape}")))
        out += QStringLiteral("\\usepackage{pdflscape}\n");
    // Bloques de código: parte las líneas que no caben, que se salían de la página.
    out += QStringLiteral("\\usepackage{fvextra}\n"
                          "\\fvset{commandchars=\\\\\\{\\},breaklines,breakanywhere,"
                          "breakanywheresymbolpre={}}\n");
    out += QStringLiteral("\\usepackage{graphicx}\n");
    out += QStringLiteral("\\usepackage[export]{adjustbox}\n");  // max width en imágenes
    out += QStringLiteral("\\usepackage{hyperref}\n");
    if (body.contains(QLatin1String("\\symbol{37}")))  // en los marcadores del PDF salía «37»
        out += QStringLiteral("\\pdfstringdefDisableCommands{\\def\\symbol#1{\\%}}\n");
    if (context.scripts.rightToLeft)
        out += latex::directionCommands();
    if (!escapedTitle.isEmpty())
        out += QStringLiteral("\\title{%1}\n\\author{}\n\\date{}\n").arg(escapedTitle);
    out += QStringLiteral("\\sloppy\n");  // antes una línea floja que una que se sale
    out += QStringLiteral("\\begin{document}\n");
    if (!escapedTitle.isEmpty())  // `\maketitle` sin `\title` deja un título vacío
        out += QStringLiteral("\\maketitle\n");
    return out;
}

// El .tex entero. Las imágenes quedan preparadas en `context.images`, sin llegar a su sitio.
static QString latexOf(const QTextDocument *doc, const Language &language, const QString &title,
                       const QString &outputTexPath, Context &context)
{
    // Los avisos de que falta la herramienta de un diagrama son para quien edita, y lo que se haya
    // escrito con el formato de una fórmula se perdería con ella (ver `inlineLatex`).
    bool prepare = mdmath::hasStrays(doc) || mddiagram::markHiddenPreviews(doc);
    for (QTextBlock block = doc->begin(); block.isValid() && !prepare; block = block.next())
        prepare = mddiagram::isPlaceholder(block);
    std::unique_ptr<QTextDocument> clean;
    if (prepare) {
        clean.reset(doc->clone());
        clean->setBaseUrl(doc->baseUrl());
        mdseparator::restoreFirstItem(doc, clean.get());
        mddiagram::markHiddenPreviews(doc, clean.get());
        mdmath::releaseStrays(clean.get());
        mddiagram::removePlaceholders(clean.get());
        doc = clean.get();
    }

    context.images.issues = context.issues;
    // Contexto de conversión de imágenes: si nos dan la ruta del .tex, las imágenes
    // que pdflatex no soporta (SVG…) se rasterizan a un PNG junto a él. Sin ruta
    // (tests), la conversión queda inactiva y las imágenes se referencian tal cual.
    context.images.doc = doc;
    if (!outputTexPath.isEmpty()) {
        const QFileInfo fi(outputTexPath);
        context.images.outDir = fi.absolutePath();
        // Nombre base saneado (sin puntos ni espacios) para que graphicx no se líe
        // con las extensiones y no haya problemas de rutas con espacios.
        QString stem = fi.baseName();
        stem.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")), QStringLiteral("-"));
        context.images.stem = stem.isEmpty() ? QStringLiteral("figura") : stem;
        context.images.used = imageFilesOf(doc);
        QByteArray previous;
        if (fi.isFile() && mdfile::read(outputTexPath, &previous))
            context.images.previous = writtenBy(QString::fromUtf8(previous));
    }

    // Las escrituras se deciden AQUÍ, antes de serializar nada, y no carácter a carácter: de ello
    // depende si un «，» es texto (documento chino) o el rastro de un pegado, y si una «α» es una
    // letra o un símbolo. El título cuenta aparte: no está en el documento.
    context.scripts = latex::scriptsIn(writtenText(context.images) + QLatin1Char('\n') + title);
    context.issues->needsUnicodeEngine = context.scripts.any();
    context.targets = linkTargets(doc);

    QString body;
    Containers containers(body);
    bool inCode = false;
    const auto closeCode = [&] {
        if (inCode)
            body += QStringLiteral("\\end{Verbatim}\n");
        inCode = false;
    };

    QList<QTextTable *> doneTables;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        const QTextBlockFormat bf = block.blockFormat();
        const int quoteLevel = bf.intProperty(QTextFormat::BlockQuoteLevel);

        // Tablas: se emiten una vez, al ver su primer bloque.
        if (QTextTable *table = QTextCursor(block).currentTable()) {
            if (!doneTables.contains(table)) {
                closeCode();
                doneTables.append(table);
                containers.enter(0, quoteLevel);
                body += tableLatex(table, context, !containers.isEmpty()) + QLatin1Char('\n');
            }
            continue;
        }

        if (mdhtml::isDefinitions(block))
            continue;

        // Una cita pegada a otra es otra cita.
        if (mdquote::splitLevel(block.previous().blockFormat(), bf) >= 0) {
            closeCode();
            containers.closeQuotes();
        }

        // Bloque de código, agrupando sus líneas. Va en `Verbatim` con `commandchars`: verbatim a
        // secas es INTERRUMPIBLE —basta que el código tenga la línea `\end{verbatim}`, como
        // cualquier documento que hable de LaTeX, para que el .tex deje de compilar—. Aquí la barra
        // y las llaves van escapadas, y lo demás es literal.
        if (isCodeLine(block)) {
            if (inCode && mdcodeblock::startsNextFence(block))
                closeCode();
            if (!inCode) {
                containers.enter(bf.indent(), quoteLevel);
                body += QStringLiteral("\\begin{Verbatim}\n");
                inCode = true;
            }
            body += context.escape(block.text().replace(QLatin1Char('\t'), QLatin1String("    ")),
                                   latex::Place::CodeBlock)
                    + QLatin1Char('\n');
            continue;
        }
        closeCode();

        // Regla horizontal.
        if (bf.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth)) {
            containers.enter(bf.indent(), quoteLevel);
            body += QStringLiteral("\\noindent\\rule{\\linewidth}{0.4pt}\n\n");
            continue;
        }

        // Un encabezado se emite sin \textbf (ya lo compone LaTeX en negrita), y eso hay que saberlo
        // ANTES de escapar el bloque: inlineLatex cuenta los símbolos descartados y escribe las
        // imágenes, así que cada bloque pasa una sola vez.
        const QTextList *list = block.textList();
        const bool asHeading = bf.headingLevel() >= 1 && !list && quoteLevel <= 0;
        const QString text = inlineLatex(block, context, /*ignoreBold=*/asHeading,
                                         latex::kLongWord, /*displayed=*/!asHeading);

        // Listas (viñetas, numeradas y tareas).
        if (list) {
            containers.enterItem(block, list, quoteLevel);
            // Tarea: prefijo con casilla (requiere amssymb).
            QString marker;
            if (bf.marker() == QTextBlockFormat::MarkerType::Checked)
                marker = QStringLiteral("$\\boxtimes$ ");
            else if (bf.marker() == QTextBlockFormat::MarkerType::Unchecked)
                marker = QStringLiteral("$\\square$ ");
            const QString content = blockLabel(block, context) + marker + text;
            // Un contenido que empieza por `[` LaTeX se lo come como argumento
            // opcional de `\item`: el clásico `- [1] Knuth` de una bibliografía
            // salía con «1» de viñeta y sin corchetes. Un grupo vacío lo impide.
            const QString guard =
                content.startsWith(QLatin1Char('[')) ? QStringLiteral("{}") : QString();
            body += guard + content + QLatin1Char('\n');
            continue;
        }

        const QString label = blockLabel(block, context, asHeading && bf.headingLevel() <= 5);
        if (text.isEmpty() && label.isEmpty()) {
            // Un párrafo vacío no se escribe, pero lo que viene detrás ya no es de la lista.
            if (bf.indent() == 0 && quoteLevel == 0)
                containers.closeAll();
            continue;
        }
        containers.enter(bf.indent(), quoteLevel);

        // Encabezado, o párrafo con su línea en blanco: sin ella, dos seguidos serían uno.
        if (asHeading)
            body += headingCommand(bf.headingLevel(), text, label);
        else if (context.scripts.rightToLeft && block.text().isRightToLeft())
            body += label + QStringLiteral("{\\raggedleft %1\\par}\n\n").arg(text);
        else
            body += label + text + QStringLiteral("\n\n");
    }
    closeCode();
    containers.closeAll();

    // El preámbulo va el ÚLTIMO a propósito: el título también cuenta incidencias.
    QString tex = latexPreamble(language, title, context, body) + body
                  + QStringLiteral("\\end{document}\n");
    if (!context.images.written.isEmpty())
        tex += QStringLiteral("% Imágenes que ha escrito esta exportación; la siguiente las sustituye.\n");
    for (const QString &file : std::as_const(context.images.written))
        tex += kWrittenMark + file + QLatin1Char('\n');
    return tex;
}

QString toLatex(const QTextDocument *doc, const Language &language, const QString &title,
                const QString &outputTexPath, LatexIssues *issues)
{
    // Un destino siempre válido evita comprobar el puntero en cada carácter; si el
    // llamante no quiere el parte de incidencias, se tira al salir.
    LatexIssues discarded;
    Context context;
    context.issues = issues ? issues : &discarded;
    const QString tex = latexOf(doc, language, title, outputTexPath, context);
    placeSidecars(context.images);
    return tex;
}

bool writeLatex(const QTextDocument *doc, const QString &path, const Language &language,
                const QString &title, QString *error, LatexIssues *issues)
{
    LatexIssues discarded;
    Context context;
    context.issues = issues ? issues : &discarded;
    const QString tex = latexOf(doc, language, title, path, context);
    if (!mdfile::write(path, mdliteral::encode(tex, /*bom=*/false, mdliteral::nativeEol()), error))
        return false;
    placeSidecars(context.images);
    return true;
}

}  // namespace mdexport
