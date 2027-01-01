/// \file
/// \brief Implementación del análisis léxico de HTML, XML y DTD.

#include "htmlsyntax.h"

#include <QRegularExpression>

namespace mdhtmlsyntax {

namespace {

enum Mode { Text, InTag, InComment, DoubleQuoted, SingleQuoted, Raw, CData, Instruction };
enum RawTag { NoRaw, Script, Style, Doctype };

// El estado de una línea a otra: el modo y si la etiqueta en curso abre un contenido
// que no es HTML (o es un `<!DOCTYPE`, que puede llevar declaraciones entre corchetes).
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

int scanLine(const QString &line, int state, QList<Token> *tokens, Dialect dialect)
{
    static const QRegularExpression dtdWord(QStringLiteral(
        "\\A(?:EMPTY|ANY|CDATA|NDATA|ID|IDREFS?|ENTITY|ENTITIES|NMTOKENS?|NOTATION|SYSTEM"
        "|PUBLIC|INCLUDE|IGNORE)\\z"));
    static const QRegularExpression parameter(QStringLiteral("%[\\w:.-]+;"));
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
        case CData:
            if (until(QStringLiteral("]]>"))) {
                add(i - 3, i, Kind::Tag);
                s.mode = Text;
            }
            break;
        case Instruction:
            if (until(QStringLiteral("?>"))) {
                add(i - 2, i, Kind::Tag);
                s.mode = Text;
            }
            break;
        case InTag:
            if (dialect == Dialect::Dtd && c == QLatin1Char('%')) {
                const int length = mdsyntax::matchAt(parameter, line, i);
                i += qMax(1, length);
                add(start, start + length, Kind::Entity);
            } else if (dialect == Dialect::Dtd && c == QLatin1Char('#')) {
                ++i;
                while (i < size && isNameChar(line.at(i)))
                    ++i;
                add(start, i, Kind::Keyword);
            } else if (c == QLatin1Char('>')) {
                add(i, i + 1, Kind::Tag);
                ++i;
                s.mode = s.raw == Script || s.raw == Style ? Raw : Text;
            } else if (s.raw == Doctype && c == QLatin1Char('[')) {
                // Lo de dentro es como lo de fuera: declaraciones y comentarios.
                ++i;
                s = {};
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
                const bool word = dialect == Dialect::Dtd
                                  && dtdWord.match(line.mid(start, i - start)).hasMatch();
                add(start, i, word ? Kind::Keyword : Kind::Attribute);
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
            } else if (dialect != Dialect::Html && line.mid(i, 9) == QLatin1String("<![CDATA[")) {
                s.mode = CData;
                i += 9;
                add(start, i, Kind::Tag);
            } else if (dialect == Dialect::Dtd && c == QLatin1Char('%')) {
                const int length = mdsyntax::matchAt(parameter, line, i);
                i += qMax(1, length);
                add(start, start + length, Kind::Entity);
            } else if (c == QLatin1Char('<')) {
                int j = i + 1;
                const bool closing = j < size && line.at(j) == QLatin1Char('/');
                if (closing
                    || (j < size && (line.at(j) == QLatin1Char('!') || line.at(j) == QLatin1Char('?'))))
                    ++j;
                const int name = j;
                if (j < size
                    && (line.at(j).isLetter()
                        || (dialect != Dialect::Html
                            && (line.at(j) == QLatin1Char('_') || line.at(j) == QLatin1Char(':')))))
                    while (j < size && isNameChar(line.at(j)))
                        ++j;
                if (j == name) {  // un «<» suelto es texto
                    ++i;
                    break;
                }
                const QString tag = line.mid(name, j - name).toLower();
                // Solo `<?xml …?>` y `<?xml-stylesheet …?>` llevan atributos: en las demás, un
                // apóstrofo es texto.
                const bool instruction = dialect != Dialect::Html
                                         && line.at(i + 1) == QLatin1Char('?')
                                         && !tag.startsWith(QLatin1String("xml"));
                s.mode = instruction ? Instruction : InTag;
                const bool doctype = dialect != Dialect::Html
                                     && line.at(i + 1) == QLatin1Char('!')
                                     && tag == QLatin1String("doctype");
                s.raw = doctype                               ? Doctype
                        : closing || dialect != Dialect::Html ? NoRaw
                        : tag == QLatin1String("script")    ? Script
                        : tag == QLatin1String("style")     ? Style
                                                            : NoRaw;
                i = j;
                add(start, i, Kind::Tag);
            } else if (c == QLatin1Char('&')) {
                const int length = mdsyntax::matchAt(entity, line, i);
                i += qMax(1, length);
                add(start, start + length, Kind::Entity);
            } else {
                ++i;
            }
            break;
        }
    }
    return pack(s);
}

}  // namespace mdhtmlsyntax
