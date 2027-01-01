/// \file
/// \brief Implementación del reconocimiento de tablas en el fuente.

#include "tablescan.h"

#include <algorithm>

#include <QRegularExpression>

#include "codespanfix.h"
#include "fencescan.h"
#include "memo.h"
#include "sentinels.h"
#include "signs.h"

namespace mdtablescan {

QList<qsizetype> bars(QStringView row)
{
    QList<qsizetype> out;
    for (qsizetype i = 0; i < row.size(); ++i) {
        if (row.at(i) == QLatin1Char('\\'))
            ++i;
        else if (row.at(i) == QLatin1Char('|'))
            out << i;
    }
    return out;
}

int cellCount(QStringView row)
{
    const QList<qsizetype> found = bars(row);
    if (found.isEmpty())
        return 1;
    int count = int(found.size()) + 1;
    if (row.left(found.first()).trimmed().isEmpty())
        --count;
    if (row.mid(found.last() + 1).trimmed().isEmpty())
        --count;
    return count;
}

// ¿Es `line` la raya de debajo de una cabecera?
static bool isSeparator(QStringView line)
{
    static const QRegularExpression separatorRe(
        QStringLiteral("^\\s*\\|?\\s*:?-+:?\\s*(?:\\|\\s*:?-+:?\\s*)*\\|?\\s*$"));
    return line.contains(QLatin1Char('|')) && separatorRe.matchView(line).hasMatch();
}

bool startsTable(QStringView header, QStringView separator)
{
    return header.contains(QLatin1Char('|')) && isSeparator(separator)
           && cellCount(header) == cellCount(separator);
}

// Un título pegado a una tabla la acaba.
static bool isHeading(QStringView line)
{
    static const QRegularExpression re(QStringLiteral("^ {0,3}#{1,6}(?:[ \\t]|$)"));
    return re.matchView(line).hasMatch();
}

static bool isRule(QStringView line)
{
    static const QRegularExpression re(QStringLiteral(
        "^ {0,3}(?:(?:-[ \\t]*+){3,}|(?:\\*[ \\t]*+){3,}|(?:_[ \\t]*+){3,})$"));
    return re.matchView(line).hasMatch();
}

// En cuántas citas está la línea.
static int quoteLevel(const QString &line)
{
    return int(QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>')));
}

namespace {

qsizetype leadOf(QStringView line)
{
    return std::find_if(line.cbegin(), line.cend(), [](QChar c) { return !c.isSpace(); }) - line.cbegin();
}

QList<int> countColumns(const QStringList &lines)
{
    QList<int> out(lines.size(), 0);
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(lines, nullptr, &places);
    // ¿Están las dos líneas en la misma cita y en el mismo elemento de lista?
    const auto level = [&](qsizetype i) { return quoteLevel(lines.at(i)); };
    const auto together = [&](qsizetype a, qsizetype b) {
        return places.at(a).content == places.at(b).content && places.at(a).host == places.at(b).host
               && level(a) == level(b);
    };
    int current = 0;
    qsizetype separator = 0;  // la raya de la tabla en la que se está
    bool previousIsText = false;
    bool outOfQuote = false;  // sigue al párrafo de una cita sin llevar su `>`: es texto suyo
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const bool headerOut = outOfQuote;
        outOfQuote = i > 0 && places.at(i).goesOn && (outOfQuote || level(i) < level(i - 1));
        const QStringView line =
            QStringView{lines.at(i)}.mid(mdfence::quotePrefixLen(lines.at(i)));
        if (places.at(i).kind != mdfence::Tracker::Line::Text
            || indented.at(i) || line.trimmed().isEmpty()) {
            current = 0;
            previousIsText = false;
            continue;
        }
        const bool item = places.at(i).inner > places.at(i).content;  // empieza por una viñeta
        if (current > 0 && (isHeading(line) || isRule(line) || item || !together(separator, i)))
            current = 0;
        if (current == 0 && previousIsText && !places.at(i).deep) {
            const QStringView header =
                QStringView{lines.at(i - 1)}.mid(mdfence::quotePrefixLen(lines.at(i - 1)));
            // Si le falta la sangría de su elemento, o la `>` de su cita, es texto del párrafo.
            const bool lazy = places.at(i).goesOn && (!places.at(i).afterText || level(i) != level(i - 1));
            // Lo mismo si es la cabecera la que no está en el elemento, o si va muy adentro de un párrafo.
            // Y `- |--` es una viñeta, no unas rayas. Las de una cita que empieza ahí tampoco son de la tabla.
            const bool apart = places.at(i - 1).inner != places.at(i).content || places.at(i - 1).deep
                               || places.at(i).inner > places.at(i).content || level(i) != level(i - 1);
            if (!lazy && !headerOut && !apart && startsTable(header, line)) {
                current = cellCount(line);
                separator = i;
                out[i - 1] = current;
            }
        }
        out[i] = current;
        previousIsText = true;
    }
    return out;
}

}  // namespace

QList<int> columns(const QStringList &lines)
{
    static thread_local Memo<QStringList, QList<int>> memo;
    return memo(lines, countColumns);
}

// Las comillas invertidas que no se cierran en su celda, escapadas: Qt las cerraría en otra, con las
// barras de en medio dentro.
static QString withoutLooseTicks(const QString &row)
{
    static const QRegularExpression re(QStringLiteral("\\\\.|(`+)"));
    static const QRegularExpression ticksRe(QStringLiteral("`+"));
    const QList<qsizetype> ends = bars(row) << row.size();
    QString out;
    qsizetype last = 0;
    for (QRegularExpressionMatch m = re.match(row); m.hasMatch();) {
        qsizetype next = m.capturedEnd();
        if (m.hasCaptured(1)) {
            const qsizetype end = *std::lower_bound(ends.cbegin(), ends.cend(), m.capturedStart());
            QRegularExpressionMatch close = ticksRe.match(row, next);
            while (close.hasMatch() && close.capturedLength() != m.capturedLength())
                close = ticksRe.match(row, close.capturedEnd());
            if (close.hasMatch() && close.capturedStart() < end) {
                next = close.capturedEnd();
            } else {
                out += QStringView{row}.mid(last, m.capturedStart() - last);
                out += QStringLiteral("\\`").repeated(m.capturedLength());
                last = next;
            }
        }
        m = re.match(row, next);
    }
    return out + row.mid(last);
}

// Dónde empieza, tras las viñetas, la primera celda de una cabecera.
static qsizetype contentStart(const QString &line)
{
    qsizetype at = mdfence::quotePrefixLen(line);
    while (at < line.size() && line.at(at).isSpace())
        ++at;
    while (const qsizetype length = mdfence::markerLen(line, at))
        at += length;
    return at;
}

// A Qt le basta con las rayas, y de las filas tira las celdas que pasen de ellas. Con más en la
// cabecera, o con menos, no es una tabla, sino texto.
static void escapeFalseSeparators(QStringList &lines, const QList<int> &widths)
{
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    bool previousIsText = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const int prefix = mdfence::quotePrefixLen(lines.at(i));
        const QString line = lines.at(i).mid(prefix);
        const bool text = places.at(i).kind == mdfence::Tracker::Line::Text
                          && !code.at(i) && !line.trimmed().isEmpty();
        if (text && previousIsText && widths.at(i) == 0 && widths.at(i - 1) == 0
            && places.at(i).inner == places.at(i).content && isSeparator(line)) {
            const QString header = lines.at(i - 1).mid(contentStart(lines.at(i - 1)));
            // Las barras de un código no separan celdas para Qt.
            int inCode = 0;
            const auto spans = mdcodespan::inlineCode(header);
            const auto found = bars(header);
            for (const mdcodespan::Range &span : spans)
                inCode += int(std::count_if(found.cbegin(), found.cend(), [&](qsizetype bar) {
                    return span.start <= bar && bar < span.end;
                }));
            if (places.at(i).deep || cellCount(header) - inCode != cellCount(line)) {
                lines[i].insert(prefix + leadOf(line), QLatin1Char('\\'));
            }
        }
        previousIsText = text;
    }
}

// Acaba una celda con su barra. Si el texto termina en `\`, la escaparía.
static QString closedCell(const QString &cell)
{
    return cell + (cell.endsWith(QLatin1Char('\\')) ? QLatin1String(" |") : QLatin1String("|"));
}

// Anota en la cabecera `header`, ya sin celdas vacías, la cita, en cuántos elementos de lista está y las
// alineaciones de `separator` (vacía si la tabla tiene más filas, que entonces las lleva Qt).
static void markHeader(QString &header, int prefix, QStringView separator, int depth)
{
    const int quotes = int(QStringView{header}.left(prefix).count(QLatin1Char('>')));
    // Los trozos entre barras, sin los de fuera.
    const auto cellsOf = [](QStringView row) {
        const QList<qsizetype> found = bars(row);
        QList<QPair<qsizetype, qsizetype>> cells;
        qsizetype start = 0;
        for (const qsizetype bar : found) {
            if (start > 0 || !row.left(bar).trimmed().isEmpty())
                cells << qMakePair(start, bar);
            start = bar + 1;
        }
        if (!row.mid(start).trimmed().isEmpty())
            cells << qMakePair(start, row.size());
        return cells;
    };
    const auto cells = cellsOf(QStringView{header}.mid(prefix));
    if (!separator.isEmpty()) {
        const auto rules = cellsOf(separator);
        for (qsizetype c = qMin(cells.size(), rules.size()) - 1; c >= 0; --c) {
            const QStringView rule =
                separator.mid(rules.at(c).first, rules.at(c).second - rules.at(c).first).trimmed();
            const int code = !rule.endsWith(QLatin1Char(':')) ? 0
                             : rule.startsWith(QLatin1Char(':')) ? 1 : 2;
            // Con un espacio en medio: pegada, impediría cerrar una negrita que acabe en un punto.
            if (code > 0)
                header.insert(prefix + cells.at(c).second,
                              QLatin1Char(' ') + QString(code, mdsentinel::kCellAlignment));
        }
    }
    // Sin una barra delante, detrás de la sangría: es lo que la tiene dentro de su elemento de lista.
    if ((quotes > 0 || depth > 0) && !cells.isEmpty())
        header.insert(cells.first().first > 0 ? prefix + cells.first().first : contentStart(header),
                      QString(quotes + 1, mdsentinel::kItemFiller) + QString(depth, mdsentinel::kTableDepth)
                          + QLatin1Char(' '));
}

QString protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1Char('|')))
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<int> widths = columns(lines);
    escapeFalseSeparators(lines, widths);
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (widths.at(i) == 0)
            continue;
        QString &line = lines[i];
        const int prefix = mdfence::quotePrefixLen(line);
        const int missing = widths.at(i) - cellCount(QStringView{line}.mid(prefix));
        // Con más barras de la cuenta, alguna es de un código que no la escapa.
        if (missing >= 0 && line.contains(QLatin1Char('`')))
            line = line.left(prefix) + withoutLooseTicks(line.mid(prefix));
        const QList<qsizetype> found = bars(QStringView{line}.mid(prefix));
        if (found.isEmpty()) {
            // Una línea sin barras es la primera celda, si no empieza otra cosa. Las demás van vacías.
            static const QRegularExpression startRe(QStringLiteral(
                "^(?:[<>]|```|~~~|(?:[-*+]|\\d{1,9}[.)])(?:[ \\t]|$)|(?:[-*_][ \\t]*){3,}$)"));
            const QString text = line.mid(prefix).trimmed();
            // La sangría se queda: es lo que la tiene dentro de una lista.
            const qsizetype start = line.indexOf(text, prefix);
            if (missing > 0 && !startRe.match(text).hasMatch())
                line = line.left(start) + QLatin1Char('|') + closedCell(text)
                       + (mdsentinel::kItemFiller + QStringLiteral("|")).repeated(missing);
            continue;
        }
        if (missing > 0) {
            if (!QStringView{line}.mid(prefix + found.last() + 1).trimmed().isEmpty())
                line = closedCell(line);
            for (int n = 0; n < missing; ++n)
                line += mdsentinel::kItemFiller + QStringLiteral("|");
        }
        for (qsizetype b = found.size() - 1; b > 0; --b) {
            const qsizetype start = prefix + found.at(b - 1) + 1;
            const qsizetype length = prefix + found.at(b) - start;
            // Un espacio duro sí es texto.
            const QStringView cell = QStringView{line}.mid(start, length);
            if (std::all_of(cell.begin(), cell.end(),
                            [](QChar c) { return c == QLatin1Char(' ') || c == QLatin1Char('\t'); }))
                line.replace(start, length, mdsentinel::kItemFiller);
        }
    }
    // La cabecera es la primera línea de la tabla; la segunda, la de las rayas.
    QList<mdfence::Place> places;
    mdfence::indentedCode(lines, nullptr, &places);
    // ¿Sigue en `i` la tabla de la línea de antes? Otra puede ir pegada, en el elemento o la cita de fuera.
    const auto goesOn = [&](qsizetype i) {
        return i < lines.size() && widths.at(i) > 0 && places.at(i).content == places.at(i - 1).content
               && quoteLevel(lines.at(i)) == quoteLevel(lines.at(i - 1));
    };
    for (qsizetype i = 0; i + 1 < lines.size(); ++i) {
        if (widths.at(i) == 0)
            continue;
        const bool alone = !goesOn(i + 2);
        const QString &separator = lines.at(i + 1);
        markHeader(lines[i], mdfence::quotePrefixLen(lines.at(i)),
                   alone ? QStringView{separator}.mid(mdfence::quotePrefixLen(separator))
                         : QStringView(),
                   places.at(i).depth);
        ++i;
        while (goesOn(i + 1))
            ++i;
    }
    // Pegada a un párrafo, el lector de Qt no la ve.
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    for (qsizetype i = lines.size() - 1; i > 0; --i) {
        const QString &above = lines.at(i - 1);
        const int prefix = mdfence::quotePrefixLen(lines.at(i));
        // Y lo que acaba una tabla sin una línea en blanco, el lector de Qt lo toma por otra fila. También un
        // texto, u otra tabla, que ya no es de su elemento de lista.
        const mdfence::Place &place = places.at(i);
        const bool leaves = !code.at(i) && place.inner == place.content
                            && place.content < places.at(i - 1).content && !lines.at(i).trimmed().isEmpty()
                            && !isRule(QStringView{lines.at(i)}.mid(prefix))
                            && quoteLevel(lines.at(i)) == quoteLevel(above);
        if (widths.at(i - 1) > 0
            && (leaves || (widths.at(i) == 0 && (place.kind == mdfence::LineKind::Opens
                                                 || isHeading(QStringView{lines.at(i)}.mid(prefix)))))) {
            lines.insert(i, mdfence::blankLine(
                                lines.at(i).left(mdfence::quotePrefixLen(lines.at(i), quoteLevel(above)))));
            continue;
        }
        if (widths.at(i) == 0 || widths.at(i - 1) > 0 || code.at(i - 1)
            || above.mid(mdfence::quotePrefixLen(above)).trimmed().isEmpty()
            || mdfence::quotePrefixLen(above) != prefix)
            continue;
        lines.insert(i, mdfence::blankLine(lines.at(i).left(prefix)));
    }
    return lines.join(QLatin1Char('\n'));
}

}  // namespace mdtablescan
