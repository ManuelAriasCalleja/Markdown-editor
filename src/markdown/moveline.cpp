/// \file
/// \brief Implementación de los comandos de línea puros (mdmoveline).

#include "moveline.h"

#include "datalayout.h"
#include "sentinels.h"

namespace mdmoveline {
namespace {

bool inRange(const QStringList &lines, int line)
{
    return line >= 0 && line < lines.size();
}

QString trimLeadingSpace(const QString &s)
{
    int k = 0;
    while (k < s.size() && (s.at(k) == QLatin1Char(' ') || s.at(k) == QLatin1Char('\t')))
        ++k;
    return s.mid(k);
}

QString trimTrailingSpace(const QString &s)
{
    int e = s.size();
    while (e > 0 && (s.at(e - 1) == QLatin1Char(' ') || s.at(e - 1) == QLatin1Char('\t')))
        --e;
    return s.left(e);
}

// En el texto de un documento, las celdas de una tabla también son párrafos.
QString withoutFrames(QString text, QChar separator)
{
    for (qsizetype i = 0; i < text.size(); ++i)
        if (mdsentinel::isFrameMark(text.at(i)))
            text[i] = separator;
    return text;
}

qsizetype paragraphStart(const QString &text, int position, QChar separator)
{
    return position > 0 ? text.lastIndexOf(separator, position - 1) + 1 : 0;
}

qsizetype paragraphEnd(const QString &text, int position, QChar separator)
{
    const qsizetype end = text.indexOf(separator, position);
    return end < 0 ? text.size() : end;
}

// `paragraph` va con sus separadores, que dos seguidos comparten.
int countOf(const QString &text, const QString &paragraph)
{
    int n = 0;
    for (qsizetype at = text.indexOf(paragraph); at >= 0; at = text.indexOf(paragraph, at + 1))
        ++n;
    return n;
}

}  // namespace

Result moveUp(const QStringList &lines, int line)
{
    if (line <= 0 || !inRange(lines, line))
        return {lines, line};
    QStringList out = lines;
    out.swapItemsAt(line, line - 1);
    return {out, line - 1};
}

Result moveDown(const QStringList &lines, int line)
{
    if (line < 0 || line >= lines.size() - 1)
        return {lines, line};
    QStringList out = lines;
    out.swapItemsAt(line, line + 1);
    return {out, line + 1};
}

Result duplicate(const QStringList &lines, int line)
{
    if (!inRange(lines, line))
        return {lines, line};
    QStringList out = lines;
    out.insert(line + 1, lines.at(line));
    return {out, line};  // el cursor se queda en la línea original
}

Result removeLine(const QStringList &lines, int line)
{
    if (!inRange(lines, line))
        return {lines, line};
    QStringList out = lines;
    out.removeAt(line);
    if (out.isEmpty())
        return {QStringList{QString()}, 0};  // el editor siempre tiene al menos una línea
    return {out, qMin(line, int(out.size()) - 1)};
}

Result joinNext(const QStringList &lines, int line)
{
    if (line < 0 || line >= lines.size() - 1)
        return {lines, line};
    QStringList out = lines;
    const QString a = trimTrailingSpace(out.at(line));
    const QString b = trimLeadingSpace(out.at(line + 1));
    QString joined;
    if (a.isEmpty())
        joined = b;
    else if (b.isEmpty())
        joined = a;
    else
        joined = a + QLatin1Char(' ') + b;
    out[line] = joined;
    out.removeAt(line + 1);
    return {out, line};
}

Change difference(const QString &from, const QString &to)
{
    const qsizetype most = qMin(from.size(), to.size());
    qsizetype start = 0;
    while (start < most && from.at(start) == to.at(start))
        ++start;
    if (start > 0 && from.at(start - 1).isHighSurrogate())
        --start;
    qsizetype end = 0;
    while (end < most - start && from.at(from.size() - 1 - end) == to.at(to.size() - 1 - end))
        ++end;
    if (end > 0 && from.at(from.size() - end).isLowSurrogate())
        --end;
    return {int(start), int(from.size() - end - start), to.mid(start, to.size() - end - start)};
}

int movedPosition(const QString &textBefore, const QString &textAfter, int position, QChar separator)
{
    const QString before = withoutFrames(textBefore, separator);
    const QString after = withoutFrames(textAfter, separator);
    const qsizetype most = qMin(before.size(), after.size());
    qsizetype start = 0;
    while (start < most && before.at(start) == after.at(start))
        ++start;
    qsizetype end = 0;
    while (end < most - start
           && before.at(before.size() - 1 - end) == after.at(after.size() - 1 - end))
        ++end;
    const qsizetype first = paragraphStart(before, position, separator);
    const qsizetype last = paragraphEnd(before, position, separator);
    const auto fromEnd = [&] { return int(after.size() - (before.size() - position)); };
    // El párrafo entero tiene que quedar fuera de lo cambiado: en su borde, o si empieza o acaba como
    // el que ahora ocupa su sitio, puede ser otro.
    if (last < start)
        return position;
    if (first > before.size() - end)
        return fromEnd();
    // Entre dos cambios (las imágenes de los diagramas también cuentan): el mismo párrafo, si sigue
    // ahí. Si no, lo más cerca posible.
    const QString from = separator + before + separator;
    const QString to = separator + after + separator;
    const QString paragraph = from.mid(first, last - first + 2);
    // Si ahora hay menos como él, es que ha cambiado él, y los iguales son otros.
    if ((position <= start || position >= before.size() - end)
        && countOf(to, paragraph) < countOf(from, paragraph))
        return position <= start ? position : fromEnd();
    constexpr qsizetype kContext = 300;
    qsizetype best = -1;
    qsizetype bestScore = -1;
    for (qsizetype at = to.indexOf(paragraph); at >= 0; at = to.indexOf(paragraph, at + 1)) {
        qsizetype score = 0;
        while (score < kContext && score < qMin(at, first)
               && to.at(at - 1 - score) == from.at(first - 1 - score))
            ++score;
        const qsizetype atEnd = at + paragraph.size();
        const qsizetype fromAfter = first + paragraph.size();
        for (qsizetype i = 0; i < kContext && atEnd + i < to.size() && fromAfter + i < from.size()
                              && to.at(atEnd + i) == from.at(fromAfter + i); ++i)
            ++score;
        if (score > bestScore
            || (score == bestScore && qAbs(at - first) < qAbs(best - first))) {
            best = at;
            bestScore = score;
        }
    }
    if (best >= 0)
        return int(best + position - first);
    return int(qBound(start, qsizetype(position), after.size() - end));
}

bool paragraphChanged(const QString &textBefore, const QString &textAfter, int position, QChar separator)
{
    const QString from = separator + withoutFrames(textBefore, separator) + separator;
    const QString to = separator + withoutFrames(textAfter, separator) + separator;
    const qsizetype first = paragraphStart(from, position + 1, separator);
    const QString paragraph =
        from.mid(first - 1, paragraphEnd(from, position + 1, separator) - first + 2);
    return countOf(to, paragraph) < countOf(from, paragraph);
}

int tidiedPosition(const QString &before, const QString &after, int position)
{
    const qsizetype lineStart =
        position > 0 ? before.lastIndexOf(QLatin1Char('\n'), position - 1) + 1 : 0;
    qsizetype lineEnd = before.indexOf(QLatin1Char('\n'), position);
    if (lineEnd < 0)
        lineEnd = before.size();
    qsizetype at = mdlayout::samePlace(before, position, after);
    if (!before.mid(lineStart, position - lineStart).trimmed().isEmpty())
        return int(at);
    // Sin nada escrito delante en su línea, `at` es el final de una anterior.
    if (before.mid(lineStart, lineEnd - lineStart).trimmed().isEmpty())
        return int(qMin(lineStart == 0 ? 0 : at + 1, after.size()));
    while (at < after.size() && after.at(at).isSpace())
        ++at;
    return int(at > 0 ? after.lastIndexOf(QLatin1Char('\n'), at - 1) + 1 : 0);
}

}  // namespace mdmoveline
