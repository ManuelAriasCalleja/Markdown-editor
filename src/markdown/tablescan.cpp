/// \file
/// \brief Implementación del reconocimiento de tablas en el fuente.

#include "tablescan.h"

#include <QRegularExpression>

#include "fencescan.h"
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

QList<int> columns(const QStringList &lines)
{
    static const QRegularExpression separatorRe(
        QStringLiteral("^\\s*\\|?\\s*:?-+:?\\s*(?:\\|\\s*:?-+:?\\s*)*\\|?\\s*$"));
    QList<int> out(lines.size(), 0);
    const QList<bool> indented = mdfence::indentedCode(lines);
    mdfence::Tracker tracker;
    int current = 0;
    bool previousIsText = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QStringView line =
            QStringView{lines.at(i)}.mid(mdfence::quotePrefixLen(lines.at(i)));
        if (tracker.feed(lines.at(i), indented.at(i)) != mdfence::Tracker::Line::Text
            || line.trimmed().isEmpty()) {
            current = 0;
            previousIsText = false;
            continue;
        }
        if (current == 0 && previousIsText && line.contains(QLatin1Char('|'))
            && separatorRe.matchView(line).hasMatch()) {
            const QStringView header =
                QStringView{lines.at(i - 1)}.mid(mdfence::quotePrefixLen(lines.at(i - 1)));
            if (header.contains(QLatin1Char('|')) && cellCount(header) == cellCount(line)) {
                current = cellCount(line);
                out[i - 1] = current;
            }
        }
        out[i] = current;
        previousIsText = true;
    }
    return out;
}

// Anota en la cabecera `header`, ya sin celdas vacías, la cita y las alineaciones de `separator`
// (vacía si la tabla tiene más filas, que entonces las lleva Qt).
static void markHeader(QString &header, int prefix, QStringView separator)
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
    // La cabecera ya está en negrita: la del archivo no se distinguiría.
    static const QRegularExpression boldRe(QStringLiteral("^\\s*(\\*\\*(?!\\*)(?:(?!\\*\\*).)+\\*\\*)\\s*$"));
    for (qsizetype c = cells.size() - 1; c >= 0; --c) {
        const auto cell = cells.at(c);
        QStringView text = QStringView{header}.mid(prefix + cell.first, cell.second - cell.first);
        const QString plain = text.toString().remove(mdsentinel::kCellAlignment);
        if (const QRegularExpressionMatch m = boldRe.match(plain); m.hasMatch())
            header.insert(prefix + cell.first + m.capturedStart(1), mdsigns::kBoldHeader);
    }
    if (quotes > 0 && !cells.isEmpty())
        header.insert(prefix + cells.first().first,
                      QString(quotes + 1, mdsentinel::kItemFiller) + QLatin1Char(' '));
}

QString protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1Char('|')))
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<int> widths = columns(lines);
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (widths.at(i) == 0)
            continue;
        QString &line = lines[i];
        const int prefix = mdfence::quotePrefixLen(line);
        const int missing = widths.at(i) - cellCount(QStringView{line}.mid(prefix));
        const QList<qsizetype> found = bars(QStringView{line}.mid(prefix));
        if (found.isEmpty())
            continue;  // una línea sin barras detrás de la tabla: la primera celda y nada más
        if (missing > 0) {
            if (!QStringView{line}.mid(prefix + found.last() + 1).trimmed().isEmpty())
                line += QLatin1Char('|');
            for (int n = 0; n < missing; ++n)
                line += mdsentinel::kItemFiller + QStringLiteral("|");
        }
        for (qsizetype b = found.size() - 1; b > 0; --b) {
            const qsizetype start = prefix + found.at(b - 1) + 1;
            const qsizetype length = prefix + found.at(b) - start;
            if (QStringView{line}.mid(start, length).trimmed().isEmpty())
                line.replace(start, length, mdsentinel::kItemFiller);
        }
    }
    // La cabecera es la primera línea de la tabla; la segunda, la de las rayas.
    for (qsizetype i = 0; i + 1 < lines.size(); ++i) {
        if (widths.at(i) == 0)
            continue;
        const bool alone = i + 2 >= lines.size() || widths.at(i + 2) == 0;
        const QString &separator = lines.at(i + 1);
        markHeader(lines[i], mdfence::quotePrefixLen(lines.at(i)),
                   alone ? QStringView{separator}.mid(mdfence::quotePrefixLen(separator))
                         : QStringView());
        while (i + 1 < lines.size() && widths.at(i + 1) > 0)
            ++i;
    }
    // Pegada a un párrafo, el lector de Qt no la ve. En una lista se quedan juntos: la sacaría.
    const QList<bool> code = mdfence::indentedCode(lines);
    for (qsizetype i = lines.size() - 1; i > 0; --i) {
        const QString &above = lines.at(i - 1);
        const int prefix = mdfence::quotePrefixLen(lines.at(i));
        if (widths.at(i) == 0 || widths.at(i - 1) > 0 || code.at(i - 1)
            || above.mid(mdfence::quotePrefixLen(above)).trimmed().isEmpty()
            || mdfence::quotePrefixLen(above) != prefix || mdfence::insideList(lines, i))
            continue;
        lines.insert(i, lines.at(i).left(prefix).trimmed());
    }
    return lines.join(QLatin1Char('\n'));
}

}  // namespace mdtablescan
