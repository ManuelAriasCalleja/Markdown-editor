/// \file
/// \brief Implementación del reconocimiento de tablas en el fuente.

#include "tablescan.h"

#include <QRegularExpression>

#include "fencescan.h"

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

}  // namespace mdtablescan
