/// \file
/// \brief Implementación del reconocimiento de tablas en el fuente.

#include "tablescan.h"

#include <QRegularExpression>

#include "fencescan.h"
#include "sentinels.h"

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
    mdfence::Tracker tracker;
    int current = 0;
    bool previousIsText = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QStringView line =
            QStringView{lines.at(i)}.mid(mdfence::quotePrefixLen(lines.at(i)));
        if (tracker.feed(lines.at(i)) != mdfence::Tracker::Line::Text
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

QString fillEmptyCells(const QString &markdown)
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
    return lines.join(QLatin1Char('\n'));
}

}  // namespace mdtablescan
