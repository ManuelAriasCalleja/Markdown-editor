/// \file
/// \brief Implementación de las anclas de HTML y de los enlaces a ellas.

#include "htmlanchors.h"

#include <QHash>
#include <QList>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>

#include "codespanfix.h"
#include "literalescapes.h"
#include "mathblocks.h"
#include "outline.h"

namespace mdanchor {

namespace {

// Solo las vacías: con texto dentro, o con un `href`, es otra cosa.
const QRegularExpression &tagRe()
{
    static const QRegularExpression re(
        QStringLiteral(R"re(<a\s+(?:id|name)\s*=\s*(?:"([^"<>]+)"|'([^'<>]+)')\s*>\s*</a>)re"),
        QRegularExpression::CaseInsensitiveOption);
    return re;
}

QString nameIn(const QRegularExpressionMatch &tag)
{
    return tag.captured(1).isEmpty() ? tag.captured(2) : tag.captured(1);
}

struct Mark {
    int position;
    QTextCharFormat format;
};

QList<Mark> marksIn(const QTextDocument *doc)
{
    QList<Mark> marks;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.charFormat().objectType() != AnchorObjectType)
                continue;
            for (int i = 0; i < f.length(); ++i)
                marks << Mark{f.position() + i, f.charFormat()};
        }
    }
    return marks;
}

QTextCharFormat withoutMark(QTextCharFormat format)
{
    format.clearProperty(QTextFormat::ObjectType);
    format.clearProperty(SourceProperty);
    format.clearProperty(NameProperty);
    return format;
}

// Lo tecleado detrás de un ancla lleva todavía sus propiedades, y Qt parte un enlace donde cambia
// el formato.
void clearInherited(QTextDocument *doc)
{
    QList<QPair<QPair<int, int>, QTextCharFormat>> changes;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            const QTextCharFormat format = f.charFormat();
            if (!format.hasProperty(SourceProperty) || format.objectType() == AnchorObjectType)
                continue;
            QTextCharFormat clean = format;
            clean.clearProperty(SourceProperty);
            clean.clearProperty(NameProperty);
            changes << qMakePair(qMakePair(f.position(), f.position() + f.length()), clean);
        }
    }
    QTextCursor c(doc);
    for (const auto &change : std::as_const(changes)) {
        c.setPosition(change.first.first);
        c.setPosition(change.first.second, QTextCursor::KeepAnchor);
        c.setCharFormat(change.second);
    }
}

// ¿Tiene todo el tramo el mismo formato, y es texto corriente? Si no, dentro de la etiqueta hay
// algo que Qt ha leído como Markdown, y lo que se ve ya no es lo que ponía.
bool isPlainRun(const QTextBlock &block, int start, int end, QTextCharFormat *format)
{
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        if (start < f.position() || start >= f.position() + f.length())
            continue;
        *format = f.charFormat();
        return end <= f.position() + f.length() && !format->fontFixedPitch()
               && !format->isAnchor() && !format->boolProperty(mdmath::IsMathProperty)
               && !format->boolProperty(mdescape::LiteralMarkerProperty);
    }
    return false;
}

// Para comparar sin tildes ni signos: hay quien escribe el enlace a mano como `#que-es`.
QString folded(const QString &text)
{
    QString out;
    const QString decomposed = headingSlug(text).normalized(QString::NormalizationForm_D);
    for (const QChar c : decomposed) {
        if (c == QLatin1Char('-') && (out.isEmpty() || out.endsWith(c)))
            continue;
        if (!c.isMark())
            out += c;
    }
    while (out.endsWith(QLatin1Char('-')))
        out.chop(1);
    return out;
}

struct Target {
    QString name;
    int position;
};

int choose(const QList<Target> &anchors, const QList<Target> &headings, const QString &fragment)
{
    if (fragment.isEmpty())
        return -1;
    for (const Target &anchor : anchors)
        if (anchor.name == fragment)
            return anchor.position;
    // El segundo «Notas» es `#notas-1`.
    QHash<QString, int> seen;
    const QString wanted = fragment.toLower();
    for (const Target &heading : headings) {
        const QString slug = headingSlug(heading.name);
        const int n = seen[slug]++;
        if ((n == 0 ? slug : slug + QLatin1Char('-') + QString::number(n)) == wanted)
            return heading.position;
    }
    const QString loose = folded(fragment);
    for (const Target &heading : headings)
        if (!loose.isEmpty() && folded(heading.name) == loose)
            return heading.position;
    return -1;
}

}  // namespace

void renderInDocument(QTextDocument *doc, int from, int to)
{
    if (!doc)
        return;
    struct Edit {
        int start;
        int end;
        QTextCharFormat format;
    };
    QList<Edit> edits;
    for (QTextBlock b = doc->findBlock(from); b.isValid(); b = b.next()) {
        if (to >= 0 && b.position() >= to)
            break;
        const QString text = b.text();
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence)
            || !text.contains(QLatin1String("</a>"), Qt::CaseInsensitive))
            continue;
        QRegularExpressionMatchIterator it = tagRe().globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch tag = it.next();
            const int start = b.position() + int(tag.capturedStart());
            const int end = b.position() + int(tag.capturedEnd());
            QTextCharFormat format;
            if (start < from || (to >= 0 && end > to) || !isPlainRun(b, start, end, &format))
                continue;
            format.setObjectType(AnchorObjectType);
            format.setProperty(SourceProperty, tag.captured());
            format.setProperty(NameProperty, nameIn(tag));
            edits << Edit{start, end, format};
        }
    }
    QTextCursor c(doc);
    c.beginEditBlock();
    for (auto e = edits.crbegin(); e != edits.crend(); ++e) {
        c.setPosition(e->start);
        c.setPosition(e->end, QTextCursor::KeepAnchor);
        c.insertText(QString(QChar::ObjectReplacementCharacter), e->format);
    }
    c.endEditBlock();
}

void restoreSource(QTextDocument *doc, int *start, int *end)
{
    if (!doc)
        return;
    clearInherited(doc);
    const QList<Mark> marks = marksIn(doc);
    int startShift = 0;
    int endShift = 0;
    QTextCursor c(doc);
    for (auto m = marks.crbegin(); m != marks.crend(); ++m) {
        const QString source = m->format.stringProperty(SourceProperty);
        c.setPosition(m->position);
        c.setPosition(m->position + 1, QTextCursor::KeepAnchor);
        c.insertText(source, withoutMark(m->format));
        const int growth = int(source.size()) - 1;
        startShift += start && m->position < *start ? growth : 0;
        endShift += end && m->position < *end ? growth : 0;
    }
    if (start)
        *start += startShift;
    if (end)
        *end += endShift;
}

void exportNames(QTextDocument *doc)
{
    if (!doc)
        return;
    clearInherited(doc);
    const QList<Mark> marks = marksIn(doc);
    QTextCursor c(doc);
    for (auto m = marks.crbegin(); m != marks.crend(); ++m) {
        c.setPosition(m->position);
        c.deleteChar();
        QTextBlock block = c.block();
        const QTextBlock next = block.next();
        // Sola en su párrafo: es del bloque de debajo, y el párrafo sobra.
        if (block.length() == 1 && next.isValid() && !block.textList() && !c.currentTable()
            && !QTextCursor(next).currentTable()) {
            const QTextBlockFormat blockFormat = next.blockFormat();
            const QTextCharFormat charFormat = next.charFormat();
            c.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
            c.removeSelectedText();
            c.setBlockFormat(blockFormat);
            c.setBlockCharFormat(charFormat);
            block = c.block();
        }
        QTextFragment target;
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            target = it.fragment();
            if (target.position() + target.length() > m->position)
                break;
        }
        if (!target.isValid())
            continue;
        QTextCharFormat change;
        change.setAnchor(true);
        change.setAnchorNames(QStringList{m->format.stringProperty(NameProperty)}
                              + target.charFormat().anchorNames());
        const int first = target.position();
        c.setPosition(first);
        c.setPosition(first + target.length(), QTextCursor::KeepAnchor);
        c.mergeCharFormat(change);
    }
}

QString nameAt(const QTextDocument *doc, int position)
{
    if (!doc || position < 0)
        return {};
    const QTextBlock block = doc->findBlock(position);
    for (auto it = block.begin(); block.isValid() && !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        if (position >= f.position() && position < f.position() + f.length())
            return f.charFormat().objectType() == AnchorObjectType
                       ? f.charFormat().stringProperty(NameProperty)
                       : QString();
    }
    return {};
}

QString headingSlug(const QString &heading)
{
    QString out;
    const QString text = heading.trimmed().toLower();
    for (const QChar c : text) {
        if (c.isSpace())
            out += QLatin1Char('-');
        else if (c.isLetterOrNumber() || c.isMark() || c.isSurrogate() || c == QLatin1Char('-')
                 || c == QLatin1Char('_'))
            out += c;
    }
    return out;
}

int findTarget(const QTextDocument *doc, const QString &fragment)
{
    if (!doc)
        return -1;
    QList<Target> anchors;
    const QList<Mark> marks = marksIn(doc);
    for (const Mark &mark : marks)
        anchors << Target{mark.format.stringProperty(NameProperty), mark.position};
    QList<Target> headings;
    const QList<OutlineHeading> outline = mdoutline::headingsOf(doc);
    for (const OutlineHeading &heading : outline)
        headings << Target{heading.text, doc->findBlockByNumber(heading.blockNumber).position()};
    return choose(anchors, headings, fragment);
}

int findTargetInSource(const QString &markdown, const QString &fragment)
{
    static const QRegularExpression headingRe(
        QStringLiteral("^ {0,3}#{1,6}[ \\t]+()"), QRegularExpression::MultilineOption);
    static const QRegularExpression closingRe(QStringLiteral("[ \\t]+#+[ \\t]*$"));
    // Lo que va entre código se tapa sin mover nada de sitio: un ancla de ejemplo no es un destino.
    QString text = markdown;
    for (QChar &c : text)
        if (c != QLatin1Char('\n'))
            c = QLatin1Char(' ');
    const auto ranges = mdcodespan::outsideCode(markdown);
    for (const auto &range : ranges)
        text.replace(range.start, range.end - range.start,
                     markdown.mid(range.start, range.end - range.start));
    QList<Target> anchors;
    QRegularExpressionMatchIterator it = tagRe().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch tag = it.next();
        anchors << Target{nameIn(tag), int(tag.capturedStart())};
    }
    QList<Target> headings;
    it = headingRe.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        // El título, con su código (que en `text` está tapado) y sin las etiquetas.
        qsizetype end = markdown.indexOf(QLatin1Char('\n'), m.capturedStart(1));
        end = end < 0 ? markdown.size() : end;
        QString title = markdown.mid(m.capturedStart(1), end - m.capturedStart(1));
        title.remove(closingRe).remove(tagRe());
        headings << Target{title, int(m.capturedStart())};
    }
    return choose(anchors, headings, fragment);
}

}  // namespace mdanchor
