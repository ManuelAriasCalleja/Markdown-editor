/// \file
/// \brief Implementación de la conservación del HTML.

#include "rawhtml.h"


#include <QHash>
#include <algorithm>
#include <QList>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>

#include "blockseparators.h"
#include "codespanfix.h"
#include "emphasis.h"
#include "fencescan.h"
#include "hardbreaks.h"
#include "htmlentities.h"
#include "linkscan.h"
#include "listprefix.h"
#include "literalescapes.h"
#include "mathblocks.h"
#include "quotes.h"
#include "sentinels.h"
#include "signs.h"
#include "supsub.h"
#include "tableedit.h"

namespace mdhtml {

namespace {

const QString kTag = QStringLiteral(
    "(?:<[A-Za-z][A-Za-z0-9-]*(?:\\s+[A-Za-z_:][\\w.:-]*(?:\\s*=\\s*(?:\"[^\"]*\"|'[^']*'|[^\\s\"'=<>`]+))?)*\\s*/?>"
    "|</[A-Za-z][A-Za-z0-9-]*\\s*>)");

const QRegularExpression &inlineRe()
{
    static const QRegularExpression re(kTag + QStringLiteral("|<!--(?:(?!-->).)*-->"),
                                       QRegularExpression::DotMatchesEverythingOption);
    return re;
}

// Hasta dónde llega un bloque: la línea en la que aparezca esto. Sin nada, hasta una en blanco.
struct Rule {
    bool html = false;
    QRegularExpression end;
};

Rule ruleOf(const QString &line, bool afterText)
{
    struct Pair {
        QRegularExpression start;
        QRegularExpression end;
    };
    constexpr auto kAnyCase = QRegularExpression::CaseInsensitiveOption;
    static const QList<Pair> closed = {
        {QRegularExpression(QStringLiteral("^<(?:pre|script|style|textarea)(?:\\s|>|$)"), kAnyCase),
         QRegularExpression(QStringLiteral("</(?:pre|script|style|textarea)>"), kAnyCase)},
        {QRegularExpression(QStringLiteral("^<!--")), QRegularExpression(QStringLiteral("-->"))},
        {QRegularExpression(QStringLiteral("^<\\?")), QRegularExpression(QStringLiteral("\\?>"))},
        {QRegularExpression(QStringLiteral("^<!\\[CDATA\\[")),
         QRegularExpression(QStringLiteral("\\]\\]>"))},
        {QRegularExpression(QStringLiteral("^<![A-Za-z]")), QRegularExpression(QStringLiteral(">"))},
    };
    static const QRegularExpression blockRe(QStringLiteral(
        "^</?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|colgroup|dd"
        "|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|frame|frameset|h[1-6]"
        "|head|header|hr|html|iframe|legend|li|link|main|menu|menuitem|nav|noframes|ol|optgroup"
        "|option|p|param|search|section|summary|table|tbody|td|tfoot|th|thead|title|tr|track|ul)"
        "(?:\\s|/?>|$)"), kAnyCase);
    static const QRegularExpression aloneRe(QLatin1Char('^') + kTag + QStringLiteral("\\s*$"));
    if (!line.startsWith(QLatin1Char('<')))
        return {};
    for (const Pair &p : closed)
        if (p.start.match(line).hasMatch())
            return {true, p.end};
    if (blockRe.match(line).hasMatch() || (!afterText && aloneRe.match(line).hasMatch()))
        return {true, {}};
    return {};
}

// La línea en la que acaba el bloque que empieza en la primera, o -1 si no lo hace.
qsizetype endOf(const Rule &rule, const QStringList &lines)
{
    for (qsizetype i = 0; i < lines.size(); ++i)
        if (rule.end.match(lines.at(i)).hasMatch())
            return i;
    return -1;
}

// Lo que sigue a la línea `end`, sin las que tenga en blanco al principio.
QStringList after(const QStringList &lines, qsizetype end)
{
    qsizetype next = end + 1;
    while (next < lines.size() && lines.at(next).trimmed().isEmpty())
        ++next;
    return lines.mid(next);
}

// ¿Es `text` un bloque de HTML de principio a fin, o varios seguidos (dos comentarios)? Los que acaban
// en una línea en blanco pueden llevar alguna, si se ha escrito ahí: es HTML igual, que al reabrir ya
// no es un solo bloque. En `untilBlank`, si el último es de esos; y en `open`, si no se cierra: llega hasta
// el final de donde esté, así que solo lo es si no lleva nada detrás.
bool isWholeBlock(const QStringList &lines, bool *untilBlank = nullptr, bool *open = nullptr)
{
    if (mdlinkscan::isDefinitions(lines.join(QLatin1Char('\n')))) {
        if (untilBlank)
            *untilBlank = true;
        return true;
    }
    for (QStringList rest = lines; !rest.isEmpty();) {
        const Rule rule = ruleOf(rest.first(), false);
        if (!rule.html)
            return false;
        if (untilBlank)
            *untilBlank = rule.end.pattern().isEmpty();
        if (rule.end.pattern().isEmpty())
            return true;
        const qsizetype end = endOf(rule, rest);
        if (open && end < 0)
            *open = true;
        if (end < 0 || end == rest.size() - 1)
            return end >= 0 || open;
        rest = after(rest, end);
    }
    return false;
}

// Las líneas de un bloque con las que tendrá al reabrirlo: nunca dos en blanco seguidas, ninguna al
// final, y una entre un texto y el HTML que le siga.
QStringList settled(const QStringList &lines)
{
    const Rule rule = ruleOf(lines.first(), false);
    if (!rule.html || !rule.end.pattern().isEmpty())
        return lines;
    QStringList out;
    bool html = false;
    bool text = false;
    for (const QString &line : lines) {
        if (line.trimmed().isEmpty()) {
            if (!out.last().isEmpty())
                out << QString();
            html = text = false;
            continue;
        }
        if (!html && ruleOf(line.trimmed(), text).html) {
            html = true;
            if (text)
                out << QString();
        }
        text = !html;
        out << line;
    }
    while (out.last().isEmpty())
        out.removeLast();
    return out;
}

QString disguised(const QString &text)
{
    QString out;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c.unicode() >= 0x80 || c.isLetterOrNumber())
            out += c;
        else
            mdsigns::append(out, c);
    }
    return out;
}

// La línea sin el prefijo de `level` citas ni la sangría con la que empieza el bloque, `indent` columnas
// como mucho. Es suya si llega al menos a la columna `content`, la de su elemento de lista.
QString inside(const QString &line, int level, qsizetype content, qsizetype indent, bool *belongs)
{
    const auto isSpace = [&line](qsizetype at) {
        return at < line.size() && (line.at(at) == QLatin1Char(' ') || line.at(at) == QLatin1Char('\t'));
    };
    qsizetype start = 0;
    for (int n = 0; n < level; ++n) {
        qsizetype at = start;
        while (isSpace(at))
            ++at;
        if (at >= line.size() || line.at(at) != QLatin1Char('>')) {
            *belongs = false;
            return line;
        }
        start = at + 1;
        if (start < line.size() && line.at(start) == QLatin1Char(' '))
            ++start;
    }
    qsizetype i = start;
    while (isSpace(i) && mdfence::columnsOf(line, start, i) < indent)
        ++i;
    const qsizetype taken = mdfence::columnsOf(line, start, i);
    const QString body = QString(qMax(qsizetype(0), taken - indent), QLatin1Char(' ')) + line.mid(i);
    *belongs = taken >= content || body.trimmed().isEmpty();
    return body;
}

// En `found`, qué líneas son de un bloque, y en `starts`, en cuáles empieza. Las definiciones cuentan si
// lo dice `withDefinitions`.
QString protectBlocks(const QString &markdown, QList<bool> *found = nullptr, QList<bool> *starts = nullptr,
                      bool withDefinitions = true)
{
    static const QRegularExpression leadRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}+)*[ \\t]*"));
    static const QRegularExpression notTextRe(
        QStringLiteral("^ {0,3}(?:#{1,6}(?:[ \\t]|$)|(?:[-*_][ \\t]*){3,}$)"));
    static const QRegularExpression itemRe(QStringLiteral("^[ \\t>]*(?:[-*+]|(\\d{1,9})[.)])[ \\t]+\\S"));
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    // Las definiciones que no usa nadie van igual: la línea en la que empieza cada una, y cuántas ocupa.
    QHash<qsizetype, qsizetype> definitions;
    const QList<mdlinkscan::Definition> unused =
        withDefinitions ? mdlinkscan::unusedDefinitions(markdown) : QList<mdlinkscan::Definition>();
    qsizetype at = 0;
    qsizetype number = 0;
    for (const mdlinkscan::Definition &d : unused) {
        number += QStringView{markdown}.mid(at, d.start - at).count(QLatin1Char('\n'));
        at = d.start;
        definitions[number] = QStringView{markdown}.mid(d.start, d.end - d.start).count(QLatin1Char('\n')) + 1;
    }
    QList<bool> continuations;
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, &continuations, &places);
    const QList<bool> formulas = mdmath::formulaLines(markdown, lines);
    QStringList out;
    out.reserve(lines.size());
    if (found)
        *found = QList<bool>(lines.size(), false);
    if (starts)
        *starts = QList<bool>(lines.size(), false);
    bool afterText = false;
    int quotes = 0;  // las citas abiertas: a una línea que sigue a su párrafo le pueden faltar las `>`
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = places.at(i).kind;
        const qsizetype quoted = mdfence::quotePrefixLen(line);
        const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
        const int before = quotes;
        if (places.at(i).deep)
            quotes = qMax(quotes, places.at(i).quotes);
        else
            quotes = places.at(i).afterText ? qMax(quotes, level) : level;
        const QString body = line.mid(quoted);
        const qsizetype lead = leadRe.match(body).capturedLength();
        const QString first = body.mid(lead);
        const bool text = kind == mdfence::Tracker::Line::Text && !code.at(i) && !places.at(i).startsCode;
        const bool item = !QStringView{body}.left(lead).trimmed().isEmpty();
        // Un `3) <b>` que sigue a un párrafo no empieza una lista: es texto suyo.
        const bool inText = item && places.at(i).inner <= places.at(i).content;
        const qsizetype defined = text ? definitions.value(i) : 0;
        Rule rule = text && !inText && !continuations.at(i) && !formulas.at(i) ? ruleOf(first, afterText && !item) : Rule();
        rule.html = rule.html || defined > 0;
        const bool wasText = afterText;
        afterText = text && !first.isEmpty() && !notTextRe.match(body).hasMatch() && (places.at(i).afterText || !mdfence::isBareBullet(body));
        if (!rule.html || isLoneAnchor(first)) {
            out << line;
            continue;
        }
        const bool untilBlank = defined == 0 && rule.end.pattern().isEmpty();
        // Fuera de una lista, los espacios de delante no son de nadie.
        const qsizetype content = item ? places.at(i).inner : places.at(i).content;
        const qsizetype indent = content > 0 ? mdfence::columnsOf(line, quoted, quoted + lead) : 0;
        QStringList raw{first};
        bool closed = defined == 0 && !untilBlank && rule.end.match(first).hasMatch();
        qsizetype until = i + defined;  // la línea que sigue a la definición
        qsizetype next = i + 1;
        for (; !closed && next < lines.size(); ++next) {
            bool belongs = true;
            if (defined > 0) {
                const QString more = inside(lines.at(next), level, content, indent, &belongs);
                if (next < until) {  // sigue en otra línea, aunque le falte el prefijo
                    // La primera puede haber perdido ya su tabulador: con él no se sabe cuánto le sobra.
                    raw << (belongs && !lines.at(next).contains(QLatin1Char('\t')) ? more : more.trimmed());
                    continue;
                }
                // Las seguidas van juntas, si son del mismo sitio.
                if (!belongs || definitions.value(next) == 0 || !more.trimmed().startsWith(QLatin1Char('[')))
                    break;
                until += definitions.value(next);
                raw << more;
                continue;
            }
            const QString more = inside(lines.at(next), level, content, indent, &belongs);
            if (!belongs || (untilBlank && more.trimmed().isEmpty()))
                break;
            raw << more;
            closed = !untilBlank && rule.end.match(more).hasMatch();
        }
        // Sin cerrar llega hasta el final de su elemento, de su cita o del documento.
        while (!untilBlank && !closed && defined == 0 && raw.size() > 1 && raw.constLast().trimmed().isEmpty()) {
            raw.removeLast();
            --next;
        }
        if (found)
            std::fill(found->begin() + i, found->begin() + next, true);
        if (starts)
            (*starts)[i] = true;
        // Delante de una cita que se abre, la línea en blanco va fuera de ella.
        if (wasText && !item)
            out << mdfence::blankLine(line.left(mdfence::quotePrefixLen(line, qMin(before, level))));
        QString start = line.left(quoted + lead);
        // Debajo de una viñeta sin nada, en su misma línea: Qt lo sacaría del elemento.
        if (!item && i > 0 && places.at(i).content > 0 && places.at(i - 1).inner == places.at(i).content
            && places.at(i - 1).quotes == places.at(i).quotes && !places.at(i - 1).afterText && out.last() == lines.at(i - 1)
            && mdfence::isBareBullet(lines.at(i - 1))) {
            start = out.takeLast();
            while (start.endsWith(QLatin1Char(' ')) || start.endsWith(QLatin1Char('\t')))
                start.chop(1);
            start += QLatin1Char(' ');
        }
        out << start + mdsigns::kRawBlock
                   + disguised(raw.join(QLatin1Char('\n')));
        // Un elemento de lista detrás ya es otro bloque, y con una línea en blanco la lista sería otra.
        // Si es un número que no sea el 1, solo fuera de este sitio.
        bool same = true;
        if (next < lines.size())
            inside(lines.at(next), level, content, indent, &same);
        const QRegularExpressionMatch sibling =
            defined > 0 && next < lines.size() ? itemRe.match(lines.at(next)) : QRegularExpressionMatch();
        const bool number = sibling.capturedLength(1) > 0 && sibling.capturedView(1) != QLatin1String("1");
        if (next < lines.size() && !formulas.at(next) && (!sibling.hasMatch() || (number && same)))
            out << mdfence::blankLine(line.left(quoted));
        afterText = false;
        i = next - 1;
    }
    return out.join(QLatin1Char('\n'));
}

bool isEscaped(const QString &text, qsizetype at)
{
    qsizetype first = at;
    while (first > 0 && text.at(first - 1) == QLatin1Char('\\'))
        --first;
    return (at - first) % 2 == 1;
}

// Escapa cada `<` de `text` que abriría una etiqueta con los signos que vienen de una entidad (`<b&gt;`).
// Las de verdad no están aquí.
QString withoutNewTags(const QString &text)
{
    if (!text.contains(QLatin1Char('<')))
        return text;
    QString plain;
    QList<qsizetype> from;  // de cada letra, dónde está en el texto
    for (qsizetype i = 0; i < text.size(); ++i) {
        const qsizetype start = i;
        QString c = text.at(i);
        if (text.at(i) == mdsigns::kSign && i + 1 < text.size())
            c = mdsigns::decoded(text.mid(i++, 2));
        else if (text.at(i) == QLatin1Char('\\') && i + 1 < text.size() && mdlinkscan::isAsciiPunct(text.at(i + 1)))
            c = text.at(++i);
        plain += c;
        from.resize(plain.size(), start);
    }
    QString out;
    qsizetype last = 0;
    for (const QRegularExpressionMatch &m : inlineRe().globalMatch(plain)) {
        const qsizetype at = from.at(m.capturedStart());
        if (text.at(at) != QLatin1Char('<'))
            continue;  // ya va con barra, o disfrazado
        out += QStringView{text}.mid(last, at - last);
        out += QLatin1Char('\\');
        last = at;
    }
    return out + text.mid(last);
}

// Las entidades (`&rarr;`), en el carácter que son. Qt las inserta como si fueran un trozo de HTML:
// se llevaban el formato, el enlace y hasta el elemento de lista en el que estaban. `startsLine` y
// `endsLine` dicen si `text` empieza y acaba donde una línea.
QString withoutEntities(const QString &text, bool startsLine, bool endsLine)
{
    // Las de dentro de una dirección o de un título Qt ni las mira.
    static const QRegularExpression re(QStringLiteral(
        "(?<=\\])\\((?:<[^<>\\n]*>|[^\\s()]*(?:\\([^\\s()]*\\)[^\\s()]*)*)(?:\\s+(?:\"[^\"]*\"|'[^']*'))?\\s*\\)"
        "|<[A-Za-z][A-Za-z0-9+.-]*:[^\\s<>]*>|^[ >]*\\[((?!\\^[^\\]\\s]+\\])[^\\]]+)\\]:[ \\t]*\\S+(?:[ \\t]+[\"'(].*)?$"
        "|&(#[xX][0-9a-fA-F]{1,6}|#[0-9]{1,7}|[A-Za-z][A-Za-z0-9]{0,47});"),
        QRegularExpression::MultilineOption);
    // Con barra, los que tienen que seguir siendo texto; tal cual, los que no abren nada. Los demás
    // viajan disfrazados.
    static const QString kActive = QStringLiteral("$?!#%*()+,./:;=@[]\\_`{}|~^");
    static const QRegularExpression leadRe(
        QStringLiteral("^(?:[ \\t>]|(?:[-*+]|\\d{1,9}[.)]|#{1,6})(?=[ \\t]))*$"));
    static const QRegularExpression trailRe(QStringLiteral(
        "^(?:[ \\t]|&(?:#0*(?:32|9|10)|#[xX]0*(?:20|9|[aA])|Tab|NewLine);)*(?:\\n|\\z)"));
    QString out;
    qsizetype last = 0;
    bool any = false;
    qsizetype lead = -1;  // hasta dónde llegan los blancos quitados al principio de una línea
    QRegularExpressionMatchIterator it = re.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        if (m.hasCaptured(1)) {
            if ((m.capturedStart() == 0 && !startsLine) || (m.capturedEnd() == text.size() && !endsLine)) {
                it = re.globalMatch(text, m.capturedStart() + 1);  // está en una celda, o tras un código
                continue;
            }
            // El rótulo de una definición, igual que donde se usa: si no, dejarían de coincidir.
            out += QStringView{text}.mid(last, m.capturedStart(1) - last);
            out += withoutEntities(m.captured(1), false, false);
            last = m.capturedEnd(1);
            continue;
        }
        if (!m.hasCaptured(2) || isEscaped(text, m.capturedStart()))
            continue;
        any = true;
        out += QStringView{text}.mid(last, m.capturedStart() - last);
        last = m.capturedEnd();
        const QString name = m.captured(2);
        const bool number = name.startsWith(QLatin1Char('#'));
        const QString value = mdentity::decoded(name);
        const QStringView rest = QStringView{text}.mid(last);
        const QChar next = rest.isEmpty() ? QChar() : rest.front();
        const QChar c = value.isEmpty() ? QLatin1Char('&') : value.front();
        if (value.size() == 1
            && (c == QLatin1Char(' ') || c == QLatin1Char('\t') || c == QLatin1Char('\n'))) {
            // En los extremos de una línea no se ve, y ahí abriría un bloque de código o sería un
            // salto forzado.
            const qsizetype line =
                m.capturedStart() > 0 ? text.lastIndexOf(QLatin1Char('\n'), m.capturedStart() - 1) + 1 : 0;
            const bool first =
                m.capturedStart() == lead
                || ((line > 0 || startsLine)
                    && leadRe.matchView(QStringView{text}.mid(line, m.capturedStart() - line)).hasMatch());
            const QRegularExpressionMatch trail = trailRe.matchView(rest);
            const bool final =
                trail.hasMatch() && (trail.capturedView().endsWith(QLatin1Char('\n')) || endsLine);
            if (first) {
                // Una marca, para que lo de detrás siga sin ser lo primero (`&#32;# a`).
                const bool alone = final && (line < 2 || text.at(line - 2) == QLatin1Char('\n'));
                if (m.capturedStart() != lead && !alone)
                    out += mdsigns::kNothing;
                lead = m.capturedEnd();
                continue;
            }
            if (final) {
                while (out.endsWith(QLatin1Char(' ')) || out.endsWith(QLatin1Char('\t')))
                    out.chop(1);
                continue;
            }
        }
        if (value.isEmpty()) {  // no es ninguna: el `&` es texto
            mdsigns::append(out, c);
            out += QStringView{text}.mid(m.capturedStart() + 1, m.capturedLength() - 1);
        } else if (value.size() > 1 || (c.unicode() >= 0x80 && !c.isSpace())
                   || (c.unicode() < 0x20 && c != QLatin1Char('\t') && c != QLatin1Char('\n'))) {
            out += value;
        } else if (c == QLatin1Char('<') && (next.isLetter() || QStringLiteral("/!?").contains(next))) {
            out += QStringLiteral("\\<");  // no es una etiqueta
        } else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            out += c;
        } else if (c == QLatin1Char('\n')) {
            out += QLatin1Char(' ');
        } else if (kActive.contains(c) && (!number || c == QLatin1Char('$'))) {
            out += QLatin1Char('\\') + QString(c);
        } else {
            mdsigns::append(out, c);
        }
    }
    out += QStringView{text}.mid(last);
    return any ? withoutNewTags(out) : out;
}

// El rótulo de una imagen que es también su texto (`![a&amp;]`), aparte: el texto se queda escrito, y el
// rótulo se lee como el de su definición.
QString withLabels(const QString &markdown)
{
    using Form = mdlinkscan::Link::Form;
    if (!markdown.contains(QLatin1Char('&')) || !markdown.contains(QLatin1String("![")))
        return markdown;
    QString out = markdown;
    const QList<mdlinkscan::Link> links = mdlinkscan::links(markdown);
    for (auto link = links.crbegin(); link != links.crend(); ++link)
        if (link->image && (link->form == Form::Shortcut || link->form == Form::Collapsed)
            && link->label.contains(QLatin1Char('&')))
            out.replace(link->textEnd + 1, link->end - link->textEnd - 1,
                        QLatin1Char('[') + mdlinkscan::singleLine(link->label) + QLatin1Char(']'));
    return out;
}

QString protectTags(const QString &source)
{
    const QString markdown = withLabels(source);
    QString out;
    qsizetype last = 0;
    const auto texts = mdcodespan::outsideCode(markdown);
    // Lo que se conserva letra a letra: el TeX, para empezar.
    auto formulas = markdown.contains(QLatin1Char('&')) && markdown.contains(QLatin1Char('$'))
                              ? mdmath::findMath(markdown) : QList<mdmath::Span>();
    // Las direcciones sueltas se leen enteras después (mdlink), entidades incluidas.
    if (markdown.contains(QLatin1Char('&'))) {
        const QList<mdlinkscan::Link> links = mdlinkscan::links(markdown);
        // Y las de una imagen se quedan escritas. Solo si lo es: `![&lt;b&gt;]` a secas es texto.
        for (const mdlinkscan::Link &link : links)
            if (link.image) {
                const qsizetype end = link.form == mdlinkscan::Link::Form::Inline ? link.end : link.textEnd + 1;
                formulas << mdmath::Span{int(link.start), int(end - link.start), false, QString()};
            } else if (link.form == mdlinkscan::Link::Form::Inline) {
                // El destino, entero: un `$` del texto y otro de la dirección no son una fórmula.
                formulas << mdmath::Span{int(link.textEnd), int(link.end - link.textEnd), false, QString()};
            }
        const auto addresses = mdlinkscan::addresses(markdown, links);
        for (const mdlinkscan::Address &address : addresses)
            formulas << mdmath::Span{int(address.start), int(address.end - address.start), false, QString()};
        std::sort(formulas.begin(), formulas.end(),
                  [](const mdmath::Span &a, const mdmath::Span &b) { return a.start < b.start; });
    }
    qsizetype formula = 0;
    for (const mdcodespan::Range &range : texts) {
        const QString text = markdown.mid(range.start, range.end - range.start);
        out += QStringView{markdown}.mid(last, range.start - last);
        last = range.end;
        qsizetype done = 0;
        const auto decoded = [&](qsizetype from, qsizetype to) {
            const qsizetype start = range.start + from;
            const qsizetype end = range.start + to;
            return withoutEntities(text.mid(from, to - from),
                                   start == 0 || markdown.at(start - 1) == QLatin1Char('\n'),
                                   end == markdown.size() || markdown.at(end) == QLatin1Char('\n'));
        };
        const auto plain = [&](qsizetype until) {
            for (; formula < formulas.size(); ++formula) {
                const mdmath::Span &span = formulas.at(formula);
                const qsizetype start = span.start - range.start;
                const qsizetype end = start + span.length;
                if (start >= until)
                    break;
                if (end > done) {
                    const qsizetype from = qMax(start, done);
                    const qsizetype to = qMin(end, until);
                    out += decoded(done, from);
                    out += QStringView{text}.mid(from, to - from);
                    done = to;
                    if (end > until)
                        break;
                }
            }
            out += decoded(done, until);
            done = until;
        };
        QRegularExpressionMatchIterator it = inlineRe().globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            if (isEscaped(text, m.capturedStart()))
                continue;
            plain(m.capturedStart());
            const QString tag = m.captured();
            // Si está en una cita, las `>` de sus otras líneas son de ella.
            int level = 0;
            if (tag.contains(QLatin1Char('\n'))) {
                const qsizetype at = range.start + m.capturedStart();
                const qsizetype start = at > 0 ? markdown.lastIndexOf(QLatin1Char('\n'), at - 1) + 1 : 0;
                const QString line = markdown.mid(start, at - start);
                level = int(QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>')));
            }
            for (qsizetype i = 0; i < tag.size(); ++i) {
                const QChar c = tag.at(i);
                if (c == QLatin1Char('\n') && level > 0) {
                    const qsizetype end = tag.indexOf(QLatin1Char('\n'), i + 1);
                    const qsizetype quoted = mdfence::quotePrefixLen(tag.mid(i + 1, end < 0 ? -1 : end - i - 1), level);
                    out += QStringView{tag}.mid(i, quoted + 1);
                    i += quoted;
                    continue;
                }
                if (c == QLatin1Char('\\') && i + 1 < tag.size() && tag.at(i + 1) == QLatin1Char('|'))
                    continue;  // la barra es de la tabla
                // Los `<>` de los extremos y los espacios no molestan, y así lo de al lado se lee igual.
                if (i == 0 || i == tag.size() - 1 || c.unicode() >= 0x80 || c.isLetterOrNumber()
                    || c.isSpace())
                    out += c;
                else
                    mdsigns::append(out, c);
            }
            done = m.capturedEnd();
        }
        plain(text.size());
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

bool isCode(const QTextBlock &block)
{
    return block.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
           || block.blockFormat().hasProperty(QTextFormat::BlockCodeFence);
}

// Detrás de la casilla de una tarea no hay bloques: un `<div>` es texto.
bool isTask(const QTextBlock &block)
{
    return block.textList() && block.blockFormat().marker() != QTextBlockFormat::MarkerType::NoMarker;
}

// ¿Se escriben los dos con las mismas marcas?
bool sameMarks(const QTextCharFormat &a, const QTextCharFormat &b)
{
    return a.anchorHref() == b.anchorHref() && a.fontWeight() == b.fontWeight()
           && a.boolProperty(mdemphasis::ExplicitBoldProperty)
                  == b.boolProperty(mdemphasis::ExplicitBoldProperty)
           && a.fontItalic() == b.fontItalic() && a.fontStrikeOut() == b.fontStrikeOut()
           && a.fontUnderline() == b.fontUnderline()
           && a.verticalAlignment() == b.verticalAlignment();
}

// ¿Es texto corriente todo el tramo? Si no, no es una etiqueta: hay código, una fórmula, algo que
// se ha escrito como texto, o un formato que empieza o acaba dentro (`List<**T**>`). `at` avanza con
// los tramos, que se preguntan en orden. Van medidos: a Qt le cuesta más cuanto más partido está.
struct Run {
    int start = 0;
    int end = 0;
    QTextCharFormat format;
};

bool isPlain(const QList<Run> &runs, qsizetype &at, int start, int end)
{
    bool first = true;
    QTextCharFormat before;
    for (; at < runs.size(); ++at) {
        const Run &run = runs.at(at);
        if (run.end <= start)
            continue;
        if (run.start >= end)
            return true;
        const QTextCharFormat &format = run.format;
        if (format.fontFixedPitch() || format.isImageFormat()
            || format.boolProperty(mdmath::IsMathProperty)
            || ((run.start <= start || run.end >= end)
                && format.boolProperty(mdescape::LiteralMarkerProperty))
            || (!first && !sameMarks(before, format)))
            return false;
        first = false;
        before = format;
        if (run.end >= end)
            return true;
    }
    return true;
}

// Lo primero de un bloque de HTML que no es solo texto, porque se le ha unido otro párrafo: una imagen,
// una fórmula, un enlace o algo con formato. Si no hay nada, -1.
int firstFormatted(const QTextBlock &block)
{
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        const QTextCharFormat format = f.charFormat();
        if (format.isImageFormat() || format.boolProperty(mdmath::IsMathProperty)
            || !format.anchorHref().isEmpty() || format.fontFixedPitch()
            || format.boolProperty(mdsupsub::SupSubProperty) || mdemphasis::styleOf(format, false) != 0)
            return f.position() - block.position();
    }
    return -1;
}

// Hasta dónde llega el HTML de un bloque al que se le ha unido un párrafo con formato, que empieza en
// `formatted`: detrás de una etiqueta o al final de una línea. 0 si no se puede separar.
qsizetype htmlEnd(const QString &text, qsizetype formatted)
{
    QList<qsizetype> ends;
    for (const auto &[start, length] : markupIn(text))
        ends << start + length;
    for (qsizetype i = text.indexOf(QChar::LineSeparator); i >= 0; i = text.indexOf(QChar::LineSeparator, i + 1))
        ends << i;
    std::sort(ends.begin(), ends.end(), std::greater<>());
    for (const qsizetype end : std::as_const(ends))
        if (end <= formatted && isWholeBlock(text.left(end).split(QChar::LineSeparator)))
            return end;
    return 0;
}

// Parte `b` en `at`, sin los espacios de detrás. Lo que sigue es otro párrafo del mismo sitio, de HTML
// si lo dice `html`.
void splitAt(const QTextBlock &b, int at, bool html)
{
    const QString text = b.text();
    int next = at;
    while (next < text.size() && text.at(next).isSpace())
        ++next;
    QTextBlockFormat format = b.blockFormat();
    format.setProperty(BlockProperty, html);
    if (const QTextList *list = b.textList()) {
        format.setObjectIndex(-1);
        format.clearProperty(QTextFormat::BlockMarker);
        format.setIndent(list->format().indent());
    }
    QTextCursor c(b);
    c.setPosition(b.position() + at);
    c.setPosition(b.position() + next, QTextCursor::KeepAnchor);
    c.insertBlock(format);
}

}  // namespace

namespace {

// ¿Va `next` dentro de donde está `block`: de su elemento de lista y de su cita, o del documento?
bool isInside(const QTextBlock &next, const QTextBlock &block)
{
    const auto startOf = [](const QTextBlock &b) {
        if (const QTextTable *table = QTextCursor(b).currentTable())
            return mdtable::listLevel(table);
        return b.textList() ? b.textList()->format().indent() - 1 : b.blockFormat().indent();
    };
    const int own = block.textList() ? block.textList()->format().indent() : block.blockFormat().indent();
    return startOf(next) >= own
           && next.blockFormat().intProperty(QTextFormat::BlockQuoteLevel)
                  >= block.blockFormat().intProperty(QTextFormat::BlockQuoteLevel)
           && mdquote::splitLevel(block.blockFormat(), next.blockFormat()) < 0;
}

// Lo que sigue a `block` en el mismo sitio.
QTextBlock nextInside(const QTextBlock &block)
{
    QTextBlock next = block.next();
    while (next.isValid() && next.text().isEmpty() && !next.textList() && !isCode(next)
           && !QTextCursor(next).currentTable()
           && !next.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
        next = next.next();
    return next.isValid() && isInside(next, block) ? next : QTextBlock();
}

}  // namespace

QString placeholder(qsizetype index)
{
    return mdsentinel::kCodeOpen + QLatin1Char('h') + QString::number(index)
           + mdsentinel::kCodeClose;
}

QList<QPair<qsizetype, qsizetype>> markupIn(const QString &text)
{
    static const QRegularExpression re(
        QStringLiteral("<(script|style)\\b[^>]*>.*?(?:</\\1\\s*>|$)|") + inlineRe().pattern(),
        QRegularExpression::DotMatchesEverythingOption
            | QRegularExpression::CaseInsensitiveOption);
    QString lines = text;
    lines.replace(QChar::LineSeparator, QLatin1Char('\n'));  // para las etiquetas en varias líneas
    QList<QPair<qsizetype, qsizetype>> found;
    for (auto it = re.globalMatch(lines); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        found.append({m.capturedStart(), m.capturedLength()});
    }
    return found;
}

bool opensBlock(const QString &text)
{
    return ruleOf(text, true).html;
}

bool isLoneTag(QStringView text)
{
    static const QRegularExpression re(QLatin1Char('^') + kTag + QLatin1Char('$'));
    return text.startsWith(QLatin1Char('<')) && text.endsWith(QLatin1Char('>'))
           && re.matchView(text).hasMatch();
}

bool endsBlock(const QString &first, const QString &line)
{
    const Rule rule = ruleOf(first, false);
    return rule.end.pattern().isEmpty() ? line.trimmed().isEmpty() : rule.end.match(line).hasMatch();
}

bool isLoneAnchor(const QString &text)
{
    static const QRegularExpression re(
        QStringLiteral("^<a\\s+(?:id|name)\\s*=\\s*(?:\"[^\"]*\"|'[^']*')\\s*>\\s*(?:</a>)?\\s*$"),
        QRegularExpression::CaseInsensitiveOption);
    return re.match(text).hasMatch();
}

bool isBlock(const QTextBlock &block)
{
    bool open = false;
    return block.blockFormat().boolProperty(BlockProperty) && !isCode(block) && !isTask(block)
           && !QTextCursor(block).currentTable()
           && isWholeBlock(block.text().split(QChar::LineSeparator), nullptr, &open) && firstFormatted(block) < 0
           && !(open && nextInside(block).isValid());
}

bool isClosed(const QStringList &lines)
{
    for (QStringList rest = lines; !rest.isEmpty();) {
        const Rule rule = ruleOf(rest.first(), false);
        if (!rule.html || rule.end.pattern().isEmpty())
            return false;
        const qsizetype end = endOf(rule, rest);
        if (end < 0)
            return false;
        rest = after(rest, end);
    }
    return true;
}

bool breaksInside(const QTextBlock &block, int position)
{
    if (!block.blockFormat().boolProperty(BlockProperty) || isCode(block) || isTask(block)
        || QTextCursor(block).currentTable())
        return false;
    const QString text = block.text();
    const QStringList lines = text.split(QChar::LineSeparator);
    return position > 0 && ruleOf(lines.first(), false).html
           && (position < text.size() || !isWholeBlock(lines));
}

QList<bool> blockLines(const QString &markdown, QList<bool> *starts)
{
    QList<bool> found;
    protectBlocks(markdown, &found, starts);
    return found;
}

QList<bool> htmlLines(const QString &markdown)
{
    QList<bool> found;
    protectBlocks(markdown, &found, nullptr, false);
    return found;
}

QString protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1Char('<')) && !markdown.contains(QLatin1Char('&'))
        && !markdown.contains(QLatin1String("]:")))
        return markdown;
    return protectTags(protectBlocks(markdown));
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (!b.text().startsWith(mdsigns::kRawBlock))
            continue;
        QString text = mdsigns::decoded(b.text());
        text.replace(QLatin1Char('\n'), QChar::LineSeparator);
        QTextCursor c(b);
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.insertText(text, QTextCharFormat());
        QTextBlockFormat format;
        format.setProperty(BlockProperty, true);
        c.mergeBlockFormat(format);
        b = c.block();
    }
}

bool isDefinitions(const QTextBlock &block)
{
    return block.blockFormat().boolProperty(BlockProperty)
           && mdlinkscan::isDefinitions(block.text().replace(QChar::LineSeparator, QLatin1Char('\n')));
}

void removeDefinitions(QTextDocument *clone)
{
    for (QTextBlock b = clone ? clone->lastBlock() : QTextBlock(); b.isValid(); b = b.previous()) {
        if (!isDefinitions(b) || QTextCursor(b).currentTable())
            continue;
        b = mdseparator::removeBlock(b);
    }
}

void replaceBlocks(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (!b.blockFormat().boolProperty(BlockProperty) || isCode(b) || isTask(b)
            || QTextCursor(b).currentTable())
            continue;
        // Un salto delante del todo no se guarda, y con él dejaría de ser HTML.
        static const QRegularExpression blankRe(QStringLiteral("^[ \\t]*\\x{2028}[ \\t\\x{2028}]*(?=<)"));
        if (const QRegularExpressionMatch m = blankRe.match(b.text()); m.hasMatch()) {
            QTextCursor blank(b);
            blank.setPosition(b.position() + int(m.capturedLength()), QTextCursor::KeepAnchor);
            blank.removeSelectedText();
        }
        QStringList lines = b.text().split(QChar::LineSeparator);
        // Uno que se ha partido (al pegar, por ejemplo) y que sin el trozo de detrás se queda abierto.
        QTextBlock last = b;
        const Rule rule = ruleOf(lines.first(), false);
        while (rule.html && !rule.end.pattern().isEmpty() && !isWholeBlock(lines)
               && last.next().isValid() && last.next().blockFormat().boolProperty(BlockProperty)
               && !QTextCursor(last.next()).currentTable() && isInside(last.next(), b)) {
            last = last.next();
            lines << last.text().split(QChar::LineSeparator);
        }
        bool untilBlank = false;
        bool open = false;
        if (!isWholeBlock(lines, &untilBlank, &open) || (open && nextInside(last).isValid()))
            continue;
        // Si se le ha unido un párrafo con una imagen o un enlace, ahí dentro serían solo texto: el
        // HTML va por su lado, y él por el suyo. Y dos comentarios seguidos son dos bloques.
        QTextCursor c(b);
        if (last == b) {
            const QString text = b.text();
            const int formatted = firstFormatted(b);
            qsizetype end = text.size();
            if (formatted >= 0)
                end = htmlEnd(text, formatted);
            else if (rule.html && !open && !rule.end.pattern().isEmpty())
                end = lines.mid(0, endOf(rule, lines) + 1).join(QChar::LineSeparator).size();
            if (end == 0)
                continue;
            if (end < text.size()) {
                splitAt(b, int(end), formatted < 0);
                lines = b.text().split(QChar::LineSeparator);
                untilBlank = formatted >= 0 && untilBlank;
            }
        }
        c.setPosition(last.position() + last.length() - 1, QTextCursor::KeepAnchor);
        c.insertText(placeholder(pieces.size()), QTextCharFormat());
        pieces << settled(lines).join(QLatin1Char('\n'));
        b = c.block();
        // Uno que acaba en una línea en blanco la necesita también delante de una lista. Una definición,
        // no, si el que sigue es otro elemento de la suya.
        if (untilBlank && (rule.html || !b.textList()) && b.next().isValid() && b.next().textList()) {
            QTextBlockFormat loose;
            loose.setProperty(mdlistprefix::LooseProperty, true);
            QTextCursor(b.next()).mergeBlockFormat(loose);
        }
    }
}

// ¿Se escribirá lo primero del bloque como un texto cualquiera, sin marcas ni barra?
static bool isBareText(const QTextBlock &block)
{
    const QTextCharFormat format = block.begin().fragment().charFormat();
    return !format.fontFixedPitch() && format.anchorHref().isEmpty() && mdemphasis::styleOf(format, false) == 0
           && !format.boolProperty(mdmath::IsMathProperty) && !format.boolProperty(mdsupsub::SupSubProperty)
           && !format.boolProperty(mdescape::LiteralMarkerProperty);
}

// ¿Se escribe con una barra el salto forzado de esa posición? Con ella, una etiqueta ya no va sola.
static bool hasBackslash(const QTextBlock &block, int at)
{
    if (at >= block.length() - 1)
        return false;
    QTextCursor c(block);
    c.setPosition(block.position() + at + 1);
    return c.charFormat().boolProperty(mdhardbreak::BackslashProperty);
}

void findOpenings(QTextDocument *clone)
{
    for (QTextBlock b = clone ? clone->begin() : QTextBlock(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        if (!text.contains(QLatin1Char('<')) || isCode(b) || QTextCursor(b).currentTable())
            continue;
        const QStringList lines = text.split(QChar::LineSeparator);
        qsizetype at = 0;  // dónde empieza la línea
        qsizetype closed = -1;  // la última línea de lo que está abierto
        for (qsizetype i = 0; i < lines.size(); at += lines.at(i).size() + 1, ++i) {
            if (i <= closed || (i == 0 && isTask(b)))
                continue;
            // Los saltos del principio del texto no se escriben.
            const bool first = QStringView{text}.left(at).trimmed().isEmpty();
            const Rule rule = ruleOf(lines.at(i), !first);
            if (!rule.html)
                continue;
            if (rule.end.pattern().isEmpty()) {
                // Llega hasta una línea en blanco, y delante de una sublista no la hay. Detrás de un salto
                // forzado va sangrado, y no abre nada.
                const QTextBlock next = nextInside(b);
                if (first && next.isValid() && next.textList() && isBareText(b)
                    && (opensBlock(lines.at(i)) || !hasBackslash(b, int(at + lines.at(i).size())))) {
                    QTextBlockFormat loose;
                    loose.setProperty(mdlistprefix::LooseProperty, true);
                    QTextCursor(next).mergeBlockFormat(loose);
                }
                continue;
            }
            const qsizetype end = endOf(rule, lines.mid(i));
            if (end >= 0) {
                closed = i + end;
                continue;
            }
            QTextCursor c(b);
            const int sign = b.position() + int(at + lines.at(i).indexOf(QLatin1Char('<')));
            c.setPosition(sign);
            c.setPosition(sign + 1, QTextCursor::KeepAnchor);
            const QTextCharFormat before = c.charFormat();
            if (before.fontFixedPitch() || before.boolProperty(mdmath::IsMathProperty)
                || before.boolProperty(mdescape::LiteralMarkerProperty))
                continue;  // un código, una fórmula o lo que ya lleva su barra
            QTextCharFormat format;
            format.setProperty(OpeningProperty, true);
            c.mergeCharFormat(format);
        }
    }
}

void markOpenings(QTextDocument *clone, QStringList &pieces)
{
    const QString mark = placeholder(pieces.size());
    bool any = false;
    for (QTextBlock b = clone ? clone->begin() : QTextBlock(); b.isValid(); b = b.next()) {
        QList<QPair<int, QTextCharFormat>> found;
        for (auto it = b.begin(); !it.atEnd(); ++it)
            if (it.fragment().charFormat().boolProperty(OpeningProperty))
                found.prepend({it.fragment().position(), it.fragment().charFormat()});
        for (auto &[position, format] : found) {
            format.clearProperty(OpeningProperty);
            QTextCursor c(b);
            c.setPosition(position);
            c.setPosition(position + 1, QTextCursor::KeepAnchor);
            c.insertText(mark + QLatin1Char('<'), format);
            any = true;
        }
    }
    if (any)
        pieces << QString(mdsentinel::kNotFirst);
}

QString escapeOpenings(const QString &markdown)
{
    const QString mark = QString(mdsentinel::kNotFirst) + QLatin1Char('<');
    if (!markdown.contains(mark))
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<QPair<qsizetype, qsizetype>> openings;  // línea y posición
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const qsizetype at = lines.at(i).indexOf(mark);
        if (at >= 0)
            openings.append({i, at});
        lines[i].replace(mark, QStringLiteral("<"));
    }
    // De uno en uno: escapar el primero puede dejar abierto el siguiente. Con muchos, los que queden van
    // todos a la vez.
    constexpr int kRounds = 50;
    for (int round = 0; round <= kRounds && !openings.isEmpty(); ++round) {
        const QList<bool> html = blockLines(lines.join(QLatin1Char('\n')));
        bool any = false;
        for (auto it = openings.begin(); it != openings.end() && (!any || round == kRounds);) {
            if (!html.at(it->first)) {
                ++it;
                continue;
            }
            lines[it->first].insert(it->second, QLatin1Char('\\'));
            it = openings.erase(it);
            any = true;
        }
        if (!any)
            break;
    }
    return lines.join(QLatin1Char('\n'));
}

// Los saltos (U+2028) de una etiqueta o un comentario de dentro de un texto, como los demás saltos
// forzados. Con una sangría si la línea pudiera ser otra cosa: ahí no se puede escapar nada.
static QString withLines(const QString &tag)
{
    static const QRegularExpression safeRe(QStringLiteral("^(?:\\p{L}|-->)"));
    const QStringList lines = tag.split(QChar::LineSeparator);
    QString out = lines.first();
    for (qsizetype i = 1; i < lines.size(); ++i) {
        const QString line = lines.at(i).trimmed();
        if (line.isEmpty())
            continue;
        while (out.endsWith(QLatin1Char(' ')))
            out.chop(1);
        out += QStringLiteral("  \n");
        if (!safeRe.match(line).hasMatch())
            out += QString(4, QLatin1Char(' '));
        out += line;
    }
    return out;
}

void replaceTags(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    QTextCursor c(clone);
    c.beginEditBlock();
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        if (isCode(b) || !text.contains(QLatin1Char('<')))
            continue;
        QList<QPair<qsizetype, qsizetype>> found;
        QList<Run> runs;
        for (auto f = b.begin(); !f.atEnd(); ++f) {
            const int start = f.fragment().position();
            runs << Run{start, start + f.fragment().length(), f.fragment().charFormat()};
        }
        qsizetype run = 0;
        QRegularExpressionMatchIterator it = inlineRe().globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            if (isPlain(runs, run, b.position() + int(m.capturedStart()),
                        b.position() + int(m.capturedEnd())))
                found << qMakePair(m.capturedStart(), m.capturedLength());
        }
        const bool cell = QTextCursor(b).currentTable();
        for (qsizetype i = found.size() - 1; i >= 0; --i) {
            const int start = b.position() + int(found.at(i).first);
            QString tag = text.mid(found.at(i).first, found.at(i).second);
            if (cell)
                tag.replace(QLatin1Char('|'), QLatin1String("\\|"));
            tag = withLines(tag);
            c.setPosition(start + 1);
            const QTextCharFormat format = c.charFormat();
            c.setPosition(start);
            c.setPosition(start + int(found.at(i).second), QTextCursor::KeepAnchor);
            c.insertText(placeholder(pieces.size()), format);
            pieces << tag;
        }
    }
    c.endEditBlock();
}

QString restoreFromSentinels(const QString &markdown, const QStringList &pieces)
{
    if (pieces.isEmpty())
        return markdown;
    static const QRegularExpression re(QStringLiteral("[\\x{FDE8}]h([0-9]+)[\\x{FDE9}]"));
    static const QRegularExpression notSpaceRe(QStringLiteral("[^\\s>]"));
    static const QRegularExpression containerRe(QStringLiteral(
        "^(?:[\\s>]*(?:[-*+]|\\d{1,9}[.)])(?=[\\s\\x{FFFF}]))*[\\s>\\x{FFFF}]*(?:\\[[ xX]\\][\\s\\x{FFFF}]+)?"));
    QString out;
    qsizetype last = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        last = m.capturedEnd();
        const QString piece = pieces.value(m.capturedView(1).toLongLong());
        if (!piece.contains(QLatin1Char('\n'))) {
            out += piece;
            continue;
        }
        // Cada línea, con el prefijo de la primera; la viñeta, en blanco.
        QString prefix = out.mid(out.lastIndexOf(QLatin1Char('\n')) + 1);
        // Una etiqueta de dentro de un texto: lo que tenga delante en su línea no es de las demás.
        if (const qsizetype container = containerRe.match(prefix).capturedLength(); container < prefix.size())
            prefix.truncate(container);
        prefix.replace(notSpaceRe, QStringLiteral(" "));
        QString bare = prefix;
        while (bare.endsWith(QLatin1Char(' ')))
            bare.chop(1);
        const QStringList lines = piece.split(QLatin1Char('\n'));
        out += lines.first();
        for (qsizetype i = 1; i < lines.size(); ++i)
            out += QLatin1Char('\n') + (lines.at(i).isEmpty() ? bare : prefix + lines.at(i));
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

}  // namespace mdhtml
