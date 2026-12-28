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
#include "sentinels.h"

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
    static const QRegularExpression markerRe(QStringLiteral("^((?:[-*+]|[0-9]+[.)]) *)(\\[[ xX]\\] *)?"));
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

}  // namespace mdlistprefix
