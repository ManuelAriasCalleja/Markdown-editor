/// \file
/// \brief Implementación de la separación entre citas seguidas.

#include "quotes.h"

#include <QAtomicInt>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>

#include "fencescan.h"
#include "sentinels.h"

namespace mdquote {

namespace {

int levelOf(const QTextBlockFormat &format)
{
    return format.intProperty(QTextFormat::BlockQuoteLevel);
}

QStringList pathOf(const QTextBlockFormat &format)
{
    return format.stringProperty(PathProperty).split(QLatin1Char(','), Qt::SkipEmptyParts);
}

void setPath(const QTextBlock &block, const QStringList &path)
{
    QTextBlockFormat format;
    format.setProperty(PathProperty, path.join(QLatin1Char(',')));
    QTextCursor(block).mergeBlockFormat(format);
}

// Pone el número `id` a la cita de nivel `level + 1`; "0" es que no se sabe.
void setId(QStringList &path, int level, const QString &id)
{
    while (path.size() <= level)
        path << QStringLiteral("0");
    path[level] = id;
}

QString nextId()
{
    static QAtomicInt last;
    return QString::number(last.fetchAndAddRelaxed(1) + 1);
}

bool inTable(const QTextBlock &block)
{
    return QTextCursor(block).currentTable() != nullptr;
}

// Quita el párrafo marcado. Entre dos tablas se queda, vacío: es el que Qt pone siempre ahí.
void removeBlock(QTextDocument *doc, const QTextBlock &block)
{
    const QTextBlock before = block.previous();
    const QTextBlock after = block.next();
    QTextCursor c(block);
    if (before.isValid() && !inTable(before)) {
        const QTextBlockFormat format = before.blockFormat();
        const int position = before.position();
        c.setPosition(position + before.length() - 1);
        c.setPosition(block.position() + block.length() - 1, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        QTextCursor(doc->findBlock(position)).setBlockFormat(format);
    } else if (after.isValid() && !inTable(after)) {
        const QTextBlockFormat format = after.blockFormat();
        const int position = block.position();
        c.setPosition(position);
        c.setPosition(after.position(), QTextCursor::KeepAnchor);
        c.removeSelectedText();
        QTextCursor(doc->findBlock(position)).setBlockFormat(format);
    } else {
        c.select(QTextCursor::BlockUnderCursor);
        c.setPosition(block.position());
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.removeSelectedText();
    }
}

}  // namespace

int splitLevel(const QTextBlockFormat &before, const QTextBlockFormat &after)
{
    const QStringList a = pathOf(before);
    const QStringList b = pathOf(after);
    const qsizetype common = qMin(qMin(a.size(), b.size()),
                                  qsizetype(qMin(levelOf(before), levelOf(after))));
    for (qsizetype i = 0; i < common; ++i)
        if (a.at(i) != b.at(i) && a.at(i) != QLatin1String("0") && b.at(i) != QLatin1String("0"))
            return int(i);
    return -1;
}

QString protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1Char('>')))
        return markdown;
    static const QRegularExpression itemRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4})+(?=>)"));
    // Lo que no puede seguir un párrafo de la cita de la línea de antes.
    static const QRegularExpression startRe(
        QStringLiteral("^ {0,3}(?:#{1,6}[ \\t]|[-*+][ \\t]|1[.)][ \\t]|```|~~~|(?:[-*_][ \\t]*){3,}$)"));
    static const QRegularExpression notSpaceRe(QStringLiteral("\\S"));
    const auto quotesIn = [](const QString &line) {
        return int(QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>')));
    };
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    mdfence::Tracker tracker;
    int last = 0;     // nivel de cita de la última línea con texto
    int between = -1;  // el menor de las líneas en blanco que van detrás; -1 si no hay
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = tracker.feed(line);
        const int quotes = quotesIn(line);
        if (kind == mdfence::Tracker::Line::Code || kind == mdfence::Tracker::Line::Closes) {
            last = quotes;
            between = -1;
            out << line;
            continue;
        }
        if (line.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty()) {
            between = between < 0 ? quotes : qMin(between, quotes);
            out << line;
            continue;
        }
        const qsizetype spaces = line.indexOf(notSpaceRe);
        const bool code = spaces > 3 && !mdfence::insideList(lines, i);
        if (between >= 0 && between < qMin(last, quotes) && !code) {
            qsizetype bar = -1;  // la `>` de la cita que empieza
            for (int n = 0; n <= between; ++n)
                bar = line.indexOf(QLatin1Char('>'), bar + 1);
            const QString prefix = line.left(bar);
            out << prefix + mdsentinel::kBlockSeparator
                << (prefix.trimmed().isEmpty() ? QString() : prefix);
        }
        const QRegularExpressionMatch item = itemRe.match(line);
        const int level = code ? 0
                          : item.hasMatch() ? quotesIn(line.mid(item.capturedLength()))
                                            : quotes;
        const bool lazy = between < 0 && level < last && !item.hasMatch()
                          && !startRe.match(line.mid(mdfence::quotePrefixLen(line))).hasMatch();
        if (!lazy)
            last = level;
        between = -1;
        out << line;
    }
    return out.join(QLatin1Char('\n'));
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    QStringList path;  // las citas abiertas
    for (QTextBlock b = doc->begin(); b.isValid();) {
        const int level = levelOf(b.blockFormat());
        if (b.text() != QString(mdsentinel::kBlockSeparator)) {
            path.resize(qMin(path.size(), qsizetype(level)));
            if (!path.isEmpty())
                setPath(b, path);
            b = b.next();
            continue;
        }
        path.resize(qMin(path.size(), qsizetype(level)));
        const QString before = nextId();
        for (QTextBlock p = b.previous(); p.isValid() && levelOf(p.blockFormat()) > level;
             p = p.previous()) {
            QStringList own = pathOf(p.blockFormat());
            if (own.size() > level && own.at(level) != QLatin1String("0"))
                break;
            setId(own, level, before);
            setPath(p, own);
        }
        setId(path, level, nextId());
        const int number = b.blockNumber();
        const int count = doc->blockCount();
        removeBlock(doc, b);
        b = doc->findBlockByNumber(doc->blockCount() < count ? number : number + 1);
    }
}

void insertSeparators(QTextDocument *clone)
{
    if (!clone)
        return;
    // De atrás adelante, para que lo insertado no mueva lo que falta por mirar.
    for (QTextBlock b = clone->lastBlock(); b.isValid(); b = b.previous()) {
        const QTextBlock previous = b.previous();
        if (!previous.isValid())
            break;
        // Entre dos tablas hay un párrafo vacío, que no es de ninguna de las citas.
        const bool gap = inTable(b) && previous.text().isEmpty() && !inTable(previous)
                         && previous.previous().isValid() && inTable(previous.previous());
        const int level = splitLevel((gap ? previous.previous() : previous).blockFormat(),
                                     b.blockFormat());
        if (level < 0)
            continue;
        QTextBlockFormat format;
        if (level > 0)
            format.setProperty(QTextFormat::BlockQuoteLevel, level);
        if (!inTable(b))
            format.setIndent(previous.textList()
                                 ? b.blockFormat().indent()
                                 : qMin(b.blockFormat().indent(), previous.blockFormat().indent()));
        QTextCursor c(clone);
        if (inTable(previous)) {
            // Al final de una celda se quedaría dentro de la tabla.
            const QTextBlockFormat own = b.blockFormat();
            const QTextCharFormat chars = b.charFormat();
            c.setPosition(b.position());
            c.insertBlock(own, chars);
            c.movePosition(QTextCursor::PreviousBlock);
            c.setBlockFormat(format);
        } else {
            c.setPosition(previous.position() + previous.length() - 1);
            c.insertBlock(format, QTextCharFormat());
        }
        c.insertText(QString(level + 1, mdsentinel::kQuoteEnd), QTextCharFormat());
        b = c.block();
    }
}

QString removeSeparators(const QString &markdown)
{
    if (!markdown.contains(mdsentinel::kQuoteEnd))
        return markdown;
    // Tras una lista, Qt le deja a la marca y a las líneas en blanco el prefijo de esta. Se escribe
    // una sola, con las `>` que ha de llevar según el número de marcas.
    const auto blank = [](const QString &line) {
        return line.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty();
    };
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const int level = int(lines.at(i).count(mdsentinel::kQuoteEnd)) - 1;
        if (level < 0) {
            out << lines.at(i);
            continue;
        }
        while (!out.isEmpty() && blank(out.last()))
            out.removeLast();
        while (i + 1 < lines.size() && blank(lines.at(i + 1)))
            ++i;
        const QString next = i + 1 < lines.size() ? lines.at(i + 1) : QString();
        qsizetype bar = -1;
        for (int n = 0; n <= level; ++n)
            bar = next.indexOf(QLatin1Char('>'), bar + 1);
        const QString prefix = next.left(qMax(qsizetype(0), bar));
        out << (prefix.trimmed().isEmpty() ? QString() : prefix);
    }
    return out.join(QLatin1Char('\n'));
}

}  // namespace mdquote
