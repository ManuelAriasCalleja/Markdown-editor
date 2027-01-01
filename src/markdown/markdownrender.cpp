/// \file
/// \brief Implementación del pipeline de carga de Markdown (protección y pasadas
///        de render de fórmulas, notas al pie y admoniciones).

#include "markdownrender.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextFragment>

#include "admonitions.h"
#include "blockseparators.h"
#include "charformatfix.h"
#include "codeblock.h"
#include "codespanfix.h"
#include "emphasis.h"
#include "fencescan.h"
#include "footnotes.h"
#include "htmlanchors.h"
#include "hardbreaks.h"
#include "linktargets.h"
#include "listprefix.h"
#include "literalescapes.h"
#include "mathblocks.h"
#include "nestedheadings.h"
#include "quotes.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "supsub.h"
#include "tableedit.h"
#include "tablescan.h"
#include "tasklist.h"

namespace {

// Las marcas que hayan caído en la dirección de un enlace o en los datos de una imagen, donde
// `find` no llega.
void removeMarksFromFormats(QTextDocument *doc)
{
    static const QRegularExpression re(QStringLiteral("[\\x{FDEA}]\\x{B7}|\\x{B7}[\\x{FDE8}]"));
    QList<QPair<QPair<int, int>, QTextCharFormat>> changes;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            QTextCharFormat format = fragment.charFormat();
            if (!format.isAnchor() && !format.isImageFormat())
                continue;
            bool changed = false;
            const QMap<int, QVariant> properties = format.properties();
            for (auto p = properties.cbegin(); p != properties.cend(); ++p) {
                if (p.value().typeId() != QMetaType::QString)
                    continue;
                QString value = p.value().toString();
                if (!value.contains(re))
                    continue;
                format.setProperty(p.key(), value.remove(re));
                changed = true;
            }
            if (changed)
                changes << qMakePair(qMakePair(fragment.position(), fragment.length()), format);
        }
    }
    QTextCursor c(doc);
    for (const auto &change : std::as_const(changes)) {
        c.setPosition(change.first.first);
        c.setPosition(change.first.first + change.first.second, QTextCursor::KeepAnchor);
        c.setCharFormat(change.second);
    }
}

// La barra que necesita `line`, ya sin su U+2029 del final, para no pasar a ser otra cosa: una raya, el subrayado
// de un título, una viñeta vacía o las rayas de una tabla. Con el separador detrás era texto.
QString withSignEscaped(QString line)
{
    static const QRegularExpression re(QStringLiteral(
        "^[ \\t>]*+(?:(?:[-*+]|\\d{1,9}[.)])[ \\t]++[ \\t>]*+)*(?:\\d{1,9}(?=[.)]$))?"
        "(?=(?:=+|[-*+]|[.)]|#{1,6}|([-*_])(?:[ \\t]*\\1){2,}|-+|(?=.*-)[|:][-|: \\t]*|-[-|: \\t]+)$)"));
    if (const QRegularExpressionMatch m = re.match(line); m.hasMatch())
        line.insert(m.capturedEnd(), QLatin1Char('\\'));
    return line;
}

// Para Qt un separador de párrafo de Unicode (U+2029) empieza otro bloque, hasta en medio de un elemento de
// lista, y para Markdown es una letra más. Al final de una línea no dice nada; en medio vale por un salto, como
// el separador de línea (U+2028).
QString withoutParagraphSeparators(const QString &markdown)
{
    if (!markdown.contains(QChar::ParagraphSeparator))
        return markdown;
    static const QRegularExpression endRe(QStringLiteral("[ \\t]*+(?:\\x{2029}[ \\t]*+)+$"));
    // Qué es cada línea se mira con una letra en su sitio, que es lo que son para Markdown.
    const QString read = QString(markdown).replace(QChar::ParagraphSeparator, QLatin1Char('x'));
    const QStringList readLines = read.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(readLines, nullptr, &places);
    const QList<int> columns = mdtablescan::columns(readLines);
    const QList<bool> formulas = mdmath::formulaLines(read, readLines);
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    const auto follows = [&places](qsizetype i) {
        const mdfence::Place &place = places.at(i);
        return place.afterText || place.deep || place.goesOn;
    };
    static const QRegularExpression emptyRe(QStringLiteral("^[ \\t>]*+(?:(?:[-*+]|\\d{1,9}[.)])[ \\t>]++)*$"));
    static const QRegularExpression itemRe(QStringLiteral("(?:[-*+]|\\d[.)])$"));
    static const QRegularExpression titleRe(QStringLiteral("^(?:-+|=+)[ \\t]*$"));
    static const QRegularExpression blankRe(QStringLiteral("^[ \\t\\x{2029}]*$"));
    const auto textOf = [](const QString &line) {
        static const QRegularExpression blanksRe(QStringLiteral("^[ \\t]+"));
        return line.mid(mdfence::quotePrefixLen(line)).remove(blanksRe);
    };
    QStringList out;
    QString start;  // lo que queda de la primera línea de un párrafo que solo llevaba el separador
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const bool joined = !start.isNull();
        if (joined) {
            static const QRegularExpression numberRe(QStringLiteral("^(\\d{1,9})([.)][ \\t])"));
            const QString rest = textOf(line);
            if (blankRe.match(rest).hasMatch())
                continue;
            line = start + QString(rest).replace(numberRe, QStringLiteral("\\1\\\\2"));  // no abría una lista
            start = QString();
        }
        const QRegularExpressionMatch end = endRe.match(line);
        if (end.hasMatch()) {
            const mdfence::Place &place = places.at(i);
            // En un código, los espacios de delante son suyos.
            const bool code = place.kind == mdfence::LineKind::Code || indented.at(i);
            line.truncate(code ? line.indexOf(QChar::ParagraphSeparator) : end.capturedStart());
            // Sin nada detrás, cerraría la valla: se queda con un separador que Qt no toma por otro bloque.
            if (place.kind == mdfence::LineKind::Code && mdfence::fenceOf(textOf(line)).bare)
                line += QChar::LineSeparator;
            const bool text = place.kind == mdfence::LineKind::Text && !indented.at(i) && !place.html
                              && !formulas.at(i) && columns.at(i) == 0;
            // Sola en su línea no acababa el párrafo, y una línea en blanco sí.
            if (text && follows(i) && line.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty())
                continue;
            // Y si era la primera, sin ella lo de debajo podría no ser ya de su cita o de su elemento.
            const QString before = lines.at(i).left(lines.at(i).indexOf(QChar::ParagraphSeparator));
            qsizetype next = i + 1;
            while (next < lines.size() && follows(next) && blankRe.match(textOf(lines.at(next))).hasMatch())
                ++next;
            if (text && !joined && next < lines.size() && follows(next) && emptyRe.match(before).hasMatch()
                && !titleRe.match(textOf(lines.at(next))).hasMatch()) {
                start = before.trimmed().isEmpty() ? QStringLiteral("") : before;
                if (start.endsWith(QLatin1Char('>')))
                    start += QLatin1Char(' ');
                continue;
            }
            // `- ` con el separador detrás es un elemento, sin nada que se vea.
            const bool item = end.capturedView().front() != QChar::ParagraphSeparator
                              && place.inner > place.content && itemRe.match(line).hasMatch();
            if (text && (joined || !place.deep) && !item)
                line = withSignEscaped(line);
            // Pegado a un párrafo de su mismo sitio, un elemento vacío sería texto, o el subrayado de un título.
            if (text && item && i > 0 && places.at(i - 1).kind == mdfence::LineKind::Text
                && places.at(i - 1).quotes == place.quotes && places.at(i - 1).inner == place.content)
                out << mdfence::blankLine(line.left(mdfence::quotePrefixLen(line)));
            // Lo que con el separador detrás era una barra sería un salto forzado, y al revés los dos espacios.
            if (text && !line.isEmpty()) {
                qsizetype bars = 0;
                while (bars < line.size() && line.at(line.size() - 1 - bars) == QLatin1Char('\\'))
                    ++bars;
                if (bars % 2 == 1)
                    line += QLatin1Char('\\');
                else if (bars == 0 && end.captured().endsWith(QLatin1String("  ")))
                    line += QLatin1String("  ");
            }
        }
        out << line.replace(QChar::ParagraphSeparator, QChar::LineSeparator);
    }
    return out.join(QLatin1Char('\n'));
}

}  // namespace

QString mdrender::protect(const QString &source)
{
    const QString markdown = withoutParagraphSeparators(source);
    // Notas al pie primero, luego fórmulas; el super/subíndice después (sus `^`/`~`
    // no interfieren con `$`/`[^id]`, y así sus centinelas ya no se ven como delimitadores).
    // Los encabezados anidados antes que nada, mientras las líneas son las del usuario. Las
    // barras de escape, cuando las de las fórmulas ya están a salvo; y lo último, el código en
    // línea, que para entonces incluye las fórmulas.
    // Las definiciones, entre medias: una viñeta que solo tenga una puede llevar debajo otro bloque.
    // Y los avisos, antes que todo lo que mire qué hay debajo del marcador.
    const QString split = mdadmonition::protect(mdseparator::splitItemBlocks(markdown));
    const QString gathered = mdlink::gatherDefinitions(mdfootnote::separateEdges(split));
    QString out = mdmath::protectMath(
        mdfootnote::protectFootnotes(mdnestedheading::protect(
            mdlink::protect(
                mdquote::protect(mdhtml::protect(
                    gathered == split ? split : mdseparator::splitItemBlocks(gathered)))))));
    out = mdcodespan::joinLines(out);
    out = mdcodeblock::joinContinuations(out);  // con las fórmulas ya en una sola línea
    out = mdemphasis::protect(mdsupsub::protect(mdescape::protect(out)));
    out = mdseparator::protectItemCode(out);
    out = mdtablescan::protect(mdcodeblock::protectAdjacentFences(out));
    out = mdseparator::trimLoneMarkers(mdhardbreak::protect(mdlistprefix::protectLoose(out)));
    out = mdseparator::joinBlankLines(out, true);  // las que hayan puesto las demás, también

    // Qt toma por metadatos, y descarta, lo que haya entre un `---` inicial y el siguiente.
    // Los metadatos de verdad ya los ha separado DocumentIo: aquí son dos rayas, con texto
    // del usuario entre ellas. La línea en blanco hace que no los reconozca.
    if (out.startsWith(QLatin1String("---")))
        out.prepend(QLatin1Char('\n'));

    // Salto de línea final: RODEO a un fallo de Qt, no una preferencia de estilo.
    // `QTextDocument::setMarkdown` **mata el proceso** en Windows (0xC0000005:
    // escritura fuera de rango en QUtf8::convertFromUnicode, vía
    // QTextMarkdownImporter) con un documento que empieza y acaba por una regla
    // temática `---` sin salto de línea final. El caso mínimo son seis
    // caracteres —`---\n\n---`— y basta un `\n` al final para esquivarlo. Que no
    // es cosa nuestra lo demuestra `tools/qtmdrepro`, que enlaza solo Qt y
    // revienta igual. Lo cazó tst_roundtripfuzz (caso 281), pero NO es entrada
    // sintética: cualquier `.md` que cierre con `---` sin salto final tumbaba el
    // editor al abrirlo.
    //
    // **Arreglado aguas arriba**: cae en Qt 6.8.2 y pasa en 6.9.3 y 6.10.3
    // (barrido de versiones en el job `qt-version-sweep`). El rodeo se queda
    // mientras se soporte Qt 6.8 o anterior; para retirarlo, ver a `qtmdrepro`
    // dejar de caer en el CI de Windows.
    //
    // Va aquí porque `protect()` es el embudo por el que pasa TODO lo que se
    // carga (DocumentIo::load, loadFromString y MainWindow::setBodyMarkdown), y
    // es inocuo por construcción: un salto de línea al final no cambia la
    // semántica del Markdown ni, por tanto, el documento resultante.
    if (!out.endsWith(QLatin1Char('\n')))
        out += QLatin1Char('\n');
    return out;
}

void mdrender::load(QTextDocument *doc, const QString &markdown)
{
    doc->setMarkdown(protect(markdown), kMarkdownFeatures);
    renderPasses(doc);
}

void mdrender::renderPasses(QTextDocument *doc)
{
    if (!doc)
        return;
    // Las tres pasadas reformatean fragmentos por todo el documento. Agruparlas en
    // un único edit block evita que cada una provoque un re-trazado intermedio
    // (parpadeo visible al cargar un archivo grande) y las fusiona en un solo undo.
    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    mdseparator::removeStrayCellBlocks(doc);
    mdtable::applyMarks(doc);  // antes de vaciar los rellenos, que son sus marcas
    mdquote::render(doc);  // las tablas ya dicen en qué cita están
    mdadmonition::applyMarks(doc);
    mdseparator::clearItemFillers(doc);
    removeMarksFromFormats(doc);
    mdlistprefix::renderLoose(doc);  // la señal va delante de lo que tenga el elemento
    mdhtml::render(doc);
    mdhardbreak::render(doc);
    mdemphasis::renderStrong(doc);  // mdlink quita las señales que queden
    mdlink::render(doc);
    mdescape::render(doc);
    mdemphasis::render(doc);
    mdcodespan::unescapeCellPipes(doc);
    mdcodeblock::numberFences(doc);
    mdnestedheading::render(doc);
    mdtask::clearStrayMarkers(doc);
    mdlistprefix::separateLists(doc, true);  // con las citas numeradas y sin rellenos
    // Antes que las demás: reponer el formato de carácter que el importador de Qt deja
    // mal (encabezados cortados tras un span, tamaño de código clavado). Va primero
    // para que las demás pasadas partan del formato bueno: los runs de una fórmula
    // heredan el del code span protegido, que en un encabezado ya viene arreglado.
    mdcharfix::apply(doc);
    mdmath::renderMathInDocument(doc);
    mdfootnote::renderFootnotesInDocument(doc);
    mdadmonition::renderAdmonitionsInDocument(doc);
    mdsupsub::renderInDocument(doc);
    mdanchor::renderInDocument(doc);
    cursor.endEditBlock();
}

void mdrender::setMarkdownWithExtensions(QTextEdit *editor, const QString &markdown)
{
    if (!editor)
        return;
    // document()->setMarkdown (no editor->setMarkdown) para poder fijar las
    // features (NoHTML); el QTextEdit refleja el documento igual.
    editor->document()->setMarkdown(protect(markdown), kMarkdownFeatures);
    renderPasses(editor->document());
}

QString mdrender::imageAltFallback(const QString &destination)
{
    QString path = destination;
    if (path.startsWith(QLatin1Char('<')) && path.endsWith(QLatin1Char('>')))
        path = path.mid(1, path.size() - 2);
    const QString name = QFileInfo(path).completeBaseName();
    return name.isEmpty() ? QStringLiteral("imagen") : name;
}

QString mdrender::encodedPath(const QString &path)
{
    QString out = path;
    out.replace(QLatin1Char('%'), QLatin1String("%25"));
    out.replace(QLatin1Char('#'), QLatin1String("%23"));
    out.replace(QLatin1Char('?'), QLatin1String("%3F"));
    return out;
}

QString mdrender::linkDestination(const QString &destination)
{
    QString dest = destination;
    // Un `<`/`>` dentro de la propia ruta rompería el envoltorio `<...>`: se codifica.
    if (dest.contains(QLatin1Char('<')) || dest.contains(QLatin1Char('>'))) {
        dest.replace(QLatin1String("<"), QLatin1String("%3C"));
        dest.replace(QLatin1String(">"), QLatin1String("%3E"));
    }
    if (dest.contains(QLatin1Char(' ')) || dest.contains(QLatin1Char('('))
        || dest.contains(QLatin1Char(')')))
        dest = QLatin1Char('<') + dest + QLatin1Char('>');
    return dest;
}

QString mdrender::imageMarkdown(const QString &destination, const QString &alt)
{
    QString text = alt.isEmpty() ? imageAltFallback(destination) : alt;
    // Una barra al final escaparía el corchete. La de `\|` ya es de la celda de una tabla.
    static const QRegularExpression backslashRe(QStringLiteral("\\\\(?!\\|)"));
    text.replace(backslashRe, QStringLiteral("\\\\"));
    text.replace(QLatin1String("["), QLatin1String("\\["));  // cerrarían el rótulo
    text.replace(QLatin1String("]"), QLatin1String("\\]"));
    return QStringLiteral("![%1](%2)").arg(text, linkDestination(destination));
}
