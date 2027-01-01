/// \file
/// \brief Piezas COMUNES de la exportación: catálogo de idiomas, lectura del front
///        matter, el clon plano que usan casi todos los formatos y la paginación
///        del PDF. Cada formato vive en su propio `export<formato>.cpp`.

#include "exporters.h"

#include "blockseparators.h"
#include "codehighlighter.h"
#include "diagramdoc.h"
#include "exportutil.h"
#include "htmlanchors.h"
#include "imagefit.h"
#include "langtag.h"
#include "linktargets.h"
#include "literalescapes.h"
#include "localresource.h"
#include "mathblocks.h"
#include "printdecor.h"
#include "rawhtml.h"
#include "themespec.h"
#include "typography.h"

#include <QAbstractTextDocumentLayout>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHash>
#include <QImage>
#include <QPageRanges>
#include <QTextImageFormat>
#include <QUrl>
#include <QVariant>
#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QPalette>
#include <QPointer>
#include <QPrinter>
#include <QRegularExpression>
#include <QScreen>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextDocumentFragment>
#include <QTextLayout>
#include <QTextList>
#include <QTextOption>
#include <QTextTable>

#include <algorithm>
#include <cmath>
#include <utility>

namespace mdexport {

QList<Language> languages()
{
    // code, nombre nativo, babel, fo:language, fo:country.
    return {
        {QStringLiteral("es"), QStringLiteral("Español"),   QStringLiteral("spanish"),    QStringLiteral("es"), QStringLiteral("ES")},
        {QStringLiteral("en"), QStringLiteral("English"),   QStringLiteral("english"),    QStringLiteral("en"), QStringLiteral("US")},
        {QStringLiteral("de"), QStringLiteral("Deutsch"),   QStringLiteral("ngerman"),    QStringLiteral("de"), QStringLiteral("DE")},
        {QStringLiteral("fr"), QStringLiteral("Français"),  QStringLiteral("french"),     QStringLiteral("fr"), QStringLiteral("FR")},
        {QStringLiteral("it"), QStringLiteral("Italiano"),  QStringLiteral("italian"),    QStringLiteral("it"), QStringLiteral("IT")},
        {QStringLiteral("pt"), QStringLiteral("Português"), QStringLiteral("portuguese"), QStringLiteral("pt"), QStringLiteral("PT")},
        {QStringLiteral("pl"), QStringLiteral("Polski"),    QStringLiteral("polish"),     QStringLiteral("pl"), QStringLiteral("PL")},
        {QStringLiteral("nl"), QStringLiteral("Nederlands"),QStringLiteral("dutch"),      QStringLiteral("nl"), QStringLiteral("NL")},
        {QStringLiteral("ro"), QStringLiteral("Română"),    QStringLiteral("romanian"),   QStringLiteral("ro"), QStringLiteral("RO")},
        // El chino no tiene `chinese.ldf`, así que `[chinese]{babel}` aborta con
        // «Unknown option»; la vía es `provide=*`, que carga el idioma de su fichero
        // .ini y es lo que el propio error de babel indica. El campo son las opciones
        // de babel, no una sola, así que caben las dos. Comprobado compilando: con
        // `provide=*,chinese` los rótulos salen en chino («目录», «表 1»), aunque este
        // serializador no llegue a emitirlos (no hay \tableofcontents ni \caption).
        {QStringLiteral("zh_CN"), QStringLiteral("简体中文"), QStringLiteral("provide=*,chinese"), QStringLiteral("zh"), QStringLiteral("CN")},
    };
}

Language languageForCode(const QString &code)
{
    // Normaliza "es-ES"/"es_ES" → "es". NO vale `code.left(2)`: el chino
    // simplificado y el tradicional necesitan entradas distintas (babel y fo:language
    // no son los mismos) y ese recorte los dejaba en un solo "zh".
    const QString base = mdlang::canonicalTag(code);
    const QList<Language> langs = languages();
    for (const Language &l : langs)
        if (l.code == base)
            return l;
    return langs.at(1);  // inglés como recurso seguro
}

namespace {

/// A qué escritura CJK pertenece un carácter, si es que pertenece a alguna.
enum class CjkKind { None, Han, Kana, Hangul, Companion };

/// Una SOLA tabla de rangos para las tres preguntas que se le hacen a un carácter:
/// de qué escritura es (`cjkScriptsIn`, para el aviso de fuentes del PDF), si hay que
/// conservarlo pase lo que pase (`latexEscape`) y si es solo un acompañante que no
/// dice a cuál de las tres acompaña. Tenerla repartida por consumidor fue justo lo
/// que dejó a los dos primeros aplicando criterios distintos.
CjkKind cjkKindOf(uint cp)
{
    if ((cp >= 0x3040 && cp <= 0x30FF)       // hiragana y katakana
        || (cp >= 0xFF66 && cp <= 0xFF9F))   // katakana de ancho medio (ｶﾀｶﾅ)
        return CjkKind::Kana;
    if ((cp >= 0x1100 && cp <= 0x11FF)       // jamo hangul
        || (cp >= 0x3130 && cp <= 0x318F)    // jamo hangul de compatibilidad
        || (cp >= 0xAC00 && cp <= 0xD7AF)    // sílabas hangul
        || (cp >= 0xFFA0 && cp <= 0xFFDC))   // jamo hangul de ancho medio
        return CjkKind::Hangul;
    if ((cp >= 0x3100 && cp <= 0x312F)       // bopomofo
        || (cp >= 0x3400 && cp <= 0x4DBF)    // ideogramas, extensión A
        || (cp >= 0x4E00 && cp <= 0x9FFF)    // ideogramas, bloque principal
        || (cp >= 0xF900 && cp <= 0xFAFF)    // ideogramas de compatibilidad
        // Los planos 2 y 3 son ideográficos ENTEROS (extensiones B a I y las que
        // vengan): cortar en el final de una extensión concreta dejaba fuera los
        // ideogramas de las siguientes, que son nombres propios de uso corriente.
        || (cp >= 0x20000 && cp <= 0x3FFFF))
        return CjkKind::Han;
    if ((cp >= 0x3000 && cp <= 0x303F)       // puntuación china/japonesa (、。「」)
        || (cp >= 0xFF01 && cp <= 0xFF65)    // formas de ancho completo y medio (，！｡)
        || (cp >= 0xFFE0 && cp <= 0xFFEE))   // símbolos de ancho completo y medio (￥│)
        return CjkKind::Companion;
    return CjkKind::None;
}

}  // namespace

bool isCjkScriptChar(uint cp)
{
    const CjkKind kind = cjkKindOf(cp);
    return kind != CjkKind::None && kind != CjkKind::Companion;
}

bool isCjkCompanionChar(uint cp)
{
    return cjkKindOf(cp) == CjkKind::Companion;
}

CjkScripts cjkScriptsIn(const QString &text)
{
    CjkScripts used;
    for (const uint cp : text.toUcs4()) {
        // Los acompañantes no se reparten: la puntuación y las formas de ancho
        // completo valen para cualquiera de las tres y no dicen a cuál, así que no
        // marcan escritura (marcarlas habría sacado el aviso por un solo «，»).
        switch (cjkKindOf(cp)) {
        case CjkKind::Kana:   used.kana = true; break;
        case CjkKind::Hangul: used.hangul = true; break;
        case CjkKind::Han:    used.han = true; break;
        case CjkKind::Companion:
        case CjkKind::None:   break;
        }
    }
    return used;
}

CjkScripts cjkScriptsIn(const QTextDocument *doc)
{
    // Se mira el texto plano entero: da igual en qué bloque esté, si un solo
    // ideograma no tiene fuente, ese ideograma no sale.
    return doc ? cjkScriptsIn(doc->toPlainText()) : CjkScripts();
}

namespace {

// El contenido de las comillas que se abren al principio de `text`, sin sus escapes. En TOML
// pueden ser tres.
QString unquoted(const QString &text, int count)
{
    const QChar quote = text.at(0);
    QString value;
    for (qsizetype i = count; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (count == 3 && c == quote) {
            // Delante de las tres de cierre puede haber otra, que es del texto.
            if (text.mid(i, 3) == QString(3, quote) && text.mid(i + 3, 1) != QString(quote))
                break;
        } else if (c == quote) {
            if (quote == QLatin1Char('"') || text.mid(i + 1, 1) != QString(quote))
                break;
            ++i;  // dos comillas simples seguidas son una
        } else if (c == QLatin1Char('\\') && quote == QLatin1Char('"') && i + 1 < text.size()) {
            const QChar escaped = text.at(++i);
            const int digits = escaped == QLatin1Char('u') ? 4
                             : escaped == QLatin1Char('U') ? 8
                             : escaped == QLatin1Char('x') ? 2 : 0;
            bool ok = false;
            const uint code = text.mid(i + 1, digits).toUInt(&ok, 16);
            if (digits > 0 && ok && code <= 0x10FFFF) {
                value += QString::fromUcs4(reinterpret_cast<const char32_t *>(&code), 1);
                i += digits;
            } else if (escaped.isSpace() || QStringLiteral("nrt").contains(escaped)) {
                value += QLatin1Char(' ');
            } else {
                value += escaped;
            }
            continue;
        }
        value += c;
    }
    return value.simplified();
}

QString withoutComment(const QString &text)
{
    static const QRegularExpression comment(QStringLiteral("(^|\\s)#.*$"));
    return QString(text).remove(comment).trimmed();
}

}  // namespace

QString frontMatterValue(const QString &frontMatter, const QString &key)
{
    // Solo a la izquierda del todo: sangrada es de otra clave (el cargo de un autor) o es texto
    // de un resumen.
    const QRegularExpression entry(QStringLiteral("^%1[ \\t]*[:=][ \\t]*(.*)$").arg(key),
                                   QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression block(QStringLiteral("^[|>][-+0-9]*(?:\\s+#.*)?$"));
    static const QRegularExpression nested(QStringLiteral(
        "^(?:-|(?:\"[^\"]*\"|'[^']*'|[^\"'#\\s][^#]*?)\\s*:)(?:\\s|$)"));
    const QStringList lines = frontMatter.split(QLatin1Char('\n'));
    const bool toml = frontMatter.startsWith(QLatin1String("+++"));
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (toml && lines.at(i).startsWith(QLatin1Char('[')))
            break;  // lo que sigue es de una sección
        const QRegularExpressionMatch m = entry.match(lines.at(i).trimmed());
        if (!m.hasMatch() || lines.at(i).at(0).isSpace())
            continue;
        // El valor puede seguir en las líneas sangradas de debajo.
        QStringList more;
        for (const QString &line : lines.sliced(i + 1)) {
            const QString text = line.trimmed();
            if (!text.isEmpty() && !line.at(0).isSpace())
                break;
            more << text;
        }
        QString value = m.captured(1);
        if (toml && (value.startsWith(QLatin1String("\"\"\""))
                     || value.startsWith(QLatin1String("'''"))))
            return unquoted(value + QLatin1Char('\n')
                                + lines.sliced(i + 1).join(QLatin1Char('\n')), 3);
        // O empezar en ellas.
        while (!toml && withoutComment(value).isEmpty() && !more.isEmpty()) {
            value = more.takeFirst();
            if (nested.match(value).hasMatch())
                return QString();  // una lista u otras claves, no un texto
        }
        if (block.match(value).hasMatch())
            return more.join(QLatin1Char(' ')).simplified();
        if (value.startsWith(QLatin1Char('"')) || value.startsWith(QLatin1Char('\'')))
            return unquoted(value + QLatin1Char(' ') + more.join(QLatin1Char(' ')), 1);
        QString plain = withoutComment(value);
        for (const QString &line : std::as_const(more))
            plain += QLatin1Char(' ') + withoutComment(line);
        return plain.simplified();
    }
    return QString();
}

PdfInfo pdfDocumentInfo(const QString &frontMatter)
{
    PdfInfo info;
    info.title = frontMatterValue(frontMatter, QStringLiteral("title"));
    info.creator = frontMatterValue(frontMatter, QStringLiteral("author"));
    if (info.creator.isEmpty())
        info.creator = frontMatterValue(frontMatter, QStringLiteral("creator"));
    return info;
}

namespace {
// El resaltado lo pinta un QSyntaxHighlighter como overlay de la maqueta
// (block.layout()->formats()), no como formato de carácter del documento, así que
// clone() no lo copia y el código se exportaría sin color. Se «hornea» en el clon como
// formato de carácter real, pero no el que hay en pantalla: los colores de un tema oscuro no
// se leen sobre papel, así que se resalta el clon con los del claro. Se hornean los bloques
// de código (BlockCodeFence) y el fondo de las marcas `==texto==`; lo demás de la prosa (el
// subrayado ortográfico, las fórmulas) no. Va antes de las ediciones de math: solo cambia
// formatos, no longitudes.
void bakeHighlighting(const QTextDocument *src, QTextDocument *out)
{
    // Solo lo que se resalta en pantalla: en un `.txt` o una página web, `==` no es una marca.
    if (!src->findChild<CodeBlockHighlighter *>())
        return;
    struct Range { int start; int length; QTextCharFormat format; };
    QList<Range> ranges;
    {
        CodeBlockHighlighter highlighter(out);
        highlighter.setSyntaxColors(
            mdtheme::highlighterColors(mdtheme::specFor(mdtheme::ThemeId::Light)));
        for (QTextBlock b = out->begin(); b.isValid(); b = b.next()) {
            const bool code = b.blockFormat().hasProperty(QTextFormat::BlockCodeFence);
            const QList<QTextLayout::FormatRange> formats = b.layout()->formats();
            for (const QTextLayout::FormatRange &r : formats) {
                QTextCharFormat format = r.format;
                if (!code) {
                    format = QTextCharFormat();
                    if (r.format.background().style() == Qt::NoBrush)
                        continue;
                    format.setBackground(r.format.background());
                }
                ranges.append({b.position() + r.start, r.length, format});
            }
        }
    }  // sin el resaltador, que volvería a pasar con cada cambio
    QTextCursor cursor(out);
    for (const Range &r : std::as_const(ranges)) {
        cursor.setPosition(r.start);
        cursor.setPosition(r.start + r.length, QTextCursor::KeepAnchor);
        cursor.mergeCharFormat(r.format);
    }
}

// Deja en `doc` (un clon) solo lo que hay entre `start` y `end`. Se recorta, y no se copia el
// fragmento a un documento vacío, porque así cada bloque sigue siendo lo que era.
void keepOnly(QTextDocument *doc, int start, int end)
{
    // Seleccionar líneas enteras deja el cursor al principio de la siguiente.
    const QTextBlock last = doc->findBlock(end);
    const bool wholeLines = end > start && last.position() == end && last.previous().isValid()
        && doc->characterAt(end - 1) == QChar::ParagraphSeparator;
    if (wholeLines)
        --end;
    const bool onlyText = !wholeLines && doc->findBlock(start) == last;

    // El número que lleva en el documento lo primero que queda de cada lista.
    QHash<QTextList *, std::pair<QPointer<QTextList>, int>> numbers;
    for (QTextBlock b = doc->findBlock(start); b.isValid() && b.position() <= end; b = b.next())
        if (QTextList *list = b.textList(); list && !numbers.contains(list))
            numbers.insert(list, {list, list->format().start() + list->itemNumber(b)});

    QTextCursor cursor(doc);
    cursor.setPosition(end);
    // Un bloque vacío se queda al juntarse con el formato del último: que sea ya el suyo, o saldría
    // de su lista, y Qt la borraría si no tiene más elementos.
    const QTextBlockFormat endFormat = cursor.blockFormat();
    const QTextCharFormat endCharFormat = cursor.blockCharFormat();
    QTextCursor(doc->lastBlock()).setBlockFormat(endFormat);
    cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
    cursor.removeSelectedText();
    cursor.setBlockFormat(endFormat);
    cursor.setBlockCharFormat(endCharFormat);
    cursor.setPosition(start);
    const QTextBlockFormat format = cursor.blockFormat();
    const QTextCharFormat charFormat = cursor.blockCharFormat();
    if (onlyText) {
        // Un trozo de un párrafo es solo su texto: una palabra de una lista no se lleva el número.
        cursor.setPosition(0, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
        cursor.setBlockFormat(QTextBlockFormat());
        return;
    }
    // Al juntarse se queda con el formato del primero. Y ha de tenerlo ya antes: si su lista se
    // quedara un momento sin elementos, Qt la borraría.
    QTextCursor first(doc);
    first.setBlockFormat(format);
    cursor.setPosition(0, QTextCursor::KeepAnchor);
    cursor.removeSelectedText();
    cursor.setBlockFormat(format);
    cursor.setBlockCharFormat(charFormat);

    for (const auto &[list, number] : std::as_const(numbers)) {
        if (!list)
            continue;
        QTextListFormat listFormat = list->format();
        listFormat.setStart(number);
        list->setFormat(listFormat);
    }
}

// El color de los enlaces lo pinta el resaltador, según el tema. En el documento queda el
// que hubiera al cargarlo, que puede ser el de un tema oscuro: ilegible sobre papel.
void bakeLinkColor(QTextDocument *out)
{
    const QColor color = mdtheme::specFor(mdtheme::ThemeId::Light).link;
    QList<QPair<int, int>> links;
    for (QTextBlock b = out->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it)
            if (!it.fragment().charFormat().anchorHref().isEmpty())
                links.append({it.fragment().position(), it.fragment().length()});
    QTextCharFormat fmt;
    fmt.setForeground(color);
    QTextCursor cursor(out);
    for (const auto &[position, length] : std::as_const(links)) {
        cursor.setPosition(position);
        cursor.setPosition(position + length, QTextCursor::KeepAnchor);
        cursor.mergeCharFormat(fmt);
    }
}
} // namespace

QTextDocument *cloneForExport(const QTextDocument *src, bool keepFontSizes,
                              const QTextCursor &selection)
{
    // Clon directo: preserva fragmentos, formatos y vertical-align (lo que
    // hace que HTML/PDF/ODF muestren los super/subíndices reales). Después:
    //   - los runs de math inline: solo limpiamos sus propiedades custom (son
    //     internas del editor y no las entiende ningún writer);
    //   - las fórmulas 2D (un carácter objeto MathObjectType, que los writers
    //     tampoco saben pintar): las EXPANDIMOS a esos mismos runs inline
    //     (cursiva + super/subíndice de Qt), la representación que sí exporta a
    //     HTML/ODF/PDF/DOCX. La maquetación 2D es solo de pantalla.
    // Recolectamos primero y aplicamos en orden descendente para no invalidar
    // posiciones (las expansiones cambian la longitud).
    QTextDocument *out = src->clone();
    mdseparator::restoreFirstItem(src, out);
    // clone() NO copia la baseUrl (ni la caché de recursos): sin ella, las
    // imágenes de ruta relativa (`![](imagen.png)`) no se resuelven y desaparecen
    // del PDF, la impresión, la vista previa y el ODF. La copiamos para que
    // doc->resource() las cargue desde disco.
    out->setBaseUrl(src->baseUrl());
    mddiagram::markHiddenPreviews(src, out);
    mdmath::releaseStrays(out);  // lo que se haya escrito con el formato de una fórmula

    // Normaliza el TAMAÑO de la fuente por defecto a un cuerpo estándar. El zoom de
    // interfaz se aplica agrandando la fuente del editor (editor->setFont), y clone()
    // copia esa fuente aumentada como fuente por defecto del documento: sin esto, el
    // zoom de PANTALLA se colaría en la impresión, el PDF y las exportaciones
    // (HTML/ODF/EPUB), que saldrían con una letra desproporcionada. Se conserva la
    // familia y demás atributos; los encabezados usan pasos relativos
    // (FontSizeAdjustment), así que reescalan proporcionalmente solos. DOCX y LaTeX
    // no pasan por aquí: llevan sus propios tamaños fijos. 11 pt = cuerpo estándar,
    // igual que el estilo Normal del DOCX.
    constexpr qreal kExportBodyPointSize = 11.0;
    QFont df = out->defaultFont();
    df.setPointSizeF(kExportBodyPointSize);
    out->setDefaultFont(df);

    bakeHighlighting(src, out);  // conserva el color del código (overlay -> char format)
    if (selection.hasSelection()) {
        const auto inTable = [out](int position) {
            QTextCursor at(out);
            at.setPosition(position);
            return at.currentTable() != nullptr;
        };
        if (inTable(selection.anchor()) || inTable(selection.position())) {
            // Unas celdas no se pueden recortar: Qt extiende a la tabla entera lo que se borre.
            QTextCursor cells(out);
            cells.setPosition(selection.anchor());
            cells.setPosition(selection.position(), QTextCursor::KeepAnchor);
            auto *part = new QTextDocument;
            part->setBaseUrl(out->baseUrl());
            part->setDefaultFont(out->defaultFont());
            QTextCursor(part).insertFragment(cells.selection());
            delete out;
            out = part;
        } else {
            keepOnly(out, selection.selectionStart(), selection.selectionEnd());
        }
    }
    mdhtml::removeDefinitions(out);
    mdresource::guardImages(out);
    // El borde de las tablas es del color del tema: con uno oscuro, en el papel no se vería.
    const QList<QTextFrame *> frames = out->rootFrame()->childFrames();
    for (QTextFrame *frame : frames)
        if (auto *table = qobject_cast<QTextTable *>(frame);
            table && table->format().cellSpacing() < 0) {
            QTextTableFormat format = table->format();
            format.setBorderBrush(mdtypography::paperBorder());
            table->setFormat(format);
        }
    mddiagram::removePlaceholders(out);  // después de lo anterior, que va por posiciones
    bakeLinkColor(out);
    mdescape::clearMarks(out);
    // Los tabuladores del código, en espacios: cada formato los trata a su manera, o no los trata.
    for (QTextCursor tab = out->find(QStringLiteral("\t")); !tab.isNull();
         tab = out->find(QStringLiteral("\t"), tab))
        if (tab.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || tab.blockFormat().hasProperty(QTextFormat::BlockCodeFence))
            tab.insertText(QStringLiteral("    "), tab.charFormat());
    QTextCursor c(out);
    struct MathEdit { int start; int end; bool isObject; QString tex; QTextCharFormat cleared; };
    QList<MathEdit> edits;
    for (QTextBlock b = out->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid())
                continue;
            QTextCharFormat cf = frag.charFormat();
            if (!cf.boolProperty(mdmath::IsMathProperty))
                continue;
            if (cf.objectType() == mdmath::MathObjectType) {
                edits.append({frag.position(), frag.position() + frag.length(), true,
                              cf.property(mdmath::MathTexProperty).toString(), mdlink::linkOnly(cf)});
            } else {
                cf.clearProperty(mdmath::IsMathProperty);
                cf.clearProperty(mdmath::MathTexProperty);
                cf.clearProperty(mdmath::MathBlockProperty);
                cf.clearProperty(mdmath::MathIdProperty);
                edits.append({frag.position(), frag.position() + frag.length(), false,
                              QString(), cf});
            }
        }
    }
    std::sort(edits.begin(), edits.end(),
              [](const MathEdit &a, const MathEdit &b) { return a.start > b.start; });
    for (const MathEdit &e : edits) {
        c.setPosition(e.start);
        c.setPosition(e.end, QTextCursor::KeepAnchor);
        if (!e.isObject) {
            c.setCharFormat(e.cleared);
            continue;
        }
        c.removeSelectedText();
        QTextCharFormat base;
        base.setFontItalic(true);  // convención tipográfica de las matemáticas
        c.setPosition(e.start);
        for (const mdmath::MathRun &r : mdmath::renderTexAsRuns(mdmath::singleLine(e.tex), base)) {
            QTextCharFormat format = r.fmt;
            format.merge(e.cleared);  // el enlace en el que esté
            c.insertText(r.text, format);
        }
    }

    mdanchor::exportLinkTargets(out);
    mdanchor::exportNames(out);

    if (keepFontSizes)
        return out;

    // Qt hornea un tamaño de fuente ABSOLUTO en los runs de código (inline y
    // bloque): setMarkdown les fija `FontPointSize` = el tamaño por defecto AL
    // IMPORTAR, que con el zoom de interfaz es el tamaño de pantalla. Normalizar
    // solo el defaultFont (arriba) no los toca, así que saldrían más grandes (o más
    // pequeños) que el cuerpo. Se quita ese tamaño absoluto para que hereden el
    // cuerpo normalizado (conservando la familia monospace y el color). Es el único
    // formato con tamaño absoluto: los encabezados usan pasos relativos
    // (FontSizeAdjustment) y el resto hereda el defaultFont.
    // Recogidos antes de cambiar nada: al quedar iguales, dos trozos se unen, y recorrerlos a la vez
    // cerraba el programa.
    struct Sized { int start; int end; QTextCharFormat cleared; };
    QList<Sized> sized;
    for (QTextBlock b = out->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid() || !frag.charFormat().hasProperty(QTextFormat::FontPointSize))
                continue;
            QTextCharFormat cleared = frag.charFormat();
            cleared.clearProperty(QTextFormat::FontPointSize);
            sized.append({frag.position(), frag.position() + frag.length(), cleared});
        }
    }
    for (const Sized &s : std::as_const(sized)) {
        c.setPosition(s.start);
        c.setPosition(s.end, QTextCursor::KeepAnchor);
        c.setCharFormat(s.cleared);
    }
    return out;
}

void bakeImageResources(QTextDocument *doc)
{
    if (!doc)
        return;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid() || !frag.charFormat().isImageFormat())
                continue;
            const QString name = frag.charFormat().toImageFormat().name();
            if (name.isEmpty())
                continue;
            // resource() resuelve por baseUrl y deja el resultado en la caché; se
            // re-registra como recurso explícito, que clone() sí copia.
            const QVariant res = doc->resource(QTextDocument::ImageResource, QUrl(name));
            if (res.isValid())
                doc->addResource(QTextDocument::ImageResource, QUrl(name), res);
            // La que falta la busca Qt al pintar en el directorio de trabajo, y sale otra que se
            // llame igual. Se le da el icono que pondría si tampoco estuviera ahí.
            if (decodedImage(name, doc).isNull())
                doc->addResource(QTextDocument::ImageResource, QUrl(name),
                                 QImage(QStringLiteral(":/qt-project.org/styles/commonstyle/"
                                                       "images/file-16.png")));
        }
    }
}

void clampImagesToWidth(QTextDocument *doc, qreal maxWidth, qreal dpiScale, qreal maxHeight)
{
    if (!doc || maxWidth <= 0 || dpiScale <= 0)
        return;
    // La maqueta multiplica por `dpiScale` TODOS los tamaños al pintar en el
    // dispositivo: tanto el intrínseco de la imagen como un width/height explícito
    // del formato (que Qt trata como «px de pantalla»). Por eso el tope se traduce
    // a unidades de formato; fijar aquí píxeles de dispositivo saldría re-escalado
    // otra vez y la imagen quedaría gigante.
    const qreal maxFormatWidth = maxWidth / dpiScale;
    const qreal maxFormatHeight = maxHeight / dpiScale;
    // Lo que va a medir, o nulo si no se puede saber (remota/ilegible). Con una sola medida
    // fijada, la otra sale de la proporción.
    const auto sizeOf = [doc](const QTextImageFormat &fmt) {
        QSizeF size(fmt.width(), fmt.height());
        if (size.width() > 0 && size.height() > 0)
            return size;
        const QSizeF own = decodedImage(fmt.name(), doc).size();
        if (own.isEmpty())
            return QSizeF(qMax(0.0, size.width()), qMax(0.0, size.height()));
        if (size.width() > 0)
            return QSizeF(size.width(), size.width() * own.height() / own.width());
        if (size.height() > 0)
            return QSizeF(size.height() * own.width() / own.height(), size.height());
        return own;
    };
    // Recoge primero y aplica después: cambiar formatos no mueve texto, pero no
    // conviene editar mientras se itera sobre los fragmentos.
    struct Clamp { int start; int length; QTextImageFormat fmt; };
    QList<Clamp> clamps;
    mdimagefit::ColumnNeeds columns;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid() || !frag.charFormat().isImageFormat())
                continue;
            QTextImageFormat fmt = frag.charFormat().toImageFormat();
            const QSizeF size = sizeOf(fmt);
            if (size.width() <= 0)
                continue;
            const qreal room = mdimagefit::availableWidth(
                b, maxFormatWidth, size.width(),
                [&sizeOf](const QTextImageFormat &other) { return sizeOf(other).width(); },
                &columns);
            qreal scale = qMin(1.0, qMax(1.0, room) / size.width());
            if (maxFormatHeight > 0 && size.height() * scale > maxFormatHeight)
                scale = maxFormatHeight / size.height();
            if (scale >= 1.0)
                continue;

            // Solo la anchura: si la altura estaba en automático, sigue en
            // automático y la proporción se conserva sola; si estaba fijada, se
            // reescala con el mismo factor.
            if (fmt.height() > 0)
                fmt.setHeight(fmt.height() * scale);
            fmt.setWidth(size.width() * scale);
            clamps.append({frag.position(), frag.length(), fmt});
        }
    }
    QTextCursor cursor(doc);
    cursor.beginEditBlock();  // una sola maqueta, no una por imagen
    for (const Clamp &c : clamps) {
        cursor.setPosition(c.start);
        cursor.setPosition(c.start + c.length, QTextCursor::KeepAnchor);
        cursor.setCharFormat(c.fmt);
    }
    cursor.endEditBlock();
}

void paintDocumentPage(QPainter *painter, QTextDocument *doc, const QRectF &pageBody)
{
    if (!painter || !doc)
        return;
    // Tinta del texto que NO lleva color propio: negra, como el papel espera. No
    // vale `QTextDocument::drawContents`, que pinta con la paleta de la APLICACIÓN
    // (ver la nota de la cabecera): con un tema oscuro el cuerpo salía impreso en
    // el color de texto del tema sobre el blanco del papel.
    QAbstractTextDocumentLayout::PaintContext ctx;
    ctx.palette.setColor(QPalette::Text, Qt::black);
    ctx.palette.setColor(QPalette::WindowText, Qt::black);  // el de las rayas
    // Algo más de un punto menos: si no, se pintaría también lo que empieza justo en la hoja siguiente,
    // o a un punto de ella (ver pageAt), y de una imagen queda una raya.
    ctx.clip = pageBody.adjusted(0, 0, 0, -1.25);
    painter->save();
    painter->setClipRect(pageBody, Qt::IntersectClip);
    doc->documentLayout()->draw(painter, ctx);
    painter->restore();
}

bool isCompletePdf(const QString &path)
{
    QFile file(path);
    const qint64 size = QFileInfo(path).size();
    if (size <= 0 || !file.open(QIODevice::ReadOnly))
        return false;
    file.seek(qMax<qint64>(0, size - 64));
    return file.read(64).trimmed().endsWith("%%EOF");
}

namespace {

// Lo que en pantalla se arregla desplazándose y en el papel no: las líneas de código y las
// palabras muy largas se parten. Y Qt lleva a la resolución de la impresora las letras, las
// listas y los márgenes de arriba y abajo, pero no los de los lados: a 1200 ppp se quedaban en
// nada, y las citas perdían la sangría.
void fitBlocksToPaper(QTextDocument *doc, qreal dpiScale)
{
    QTextOption option = doc->defaultTextOption();
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    doc->setDefaultTextOption(option);
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        QTextBlockFormat format = b.blockFormat();
        format.setNonBreakableLines(false);
        format.setLeftMargin(format.leftMargin() * dpiScale);
        format.setRightMargin(format.rightMargin() * dpiScale);
        QTextCursor(b).setBlockFormat(format);
    }
}

// El hueco del texto en el papel: 2 cm por cada lado, o los márgenes elegidos si son mayores.
QRectF bodyOnPaper(const QPrinter &printer)
{
    const QRectF paper = printer.paperRect(QPrinter::DevicePixel);
    const QRectF printable = printer.pageRect(QPrinter::DevicePixel);
    // En una hoja muy pequeña, dos centímetros serían media hoja.
    const qreal x = qMin(printer.logicalDpiX() * 2.0 / 2.54, paper.width() / 6);
    const qreal y = qMin(printer.logicalDpiY() * 2.0 / 2.54, paper.height() / 6);
    return printable.intersected(paper.adjusted(x, y, -x, -y));
}

// Una línea de texto del documento, con lo que ocupa a lo alto.
struct PaperLine {
    QTextBlock block;
    qreal top;
    qreal bottom;
};

// Las líneas con algo que ver, también las de las celdas.
QList<PaperLine> visibleLines(const QTextDocument *doc)
{
    QList<PaperLine> out;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextLayout *layout = b.layout();
        // Sin líneas no está colocado, y preguntar su sitio cerraría el programa: pasa a partir de unas
        // 690 hojas, donde Qt deja de maquetar.
        if (!b.isVisible() || layout->lineCount() == 0
            || (b.length() <= 1 && !b.textList()
                && !b.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth)))
            continue;
        const qreal top = doc->documentLayout()->blockBoundingRect(b).top();
        for (int i = 0; i < layout->lineCount(); ++i) {
            const QTextLine line = layout->lineAt(i);
            out.append({b, top + line.y(), top + line.y() + line.height()});
        }
    }
    return out;
}

// ¿Quedaría la línea partida si una hoja empezara en `y`?
bool isCutAt(const PaperLine &line, qreal y)
{
    return line.top < y - 1 && line.bottom > y + 1;
}

// Qt reparte las líneas de una celda entre las hojas como si estuviera alineada arriba, y luego la baja
// para centrarla: las que caían al final de una hoja quedaban cortadas. Esas celdas van arriba,
// que no cambia la altura de las filas.
void raiseCutCells(QTextDocument *doc, qreal pageHeight)
{
    QList<std::pair<QTextTable *, int>> cut;  // la tabla y una posición de la celda
    for (const PaperLine &line : visibleLines(doc)) {
        if (!isCutAt(line, std::ceil((line.top + 1) / pageHeight) * pageHeight))
            continue;
        // También las celdas en las que esté su tabla, que la bajan con ellas.
        const QTextCursor cursor(line.block);
        for (QTextFrame *f = cursor.currentFrame(); f; f = f->parentFrame()) {
            auto *table = qobject_cast<QTextTable *>(f);
            if (!table)
                continue;
            const int at = table->cellAt(line.block.position()).firstPosition();
            if (!cut.contains(std::pair(table, at)))
                cut.append({table, at});
        }
    }
    QTextCursor edit(doc);
    edit.beginEditBlock();  // una sola maqueta, no una por celda
    for (const auto &[table, at] : std::as_const(cut)) {
        QTextTableCell cell = table->cellAt(at);
        QTextCharFormat format = cell.format();
        if (format.verticalAlignment() == QTextCharFormat::AlignMiddle
            || format.verticalAlignment() == QTextCharFormat::AlignBottom) {
            format.setVerticalAlignment(QTextCharFormat::AlignTop);
            cell.setFormat(format);
        }
    }
    edit.endEditBlock();
}

}  // namespace

// A qué altura del documento empieza cada hoja, y al final, dónde acaba la última. Qt redondea la
// hoja en la que está (QFixed solo tiene 64 partes), y a menos de 1/128 del final cree que ya es la
// siguiente: el párrafo empieza ahí, con su primera línea cortada entre las dos. Esa línea va entera en la
// segunda: su hoja empieza un poco antes, en el margen. No si así se cortara otra línea.
QList<qreal> pageTops(const QTextDocument *doc, qreal pageHeight, int pages)
{
    QList<qreal> tops;
    for (int page = 0; page <= pages; ++page)
        tops << page * pageHeight;
    const QList<PaperLine> lines = visibleLines(doc);
    QHash<int, qreal> earlier;
    for (const PaperLine &line : lines) {
        // Una línea vacía no se ve, y la que Qt deja tras una tabla está encima de su última fila: no
        // entran en `lines`.
        const int next = int((line.top + 1) / pageHeight) + 1;
        const qreal end = next * pageHeight;
        if (next < pages && isCutAt(line, end) && end - line.top < pageHeight / 64
            && !QTextCursor(line.block).currentTable())
            earlier[next] = qMin(line.top, earlier.value(next, line.top));
    }
    for (const PaperLine &line : lines) {
        const auto it = earlier.constFind(int((line.top + 1) / pageHeight) + 1);
        if (it != earlier.cend() && isCutAt(line, *it))
            earlier.erase(it);
    }
    for (auto it = earlier.cbegin(); it != earlier.cend(); ++it)
        tops[it.key()] = it.value();
    return tops;
}

namespace {

// En qué hoja, desde 1, está una altura. Lo que queda a menos de un punto de la siguiente es ya de ella.
int pageAt(qreal y, const QList<qreal> &tops)
{
    return int(std::upper_bound(tops.cbegin(), tops.cend(), y + 1) - tops.cbegin());
}

// Un párrafo que empieza en una hoja y sigue en otra.
struct Continued {
    QTextBlock block;
    QPointF origin;       // el de su maqueta, en el documento
    bool behind = false;  // ¿hay algún fondo detrás?
};

// Los párrafos que Qt pintaría en una hoja con líneas que son de la anterior, por hojas: al menos pinta la
// última, tapada por el recorte, y en un PDF ese texto está dos veces para quien lo copia, lo
// busca o lo escucha.
QHash<int, QList<Continued>> continuedBlocks(const QTextDocument *doc, const QList<qreal> &tops)
{
    QHash<int, QList<Continued>> out;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextLayout *layout = b.layout();
        if (!b.isVisible() || layout->lineCount() == 0
            || b.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
            continue;
        const QPointF origin = doc->documentLayout()->blockBoundingRect(b).topLeft();
        const QRectF lines = layout->boundingRect().translated(origin);
        // Donde acaba la primera línea: hasta ahí, el número o la viñeta los tiene que pintar Qt.
        const QTextLine line = layout->lineAt(0);
        const int first = pageAt(origin.y() + line.y() + line.height() - 2, tops);
        const int last = pageAt(lines.bottom(), tops);
        if (first >= last)
            continue;
        bool behind = doc->rootFrame()->frameFormat().background().style() != Qt::NoBrush;
        bool repeated = false;
        const QTextCursor cursor(b);
        for (QTextFrame *f = cursor.currentFrame(); f && f != doc->rootFrame(); f = f->parentFrame()) {
            behind = behind || f->frameFormat().background().style() != Qt::NoBrush;
            if (auto *table = qobject_cast<QTextTable *>(f)) {
                const QTextTableCell cell = table->cellAt(b.position());
                behind = behind || cell.format().background().style() != Qt::NoBrush;
                // La cabecera la repite Qt en cada hoja: ahí sí tiene que salir.
                repeated = repeated || cell.row() < table->format().headerRowCount();
            }
        }
        if (repeated)
            continue;
        for (int page = first + 1; page <= last; ++page)
            out[page] << Continued{b, origin, behind};
    }
    return out;
}

// Lo que se ve de `part` en la franja `pageBody`. El número o la viñeta quedaron en la primera hoja.
void paintContinued(QPainter *painter, const Continued &part, const QRectF &pageBody)
{
    const QTextLayout *layout = part.block.layout();
    painter->save();
    painter->setClipRect(pageBody, Qt::IntersectClip);
    const QBrush background = part.block.blockFormat().background();
    if (background.style() != Qt::NoBrush)
        painter->fillRect(layout->boundingRect().translated(part.origin), background);
    for (int i = 0; i < layout->lineCount(); ++i) {
        const QTextLine line = layout->lineAt(i);
        const qreal top = part.origin.y() + line.y();
        if (top + line.height() > pageBody.top() + 1 && top < pageBody.bottom() - 1)
            line.draw(painter, part.origin);
    }
    painter->restore();
}

// Qt deja de maquetar al llegar a esta altura (QFIXED_MAX), y lo que falte no sale: a 1200 ppp son unas
// 690 hojas. Con menos resolución caben más, así que se baja antes de empezar, según lo que se calcula
// que ocupará el documento. El texto y las líneas siguen siendo vectores: en un PDF no se nota.
void fitResolution(QPrinter *printer, const QTextDocument *doc)
{
    constexpr qreal kMaxHeight = 8388607.0;
    constexpr int kMinResolution = 150;
    constexpr qreal kMargin = 2.0;  // interlineado, letra de los títulos, palabras que no parten
    const QFontMetricsF fm(doc->defaultFont(), printer);
    const QRectF body = bodyOnPaper(*printer);
    const qreal charsPerLine = qMax<qreal>(1.0, body.width() / qMax<qreal>(1.0, fm.averageCharWidth()));
    qreal height = 0.0;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        const QString text = block.text();
        height += (std::floor(text.size() / charsPerLine) + 2.0 + text.count(QChar::LineSeparator))
                  * fm.height() * kMargin;
        height += text.count(QChar::ObjectReplacementCharacter) * body.height();
    }
    int resolution = printer->resolution();
    while (height > kMaxHeight && resolution / 2 >= kMinResolution) {
        resolution /= 2;
        height /= 2.0;
    }
    if (resolution != printer->resolution())
        printer->setResolution(resolution);
}

}  // namespace

void paintPaginated(QPrinter *printer, QTextDocument *doc, bool footerPageNumbers)
{
    if (!printer || !doc)
        return;
    fitResolution(printer, doc);
    const QRectF printable = printer->pageRect(QPrinter::DevicePixel);
    QRectF body = bodyOnPaper(*printer);
    // Franja del pie: dos alturas de línea de la fuente por defecto (aire + texto). Va en el
    // margen; solo le quita sitio al texto si ahí no cabe.
    const QFontMetricsF fm(doc->defaultFont(), printer);
    const qreal footerH = footerPageNumbers ? fm.height() * 2.0 : 0.0;
    body.setBottom(qMin(body.bottom(), printable.bottom() - footerH));
    body.setHeight(qMax<qreal>(1.0, body.height()));
    body = body.toRect();  // con decimales asomaría en una hoja el borde de la siguiente

    // La maqueta pinta una imagen sin tamaño explícito a razón de dpi del dispositivo / dpi
    // lógico de la pantalla (el «96» de qt_defaultDpi, salvo escritorios con otra densidad).
    const QScreen *screen = QGuiApplication::primaryScreen();
    const qreal screenDpi = screen ? screen->logicalDotsPerInchX() : 96.0;
    const qreal dpiScale = printer->logicalDpiX() / qMax<qreal>(1.0, screenDpi);
    // En la línea de la imagen hace falta algo más que la imagen: si no cabe, Qt la trocea.
    clampImagesToWidth(doc, body.width(), dpiScale,
                       qMax<qreal>(1.0, body.height() - 2 * fm.height()));
    fitBlocksToPaper(doc, dpiScale);

    // Métricas del dispositivo de impresión: la maqueta usa su DPI (como hace el
    // propio QTextDocument::print internamente).
    doc->documentLayout()->setPaintDevice(printer);
    doc->setDocumentMargin(0);  // los márgenes son los de la hoja
    doc->setPageSize(body.size());

    doc->pageCount();  // la maqueta entera, de una vez
    raiseCutCells(doc, body.height());
    const int pages = qMax(1, doc->pageCount());
    const QPageRanges ranges = printer->pageRanges();
    QList<int> wanted;
    for (int page = 1; page <= pages; ++page)
        if (ranges.isEmpty() || ranges.contains(page))
            wanted << page;
    if (wanted.isEmpty())
        return;

    const QList<qreal> tops = pageTops(doc, body.height(), pages);
    QHash<int, QList<Continued>> continued = continuedBlocks(doc, tops);

    QPainter painter(printer);
    if (!painter.isActive())
        return;
    painter.translate(body.topLeft() - printable.topLeft());  // el pintor parte de lo imprimible
    for (const int page : std::as_const(wanted)) {
        if (page != wanted.first())
            printer->newPage();
        painter.save();
        // La vista previa graba cada hoja y la repite en un pintor con la tinta del tema. El
        // negro es la de partida y no se grabaría: hay que llegar a él desde otra.
        painter.setPen(Qt::white);
        painter.setPen(Qt::black);
        // Contenido de la página: se desplaza su franja al origen y se recorta a
        // la altura del cuerpo (para que no invada el pie ni la página siguiente).
        const QRectF pageBody(0, tops.at(page - 1), body.width(), tops.at(page) - tops.at(page - 1));
        painter.save();
        painter.translate(0, -body.height() * (page - 1));
        // Lo que viene de la hoja anterior se pinta aquí, sin las líneas que ya han salido. Va lo
        // primero, para que el texto siga en orden, salvo que lo tapara el fondo de una tabla.
        QList<Continued> &parts = continued[page];
        for (Continued &part : parts) {
            part.block.setVisible(false);  // solo lo mira el dibujo: no recoloca nada
            if (!part.behind)
                paintContinued(&painter, part, pageBody);
        }
        paintDocumentPage(&painter, doc, pageBody);
        for (Continued &part : parts) {
            part.block.setVisible(true);
            if (part.behind)
                paintContinued(&painter, part, pageBody);
        }
        painter.restore();
        // Pie con el número de página, centrado bajo el cuerpo.
        if (footerPageNumbers) {
            painter.setFont(doc->defaultFont());
            painter.drawText(QRectF(0, body.height(), body.width(), footerH),
                             Qt::AlignHCenter | Qt::AlignVCenter,
                             mdprintdecor::pageNumberText(page, pages));
        }
        painter.restore();
    }
}

} // namespace mdexport
