/// \file
/// \brief Implementación de mdmath: scanning del Markdown e integración de fórmulas con el QTextDocument.

#include "mathblocks.h"
#include "mathlayout.h"  // needsTwoDLayout
#include "blockseparators.h"
#include "codeblock.h"
#include "codespanfix.h"
#include "emphasis.h"
#include "fencescan.h"
#include "hardbreaks.h"
#include "linktargets.h"
#include "literalescapes.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "signs.h"
#include "tablescan.h"

#include <QChar>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include <algorithm>
#include <atomic>
#include <functional>

namespace mdmath {

namespace {

using CodeRanges = QList<mdcodespan::Range>;

// El final del código en línea que ocupa `pos`, o `pos` si ahí hay texto.
qsizetype pastCode(const CodeRanges &code, qsizetype pos)
{
    const auto next = std::upper_bound(
        code.begin(), code.end(), pos,
        [](qsizetype at, const mdcodespan::Range &range) { return at < range.start; });
    return next == code.begin() ? pos : std::max(pos, std::prev(next)->end);
}

// La siguiente posición en la que mirar tras `pos`, si ahí no hay un signo que cuente: se saltan
// lo escapado y el código. Si lo hay, `pos`.
qsizetype pastOpaque(const QString &text, const CodeRanges &code, qsizetype pos)
{
    if (text.at(pos) == QLatin1Char('`'))
        if (const qsizetype end = pastCode(code, pos); end > pos)
            return end;
    return text.at(pos) == QLatin1Char('\\') ? pos + 2 : pos;
}

// ¿Puede abrir el `$` de `i` una fórmula en línea que cierre antes de `end`?
bool opensInlineMath(const QString &text, qsizetype i, qsizetype end)
{
    if (i + 2 >= end || text.at(i + 1).isSpace() || text.at(i + 1) == QLatin1Char('$'))
        return false;
    for (qsizetype j = i + 1; j < end; ++j) {
        if (text.at(j) == QLatin1Char('\\'))
            ++j;
        else if (text.at(j) == QLatin1Char('$') && !text.at(j - 1).isSpace())
            return true;
    }
    return false;
}

// Lo que hay entre los `$` de dos precios (`$5-$10`, `US$5 y US$10`, `$5/$10`), si al segundo le
// sigue una cifra.
bool isBetweenPrices(const QString &content)
{
    static const QRegularExpression re(QStringLiteral(
        "^\\d[\\d.,]*(?:(?:\\s*\\p{L}+)*\\s*[-–—/~,;:+&]|\\s*\\p{L}*(?:\\s+\\p{L}+){2,}"
        "|(?<=[.,])\\s+\\p{L}+)$"));
    return re.match(content).hasMatch();
}

// Dónde está el `$` que cierra la fórmula en línea que abre el de `start`, o -1.
qsizetype inlineEnd(const QString &text, const CodeRanges &code, qsizetype start, qsizetype end)
{
    const qsizetype first = start + 1;
    if (first >= end || text.at(first).isSpace() || text.at(first) == QLatin1Char('$'))
        return -1;
    bool command = false;
    for (qsizetype j = first; j < end;) {
        if (const qsizetype next = pastOpaque(text, code, j); next > j) {
            command = command
                      || (text.at(j) == QLatin1Char('\\') && j + 1 < end && text.at(j + 1).isLetter());
            j = next;
            continue;
        }
        if (text.at(j) != QLatin1Char('$')) {
            ++j;
            continue;
        }
        qsizetype run = 1;
        while (j + run < end && text.at(j + run) == QLatin1Char('$'))
            ++run;
        const bool spaced = text.at(j - 1).isSpace();
        if (run > 1) {
            // Un `$$` no se cruza: es de otra fórmula. Pegadas, `$a$$b$` son dos en línea, y
            // `$a$$$b$$` una en línea y otra de bloque.
            if (spaced || run > 3)
                return -1;
            // Al guardar, las líneas del párrafo serán una: cuenta lo que haya en las demás.
            qsizetype last = end;
            if (run == 2 && end < text.size() && text.at(end) == QLatin1Char('\n'))
                last = text.indexOf(QLatin1String("\n\n"), end);
            return run == 3 || opensInlineMath(text, j + 1, last < 0 ? text.size() : last) ? j : j + 1;
        }
        if (spaced) {
            // Tras un espacio no puede cerrar, pero sí abrir: lo de antes era un precio. Con una
            // orden de TeX por medio no lo es, y como texto se guardaría con otra barra.
            if (!command)
                return -1;
            ++j;
            continue;
        }
        if (j + 1 < end && text.at(j + 1).isDigit() && isBetweenPrices(text.mid(first, j - first)))
            return -1;
        return j;
    }
    return -1;
}

// El primer `$$` desde `from`, o -1.
qsizetype blockEnd(const QString &text, const CodeRanges &code, qsizetype from, qsizetype end)
{
    for (qsizetype j = pastCode(code, from); j + 1 < end;) {
        if (const qsizetype next = pastOpaque(text, code, j); next > j)
            j = next;
        else if (text.at(j) == QLatin1Char('$') && text.at(j + 1) == QLatin1Char('$'))
            return j;
        else
            ++j;
    }
    return -1;
}

// Lo que lleva una línea por estar en citas y listas.
QString containerPrefix(const QString &line)
{
    static const QRegularExpression re(
        QStringLiteral("^(?:[ \\t]|>|[-*+](?=[ \\t])|\\d{1,9}[.)](?=[ \\t]))*"));
    return re.match(line).captured();
}

// La línea sin sus primeras `level` marcas de cita.
QString withoutQuotes(const QString &line, qsizetype level)
{
    qsizetype start = 0;
    for (; level > 0; --level) {
        qsizetype i = start;
        while (i < line.size() && line.at(i).isSpace())
            ++i;
        if (i >= line.size() || line.at(i) != QLatin1Char('>'))
            break;
        start = i + 1;
        if (start < line.size() && line.at(start) == QLatin1Char(' '))
            ++start;
    }
    return line.mid(start);
}

// El texto, línea a línea, con lo que hace falta saber de cada una.
struct Source {
    const QString &text;
    QStringList lines;
    QList<qsizetype> starts;
    QList<int> columns;    // de la tabla en la que está
    QList<bool> fenced;    // de un bloque vallado o de HTML
    QList<bool> indented;  // de código sangrado
    QList<bool> goesOn;    // del mismo párrafo que la de antes
    QList<int> quotes;     // en cuántas citas está
    CodeRanges code;
};

// Lo de dentro de unos `$$`, sin sus órdenes ni el texto que lleven (`\text{si no}`).
QString withoutCommands(QString content)
{
    static const QRegularExpression textRe(QStringLiteral(
        "\\\\(?:text\\w*|math\\w+|mbox|operatorname|begin|end|tag|label)\\*?\\s*\\{[^{}]*\\}|(?<!\\\\)%.*"));
    static const QRegularExpression commandRe(QStringLiteral("\\\\(?:\\p{L}+|.)"));
    for (qsizetype size = -1; size != content.size();) {
        size = content.size();
        content.replace(textRe, QStringLiteral("{}"));
    }
    return content.replace(commandRe, QStringLiteral("{}"));
}

// Varias palabras seguidas, como en una frase.
const QRegularExpression &wordsRe()
{
    static const QRegularExpression re(
        QStringLiteral("(?<!\\p{L})(?:\\p{L}{2,}[,;:]?[ \\t\\n]+\\p{L}{3}|\\p{L}{3,}[,;:]?[ \\t\\n]+\\p{L}{2}"
                       "|\\p{L}{3,}\\.(?:\\s|$))"));
    return re;
}

// Lo que no lleva una frase y casi cualquier fórmula sí.
const QRegularExpression &mathSignRe()
{
    static const QRegularExpression re(QStringLiteral("[\\\\^_=+*<>{}|≤≥≠≈∈→×·∑∫]|[\\d\\p{L})] ?/ ?[\\d\\p{L}(]"));
    return re;
}

// Lo que hay entre dos `$$` de una misma línea de texto que no tienen que ver (`kill $$ para el proceso
// y $$`). Solo vale si no están uno al principio y otro al final. Pegado a los dos es una fórmula.
bool isProse(const QString &content)
{
    static const QRegularExpression spacedRe(QStringLiteral("^\\s.*\\p{L}{4}.*\\s$"),
                                             QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression tightRe(QStringLiteral("^[^\\s,.;:)].*\\S\\z"),
                                            QRegularExpression::DotMatchesEverythingOption);
    // Un menos, unos paréntesis, una cifra o una letra griega pueden ser de una frase, pero de una larga.
    static const QRegularExpression maybeRe(
        QStringLiteral("[^\\p{L}\\p{M}\\s,.;:?¿¡\"'«»“”‘’–—…]|'(?!\\p{L})|(?<!\\p{L})\\p{L} ?:"
                       "|(?<!\\p{L})[\\x{370}-\\x{3FF}](?!\\p{L})"));
    static const QRegularExpression wordRe(QStringLiteral("(?<!\\p{L})\\p{L}{2,}"));
    if (content.contains(maybeRe) && content.count(wordRe) < 5)
        return false;
    return !content.contains(mathSignRe()) && !tightRe.match(content).hasMatch()
           && (content.contains(wordsRe()) || spacedRe.match(content).hasMatch());
}

// ¿Son una fórmula dos `$$` con algo entre medias que podría ser otro bloque? Pueden no tener que ver
// (el PID de una shell). `placed`: cada uno está donde se suele poner; `alone`: el primero, además, solo
// en su línea; `opens`: el segundo podría ser el que abre una fórmula.
bool isFormulaApart(const QString &content, bool placed, bool alone, bool opens)
{
    static const QRegularExpression commandRe(
        QStringLiteral("\\\\\\p{L}|\\^|(?<![\\p{L}_])\\p{L}_[\\w{]"));
    static const QRegularExpression signRe(QStringLiteral("[\\\\^_=]"));
    static const QRegularExpression wordRe(QStringLiteral("\\p{L}{3}"));
    static const QRegularExpression termRe(QStringLiteral("[\\p{L}\\d]"));
    const QString bare = withoutCommands(content);
    if (bare.contains(QLatin1Char('$'))
        || (bare.contains(wordsRe()) && !(alone && content.contains(signRe))))
        return false;
    return placed || content.contains(commandRe) || (!opens && !bare.contains(wordRe) && content.contains(mathSignRe())
               && content.contains(termRe));
}

// ¿Es la línea texto que sigue al del párrafo de antes?
bool followsText(const Source &source, qsizetype index)
{
    static const QRegularExpression itemRe(QStringLiteral("^[ \\t>]*(?:[-*+]|\\d{1,9}[.)])[ \\t]"));
    const auto isText = [&source](qsizetype i) {
        if (i < 0 || i >= source.lines.size() || source.fenced.at(i))
            return false;
        const QString &line = source.lines.at(i);
        return !QStringView{line}.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty();
    };
    return isText(index - 1) && isText(index) && !itemRe.match(source.lines.at(index)).hasMatch();
}

// ¿Empieza un párrafo la línea `from` y lo acaba la `to`? Dentro de uno, dónde caiga un `$$` en su línea
// depende de por dónde la haya partido el guardado.
bool isParagraph(const Source &source, qsizetype from, qsizetype to)
{
    return source.columns.at(from) > 0 || (!followsText(source, from) && !followsText(source, to + 1));
}

// ¿Abre el `$$` solo de esa línea una fórmula que se cierra, sin líneas en blanco, con otro igual?
bool opensBelow(const Source &source, qsizetype index)
{
    for (qsizetype i = index + 1; i < source.lines.size(); ++i) {
        const QStringView line = QStringView{source.lines.at(i)}.mid(mdfence::quotePrefixLen(source.lines.at(i))).trimmed();
        if (line.isEmpty())
            return false;
        if (line == QLatin1String("$$"))
            return i > index + 1;
    }
    return false;
}

// Dónde se cierra, más abajo, el `$$` de `at`, que está en la línea `index`; o -1. Una fórmula no
// pasa de un bloque a otro: dos `$$` sueltos en párrafos distintos son texto.
qsizetype multilineEnd(const Source &source, qsizetype index, qsizetype at)
{
    static const QRegularExpression headingRe(QStringLiteral("^[ >]*#{1,6}[ \\t]"));
    static const QRegularExpression itemRe(QStringLiteral("^[ \\t>]*(?:[-*+]|\\d{1,9}[.)])[ \\t]"));
    static const QRegularExpression markerRe(QStringLiteral("[-*+\\d]"));
    static const QRegularExpression emphasisRe(QStringLiteral("^[*_~]*$"));
    const QString &line = source.lines.at(index);
    const QString prefix = containerPrefix(line);
    const qsizetype column = at - source.starts.at(index);
    const qsizetype level = prefix.count(QLatin1Char('>'));
    // La columna de la viñeta. En las demás líneas del elemento, la de su sangría.
    const qsizetype marker = std::max(prefix.lastIndexOf(markerRe), prefix.size() - 2);
    // Unas marcas de énfasis delante solo lo son si se cierran detrás del otro `$$`.
    const QString marks = line.mid(prefix.size(), column - prefix.size()).trimmed();
    bool first = emphasisRe.match(marks).hasMatch();
    if (first && !marks.isEmpty()) {
        const qsizetype close = source.text.indexOf(QLatin1String("$$"), at + 2);
        const qsizetype end = close < 0 ? -1 : source.text.indexOf(QLatin1Char('\n'), close);
        first = close >= 0 && QStringView{source.text}.mid(close + 2, end < 0 ? -1 : end - close - 2).trimmed() == marks;
    }
    const bool alone = QStringView{line}.mid(column + 2).trimmed().isEmpty();
    if (!first && headingRe.match(line).hasMatch())
        return -1;
    bool blank = false;
    bool items = false;  // ¿alguna línea podría ser otro elemento de la lista? (`- b`)
    bool indented = false;
    bool deeper = false;  // ¿hay alguna línea en una cita de más adentro?
    for (qsizetype i = index + 1; i < source.lines.size(); ++i) {
        const QString &next = source.lines.at(i);
        if (source.fenced.at(i) || source.columns.at(i) > 0
            || (source.indented.at(i) && !first && !alone))
            return -1;
        indented = indented || (source.indented.at(i) && !first);
        const qsizetype quotes =
            QStringView{next}.left(mdfence::quotePrefixLen(next)).count(QLatin1Char('>'));
        // Ni de un bloque de HTML, que aquí puede ir ya disfrazado.
        if (next.contains(mdsigns::kRawBlock))
            return -1;
        deeper = deeper || quotes > level;
        if (withoutQuotes(next, level).trimmed().isEmpty()) {
            if (quotes < level)
                return -1;
            blank = true;
            continue;
        }
        if ((quotes < level && (blank || !source.goesOn.at(i)))
            || (quotes > level && (!first || followsText(source, index)))
            || (blank && headingRe.match(next).hasMatch()))
            return -1;
        // Una cita a la izquierda del elemento de lista no está en él.
        if (quotes > level && prefix.contains(markerRe) && containerPrefix(next).indexOf(QLatin1Char('>')) < prefix.size())
            return -1;
        const QRegularExpressionMatch match = itemRe.match(next);
        const bool item = match.hasMatch() && marker >= 0 && next.indexOf(markerRe) <= marker;
        if (item && next.at(next.indexOf(markerRe)).isDigit())
            return -1;
        items = items || item;
        const qsizetype start = source.starts.at(i);
        const qsizetype end = start + next.size();
        const qsizetype close = blockEnd(source.text, source.code, start, end);
        if (close < 0)
            continue;
        const QString content = source.text.mid(at + 2, close - at - 2);
        // Las `>` de las citas no son de la fórmula.
        QString bare = level > 0 ? QString(content).remove(QLatin1Char('>')) : content;
        const bool starts = containerPrefix(next).size() == close - start;
        if (starts && quotes > level)  // otro suelto, en una cita de dentro
            return -1;
        const bool last =
            emphasisRe.match(source.text.mid(close + 2, end - close - 2).trimmed()).hasMatch();
        if (!blank && !items && deeper && bare.remove(QLatin1Char('>')).trimmed().isEmpty())
            return -1;
        if (!blank && !items)
            return alone || (first && last && isParagraph(source, index, i))
                           || !isProse(bare)
                       ? close : -1;
        if ((blank && items) || (item && starts) || (!first && bare.trimmed().isEmpty())
            || (deeper && QString(content).remove(QLatin1Char('>')).trimmed().isEmpty()))
            return -1;
        const bool placed = first ? alone || last : alone && starts && !indented && !items;
        // Cada uno solo en su línea son los de una fórmula, diga lo que diga, salvo que el segundo sea el
        // que abre la de debajo.
        if (first && alone && starts && last && !items && !opensBelow(source, i))
            return close;
        return isFormulaApart(content, placed, first && alone, starts) ? close : -1;
    }
    return -1;
}

// ¿Es una fórmula en línea lo que hay entre un `$` y otro de más abajo? Más exigente que dentro de una línea,
// donde siempre se ha leído como una: dos precios de un párrafo no lo son.
bool isWrappedFormula(const QString &content)
{
    static const QRegularExpression priceRe(QStringLiteral("^\\d.*\\p{L}{3}"));
    static const QRegularExpression plainPriceRe(QStringLiteral("^\\d[\\d.,]*(?:\\s|$)"));
    static const QRegularExpression wordRe(QStringLiteral("\\p{L}{3}"));
    static const QRegularExpression foreignRe(QStringLiteral("(?<!\\\\)%|\""));  // un comentario, o una orden de shell
    static const QRegularExpression sentenceRe(QStringLiteral("^[,.;:)!?]"));
    const QString bare = withoutCommands(content);
    // Un `)` de más es de lo de fuera, salvo que cierre un intervalo (`[0, 1)`).
    const auto isBalanced = [&bare](const QString &opening, const QString &closing) {
        int open = 0;
        for (const QChar c : bare) {
            open += opening.contains(c) ? 1 : closing.contains(c) ? -1 : 0;
            if (open < 0)
                return false;
        }
        return open == 0;
    };
    if (!(isBalanced(QStringLiteral("("), QStringLiteral(")")) || isBalanced(QStringLiteral("(["), QStringLiteral(")]")))
        || content.contains(foreignRe) || content.contains(sentenceRe) || bare.contains(wordsRe())
        || bare.contains(priceRe))
        return false;
    return content.contains(mathSignRe()) || (!bare.contains(wordRe) && !bare.contains(plainPriceRe));
}

// Dónde se cierra, en otra línea del mismo párrafo, la fórmula en línea que abre el `$` de `at`, o -1. El ajuste
// del texto a un ancho las parte. `content` es lo de dentro en una línea, sin lo que lleve cada una por su sitio.
qsizetype wrappedEnd(const Source &source, qsizetype index, qsizetype at, QString *content)
{
    const QString &text = source.text;
    const int level = source.quotes.at(index);
    QString found;
    for (qsizetype i = index, from = at + 1;; ++i) {
        const QString &line = source.lines.at(i);
        const qsizetype end = source.starts.at(i) + line.size();
        qsizetype bars = 0;
        for (qsizetype j = from; j < end; ++j) {
            const QChar c = text.at(j);
            if (c == QLatin1Char('`'))
                return -1;
            if (c == QLatin1Char('$') && bars % 2 == 0) {
                // Pegado a una cifra o a una llave es una variable (`${HOME}`).
                const QChar after = j + 1 < text.size() ? text.at(j + 1) : QChar();
                if (i == index || j == from || text.at(j - 1).isSpace() || after.isDigit()
                    || after == QLatin1Char('$') || after == QLatin1Char('{'))
                    return -1;
                found += QStringView{text}.mid(from, j - from);
                // Si además abre una en su línea, lo de arriba puede ser un `$` suelto.
                // Y pegado a una letra (`$(n - 1)$th`), si dentro no hay palabras.
                static const QRegularExpression wordRe(QStringLiteral("\\p{L}{2}"));
                if (!isWrappedFormula(found) || (after.isLetter() && withoutCommands(found).contains(wordRe))
                    || (found.at(0).isDigit() && inlineEnd(text, source.code, j, end) >= 0))
                    return -1;
                *content = found;
                return j;
            }
            bars = c == QLatin1Char('\\') ? bars + 1 : 0;
        }
        // Un salto forzado, otro bloque o una tabla.
        if (from == end || text.at(from).isSpace() || bars % 2 == 1 || line.endsWith(QLatin1String("  "))
            || i + 1 >= source.lines.size() || !source.goesOn.at(i + 1) || source.fenced.at(i + 1)
            || source.indented.at(i + 1) || source.columns.at(i + 1) > 0)
            return -1;
        found += QStringView{text}.mid(from, end - from).trimmed();
        found += QLatin1Char(' ');
        const QString &next = source.lines.at(i + 1);
        from = source.starts.at(i + 1) + mdfence::quotePrefixLen(next, level);
        while (from < text.size() && (text.at(from) == QLatin1Char(' ') || text.at(from) == QLatin1Char('\t')))
            ++from;
    }
}

// Mira las líneas de `text`, que tiene que seguir existiendo mientras se use.
Source sourceOf(const QString &text)
{
    Source source{text, text.split(QLatin1Char('\n')), {}, {}, {}, {}, {}, {}, mdcodespan::inlineCode(text)};
    const QStringList &lines = source.lines;
    source.columns =
        text.contains(QLatin1Char('|')) ? mdtablescan::columns(lines) : QList<int>(lines.size(), 0);
    QList<mdfence::Place> places;
    source.indented = mdfence::indentedCode(lines, nullptr, &places);
    for (qsizetype i = 0; i < lines.size(); ++i)
        source.indented[i] = source.indented.at(i) || places.at(i).startsCode;
    qsizetype offset = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        source.starts << offset;
        source.goesOn << places.at(i).goesOn;
        source.quotes << places.at(i).quotes;
        source.fenced << (places.at(i).kind != mdfence::LineKind::Text || places.at(i).html);
        offset += lines.at(i).size() + 1;
    }
    return source;
}

// Las fórmulas de `source`, por orden, hasta la primera que empiece donde diga `last`.
QList<Span> formulasIn(const Source &source, const std::function<bool(qsizetype)> &last = nullptr)
{
    QList<Span> spans;
    const QString &text = source.text;
    const QStringList &lines = source.lines;
    const auto add = [&](qsizetype start, qsizetype end, bool block, const QString &content) {
        spans.append({int(start), int(end - start), block, content});
    };
    qsizetype i = 0;  // sigue en la línea en la que acabe una fórmula o un código de varias
    for (qsizetype index = 0; index < lines.size(); ++index) {
        const QString &line = lines.at(index);
        const qsizetype start = source.starts.at(index);
        const qsizetype end = start + line.size();
        if (source.fenced.at(index) || source.indented.at(index) || i >= end)
            continue;
        if (!line.contains(QLatin1Char('$'))) {
            if (line.contains(QLatin1Char('`')))  // un código puede acabar en otra línea
                i = std::max(i, pastCode(source.code, end));
            continue;
        }
        i = std::max(i, start);
        // Una fórmula no pasa de una celda a otra. Pero si la fila tiene más barras de las que
        // le tocan, las de más son de una: `$|x|$` se guardaba sin escaparlas.
        const int columns = source.columns.at(index);
        const QStringView row = QStringView{line}.mid(mdfence::quotePrefixLen(line));
        const QList<qsizetype> bars = columns > 0 && mdtablescan::cellCount(row) <= columns
                                          ? mdtablescan::bars(line)
                                          : QList<qsizetype>();
        // Una línea puede llevar muchos `$$`.
        const QString prefix = line.contains(QLatin1String("$$")) ? containerPrefix(line) : QString();
        while (i < end) {
            if (const qsizetype next = pastOpaque(text, source.code, i); next > i) {
                i = next;
                continue;
            }
            if (text.at(i) != QLatin1Char('$')) {
                ++i;
                continue;
            }
            const auto bar = std::upper_bound(bars.begin(), bars.end(), i - start);
            const qsizetype limit = bar == bars.end() ? end : start + *bar;
            if (i + 1 >= limit || text.at(i + 1) != QLatin1Char('$')) {
                qsizetype close = inlineEnd(text, source.code, i, limit);
                QString content = close >= 0 ? text.mid(i + 1, close - i - 1) : QString();
                if (close < 0 && columns == 0)
                    close = wrappedEnd(source, index, i, &content);
                if (close >= 0) {
                    add(i, close + 1, false, content);
                    if (last && last(i))
                        return spans;
                }
                i = std::max(i, close) + 1;
                continue;
            }
            qsizetype close = blockEnd(text, source.code, i + 2, limit);
            if (close == i + 2) {
                i += 4;  // `$$$$` es texto
                continue;
            }
            if (close >= 0 && isProse(text.mid(i + 2, close - i - 2))) {
                static const QRegularExpression edgeRe(QStringLiteral("^(?:#{1,6}(?:\\s|$))?\\s*([*_~]*)$"));
                const qsizetype from =
                    columns > 0 ? line.lastIndexOf(QLatin1Char('|'), i - start) + 1 : prefix.size();
                const qsizetype bound = columns > 0 ? line.indexOf(QLatin1Char('|'), close - start) : -1;
                const qsizetype until = bound < 0 ? limit : start + bound;
                const QStringView ahead = QStringView{line}.mid(from, i - start - from).trimmed();
                const QRegularExpressionMatch before = edgeRe.matchView(ahead.left(20));
                if (!isParagraph(source, index, index) || ahead.size() > 20 || !before.hasMatch()
                    || QStringView{text}.mid(close + 2, until - close - 2).trimmed() != before.capturedView(1)) {
                    i += 2;
                    continue;
                }
            }
            if (close < 0 && columns == 0)  // en una celda no caben varias líneas
                close = multilineEnd(source, index, i);
            if (close < 0) {
                i += 2;
                continue;
            }
            QString content = text.mid(i + 2, close - i - 2);
            // Las `>` de la cita en la que está no son de la fórmula.
            if (const qsizetype level = prefix.count(QLatin1Char('>'));
                level > 0 && content.contains(QLatin1Char('\n'))) {
                QStringList parts = content.split(QLatin1Char('\n'));
                for (qsizetype part = 1; part < parts.size(); ++part)
                    parts[part] = withoutQuotes(parts.at(part), level);
                content = parts.join(QLatin1Char('\n'));
            }
            add(i, close + 2, true, content);
            if (last && last(i))
                return spans;
            i = close + 2;
        }
    }
    return spans;
}

} // namespace

QList<Span> findMath(const QString &text)
{
    return text.contains(QLatin1Char('$')) ? formulasIn(sourceOf(text)) : QList<Span>();
}

// Ocupa el sitio de los saltos de línea dentro del contenido de una fórmula
// multilínea. Inline-code de Markdown no puede llevar `\n`, así
// que sustituimos los saltos por este char (que Qt deja como texto opaco) y
// los restauramos al extraer el TeX en renderMathInDocument.
static constexpr QChar kNewlinePlaceholder = mdsentinel::kMathNewline;

QList<bool> formulaLines(const QString &markdown, const QStringList &lines)
{
    QList<bool> out(lines.size(), false);
    if (!markdown.contains(QLatin1String("$$")))
        return out;
    const QList<Span> spans = findMath(markdown);
    auto span = spans.cbegin();
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        // Las de una línea que ha partido el ajuste van en un párrafo, que se lee como los demás.
        while (span != spans.cend() && (!span->block || span->start + span->length <= start))
            ++span;
        out[i] = span != spans.cend() && span->start < start;
        start += lines.at(i).size() + 1;
    }
    return out;
}

QString protectMath(const QString &markdown)
{
    const QList<Span> spans = findMath(markdown);
    if (spans.isEmpty())
        return markdown;
    // Una tira de comillas invertidas de una longitud que no haya en el texto: si no, una suelta
    // de antes se cerraría con la de la fórmula.
    static const QRegularExpression ticksRe(QStringLiteral("`+"));
    QSet<qsizetype> used;
    QRegularExpressionMatchIterator ticks = ticksRe.globalMatch(markdown);
    while (ticks.hasNext())
        used.insert(ticks.next().capturedLength());
    int length = 2;
    while (used.contains(length))
        ++length;
    const QString fence(length, QLatin1Char('`'));
    QString out;
    out.reserve(markdown.size() + spans.size() * 4);
    int cur = 0;
    for (const Span &s : spans) {
        out += QStringView{markdown}.mid(cur, s.start - cur);
        QString content = s.content;
        // Codifica saltos para que el inline-code resultante quepa en una
        // sola línea de Markdown (requisito para que setMarkdown lo trate
        // como código en línea).
        content.replace(QLatin1Char('\n'), kNewlinePlaceholder);
        // Pegadas a otras, las comillas invertidas serían una sola tira.
        if (out.endsWith(QLatin1Char('`')))
            out += mdsentinel::kMathJoint;
        out += fence;
        out += mdsentinel::kMathSpan;  // esto es una fórmula, no código escrito así
        out += wrapTex(content, s.block);
        out += fence;
        cur = s.start + s.length;
        if (cur < markdown.size() && markdown.at(cur) == QLatin1Char('`'))
            out += mdsentinel::kMathJoint;
    }
    out += QStringView{markdown}.mid(cur);
    return out;
}

QString unprotectMath(const QString &markdown)
{
    // Patrón: `…` o ``…`` (ya no más, suficiente). El contenido debe empezar por la marca
    // que puso protectMath y `$`, y acabar por `$` (uno o dos). El cuerpo puede tener
    // espacios opcionales entre la valla y el primer `$` (Qt los puede introducir si el
    // contenido empezara/acabara por `).
    static const QRegularExpression re(
        QStringLiteral("(`{1,2})[ ]?[\\x{FDDA}](\\${1,2})([^`]*?)(\\${1,2})[ ]?\\1"));
    QString out;
    out.reserve(markdown.size());
    int last = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const QString open = m.captured(2);
        const QString close = m.captured(4);
        if (open != close) {
            // No es una fórmula bien formada: déjala como código.
            continue;
        }
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        out += open;
        out += m.captured(3);
        out += close;
        last = m.capturedEnd();
    }
    out += QStringView{markdown}.mid(last);
    out.remove(mdsentinel::kMathJoint);
    return out;
}

// ---------------------------------------------------------------------------
// Render dentro del QTextDocument (Nivel 1)
// ---------------------------------------------------------------------------

QTextCharFormat mathCharFormat(const QString &tex, bool block)
{
    QTextCharFormat fmt;
    fmt.setProperty(IsMathProperty, true);
    fmt.setProperty(MathTexProperty, tex);
    fmt.setProperty(MathBlockProperty, block);
    // Cursiva como señal visual de que es una fórmula (las matemáticas se
    // componen en cursiva por convención tipográfica). Sin monoespaciado: el
    // texto visible es Unicode, no inline-code.
    fmt.setFontItalic(true);
    return fmt;
}

QTextCharFormat mathObjectFormat(const QString &tex, bool block)
{
    QTextCharFormat fmt;
    fmt.setProperty(IsMathProperty, true);
    fmt.setProperty(MathTexProperty, tex);
    fmt.setProperty(MathBlockProperty, block);
    fmt.setObjectType(MathObjectType);
    return fmt;
}

bool sameFormula(const QTextCharFormat &a, const QTextCharFormat &b)
{
    return a.boolProperty(IsMathProperty) && b.boolProperty(IsMathProperty)
           && a.intProperty(MathIdProperty) == b.intProperty(MathIdProperty)
           && a.boolProperty(MathBlockProperty) == b.boolProperty(MathBlockProperty)
           && a.stringProperty(MathTexProperty) == b.stringProperty(MathTexProperty);
}

QString singleLine(const QString &tex)
{
    if (!tex.contains(QLatin1Char('\n')))
        return tex;
    const QString line = QString(tex).replace(QLatin1Char('\n'), QLatin1Char(' ')).trimmed();
    return line.isEmpty() ? QStringLiteral(" ") : line;
}

QList<MathRun> renderFormulaRuns(const QString &tex, bool block)
{
    // Cada fórmula lleva su número: dos iguales y pegadas comparten todo lo demás, y se
    // tomarían por una sola (que es lo único que se guardaba).
    static std::atomic<int> lastId{0};
    const int id = ++lastId;
    if (needsTwoDLayout(tex)) {
        // Fórmula 2D: un único «run» con el carácter objeto. Lo pinta el
        // QTextObjectInterface registrado (MathObject). Comparte IsMath/MathTex
        // con los runs inline, así que la serialización y la edición atómica lo
        // tratan igual (un grupo de un solo fragmento).
        QTextCharFormat fmt = mathObjectFormat(tex, block);
        fmt.setProperty(MathIdProperty, id);
        return { { QString(QChar::ObjectReplacementCharacter), fmt } };
    }
    QTextCharFormat fmt = mathCharFormat(tex, block);
    fmt.setProperty(MathIdProperty, id);
    const QString line = singleLine(tex);
    QList<MathRun> runs = renderTexAsRuns(line, fmt);
    // Una fórmula que no dibuja nada (`{}`, `\!`, un bloque por rellenar) tiene que estar en el
    // documento: sin un texto que la lleve, desaparecería del archivo.
    if (line.trimmed().isEmpty())
        return {{wrapTex(QStringLiteral(" "), block), fmt}};
    if (std::all_of(runs.begin(), runs.end(), [](const MathRun &run) { return run.text.isEmpty(); }))
        return {{line, fmt}};
    return runs;
}

bool normalizeInput(QString &tex, bool &block)
{
    tex = tex.trimmed();
    const QList<Span> written = findMath(tex);
    if (written.size() == 1 && written.first().length == tex.size()) {
        block = block || written.first().block;
        tex = written.first().content.trimmed();
    }
    if (tex.isEmpty())
        return false;
    if (!block)
        tex = singleLine(tex);
    const QString source = wrapTex(tex, block);
    const QList<Span> spans = findMath(source);
    return spans.size() == 1 && spans.first().length == source.size()
           && spans.first().block == block && spans.first().content == tex;
}

namespace {

// Helper: ¿el texto de un fragmento de inline-code es una fórmula que protegió
// protectMath? No basta con que tenga la forma `$tex$`: un documento que explica TeX lleva
// código escrito así, y convertido en fórmula perdía las comillas invertidas al guardar.
// Devuelve también el TeX original (con los saltos de línea restaurados).
bool inlineCodeIsMath(const QString &code, QString &tex, bool &isBlock)
{
    if (!code.startsWith(mdsentinel::kMathSpan))
        return false;
    const QString text = code.mid(1);
    if (text.size() < 3 || !text.startsWith(QLatin1Char('$')) || !text.endsWith(QLatin1Char('$')))
        return false;
    if (text.startsWith(QStringLiteral("$$")) && text.endsWith(QStringLiteral("$$"))) {
        if (text.size() < 5) return false;
        isBlock = true;
        tex = text.mid(2, text.size() - 4);
    } else {
        isBlock = false;
        tex = text.mid(1, text.size() - 2);
    }
    tex.replace(kNewlinePlaceholder, QLatin1Char('\n'));
    return !tex.isEmpty();
}

// Una sustitución pendiente sobre el documento. La lista se aplica en orden
// descendente por `start` para no invalidar las posiciones de las siguientes.
// Un Repl puede emitir varios runs consecutivos (una fórmula con super/sub se
// rinde como varios fragmentos contiguos compartiendo MathTex).
struct Repl {
    int start;
    int end;
    QList<MathRun> runs;
};

void applyReplacements(QTextDocument *doc, QList<Repl> repls)
{
    std::sort(repls.begin(), repls.end(),
              [](const Repl &a, const Repl &b) { return a.start > b.start; });
    QTextCursor c(doc);
    c.beginEditBlock();
    for (const Repl &r : repls) {
        c.setPosition(r.start);
        c.setPosition(r.end, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        for (const MathRun &run : r.runs)
            c.insertText(run.text, run.fmt);
    }
    c.endEditBlock();
}

// Recorre los grupos de fragmentos consecutivos con IsMathProperty que
// son de la misma fórmula. `callback` recibe (start, end, tex, isBlock) en
// coordenadas absolutas del documento.
template <typename Fn>
void forEachMathGroup(const QTextDocument *doc, Fn callback)
{
    int gStart = -1;
    int gEnd = -1;
    QString gTex;
    bool gBlock = false;
    QTextCharFormat gFormat;
    auto flush = [&] {
        if (gStart >= 0) {
            callback(gStart, gEnd, gTex, gBlock);
            gStart = -1;
        }
    };
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid())
                continue;
            const QTextCharFormat cf = frag.charFormat();
            if (!cf.boolProperty(IsMathProperty)) {
                flush();
                continue;
            }
            const QString tex = cf.property(MathTexProperty).toString();
            const bool isBlock = cf.boolProperty(MathBlockProperty);
            const int fs = frag.position();
            const int fe = fs + frag.length();
            // Agrupa si es contiguo al grupo abierto y de la misma fórmula.
            if (gStart >= 0 && gEnd == fs && sameFormula(gFormat, cf)) {
                gEnd = fe;
            } else {
                flush();
                gStart = fs; gEnd = fe; gTex = tex; gBlock = isBlock; gFormat = cf;
            }
        }
        flush();  // cambio de bloque cierra el grupo
    }
    flush();
}

// En un encabezado y en la primera fila de una tabla la negrita no es del autor.
bool isStructurallyBold(const QTextBlock &block)
{
    const QTextTable *table = QTextCursor(block).currentTable();
    return block.blockFormat().headingLevel() > 0
           || (table && table->cellAt(block.position()).row() == 0);
}

// El énfasis de una fórmula: el que traía del archivo (sus runs son cursiva, y no se puede leer de
// ellos) y el que se le haya puesto o quitado después.
int styleOfFormula(const QTextDocument *doc, int start)
{
    const QTextBlock block = doc->findBlock(start);
    QTextCursor c(block);
    c.setPosition(start + 1);
    QTextCharFormat format = c.charFormat();
    int style = format.intProperty(mdemphasis::StyleProperty);
    format.clearProperty(mdemphasis::StyleProperty);
    if (format.hasProperty(QTextFormat::FontWeight) && format.fontWeight() < QFont::DemiBold)
        style &= ~mdemphasis::Bold;
    if (format.hasProperty(QTextFormat::FontStrikeOut) && !format.fontStrikeOut())
        style &= ~mdemphasis::Strike;
    return style | (mdemphasis::styleOf(format, isStructurallyBold(block)) & ~mdemphasis::Italic);
}

} // namespace

void renderMathInDocument(QTextDocument *doc)
{
    QList<Repl> repls;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid())
                continue;
            const QTextCharFormat cf = frag.charFormat();
            // Si ya está renderizado, no se toca (idempotencia).
            if (cf.boolProperty(IsMathProperty))
                continue;
            if (!cf.fontFixedPitch())
                continue;
            QString tex;
            bool isBlock = false;
            if (!inlineCodeIsMath(frag.text(), tex, isBlock))
                continue;
            QList<MathRun> runs = renderFormulaRuns(tex, isBlock);
            const int style = mdemphasis::styleOf(cf, isStructurallyBold(b));
            for (MathRun &run : runs) {
                run.fmt.merge(mdlink::linkOnly(cf));
                if (style)
                    run.fmt.setProperty(mdemphasis::StyleProperty, style);
            }
            repls.append({frag.position(), frag.position() + frag.length(), runs});
        }
    }
    applyReplacements(doc, repls);
    for (const QChar mark : {mdsentinel::kMathJoint, mdsentinel::kMathSpan})
        for (QTextCursor c = doc->find(QString(mark)); !c.isNull(); c = doc->find(QString(mark), c))
            c.removeSelectedText();
}

// Qt los trata como texto opaco al serializar a Markdown (no los escapa), así que sirven
// como marcador estable que sobrevive a toMarkdown sin alteraciones.
static constexpr QChar kSentinelOpen = mdsentinel::kMathOpen;
static constexpr QChar kSentinelClose = mdsentinel::kMathClose;

QList<QPair<int, int>> mathGroupBounds(const QTextDocument *doc)
{
    QList<QPair<int, int>> result;
    forEachMathGroup(doc, [&](int s, int e, const QString &, bool) {
        result.append({s, e});
    });
    return result;
}

QTextCursor wholeFormulas(const QTextCursor &cursor)
{
    QTextCursor out = cursor;
    int start = cursor.selectionStart();
    int end = cursor.selectionEnd();
    const bool selection = cursor.hasSelection();
    const QList<QPair<int, int>> groups = mathGroupBounds(cursor.document());
    for (const auto &group : groups) {
        if (group.second <= start || group.first >= end + (selection ? 0 : 1))
            continue;
        if (!selection) {
            if (group.first < start)
                out.setPosition(group.second);
            return out;
        }
        start = std::min(start, group.first);
        end = std::max(end, group.second);
    }
    if (start == cursor.selectionStart() && end == cursor.selectionEnd())
        return out;
    const bool backwards = cursor.position() < cursor.anchor();
    out.setPosition(backwards ? end : start);
    out.setPosition(backwards ? start : end, QTextCursor::KeepAnchor);
    return out;
}

bool touchesFormula(const QTextCursor &cursor)
{
    const QList<QPair<int, int>> groups = mathGroupBounds(cursor.document());
    return std::any_of(groups.begin(), groups.end(), [&](const QPair<int, int> &group) {
        return group.first < cursor.selectionEnd() && group.second > cursor.selectionStart();
    });
}

QTextCharFormat plainFormat(const QTextCharFormat &format)
{
    return format.boolProperty(IsMathProperty) || format.objectType() != QTextFormat::NoObject
               ? QTextCharFormat()
               : format;
}

// Lo que hay en un grupo y no es de su fórmula: al escribir o pegar pegado a ella, el texto hereda
// su formato, y al guardar se perdía. `formula` es falso si de la fórmula no hay nada.
struct Strays {
    QString before;
    QString after;
    bool formula = true;
};

static Strays straysIn(const QString &text, const QString &tex, bool isBlock)
{
    QString expected;
    for (const MathRun &run : renderFormulaRuns(tex, isBlock))
        expected += run.text;
    if (text == expected)
        return {};
    if (const qsizetype at = text.indexOf(expected); at >= 0)
        return {text.left(at), text.mid(at + expected.size()), true};
    // Entera, pero con cosas por medio: van detrás.
    Strays strays;
    qsizetype found = 0;
    for (const QChar c : text) {
        if (found < expected.size() && c == expected.at(found))
            ++found;
        else
            (found == 0 ? strays.before : strays.after) += c;
    }
    if (found == expected.size())
        return strays;
    // Una fórmula a la que le falta algo sigue siéndolo; lo que no se le parece es texto.
    found = 0;
    for (const QChar c : expected)
        if (found < text.size() && text.at(found) == c)
            ++found;
    if (found == text.size())
        return {};
    return {text, QString(), false};
}

static QList<Repl> strayReplacements(const QTextDocument *doc)
{
    QList<Repl> repls;
    QTextBlock block;
    QString whole;  // el párrafo, una vez para todas sus fórmulas
    forEachMathGroup(doc, [&](int start, int end, const QString &tex, bool isBlock) {
        if (!block.isValid() || !block.contains(start)) {
            block = doc->findBlock(start);
            whole = block.text();
        }
        const QString text = whole.mid(start - block.position(), end - start);
        const Strays strays = straysIn(text, tex, isBlock);
        if (strays.formula && strays.before.isEmpty() && strays.after.isEmpty())
            return;
        QList<MathRun> runs;
        if (strays.formula) {
            runs = renderFormulaRuns(tex, isBlock);
            QTextCursor inside(block);
            inside.setPosition(start + 1);
            const QTextCharFormat link = mdlink::linkOnly(inside.charFormat());
            const int style = styleOfFormula(doc, start);
            for (MathRun &run : runs) {
                run.fmt.merge(link);
                if (style)
                    run.fmt.setProperty(mdemphasis::StyleProperty, style);
            }
        }
        if (!strays.before.isEmpty())
            runs.prepend({strays.before, QTextCharFormat()});
        if (!strays.after.isEmpty())
            runs.append({strays.after, QTextCharFormat()});
        repls.append({start, end, runs});
    });
    return repls;
}

bool hasStrays(const QTextDocument *doc)
{
    return !strayReplacements(doc).isEmpty();
}

void releaseStrays(QTextDocument *doc)
{
    if (const QList<Repl> repls = strayReplacements(doc); !repls.isEmpty())
        applyReplacements(doc, repls);
}

// Apunta en `loose` (y quita de la línea) los `$` del texto que abrirían una fórmula.
static void escapeSpans(QString &line, QList<int> &at, QList<int> &loose)
{
    for (bool changed = true; changed;) {
        changed = false;
        const QList<Span> spans = findMath(line);
        for (const Span &span : spans) {
            const int dollar = at.at(span.start);
            if (dollar < 0)
                continue;
            loose << dollar;
            at[span.start] = -1;
            line[span.start] = QLatin1Char('x');
            changed = true;
        }
    }
}

void escapeLooseDollars(QTextDocument *clone, const MathSentinelTable &table, QStringList &pieces)
{
    static const QHash<QChar, QString> written{
        {mdsentinel::kBoldOpen, QStringLiteral("**")}, {mdsentinel::kBoldClose, QStringLiteral("**")},
        {mdsentinel::kItalicOpen, QStringLiteral("*")}, {mdsentinel::kItalicClose, QStringLiteral("*")},
        {mdsentinel::kStrikeOpen, QStringLiteral("~~")}, {mdsentinel::kStrikeClose, QStringLiteral("~~")},
        {mdsentinel::kUnderlineOpen, QStringLiteral("_")}, {mdsentinel::kUnderlineClose, QStringLiteral("_")},
        {mdsentinel::kSupOpen, QStringLiteral("^")}, {mdsentinel::kSupClose, QStringLiteral("^")},
        {mdsentinel::kSubOpen, QStringLiteral("~")}, {mdsentinel::kSubClose, QStringLiteral("~")},
        {QChar::LineSeparator, QStringLiteral("  \n")}, {QLatin1Char('\\'), QStringLiteral("\\\\")}};
    QList<int> loose;
    QList<int> pairs;  // los `$` del texto en los párrafos en los que queda algún `$$`
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        const QTextBlockFormat format = b.blockFormat();
        if (!text.contains(QLatin1Char('$')) || format.nonBreakableLines()
            || format.hasProperty(QTextFormat::BlockCodeFence)
            || format.hasProperty(QTextFormat::BlockCodeLanguage))
            continue;
        // La línea como quedará en el archivo. Lo que ahí no es ni texto ni fórmula, con equis.
        QString line = QStringLiteral("x ");
        QList<int> at(line.size(), -1);  // de cada `$` del texto, su sitio en el documento
        QList<QPair<qsizetype, qsizetype>> formulas;
        for (qsizetype i = 0; i < text.size(); ++i) {
            const QChar c = text.at(i);
            at.resize(line.size(), -1);
            if (c == kSentinelOpen || c == mdsentinel::kCodeOpen) {
                const qsizetype end = text.indexOf(
                    c == kSentinelOpen ? kSentinelClose : mdsentinel::kCodeClose, i);
                const int index = QStringView{text}.mid(i + 1, end - i - 1).toInt();
                if (end < 0)
                    break;
                i = end;
                if (c != kSentinelOpen || index >= table.entries.size()) {
                    line += QLatin1Char('x');
                    continue;
                }
                const auto &entry = table.entries.at(index);
                const QString source = wrapTex(singleLine(entry.first), entry.second);
                formulas << qMakePair(line.size(), source.size());
                line += source;
            } else if (c == mdsentinel::kBackslash) {
                line += QLatin1Char('x');  // lo que escapa ya no cuenta
                ++i;
            } else if (const auto mark = written.constFind(c); mark != written.constEnd()) {
                line += mark.value();
            } else if (QStringLiteral("`|>~").contains(c) || mdsentinel::isMark(c)) {
                line += QLatin1Char('x');
            } else {
                if (c == QLatin1Char('$'))
                    at << b.position() + int(i);
                line += c;
            }
        }
        at.resize(line.size(), -1);
        for (bool changed = !formulas.isEmpty(); changed;) {
            changed = false;
            const QList<Span> spans = findMath(line);
            for (const auto &[start, length] : std::as_const(formulas)) {
                const qsizetype end = start + length;
                qsizetype from = start - 1;  // si no hay ninguna, el de al lado
                qsizetype to = end + 1;
                bool found = false;
                // Las que la tocan. Van en orden.
                auto span = std::partition_point(spans.cbegin(), spans.cend(), [start = start](const Span &s) {
                    return s.start + s.length <= start;
                });
                for (; span != spans.cend() && span->start < end; ++span) {
                    found = found || (span->start == start && span->length == length);
                    from = std::min(from, qsizetype(span->start));
                    to = std::max(to, qsizetype(span->start) + span->length);
                }
                for (qsizetype i = from; !found && i < std::min(to, line.size()); ++i) {
                    // Los que vayan seguidos, todos: con uno menos se emparejarían de otra manera.
                    for (; i < line.size() && at.at(i) >= 0; ++i) {
                        loose << at.at(i);
                        at[i] = -1;
                        line[i] = QLatin1Char('x');
                        found = changed = true;
                    }
                }
            }
        }
        // Y lo que se tecleó entre dos `$` y al reabrir sería una fórmula.
        escapeSpans(line, at, loose);
        // Unos `$$` con una frase dentro solo lo son si ocupan la línea entera.
        if (line.mid(2).startsWith(QLatin1String("$$"))) {
            QString own = line.mid(2);
            QList<int> ownAt = at.mid(2);
            escapeSpans(own, ownAt, loose);
            line.replace(2, own.size(), own);
            at = at.mid(0, 2) + ownAt;
        }
        // Unos `$$` pueden abrir en un párrafo y cerrar en otro: lo mira `escapePairs`.
        if (!line.contains(QLatin1String("$$")) || QTextCursor(b).currentTable())
            continue;
        // Todos: al escapar un `$$`, uno suelto de antes (`$5`) puede cerrarse con lo que quede de él.
        std::copy_if(at.cbegin(), at.cend(), std::back_inserter(pairs), [](int position) { return position >= 0; });
    }
    QList<QPair<int, QString>> marks;
    for (const int position : std::as_const(loose))
        marks << qMakePair(position, QString(mdsentinel::kBackslash));
    if (!pairs.isEmpty()) {
        for (const int position : std::as_const(pairs))
            marks << qMakePair(position, mdhtml::placeholder(pieces.size()));
        pieces << QString(mdsentinel::kNotFirst);
    }
    std::sort(marks.begin(), marks.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
    QTextCursor c(clone);
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada uno
    for (const auto &[position, mark] : std::as_const(marks)) {
        c.setPosition(position + 1);
        const QTextCharFormat format = c.charFormat();
        c.setPosition(position);
        c.insertText(mark, format);
    }
    c.endEditBlock();
}

// Cambia un signo del texto de `source`, que es `text`.
static void replaceSign(Source &source, QString &text, qsizetype at, QChar sign)
{
    const auto next = std::upper_bound(source.starts.cbegin(), source.starts.cend(), at);
    const qsizetype line = std::prev(next) - source.starts.cbegin();
    text[at] = sign;
    source.lines[line][at - source.starts.at(line)] = sign;
}

// Los signos de las etiquetas de un párrafo, tapados, como los encuentra `protectMath` al abrir: el `=` de
// un atributo haría pasar por una fórmula lo que hay entre dos `$$`.
static void hideTagSigns(Source &source, QString &text)
{
    for (const mdcodespan::Range &range : mdcodespan::outsideCode(text)) {
        const QString part = text.mid(range.start, range.end - range.start);
        if (!part.contains(QLatin1Char('<')))
            continue;
        const auto tags = mdhtml::markupIn(part);
        for (const auto &[start, length] : tags) {
            const auto next = std::upper_bound(source.starts.cbegin(), source.starts.cend(), range.start + start);
            if (source.fenced.at(std::prev(next) - source.starts.cbegin()))  // un bloque de HTML
                continue;
            for (qsizetype i = start + 1; i < start + length - 1; ++i)
                if (const QChar c = part.at(i); c.unicode() < 0x80 && !c.isLetterOrNumber() && !c.isSpace())
                    replaceSign(source, text, range.start + i, mdsigns::kSign);
        }
    }
}

QString escapePairs(const QString &markdown)
{
    const QString mark = QString(mdsentinel::kNotFirst) + QLatin1Char('$');
    if (!markdown.contains(mark))
        return markdown;
    // El texto como quedará: hay marcas de otros pasos que no van en el archivo.
    QString text;
    QList<qsizetype> places;  // de cada carácter (al final, de cada `$`), su sitio en `markdown`
    QSet<qsizetype> loose;    // los `$` señalados
    QString lineBreak;
    qsizetype nextBreak = mdhardbreak::next(markdown, 0, &lineBreak);
    for (qsizetype i = 0; i < markdown.size(); ++i) {
        const QChar c = markdown.at(i);
        if (i == nextBreak) {
            // `$…$` no pasa de una línea a otra. Tan adentro, la que empieza sigue siendo del párrafo.
            text += lineBreak + QString(4, QLatin1Char(' '));
            places.resize(text.size(), i);
            i += mdhardbreak::kMarkLength - 1;
            nextBreak = mdhardbreak::next(markdown, i + 1, &lineBreak);
        } else if (c == mdsentinel::kNotFirst) {
            loose << i + 1;
        } else if (c != mdsentinel::kWordGap) {
            text += c;
            places << i;
        }
    }
    // Las citas y las tablas que empiezan un elemento, como estarán al abrir. Los `$` no cambian de orden.
    if (text.contains(mdsentinel::kItemFiller)) {
        const QString opened = mdseparator::splitItemBlocks(mdseparator::joinItems(text));
        QList<qsizetype> moved(opened.size(), -1);
        for (qsizetype from = -1, to = -1; (to = opened.indexOf(QLatin1Char('$'), to + 1)) >= 0;) {
            from = text.indexOf(QLatin1Char('$'), from + 1);
            if (from < 0)
                break;
            moved[to] = places.at(from);
        }
        text = opened;
        places = moved;
    }
    QSet<qsizetype> escaped;
    if (text.count(QLatin1String("$$")) > 1) {
        // De uno en uno: escapar el primero cambia las parejas de las demás. No cambia de qué bloque es
        // cada línea, así que mirarlas una vez vale para todas las vueltas.
        Source source = sourceOf(text);
        hideTagSigns(source, text);
        constexpr int kRounds = 50;
        const auto isLoose = [&](qsizetype at) { return loose.contains(places.at(at)); };
        for (int round = 0;; ++round) {
            const QList<Span> spans = formulasIn(source, isLoose);
            if (spans.isEmpty() || !isLoose(spans.constLast().start))
                break;
            if (round == kRounds) {  // con tantos se tardaría mucho: los que quedan, a la vez
                escaped = loose;
                break;
            }
            const qsizetype start = spans.constLast().start;
            escaped << places.at(start);
            replaceSign(source, text, start, QLatin1Char('x'));
        }
    }
    QString out;
    for (qsizetype i = 0; i < markdown.size(); ++i) {
        if (escaped.contains(i))
            out += QLatin1Char('\\');
        if (markdown.at(i) != mdsentinel::kNotFirst)
            out += markdown.at(i);
    }
    return out;
}

void writeAsText(QTextDocument *clone)
{
    const auto isCode = [clone](int position) {
        return mdcodeblock::isCode(clone->findBlock(position).blockFormat());
    };
    const QList<QPair<int, int>> groups = mathGroupBounds(clone);
    if (std::none_of(groups.begin(), groups.end(),
                     [&](const QPair<int, int> &group) { return isCode(group.first); }))
        return;
    releaseStrays(clone);
    QList<Repl> repls;
    forEachMathGroup(clone, [&](int start, int end, const QString &tex, bool isBlock) {
        if (isCode(start))
            repls.append({start, end, {{wrapTex(tex, isBlock).replace(QLatin1Char('\n'), QChar::LineSeparator),
                                        QTextCharFormat()}}});
    });
    applyReplacements(clone, repls);
}

MathSentinelTable replaceMathWithSentinels(QTextDocument *doc, bool escapeCells)
{
    MathSentinelTable table;
    releaseStrays(doc);
    QList<Repl> repls;
    // Una sentinela por GRUPO (fórmula entera), no por fragmento — una fórmula
    // con super/sub vive como varios fragmentos contiguos.
    forEachMathGroup(doc, [&](int start, int end, const QString &tex, bool isBlock) {
        const int index = table.entries.size();
        QString source = tex;
        QTextCursor cell(doc);
        cell.setPosition(start);
        const bool inCell = cell.currentTable();
        // Un título y una celda son una sola línea del archivo.
        if (inCell || cell.blockFormat().headingLevel() > 0)
            source = singleLine(source);
        if (escapeCells && inCell)
            source.replace(QLatin1Char('|'), QStringLiteral("\\|"));
        table.entries.append({source, isBlock});
        const QString sentinel = kSentinelOpen + QString::number(index) + kSentinelClose;
        // Sin más formato que el del enlace en el que esté: texto plano. Así no acaba dentro de un span de
        // negrita/cursiva/código que Qt pudiera escapar.
        cell.setPosition(start + 1);
        QTextCharFormat plain = mdlink::linkOnly(cell.charFormat());
        if (const int style = styleOfFormula(doc, start))
            plain.setProperty(mdemphasis::StyleProperty, style);
        repls.append({start, end, {{sentinel, plain}}});
    });
    applyReplacements(doc, repls);
    return table;
}

// Las líneas de una fórmula dentro de una cita o de una lista, que empieza con `prefix`. En una cita
// cada una lleva sus `>`. En una lista, la sangría de su elemento solo si sin ella sería otro.
static void fitToContainer(QString &source, QString prefix)
{
    static const QRegularExpression markerRe(QStringLiteral("[^> \\t]"));
    static const QRegularExpression itemRe(QStringLiteral("^(?:[-*+]|\\d{1,9}[.)])[ \\t]"));
    prefix.replace(markerRe, QStringLiteral(" "));
    const qsizetype quoted = prefix.lastIndexOf(QLatin1Char('>')) + 1;
    const QString quotes = prefix.left(quoted);
    const qsizetype indent = std::max(qsizetype(0), prefix.size() - quoted - (quoted > 0 ? 1 : 0));
    QStringList lines = source.split(QLatin1Char('\n'));
    for (qsizetype i = 1; i < lines.size(); ++i) {
        QString &line = lines[i];
        const QString text = line.trimmed();
        const qsizetype own = line.indexOf(text);
        if (own < indent && itemRe.match(text).hasMatch())
            line = QString(indent, QLatin1Char(' ')) + line.mid(own);
        if (quoted > 0)
            line = line.isEmpty() ? quotes : quotes + QLatin1Char(' ') + line;
    }
    source = lines.join(QLatin1Char('\n'));
}

// Una fórmula con líneas en blanco dentro, en medio de un texto, puede no volver a leerse. Qt la junta
// con el de los lados, y aquí se separa. `out` es lo escrito hasta ella, y `rest`, lo que la sigue.
// Devuelve cuánto de `rest` ya está puesto.
static qsizetype putOnItsOwnLine(QString &out, QString &source, const QString &rest)
{
    // El espacio con su marca, y las del énfasis de la fórmula.
    static const QRegularExpression beforeRe(
        QStringLiteral(" \\x{FFFF}?([\\x{FDDB}\\x{FDDD}\\x{FDDF}\\x{FDEC}]*)$"));
    static const QRegularExpression afterRe(
        QStringLiteral("^([\\x{FDDC}\\x{FDDE}\\x{FDE0}\\x{FDED}]*) \\x{FFFF}?(?=\\p{L})"));
    static const QRegularExpression markerRe(QStringLiteral("[^> \\t]"));
    const QString line = out.mid(out.lastIndexOf(QLatin1Char('\n')) + 1);
    QString prefix = containerPrefix(line);
    const QRegularExpressionMatch before = beforeRe.match(line, prefix.size());
    prefix.replace(markerRe, QStringLiteral(" "));
    if (before.hasMatch()) {
        out.chop(before.capturedLength());
        out += QLatin1Char('\n') + prefix + before.captured(1);
    }
    const QRegularExpressionMatch after = afterRe.match(rest);
    if (source.section(QLatin1Char('\n'), 0, 0).trimmed() == QLatin1String("$$") || !after.hasMatch())
        return 0;
    source += after.captured(1) + QLatin1Char('\n') + prefix;
    return after.capturedLength();
}

QString restoreMathFromSentinels(const QString &markdown,
                                 const MathSentinelTable &table)
{
    if (table.entries.isEmpty())
        return markdown;
    static const QRegularExpression re(
        QStringLiteral("[\\x{FDD7}]([0-9]+)[\\x{FDD8}]"));
    static const QRegularExpression blankRe(QStringLiteral("\\n[ \\t]*\\n"));
    QString out;
    out.reserve(markdown.size());
    int last = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        bool ok = false;
        const int idx = m.captured(1).toInt(&ok);
        // Comprueba `ok`: un índice enorme desbordaría a 0 y sustituiría por la
        // entrada 0 de la tabla (corrupción si el texto trae sentinelas espurios).
        if (!ok || idx < 0 || idx >= table.entries.size())
            continue;
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        last = m.capturedEnd();
        const auto &entry = table.entries.at(idx);
        QString source = wrapTex(entry.first, entry.second);
        if (source.contains(QLatin1Char('\n'))) {
            const qsizetype start = markdown.lastIndexOf(QLatin1Char('\n'), m.capturedStart()) + 1;
            const QString inText = QStringLiteral("x ") + source + QStringLiteral(" x");
            const QList<Span> spans = entry.first.contains(blankRe) ? findMath(inText) : QList<Span>();
            const bool apart = entry.first.contains(blankRe)
                               && (spans.size() != 1 || spans.first().length != source.size());
            fitToContainer(source, containerPrefix(markdown.mid(start, m.capturedStart() - start)));
            if (apart) {
                const qsizetype eol = markdown.indexOf(QLatin1Char('\n'), last);
                last += int(putOnItsOwnLine(out, source, markdown.mid(last, eol - last)));
            }
        }
        out += source;
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

void unrenderMathInDocument(QTextDocument *doc)
{
    QList<Repl> repls;
    forEachMathGroup(doc, [&](int start, int end, const QString &tex, bool isBlock) {
        QTextCharFormat code;
        code.setFontFixedPitch(true);
        repls.append({start, end, {{mdsentinel::kMathSpan + wrapTex(tex, isBlock), code}}});
    });
    applyReplacements(doc, repls);
}

QString replaceMathWithUnicode(const QString &markdown)
{
    const QList<Span> spans = findMath(markdown);
    if (spans.isEmpty())
        return markdown;
    QString out;
    out.reserve(markdown.size());
    int cur = 0;
    for (const Span &s : spans) {
        out += QStringView{markdown}.mid(cur, s.start - cur);
        out += texToUnicode(s.content);
        cur = s.start + s.length;
    }
    out += QStringView{markdown}.mid(cur);
    return out;
}

} // namespace mdmath
