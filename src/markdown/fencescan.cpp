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

QList<bool> indentedCode(const QStringList &lines)
{
    static const QRegularExpression itemRe(
        QStringLiteral("^( *(?:[-*+]|\\d{1,9}[.)]))(?:([ \\t]+)|$)"));
    static const QRegularExpression notTextRe(
        QStringLiteral("^ *(?:#{1,6}(?:[ \\t]|$)|(?:[-*_][ \\t]*){3,}$)"));
    QList<bool> out(lines.size(), false);
    Tracker tracker;
    QList<qsizetype> items;  // dónde empieza el contenido de cada elemento abierto
    int quotes = 0;
    bool text = false;  // ¿sigue la línea a un párrafo?
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        int prefix = quotePrefixLen(line);
        if (prefix > 0 && quotes == 0 && !text) {
            // Una `>` tan sangrada es del código, y no una cita.
            qsizetype lead = 0;
            while (line.at(lead) == QLatin1Char(' '))
                ++lead;
            while (!items.isEmpty() && lead < items.last())
                items.removeLast();
            if (lead - (items.isEmpty() ? 0 : items.last()) > 3)
                prefix = 0;
        }
        const QString body = line.mid(prefix);
        if (tracker.inside() && tracker.feed(line) != Tracker::Line::Text) {
            text = false;
            continue;
        }
        if (body.trimmed().isEmpty()) {
            text = false;
            continue;
        }
        const int level = int(QStringView{line}.left(prefix).count(QLatin1Char('>')));
        if (level != quotes) {
            items.clear();
            text = false;
        }
        quotes = level;
        qsizetype indent = 0;
        qsizetype column = 0;
        while (indent < body.size() && body.at(indent).isSpace())
            column = body.at(indent++) == QLatin1Char('\t') ? column - column % 4 + 4 : column + 1;
        while (!text && !items.isEmpty() && column < items.last())
            items.removeLast();
        const qsizetype content = items.isEmpty() ? 0 : items.last();
        if (!text && column - content > 3) {
            out[i] = true;
            continue;
        }
        if (tracker.feed(line) == Tracker::Line::Opens) {
            // Puede ir en la línea de su viñeta: lo de dentro cuenta desde ahí.
            if (const QRegularExpressionMatch m = itemRe.match(body); m.hasMatch())
                items << m.capturedLength();
            text = false;
            continue;
        }
        const QRegularExpressionMatch m = itemRe.match(body);
        if (m.hasMatch() && column - content <= 3) {
            while (!items.isEmpty() && column < items.last())
                items.removeLast();
            const qsizetype gap = m.capturedLength(2);
            items << m.capturedLength(1) + (gap < 1 || gap > 4 ? 1 : gap);
        }
        text = !notTextRe.match(body).hasMatch();
    }
    return out;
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

Tracker::Line Tracker::feed(const QString &line, bool indented)
{
    if (indented && !m_inside)
        return Line::Text;
    static const QRegularExpression markersRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]+)+"));
    const int quoted = quotePrefixLen(line);
    const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
    const QString body = line.mid(quoted);
    if (m_inside && level >= m_level) {
        // Con más `>` que la que lo abrió, es código que habla de citas.
        if (level > m_level || !closesFence(fenceOf(body), m_ch, m_len))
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
