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
#include "listprefix.h"
#include "mathblocks.h"
#include "quotes.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "tableedit.h"
#include "tablescan.h"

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

// Lo que lleva delante lo que contiene al bloque: un elemento lo dice en su lista.
int indentOf(const QTextBlock &block)
{
    if (const QTextTable *table = QTextCursor(mdtable::isTableFiller(block) ? block.previous() : block).currentTable())
        return mdtable::listLevel(table);
    return block.textList() ? qMax(0, block.textList()->format().indent() - 1)
                            : block.blockFormat().indent();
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

// La línea desde `from`, sin las primeras `columns` columnas de sus blancos.
QString unindented(const QString &line, int from, qsizetype columns)
{
    qsizetype at = from;
    while (at < line.size() && line.at(at).isSpace() && mdfence::columnsOf(line, from, at + 1) <= columns)
        ++at;
    return line.mid(at);
}

QString withFiller(const QString &item)
{
    return item + (item.back().isSpace() ? QString() : QStringLiteral(" "))
           + mdsentinel::kItemFiller;
}

// Una viñeta sin nada detrás: su texto empieza una columna después, lleve los blancos que lleve.
QString trimmedEnd(QString item)
{
    while (!item.isEmpty() && item.back().isSpace())
        item.chop(1);
    return item;
}

qsizetype quotesOf(const QString &line)
{
    return QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>'));
}

// En qué columna de la cita de fuera está la `>` número `n`, contando también las que van tras una
// viñeta; -1 si no la hay.
qsizetype quoteColumn(const QString &line, int n)
{
    const QString lead = mdfence::withoutMarkers(line);
    const QStringView quotes = QStringView{lead}.left(mdfence::quotePrefixLen(lead, n));
    return quotes.count(QLatin1Char('>')) == n
               ? mdfence::columnsOf(line, mdfence::quotePrefixLen(lead, n - 1), quotes.lastIndexOf(QLatin1Char('>')))
               : -1;
}

QString withoutQuotes(const QString &line)
{
    return line.mid(mdfence::quotePrefixLen(line)).trimmed();
}

// ¿Empieza la línea por una viñeta?
bool isMarker(const QString &line)
{
    return mdfence::markerLen(withoutQuotes(line), 0) > 0;
}

// ¿No hay nada detrás de la línea `i`, o empieza un elemento u otra cosa que no seguiría a su texto?
bool endsItem(const QStringList &lines, qsizetype i)
{
    static const QRegularExpression startRe(QStringLiteral(
        "^(?:#{1,6}(?:[ \\t]|$)|>|```|~~~|(?:-[ \\t]*){3,}$|(?:\\*[ \\t]*){3,}$|(?:_[ \\t]*){3,}$)"));
    if (i + 1 >= lines.size())
        return true;
    const QString &next = lines.at(i + 1);
    const QString text = next.mid(mdfence::quotePrefixLen(next)).trimmed();
    return text.isEmpty() || isMarker(next) || startRe.match(text).hasMatch();
}

// Un elemento que empieza por otra lista (`- - a`), Qt lo une al anterior o le da su formato. Se deja
// vacío, y la lista de dentro en su propia línea.
QStringList splitNestedItems(const QStringList &lines)
{
    QStringList out;
    out.reserve(lines.size());
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const mdfence::Tracker::Line kind = places.at(i).kind;
        qsizetype at = mdfence::quotePrefixLen(line);
        while (at < line.size() && line.at(at).isSpace())
            ++at;
        const bool items = !code.at(i) && !places.at(i).deep
                           && (kind == mdfence::Tracker::Line::Text || kind == mdfence::Tracker::Line::Opens)
                           && !(places.at(i).afterText && !mdfence::interruptsText(line, at));
        while (const qsizetype length = items ? mdfence::markerLen(line, at) : 0) {
            at += length;
            if (mdfence::markerLen(line, at) == 0)
                break;
            const QString inside = mdfence::withoutMarkers(line.left(at));
            out << withFiller(line.left(at)) << mdfence::blankLine(inside);
            line = inside + line.mid(at);
        }
        out << line;
    }
    return out;
}

// ¿Empieza en `at`, quizá dentro de una cita, una tabla cuya separadora es `next`?
bool startsTable(const QString &line, qsizetype at, const QString &next)
{
    const QString body = line.mid(at);
    const QString below = next.mid(mdfence::quotePrefixLen(next));
    if (mdfence::withoutMarkers(next.left(at)) != next.left(at))
        return false;  // ha de ir en el mismo elemento
    return quotesOf(next) == quotesOf(line.left(at)) + quotesOf(body)
           && mdtablescan::startsTable(QStringView{body}.mid(mdfence::quotePrefixLen(body)), below);
}

// Con una viñeta pegada a la `>` de su cita en la columna `at`, la línea con un espacio entre las dos.
// Significa lo mismo, y lo que se ponga debajo con su sangría queda en el elemento.
QString withSpacedMarker(const QString &line, qsizetype at)
{
    if (at == 0 || line.at(at - 1) != QLatin1Char('>') || mdfence::markerLen(line, at) == 0)
        return line;
    // Con ese espacio, los tabuladores de entre las viñetas medirían otra cosa.
    QString out = line.left(at) + QLatin1Char(' ');
    for (qsizetype i = at;;) {
        const qsizetype start = i;
        while (i < line.size() && line.at(i).isSpace())
            ++i;
        out += QString(mdfence::columnsOf(line, start, i), QLatin1Char(' '));
        const qsizetype length = mdfence::markerLen(line, i);
        if (length == 0)
            return out + line.mid(i);
        const qsizetype end = i + QStringView{line}.mid(i, length).trimmed().size();
        out += QStringView{line}.mid(i, end - i);
        i = end;
    }
}

// ¿Hay alguna cita, alguna tabla o código sangrado en la línea de una viñeta, o una viñeta pegada a su cita?
bool hasNestedBlock(const QString &markdown)
{
    static const QRegularExpression re(QStringLiteral("^[ \\t>]*(?:(?:[-*+]|\\d{1,9}[.)])[ \\t]+)+(?:>|(?<=[ \\t]{5})\\S|[^\\n]*\\|)"
                                                      "|^[ \\t>]*(?:(?:[-*+]|\\d{1,9}[.)])[ \\t]++)*(?:[-*+]|\\d{1,9}[.)]) *\\t[ \\t]*\\S"
                                                      "|^[ \\t>]*(?:(?:[-*+]|\\d{1,9}[.)])[ \\t]*)+\\n[ \\t>]*(?:[ \\t]{5}\\S|>|\\n)"
                                                      "|^[ \\t>]*>(?:[-*+]|\\d{1,9}[.)])(?:[ \\t]|$)"
                                                      "|^[ \\t>]*>[ \\t]*\\n(?:[ \\t>]*+\\n)*+[ \\t>]*(?:[ \\t]{4}|\\t)\\S"),
                                       QRegularExpression::MultilineOption);
    return re.match(markdown).hasMatch();
}

// De un bloque con una raya, Qt no escribe el texto. Se ve encima de ella, y ahí se deja.
void splitRules(QTextDocument *clone)
{
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (!isRule(b.blockFormat()) || b.text().isEmpty())
            continue;
        QTextBlockFormat text = b.blockFormat();
        text.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        QTextCursor c(b);
        if (!c.currentTable()) {
            QTextBlockFormat rule = b.blockFormat();
            rule.setObjectIndex(-1);
            rule.setHeadingLevel(0);
            rule.setMarker(QTextBlockFormat::MarkerType::NoMarker);
            if (b.textList())
                rule.setIndent(b.textList()->format().indent());
            c.movePosition(QTextCursor::EndOfBlock);
            c.insertBlock(rule, QTextCharFormat());
        }
        QTextCursor(b).setBlockFormat(text);
    }
}

// ¿Es un párrafo sin nada, o solo con espacios y tabuladores, de los que no se escriben?
bool isPlainEmpty(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    const QString text = block.text();
    const bool blank = std::all_of(text.cbegin(), text.cend(), [](QChar ch) {
        return ch == QLatin1Char(' ') || ch == QLatin1Char('\t');
    });
    if (!blank)
        return false;
    // Un espacio puede ser código, o el texto de un enlace.
    for (auto it = block.begin(); !it.atEnd(); ++it)
        if (it.fragment().charFormat().isAnchor() || it.fragment().charFormat().fontFixedPitch())
            return false;
    return !block.textList() && format.headingLevel() < 1 && !isCode(format)
           && !isRule(format) && !QTextCursor(block).currentTable();
}

// Cuántos rellenos lleva un elemento vacío para que lo de debajo acabe en su misma línea.
int fillersFor(const QTextBlock &item)
{
    const QTextBlock next = item.next();
    if (!item.textList() || !item.text().isEmpty() || isRule(item.blockFormat()) || !next.isValid()
        || item.blockFormat().headingLevel() > 0  // tras las almohadillas sería el título
        || item.blockFormat().marker() != QTextBlockFormat::MarkerType::NoMarker)
        return 0;
    if (const QTextTable *table = QTextCursor(next).currentTable()) {
        if (mdtable::listLevel(table) < item.textList()->format().indent())
            return 0;
        // En una cita de dentro, lo que empieza el elemento es la cita.
        if (table->format().intProperty(mdlistprefix::TableQuotesProperty) > quoteLevel(item.blockFormat()))
            return 1;
        return 2;
    }
    if (quoteLevel(next.blockFormat()) < quoteLevel(item.blockFormat()))
        return 0;  // fuera de la cita: no es del elemento, por más sangría que tenga
    if (isPlainEmpty(next))
        return 0;
    const bool quote = quoteLevel(next.blockFormat()) > quoteLevel(item.blockFormat());
    return (quote || !next.textList())
           && indentOf(next) >= item.textList()->format().indent();
}

// Con los blancos de detrás de la viñeta en espacios, si son tantos que lo que sigue es código.
QString withSpaces(const QString &line)
{
    static const QRegularExpression re(QStringLiteral(
        "^(?:(?:[ \\t]*>)+[ \\t]?|[ \\t]*)(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}+)*?[ \\t]*(?:[-*+]|\\d{1,9}[.)])([ \\t]*\\t[ \\t]*)(?=\\S)"));
    const QRegularExpressionMatch m = re.match(line);
    if (!m.hasMatch())
        return line;
    qsizetype column = 0;
    qsizetype marker = 0;  // dónde acaba la viñeta
    for (qsizetype i = 0; i < m.capturedEnd(1); ++i) {
        if (i == m.capturedStart(1))
            marker = column;
        column += line.at(i) == QLatin1Char('\t') ? 4 - column % 4 : 1;
    }
    if (column - marker < 5)
        return line;
    return line.left(m.capturedStart(1)) + QString(column - marker, QLatin1Char(' '))
           + line.mid(m.capturedEnd(1));
}

// Una pasada de `splitItemBlocks`. Con `quotesOnly` solo separa las citas de sus viñetas: hasta entonces no
// se sabe qué hay dentro de ellas.
QString splitOnce(const QString &markdown, bool quotesOnly)
{
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    QList<bool> starts;  // ahí sí puede haber una viñeta delante
    const QList<bool> html = mdhtml::blockLines(markdown, &starts);
    const QList<bool> formulas = mdmath::formulaLines(markdown, lines);
    QStringList out;
    out.reserve(lines.size());
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const mdfence::Tracker::Line kind = places.at(i).kind;
        const auto firstSign = [&line] {
            qsizetype at = mdfence::quotePrefixLen(line);
            while (at < line.size() && line.at(at).isSpace())
                ++at;
            return at;
        };
        qsizetype at = firstSign();
        int opened = 0;  // cuántas viñetas lleva
        qsizetype skipped = 0;  // líneas de debajo que sobran
        const bool items = !code.at(i) && (!html.at(i) || starts.at(i)) && !formulas.at(i)
                           && !places.at(i).deep
                           && (kind == mdfence::Tracker::Line::Text || kind == mdfence::Tracker::Line::Opens)
                           && !(places.at(i).afterText && !mdfence::interruptsText(line, at));
        if (items) {
            line = withSpaces(withSpacedMarker(line, at));
            at = firstSign();
        }
        while (const qsizetype length = items ? mdfence::markerLen(line, at) : 0) {
            at += length;
            ++opened;
            if (quotesOnly && (at == line.size() || line.at(at) == QLatin1Char(' ')))
                break;
            if (at == line.size() && i + 2 < lines.size() && lines.at(i + 1).size() > at
                && mdfence::withoutMarkers(line) == lines.at(i + 1).left(at)
                && startsTable(lines.at(i + 1), at, lines.at(i + 2))) {
                // La viñeta sola, con la tabla en la línea de debajo.
                out << withFiller(line) + mdsentinel::kItemFiller;
                line = mdfence::blankLine(mdfence::withoutMarkers(line));
                break;
            }
            // Una cita que empieza por líneas en blanco Qt la lee mal: sobran.
            qsizetype below = i + 1;
            while (below + 1 < lines.size() && places.at(below).opensQuote && places.at(below + 1).opensQuote
                   && withoutQuotes(lines.at(below)).isEmpty())
                ++below;
            // El código sangrado que empieza una cita va con ella.
            const bool quotedCode = code.at(qMin(below, lines.size() - 1)) && below > i + 1;
            if (at == line.size() && below < lines.size() && !withoutQuotes(lines.at(below)).isEmpty()
                && (code.at(below) && !quotedCode ? below == i + 1 && places.at(below).content == places.at(i).inner
                                   : places.at(below).opensQuote
                                         && places.at(below).quotes >= places.at(i).quotes
                                         && places.at(below).depth >= places.at(i).depth + opened
                                         && quotesOf(line) == places.at(i).quotes)) {
                skipped = below - i - 1;
                // El código sangrado o la cita de la línea de debajo es lo primero del elemento.
                line = trimmedEnd(line);
                out << withFiller(line);
                line = mdfence::blankLine(mdfence::withoutMarkers(line));
                break;
            }
            if (at < line.size() && line.at(at) == QLatin1Char(' ')) {
                // El elemento empieza por código sangrado, que así es código también para lo que sigue.
                const QString inside = mdfence::withoutMarkers(line.left(at));
                out << withFiller(line.left(at)) << mdfence::blankLine(inside);
                line = inside + line.mid(at);
                break;
            }
            const bool quote = at < line.size() && line.at(at) == QLatin1Char('>');
            const bool table = !quotesOnly && startsTable(line, at, i + 1 < lines.size() ? lines.at(i + 1) : QString());
            if (!quote && !table)
                continue;
            const QString inside = mdfence::withoutMarkers(line.left(at));
            // Con dos rellenos, lo de dentro es una tabla: lo anota `clearItemFillers`.
            out << withFiller(line.left(at)) + (table ? QString(mdsentinel::kItemFiller) : QString())
                << mdfence::blankLine(inside);
            line = inside + line.mid(at);
            at = firstSign();
            if (at - mdfence::quotePrefixLen(line) > 3)  // código sangrado: una viñeta ahí no lo es
                break;
            line = withSpacedMarker(line, at);
            at = firstSign();
        }
        out << line;
        if (skipped > 0) {
            i += skipped;
            continue;
        }
        // Una viñeta sin nada y con una línea en blanco debajo ya ha acabado. Si lo que sigue es código
        // sangrado, para Qt sería un párrafo suyo: va con valla, que fuera de la lista no lo confunde.
        // Y dos códigos sangrados con una cita vacía en medio, para Qt serían uno solo.
        qsizetype above = i - 1;
        while (!quotesOnly && above > 0 && places.at(i).opensQuote && withoutQuotes(lines.at(i)).isEmpty()
               && lines.at(above).trimmed().isEmpty())
            --above;
        const bool divides = above >= 0 && places.at(i).opensQuote && withoutQuotes(lines.at(i)).isEmpty() && code.at(above);
        if (quotesOnly || !(divides || (items && at == lines.at(i).size())))
            continue;
        qsizetype next = i + 1;
        while (next < lines.size() && withoutQuotes(lines.at(next)).isEmpty())
            ++next;
        if (next >= lines.size() || !code.at(next)
            || (divides ? places.at(next).quotes != places.at(above).quotes
                        : next == i + 1 || places.at(next).content >= places.at(i).inner
                              || places.at(next).quotes != places.at(i).quotes))
            continue;
        const mdfence::Place &place = places.at(next);
        const QString prefix = lines.at(next).left(mdfence::quotePrefixLen(lines.at(next), place.quotes))
                               + QString(place.content, QLatin1Char(' '));
        QStringList body;
        qsizetype length = 0;  // sin las líneas en blanco del final
        for (; next < lines.size(); ++next) {
            const bool own = code.at(next) && places.at(next).quotes == place.quotes;
            if (!own && (code.at(next) || !withoutQuotes(lines.at(next)).isEmpty()))
                break;
            body << unindented(lines.at(next), mdfence::quotePrefixLen(lines.at(next), place.quotes), place.content + 4);
            length = own ? body.size() : length;
        }
        int longest = 2;
        for (qsizetype n = 0; n < length; ++n)
            if (const mdfence::Fence fence = mdfence::fenceOf(body.at(n)); fence.ok)
                longest = qMax(longest, fence.len);
        const QString fence(longest + 1, QLatin1Char('`'));
        out << mdfence::blankLine(prefix) << prefix + fence;
        for (qsizetype n = 0; n < length; ++n)
            out << prefix + body.at(n);
        out << prefix + fence;
        const qsizetype end = next - body.size() + length;
        i = end - 1;
    }
    return out.join(QLatin1Char('\n'));
}

}  // namespace

QString splitItemBlocks(const QString &markdown)
{
    if (!hasNestedBlock(markdown))
        return markdown;
    static const QRegularExpression quoteRe(QStringLiteral("^[ \\t>]*(?:(?:[-*+]|\\d{1,9}[.)])[ \\t]+)+>"),
                                            QRegularExpression::MultilineOption);
    return splitOnce(quoteRe.match(markdown).hasMatch() ? splitOnce(markdown, true) : markdown, false);
}

QString joinItems(const QString &markdown)
{
    if (!markdown.contains(mdsentinel::kItemFiller))
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const qsizetype mark = line.indexOf(mdsentinel::kItemFiller);
        const bool table = line.count(mdsentinel::kItemFiller) > 1;
        line.remove(mdsentinel::kItemFiller);
        const int quotes = mark >= 0 ? quotesOf(mdfence::withoutMarkers(line)) : 0;  // también tras una viñeta
        qsizetype next = i + 1;
        while (mark >= 0 && next < lines.size() && withoutQuotes(lines.at(next)).isEmpty()
               && quotesOf(lines.at(next)) <= quotes)
            ++next;
        if (table && next < lines.size()
            && withoutQuotes(lines.at(next)).startsWith(QLatin1Char('|'))) {
            QString item = line.left(mark);
            for (; next < lines.size() && withoutQuotes(lines.at(next)).startsWith(QLatin1Char('|')); ++next) {
                out << item + lines.at(next).mid(lines.at(next).indexOf(QLatin1Char('|')));
                item = mdfence::withoutMarkers(item);
            }
            i = next - 1;
            continue;
        }
        // Lo que va delante de la cita de dentro ocupa lo mismo que su viñeta.
        if (mark >= 0 && next < lines.size() && lines.at(next).size() > mark
            && lines.at(next).at(mark) == QLatin1Char('>') && quotesOf(lines.at(next)) > quotes) {
            lines[next].replace(0, mark, line.left(mark));  // y puede empezar por otro elemento así
            i = next - 1;
            continue;
        }
        // Con una línea en blanco tras la viñeta, lo de debajo ya no sería del elemento: va en la misma.
        if (mark >= 0 && next > i + 1 && next < lines.size() && lines.at(next).size() > mark
            && !lines.at(next).at(mark).isSpace() && lines.at(next).left(mark) == mdfence::withoutMarkers(line.left(mark))
            && mdfence::markerLen(lines.at(next), mark) == 0
            && !mdfence::opensFence(mdfence::fenceOf(lines.at(next).mid(mark)))) {
            if (lines.at(next).mid(mark) == QLatin1String("- - -"))  // tras otra raya sería una sola regla
                lines[next].replace(mark, 5, QStringLiteral("___"));
            lines[next].replace(0, mark, line.left(mark));
            i = next - 1;
            continue;
        }
        out << line;
    }
    return out.join(QLatin1Char('\n'));
}

void insert(QTextDocument *clone)
{
    if (!clone)
        return;
    splitRules(clone);
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next())
        if (const int fillers = fillersFor(b))
            QTextCursor(b).insertText(QString(fillers, mdsentinel::kItemFiller), QTextCharFormat());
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
        const QTextTable *table = QTextCursor(b).currentTable();
        if (table && mdtable::listLevel(table) > 0) {
            const int quotes = qMin(table->format().intProperty(mdlistprefix::TableQuotesProperty),
                                    quoteLevel(previous.blockFormat()));
            if (quotes > 0)
                format.setProperty(QTextFormat::BlockQuoteLevel, quotes);
        } else if (!table) {
            format.setIndent(previous.textList() ? indentOf(b) : qMin(indentOf(b), indentOf(previous)));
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
    const bool lostRule = isRule(original->begin().blockFormat())
                          && original->begin().blockFormat() != clone->begin().blockFormat();
    const bool lostHeading = original->begin().blockFormat().headingLevel()
                             != clone->begin().blockFormat().headingLevel();
    if ((!list || clone->begin().textList()) && !lostCode && !lostRule && !lostHeading)
        return;
    QTextBlockFormat format = original->begin().blockFormat();
    format.setObjectIndex(-1);  // la lista de aquí no es la de allí
    QTextCursor(clone->begin()).setBlockFormat(format);
    if (!list || clone->begin().textList())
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

// Un párrafo vacío junto a una tabla que no se puede quitar no abre una cita que la tabla no tenga.
static void fitQuote(const QTextBlock &block)
{
    const QTextBlock beside = block.previous().isValid() ? block.previous() : block.next();
    const int level = mdtable::quoteLevel(QTextCursor(beside).currentTable());
    QTextBlockFormat format = block.blockFormat();
    if (format.intProperty(QTextFormat::BlockQuoteLevel) <= level)
        return;
    if (level > 0)
        format.setProperty(QTextFormat::BlockQuoteLevel, level);
    else
        format.clearProperty(QTextFormat::BlockQuoteLevel);
    format.clearProperty(mdquote::PathProperty);
    QTextCursor(block).setBlockFormat(format);
}

QTextBlock removeBlock(const QTextBlock &block)
{
    const QTextBlock next = block.next();
    const QTextBlock previous = block.previous();
    QTextCursor c(block);
    if (next.isValid() && !QTextCursor(next).currentTable()) {
        const QTextBlockFormat blockFormat = next.blockFormat();
        const QTextCharFormat charFormat = next.charFormat();
        c.setPosition(next.position(), QTextCursor::KeepAnchor);
        c.removeSelectedText();
        c.setBlockFormat(blockFormat);
        c.setBlockCharFormat(charFormat);
    } else if (previous.isValid() && !QTextCursor(previous).currentTable()) {
        // Si el de antes tampoco tiene texto, Qt se queda con el formato del que se quita.
        const QTextBlockFormat blockFormat = previous.blockFormat();
        const QTextCharFormat charFormat = previous.charFormat();
        c.setPosition(block.position() - 1);
        c.setPosition(block.position() + block.length() - 1, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        c.setBlockFormat(blockFormat);
        c.setBlockCharFormat(charFormat);
    } else {
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        fitQuote(c.block());
    }
    return c.block();
}

// Lo que está dentro de un elemento citado va en su misma cita, aunque haya en medio un párrafo vacío de
// fuera (que se quita) o viniera de otra cita. Con una línea en blanco entre los dos, la cita acabaría, y
// en la siguiente ese elemento no está: la sangría de lo de dentro lo convertiría en código. Detrás de un
// elemento sin texto también sobra: con una línea en blanco debajo, ese elemento ya habría acabado.
static void keepListsWhole(QTextDocument *clone)
{
    QList<QPair<int, int>> open;  // los elementos abiertos: su nivel y en cuántas citas está cada uno
    QList<QTextBlock> gap;        // los párrafos vacíos que hay justo antes
    QList<QTextBlock> removed;
    QTextBlock previous;
    const QTextTable *lastTable = nullptr;  // `quoteLevel` la recorre entera: una vez por tabla y no por celda
    int tableQuotes = 0;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (isPlainEmpty(b)) {
            if (!mdtable::isTableFiller(b))
                gap << b;
            continue;
        }
        const QTextTable *table = QTextCursor(b).currentTable();
        if (table && table != lastTable) {
            lastTable = table;
            tableQuotes = mdtable::quoteLevel(table);
        }
        const int quotes = table ? tableQuotes : quoteLevel(b.blockFormat());
        const int inside = indentOf(b);
        while (!open.isEmpty() && (open.last().first > inside || open.last().second > quotes))
            open.removeLast();
        if (!open.isEmpty()) {
            const bool afterEmptyItem = previous.textList() && previous.length() < 2
                                        && previous.blockFormat().headingLevel() < 1
                                        && !isCode(previous.blockFormat()) && !isRule(previous.blockFormat());
            for (const QTextBlock &empty : std::as_const(gap))
                if (afterEmptyItem || quoteLevel(empty.blockFormat()) < open.last().second)
                    removed << empty;
            mdquote::joinQuotes(previous, b, open.last().second);
        }
        gap.clear();
        previous = b;
        if (b.textList())
            open << qMakePair(inside + 1, quotes);
    }
    for (qsizetype i = removed.size() - 1; i >= 0; --i)
        removeBlock(removed.at(i));
}

void removeEmptyQuoted(QTextDocument *clone)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->lastBlock(); b.isValid(); b = b.previous()) {
        if (!isPlainEmpty(b) || quoteLevel(b.blockFormat()) == 0)
            continue;
        if (mdtable::isTableFiller(b))
            fitQuote(b);
        else
            b = removeBlock(b);
    }
    keepListsWhole(clone);
}

QString remove(const QString &markdown)
{
    // La línea del relleno y la línea en blanco de detrás, con el prefijo de cita que lleven.
    static const QRegularExpression re(QStringLiteral("^[ \\t>]*[\\x{FDE6}][ \\t]*\\n(?:[ \\t>]*\\n)?"),
                                       QRegularExpression::MultilineOption);
    QString out = markdown;
    // Tras una lista citada, Qt acaba el documento con una `>` más. Si la cita está dentro de un
    // elemento, esa sería otra, fuera de él.
    static const QRegularExpression lastRe(QStringLiteral("\\n( +>[^\\n]*\\n)[ >]*>[ >]*\\n?$"));
    out.replace(lastRe, QStringLiteral("\n\\1"));
    if (out.contains(mdsentinel::kBlockSeparator)) {
        out.remove(re);
        out.remove(mdsentinel::kBlockSeparator);
    }
    if (out.contains(mdsentinel::kItemFiller)) {
        // El código, de vuelta a la línea de su viñeta: tras una vacía, no sería del elemento.
        static const QRegularExpression itemRe(
            QStringLiteral("[\\x{FDE7}][ \\t]*\\n(?:[ \\t>]*\\n)*[ \\t>]*(?=```|~~~)"));
        for (QRegularExpressionMatch m = itemRe.match(out); m.hasMatch();) {
            // El de una cita de dentro lo junta al final `joinItems`.
            const qsizetype start = out.lastIndexOf(QLatin1Char('\n'), m.capturedStart()) + 1;
            const QString inside = m.captured().section(QLatin1Char('\n'), -1);
            const bool quoted = inside.count(QLatin1Char('>')) > quotesOf(out.mid(start, m.capturedStart() - start));
            if (!quoted)
                out.remove(m.capturedStart(), m.capturedLength());
            m = itemRe.match(out, quoted ? m.capturedEnd() : m.capturedStart());
        }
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

QString protectItemCode(const QString &markdown)
{
    // La cita de dentro de un elemento va sangrada: `>   > - a`.
    // 1: citas y viñetas · 2: la valla, si va en la misma línea
    static const QRegularExpression itemRe(QStringLiteral(
        "^((?:(?:[ \\t]*>)+[ \\t]?|[ \\t]*)(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])(?:[ \\t]*$|[ \\t]{1,4}+))+)((?:```|~~~).*)?$"));
    static const QRegularExpression ruleRe(
        QStringLiteral("^[ \\t>]*(?:(?:-[ \\t]*){3,}|(?:\\*[ \\t]*){3,})$"));
    // 1: citas, viñeta y casilla de una tarea sin texto · 2: lo de delante de la viñeta
    static const QRegularExpression taskRe(QStringLiteral(
        "^(((?:(?:[ \\t]*>)+[ \\t]?|[ \\t]*)[ \\t]*)(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}\\[[ xX]\\])[ \\t]*$"));
    const QStringList source = markdown.split(QLatin1Char('\n'));
    const QStringList lines = splitNestedItems(source);
    QStringList out;
    out.reserve(lines.size());
    QList<mdfence::Place> places;
    const QList<bool> codeLines = mdfence::indentedCode(lines, nullptr, &places);
    bool changed = lines.size() != source.size();
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const mdfence::Tracker::Line kind = places.at(i).kind;
        const QString &line = lines.at(i);
        const QRegularExpressionMatch m = places.at(i).deep ? QRegularExpressionMatch() : itemRe.match(line);
        const bool sameLine = kind == mdfence::Tracker::Line::Opens && m.hasCaptured(2);
        // El elemento vacío con el código en la línea de debajo es lo mismo.
        const bool nextLine = kind == mdfence::Tracker::Line::Text && m.hasMatch() && !codeLines.at(i)
                              && !places.at(i).afterText && i + 1 < lines.size() && !ruleRe.match(line).hasMatch()
                              && mdfence::opensFence(mdfence::fenceOf(
                                     lines.at(i + 1).mid(mdfence::quotePrefixLen(lines.at(i + 1)))));
        if (!sameLine && !nextLine) {
            // Un elemento vacío Qt no lo lee, y convierte en elementos los párrafos de alrededor.
            // Pegado a un párrafo sería parte de él, o su subrayado; una tarea no, que ya lleva algo.
            const bool empty = kind == mdfence::Tracker::Line::Text && m.hasMatch() && !codeLines.at(i)
                               && !ruleRe.match(line).hasMatch() && !places.at(i).afterText
                               && (endsItem(lines, i) || places.at(i + 1).content < places.at(i).inner
                                   || quotesOf(lines.at(i + 1)) < quotesOf(line));
            const QRegularExpressionMatch task = taskRe.match(line);
            // Lo de debajo puede ser más texto de la tarea: `3. a` no empieza una lista pegado a ella.
            const bool continued =
                i + 1 < lines.size()
                && (places.at(i + 1).deep
                    || (places.at(i + 1).afterText && isMarker(lines.at(i + 1))
                        && !mdfence::interruptsText(withoutQuotes(lines.at(i + 1)), 0)));
            const bool emptyTask = kind == mdfence::Tracker::Line::Text && task.hasMatch()
                                   && !codeLines.at(i) && !places.at(i).deep
                                   && (endsItem(lines, i) || quotesOf(lines.at(i + 1)) > quotesOf(line))
                                   && !continued
                                   && (!places.at(i).afterText
                                       || mdfence::interruptsText(line, task.capturedLength(2)));
            // Con una línea en blanco debajo ya ha acabado: se aparta de la viñeta, o haría suyo lo de detrás.
            const bool ended = empty && i + 1 < lines.size() && withoutQuotes(lines.at(i + 1)).isEmpty()
                               && quotesOf(lines.at(i + 1)) <= quotesOf(line);
            const QString marker = empty ? trimmedEnd(m.captured(1)) : QString();
            out << (empty       ? withFiller(ended ? marker + QString(4, QLatin1Char(' ')) : marker)
                    : emptyTask ? withFiller(task.captured(1))
                                : line);
            changed = changed || empty || emptyTask;
            // En una lista citada que está dentro de otra, Qt saca de ella lo que va pegado al código.
            if (kind == mdfence::Tracker::Line::Closes && quotesOf(line) > 0 && i + 1 < lines.size()
                && quotesOf(lines.at(i + 1)) == quotesOf(line) && !isMarker(lines.at(i + 1))
                && places.at(i + 1).content > 0) {
                out << mdfence::blankLine(line.left(mdfence::quotePrefixLen(line)));
                changed = true;
            }
            // El relleno es un párrafo: lo de detrás no puede pegarse a él.
            if ((empty || emptyTask) && i + 1 < lines.size()
                && !lines.at(i + 1).mid(mdfence::quotePrefixLen(lines.at(i + 1))).trimmed().isEmpty()
                && (places.at(i + 1).content >= places.at(i).inner || codeLines.at(i + 1) || !isMarker(lines.at(i + 1))))
                out << mdfence::blankLine(
                    mdfence::withoutMarkers(task.hasMatch() ? task.captured(2) : m.captured(1)));
            continue;
        }
        const QString item = sameLine ? m.captured(1) : trimmedEnd(m.captured(1));
        const QString inside = mdfence::withoutMarkers(item);
        out << withFiller(item) << mdfence::blankLine(inside);
        if (sameLine)
            out << inside + m.captured(2);
        changed = true;
    }
    return changed ? out.join(QLatin1Char('\n')) : markdown;
}

QString joinBlankLines(const QString &markdown, bool afterFences)
{
    static const QRegularExpression closesRe(QStringLiteral("(?:```|~~~)[ \\t]*\\n[ \\t>]*\\n"));
    // Con su sangría también están en blanco: así escribe Qt un párrafo vacío dentro de un elemento.
    static const QRegularExpression blanksRe(QStringLiteral("\\n[ \\t]*+\\n[ \\t]*+\\n"));
    if (!blanksRe.match(markdown).hasMatch() && !markdown.contains(QLatin1Char('>'))
        && !(afterFences && closesRe.match(markdown).hasMatch()))
        return markdown;
    static const QRegularExpression taskRe(QStringLiteral("[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]+\\[[ xX]\\][ \\t]"));
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    QList<mdfence::Place> places;
    const QList<bool> codeLines = mdfence::indentedCode(lines, nullptr, &places);
    qsizetype blanks = 0;  // cuántas en blanco van seguidas
    bool inList = false;   // ¿iba en una lista lo de antes de ellas?
    bool afterCode = false;
    bool changed = false;
    int quotes = 0;        // las abiertas
    qsizetype last = -1;   // la última línea con algo que no seguía a la de antes
    qsizetype fence = -1;  // en cuántas citas está el bloque que se acaba de cerrar
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = places.at(i).kind;
        if (kind == mdfence::Tracker::Line::Code || kind == mdfence::Tracker::Line::Closes) {
            out << line;
            blanks = 0;
            fence = kind == mdfence::Tracker::Line::Closes ? places.at(i).quotes : -1;
            continue;
        }
        const QString body = line.mid(mdfence::quotePrefixLen(line));
        if (body.trimmed().isEmpty() && !codeLines.at(i)) {
            out << line;
            ++blanks;
            continue;
        }
        const mdfence::Place &place = places.at(i);
        const bool code = codeLines.at(i);
        const bool item = !code && isMarker(line);
        const bool inside = place.depth > 0;
        bool divided = false;  // ¿separa dos listas una cita sin nada?
        // Entre dos líneas de código sangrado, las líneas en blanco son suyas.
        // Delante de otro elemento sobran igual: a veces las pone el escritor de Qt.
        if ((inside && !(code && afterCode)) || (item && inList)) {
            // Una cita sin nada separa dos listas: si la hay, es la que se queda. No lo es la que va
            // dentro del elemento de antes, ni el final de la cita con la que acaba.
            bool ended = last < 0;  // ¿ha acabado ya esa cita?
            const auto own = std::find_if(out.cend() - blanks, out.cend(), [&](const QString &empty) {
                if (!item || !inList)
                    return false;
                const qsizetype column = quoteColumn(empty, place.quotes + 1);
                const bool outside = column >= 0 && column < place.inner;
                const bool another = ended || quotesOf(empty) > quotes
                                     || column < quoteColumn(lines.at(last), place.quotes + 1);
                ended = ended || column < 0;
                return outside && another;
            });
            const QString divider = own == out.cend() ? QString() : *own;
            for (; blanks > 1; --blanks) {
                const QString blank = out.takeLast();
                if (quotesOf(blank) < quotesOf(out.last()))
                    out.last() = blank;  // la que acaba la cita
            }
            divided = !divider.isEmpty();
            if (divided)
                out.last() = divider;
        }
        // Tras una valla basta con una, porque el bloque ya estaba acabado. Y ahí no hace falta ninguna.
        if (afterFences && inside && blanks == 1 && fence >= 0 && quotesOf(out.last()) >= fence && quotesOf(line) >= fence) {
            out.removeLast();
            blanks = 0;
        }
        // De una cita que empieza por una lista sangrada, o que sigue por ella tras otra de dentro, Qt
        // olvida la sangría del primer elemento, y los demás acaban dentro de él. Con una línea en blanco delante, de la propia cita, no.
        const int prefix = mdfence::quotePrefixLen(line);
        if (afterFences && item && !place.deep && (place.opensQuote || (quotes > place.quotes && place.quotes > 0))
            && line.at(prefix).isSpace()) {
            if (blanks > 0 && quotesOf(out.last()) > 0)
                out.removeLast();
            out << mdfence::blankLine(line.left(prefix));
            changed = true;
        }
        // Y de una tarea que acaba una cita sin una línea en blanco entre medias, olvida la casilla. La de
        // la propia cita (`>`) no cuenta: pasa a ser la que la acaba. La que separa dos listas se queda, que
        // ya ha acabado la otra.
        if (afterFences && !divided && quotes > place.quotes && !code && !place.deep
            && (blanks == 0 || quotesOf(out.last()) > place.quotes)
            && taskRe.match(line, prefix, QRegularExpression::NormalMatch,
                            QRegularExpression::AnchorAtOffsetMatchOption).hasMatch()) {
            if (blanks > 0)
                out.removeLast();
            out << mdfence::blankLine(line.left(prefix));
            changed = true;
        }
        quotes = place.goesOn ? qMax(quotes, place.quotes) : place.quotes;
        if (!place.goesOn)
            last = i;
        fence = -1;
        afterCode = code;
        blanks = 0;
        inList = inside || place.inner > 0;
        out << line;
    }
    return !changed && out.size() == lines.size() ? markdown : out.join(QLatin1Char('\n'));
}

QString trimLoneMarkers(const QString &markdown)
{
    static const QRegularExpression re(QStringLiteral("^([ \\t>]*(?:[*+]|\\d{1,9}[.)]))[ \\t]+$"),
                                       QRegularExpression::MultilineOption);
    if (!re.match(markdown).hasMatch())
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    for (qsizetype i = 0; i < lines.size(); ++i)
        if (places.at(i).afterText && !places.at(i).deep && !code.at(i))
            lines[i].replace(re, QStringLiteral("\\1"));
    return lines.join(QLatin1Char('\n'));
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
