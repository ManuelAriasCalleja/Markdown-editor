/// \file
/// \brief Implementación del análisis léxico de los formatos de datos y de CSS.

#include "datasyntax.h"

#include <QRegularExpression>

#include <algorithm>

using mdsyntax::Kind;
using mdsyntax::matchAt;
using mdsyntax::Token;

namespace mddatasyntax {

namespace {

void add(QList<Token> *tokens, qsizetype start, qsizetype end, Kind kind)
{
    if (end > start)
        tokens->append({int(start), int(end - start), kind});
}

// Fin de la cadena que se abre en `from` (después de la comilla de cierre), o -1 si no
// se cierra en la línea. `escapes`: la barra invertida protege a la comilla.
qsizetype stringEnd(const QString &line, qsizetype from, bool escapes)
{
    const QChar quote = line.at(from);
    for (qsizetype i = from + 1; i < line.size(); ++i) {
        if (escapes && line.at(i) == QLatin1Char('\\'))
            ++i;
        else if (line.at(i) == quote)
            return i + 1;
    }
    return -1;
}

qsizetype skipSpaces(const QString &line, qsizetype i)
{
    while (i < line.size() && line.at(i).isSpace())
        ++i;
    return i;
}

const QRegularExpression &numberPattern()
{
    static const QRegularExpression re(QStringLiteral(
        "[+-]?(?:0[xX][0-9A-Fa-f_]+|0[oO][0-7_]+|0[bB][01_]+"
        "|\\d[\\d_]*(?:\\.\\d[\\d_]*)?(?:[eE][+-]?\\d+)?)"));
    return re;
}

// Valor suelto (sin comillas) de YAML o INI: número, constante o texto corriente.
void addScalar(const QString &line, qsizetype start, qsizetype end, QList<Token> *tokens)
{
    while (end > start && line.at(end - 1).isSpace())
        --end;
    const QString word = line.mid(start, end - start);
    static const QRegularExpression constant(
        QStringLiteral("\\A(?:true|false|null|yes|no|on|off|~)\\z"),
        QRegularExpression::CaseInsensitiveOption);
    if (constant.match(word).hasMatch()) {
        add(tokens, start, end, Kind::Keyword);
        return;
    }
    if (matchAt(numberPattern(), word, 0) == word.size())
        add(tokens, start, end, Kind::Number);
}

// Un comentario `#` empieza la línea o va tras un espacio (`http://x#y` no lo es).
bool startsComment(const QString &line, qsizetype i)
{
    return line.at(i) == QLatin1Char('#') && (i == 0 || line.at(i - 1).isSpace());
}

}  // namespace

int scanJson(const QString &line, int, QList<Token> *tokens)
{
    qsizetype i = 0;
    while (i < line.size()) {
        const QChar c = line.at(i);
        const qsizetype start = i;
        if (c == QLatin1Char('"')) {
            const qsizetype end = stringEnd(line, i, true);
            i = end < 0 ? line.size() : end;
            const qsizetype next = skipSpaces(line, i);
            const bool key = next < line.size() && line.at(next) == QLatin1Char(':');
            add(tokens, start, i, key ? Kind::Attribute : Kind::String);
        } else if (c.isDigit() || c == QLatin1Char('-')) {
            const int length = matchAt(numberPattern(), line, i);
            i += qMax(1, length);
            add(tokens, start, start + length, Kind::Number);
        } else if (c.isLetter()) {
            while (i < line.size() && line.at(i).isLetterOrNumber())
                ++i;
            const QStringView word = QStringView(line).mid(start, i - start);
            if (word == QLatin1String("true") || word == QLatin1String("false")
                || word == QLatin1String("null"))
                add(tokens, start, i, Kind::Keyword);
        } else {
            ++i;
        }
    }
    return 0;
}

int scanCss(const QString &line, int state, QList<Token> *tokens)
{
    // Estado: bit 0, comentario abierto; bit 1, dentro del valor de una propiedad; el
    // resto, cuántas llaves hay abiertas.
    constexpr int kMaxDepth = 1000;
    state = qMax(0, state);
    bool comment = state & 1;
    bool value = state & 2;
    int depth = state >> 2;
    static const QRegularExpression number(
        QStringLiteral("[+-]?(?:\\d+\\.?\\d*|\\.\\d+)(?:[eE][+-]?\\d+)?(?:%|[A-Za-z]+)?"));
    const auto isName = [](QChar c) {
        return c.isLetterOrNumber() || c == QLatin1Char('-') || c == QLatin1Char('_');
    };

    // Fuera del bucle: en una hoja comprimida toda ella es una línea.
    const bool selectorList = line.trimmed().endsWith(QLatin1Char(','));

    qsizetype i = 0;
    while (i < line.size()) {
        const qsizetype start = i;
        const QChar c = line.at(i);
        if (comment || (c == QLatin1Char('/') && line.mid(i, 2) == QLatin1String("/*"))) {
            const qsizetype end = line.indexOf(QLatin1String("*/"), comment ? i : i + 2);
            comment = end < 0;
            i = comment ? line.size() : end + 2;
            add(tokens, start, i, Kind::Comment);
        } else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            const qsizetype end = stringEnd(line, i, true);
            i = end < 0 ? line.size() : end;
            add(tokens, start, i, Kind::String);
        } else if (c == QLatin1Char('{')) {
            depth = qMin(depth + 1, kMaxDepth);
            value = false;
            ++i;
        } else if (c == QLatin1Char('}')) {
            depth = qMax(0, depth - 1);
            value = false;
            ++i;
        } else if (c == QLatin1Char(';')) {
            value = false;
            ++i;
        } else if (c == QLatin1Char('@') || (value && c == QLatin1Char('!'))) {
            ++i;
            while (i < line.size() && isName(line.at(i)))
                ++i;
            add(tokens, start, i, Kind::Keyword);
        } else if (value) {
            const int length = matchAt(number, line, i);
            if (c == QLatin1Char('#') || length > 0) {
                i += qMax(1, length);
                while (c == QLatin1Char('#') && i < line.size() && isName(line.at(i)))
                    ++i;
                add(tokens, start, i, Kind::Number);
            } else if (line.mid(i, 4).compare(QLatin1String("url("), Qt::CaseInsensitive) == 0
                       && skipSpaces(line, i + 4) < line.size()
                       && line.at(skipSpaces(line, i + 4)) != QLatin1Char('"')
                       && line.at(skipSpaces(line, i + 4)) != QLatin1Char('\'')) {
                // Sin comillas puede llevar `;` y `//` (una imagen `data:`).
                const qsizetype end = line.indexOf(QLatin1Char(')'), i);
                const qsizetype stop = end < 0 ? line.size() : end;
                add(tokens, i + 4, stop, Kind::String);
                i = stop;
            } else if (isName(c)) {
                while (i < line.size() && isName(line.at(i)))
                    ++i;
            } else {
                ++i;
            }
        } else if (c.isDigit()) {  // `(max-width: 600px)`
            i += qMax(1, matchAt(number, line, i));
            add(tokens, start, i, Kind::Number);
        } else if (c == QLatin1Char(':') && (i + 1 == line.size() || line.at(i + 1).isSpace())) {
            ++i;
        } else if (isName(c) || c == QLatin1Char('.') || c == QLatin1Char('#')
                   || c == QLatin1Char(':') || c == QLatin1Char('*')) {
            ++i;
            while (i < line.size() && isName(line.at(i)))
                ++i;
            // `color: red` y `a:hover {` empiezan igual: manda en qué acaba el tramo.
            const qsizetype colon = skipSpaces(line, i);
            bool property = depth > 0 && isName(c) && colon < line.size()
                            && line.at(colon) == QLatin1Char(':');
            for (qsizetype k = colon; property && k < line.size(); ++k) {
                if (line.at(k) == QLatin1Char('{'))
                    property = false;
                else if (line.at(k) == QLatin1Char(';') || line.at(k) == QLatin1Char('}'))
                    break;
            }
            if (property && selectorList && colon + 1 < line.size()
                && isName(line.at(colon + 1)))
                property = false;  // `a:hover,` de una lista de selectores
            add(tokens, start, i, property ? Kind::Attribute : Kind::Tag);
            if (property) {
                value = true;
                i = colon + 1;
            }
        } else {
            ++i;
        }
    }
    return (comment ? 1 : 0) | (value ? 2 : 0) | (depth << 2);
}

int scanYaml(const QString &line, int state, QList<Token> *tokens)
{
    // Estado: 0; o en los dos bits bajos 1 = texto en bloque (`|`, `>`) de una clave con la
    // sangría que va en el resto, 2 = cadena "…" abierta, 3 = cadena '…' abierta.
    enum { Normal, Block, Double, Single };
    state = qMax(0, state);
    const int mode = state & 3;
    qsizetype i = 0;
    const qsizetype indent = skipSpaces(line, 0);

    if (mode == Block) {
        if (indent == line.size())
            return state;
        if (indent > (state >> 2)) {
            add(tokens, indent, line.size(), Kind::String);
            return state;
        }
    } else if (mode == Double || mode == Single) {
        const QChar quote = QLatin1Char(mode == Double ? '"' : '\'');
        while (i < line.size() && line.at(i) != quote)
            i += mode == Double && line.at(i) == QLatin1Char('\\') ? 2 : 1;
        const bool closed = i < line.size();
        i = closed ? i + 1 : line.size();
        add(tokens, 0, i, Kind::String);
        if (!closed)
            return state;
    }

    if (i == 0 && (line.trimmed() == QLatin1String("---") || line.trimmed() == QLatin1String("..."))) {
        add(tokens, 0, line.trimmed().size(), Kind::Keyword);
        return Normal;
    }

    static const QRegularExpression key(QStringLiteral(
        "(?:\"(?:[^\"\\\\]|\\\\.)*\"|'[^']*'|[^\\s#\"'\\[\\]{},&*!|>%@`-][^#\\[\\]{},]*?"
        "|-[^\\s#\\[\\]{},][^#\\[\\]{},]*?)(?=\\s*:(?:\\s|$))"));
    qsizetype keyIndent = indent;
    bool flow = false;       // dentro de `[…]` o `{…}`
    bool keyAllowed = true;  // al principio, tras un `- ` y tras `{` o `,`
    while (i < line.size()) {
        const qsizetype start = i;
        const QChar c = line.at(i);
        if (c.isSpace()) {
            ++i;
            continue;
        }
        if (startsComment(line, i)) {
            add(tokens, i, line.size(), Kind::Comment);
            break;
        }
        if (keyAllowed && c == QLatin1Char('-')
            && (i + 1 == line.size() || line.at(i + 1).isSpace())) {
            ++i;
            keyIndent = i;
            continue;
        }
        if (keyAllowed) {
            const int length = matchAt(key, line, i);
            if (length > 0) {
                if (keyIndent != indent)
                    keyIndent = i;
                i += length;
                add(tokens, start, i, Kind::Attribute);
                i = skipSpaces(line, i) + 1;
                keyAllowed = false;
                continue;
            }
        }
        keyAllowed = false;
        if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            const qsizetype end = stringEnd(line, i, c == QLatin1Char('"'));
            i = end < 0 ? line.size() : end;
            add(tokens, start, i, Kind::String);
            if (end < 0)
                return c == QLatin1Char('"') ? Double : Single;
        } else if (c == QLatin1Char('&') || c == QLatin1Char('*') || c == QLatin1Char('!')) {
            while (i < line.size() && !line.at(i).isSpace() && line.at(i) != QLatin1Char(',')
                   && line.at(i) != QLatin1Char(']') && line.at(i) != QLatin1Char('}'))
                ++i;
            add(tokens, start, i, Kind::Entity);
        } else if (c == QLatin1Char('|') || c == QLatin1Char('>')) {
            static const QRegularExpression header(
                QStringLiteral("[|>][+\\-0-9]*\\s*(?:\\s#.*)?$"));
            if (line.size() - i < 200 && matchAt(header, line, i) > 0) {
                add(tokens, i, i + 1, Kind::Keyword);
                // La sangría se guarda con tope: el estado es un entero.
                return Block | (int(qMin<qsizetype>(keyIndent, 100000)) << 2);
            }
            ++i;
        } else if (QStringLiteral("[]{},").contains(c)) {
            keyAllowed = c == QLatin1Char('{') || c == QLatin1Char(',');
            flow = flow || c == QLatin1Char('{') || c == QLatin1Char('[');
            ++i;
        } else {
            while (i < line.size() && !startsComment(line, i)
                   && !(flow && QStringLiteral("[]{},").contains(line.at(i))))
                ++i;
            addScalar(line, start, i, tokens);
        }
    }
    return Normal;
}

int scanIni(const QString &line, int state, QList<Token> *tokens)
{
    // Estado: cadena de varias líneas de TOML abierta: 1 = `"""`, 2 = `'''`.
    state = qMax(0, state);
    qsizetype i = 0;
    const auto closeLong = [&](int which, qsizetype start, qsizetype from) {
        const QString quotes = which == 1 ? QStringLiteral("\"\"\"") : QStringLiteral("'''");
        const qsizetype end = line.indexOf(quotes, from);
        i = end < 0 ? line.size() : end + 3;
        add(tokens, start, i, Kind::String);
        return end >= 0;
    };
    if (state > 0) {
        if (!closeLong(state, 0, 0))
            return state;
    } else {
        i = skipSpaces(line, 0);
        if (i == line.size())
            return 0;
        const QChar c = line.at(i);
        if (c == QLatin1Char('#') || c == QLatin1Char(';')) {
            add(tokens, i, line.size(), Kind::Comment);
            return 0;
        }
        if (c == QLatin1Char('[')) {
            const qsizetype end = line.lastIndexOf(QLatin1Char(']'));
            const qsizetype hash = line.indexOf(QLatin1String(" #"), i);
            const qsizetype close =
                hash > 0 ? line.lastIndexOf(QLatin1Char(']'), hash) : end;
            // `[sección]`; las líneas interiores de una lista de TOML acaban en coma.
            if (close > i && !line.trimmed().endsWith(QLatin1Char(','))) {
                add(tokens, i, close + 1, Kind::Tag);
                i = close + 1;
            }
        } else {
            static const QRegularExpression key(
                QStringLiteral("(?:\"[^\"]*\"|'[^']*'|[^=:\"'#;\\[\\]{},])+(?=[=:])"));
            const int length = matchAt(key, line, i);
            if (length > 0) {
                qsizetype end = i + length;
                while (end > i && line.at(end - 1).isSpace())
                    --end;
                add(tokens, i, end, Kind::Attribute);
                i += length + 1;
            }
        }
    }

    while (i < line.size()) {
        const qsizetype start = i;
        const QChar c = line.at(i);
        if (c.isSpace() || QStringLiteral("[]{},=").contains(c)) {
            ++i;
        } else if (startsComment(line, i)
                   || (c == QLatin1Char(';') && line.at(qMax<qsizetype>(0, i - 1)).isSpace())) {
            add(tokens, i, line.size(), Kind::Comment);
            break;
        } else if (line.mid(i, 3) == QLatin1String("\"\"\"") || line.mid(i, 3) == QLatin1String("'''")) {
            const int which = c == QLatin1Char('"') ? 1 : 2;
            if (!closeLong(which, i, i + 3))
                return which;
        } else if ((c == QLatin1Char('"') || c == QLatin1Char('\''))
                   && stringEnd(line, i, c == QLatin1Char('"')) > 0) {
            i = stringEnd(line, i, c == QLatin1Char('"'));
            add(tokens, start, i, Kind::String);
        } else {
            ++i;
            while (i < line.size() && !startsComment(line, i)
                   && !(line.at(i) == QLatin1Char(';') && line.at(i - 1).isSpace())
                   && !QStringLiteral("[]{},").contains(line.at(i)))
                ++i;
            addScalar(line, start, i, tokens);
        }
    }
    return 0;
}

}  // namespace mddatasyntax
