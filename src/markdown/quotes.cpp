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
#include "mathblocks.h"
#include "sentinels.h"
#include "tableedit.h"

namespace mdquote {

namespace {

int levelOf(const QTextBlockFormat &format)
{
    return format.intProperty(QTextFormat::BlockQuoteLevel);
}

// Lo que lleva delante lo que contiene al bloque: un elemento lo dice en su lista.
int indentOf(const QTextBlock &block)
{
    if (const QTextTable *table = QTextCursor(mdtable::isTableFiller(block) ? block.previous() : block).currentTable())
        return mdtable::listLevel(table);
    return block.textList() ? qMax(0, block.textList()->format().indent() - 1)
                            : block.blockFormat().indent();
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

void joinQuotes(const QTextBlock &before, const QTextBlock &after, int quotes)
{
    for (int level = splitLevel(before.blockFormat(), after.blockFormat()); level >= 0 && level < quotes;
         level = splitLevel(before.blockFormat(), after.blockFormat())) {
        const QString own = pathOf(after.blockFormat()).at(level);
        const QString id = pathOf(before.blockFormat()).at(level);
        for (QTextBlock b = after; b.isValid() && levelOf(b.blockFormat()) > level; b = b.next()) {
            QStringList path = pathOf(b.blockFormat());
            if (path.value(level) != own)
                break;
            setId(path, level, id);
            setPath(b, path);
        }
    }
}

QString protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1Char('>')))
        return markdown;
    static const QRegularExpression itemRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}+)+(?=>)"));
    // Lo que no puede seguir un párrafo de la cita de la línea de antes.
    static const QRegularExpression startRe(
        QStringLiteral("^ {0,3}(?:#{1,6}[ \\t]|[-*+][ \\t]|1[.)][ \\t]|```|~~~|(?:[-*_][ \\t]*){3,}$)"));
    const auto quotesIn = [](const QString &line) {
        return int(QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>')));
    };
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(lines, nullptr, &places);
    const QList<bool> formulas = mdmath::formulaLines(markdown, lines);
    int last = 0;     // nivel de cita de la última línea con texto
    qsizetype kept = 0;  // hasta ahí, las de una cita sin nada que se queda
    int between = -1;  // el menor de las líneas en blanco que van detrás; -1 si no hay
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = places.at(i).kind;
        const bool code = indented.at(i);
        const int quotes = code ? places.at(i).quotes : quotesIn(line);
        if (formulas.at(i)) {
            between = -1;
            out << line;
            continue;
        }
        if (kind == mdfence::Tracker::Line::Code || kind == mdfence::Tracker::Line::Closes) {
            last = quotes;
            between = -1;
            out << line;
            continue;
        }
        if (line.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty()) {
            between = between < 0 ? quotes : qMin(between, quotes);
            // De una cita que empieza por un `>` a secas dentro de un elemento, Qt hace otro elemento. Y una sin
            // nada más no se ve: en una lista sobra.
            if (places.at(i).opensQuote && last < quotes && i >= kept) {
                qsizetype next = i + 1;
                while (next < lines.size() && quotesIn(lines.at(next)) >= quotes
                       && lines.at(next).mid(mdfence::quotePrefixLen(lines.at(next))).trimmed().isEmpty())
                    ++next;
                const bool empty = next == lines.size() || quotesIn(lines.at(next)) < quotes;
                const bool bullet = i > 0 && places.at(i - 1).inner > places.at(i - 1).content
                                    && mdfence::isBareBullet(lines.at(i - 1));
                // Debajo de una viñeta sin nada, una línea en blanco acabaría su elemento: se quita.
                const qsizetype from = mdfence::quotePrefixLen(line, last);
                const qsizetype column = mdfence::columnsOf(line, from, line.indexOf(QLatin1Char('>'), from));
                const bool within = bullet && places.at(i - 1).quotes == last && column >= places.at(i - 1).inner;
                const bool goesOn = next < lines.size() && places.at(next).quotes == last
                                    && places.at(next).content >= places.at(qMax(i, qsizetype(1)) - 1).inner;
                // Si acaba un elemento de dentro, sin ella lo que sigue pasaría a ser suyo.
                qsizetype above = i - 1;
                while (above > 0 && (places.at(above).goesOn || lines.at(above).trimmed().isEmpty()))
                    --above;
                const bool ends = above >= 0 && places.at(above).quotes == last && column < places.at(above).inner;
                if (empty && (places.at(i).depth == 0 || ends || (bullet && !(within && goesOn)))) {
                    kept = next;
                } else {
                    if (!within)
                        out << mdfence::blankLine(line.left(from));
                    // Lo demás de la cita, en la columna en la que empieza: más adentro sería de ese elemento.
                    for (qsizetype n = next; ends && n < lines.size() && places.at(n).quotes >= quotes; ++n) {
                        const qsizetype bar = lines.at(n).indexOf(QLatin1Char('>'), mdfence::quotePrefixLen(lines.at(n), last));
                        if (bar >= 0 && !lines.at(n).contains(QLatin1Char('\t')))
                            lines[n] = lines.at(n).left(mdfence::quotePrefixLen(lines.at(n), last))
                                       + QString(column, QLatin1Char(' ')) + lines.at(n).mid(bar);
                    }
                    i = next - 1;
                    continue;
                }
            }
            out << line;
            continue;
        }
        if (between >= 0 && between < qMin(last, quotes)) {
            qsizetype bar = -1;  // la `>` de la cita que empieza
            for (int n = 0; n <= between; ++n)
                bar = line.indexOf(QLatin1Char('>'), bar + 1);
            const QString prefix = line.left(bar);
            out << prefix + mdsentinel::kBlockSeparator
                << (prefix.trimmed().isEmpty() ? QString() : prefix);
        }
        const QRegularExpressionMatch item = code ? QRegularExpressionMatch() : itemRe.match(line);
        const int level = item.hasMatch() ? quotesIn(line.mid(item.capturedLength())) : quotes;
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
        if (!inTable(b) || indentOf(b) > 0)
            format.setIndent(previous.textList() ? indentOf(b) : qMin(indentOf(b), indentOf(previous)));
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
