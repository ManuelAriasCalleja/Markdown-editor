/// \file
/// \brief Implementación de la conservación del HTML.

#include "rawhtml.h"

#include <QList>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "codespanfix.h"
#include "fencescan.h"
#include "literalescapes.h"
#include "mathblocks.h"
#include "sentinels.h"
#include "signs.h"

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

// ¿Es `text` un bloque de HTML de principio a fin?
bool isWholeBlock(const QStringList &lines)
{
    const Rule rule = ruleOf(lines.first(), false);
    if (!rule.html)
        return false;
    if (rule.end.pattern().isEmpty()) {
        for (const QString &line : lines)
            if (line.trimmed().isEmpty())
                return false;
        return true;
    }
    for (qsizetype i = 0; i < lines.size(); ++i)
        if (rule.end.match(lines.at(i)).hasMatch())
            return i == lines.size() - 1;
    return false;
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

// La línea sin el prefijo de `level` citas ni los espacios de la lista, `indent` como mucho.
QString inside(const QString &line, int level, qsizetype indent, bool *belongs)
{
    qsizetype i = 0;
    for (int n = 0; n < level; ++n) {
        qsizetype at = i;
        while (at < line.size() && line.at(at) == QLatin1Char(' '))
            ++at;
        if (at >= line.size() || line.at(at) != QLatin1Char('>')) {
            *belongs = false;
            return line;
        }
        i = at + 1;
        if (i < line.size() && line.at(i) == QLatin1Char(' '))
            ++i;
    }
    qsizetype taken = 0;
    while (taken < indent && i < line.size() && line.at(i) == QLatin1Char(' ')) {
        ++i;
        ++taken;
    }
    const QString body = line.mid(i);
    *belongs = taken == indent || body.trimmed().isEmpty();
    return body;
}

QString protectBlocks(const QString &markdown)
{
    static const QRegularExpression leadRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4})*[ \\t]*"));
    static const QRegularExpression notTextRe(
        QStringLiteral("^ {0,3}(?:#{1,6}(?:[ \\t]|$)|(?:[-*_][ \\t]*){3,}$)"));
    // Un ancla sola en su línea ya la conserva mdanchor, y detrás suele ir el encabezado.
    static const QRegularExpression anchorRe(
        QStringLiteral("^<a\\s+(?:id|name)\\s*=\\s*(?:\"[^\"]*\"|'[^']*')\\s*>\\s*(?:</a>)?\\s*$"),
        QRegularExpression::CaseInsensitiveOption);
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<bool> code = mdfence::indentedCode(lines);
    QStringList out;
    out.reserve(lines.size());
    mdfence::Tracker tracker;
    bool afterText = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = tracker.feed(line, code.at(i));
        const qsizetype quoted = mdfence::quotePrefixLen(line);
        const QString body = line.mid(quoted);
        const qsizetype lead = leadRe.match(body).capturedLength();
        const QString first = body.mid(lead);
        const bool text = kind == mdfence::Tracker::Line::Text && !code.at(i);
        const bool item = !QStringView{body}.left(lead).trimmed().isEmpty();
        const Rule rule = text ? ruleOf(first, afterText && !item) : Rule();
        const bool wasText = afterText;
        afterText = text && !first.isEmpty() && !notTextRe.match(body).hasMatch();
        if (!rule.html || anchorRe.match(first).hasMatch()) {
            out << line;
            continue;
        }
        const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
        const bool untilBlank = rule.end.pattern().isEmpty();
        // Fuera de una lista, los espacios de delante no son de nadie.
        const qsizetype indent = item || mdfence::insideList(lines, i) ? lead : 0;
        QStringList raw{first};
        bool closed = !untilBlank && rule.end.match(first).hasMatch();
        qsizetype next = i + 1;
        for (; !closed && next < lines.size(); ++next) {
            bool belongs = true;
            const QString more = inside(lines.at(next), level, indent, &belongs);
            if (!belongs || (untilBlank && more.trimmed().isEmpty()))
                break;
            raw << more;
            closed = !untilBlank && rule.end.match(more).hasMatch();
        }
        if (!untilBlank && !closed) {
            out << line;  // no acaba nunca
            continue;
        }
        const QString quotes = line.left(quoted).trimmed();
        if (wasText && !item)
            out << quotes;
        out << line.left(quoted + lead) + mdsigns::kRawBlock
                   + disguised(raw.join(QLatin1Char('\n')));
        if (next < lines.size())
            out << quotes;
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

// Los signos que Qt no sabe descifrar por su nombre, con una barra.
QString withKnownEntities(QString text)
{
    static const QList<QPair<QLatin1String, char>> signs = {
        {QLatin1String("quest"), '?'}, {QLatin1String("excl"), '!'}, {QLatin1String("num"), '#'},
        {QLatin1String("dollar"), '$'}, {QLatin1String("percnt"), '%'}, {QLatin1String("ast"), '*'},
        {QLatin1String("lpar"), '('}, {QLatin1String("rpar"), ')'}, {QLatin1String("plus"), '+'},
        {QLatin1String("comma"), ','}, {QLatin1String("period"), '.'}, {QLatin1String("sol"), '/'},
        {QLatin1String("colon"), ':'}, {QLatin1String("semi"), ';'}, {QLatin1String("equals"), '='},
        {QLatin1String("commat"), '@'}, {QLatin1String("lsqb"), '['}, {QLatin1String("rsqb"), ']'},
        {QLatin1String("lbrack"), '['}, {QLatin1String("rbrack"), ']'}, {QLatin1String("bsol"), '\\'},
        {QLatin1String("lowbar"), '_'}, {QLatin1String("grave"), '`'}, {QLatin1String("lbrace"), '{'},
        {QLatin1String("rbrace"), '}'}, {QLatin1String("lcub"), '{'}, {QLatin1String("rcub"), '}'},
        {QLatin1String("vert"), '|'}, {QLatin1String("verbar"), '|'},
    };
    if (!text.contains(QLatin1Char('&')))
        return text;
    for (const auto &sign : signs)
        text.replace(QLatin1Char('&') + sign.first + QLatin1Char(';'),
                     QLatin1Char('\\') + QString(QLatin1Char(sign.second)));
    return text;
}

QString protectTags(const QString &markdown)
{
    static const QRegularExpression entityRe(QStringLiteral("&(?:lt|#60|#x3c);(?=[A-Za-z/!?])"),
                                             QRegularExpression::CaseInsensitiveOption);
    QString out;
    qsizetype last = 0;
    const auto texts = mdcodespan::outsideCode(markdown);
    for (const mdcodespan::Range &range : texts) {
        const QString text = markdown.mid(range.start, range.end - range.start);
        out += QStringView{markdown}.mid(last, range.start - last);
        last = range.end;
        qsizetype done = 0;
        const auto plain = [&](qsizetype until) {
            // Lo que era texto y no una etiqueta lo sigue siendo.
            QString part = text.mid(done, until - done).replace(entityRe, QStringLiteral("\\<"));
            out += withKnownEntities(part);
            done = until;
        };
        QRegularExpressionMatchIterator it = inlineRe().globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            if (isEscaped(text, m.capturedStart()))
                continue;
            plain(m.capturedStart());
            const QString tag = m.captured();
            for (qsizetype i = 0; i < tag.size(); ++i) {
                const QChar c = tag.at(i);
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

// ¿Es texto corriente todo el tramo? Si no, no es una etiqueta: hay código, una fórmula, o algo que
// se ha escrito como texto.
bool isPlain(const QTextBlock &block, int start, int end)
{
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        if (f.position() + f.length() <= start || f.position() >= end)
            continue;
        const QTextCharFormat format = f.charFormat();
        if (format.fontFixedPitch() || format.isImageFormat()
            || format.boolProperty(mdmath::IsMathProperty)
            || (f.position() <= start && format.boolProperty(mdescape::LiteralMarkerProperty)))
            return false;
    }
    return true;
}

}  // namespace

QString placeholder(qsizetype index)
{
    return mdsentinel::kCodeOpen + QLatin1Char('h') + QString::number(index)
           + mdsentinel::kCodeClose;
}

bool opensBlock(const QString &text)
{
    return ruleOf(text, true).html;
}

QString protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1Char('<')) && !markdown.contains(QLatin1Char('&')))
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

void replaceBlocks(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (!b.blockFormat().boolProperty(BlockProperty) || isCode(b)
            || QTextCursor(b).currentTable())
            continue;
        const QStringList lines = b.text().split(QChar::LineSeparator);
        if (!isWholeBlock(lines))
            continue;
        QTextCursor c(b);
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.insertText(placeholder(pieces.size()), QTextCharFormat());
        pieces << lines.join(QLatin1Char('\n'));
        b = c.block();
    }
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
        QRegularExpressionMatchIterator it = inlineRe().globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            if (isPlain(b, b.position() + int(m.capturedStart()),
                        b.position() + int(m.capturedEnd())))
                found << qMakePair(m.capturedStart(), m.capturedLength());
        }
        const bool cell = QTextCursor(b).currentTable();
        for (qsizetype i = found.size() - 1; i >= 0; --i) {
            const int start = b.position() + int(found.at(i).first);
            QString tag = text.mid(found.at(i).first, found.at(i).second);
            if (cell)
                tag.replace(QLatin1Char('|'), QLatin1String("\\|"));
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
