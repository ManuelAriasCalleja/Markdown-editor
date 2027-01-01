/// \file
/// \brief Implementación del formato de JSON y XML.

#include "datalayout.h"

#include "xmlmarkup.h"

#include <QHash>
#include <QList>
#include <QRegularExpression>

#include <utility>

namespace mdlayout {

namespace {

// No QChar::isSpace(): un espacio duro es contenido, no separación.
bool isBlank(QChar c)
{
    return c == QLatin1Char(' ') || c == QLatin1Char('\t') || c == QLatin1Char('\n')
           || c == QLatin1Char('\r');
}

// Lo escrito y su sangría. Sin `unit`, todo seguido.
class Writer
{
public:
    Writer(qsizetype sourceSize, const QString *unit)
        // Con miles de niveles la sangría crece con el cuadrado: hay que ponerle un tope.
        : m_limit(sourceSize * 40 + 1'000'000), m_unit(unit)
    {
        m_out.reserve(sourceSize);
    }

    bool isPretty() const { return m_unit != nullptr; }
    bool tooBig() const { return m_out.size() > m_limit; }
    bool isEmpty() const { return m_out.isEmpty(); }
    void put(QStringView text) { m_out += text; }
    void put(QChar c) { m_out += c; }
    void newLine(qsizetype depth, bool blankLineBefore = false)
    {
        if (!isPretty())
            return;
        m_out += QLatin1String(blankLineBefore ? "\n\n" : "\n");
        for (qsizetype i = 0; i < depth && !tooBig(); ++i)
            m_out += *m_unit;
    }
    QString take(const QString &source)
    {
        if (source.endsWith(QLatin1Char('\n')))
            m_out += QLatin1Char('\n');
        return m_out;
    }

private:
    QString m_out;
    qsizetype m_limit;
    const QString *m_unit;
};

void writeJson(const QString &text, Writer &out)
{
    qsizetype depth = 0;
    for (qsizetype i = 0; i < text.size() && !out.tooBig(); ++i) {
        const QChar c = text.at(i);
        if (isBlank(c))
            continue;
        switch (c.unicode()) {
        case '"': {
            const qsizetype start = i++;
            while (i < text.size() && text.at(i) != QLatin1Char('"'))
                i += text.at(i) == QLatin1Char('\\') ? 2 : 1;
            out.put(QStringView(text).mid(start, i - start + 1));
            break;
        }
        case '{':
        case '[': {
            out.put(c);
            qsizetype next = i + 1;
            while (next < text.size() && isBlank(text.at(next)))
                ++next;
            if (next < text.size()
                && (text.at(next) == QLatin1Char('}') || text.at(next) == QLatin1Char(']'))) {
                out.put(text.at(next));  // vacío: en la misma línea
                i = next;
            } else {
                out.newLine(++depth);
            }
            break;
        }
        case '}':
        case ']':
            out.newLine(--depth);
            out.put(c);
            break;
        case ',':
            out.put(c);
            out.newLine(depth);
            break;
        case ':':
            out.put(c);
            if (out.isPretty())
                out.put(QLatin1Char(' '));
            break;
        default:
            out.put(c);
        }
    }
}

struct XmlToken {
    enum Kind { Blank, Text, Comment, Other, Start, End, Empty };
    Kind kind;
    qsizetype start;
    qsizetype end;
    qsizetype close = -1;     // Start: índice de la etiqueta que lo cierra
    bool asIs = false;        // Start: su interior no se toca
    bool hasElements = false; // Start: tiene algún elemento dentro
};

// Qué prefijos (el vacío, el de por defecto) son XHTML en cada sitio.
class XhtmlPrefixes
{
public:
    // Una hoja XSLT no es XHTML aunque lo genere, y sus espacios sueltos no cuentan: ahí solo
    // vale lo que declare la propia etiqueta.
    explicit XhtmlPrefixes(const QString &text)
        : m_xslt(text.contains(QLatin1String("http://www.w3.org/1999/XSL/Transform"))) {}

    // `depth`: cuántos elementos hay abiertos fuera de este.
    bool isXhtml(QStringView tag, const QString &prefix, qsizetype depth)
    {
        static const QRegularExpression declaration(QStringLiteral(
            "\\sxmlns(?::([^\\s=]+))?\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)')"));
        bool own = false;
        while (!m_declared.isEmpty() && m_declared.last().first >= depth)
            m_bound[m_declared.takeLast().second].removeLast();
        if (tag.contains(QLatin1String("xmlns"))) {
            for (auto it = declaration.globalMatchView(tag); it.hasNext();) {
                const QRegularExpressionMatch m = it.next();
                const QString name = m.captured(1);
                m_bound[name].append(m.captured(2) + m.captured(3)
                                     == QLatin1String("http://www.w3.org/1999/xhtml"));
                m_declared.append({depth, name});
                own = own || name == prefix;
            }
        }
        const QList<bool> bound = m_bound.value(prefix);
        return !bound.isEmpty() && bound.last() && (own || !m_xslt);
    }

private:
    QHash<QString, QList<bool>> m_bound;
    QList<std::pair<qsizetype, QString>> m_declared;
    bool m_xslt;
};

// ¿Dice la propia etiqueta que los espacios de dentro son contenido?
bool keepsSpaces(QStringView tag, bool svg, XhtmlPrefixes &prefixes, qsizetype depth)
{
    static const QRegularExpression name(QStringLiteral("^<(?:([^\\s/>:]+):)?([^\\s/>]+)"));
    static const QRegularExpression preserve(
        QStringLiteral("\\sxml:space\\s*=\\s*[\"']preserve[\"']"));
    const QRegularExpressionMatch m = name.matchView(tag);
    const bool xhtml = prefixes.isXhtml(tag, m.captured(1), depth);
    if (xhtml || preserve.matchView(tag).hasMatch())
        return true;
    return svg && m.capturedView(2) == QLatin1String("text");
}

QList<XmlToken> xmlTokens(const QString &text)
{
    const bool svg = text.contains(QLatin1String("http://www.w3.org/2000/svg"));
    XhtmlPrefixes prefixes(text);
    QList<XmlToken> tokens;
    QList<qsizetype> open;
    const auto markAsIs = [&] {
        if (!open.isEmpty())
            tokens[open.last()].asIs = true;
    };
    for (qsizetype at = 0; at < text.size(); at = tokens.constLast().end) {
        XmlToken token{XmlToken::Other, at, at};
        if (text.at(at) != QLatin1Char('<')) {
            token.end = text.indexOf(QLatin1Char('<'), at);
            if (token.end < 0)
                token.end = text.size();
            token.kind = XmlToken::Blank;
            for (qsizetype i = at; i < token.end && token.kind == XmlToken::Blank; ++i)
                if (!isBlank(text.at(i)))
                    token.kind = XmlToken::Text;
            if (token.kind == XmlToken::Text)
                markAsIs();
            tokens.append(token);
            continue;
        }
        token.end = mdxml::markupEnd(text, at);
        const QStringView raw = QStringView(text).mid(at, token.end - at);
        if (raw.startsWith(QLatin1String("<!--"))) {
            token.kind = XmlToken::Comment;
        } else if (raw.startsWith(QLatin1String("<![CDATA["))) {
            token.kind = XmlToken::Text;
            markAsIs();
        } else if (raw.startsWith(QLatin1String("</"))) {
            token.kind = XmlToken::End;
            if (!open.isEmpty()) {
                XmlToken &start = tokens[open.takeLast()];
                start.close = tokens.size();
                start.asIs = start.asIs || !start.hasElements;
            }
        } else if (!raw.startsWith(QLatin1String("<?")) && !raw.startsWith(QLatin1String("<!"))) {
            token.kind = raw.endsWith(QLatin1String("/>")) ? XmlToken::Empty : XmlToken::Start;
            token.asIs = keepsSpaces(raw, svg, prefixes, open.size());
            if (!open.isEmpty())
                tokens[open.last()].hasElements = true;
            // Dos elementos separados por un espacio en la misma línea, aunque haya entre ellos
            // comentarios o instrucciones.
            const qsizetype n = tokens.size();
            qsizetype before = n - 1;
            bool spaced = false;
            bool sameLine = true;
            for (; before >= 0; --before) {
                const XmlToken &t = tokens.at(before);
                if (t.kind == XmlToken::Blank) {
                    spaced = true;
                    sameLine = sameLine && !QStringView(text).mid(t.start, t.end - t.start)
                                                .contains(QLatin1Char('\n'));
                } else if (t.kind != XmlToken::Comment && t.kind != XmlToken::Other) {
                    break;
                }
            }
            if (spaced && sameLine && before >= 0
                && (tokens.at(before).kind == XmlToken::End
                    || tokens.at(before).kind == XmlToken::Empty))
                markAsIs();
            if (token.kind == XmlToken::Start)
                open.append(n);
        }
        tokens.append(token);
    }
    return tokens;
}

void writeXml(const QString &text, Writer &out)
{
    const QList<XmlToken> tokens = xmlTokens(text);
    qsizetype depth = 0;
    for (qsizetype k = 0; k < tokens.size() && !out.tooBig(); ++k) {
        const XmlToken &token = tokens.at(k);
        if (token.kind == XmlToken::Blank)
            continue;
        if (token.kind == XmlToken::End)
            --depth;
        if (!out.isEmpty()) {
            const bool spaced = tokens.at(k - 1).kind == XmlToken::Blank;
            const qsizetype jumps =
                spaced ? QStringView(text)
                             .mid(tokens.at(k - 1).start, token.start - tokens.at(k - 1).start)
                             .count(QLatin1Char('\n'))
                       : 0;
            if (token.kind == XmlToken::Comment && spaced && jumps == 0 && out.isPretty()) {
                out.put(QLatin1Char(' '));  // un comentario al final de la línea sigue ahí
            } else {
                // Una línea en blanco entre hermanos separa grupos: se conserva.
                const bool afterOpening = k >= 2 && tokens.at(k - 2).kind == XmlToken::Start;
                out.newLine(depth, jumps > 1 && !afterOpening && token.kind != XmlToken::End);
            }
        }
        const bool whole = token.kind == XmlToken::Start && token.asIs && token.close > k;
        const qsizetype end = whole ? tokens.at(token.close).end : token.end;
        out.put(QStringView(text).mid(token.start, end - token.start));
        if (whole)
            k = token.close;
        else if (token.kind == XmlToken::Start)
            ++depth;
    }
}

void write(const QString &text, mdformat::Check kind, Writer &out)
{
    if (kind == mdformat::Check::Json)
        writeJson(text, out);
    else
        writeXml(text, out);
}

}  // namespace

bool supports(const mdformat::Format &format)
{
    return format.check != mdformat::Check::None && !format.webPage;
}

std::optional<QString> pretty(const QString &text, mdformat::Check kind, const QString &unit)
{
    Writer out(text.size(), &unit);
    write(text, kind, out);
    if (out.tooBig())
        return std::nullopt;
    return out.take(text);
}

QString compact(const QString &text, mdformat::Check kind)
{
    Writer out(text.size(), nullptr);
    write(text, kind, out);
    return out.take(text);
}

int samePlace(const QString &from, int position, const QString &to)
{
    qsizetype pending = 0;  // signos que quedan delante del cursor
    for (qsizetype i = 0; i < qMin(qsizetype(position), from.size()); ++i)
        if (!isBlank(from.at(i)))
            ++pending;
    qsizetype at = 0;
    for (; at < to.size() && pending > 0; ++at)
        if (!isBlank(to.at(at)))
            --pending;
    return int(at);
}

}  // namespace mdlayout
