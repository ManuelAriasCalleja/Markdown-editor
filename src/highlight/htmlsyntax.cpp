/// \file
/// \brief Implementación del análisis léxico de HTML.

#include "htmlsyntax.h"

#include <QRegularExpression>

namespace mdhtmlsyntax {

namespace {

enum Mode { Text, InTag, InComment, DoubleQuoted, SingleQuoted, Raw };
enum RawTag { NoRaw, Script, Style };

// El estado de una línea a otra: el modo y si la etiqueta en curso abre un contenido
// que no es HTML.
struct State {
    int mode = Text;
    int raw = NoRaw;
};

State unpack(int state) { return state > 0 ? State{state & 7, state >> 3} : State{}; }
int pack(State s) { return s.mode | (s.raw << 3); }

bool isNameChar(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('-') || c == QLatin1Char('_')
           || c == QLatin1Char(':') || c == QLatin1Char('.');
}

}  // namespace

int scanLine(const QString &line, int state, QList<Token> *tokens)
{
    static const QRegularExpression entity(
        QStringLiteral("&(?:[A-Za-z][A-Za-z0-9]*|#[0-9]+|#[xX][0-9A-Fa-f]+);"));

    State s = unpack(state);
    const int size = int(line.size());
    int i = 0;
    const auto add = [&](int start, int end, Kind kind) {
        if (end > start)
            tokens->append({start, end - start, kind});
    };
    // Avanza hasta después de `end` (o al final, si no está) y dice si lo encontró.
    const auto until = [&](const QString &end) {
        const qsizetype at = line.indexOf(end, i, Qt::CaseInsensitive);
        i = at < 0 ? size : int(at + end.size());
        return at >= 0;
    };

    while (i < size) {
        const int start = i;
        const QChar c = line.at(i);
        switch (s.mode) {
        case InComment:
            if (until(QStringLiteral("-->")))
                s.mode = Text;
            add(start, i, Kind::Comment);
            break;
        case DoubleQuoted:
        case SingleQuoted:
            if (until(s.mode == DoubleQuoted ? QStringLiteral("\"") : QStringLiteral("'")))
                s.mode = InTag;
            add(start, i, Kind::String);
            break;
        case Raw: {
            const QString close =
                s.raw == Script ? QStringLiteral("</script") : QStringLiteral("</style");
            if (until(close)) {
                add(i - int(close.size()), i, Kind::Tag);
                s = {InTag, NoRaw};
            }
            break;
        }
        case InTag:
            if (c == QLatin1Char('>')) {
                add(i, i + 1, Kind::Tag);
                ++i;
                s.mode = s.raw == NoRaw ? Text : Raw;
            } else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
                ++i;
                s.mode = c == QLatin1Char('"') ? DoubleQuoted : SingleQuoted;
                add(start, i, Kind::String);
            } else if (c == QLatin1Char('=')) {
                ++i;
                while (i < size && line.at(i).isSpace())
                    ++i;
                // Valor sin comillas (`width=20`).
                const int value = i;
                if (i < size && line.at(i) != QLatin1Char('"')
                    && line.at(i) != QLatin1Char('\'')) {
                    while (i < size && !line.at(i).isSpace() && line.at(i) != QLatin1Char('>'))
                        ++i;
                    add(value, i, Kind::String);
                }
            } else if (isNameChar(c)) {
                while (i < size && isNameChar(line.at(i)))
                    ++i;
                add(start, i, Kind::Attribute);
            } else {
                add(i, i + (c == QLatin1Char('/') ? 1 : 0), Kind::Tag);
                ++i;
            }
            break;
        default:
            if (line.mid(i, 4) == QLatin1String("<!--")) {
                s.mode = InComment;
                i += 4;
                add(start, i, Kind::Comment);
            } else if (c == QLatin1Char('<')) {
                int j = i + 1;
                const bool closing = j < size && line.at(j) == QLatin1Char('/');
                if (closing
                    || (j < size && (line.at(j) == QLatin1Char('!') || line.at(j) == QLatin1Char('?'))))
                    ++j;
                const int name = j;
                if (j < size && line.at(j).isLetter())
                    while (j < size && isNameChar(line.at(j)))
                        ++j;
                if (j == name) {  // un «<» suelto es texto
                    ++i;
                    break;
                }
                const QString tag = line.mid(name, j - name).toLower();
                s.mode = InTag;
                s.raw = closing                          ? NoRaw
                        : tag == QLatin1String("script") ? Script
                        : tag == QLatin1String("style")  ? Style
                                                         : NoRaw;
                i = j;
                add(start, i, Kind::Tag);
            } else if (c == QLatin1Char('&')) {
                const QRegularExpressionMatch m = entity.match(
                    line, i, QRegularExpression::NormalMatch,
                    QRegularExpression::AnchorAtOffsetMatchOption);
                i += m.hasMatch() ? int(m.capturedLength()) : 1;
                add(start, m.hasMatch() ? i : start, Kind::Entity);
            } else {
                ++i;
            }
            break;
        }
    }
    return pack(s);
}

}  // namespace mdhtmlsyntax
