/// \file
/// \brief Implementación de los separadores entre bloques.

#include "blockseparators.h"

#include <algorithm>

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>

#include "codeblock.h"
#include "fencescan.h"
#include "sentinels.h"

namespace mdseparator {

namespace {

// ¿Es código, vallado o sangrado? Solo el primero lleva la valla; el lenguaje, los dos.
bool isCode(const QTextBlockFormat &format)
{
    return format.hasProperty(QTextFormat::BlockCodeFence)
           || format.hasProperty(QTextFormat::BlockCodeLanguage);
}

bool isRule(const QTextBlockFormat &format)
{
    return format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
}

int quoteLevel(const QTextBlockFormat &format)
{
    return format.intProperty(QTextFormat::BlockQuoteLevel);
}

// ¿Hay que separar `block` del bloque de antes?
bool needsSeparator(const QTextBlock &block)
{
    const QTextBlock previous = block.previous();
    if (!previous.isValid())
        return false;
    const QTextBlockFormat before = previous.blockFormat();
    const QTextBlockFormat after = block.blockFormat();
    const QTextTable *table = QTextCursor(block).currentTable();
    const QTextTable *tableBefore = QTextCursor(previous).currentTable();
    if (table || tableBefore)
        return table != tableBefore && table
               && (isCode(before) || quoteLevel(before) > 0 || previous.textList());
    if (isCode(before) && isCode(after))
        return mdcodeblock::startsNextFence(block)
               || before.hasProperty(QTextFormat::BlockCodeFence)
                      != after.hasProperty(QTextFormat::BlockCodeFence)
               || quoteLevel(before) != quoteLevel(after);
    if (isCode(after))
        return previous.textList() || isRule(before) || quoteLevel(before) != quoteLevel(after);
    if (isCode(before))
        return quoteLevel(before) > 0 || quoteLevel(after) > 0;
    return quoteLevel(before) != quoteLevel(after)
           && (previous.textList() || block.textList());
}

QString withFiller(const QString &item)
{
    return item + (item.back().isSpace() ? QString() : QStringLiteral(" "))
           + mdsentinel::kItemFiller;
}

// ¿Es la línea `i`, que solo lleva la viñeta, un elemento vacío? Detrás no puede seguir su texto,
// y delante no puede haber un párrafo: sería parte de él, o su subrayado.
bool isEmptyItem(const QStringList &lines, qsizetype i)
{
    static const QRegularExpression markerRe(
        QStringLiteral("^[ \\t>]*(?:(?:[-*+]|\\d{1,9}[.)])(?:[ \\t]+|$))+"));
    static const QRegularExpression startRe(QStringLiteral("[^ \\t>]"));
    const auto blank = [&lines](qsizetype k) {
        return k < 0 || k >= lines.size() || lines.at(k).indexOf(startRe) < 0;
    };
    if (!blank(i + 1) && !markerRe.match(lines.at(i + 1)).hasMatch())
        return false;
    if (blank(i - 1))
        return true;
    const QString &before = lines.at(i - 1);
    const QRegularExpressionMatch m = markerRe.match(before);
    const qsizetype column = m.hasMatch() ? m.capturedLength() : before.indexOf(startRe);
    return lines.at(i).indexOf(startRe) < column;
}

}  // namespace

void insert(QTextDocument *clone)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next())
        if (b.textList() && b.text().isEmpty() && b.next().isValid() && !b.next().textList()
            && isCode(b.next().blockFormat()) && b.next().blockFormat().indent() > 0)
            QTextCursor(b).insertText(QString(mdsentinel::kItemFiller), QTextCharFormat());
    const QTextBlock last = clone->lastBlock();
    if (isRule(last.blockFormat()) || isCode(last.blockFormat())) {
        QTextCursor c(clone);
        c.movePosition(QTextCursor::End);
        c.insertBlock(QTextBlockFormat(), QTextCharFormat());
        c.insertText(QString(mdsentinel::kBlockSeparator), QTextCharFormat());
    }
    // De atrás adelante, para que lo insertado no mueva lo que falta por mirar.
    for (QTextBlock b = clone->lastBlock(); b.isValid(); b = b.previous()) {
        if (!needsSeparator(b))
            continue;
        const QTextBlock previous = b.previous();
        // Entre dos bloques de la misma cita o del mismo elemento de lista, el relleno va
        // también dentro: si no, los partiría en dos.
        QTextBlockFormat format;
        if (!QTextCursor(b).currentTable()) {
            format.setIndent(previous.textList()
                                 ? b.blockFormat().indent()
                                 : qMin(b.blockFormat().indent(), previous.blockFormat().indent()));
            const int quotes = qMin(b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel),
                                    previous.blockFormat().intProperty(QTextFormat::BlockQuoteLevel));
            if (quotes > 0)
                format.setProperty(QTextFormat::BlockQuoteLevel, quotes);
        }
        QTextCursor c(previous);
        c.movePosition(QTextCursor::EndOfBlock);
        c.insertBlock(format, QTextCharFormat());
        c.insertText(QString(mdsentinel::kBlockSeparator), QTextCharFormat());
        b = c.block();
    }
}

void restoreFirstItem(const QTextDocument *original, QTextDocument *clone)
{
    if (!original || !clone)
        return;
    const QTextList *list = original->begin().textList();
    const bool lostCode = isCode(original->begin().blockFormat())
                          && !isCode(clone->begin().blockFormat());
    if ((!list || clone->begin().textList()) && !lostCode)
        return;
    QTextBlockFormat format = original->begin().blockFormat();
    format.setObjectIndex(-1);  // la lista de aquí no es la de allí
    QTextCursor(clone->begin()).setBlockFormat(format);
    if (!list)
        return;
    QTextBlock twin = clone->begin().next();
    for (QTextBlock b = original->begin().next(); b.isValid() && twin.isValid();
         b = b.next(), twin = twin.next()) {
        if (b.textList() == list && twin.textList()) {
            twin.textList()->add(clone->begin());
            return;
        }
    }
    QTextCursor(clone->begin()).createList(list->format());
}

QString remove(const QString &markdown)
{
    // La línea del relleno y la línea en blanco de detrás, con el prefijo de cita que lleven.
    static const QRegularExpression re(QStringLiteral("^[ \\t>]*[\\x{FDE6}][ \\t]*\\n(?:[ \\t>]*\\n)?"),
                                       QRegularExpression::MultilineOption);
    QString out = markdown;
    if (out.contains(mdsentinel::kBlockSeparator)) {
        out.remove(re);
        out.remove(mdsentinel::kBlockSeparator);
    }
    if (out.contains(mdsentinel::kItemFiller)) {
        // El código, de vuelta a la línea de su viñeta: tras una vacía, no sería del elemento.
        static const QRegularExpression itemRe(
            QStringLiteral("[\\x{FDE7}][ \\t]*\\n(?:[ \\t>]*\\n)*[ \\t>]*(?=```|~~~)"));
        out.remove(itemRe);
        out.remove(mdsentinel::kItemFiller);
    }
    return out;
}

void removeStrayCellBlocks(QTextDocument *doc)
{
    if (!doc)
        return;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextTable *table = QTextCursor(b).currentTable();
        if (!table || b.position() != table->firstPosition())
            continue;
        // Una celda de Markdown es una sola línea: si la primera tiene dos, sobra la vacía.
        const QTextTableCell cell = table->cellAt(0, 0);
        while (b.text().isEmpty() && b.next().isValid()
               && b.next().position() <= cell.lastPosition()) {
            const QTextBlockFormat format = b.next().blockFormat();
            QTextCursor c(b);
            c.deleteChar();
            b = doc->findBlock(table->firstPosition());
            QTextCursor(b).setBlockFormat(format);
        }
    }
}

// ¿Es `lines[index]`, que tiene forma de elemento, uno de verdad y no código sangrado?
static bool isItem(const QStringList &lines, qsizetype index)
{
    static const QRegularExpression markerRe(QStringLiteral("^(?:[-*+]|\\d{1,9}[.)])(?:[ \\t]|$)"));
    const auto bodyOf = [&](qsizetype i) {
        return QStringView{lines.at(i)}.mid(mdfence::quotePrefixLen(lines.at(i)));
    };
    const auto indentOf = [](QStringView body) {
        return std::find_if(body.begin(), body.end(), [](QChar c) { return !c.isSpace(); })
               - body.begin();
    };
    qsizetype indent = indentOf(bodyOf(index));
    for (qsizetype i = index - 1; i >= 0 && indent > 3; --i) {
        const QStringView body = bodyOf(i);
        if (body.trimmed().isEmpty())
            continue;
        const qsizetype outer = indentOf(body);
        if (outer >= indent)
            continue;
        if (markerRe.matchView(body.trimmed()).hasMatch())
            return true;
        if (outer <= 3)
            return false;
        indent = outer;
    }
    return indent <= 3;
}

QString protectItemCode(const QString &markdown)
{
    // 1: citas y viñetas · 2: la valla, si va en la misma línea
    static const QRegularExpression itemRe(QStringLiteral(
        "^([ \\t]*(?:>[ \\t]?)*(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])(?:[ \\t]{1,4}|$))+)((?:```|~~~).*)?$"));
    // 1: citas y viñeta · 2: el código sangrado de detrás
    static const QRegularExpression indentedRe(QStringLiteral(
        "^([ \\t]*(?:>[ \\t]?)*(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4})*(?:[-*+]|\\d{1,9}[.)]) )( {4,}\\S.*)$"));
    static const QRegularExpression ruleRe(
        QStringLiteral("^[ \\t>]*(?:(?:-[ \\t]*){3,}|(?:\\*[ \\t]*){3,})$"));
    static const QRegularExpression markerRe(QStringLiteral("[^ \\t>]"));
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    const QList<bool> codeLines = mdfence::indentedCode(lines);
    mdfence::Tracker tracker;
    bool changed = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = tracker.feed(line, codeLines.at(i));
        const QRegularExpressionMatch code = indentedRe.match(line);
        const bool indented = kind == mdfence::Tracker::Line::Text && code.hasMatch()
                              && !ruleRe.match(line).hasMatch() && isItem(lines, i);
        const QRegularExpressionMatch m = indented ? code : itemRe.match(line);
        const bool sameLine =
            indented || (kind == mdfence::Tracker::Line::Opens && m.hasCaptured(2));
        // El elemento vacío con el código en la línea de debajo es lo mismo.
        const bool nextLine = kind == mdfence::Tracker::Line::Text && m.hasMatch()
                              && i + 1 < lines.size() && !ruleRe.match(line).hasMatch()
                              && mdfence::opensFence(mdfence::fenceOf(
                                     lines.at(i + 1).mid(mdfence::quotePrefixLen(lines.at(i + 1)))));
        if (!sameLine && !nextLine) {
            // Un elemento vacío Qt no lo lee, y convierte en elementos los párrafos de alrededor.
            const bool empty = kind == mdfence::Tracker::Line::Text && m.hasMatch()
                               && !ruleRe.match(line).hasMatch() && isEmptyItem(lines, i);
            out << (empty ? withFiller(m.captured(1)) : line);
            changed = changed || empty;
            continue;
        }
        const QString item = m.captured(1);
        QString inside = item;  // la misma anchura, sin las viñetas
        inside.replace(markerRe, QStringLiteral(" "));
        out << withFiller(item) << inside.trimmed();
        if (sameLine)
            out << inside + m.captured(2);
        changed = true;
    }
    return changed ? out.join(QLatin1Char('\n')) : markdown;
}

QString joinBlankLines(const QString &markdown)
{
    static const QRegularExpression markerRe(
        QStringLiteral("^( *(?:[-*+]|\\d{1,9}[.)]))( +|$)"));
    if (!markdown.contains(QLatin1String("\n\n\n")) && !markdown.contains(QLatin1Char('>')))
        return markdown;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    const QList<bool> codeLines = mdfence::indentedCode(lines);
    qsizetype index = -1;
    mdfence::Tracker tracker;
    QList<qsizetype> items;  // dónde empieza el contenido de cada elemento abierto
    int quotes = 0;
    qsizetype blanks = 0;  // cuántas en blanco van seguidas
    bool afterCode = false;
    for (const QString &line : lines) {
        ++index;
        const mdfence::Tracker::Line kind = tracker.feed(line, codeLines.at(index));
        const qsizetype prefix = mdfence::quotePrefixLen(line);
        const QStringView body = QStringView{line}.mid(prefix);
        if (kind == mdfence::Tracker::Line::Code || kind == mdfence::Tracker::Line::Closes) {
            out << line;
            blanks = 0;
            continue;
        }
        if (body.trimmed().isEmpty()) {
            out << line;
            ++blanks;
            continue;
        }
        const int level = int(line.left(prefix).count(QLatin1Char('>')));
        if (level != quotes)
            items.clear();
        quotes = level;
        const qsizetype indent =
            std::find_if(body.begin(), body.end(), [](QChar c) { return !c.isSpace(); })
            - body.begin();
        const bool inList = !items.isEmpty();
        while (!items.isEmpty() && indent < items.last())
            items.removeLast();
        const qsizetype content = items.isEmpty() ? 0 : items.last();
        const bool code = indent - content > 3;
        // Entre dos líneas de código sangrado, las líneas en blanco son suyas.
        // Delante de otro elemento sobran igual: a veces las pone el escritor de Qt.
        const bool sibling = inList && !code && markerRe.matchView(body).hasMatch();
        if (sibling || (!items.isEmpty() && !(code && afterCode)))
            for (; blanks > 1; --blanks)
                out.removeLast();
        afterCode = code;
        blanks = 0;
        const QRegularExpressionMatch m = markerRe.matchView(body);
        if (!code && m.hasMatch()) {
            const qsizetype gap = m.capturedLength(2);
            items << m.capturedLength(1) + (gap < 1 || gap > 4 ? 1 : gap);
        }
        out << line;
    }
    return out.size() == lines.size() ? markdown : out.join(QLatin1Char('\n'));
}

void clearItemFillers(QTextDocument *doc)
{
    if (!doc)
        return;
    const QString mark(mdsentinel::kItemFiller);
    for (QTextCursor c = doc->find(mark); !c.isNull(); c = doc->find(mark, c))
        c.removeSelectedText();
}

}  // namespace mdseparator
