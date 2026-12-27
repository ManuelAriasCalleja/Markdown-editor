/// \file
/// \brief Implementación de la búsqueda pura (todas las coincidencias + ordinal).

#include "find.h"

#include <QRegularExpression>

#include <algorithm>
#include <iterator>

namespace mdfind {

namespace {

// ¿Nombra el patrón el salto de línea (`\n`, `\r`, `\R`)?
bool mentionsLineBreak(const QString &pattern)
{
    for (qsizetype i = 0; i + 1 < pattern.size(); ++i) {
        if (pattern.at(i) != QLatin1Char('\\'))
            continue;
        const QChar escaped = pattern.at(++i);  // salta también `\\`, que es una barra
        if (escaped == QLatin1Char('n') || escaped == QLatin1Char('r')
            || escaped == QLatin1Char('R'))
            return true;
    }
    return false;
}

}  // namespace

QList<Match> findAll(const QString &text, const QString &needle, bool useRegex,
                     bool caseSensitive, bool wholeWord)
{
    QList<Match> out;
    if (needle.isEmpty())
        return out;

    QString pattern = useRegex ? needle : QRegularExpression::escape(needle);
    if (wholeWord)
        pattern = QStringLiteral("\\b(?:") + pattern + QStringLiteral(")\\b");

    // `^` y `$` casan en cada línea.
    QRegularExpression::PatternOptions opts = QRegularExpression::MultilineOption;
    if (!caseSensitive)
        opts |= QRegularExpression::CaseInsensitiveOption;
    if (wholeWord)
        opts |= QRegularExpression::UseUnicodePropertiesOption;  // \b sensible a acentos

    const QRegularExpression re(pattern, opts);
    if (!re.isValid())
        return out;  // patrón inválido: sin coincidencias (la barra avisa por su cuenta)

    const auto search = [&re, &out](QStringView where, qsizetype offset) {
        QRegularExpressionMatchIterator it = re.globalMatchView(where);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            if (m.capturedLength() > 0)  // las vacías (p. ej. "a*") se ignoran
                out.append({int(offset + m.capturedStart()), int(m.capturedLength())});
        }
    };
    if (!useRegex || mentionsLineBreak(needle)) {
        search(text, 0);
        return out;
    }
    // Línea a línea: si no, `\s+$` o `[^x]+` se llevarían también los saltos, y
    // «Reemplazar todo» uniría párrafos.
    for (qsizetype start = 0; start <= text.size();) {
        qsizetype end = text.indexOf(QLatin1Char('\n'), start);
        if (end < 0)
            end = text.size();
        search(QStringView(text).mid(start, end - start), start);
        start = end + 1;
    }
    return out;
}

int matchOrdinal(const QList<Match> &matches, int pos)
{
    for (int i = 0; i < matches.size(); ++i)
        if (matches.at(i).start == pos)
            return i + 1;
    return 0;
}

Match firstFrom(const QList<Match> &matches, int pos)
{
    const auto it = std::lower_bound(matches.cbegin(), matches.cend(), pos,
                                     [](const Match &m, int p) { return m.start < p; });
    return it != matches.cend() ? *it : matches.first();
}

Match lastBefore(const QList<Match> &matches, int pos)
{
    const auto it = std::upper_bound(matches.cbegin(), matches.cend(), pos,
                                     [](int p, const Match &m) { return p < m.start + m.length; });
    return it != matches.cbegin() ? *std::prev(it) : matches.last();
}

}  // namespace mdfind
