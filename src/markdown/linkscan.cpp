/// \file
/// \brief Implementación de la búsqueda de enlaces.

#include "linkscan.h"

#include <algorithm>

#include <QRegularExpression>
#include <QStringList>

#include "codespanfix.h"
#include "fencescan.h"
#include "htmlentities.h"
#include "mathblocks.h"
#include "rawhtml.h"
#include "signs.h"

namespace mdlinkscan {

namespace {

constexpr QChar kEdge(0);  // entre un párrafo o una celda y otro

// Los espacios de dentro de un enlace; si hay un salto, también el prefijo de la línea siguiente.
qsizetype pastSpaces(const QString &text, qsizetype i)
{
    bool line = false;
    for (; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\n'))
            line = true;
        else if (c != QLatin1Char(' ') && c != QLatin1Char('\t') && !(line && c == QLatin1Char('>')))
            break;
    }
    return i;
}

bool isEscape(const QString &text, qsizetype i)
{
    return text.at(i) == QLatin1Char('\\') && i + 1 < text.size() && isAsciiPunct(text.at(i + 1));
}

// Dónde acaba lo que abre el signo de `i` y cierra `close`, o -1.
qsizetype closing(const QString &text, qsizetype i, QChar close)
{
    const QChar open = text.at(i);
    for (++i; i < text.size() && text.at(i) != kEdge; ++i) {
        if (isEscape(text, i))
            ++i;
        else if (text.at(i) == close)
            return i + 1;
        else if (text.at(i) == open || (open == QLatin1Char('<') && text.at(i) == QLatin1Char('\n')))
            return -1;
    }
    return -1;
}

// El destino y el título entre los paréntesis que se abren en `i`. Devuelve dónde acaban, o -1.
qsizetype targetFrom(const QString &text, qsizetype i, Link &link)
{
    i = pastSpaces(text, i + 1);
    link.targetStart = i;
    if (i >= text.size())
        return -1;
    if (text.at(i) == QLatin1Char('<')) {
        i = closing(text, i, QLatin1Char('>'));
        if (i < 0)
            return -1;
    } else {
        int depth = 0;
        for (; i < text.size() && text.at(i).unicode() > 0x20; ++i) {
            if (isEscape(text, i)) {
                ++i;
            } else if (text.at(i) == QLatin1Char('(')) {
                if (++depth > 32)  // el tope que pone también el lector de Qt
                    return -1;
            } else if (text.at(i) == QLatin1Char(')')) {
                if (depth == 0)
                    break;
                --depth;
            }
        }
        if (depth != 0 || i >= text.size())
            return -1;
    }
    link.targetEnd = i;
    const qsizetype next = pastSpaces(text, i);
    if (next >= text.size())
        return -1;
    const QChar quote = text.at(next);
    if (next > i
        && (quote == QLatin1Char('"') || quote == QLatin1Char('\'') || quote == QLatin1Char('('))) {
        link.titleStart = next;
        link.titleEnd = closing(text, next, quote == QLatin1Char('(') ? QLatin1Char(')') : quote);
        if (link.titleEnd < 0)
            return -1;
        i = pastSpaces(text, link.titleEnd);
    } else {
        i = next;
    }
    return i < text.size() && text.at(i) == QLatin1Char(')') ? i + 1 : -1;
}

// El rótulo `[…]` que empieza en `i`: dónde acaba, o -1.
qsizetype labelEnd(const QString &text, qsizetype i)
{
    if (i >= text.size() || text.at(i) != QLatin1Char('['))
        return -1;
    return closing(text, i, QLatin1Char(']'));
}

void blank(QString &text, qsizetype from, qsizetype to)
{
    std::fill(text.begin() + from, text.begin() + to, kEdge);
}

// ¿Puede ir una definición justo debajo de esta línea, aunque no esté en blanco? `start` es donde
// empieza y `end` donde acaba.
bool endsBlock(const QString &markdown, qsizetype start, qsizetype end)
{
    static const QRegularExpression ruleRe(QStringLiteral(
        "^[ \\t>]*(?:[-*_][ \\t]*){3,}$"
        "|^[ \\t]*>[ \\t>]*\\[!(?:NOTE|TIP|IMPORTANT|WARNING|CAUTION)\\][ \\t]*$"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression leadRe(
        QStringLiteral("^[ \\t>]*(?:(?:[-*+]|\\d{1,9}[.)])[ \\t]+[ \\t>]*)*$"));
    const QStringView line = QStringView{markdown}.mid(start, end - start);
    if (ruleRe.matchView(line).hasMatch())
        return true;
    // Un comentario acaba en la línea en la que se cierra, si era un bloque y no parte de un texto.
    const qsizetype close = line.indexOf(QLatin1String("-->"));
    if (close < 0)
        return false;
    const qsizetype open = QStringView{markdown}.left(start + close).lastIndexOf(QLatin1String("<!--"));
    if (open < 0)
        return false;
    const qsizetype first = open > 0 ? markdown.lastIndexOf(QLatin1Char('\n'), open - 1) + 1 : 0;
    return leadRe.matchView(QStringView{markdown}.mid(first, open - first)).hasMatch()
           && !QStringView{markdown}.mid(open, start + close - open).contains(QLatin1String("-->"));
}

// Las líneas que siguen a un párrafo de su cita por encima de otra que va sin su `>`. Se le pregunta
// por ellas en orden.
class LazyLines
{
public:
    explicit LazyLines(const QString &markdown) : m_markdown(markdown) {}

    /// \brief ¿Lo hace la que empieza en `start`?
    bool follows(qsizetype start)
    {
        const auto level = [](const QString &line) {
            return QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>'));
        };
        goTo(start);
        if (m_row == 0 || !m_places.at(m_row).afterText)
            return false;
        const QString &above = m_lines.at(m_row - 1);
        return !above.trimmed().isEmpty() && level(above) < level(m_lines.at(m_row));
    }

    // ¿Sigue al párrafo de antes la que empieza en `start`, aunque parezca un elemento de lista?
    bool isText(qsizetype start)
    {
        goTo(start);
        return m_places.at(m_row).goesOn;
    }

    // ¿Es la línea de encima el subrayado de un título? Sin un texto encima, es texto.
    bool belowUnderline(qsizetype start)
    {
        static const QRegularExpression re(QStringLiteral("^[ \\t>]*(?:=+|-+)[ \\t]*$"));
        goTo(start);
        return m_row > 0 && m_places.at(m_row - 1).goesOn && !m_places.at(m_row - 1).deep
               && !m_places.at(m_row).goesOn && re.match(m_lines.at(m_row - 1)).hasMatch();
    }

    // ¿Es la línea de encima una viñeta sin nada detrás?
    bool belowBullet(qsizetype start)
    {
        goTo(start);
        return m_row > 0 && m_places.at(m_row - 1).inner > m_places.at(m_row - 1).content
               && mdfence::isBareBullet(m_lines.at(m_row - 1));
    }

private:
    void goTo(qsizetype start)
    {
        if (m_lines.isEmpty()) {
            m_lines = m_markdown.split(QLatin1Char('\n'));
            mdfence::indentedCode(m_lines, nullptr, &m_places);
        }
        m_row += QStringView{m_markdown}.mid(m_counted, start - m_counted).count(QLatin1Char('\n'));
        m_counted = start;
    }

    const QString &m_markdown;
    QStringList m_lines;
    QList<mdfence::Place> m_places;
    qsizetype m_counted = 0;
    qsizetype m_row = 0;  // la línea de `m_counted`
};

// `[^a]:` es una nota al pie, pero `[^]:` y `[^a b]:`, no. La `>` de una línea en blanco de la cita no es
// un destino.
QList<Definition> definitionsIn(const QString &markdown, const QString &mask)
{
    static const QRegularExpression re(QStringLiteral(
        "^([ \\t>]*+(?:(?:[-*+]|\\d{1,9}[.)])[ \\t]++[ \\t>]*+)*+)\\[((?!\\^[^\\]\\s]+\\])%1++)\\]:"
        "[ \\t]*(?:\\n[ \\t>]*+)?(<[^<>\\n]*>|[^\\s<]\\S*)"
        "(?:(?:[ \\t]+|[ \\t]*\\n[ \\t>]*)(\"(?:\\\\.|[^\"\\\\\\n]|\\n(?![ \\t>]*(?:\\n|$)))*\""
        "|'(?:\\\\.|[^'\\\\\\n]|\\n(?![ \\t>]*(?:\\n|$)))*'"
        "|\\((?:\\\\.|[^()\\\\\\n]|\\n(?![ \\t>]*(?:\\n|$)))*\\)))?[ \\t]*$").arg(QLatin1String(kLabelPart)),
        QRegularExpression::MultilineOption);
    QList<Definition> found;
    if (!markdown.contains(QLatin1String("]:")))
        return found;
    qsizetype last = -1;
    LazyLines lazy(markdown);
    for (const QRegularExpressionMatch &m : re.globalMatch(markdown)) {
        const qsizetype start = m.capturedStart();
        const qsizetype at = m.capturedEnd(1);
        // El rótulo puede ocupar varias líneas, pero de un solo párrafo.
        if (mask.at(at) != QLatin1Char('[') || m.capturedView(2).trimmed().isEmpty()
            || QStringView{mask}.mid(at, m.capturedLength(2) + 2).contains(kEdge))
            continue;
        // No puede interrumpir un párrafo, y un número que no es el 1 tampoco.
        static const QRegularExpression markerRe(QStringLiteral("[-*+.)]"));
        if (m.capturedView(1).contains(markerRe)) {
            if (lazy.isText(start))
                continue;
        } else if (start > 0 && start - 1 != last
                   && (mask.at(start - 1) != kEdge || lazy.follows(start) || lazy.isText(start))) {
            const qsizetype above = start > 1 ? markdown.lastIndexOf(QLatin1Char('\n'), start - 2) + 1 : 0;
            if (!endsBlock(markdown, above, start - 1) && !lazy.belowBullet(start)
                && !lazy.belowUnderline(start))
                continue;
        }
        Definition d;
        d.start = at;
        d.end = last = m.capturedEnd();
        d.label = m.captured(2);
        d.targetStart = m.capturedStart(3);
        d.targetEnd = m.capturedEnd(3);
        if (m.hasCaptured(4)) {
            d.titleStart = m.capturedStart(4);
            d.titleEnd = m.capturedEnd(4);
        }
        found << d;
    }
    return found;
}

// ¿Puede empezar ahí una dirección suelta? Al principio de una línea o de su cita, tras un espacio o
// tras `(`, `*`, `_` o `~`; también si es una entidad, que viaja disfrazada.
bool startsAddress(const QString &markdown, const QString &mask, qsizetype at)
{
    if (at == 0)
        return true;
    QChar c = mask.at(at - 1);
    if (at > 1 && mask.at(at - 2) == mdsigns::kSign) {
        const QString sign = mdsigns::decoded(mask.mid(at - 2, 2));
        if (sign.isEmpty())
            return false;
        c = sign.front();
    }
    if (c == QLatin1Char('>')) {
        // En el texto y no en `mask`, donde un enlace parece el borde de un párrafo.
        const qsizetype line = at > 1 ? markdown.lastIndexOf(QLatin1Char('\n'), at - 2) + 1 : 0;
        static const QRegularExpression leadRe(QStringLiteral("^(?:[ \\t>]|(?:[-*+]|\\d{1,9}[.)])[ \\t])*$"));
        // También tras un correo entre `<>`, que al guardar es un enlace como los demás.
        static const QRegularExpression mailRe(QStringLiteral("<[A-Za-z0-9._+-]+@[A-Za-z0-9.-]+>$"));
        const qsizetype open = mask.lastIndexOf(QLatin1Char('<'), at - 1);
        return leadRe.matchView(QStringView{markdown}.mid(line, at - line)).hasMatch()
               || (open >= 0 && at - open < 256 && (open == 0 || !isEscape(mask, open - 1))
                   && mailRe.matchView(QStringView{mask}.mid(open, at - open)).hasMatch());
    }
    return c == kEdge || c.isSpace() || QStringLiteral("(*_~").contains(c);
}

}  // namespace

bool isAsciiPunct(QChar c)
{
    return c.unicode() > 0x20 && c.unicode() < 0x7F && !c.isLetterOrNumber();
}

QString singleLine(const QString &label)
{
    static const QRegularExpression breakRe(QStringLiteral("\\n[ \\t>]*"));
    return QString(label).replace(breakRe, QStringLiteral(" ")).simplified();
}

QString normalized(const QString &label)
{
    return singleLine(label).toCaseFolded();
}

QString masked(const QString &markdown)
{
    QString mask(markdown.size(), kEdge);
    const auto texts = mdcodespan::outsideCode(markdown);
    for (const mdcodespan::Range &range : texts)
        std::copy(markdown.begin() + range.start, markdown.begin() + range.end, mask.begin() + range.start);
    const auto spans = mdcodespan::inlineCode(markdown);
    for (const mdcodespan::Range &range : spans)
        std::fill(mask.begin() + range.start, mask.begin() + range.end, QLatin1Char('`'));
    return mask;
}

QList<Definition> definitions(const QString &markdown)
{
    return markdown.contains(QLatin1String("]:")) ? definitionsIn(markdown, masked(markdown))
                                                  : QList<Definition>();
}

// Dónde un `[x]` no usa su definición, aunque lo parezca: un bloque de HTML, una etiqueta, un comentario, una
// fórmula y la casilla de una tarea. Por orden.
static QList<mdcodespan::Range> withoutLinks(const QString &markdown, const QString &mask)
{
    static const QRegularExpression taskRe(
        QStringLiteral("^(?:[ \\t]|>|(?:[-*+]|\\d{1,9}[.)])(?=[ \\t]))*+(\\[[xX]\\])(?:[ \\t]|$)"));
    QList<mdcodespan::Range> found;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    mdfence::indentedCode(lines, nullptr, &places);
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const mdfence::Place &place = places.at(i);
        if (place.html)
            found << mdcodespan::Range{start, start + lines.at(i).size()};
        else if (place.inner > place.content && !place.deep)
            if (const QRegularExpressionMatch m = taskRe.match(lines.at(i)); m.hasMatch())
                found << mdcodespan::Range{start + m.capturedStart(1), start + m.capturedEnd(1)};
        start += lines.at(i).size() + 1;
    }
    if (markdown.contains(QLatin1Char('<'))) {
        const auto tags = mdhtml::markupIn(mask);
        for (const auto &tag : tags)
            if (!QStringView{mask}.mid(tag.first, tag.second).contains(kEdge)
                && (tag.first == 0 || mask.at(tag.first - 1) != QLatin1Char('\\')))
                found << mdcodespan::Range{tag.first, tag.first + tag.second};
    }
    const auto formulas = mdmath::findMath(markdown);
    for (const mdmath::Span &formula : formulas)
        found << mdcodespan::Range{formula.start, formula.start + formula.length};
    std::sort(found.begin(), found.end(),
              [](const mdcodespan::Range &a, const mdcodespan::Range &b) { return a.start < b.start; });
    return found;
}

QList<Definition> unusedDefinitions(const QString &markdown)
{
    QList<Definition> unused = definitions(markdown);
    if (unused.isEmpty())
        return unused;
    QSet<QString> referenced;
    links(markdown, &referenced);
    QSet<QString> seen;
    unused.removeIf([&](const Definition &d) {
        const QString label = normalized(d.label);
        const bool first = !seen.contains(label);  // de las repetidas solo vale la primera
        seen << label;
        return first && referenced.contains(label);
    });
    return unused;
}

bool isDefinitions(const QString &text)
{
    const QList<Definition> all = definitions(text);
    qsizetype last = 0;
    for (const Definition &d : all) {
        if (!QStringView{text}.mid(last, d.start - last).trimmed().isEmpty())
            return false;
        last = d.end;
    }
    return !all.isEmpty() && QStringView{text}.mid(last).trimmed().isEmpty();
}

QList<Link> links(const QString &markdown, QSet<QString> *referenced)
{
    // Dentro de una dirección entre `<>` un corchete no es nada.
    static const QRegularExpression autoRe(
        QStringLiteral("^<[A-Za-z][A-Za-z0-9+.-]{1,31}:[^\\s<>\\x{0}]*>"));
    struct Opener {
        qsizetype at = 0;
        bool image = false;
        bool active = true;
        bool nested = false;  // tiene corchetes dentro: no es un rótulo
    };
    QList<Link> found;
    if (!markdown.contains(QLatin1Char('[')))
        return found;
    QString mask = masked(markdown);
    const QList<Definition> all = definitionsIn(markdown, mask);
    QSet<QString> defined;
    for (const Definition &d : all) {
        defined << normalized(d.label);
        blank(mask, d.start, d.end);
    }
    const QList<mdcodespan::Range> ignored = referenced ? withoutLinks(markdown, mask) : QList<mdcodespan::Range>();
    const auto isIgnored = [&ignored](qsizetype at) {
        const auto after = std::upper_bound(ignored.begin(), ignored.end(), at,
                                            [](qsizetype pos, const mdcodespan::Range &r) { return pos < r.start; });
        return after != ignored.begin() && at < std::prev(after)->end;
    };
    QList<Opener> open;
    for (qsizetype i = 0; i < mask.size(); ++i) {
        const QChar c = mask.at(i);
        if (c == kEdge) {
            open.clear();
        } else if (isEscape(mask, i)) {
            ++i;
        } else if (c == QLatin1Char('<')) {
            // Solo el trozo que podría serlo: con el texto entero, Qt lo valida todo cada vez.
            qsizetype end = i + 1;
            while (end < mask.size() && mask.at(end).unicode() > 0x20 && mask.at(end) != QLatin1Char('<')
                   && mask.at(end) != QLatin1Char('>'))
                ++end;
            if (autoRe.matchView(QStringView{mask}.mid(i, end + 1 - i)).hasMatch())
                i = end;
        } else if (c == QLatin1Char('[')) {
            if (!open.isEmpty())  // los de más afuera ya lo saben
                open.last().nested = true;
            open << Opener{i, i > 0 && mask.at(i - 1) == QLatin1Char('!')
                                  && !(i > 1 && mask.at(i - 2) == QLatin1Char('\\')
                                       && !(i > 2 && mask.at(i - 3) == QLatin1Char('\\')))};
        } else if (c == QLatin1Char(']') && !open.isEmpty()) {
            const Opener opener = open.takeLast();
            Link link;
            link.image = opener.image;
            link.start = opener.image ? opener.at - 1 : opener.at;
            link.textStart = opener.at + 1;
            link.textEnd = i;
            const QString text = markdown.mid(link.textStart, i - link.textStart);
            const QChar next = i + 1 < mask.size() ? mask.at(i + 1) : kEdge;
            link.end = next == QLatin1Char('(') ? targetFrom(mask, i + 1, link) : -1;
            if (link.end < 0) {
                link.targetStart = link.targetEnd = link.titleStart = link.titleEnd = 0;
                const qsizetype end = labelEnd(mask, i + 1);
                const QString label = end < 0 ? QString() : markdown.mid(i + 2, end - i - 3);
                if (!label.trimmed().isEmpty()) {
                    if (defined.contains(normalized(label))) {
                        link.form = Link::Form::Reference;
                        link.end = end;
                        link.label = label;
                    }
                } else if (!opener.nested && defined.contains(normalized(text))) {
                    link.form = end < 0 ? Link::Form::Shortcut : Link::Form::Collapsed;
                    link.end = end < 0 ? i + 1 : end;
                    link.label = text;
                }
                if (referenced && !isIgnored(opener.at))
                    *referenced << normalized(label.trimmed().isEmpty() ? text : label);  // `[1][zz]` no es `[1]`
            }
            if (link.end < 0 || !opener.active)
                continue;
            if (!link.image)  // un enlace no va dentro de otro
                for (Opener &o : open)
                    o.active = o.active && o.image;
            i = link.end - 1;
            found << link;
        }
    }
    std::sort(found.begin(), found.end(), [](const Link &a, const Link &b) { return a.start < b.start; });
    QList<qsizetype> around;
    for (qsizetype i = 0; i < found.size(); ++i) {
        while (!around.isEmpty() && found.at(around.last()).end <= found.at(i).start)
            around.removeLast();
        found[i].parent = around.isEmpty() ? -1 : around.last();
        around << i;
    }
    return found;
}

QList<Address> addresses(const QString &markdown, const QList<Link> &links)
{
    static const QRegularExpression re(
        QStringLiteral("(?<![A-Za-z0-9])(?:(?:https?|ftp)://|www\\.)[A-Za-z0-9_-]+(?:\\.[A-Za-z0-9_-]+)+"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression entityRe(QStringLiteral("&[A-Za-z0-9]+;$"));
    QList<Address> found;
    if (!markdown.contains(QLatin1String("://")) && !markdown.contains(QLatin1String("www."), Qt::CaseInsensitive))
        return found;
    QString mask = masked(markdown);
    const QList<Definition> all = definitionsIn(markdown, mask);
    for (const Definition &d : all)
        blank(mask, d.start, d.end);
    for (const Link &link : links)
        blank(mask, link.start, link.end);
    QRegularExpressionMatchIterator it = re.globalMatch(mask);
    qsizetype last = 0;
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const qsizetype start = m.capturedStart();
        if (start < last || !startsAddress(markdown, mask, start))
            continue;
        qsizetype end = m.capturedEnd();
        int round = 0;
        int square = 0;
        bool unsafe = false;
        qsizetype slash = -1;
        for (; end < mask.size(); ++end) {
            const QChar c = mask.at(end);
            // Un signo que no es ASCII sí es de la dirección, también al final (`…/wiki/けいおん！`).
            if (c.unicode() <= 0x20 || c.isSpace() || c == QLatin1Char('<') || c == QLatin1Char('`'))
                break;
            if (c == mdsigns::kSign && end + 1 < mask.size()) {  // un `&nbsp;`, ya disfrazado
                const QString sign = mdsigns::decoded(mask.mid(end, 2));
                if (!sign.isEmpty() && (sign.front().isSpace() || sign.front() == QLatin1Char('<')))
                    break;
            }
            if (c == QLatin1Char('&')) {  // o sin disfrazar todavía, si parecía ir en una fórmula
                const qsizetype semicolon = mask.indexOf(QLatin1Char(';'), end);
                const QString value = semicolon < 0 || semicolon - end > 48
                                          ? QString()
                                          : mdentity::decoded(QStringView{mask}.mid(end + 1, semicolon - end - 1));
                if (!value.isEmpty() && (value.front().isSpace() || value.front() == QLatin1Char('<')))
                    break;
            }
            if (c == QLatin1Char('\\')) {
                slash = end;
                break;
            }
            unsafe = unsafe || c == QLatin1Char('>');
            square += c == QLatin1Char('[') ? 1 : c == QLatin1Char(']') ? -1 : 0;
            if (square < 0)
                break;
        }
        last = end;
        // Un `>` no cabría entre `<>`, que es como se guarda. Se deja como está.
        if (unsafe)
            continue;
        const QString text = mask.mid(start, end - start);
        for (const QChar c : text)
            round += c == QLatin1Char('(') ? 1 : c == QLatin1Char(')') ? -1 : 0;
        for (const qsizetype least = m.capturedEnd(); end > least; --end) {
            const QChar c = mask.at(end - 1);
            if (c == QLatin1Char(')') && round < 0) {
                ++round;
            } else if (c == QLatin1Char(';')) {
                const QRegularExpressionMatch entity = entityRe.match(mask.mid(start, end - start));
                if (entity.hasMatch())
                    end -= entity.capturedLength() - 1;
            } else if (!QStringLiteral("?!.,:*_~'\"").contains(c)) {
                break;
            }
        }
        while (end > start && QStringLiteral("_-").contains(mask.at(end - 1)) && end <= m.capturedEnd())
            --end;
        // En GitHub la barra es de la dirección, y aquí no: si la sigue una, tampoco es un enlace para Qt.
        // Ni con una marca entre medias, que al guardar llevaría la suya.
        static const QRegularExpression markRe(QStringLiteral("[*_~]"));
        if (slash < 0 || (end < slash && !QStringView{mask}.mid(end, slash - end).contains(markRe)))
            found << Address{start, end};
    }
    return found;
}

}  // namespace mdlinkscan
