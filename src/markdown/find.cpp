/// \file
/// \brief Implementación de la búsqueda pura (todas las coincidencias + ordinal).

#include "find.h"

#include <QRegularExpression>

#include "sentinels.h"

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

// Como se busca: los saltos de línea de QTextDocument son saltos, y un espacio duro vale
// por uno normal. Cambia carácter a carácter: las posiciones no se mueven.
QString searchable(QString text)
{
    text.replace(QChar(QChar::ParagraphSeparator), QLatin1Char('\n'));
    text.replace(QChar(QChar::LineSeparator), QLatin1Char('\n'));
    text.replace(QChar(QChar::Nbsp), QLatin1Char(' '));
    return text;
}

// Llama a `found(coincidencia, dónde empieza el tramo en que se ha buscado)`.
template <typename Found>
void forEachMatch(const QString &input, const QString &needle, bool useRegex,
                  bool caseSensitive, bool wholeWord, const Found &found)
{
    if (needle.isEmpty())
        return;
    const QString text = searchable(input);
    const QString term = searchable(needle);

    QString pattern = useRegex ? term : QRegularExpression::escape(term);
    // El borde de palabra solo se exige donde el término acaba en una letra: con un `\b`
    // a secas, `C++` tendría que ir seguido de una.
    if (wholeWord)
        pattern = QStringLiteral("(?:\\b|(?!\\w))(?:") + pattern
                  + QStringLiteral(")(?:\\b|(?<!\\w))");

    // `^` y `$` casan en cada línea.
    QRegularExpression::PatternOptions opts = QRegularExpression::MultilineOption;
    if (!caseSensitive)
        opts |= QRegularExpression::CaseInsensitiveOption;
    if (wholeWord || useRegex)  // `\b` y `\w` cuentan las letras con tilde
        opts |= QRegularExpression::UseUnicodePropertiesOption;

    const QRegularExpression re(pattern, opts);
    if (!re.isValid())
        return;  // patrón inválido: sin coincidencias (la barra avisa por su cuenta)

    const auto search = [&re, &found](QStringView where, qsizetype offset) {
        QRegularExpressionMatchIterator it = re.globalMatchView(where);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            if (m.capturedLength() > 0)  // las vacías (p. ej. "a*") se ignoran
                found(m, offset);
        }
    };
    if (!useRegex) {
        search(text, 0);
        return;
    }
    // Línea a línea: si no, `\s+$` o `[^x]+` se llevarían también los saltos, y
    // «Reemplazar todo» uniría párrafos. Quien nombra el salto sí los quiere, pero nunca
    // el borde de una celda: reemplazar lo que lo cruza borra la tabla.
    const bool acrossLines = mentionsLineBreak(term);
    qsizetype start = 0;
    for (qsizetype i = 0; i <= text.size(); ++i) {
        if (i < text.size() && !mdsentinel::isFrameMark(text.at(i))
            && (acrossLines || text.at(i) != QLatin1Char('\n')))
            continue;
        search(QStringView(text).mid(start, i - start), start);
        start = i + 1;
    }
}

// Pone en `replacement` los grupos de `m`. Una barra delante de la referencia la deja como
// texto, y también lo es la de un grupo que el patrón no tiene (`$5`).
QString expanded(const QString &replacement, const QRegularExpressionMatch &m,
                 const QString &text, qsizetype offset)
{
    const auto digitAt = [&replacement](qsizetype i) {
        const char16_t c = i < replacement.size() ? replacement.at(i).unicode() : u'\0';
        return c >= u'0' && c <= u'9' ? c - u'0' : -1;
    };
    const int groups = m.regularExpression().captureCount();
    QString out;
    for (qsizetype i = 0; i < replacement.size(); ++i) {
        const QChar c = replacement.at(i);
        const bool escaped = c == QLatin1Char('\\') && i + 1 < replacement.size()
                             && (replacement.at(i + 1) == QLatin1Char('\\')
                                 || replacement.at(i + 1) == QLatin1Char('$'));
        const qsizetype sign = escaped ? i + 1 : i;
        int group = -1;
        qsizetype end = sign + 1;
        if (replacement.at(sign) == QLatin1Char('\\') || replacement.at(sign) == QLatin1Char('$')) {
            group = digitAt(end);
            if (group > groups)
                group = -1;
            if (group >= 0)
                ++end;
            // `$12` es el grupo 12 si lo hay y, si no, el 1 y un 2.
            if (group > 0 && digitAt(end) >= 0 && group * 10 + digitAt(end) <= groups)
                group = group * 10 + digitAt(end++);
        }
        if (group < 0) {
            out += c;
            continue;
        }
        if (escaped)
            out += QStringView(replacement).mid(sign, end - sign);
        else if (m.hasCaptured(group))
            out += QStringView(text).mid(offset + m.capturedStart(group),
                                         m.capturedLength(group));
        i = end - 1;
    }
    return out;
}

}  // namespace

QList<Match> findAll(const QString &text, const QString &needle, bool useRegex,
                     bool caseSensitive, bool wholeWord)
{
    QList<Match> out;
    forEachMatch(text, needle, useRegex, caseSensitive, wholeWord,
                 [&out](const QRegularExpressionMatch &m, qsizetype offset) {
                     out.append({int(offset + m.capturedStart()), int(m.capturedLength())});
                 });
    return out;
}

QStringList replacements(const QString &text, const QString &needle, bool useRegex,
                         bool caseSensitive, bool wholeWord, const QString &replacement)
{
    QStringList out;
    forEachMatch(text, needle, useRegex, caseSensitive, wholeWord,
                 [&](const QRegularExpressionMatch &m, qsizetype offset) {
                     out.append(useRegex ? expanded(replacement, m, text, offset) : replacement);
                 });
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

void shift(QList<Match> &matches, int position, int removed, int added)
{
    if (removed == added)
        return;  // un cambio de formato: Qt da por cambiado todo el tramo
    const int oldEnd = position + removed;
    const int newEnd = position + added;
    for (Match &m : matches) {
        const int end = m.start + m.length;
        if (end <= position)
            continue;
        const int newStart = m.start < position ? m.start : qMax(m.start - oldEnd, 0) + newEnd;
        const int movedEnd = end >= oldEnd ? end - oldEnd + newEnd : position;
        m = {newStart, qMax(0, movedEnd - newStart)};
    }
}

}  // namespace mdfind
