/// \file
/// \brief Implementación de las anclas de HTML y de los enlaces a ellas.

#include "htmlanchors.h"

#include <algorithm>

#include <QHash>
#include <QList>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>
#include <QUrl>

#include "codespanfix.h"
#include "fencescan.h"
#include "htmlentities.h"
#include "linkscan.h"
#include "literalescapes.h"
#include "markdownrender.h"
#include "mathblocks.h"
#include "rawhtml.h"
#include "tablescan.h"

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
    // Sin recorrer el párrafo desde el principio: uno largo con muchas costaría un tiempo cuadrático.
    QTextCursor c(block);
    c.setPosition(start + 1);  // el formato es el del carácter de antes
    *format = c.charFormat();
    if (format->fontFixedPitch() || format->isAnchor() || format->boolProperty(mdmath::IsMathProperty)
        || format->boolProperty(mdescape::LiteralMarkerProperty))
        return false;
    for (int i = start + 2; i <= end; ++i) {
        c.setPosition(i);
        if (c.charFormat() != *format)
            return false;
    }
    return true;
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

// Los sitios a los que puede llevar un enlace. Con el mismo nombre vale el primero.
class Targets
{
public:
    void addAnchor(const QString &name, int position) { addFirst(m_anchors, name, position); }

    void addHeading(const QString &text, int position)
    {
        // El segundo «Notas» es `#notas-1`.
        const QString slug = headingSlug(text);
        const int n = m_seen[slug]++;
        addFirst(m_headings, n == 0 ? slug : slug + QLatin1Char('-') + QString::number(n), position);
        addFirst(m_loose, folded(text), position);
    }

    int find(const QString &fragment) const
    {
        if (fragment.isEmpty())
            return -1;
        if (const auto it = m_anchors.constFind(fragment); it != m_anchors.cend())
            return it.value();
        if (const auto it = m_headings.constFind(fragment.toLower()); it != m_headings.cend())
            return it.value();
        const QString loose = folded(fragment);
        return loose.isEmpty() ? -1 : m_loose.value(loose, -1);
    }

private:
    static void addFirst(QHash<QString, int> &to, const QString &name, int position)
    {
        if (!name.isEmpty() && !to.contains(name))
            to.insert(name, position);
    }

    QHash<QString, int> m_anchors;
    QHash<QString, int> m_headings;  // por su fragmento
    QHash<QString, int> m_loose;     // sin tildes ni signos
    QHash<QString, int> m_seen;
};

// El fragmento de un encabezado sale solo de su texto: en GitHub, una imagen no cuenta.
QString headingText(const QTextBlock &block)
{
    return block.text().remove(QChar::ObjectReplacementCharacter).trimmed();
}

// Un sitio de los que no dibuja nadie: una etiqueta con nombre, o un encabezado escrito en HTML.
struct HtmlTarget {
    qsizetype position = 0;
    QString text;
    bool heading = false;
};

QList<HtmlTarget> htmlTargets(const QString &text)
{
    static const QRegularExpression namedRe(
        QStringLiteral(R"re(<(?:[a-z][a-z0-9-]*(?=\s)[^<>]*?\sid|a(?=\s)[^<>]*?\sname)\s*=\s*(?:"([^"<>]+)"|'([^'<>]+)'|([^\s"'<>=`/]+)))re"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression headingRe(
        QStringLiteral("<h([1-6])(?:\\s[^<>]*)?>(.*?)</h\\1\\s*>"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression htmlRe(QStringLiteral("<[^<>]*>"));
    static const QRegularExpression entityRe(QStringLiteral("&(#?\\w+);"));
    QList<HtmlTarget> found;
    if (!text.contains(QLatin1Char('<')))
        return found;
    for (const QRegularExpressionMatch &m : namedRe.globalMatch(text))
        found << HtmlTarget{m.capturedStart(), m.captured(m.lastCapturedIndex()), false};
    for (const QRegularExpressionMatch &m : headingRe.globalMatch(text)) {
        const QString title = m.captured(2).remove(htmlRe);
        QString plain;
        qsizetype last = 0;
        for (const QRegularExpressionMatch &e : entityRe.globalMatch(title)) {
            const QString value = mdentity::decoded(e.capturedView(1));
            plain += title.mid(last, e.capturedStart() - last) + (value.isEmpty() ? e.captured() : value);
            last = e.capturedEnd();
        }
        found << HtmlTarget{m.capturedStart(), (plain + title.mid(last)).simplified(), true};
    }
    return found;
}

Targets targetsIn(const QTextDocument *doc)
{
    Targets targets;
    const QList<Mark> marks = marksIn(doc);
    for (const Mark &mark : marks)
        targets.addAnchor(mark.format.stringProperty(NameProperty), mark.position);
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().headingLevel() > 0)
            targets.addHeading(headingText(b), b.position());
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence))
            continue;
        const QList<HtmlTarget> html =
            htmlTargets(b.text().replace(QChar::LineSeparator, QLatin1Char('\n')));
        for (const HtmlTarget &target : html) {
            QTextCursor c(b);
            c.setPosition(b.position() + int(target.position) + 1);
            if (c.charFormat().fontFixedPitch())
                continue;  // un ejemplo
            if (target.heading)
                targets.addHeading(target.text, c.position() - 1);
            else
                targets.addAnchor(target.text, c.position() - 1);
        }
    }
    return targets;
}

// Los encabezados de un fuente en Markdown, con su título aún sin interpretar.
struct SourceHeading {
    qsizetype position = 0;
    QString title;
    int level = 1;
};

// `text`, sin los bloques de HTML, y con una letra en el sitio de cada signo de las fórmulas: una
// almohadilla ahí no es un encabezado.
QString withoutHtmlAndMath(const QString &markdown, const QString &text)
{
    QString out = text;
    const QList<bool> html = mdhtml::blockLines(markdown);
    qsizetype line = 0;
    for (QChar &c : out) {
        if (c == QLatin1Char('\n'))
            ++line;
        else if (html.value(line))
            c = QLatin1Char(' ');
    }
    const QList<mdmath::Span> formulas = mdmath::findMath(out);
    for (const mdmath::Span &formula : formulas)
        for (qsizetype i = formula.start; i < formula.start + formula.length; ++i)
            if (!out.at(i).isSpace())
                out[i] = QLatin1Char('x');
    return out;
}

QList<SourceHeading> sourceHeadings(const QString &markdown, const QString &text)
{
    static const QString kPrefix = QStringLiteral(
        "^(?:[ \\t]|>|(?:[-*+]|\\d{1,9}[.)])[ \\t]+(?:\\[[ xX]\\][ \\t]+)?)*");
    static const QRegularExpression prefixRe(kPrefix);
    static const QRegularExpression hashRe(kPrefix + QStringLiteral("#{1,6}(?:[ \\t]+|$)"));
    static const QRegularExpression underlineRe(QStringLiteral("^(?:[ \\t]|>)*(?:=+|-+)[ \\t]*$"));
    static const QRegularExpression ruleRe(QStringLiteral("^(?:[ \\t]|>)*(?:(?:[-*_][ \\t]*){3,}|=+[ \\t]*)$"));
    const QStringList source = markdown.split(QLatin1Char('\n'));
    // Con el código, el HTML y las fórmulas tapados.
    const QStringList lines = withoutHtmlAndMath(markdown, text).split(QLatin1Char('\n'));
    const QList<bool> inList = mdfence::insideList(source);
    const QList<int> columns = mdtablescan::columns(source);
    const auto prefixOf = [](const QString &line) { return prefixRe.match(line).capturedLength(); };
    QList<SourceHeading> found;
    QList<qsizetype> starts;
    qsizetype paragraph = -1;  // la primera línea del párrafo en el que se está
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        starts << start;
        start += line.size() + 1;
        const qsizetype prefix = prefixOf(line);
        const qsizetype quotes = mdfence::quotePrefixLen(line);
        const bool deep = prefix - quotes > 3 && !inList.at(i) && QStringView{line}.mid(quotes, 4).trimmed().isEmpty();
        if (const QRegularExpressionMatch m = hashRe.match(line); m.hasMatch() && !deep) {
            found << SourceHeading{starts.last(), source.at(i).mid(m.capturedLength()),
                                   int(m.captured().count(QLatin1Char('#')))};
            paragraph = -1;
        } else if (paragraph >= 0 && underlineRe.match(line).hasMatch()
                   && quotes == mdfence::quotePrefixLen(lines.at(paragraph))
                   && line.indexOf(QRegularExpression(QStringLiteral("[-=]"))) >= prefixOf(lines.at(paragraph))) {
            QStringList title;
            for (qsizetype k = paragraph; k < i; ++k)
                title << source.at(k).mid(prefixOf(lines.at(k))).trimmed();
            found << SourceHeading{starts.at(paragraph), title.join(QLatin1Char(' ')),
                                   line.contains(QLatin1Char('=')) ? 1 : 2};
            paragraph = -1;
        } else if (prefix == line.size() || columns.at(i) > 0 || ruleRe.match(line).hasMatch()) {
            paragraph = -1;
        } else if (paragraph < 0 || !QStringView{line}.left(prefix).trimmed().isEmpty()) {
            paragraph = quotes > 0 && paragraph >= 0 && prefix <= quotes ? paragraph : i;
        }
    }
    return found;
}

// Cada título, como se lee, o como lo enseña el índice (`shown`), con sus fórmulas e imágenes. Se
// interpretan todos a la vez, con las definiciones de sus enlaces.
void readTitles(QList<SourceHeading> &headings, const QString &markdown, bool shown = false)
{
    QString text;
    for (const SourceHeading &heading : std::as_const(headings))
        text += QStringLiteral("# ") + heading.title + QStringLiteral("\n\n");
    const QList<mdlinkscan::Definition> definitions = mdlinkscan::definitions(markdown);
    for (const mdlinkscan::Definition &d : definitions)
        text += markdown.mid(d.start, d.end - d.start) + QLatin1Char('\n');
    QTextDocument doc;
    doc.setMarkdown(mdrender::protect(text), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&doc);
    QStringList titles;
    const QList<OutlineHeading> read = mdoutline::headingsOf(&doc);
    for (const OutlineHeading &h : read)
        titles << (shown ? h.text : headingText(doc.findBlockByNumber(h.blockNumber)));
    for (qsizetype i = 0; titles.size() == headings.size() && i < titles.size(); ++i)
        headings[i].title = titles.at(i);
}

// El fuente con lo que va entre código tapado, sin mover nada de sitio: un ancla de ejemplo no es un
// destino.
QString withoutCode(const QString &markdown)
{
    QString text = markdown;
    for (QChar &c : text)
        if (c != QLatin1Char('\n'))
            c = QLatin1Char(' ');
    const auto ranges = mdcodespan::outsideCode(markdown);
    for (const auto &range : ranges)
        text.replace(range.start, range.end - range.start,
                     markdown.mid(range.start, range.end - range.start));
    // El de dentro de un título no puede ser un hueco: se confundiría con la sangría.
    const auto spans = mdcodespan::inlineCode(markdown);
    for (const auto &span : spans)
        for (qsizetype i = span.start; i < span.end; ++i)
            if (text.at(i) != QLatin1Char('\n'))
                text[i] = QLatin1Char('`');
    return text;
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
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada una
    for (auto m = marks.crbegin(); m != marks.crend(); ++m) {
        const QString source = m->format.stringProperty(SourceProperty);
        c.setPosition(m->position);
        c.setPosition(m->position + 1, QTextCursor::KeepAnchor);
        c.insertText(source, withoutMark(m->format));
        const int growth = int(source.size()) - 1;
        startShift += start && m->position < *start ? growth : 0;
        endShift += end && m->position < *end ? growth : 0;
    }
    c.endEditBlock();
    if (start)
        *start += startShift;
    if (end)
        *end += endShift;
}

void exportLinkTargets(QTextDocument *doc)
{
    if (!doc)
        return;
    struct Link {
        int start;
        int end;
        QString name;
    };
    QList<Link> links;
    QStringList existing;  // las que ya trae una página web
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            const QTextCharFormat format = f.charFormat();
            if (format.anchorHref().startsWith(QLatin1Char('#')))
                links << Link{f.position(), f.position() + f.length(),
                              format.anchorHref().mid(1)};
            if (format.isAnchor())
                existing << format.anchorNames();
        }

    QTextCursor c(doc);
    const auto merge = [&c](int start, int end, const QTextCharFormat &change) {
        c.setPosition(start);
        c.setPosition(end, QTextCursor::KeepAnchor);
        c.mergeCharFormat(change);
    };
    if (links.isEmpty())
        return;
    const Targets targets = targetsIn(doc);  // poner las anclas no mueve nada de sitio
    const auto find = [&targets](const QString &fragment) { return targets.find(fragment); };
    QHash<QString, QString> resolved;  // del destino escrito al nombre de su ancla
    QHash<int, QString> named;         // de la posición de un encabezado a su ancla
    for (const Link &link : std::as_const(links)) {
        if (!resolved.contains(link.name)) {
            QString &name = resolved[link.name];
            QString wanted = QUrl::fromPercentEncoding(link.name.toUtf8());
            int position = existing.contains(wanted) ? -1 : find(wanted);
            if (position < 0 && !existing.contains(link.name))
                position = find(wanted = link.name);
            if (position < 0)
                continue;
            name = nameAt(doc, position);
            if (name.isEmpty())
                name = named.value(position);
            if (name.isEmpty()) {
                static const QRegularExpression spaceRe(QStringLiteral("\\s+"));
                const QTextBlock heading = doc->findBlock(position);
                for (auto it = heading.begin(); !it.atEnd() && name.isEmpty(); ++it) {
                    const QTextFragment f = it.fragment();
                    if (f.charFormat().objectType() == AnchorObjectType)
                        continue;
                    name = wanted.replace(spaceRe, QStringLiteral("-"));
                    QTextCharFormat change;
                    change.setAnchor(true);
                    change.setAnchorNames(QStringList{name} + f.charFormat().anchorNames());
                    merge(f.position(), f.position() + f.length(), change);
                }
                named.insert(position, name);
            }
        }
        const QString name = resolved.value(link.name);
        if (name.isEmpty() || name == link.name)
            continue;
        QTextCharFormat change;
        change.setAnchorHref(QLatin1Char('#') + name);
        merge(link.start, link.end, change);
    }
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
        if (m->format.stringProperty(NameProperty).isEmpty())
            continue;  // un enlace sin texto (mdlink)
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
            if (it.fragment().charFormat().objectType() == AnchorObjectType)
                continue;  // otra que se va a quitar
            target = it.fragment();
            if (target.position() + target.length() > m->position)
                break;
        }
        // Sola en un elemento de lista, en una celda o al final del documento: un párrafo vacío no puede
        // llevar su nombre, y va al texto más cercano.
        for (block = block.next(); !target.isValid() && block.isValid(); block = block.next())
            if (!block.begin().atEnd())
                target = block.begin().fragment();
        for (block = c.block().previous(); !target.isValid() && block.isValid(); block = block.previous())
            for (auto it = block.begin(); !it.atEnd(); ++it)
                if (it.fragment().charFormat().objectType() != AnchorObjectType)
                    target = it.fragment();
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
    // Por puntos de código: un emoji son dos unidades, y GitHub lo quita.
    const QList<uint> text = heading.trimmed().toLower().toUcs4();
    for (const uint c : text) {
        if (QChar::isSpace(c))
            out += QLatin1Char('-');
        else if (QChar::isLetterOrNumber(c) || QChar::isMark(c) || c == U'-' || c == U'_')
            out += QString::fromUcs4(reinterpret_cast<const char32_t *>(&c), 1);
    }
    return out;
}

int findTarget(const QTextDocument *doc, const QString &fragment)
{
    return findTargets(doc, {fragment}).value(fragment, -1);
}

QHash<QString, int> findTargets(const QTextDocument *doc, const QStringList &fragments)
{
    QHash<QString, int> positions;
    if (!doc || fragments.isEmpty())
        return positions;
    const Targets targets = targetsIn(doc);
    for (const QString &fragment : fragments)
        positions.insert(fragment, targets.find(fragment));
    return positions;
}

QList<OutlineHeading> headingsInSource(const QString &markdown)
{
    QList<SourceHeading> found = sourceHeadings(markdown, withoutCode(markdown));
    readTitles(found, markdown, true);
    QList<OutlineHeading> headings;
    qsizetype from = 0;
    int line = 0;
    for (const SourceHeading &h : std::as_const(found)) {
        line += int(QStringView{markdown}.mid(from, h.position - from).count(QLatin1Char('\n')));
        from = h.position;
        headings << OutlineHeading{h.level, h.title.trimmed(), line};
    }
    return headings;
}

int findTargetInSource(const QString &markdown, const QString &fragment)
{
    const QString text = withoutCode(markdown);
    Targets targets;
    QRegularExpressionMatchIterator it = tagRe().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch tag = it.next();
        targets.addAnchor(nameIn(tag), int(tag.capturedStart()));
    }
    QList<SourceHeading> headings = sourceHeadings(markdown, text);
    readTitles(headings, markdown);
    const QList<HtmlTarget> html = htmlTargets(text);
    for (const HtmlTarget &target : html) {
        if (target.heading)
            headings << SourceHeading{target.position, target.text};
        else
            targets.addAnchor(target.text, int(target.position));
    }
    std::stable_sort(headings.begin(), headings.end(), [](const SourceHeading &a, const SourceHeading &b) {
        return a.position < b.position;
    });
    for (const SourceHeading &heading : std::as_const(headings))
        targets.addHeading(heading.title, int(heading.position));
    return targets.find(fragment);
}

}  // namespace mdanchor
