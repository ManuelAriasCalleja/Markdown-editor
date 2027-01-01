/// \file
/// \brief Implementación de la parte pura de la importación con Pandoc.

#include "pandocimport.h"

#include "codespanfix.h"
#include "fencescan.h"
#include "installcmd.h"
#include "literalescapes.h"
#include "markdownrender.h"
#include "mathblocks.h"

#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QXmlStreamReader>
#include <QStandardPaths>
#include <QUrl>

#include <utility>

namespace mdimport {

bool pandocAvailable()
{
    return !QStandardPaths::findExecutable(QStringLiteral("pandoc")).isEmpty();
}

QStringList pandocArguments(const QString &inputPath, const QString &mediaDir, bool sandbox)
{
    // Salida a stdout en Markdown GitHub (el dialecto del editor); el formato de
    // entrada lo deduce Pandoc de la extensión de `inputPath`.
    // `--standalone` es lo que rescata los METADATOS del documento (el título del
    // estilo «Title» de Word, el autor…): sin él, Pandoc los parsea y los tira,
    // porque solo emite el cuerpo. Con él salen como front matter YAML al principio,
    // que es justo lo que el editor ya conserva verbatim (DocumentIo) y de donde la
    // exportación lee `title`/`lang`. Un documento sin metadatos no gana ningún
    // bloque, y uno vacío sigue produciendo una salida vacía.
    QStringList args{QStringLiteral("--to=gfm"), QStringLiteral("--wrap=none"),
                     QStringLiteral("--standalone")};
    if (sandbox)
        args << QStringLiteral("--sandbox");
    if (!mediaDir.isEmpty())
        args << QStringLiteral("--extract-media=") + mediaDir;
    args << inputPath;
    return args;
}

bool lacksSandbox(const QString &pandocErrors)
{
    return pandocErrors.contains(QLatin1String("--sandbox"));
}

QStringList skippedIncludes(const QString &pandocErrors)
{
    static const QRegularExpression re(
        QStringLiteral("^\\[WARNING\\] Could not load include file (.+?)(?: at .* line \\d+ column \\d+)?\\s*$"),
        QRegularExpression::MultilineOption);
    QStringList out;
    for (auto it = re.globalMatch(pandocErrors); it.hasNext();)
        out << it.next().captured(1);
    out.removeDuplicates();
    return out;
}

QString neededFile(const QString &pandocErrors)
{
    static const QRegularExpression re(
        QStringLiteral("^File (.+) not found in resource path\\s*$"), QRegularExpression::MultilineOption);
    return re.match(pandocErrors).captured(1);
}

QStringList graphicsFolders(const QString &latex)
{
    static const QRegularExpression pathRe(
        QStringLiteral("^(?:[^%\\n\\\\]|\\\\.)*?\\\\graphicspath\\s*\\{((?:\\s*\\{[^{}]*\\})+)\\s*\\}"),
        QRegularExpression::MultilineOption);
    static const QRegularExpression folderRe(QStringLiteral("\\{([^{}]*)\\}"));
    QStringList out;
    for (auto it = folderRe.globalMatch(pathRe.match(latex).captured(1)); it.hasNext();)
        out << it.next().captured(1).trimmed();
    return out;
}

QString mediaDirFor(const QString &inputPath)
{
    const QFileInfo info(inputPath);
    if (inputPath.isEmpty())
        return QString();
    // Junto al original y con su nombre: dos importaciones en la misma carpeta no
    // se pisan, y se ve de un vistazo a qué documento pertenecen las imágenes.
    return info.absolutePath() + QLatin1Char('/') + info.completeBaseName()
           + QStringLiteral("-media");
}

QString freeMediaDirFor(const QString &inputPath)
{
    QString wanted = mediaDirFor(inputPath);
    const QFileInfo info(inputPath);
    if (wanted.isEmpty() || !QFileInfo(info.absolutePath()).isWritable())
        wanted = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                 + QStringLiteral("/imported-media/") + info.completeBaseName();
    const auto inUse = [](const QString &path) {
        return QFileInfo::exists(path) && !(QFileInfo(path).isDir() && QDir(path).isEmpty());
    };
    QString dir = wanted;
    for (int n = 2; inUse(dir); ++n)
        dir = wanted + QLatin1Char('-') + QString::number(n);
    return dir;
}

namespace {

/// ¿Es una dirección, y no un archivo de este equipo?
bool isRemote(const QString &destination)
{
    static const QRegularExpression urlRe(QStringLiteral("^(?:[A-Za-z][A-Za-z0-9+.-]+:|//|\\\\\\\\)"));
    return urlRe.match(destination).hasMatch();
}

/// El nombre de archivo que hay en `path`. Un `%` suelto es eso, un `%`.
QString decodedPath(QString path)
{
    static const QRegularExpression loose(QStringLiteral("%(?![0-9A-Fa-f]{2})"));
    return QUrl::fromPercentEncoding(path.replace(loose, QStringLiteral("%25")).toUtf8());
}

/// El archivo al que lleva `destination`, sin el `?…` ni el `#…` que lo sigan.
QString fileOf(const QString &destination)
{
    static const QRegularExpression rest(QStringLiteral("[?#]"));
    return decodedPath(destination.left(destination.indexOf(rest)));
}

/// La imagen que LaTeX tomaría por `destination`, que suele ir sin extensión y puede estar en una de
/// las `folders`; "" si no hay que cambiar nada (está donde dice, o en ninguna parte).
QString latexImage(const QString &destination, const QString &baseDir, const QStringList &folders)
{
    // Primero lo que se puede ver en el editor.
    static const QStringList kSuffixes{QString(), QStringLiteral(".png"), QStringLiteral(".jpg"),
                                       QStringLiteral(".jpeg"), QStringLiteral(".svg"),
                                       QStringLiteral(".gif"), QStringLiteral(".pdf"),
                                       QStringLiteral(".eps"), QStringLiteral(".ps"),
                                       QStringLiteral(".PNG"), QStringLiteral(".JPG"),
                                       QStringLiteral(".JPEG"), QStringLiteral(".PDF")};
    if (baseDir.isEmpty() || destination.isEmpty() || isRemote(destination))
        return QString();
    const QString name = decodedPath(destination);
    // Con un `?` o un `#` sin codificar en el nombre, el editor buscaría otro.
    const bool asIs = name == fileOf(destination);
    for (const QString &folder : QStringList{QString()} + folders)
        for (const QString &suffix : kSuffixes) {
            const QString file = QDir(QDir(baseDir).absoluteFilePath(folder)).absoluteFilePath(name + suffix);
            if (QFileInfo(file).isFile())
                return folder.isEmpty() && suffix.isEmpty() && asIs
                           ? QString()
                           : mdrender::encodedPath(QDir::cleanPath(file));
        }
    return QString();
}

}  // namespace

QString resolvedImage(const QString &destination, const QString &baseDir)
{
    // Con una letra sola delante de los dos puntos es una ruta de Windows.
    static const QRegularExpression wholeRe(QStringLiteral("^(?:[/\\\\#]|[A-Za-z][A-Za-z0-9+.-]*:)"));
    if (baseDir.isEmpty() || destination.isEmpty() || wholeRe.match(destination).hasMatch())
        return destination;
    return QDir::cleanPath(mdrender::encodedPath(baseDir) + QLatin1Char('/') + destination);
}

namespace {

/// Deshace las entidades XML que Pandoc escribe en los atributos de la etiqueta.
QString unescapeEntities(QString s)
{
    s.replace(QLatin1String("&lt;"), QLatin1String("<"));
    s.replace(QLatin1String("&gt;"), QLatin1String(">"));
    s.replace(QLatin1String("&quot;"), QLatin1String("\""));
    s.replace(QLatin1String("&#39;"), QLatin1String("'"));
    s.replace(QLatin1String("&amp;"), QLatin1String("&"));  // el último, o duplicaría
    return s;
}

/// Valor del atributo `name` en el texto de una etiqueta (comillas dobles o simples).
QString attributeValue(const QString &tag, const QString &name)
{
    const QRegularExpression re(
        QStringLiteral("\\b%1\\s*=\\s*(\"([^\"]*)\"|'([^']*)')").arg(name),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = re.match(tag);
    if (!m.hasMatch())
        return QString();
    return unescapeEntities(m.captured(2).isNull() ? m.captured(3) : m.captured(2));
}

/// ¿Lleva lo que hay en `at` una barra de escape delante?
bool isEscaped(const QString &text, qsizetype at)
{
    qsizetype first = at;
    while (first > 0 && text.at(first - 1) == QLatin1Char('\\'))
        --first;
    return (at - first) % 2 == 1;
}

/// El `(destino "título")` de una imagen o de un enlace.
struct Target {
    QString destination;  // como viene, sin los `<>`
    bool wrapped = false;
    bool valid = false;  // ¿lo lee así cualquiera?
    QString title;  // con las comillas y el espacio de delante
    qsizetype end = -1;  // -1: no lo hay
};

/// Lee el destino que se abre en `open`. Pandoc no envuelve en `<...>` los que llevan paréntesis, ni
/// la ruta de `mediaDir` si tiene espacios, y así pueden no ser válidos. Si no se sabe cuál de los
/// paréntesis cierra, es el que deja el nombre de un archivo que `exists`.
template<typename Exists>
Target targetAt(const QString &text, qsizetype open, const QString &mediaDir, const Exists &exists)
{
    static const QRegularExpression wrappedRe(
        QStringLiteral("\\G\\(<([^<>\\n]*)>(\\s+\"(?:[^\"\\\\\\n]|\\\\.)*\")?\\)"));
    if (const QRegularExpressionMatch m = wrappedRe.match(text, open); m.hasMatch())
        return {m.captured(1), true, true, m.captured(2), m.capturedEnd()};
    static const QRegularExpression titleRe(QStringLiteral("\\G\\s+\"(?:[^\"\\\\\\n]|\\\\.)*\"(?=\\))"));
    const qsizetype from = open + 1;
    const bool extracted = !mediaDir.isEmpty()
                           && QStringView{text}.mid(from).startsWith(mediaDir + QLatin1Char('/'));
    Target first;     // hasta el primero que puede cerrar
    Target balanced;  // hasta el que cierra, si van emparejados
    int depth = 1;
    bool spaces = false;
    for (qsizetype i = extracted ? from + mediaDir.size() : from; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\n'))
            break;
        if (c == QLatin1Char('(')) {
            ++depth;
            continue;
        }
        const QRegularExpressionMatch title =
            c == QLatin1Char(' ') ? titleRe.match(text, i) : QRegularExpressionMatch();
        if (c != QLatin1Char(')') && !title.hasMatch()) {
            // Dentro de un destino, Pandoc los escribe `%20`: lo que sigue ya es otra cosa.
            spaces = spaces || c == QLatin1Char(' ');
            if (spaces && !extracted && first.end >= 0)
                break;
            continue;
        }
        const Target here{text.mid(from, i - from), false, false, title.captured(),
                          title.hasMatch() ? title.capturedEnd() + 1 : i + 1};
        depth -= title.hasMatch() ? 0 : 1;
        if (exists(here.destination)) {
            first = here;
            first.valid = depth == (title.hasMatch() ? 1 : 0) && balanced.end < 0 && !spaces && !extracted;
            return first;
        }
        if (first.end < 0)
            first = here;
        if (balanced.end < 0 && depth <= (title.hasMatch() ? 1 : 0)) {
            balanced = here;
            balanced.valid = !spaces && !extracted;
        }
        if (title.hasMatch())
            break;
    }
    return balanced.end >= 0 ? balanced : first;
}

/// Dónde se abre el destino de la imagen que empieza en `start`; -1 si no es una imagen.
qsizetype imageTarget(const QString &text, qsizetype start)
{
    int depth = 1;
    qsizetype i = start + 2;
    for (; i < text.size() && depth > 0; ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\\'))
            ++i;
        else if (c == QLatin1Char('\n'))
            return -1;
        else if (c == QLatin1Char('['))
            ++depth;
        else if (c == QLatin1Char(']'))
            --depth;
    }
    return depth == 0 && i < text.size() && text.at(i) == QLatin1Char('(') ? i : -1;
}

}  // namespace

QString repairImages(const QString &markdown, const QString &mediaDir, const QString &baseDir,
                     const QStringList &folders, QStringList *missing)
{
    static const QRegularExpression startRe(QStringLiteral("<img\\b[^>]*>|!\\[|\\]\\("),
                                            QRegularExpression::CaseInsensitiveOption);
    // Lo extraído viene como la ruta del archivo, y el destino es una dirección.
    const auto isExtracted = [&mediaDir](const QString &destination) {
        return !mediaDir.isEmpty() && destination.startsWith(mediaDir + QLatin1Char('/'));
    };
    const auto isFile = [](const QString &path) {
        return QFileInfo(path).isFile();
    };
    const auto inBase = [&](const QString &destination) {
        return !baseDir.isEmpty() && !destination.isEmpty() && !isRemote(destination)
               && isFile(QDir(baseDir).absoluteFilePath(fileOf(destination)));
    };
    const auto isImageFile = [&](const QString &destination) {
        return isExtracted(destination) ? isFile(destination)
                                        : inBase(destination)
                                              || !latexImage(destination, baseDir, folders).isEmpty();
    };
    const auto resolved = [&](const QString &destination) {
        if (isExtracted(destination))
            return mdrender::encodedPath(destination);
        const QString found = latexImage(destination, baseDir, folders);
        if (missing && found.isEmpty() && !baseDir.isEmpty() && !inBase(destination)
            && !isRemote(destination)) {
            const QString name = fileOf(destination);
            if (!missing->contains(name))
                *missing << name;
        }
        return found.isEmpty() ? resolvedImage(destination, baseDir) : found;
    };
    // Lo que hay en un bloque de código o en código en línea es un ejemplo.
    const QList<mdcodespan::Range> texts = mdcodespan::outsideCode(markdown);
    qsizetype range = 0;
    const QList<mdmath::Span> formulas = mdmath::findMath(markdown);
    qsizetype formula = 0;
    QString out;
    qsizetype last = 0;
    for (QRegularExpressionMatch m = startRe.match(markdown); m.hasMatch();) {
        const qsizetype start = m.capturedStart();
        qsizetype end = m.capturedEnd();
        while (range < texts.size() && texts.at(range).end <= start)
            ++range;
        const bool isText = range < texts.size() && texts.at(range).start <= start;
        if (isText && !isEscaped(markdown, start)) {
            QString image;
            if (markdown.at(start) == QLatin1Char('<')) {
                // La etiqueta que emite cuando GFM no expresa la imagen.
                const QString src = attributeValue(m.captured(0), QStringLiteral("src"));
                if (!src.isEmpty())  // sin destino no hay imagen que rescatar
                    image = mdrender::imageMarkdown(
                        resolved(src), attributeValue(m.captured(0), QStringLiteral("alt")));
            } else if (markdown.at(start) == QLatin1Char(']')) {
                while (formula < formulas.size()
                       && formulas.at(formula).start + formulas.at(formula).length <= start)
                    ++formula;
                const bool isLink = formula == formulas.size() || formulas.at(formula).start > start;
                // Solo si no se leería. Con espacios no es un destino de Pandoc.
                const Target found = targetAt(markdown, start + 1, mediaDir, inBase);
                if (isLink && found.end >= 0 && !found.valid && !found.destination.isEmpty()
                    && !found.destination.contains(QLatin1Char(' '))) {
                    image = QStringLiteral("](%1%2)")
                                .arg(mdrender::linkDestination(found.destination), found.title);
                    end = found.end;
                }
            } else if (const qsizetype open = imageTarget(markdown, start); open >= 0) {
                const Target found = targetAt(markdown, open, mediaDir, isImageFile);
                if (found.end >= 0 && !found.destination.isEmpty()) {
                    const QString alt = markdown.mid(start + 2, open - start - 3);
                    const QString destination = resolved(found.destination);
                    image = QStringLiteral("![%1](%2%3)")
                                .arg(alt.isEmpty() ? mdrender::imageAltFallback(destination) : alt,
                                     found.wrapped ? QLatin1Char('<') + destination + QLatin1Char('>')
                                                   : mdrender::linkDestination(destination),
                                     found.title);
                    end = found.end;
                }
            }
            if (!image.isEmpty()) {
                out += QStringView{markdown}.mid(last, start - last);
                out += image;
                last = end;
            }
        }
        m = startRe.match(markdown, end);
    }
    return last == 0 ? markdown : out + markdown.mid(last);
}

namespace {

/// Filas de una tabla HTML ya convertidas a texto Markdown en línea.
struct HtmlTable {
    QList<QStringList> header;  // filas de <thead> (normalmente una, o ninguna)
    QList<QStringList> body;
};

/// Un atributo, para volver a escribirlo en una celda.
QString attributeText(const QXmlStreamReader &r, const char *name)
{
    return r.attributes().value(QLatin1String(name)).toString().toHtmlEscaped()
        .replace(QLatin1Char('|'), QLatin1String("\\|")).replace(QLatin1Char('\n'), QLatin1Char(' '));
}

/// Parsea el fragmento `<table>…</table>` que emite Pandoc. Es XML bien formado
/// (Pandoc cierra todo y escapa las entidades), así que basta QXmlStreamReader; si
/// aun así falla, se devuelve false y el llamador deja el HTML como estaba.
bool parseHtmlTable(const QString &html, HtmlTable *out)
{
    QXmlStreamReader r(html);
    int tableDepth = 0;
    bool inHead = false;
    bool inCell = false;
    bool inCode = false;
    QStringList row;
    QString cell;
    // Las filas que le quedan por ocupar a una celda de varias (`rowspan`), por columnas. Markdown
    // no las tiene: en las de debajo va una celda vacía, para que las demás no cambien de columna.
    QMap<qsizetype, int> pending;
    int rowSpan = 1;
    int columnSpan = 1;
    const auto skipOccupied = [&row, &pending] {
        for (auto it = pending.find(row.size()); it != pending.end(); it = pending.find(row.size())) {
            row << QString();
            if (--it.value() == 0)
                pending.erase(it);
        }
    };
    const auto spanOf = [&r](const char *name) {  // con tope: el número puede ser cualquiera
        return qBound(1, r.attributes().value(QLatin1String(name)).toInt(), 1000);
    };
    // Pila de marcas abiertas: dónde empezó su contenido dentro de `cell` y con qué
    // envolverlo al cerrarse (para negrita/cursiva/código y enlaces).
    struct Open { qsizetype start; QString wrap; QString href; };
    QList<Open> open;

    // Los bloques dentro de una celda (párrafos, elementos de lista, filas de una
    // tabla anidada) no caben en Markdown: se separan con un espacio.
    const auto blockBreak = [&cell] {
        if (!cell.isEmpty() && !cell.endsWith(QLatin1Char(' ')))
            cell += QLatin1Char(' ');
    };

    static const QStringList kMarks{
        QStringLiteral("strong"), QStringLiteral("b"), QStringLiteral("em"), QStringLiteral("i"),
        QStringLiteral("code"), QStringLiteral("a"), QStringLiteral("del"), QStringLiteral("s"),
        QStringLiteral("sup"), QStringLiteral("sub")};

    while (!r.atEnd()) {
        r.readNext();
        if (r.hasError())
            return false;

        if (r.isCharacters()) {
            if (!inCell)
                continue;
            QString text = r.text().toString();
            text.replace(QLatin1Char('\n'), QLatin1Char(' '));
            if (text.trimmed().isEmpty()) {
                blockBreak();
                continue;
            }
            cell += inCode ? text : mdescape::literalCell(text, false);
            continue;
        }

        if (r.isStartElement()) {
            const QStringView name = r.name();
            if (name == QLatin1String("table")) {
                ++tableDepth;
                blockBreak();  // tabla anidada: su contenido sigue en esta celda
            } else if (name == QLatin1String("thead") && tableDepth == 1) {
                inHead = true;
            } else if (name == QLatin1String("tr") && tableDepth == 1) {
                row.clear();
            } else if (name == QLatin1String("tr") || name == QLatin1String("p")
                       || name == QLatin1String("li") || name == QLatin1String("div")
                       || name == QLatin1String("br")) {
                blockBreak();
            } else if ((name == QLatin1String("td") || name == QLatin1String("th"))
                       && tableDepth == 1) {
                skipOccupied();
                rowSpan = spanOf("rowspan");
                columnSpan = spanOf("colspan");
                inCell = true;
                inCode = false;
                cell.clear();
                open.clear();
            } else if (inCell && !inCode) {
                if (name == QLatin1String("strong") || name == QLatin1String("b"))
                    open.append({cell.size(), QStringLiteral("**"), QString()});
                else if (name == QLatin1String("em") || name == QLatin1String("i"))
                    open.append({cell.size(), QStringLiteral("*"), QString()});
                else if (name == QLatin1String("del") || name == QLatin1String("s"))
                    open.append({cell.size(), QStringLiteral("~~"), QString()});
                else if (name == QLatin1String("sup"))
                    open.append({cell.size(), QStringLiteral("^"), QString()});
                else if (name == QLatin1String("sub"))
                    open.append({cell.size(), QStringLiteral("~"), QString()});
                else if (name == QLatin1String("code")) {
                    open.append({cell.size(), QString(), QString()});
                    inCode = true;
                }
                else if (name == QLatin1String("img"))  // la convierte luego repairImages
                    cell += QStringLiteral("<img src=\"%1\" alt=\"%2\">")
                                .arg(attributeText(r, "src"), attributeText(r, "alt"));
                else if (name == QLatin1String("a"))
                    open.append({cell.size(), QString(),
                                 r.attributes().value(QLatin1String("href")).toString()});
            }
            continue;
        }

        if (!r.isEndElement())
            continue;
        const QStringView name = r.name();
        if (name == QLatin1String("table")) {
            --tableDepth;
        } else if (name == QLatin1String("thead") && tableDepth == 1) {
            inHead = false;
            pending.clear();
        } else if ((name == QLatin1String("td") || name == QLatin1String("th"))
                   && tableDepth == 1) {
            inCell = false;
            if (rowSpan > 1)
                for (int i = 0; i < columnSpan; ++i)
                    pending.insert(row.size() + i, rowSpan - 1);
            row << cell.simplified();
            // `colspan` no existe en Markdown: se rellena con celdas vacías a la
            // derecha para que la fila conserve el número de columnas.
            for (int i = 1; i < columnSpan; ++i)
                row << QString();
        } else if (name == QLatin1String("tr") && tableDepth == 1) {
            skipOccupied();
            (inHead ? out->header : out->body) << row;
            row.clear();
        } else if (inCell && !open.isEmpty() && (!inCode || name == QLatin1String("code"))
                   && kMarks.contains(name.toString())) {
            const Open o = open.takeLast();
            const QString whole = cell.mid(o.start);
            const QString inner = whole.trimmed();
            cell.truncate(o.start);
            const bool code = inCode;
            inCode = false;
            if (inner.isEmpty()) {
                blockBreak();
                continue;  // marca vacía: no se emite `****` ni `[]()`
            }
            // Los espacios de los extremos, fuera: pegadas a ellos las marcas no valen.
            if (whole.front().isSpace())
                blockBreak();
            if (code)
                cell += mdcodespan::spanMarkdown(inner).replace(QLatin1Char('|'), QLatin1String("\\|"));
            else if (o.href.isEmpty())
                cell += o.wrap + inner + o.wrap;
            else
                cell += QStringLiteral("[%1](%2)").arg(
                    inner, mdrender::linkDestination(o.href).replace(QLatin1Char('|'), QLatin1String("%7C")));
            if (whole.back().isSpace())
                blockBreak();
        }
    }
    return !out->header.isEmpty() || !out->body.isEmpty();
}

/// Emite la tabla como tabla de tuberías, con todas las filas al mismo ancho. Si el
/// HTML no traía `<thead>` el encabezado va vacío (GFM lo exige), igual que hace el
/// propio Pandoc al escribir una tabla sin encabezado.
QString renderPipeTable(const HtmlTable &table)
{
    QList<QStringList> rows = table.header + table.body;
    qsizetype columns = 0;
    for (const QStringList &r : std::as_const(rows))
        columns = qMax(columns, r.size());
    if (columns == 0)
        return QString();

    const auto line = [columns](const QStringList &cells) {
        QString out = QStringLiteral("|");
        for (qsizetype i = 0; i < columns; ++i)
            out += QLatin1Char(' ') + (i < cells.size() ? cells.at(i) : QString())
                   + QStringLiteral(" |");
        return out + QLatin1Char('\n');
    };

    QString out = line(table.header.isEmpty() ? QStringList() : table.header.first());
    out += QStringLiteral("|");
    for (qsizetype i = 0; i < columns; ++i)
        out += QStringLiteral("---|");
    out += QLatin1Char('\n');
    // Un <thead> con varias filas (raro) se degrada a filas normales del cuerpo.
    for (qsizetype i = 1; i < table.header.size(); ++i)
        out += line(table.header.at(i));
    for (const QStringList &r : std::as_const(table.body))
        out += line(r);
    return out;
}

}  // namespace

QString htmlTablesToMarkdown(const QString &markdown)
{
    static const QRegularExpression tableTag(QStringLiteral("</?table\\b"),
                                             QRegularExpression::CaseInsensitiveOption);
    QString out;
    qsizetype last = 0;
    const QList<bool> indented = mdfence::indentedCode(markdown.split(QLatin1Char('\n')));
    mdfence::Tracker tracker;
    qsizetype number = 0;  // de la línea
    // Se recorre por líneas para dos cosas: Pandoc siempre abre la tabla al principio
    // de una, y así se pueden SALTAR los bloques de código —un ``` con un `<table>`
    // dentro es texto del usuario, no una tabla, y convertirlo lo destrozaría—.
    for (qsizetype pos = 0; pos < markdown.size();) {
        qsizetype eol = markdown.indexOf(QLatin1Char('\n'), pos);
        if (eol < 0)
            eol = markdown.size();
        const QString line = markdown.mid(pos, eol - pos);
        const bool code = indented.at(number);
        ++number;

        if (tracker.feed(line, code) == mdfence::Tracker::Line::Text && !code
            && line.trimmed().startsWith(QLatin1String("<table"), Qt::CaseInsensitive)) {
            // Cierre EQUILIBRADO: una tabla anidada trae su propio `</table>`, y
            // cortar en el primero partiría el fragmento por la mitad.
            qsizetype end = -1;
            int depth = 0;
            QRegularExpressionMatchIterator it = tableTag.globalMatch(markdown, pos);
            while (it.hasNext()) {
                const QRegularExpressionMatch m = it.next();
                depth += m.captured(0).startsWith(QLatin1String("</")) ? -1 : 1;
                if (depth == 0) {
                    end = markdown.indexOf(QLatin1Char('>'), m.capturedEnd());
                    break;
                }
            }
            if (end < 0)
                break;  // sin cierre: HTML truncado, mejor no tocar nada más
            ++end;
            // El salto que cierra la línea del `</table>` se consume con él: la
            // tabla de tuberías ya trae el suyo y, si no, quedaría un hueco de más.
            if (end < markdown.size() && markdown.at(end) == QLatin1Char('\n'))
                ++end;

            HtmlTable table;
            const qsizetype start = markdown.indexOf(QLatin1Char('<'), pos);
            const QString fragment = markdown.mid(start, end - start);
            QString pipe = parseHtmlTable(fragment, &table) ? renderPipeTable(table) : QString();
            // En un elemento de lista, todas las filas van con su sangría.
            pipe.replace(QLatin1Char('\n'), QLatin1Char('\n') + markdown.mid(pos, start - pos));
            pipe.chop(start - pos);
            if (!pipe.isEmpty()) {
                out += markdown.mid(last, start - last) + pipe;
                last = end;
            }
            number += markdown.mid(pos, end - pos).count(QLatin1Char('\n')) - 1;
            pos = end;
            continue;
        }
        pos = eol + 1;
    }
    return last == 0 ? markdown : out + markdown.mid(last);
}

namespace {

/// `inner`, lo de dentro de un `<sub>`, un `<sup>` o un `<u>`, con las marcas del editor. Las de los dos
/// primeros no admiten espacios, así que van palabra a palabra.
QString markedText(const QString &tag, const QString &inner, QChar before, QChar after)
{
    static const QRegularExpression spaceRe(QStringLiteral("(\\s+)"));
    static const QRegularExpression wordRe(QStringLiteral("([^\\s]+)"));
    static const QRegularExpression syntaxRe(QStringLiteral("[*_`\\[~^<]"));
    if (tag == QLatin1String("u")) {
        const bool fits = !inner.contains(syntaxRe) && inner == inner.trimmed()
                          && !before.isLetterOrNumber() && !after.isLetterOrNumber();
        return fits ? QLatin1Char('_') + inner + QLatin1Char('_') : inner;
    }
    const QChar mark = tag == QLatin1String("sup") ? QLatin1Char('^') : QLatin1Char('~');
    if (inner.contains(QLatin1Char('^')) || inner.contains(QLatin1Char('~'))
        || inner.contains(QLatin1Char('`')) || before == mark || after == mark
        || (inner.contains(spaceRe) && inner.contains(syntaxRe)))
        return inner;
    return QString(inner).replace(wordRe, mark + QStringLiteral("\\1") + mark);
}

}  // namespace

QString inlineTagsToMarkdown(const QString &markdown)
{
    static const QRegularExpression tagRe(QStringLiteral(
        "<(sub|sup|u)>((?:(?!</?(?:sub|sup|u)>)[^\\n]|(?R))*+)</\\1>"
        "|<span id=\"([^\"<>]+)\"[^<>]*></span>"));
    static const QRegularExpression innerRe(QStringLiteral("</?(?:sub|sup|u)>"));
    static const QRegularExpression noteRe(QStringLiteral("^\\\\\\[\\^([^\\s\\[\\]]+)\\\\\\]$"));
    static const QRegularExpression definitionRe(
        QStringLiteral("^([ \\t>]*)\\\\\\[\\^([^\\s\\[\\]]+)\\\\\\]:"), QRegularExpression::MultilineOption);
    QStringList notes;  // las que tienen su texto en el documento
    for (auto it = definitionRe.globalMatch(markdown); it.hasNext();)
        notes << it.next().captured(2);

    const QList<mdcodespan::Range> texts = mdcodespan::outsideCode(markdown);
    qsizetype range = 0;
    QStringList used;
    QString out;
    qsizetype last = 0;
    for (auto it = tagRe.globalMatch(markdown); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        while (range < texts.size() && texts.at(range).end <= m.capturedStart())
            ++range;
        if (range >= texts.size() || texts.at(range).start > m.capturedStart()
            || isEscaped(markdown, m.capturedStart()))
            continue;
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        last = m.capturedEnd();
        if (const QString anchor = m.captured(3); !anchor.isEmpty()) {
            if (markdown.contains(QStringLiteral("](#%1)").arg(anchor)))
                out += QStringLiteral("<a id=\"%1\"></a>").arg(anchor);
            continue;
        }
        const QString inner = m.captured(2).remove(innerRe);
        if (const QRegularExpressionMatch note = noteRe.match(inner);
            note.hasMatch() && notes.contains(note.captured(1))) {
            used << note.captured(1);
            out += QStringLiteral("[^%1]").arg(note.captured(1));
            continue;
        }
        out += markedText(m.captured(1), inner, out.isEmpty() ? QChar() : out.back(),
                          last < markdown.size() ? markdown.at(last) : QChar());
    }
    out += QStringView{markdown}.mid(last);
    for (const QString &note : std::as_const(used))
        out.replace(QRegularExpression(QStringLiteral("^([ \\t>]*)\\\\\\[\\^%1\\\\\\]:")
                                           .arg(QRegularExpression::escape(note)),
                                       QRegularExpression::MultilineOption),
                    QStringLiteral("\\1[^%1]:").arg(note));
    return out;
}

QString pandocFilePattern()
{
    // Los formatos de entrada más útiles que Pandoc admite y que no tienen ya un
    // importador nativo propio (HTML/EPUB lo tienen, pero se incluyen por comodidad).
    return QStringLiteral(
        "*.docx *.odt *.rtf *.tex *.rst *.org *.textile *.wiki *.epub *.html *.htm "
        "*.man *.docbook");
}

QString pandocInstallCommand()
{
    return mdinstall::pandocCommand(mdinstall::currentPlatform());
}

}  // namespace mdimport
