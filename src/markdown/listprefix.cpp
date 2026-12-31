/// \file
/// \brief Implementación de los prefijos de los bloques de una lista.

#include "listprefix.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>

#include "codeblock.h"
#include "fencescan.h"
#include "sentinels.h"
#include "signs.h"

namespace mdlistprefix {

namespace {

constexpr QChar kTag = mdsentinel::kListBlock;

// Lo que ha puesto el escritor delante: citas y espacios.
qsizetype writtenPrefix(const QString &line)
{
    qsizetype i = 0;
    while (i < line.size() && (line.at(i) == QLatin1Char(' ') || line.at(i) == QLatin1Char('>')))
        ++i;
    return i;
}

QString quoteMarks(int count)
{
    return QStringLiteral("> ").repeated(count);
}

Block blockOf(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    Block out;
    out.quotes = format.intProperty(QTextFormat::BlockQuoteLevel);
    if (const QTextList *list = block.textList()) {
        out.item = true;
        out.level = qMax(1, list->format().indent());
        if (format.marker() == QTextBlockFormat::MarkerType::Checked)
            out.checkbox = QStringLiteral("[x] ");
        else if (format.marker() == QTextBlockFormat::MarkerType::Unchecked)
            out.checkbox = QStringLiteral("[ ] ");
    } else {
        out.level = format.indent();
    }
    return out;
}

}  // namespace

Blocks insert(QTextDocument *clone)
{
    Blocks blocks;
    if (!clone)
        return blocks;
    QTextCursor c(clone);
    QTextBlockFormat previous;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (format.hasProperty(QTextFormat::BlockCodeFence)) {
            if (!mdcodeblock::sameFence(previous, format))
                blocks.fences << blockOf(b);
        } else if (!format.hasProperty(QTextFormat::BlockCodeLanguage)
                   && !QTextCursor(b).currentTable()) {
            const Block block = blockOf(b);
            if (block.level > 0) {
                c.setPosition(b.position() + b.length() - 1);
                c.insertText(kTag + QString::number(blocks.texts.size()) + kTag,
                             QTextCharFormat());
                blocks.texts << block;
            }
        }
        previous = format;
    }
    return blocks;
}

Writer::Writer(const Blocks &blocks)
    : m_blocks(blocks)
    , m_levels{Level()}
{
}

QString Writer::prefixInside(const Block &block) const
{
    const qsizetype parent = block.item ? block.level - 1 : block.level;
    const Level &level = m_levels.at(qMin(parent, m_levels.size() - 1));
    if (block.quotes >= level.quotes)
        return level.prefix + quoteMarks(block.quotes - level.quotes);
    return quoteMarks(block.quotes);  // fuera de la cita en la que está la lista
}

QStringList Writer::text(const QStringList &lines)
{
    static const QRegularExpression tagRe(QStringLiteral("[\\x{FDEF}]([0-9]+)[\\x{FDEF}]"));
    static const QRegularExpression markerRe(QStringLiteral("^((?:[-*+]|[0-9]+[.)]) *)(\\[[ xX]\\](?: +|$))?"));
    QStringList out = lines;
    qsizetype index = -1;
    for (QString &line : out) {
        const QRegularExpressionMatch tag = tagRe.match(line);
        if (!tag.hasMatch())
            continue;
        index = tag.capturedView(1).toLongLong();
        line.remove(tag.capturedStart(), tag.capturedLength());
        break;
    }
    if (index < 0 || index >= m_blocks.texts.size())
        return lines;
    const Block &block = m_blocks.texts.at(index);

    QString prefix = prefixInside(block);
    QString first = out.first().mid(writtenPrefix(out.first()));
    if (block.item) {
        const QRegularExpressionMatch marker = markerRe.match(first);
        // Lo de dentro se alinea con el texto; la casilla es ya parte de él.
        const QString mark = marker.captured(1);
        first = mark + block.checkbox + first.mid(marker.capturedLength());
        m_levels.resize(qMin(qsizetype(block.level), m_levels.size()));
        m_levels << Level{prefix + QString(mark.size(), QLatin1Char(' ')), block.quotes};
    }
    out.first() = prefix + first;
    if (block.item)
        prefix = m_levels.last().prefix;
    for (qsizetype i = 1; i < out.size(); ++i)
        out[i] = prefix + out.at(i).mid(writtenPrefix(out.at(i)));
    return out;
}

QStringList Writer::fence(const QStringList &lines)
{
    if (m_nextFence >= m_blocks.fences.size())
        return lines;
    const Block &block = m_blocks.fences.at(m_nextFence++);
    if (block.level < 1)
        return lines;
    // En el código los espacios de delante son suyos: solo se quitan los que lleva la valla.
    const qsizetype written = writtenPrefix(lines.first());
    const QString prefix = prefixInside(block);
    QStringList out;
    out.reserve(lines.size());
    for (const QString &line : lines) {
        const QString code = line.mid(qMin(written, writtenPrefix(line)));
        out << (code.isEmpty() ? prefix.trimmed() : prefix + code);
    }
    return out;
}

QString protectLoose(const QString &markdown)
{
    // 1: la sangría · 2: la viñeta · 3: la casilla
    static const QRegularExpression itemRe(
        QStringLiteral("^( *)((?:[-*+]|\\d{1,9}[.)]) {1,4})(\\[[ xX]\\] +)?(?=\\S)"));
    // Lo que tiene que ir lo primero en su línea para ser lo que es.
    static const QRegularExpression startRe(
        QStringLiteral("^(?:#{1,6}(?: |$)|>|```|~~~|(?:[-*+]|\\d{1,9}[.)])(?: |$)|(?:[-*_] *){3,}$)"));
    static const QRegularExpression ruleRe(QStringLiteral("^ {0,3}(?:(?:- *){3,}|(?:\\* *){3,})$"));
    QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<bool> code = mdfence::indentedCode(lines);
    mdfence::Tracker tracker;
    QList<qsizetype> items;  // dónde empieza el contenido de cada elemento abierto
    int quotes = 0;
    bool blank = false;
    bool fence = false;  // lo de antes es el cierre de un bloque de código
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString &line = lines[i];
        const qsizetype prefix = mdfence::quotePrefixLen(line);
        const QString body = line.mid(prefix);
        const mdfence::Tracker::Line kind = tracker.feed(line, code.at(i));
        const bool text = kind == mdfence::Tracker::Line::Text && !code.at(i);
        if (body.trimmed().isEmpty()) {
            blank = true;
            continue;
        }
        const int level = int(QStringView{line}.left(prefix).count(QLatin1Char('>')));
        if (level != quotes)
            items.clear();
        quotes = level;
        const bool afterBlank = blank;
        blank = false;
        const bool afterFence = fence;
        fence = kind == mdfence::Tracker::Line::Closes;
        qsizetype indent = 0;
        while (indent < body.size() && body.at(indent) == QLatin1Char(' '))
            ++indent;
        const QRegularExpressionMatch m = itemRe.match(body);
        const bool item = text && m.hasMatch() && !ruleRe.match(body).hasMatch();
        bool sibling = false;
        while (!items.isEmpty() && indent < items.last() && (item || afterBlank)) {
            items.removeLast();
            sibling = true;
        }
        if (!item)
            continue;
        items << m.capturedLength(1) + m.capturedLength(2);
        // `- [x](u)` no es una tarea, y Qt se quedaría con el corchete.
        static const QRegularExpression notTaskRe(QStringLiteral("^\\[[ xX]\\](?=[(\\[])(?!\\[\\])"));
        if (!m.hasCaptured(3) && notTaskRe.match(body.mid(m.capturedEnd())).hasMatch())
            line.insert(prefix + m.capturedEnd() + 1, mdsigns::kNothing);
        if ((sibling || afterFence) && afterBlank && !startRe.match(body.mid(m.capturedEnd())).hasMatch())
            line.insert(prefix + m.capturedEnd(), mdsigns::kLooseItem);
    }
    return lines.join(QLatin1Char('\n'));
}

void renderLoose(QTextDocument *doc)
{
    if (!doc)
        return;
    for (QTextCursor c = mdsigns::find(doc, mdsigns::kLooseItem); !c.isNull();
         c = mdsigns::find(doc, mdsigns::kLooseItem, c)) {
        c.removeSelectedText();
        if (!c.block().textList())
            continue;
        QTextBlockFormat format;
        format.setProperty(LooseProperty, true);
        c.mergeBlockFormat(format);
    }
}

namespace {
const QString kLooseMark =
    mdsentinel::kCodeOpen + QStringLiteral("b") + mdsentinel::kCodeClose;
}

void markLoose(QTextDocument *clone)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next())
        if (b.blockFormat().boolProperty(LooseProperty) && b.textList() && b.length() > 1
            && b.previous().isValid()
            && !b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage))
            QTextCursor(b).insertText(kLooseMark, QTextCharFormat());
}

QString restoreLoose(const QString &markdown)
{
    if (!markdown.contains(kLooseMark))
        return markdown;
    const auto isBlank = [](const QString &line) {
        return QStringView{line}.mid(writtenPrefix(line)).trimmed().isEmpty();
    };
    QStringList out;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    for (QString line : lines) {
        if (line.contains(kLooseMark)) {
            line.remove(kLooseMark);
            const QString prefix = line.left(writtenPrefix(line));
            if (!out.isEmpty() && !isBlank(out.last()))
                out << prefix.left(prefix.lastIndexOf(QLatin1Char('>')) + 1);
        }
        out << line;
    }
    return out.join(QLatin1Char('\n'));
}

}  // namespace mdlistprefix
