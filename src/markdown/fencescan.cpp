/// \file
/// \brief Implementación del reconocimiento de bloques de código vallados.

#include "fencescan.h"

#include <QStringList>
#include <QRegularExpression>

namespace mdfence {

namespace {

// Posición del primer carácter no blanco (tras la sangría) de la línea.
int firstNonSpace(const QString &line)
{
    int i = 0;
    while (i < line.size()
           && (line.at(i) == QLatin1Char(' ') || line.at(i) == QLatin1Char('\t')))
        ++i;
    return i;
}

}  // namespace

int quotePrefixLen(const QString &line)
{
    int i = 0;
    while (true) {
        int j = i;
        while (j < line.size()
               && (line.at(j) == QLatin1Char(' ') || line.at(j) == QLatin1Char('\t')))
            ++j;
        if (j < line.size() && line.at(j) == QLatin1Char('>')) {
            ++j;
            if (j < line.size() && line.at(j) == QLatin1Char(' '))
                ++j;  // un único espacio tras `>`
            i = j;
        } else {
            break;
        }
    }
    return i;
}

bool insideList(const QStringList &lines, qsizetype i)
{
    static const QRegularExpression itemRe(
        QStringLiteral("^ {0,3}(?:[-*+]|\\d{1,9}[.)])[ \\t]"));
    while (--i >= 0) {
        const QString &line = lines.at(i);
        if (itemRe.match(line).hasMatch())
            return true;
        if (!line.isEmpty() && !line.at(0).isSpace())
            return false;
    }
    return false;
}

Fence fenceOf(const QString &line)
{
    Fence f;
    int i = firstNonSpace(line);
    if (line.size() - i < 3)
        return f;
    const QChar c = line.at(i);
    if (c != QLatin1Char('`') && c != QLatin1Char('~'))
        return f;
    int run = 0;
    while (i < line.size() && line.at(i) == c) {
        ++i;
        ++run;
    }
    if (run < 3)
        return f;
    bool onlySpaces = true;
    bool hasBacktick = false;
    for (int j = i; j < line.size(); ++j) {
        const QChar x = line.at(j);
        if (x != QLatin1Char(' ') && x != QLatin1Char('\t'))
            onlySpaces = false;
        if (x == QLatin1Char('`'))
            hasBacktick = true;
    }
    f.ok = true;
    f.ch = c;
    f.len = run;
    f.bare = onlySpaces;
    f.backtickAfter = hasBacktick;
    return f;
}

bool opensFence(const Fence &f)
{
    return f.ok && !(f.ch == QLatin1Char('`') && f.backtickAfter);
}

bool closesFence(const Fence &f, QChar openCh, int openLen)
{
    return f.ok && f.ch == openCh && f.len >= openLen && f.bare;
}

Tracker::Line Tracker::feed(const QString &line)
{
    static const QRegularExpression markersRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]+)+"));
    const int quoted = quotePrefixLen(line);
    const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
    const QString body = line.mid(quoted);
    if (m_inside && level >= m_level) {
        if (!closesFence(fenceOf(body), m_ch, m_len))
            return Line::Code;
        m_inside = false;
        return Line::Closes;
    }
    m_inside = false;  // la cita que lo contenía ha terminado, y el bloque con ella
    // La valla puede ir en la misma línea que la viñeta de su elemento de lista.
    const Fence fence = fenceOf(body.mid(markersRe.match(body).capturedLength()));
    if (!opensFence(fence))
        return Line::Text;
    m_inside = true;
    m_level = level;
    m_ch = fence.ch;
    m_len = fence.len;
    return Line::Opens;
}

}  // namespace mdfence
