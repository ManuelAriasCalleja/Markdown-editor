/// \file
/// \brief Implementación de la serialización canónica del documento: alineación
///        de tablas, fórmulas y admoniciones reinyectadas sobre `toMarkdown`.

#include "tableedit.h"

#include "admonitions.h"
#include "blockseparators.h"
#include "codeblock.h"
#include "codespanfix.h"
#include "diagramdoc.h"
#include "emphasis.h"
#include "fencescan.h"
#include "htmlanchors.h"
#include "linewrap.h"
#include "hardbreaks.h"
#include "linktargets.h"
#include "listprefix.h"
#include "literalescapes.h"
#include "markdownrender.h"
#include "mathblocks.h"
#include "nestedheadings.h"
#include "quotes.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "signs.h"
#include "supsub.h"

#include <QBrush>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>

#include <memory>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>
#include <QTextTableCell>

namespace mdtable {

namespace {

// ¿La línea es una separadora de tabla? (solo '|', '-', ':' y espacios, y con al
// menos un guion). Es lo que distingue la 2ª fila de una tabla de una de datos.
bool isSeparatorLine(const QString &line)
{
    const QString s = line.mid(mdfence::quotePrefixLen(line)).trimmed();
    if (!s.startsWith(QLatin1Char('|')) || !s.endsWith(QLatin1Char('|')))
        return false;
    bool hasDash = false;
    for (const QChar c : s) {
        if (c == QLatin1Char('-'))
            hasDash = true;
        else if (c != QLatin1Char('|') && c != QLatin1Char(':') && c != QLatin1Char(' '))
            return false;
    }
    return hasDash;
}

bool isPipeRow(const QString &line)
{
    const QString s = line.mid(mdfence::quotePrefixLen(line)).trimmed();
    return s.length() > 1 && s.startsWith(QLatin1Char('|')) && s.endsWith(QLatin1Char('|'));
}

QString alignmentToken(Qt::Alignment a)
{
    if (a & Qt::AlignHCenter)
        return QStringLiteral(":-:");
    if (a & Qt::AlignRight)
        return QStringLiteral("--:");
    return QStringLiteral("---");  // izquierda / por defecto
}

} // namespace

QList<QList<Qt::Alignment>> columnAlignments(const QTextDocument *doc)
{
    QList<QList<Qt::Alignment>> result;
    QList<const QTextTable *> seen;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        QTextTable *table = QTextCursor(b).currentTable();
        if (!table || seen.contains(table))
            continue;
        seen.append(table);

        QList<Qt::Alignment> cols;
        cols.reserve(table->columns());
        // La alineación fiable está en las celdas de datos (Qt la fija ahí al
        // leer el Markdown); si solo hay cabecera, se usa esa fila.
        const int row = table->rows() > 1 ? 1 : 0;
        for (int c = 0; c < table->columns(); ++c) {
            const Qt::Alignment a =
                table->cellAt(row, c).firstCursorPosition().blockFormat().alignment();
            cols.append(a & Qt::AlignHorizontal_Mask);
        }
        result.append(cols);
    }
    return result;
}

QString injectAlignments(const QString &md,
                         const QList<QList<Qt::Alignment>> &alignments)
{
    if (alignments.isEmpty())
        return md;

    QStringList lines = md.split(QLatin1Char('\n'));
    int table = 0;
    mdfence::Tracker tracker;
    for (int i = 0; i + 1 < lines.size() && table < alignments.size(); ++i) {
        // Una tabla de ejemplo dentro de un bloque de código no es una tabla: ni gasta una
        // entrada de alineación ni se reescribe.
        if (tracker.feed(lines[i]) != mdfence::Tracker::Line::Text)
            continue;
        // Cabecera de tabla = fila de tubos seguida de una separadora.
        if (!isPipeRow(lines[i]) || !isSeparatorLine(lines[i + 1]))
            continue;

        const QList<Qt::Alignment> &cols = alignments[table];
        // El nº de columnas de la separadora = celdas entre tubos extremos.
        const int sepCols = int(lines[i + 1].count(QLatin1Char('|'))) - 1;
        if (sepCols == cols.size()) {
            // Con la sangría o la cita que lleve.
            QString sep = lines[i + 1].left(lines[i + 1].indexOf(QLatin1Char('|')) + 1);
            for (const Qt::Alignment a : cols)
                sep += alignmentToken(a) + QLatin1Char('|');
            lines[i + 1] = sep;
        }
        ++table;
        ++i;  // ya tratada la separadora: saltarla
    }
    return lines.join(QLatin1Char('\n'));
}

// Las tablas de `doc`, en orden, celda a celda.
template<typename Function>
static void forEachCell(const QTextDocument *doc, Function visit)
{
    QSet<const QTextTable *> seen;  // detrás de una tabla anidada se vuelve a la de fuera
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextTable *table = QTextCursor(b).currentTable();
        if (table && !seen.contains(table))
            for (int row = 0; row < table->rows(); ++row)
                for (int col = 0; col < table->columns(); ++col) {
                    const QTextTableCell cell = table->cellAt(row, col);
                    if (cell.row() == row && cell.column() == col)
                        visit(table, cell);
                }
        seen.insert(table);
    }
}

// Cuántos espacios lleva detrás cada celda. Qt lo calcula con el texto que tenga delante, y con las
// marcas dentro saldría otra cosa en cada guardado. Aquí, con el texto a secas.
static QList<int> cellPaddings(const QTextDocument *doc)
{
    QList<int> lengths;
    QList<QPair<const QTextTable *, int>> columns;  // de qué columna es cada una
    QHash<QPair<const QTextTable *, int>, int> widths;
    forEachCell(doc, [&](const QTextTable *table, const QTextTableCell &cell) {
        int length = 0;
        for (auto it = cell.begin(); !it.atEnd(); ++it)
            length += int(it.currentBlock().text().size());
        const auto column = qMakePair(table, cell.column());
        if (cell.columnSpan() == 1)
            widths[column] = qMax(widths.value(column), length);
        lengths << length;
        columns << column;
    });
    for (qsizetype i = 0; i < lengths.size(); ++i)
        lengths[i] = qMax(0, widths.value(columns.at(i)) - lengths.at(i));
    return lengths;
}

// La última celda de cada tabla que solo tiene cabecera (su número en el documento), con sus
// columnas.
static QHash<int, int> headerOnlyEnds(const QTextDocument *doc)
{
    QHash<int, int> ends;
    int index = 0;
    forEachCell(doc, [&](const QTextTable *table, const QTextTableCell &cell) {
        if (table->rows() == 1 && cell.column() + cell.columnSpan() == table->columns())
            ends.insert(index, table->columns());
        ++index;
    });
    return ends;
}

// La línea `|---|---|` que falta debajo de `row`, con las citas en las que esté.
static QString separatorBelow(QStringView row, int columns)
{
    QString line;
    for (const QChar c : row.left(row.indexOf(QLatin1Char('|'))))
        line += c == QLatin1Char('>') ? c : QLatin1Char(' ');
    return line + QLatin1Char('|') + QStringLiteral("---|").repeated(columns);
}

int quoteLevel(const QTextTable *table)
{
    int level = 0;
    if (!table)
        return level;
    for (int row = 0; row < table->rows(); ++row)  // en una fila nueva pueden no llevarlo
        for (int col = 0; col < table->columns(); ++col)
            level = qMax(level, table->cellAt(row, col).firstCursorPosition().blockFormat()
                                    .intProperty(QTextFormat::BlockQuoteLevel));
    return level;
}

static void setBlockQuote(const QTextBlock &block, int level)
{
    QTextBlockFormat format = block.blockFormat();
    if (level > 0)
        format.setProperty(QTextFormat::BlockQuoteLevel, level);
    else
        format.clearProperty(QTextFormat::BlockQuoteLevel);
    QTextCursor(block).setBlockFormat(format);
}

bool isTableFiller(const QTextBlock &block)
{
    return block.isValid() && block.text().isEmpty() && !block.textList()
           && !QTextCursor(block).currentTable() && block.previous().isValid()
           && QTextCursor(block.previous()).currentTable();
}

void setBackground(QTextTable *table, const QBrush &brush)
{
    for (int row = 0; table && row < table->rows(); ++row)
        for (int col = 0; col < table->columns(); ++col) {
            QTextTableCell cell = table->cellAt(row, col);
            QTextCharFormat format = cell.format();
            if (brush.style() == Qt::NoBrush)
                format.clearBackground();
            else
                format.setBackground(brush);
            cell.setFormat(format);
        }
}

QBrush background(const QTextTable *table)
{
    return table ? table->cellAt(0, 0).format().background() : QBrush();
}

void setQuoteLevel(QTextTable *table, int level)
{
    if (!table)
        return;
    constexpr qreal kQuoteMargin = 40;  // el que da Qt a cada nivel
    for (int row = 0; row < table->rows(); ++row)
        for (int col = 0; col < table->columns(); ++col) {
            const QTextTableCell cell = table->cellAt(row, col);
            for (auto it = cell.begin(); !it.atEnd(); ++it)
                setBlockQuote(it.currentBlock(), level);
        }
    // El párrafo de detrás es de la misma cita: si no, la partiría.
    const QTextBlock next = table->document()->findBlock(table->lastPosition() + 1);
    if (isTableFiller(next))
        setBlockQuote(next, level);
    QTextTableFormat format = table->format();
    format.setLeftMargin(kQuoteMargin * level);
    table->setFormat(format);
    if (level == 0)
        setBackground(table, QBrush());
}

int listLevel(const QTextTable *table)
{
    return table ? table->format().intProperty(ListLevelProperty) : 0;
}

void setListLevel(QTextTable *table, int level)
{
    if (!table || listLevel(table) == qMax(0, level))
        return;
    QTextTableFormat format = table->format();
    format.setProperty(ListLevelProperty, qMax(0, level));
    table->setFormat(format);
}

static QList<QTextTable *> tablesOf(const QTextDocument *doc)
{
    QList<QTextTable *> tables;
    QSet<const QTextTable *> seen;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (QTextTable *table = QTextCursor(b).currentTable(); table && !seen.contains(table)) {
            tables << table;
            seen.insert(table);
        }
    return tables;
}

void insertRow(QTextTable *table, int row)
{
    if (!table)
        return;
    QTextCursor edit(table->document());
    edit.beginEditBlock();
    table->insertRows(row, 1);
    const int source = row + 1 < table->rows() ? row + 1 : row - 1;
    for (int col = 0; source >= 0 && col < table->columns(); ++col) {
        const QTextBlockFormat from = table->cellAt(source, col).firstCursorPosition().blockFormat();
        QTextBlockFormat format;
        for (const int property : {int(QTextFormat::BlockAlignment), int(QTextFormat::BlockQuoteLevel)})
            if (from.hasProperty(property))
                format.setProperty(property, from.property(property));
        if (table->cellAt(row, col).row() == row)  // si no, es una celda de varias filas
            table->cellAt(row, col).firstCursorPosition().mergeBlockFormat(format);
    }
    edit.endEditBlock();
}

void applyMarks(QTextDocument *doc)
{
    if (!doc)
        return;
    static const QRegularExpression quoteRe(QStringLiteral("^([\\x{FDE7}]+)([\\x{FDEE}]*) +"));
    static const QRegularExpression alignRe(QStringLiteral(" ?(\\x{FFFF}+)$"));
    const QList<QTextTable *> tables = tablesOf(doc);
    for (QTextTable *table : tables) {
        for (int col = 0; col < table->columns(); ++col) {
            const QTextBlock block = table->cellAt(0, col).firstCursorPosition().block();
            const QRegularExpressionMatch align = alignRe.match(block.text());
            QTextCursor c(block);
            if (align.hasMatch()) {
                c.setPosition(block.position() + int(align.capturedStart()));
                c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
                c.removeSelectedText();
                QTextBlockFormat format;
                format.setAlignment(align.capturedLength(1) == 1 ? Qt::AlignHCenter
                                                                 : Qt::AlignRight);
                c.mergeBlockFormat(format);
            } else if (table->rows() > 1) {
                // Qt no alinea la cabecera, y es lo único que queda si se borran las demás filas.
                const QTextBlockFormat data =
                    table->cellAt(1, col).firstCursorPosition().blockFormat();
                QTextBlockFormat format;
                format.setAlignment(data.alignment());
                if (data.hasProperty(QTextFormat::BlockAlignment))
                    c.mergeBlockFormat(format);
            }
            const QRegularExpressionMatch quote =
                col == 0 ? quoteRe.match(block.text()) : QRegularExpressionMatch();
            if (!quote.hasMatch())
                continue;
            const int level = int(quote.capturedLength(1)) - 1;
            setListLevel(table, int(quote.capturedLength(2)));
            c.setPosition(block.position());
            c.setPosition(block.position() + int(quote.capturedLength()), QTextCursor::KeepAnchor);
            c.removeSelectedText();
            if (level > 0)
                setQuoteLevel(table, level);
        }
    }
}

// Las celdas de la copia dejan de llevar el nivel de cita, que Qt escribiría dentro de cada una.
// Devuelve el de cada tabla.
static QHash<const QTextTable *, int> takeQuoteLevels(QTextDocument *clone)
{
    QHash<const QTextTable *, int> levels;
    const QList<QTextTable *> tables = tablesOf(clone);
    for (QTextTable *table : tables) {
        const int level = quoteLevel(table);
        if (level == 0)
            continue;
        setQuoteLevel(table, 0);
        if (listLevel(table) > 0) {
            // Sus filas las escribe mdlistprefix, con las citas de dentro y de fuera del elemento.
            QTextTableFormat format = table->format();
            format.setProperty(mdlistprefix::TableQuotesProperty, level);
            table->setFormat(format);
            const QTextBlock next = clone->findBlock(table->lastPosition() + 1);
            if (isTableFiller(next))
                setBlockQuote(next, level);
        } else {
            levels.insert(table, level);
        }
    }
    return levels;
}

static void markQuotedRows(const QHash<const QTextTable *, int> &levels)
{
    for (auto it = levels.cbegin(); it != levels.cend(); ++it)
        for (int row = 0; row < it.key()->rows(); ++row)
            it.key()->cellAt(row, 0).firstCursorPosition().insertText(
                QString(it.value(), mdsentinel::kQuotedRow), QTextCharFormat());
}

// Pone las `>` a las filas marcadas y a las líneas en blanco que las separan del resto de su cita.
static QString quoteRows(const QString &markdown)
{
    if (!markdown.contains(mdsentinel::kQuotedRow))
        return markdown;
    const auto prefix = [](int level) { return QStringLiteral("> ").repeated(level); };
    const auto levelOf = [](const QString &line) {
        return int(QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>')));
    };
    QStringList out;
    int last = 0;      // nivel de la última línea con texto
    int blanks = 0;    // líneas en blanco desde entonces
    int header = 0;    // la siguiente es la separadora de una tabla de este nivel
    bool table = false;  // la última es de una tabla citada
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    for (QString line : lines) {
        if (line.trimmed().isEmpty()) {
            ++blanks;
            out << line;
            continue;
        }
        int level = int(line.count(mdsentinel::kQuotedRow));
        const bool row = level > 0;
        if (row)
            line = prefix(level) + line.remove(mdsentinel::kQuotedRow).trimmed();
        else if (header > 0 && isSeparatorLine(line))
            line = prefix(level = header) + line.trimmed();
        else
            level = levelOf(line);
        header = row && !(table && blanks == 0) ? level : 0;
        const int common = qMin(last, level);
        if (blanks > 0 && common > 0 && (row || table)) {
            out.resize(out.size() - blanks);
            out << prefix(common).trimmed();
        }
        out << line;
        table = row || (table && blanks == 0 && isSeparatorLine(line.mid(mdfence::quotePrefixLen(line))));
        last = level;
        blanks = 0;
    }
    return out.join(QLatin1Char('\n'));
}

// Markdown no tiene tablas dentro de una celda, y Qt las escribía a medias, repitiendo lo de fuera.
// Queda su texto, en los párrafos de la celda.
static void flattenNestedTables(QTextDocument *clone)
{
    QList<QTextTable *> nested;
    const QList<QTextTable *> tables = tablesOf(clone);
    for (QTextTable *table : tables) {
        // Las de más adentro van con la que las contiene.
        int depth = 0;
        for (const QTextFrame *f = table->parentFrame(); f; f = f->parentFrame())
            depth += qobject_cast<const QTextTable *>(f) ? 1 : 0;
        if (depth == 1)
            nested << table;
    }
    for (QTextTable *table : std::as_const(nested)) {
        const int last = table->lastPosition();
        QTextCursor c(clone);
        c.setPosition(table->firstPosition() - 1);
        QList<QPair<QString, QTextCharFormat>> pieces;  // sin texto, otro párrafo
        for (QTextBlock b = clone->findBlock(table->firstPosition()); b.isValid() && b.position() <= last;
             b = b.next()) {
            pieces << qMakePair(QString(), QTextCharFormat());
            for (auto it = b.begin(); !it.atEnd(); ++it)
                pieces << qMakePair(it.fragment().text(), it.fragment().charFormat());
        }
        c.setPosition(last + 1, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        for (const auto &piece : std::as_const(pieces)) {
            if (piece.first.isEmpty())
                c.insertBlock(QTextBlockFormat(), QTextCharFormat());
            else
                c.insertText(piece.first, piece.second);
        }
        c.insertBlock(QTextBlockFormat(), QTextCharFormat());  // lo que sigue a la tabla va aparte
    }
}

// Tampoco tiene celdas de varias filas, y Qt no escribe las de debajo: sus datos cambiaban de columna.
static void splitRows(QTextDocument *clone)
{
    const QList<QTextTable *> tables = tablesOf(clone);
    for (QTextTable *table : tables)
        for (int row = 0; row < table->rows(); ++row)
            for (int col = 0; col < table->columns(); ++col) {
                const QTextTableCell cell = table->cellAt(row, col);
                if (cell.row() == row && cell.column() == col && cell.rowSpan() > 1)
                    table->splitCell(row, col, 1, cell.columnSpan());
            }
}

// Una tabla puede quedarse sin el elemento de lista en el que estaba, si se borra o deja de serlo.
static void fixListLevels(QTextDocument *clone)
{
    QList<int> open;  // los elementos en los que puede estar lo que siga: en cuántas citas está cada uno
    const auto keep = [&open](int count, int quotes) {
        open.resize(qBound(0, count, int(open.size())));
        while (!open.isEmpty() && open.last() > quotes)
            open.removeLast();
    };
    const QTextTable *seen = nullptr;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (QTextTable *table = QTextCursor(b).currentTable()) {
            if (table == seen)
                continue;
            keep(listLevel(table), quoteLevel(table));
            seen = table;
            setListLevel(table, int(open.size()));
        } else if (const QTextList *list = b.textList()) {
            const int quotes = b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
            keep(list->format().indent() - 1, quotes);
            while (open.size() < list->format().indent())
                open << quotes;
        } else if (!isTableFiller(b)) {
            keep(b.blockFormat().indent(), b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel));
        }
    }
}

// Una celda de Markdown es una línea, y Qt abre otra columna por cada párrafo que encuentra en ella.
static void joinCellBlocks(QTextDocument *clone)
{
    QList<int> breaks;
    forEachCell(clone, [&](const QTextTable *table, const QTextTableCell &cell) {
        QTextBlock b = cell.firstCursorPosition().block();
        for (b = b.next(); b.isValid() && b.position() <= cell.lastPosition(); b = b.next())
            if (QTextCursor(b).currentTable() == table
                && QTextCursor(b.previous()).currentTable() == table) {
                // De un bloque con una raya, Qt no escribe el texto.
                QTextBlockFormat format = b.previous().blockFormat();
                format.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
                QTextCursor(b.previous()).setBlockFormat(format);
                breaks << b.position() - 1;
            }
    });
    std::sort(breaks.begin(), breaks.end());
    QTextCursor c(clone);
    for (qsizetype i = breaks.size() - 1; i >= 0; --i) {
        c.setPosition(breaks.at(i));
        const bool space = !c.atBlockStart() && !c.block().next().text().isEmpty();
        c.setPosition(breaks.at(i) + 1, QTextCursor::KeepAnchor);
        c.insertText(space ? QStringLiteral(" ") : QString(), QTextCharFormat());
    }
}

static void markCellEnds(QTextDocument *clone)
{
    QList<int> ends;
    forEachCell(clone, [&](const QTextTable *, const QTextTableCell &cell) {
        ends << cell.lastPosition();
    });
    QTextCursor c(clone);
    for (qsizetype i = ends.size() - 1; i >= 0; --i) {
        c.setPosition(ends.at(i));
        c.insertText(QString(mdsentinel::kCellEnd), QTextCharFormat());
    }
}

// Pone el relleno de cada celda, y la separadora de las tablas de `headerOnly`: Qt la escribe con
// la segunda fila, y sin ella la tabla se reabría como un párrafo.
static QString padCells(const QString &markdown, const QList<int> &paddings,
                        const QHash<int, int> &headerOnly)
{
    static const QRegularExpression re(QStringLiteral("[\\x{FDEE}] *"));
    QString out;
    qsizetype last = 0;
    int cell = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        // Pegado a una barra, el separador parecería escapado.
        const int least = out.endsWith(QLatin1Char('\\')) ? 1 : 0;
        out += QString(qMax(least, paddings.value(cell)), QLatin1Char(' '));
        last = m.capturedEnd();
        if (const int columns = headerOnly.value(cell); columns > 0) {
            qsizetype end = markdown.indexOf(QLatin1Char('\n'), last);
            end = end < 0 ? markdown.size() : end;
            out += QStringView{markdown}.mid(last, end - last);
            last = end;
            const qsizetype start = out.lastIndexOf(QLatin1Char('\n')) + 1;
            out += QLatin1Char('\n') + separatorBelow(QStringView{out}.mid(start), columns);
        }
        ++cell;
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

QString documentMarkdown(const QTextDocument *doc)
{
    // Las fórmulas se almacenan en el documento como fragmentos «renderizados»:
    // texto visible en Unicode con el TeX en una propiedad del char-format.
    // toMarkdown() no entiende esa propiedad. Antes de serializar sustituimos
    // cada fórmula por un centinela (mdsentinel, texto opaco que Qt no escapa). Tras toMarkdown reinyectamos `$tex$`
    // desde la tabla. Así sobreviven íntegros `\`, `_` y `*` dentro del TeX,
    // cosa que el camino antiguo (inline-code) no garantizaba.
    std::unique_ptr<QTextDocument> clone(doc->clone());
    clone->setUndoRedoEnabled(false);  // nadie va a deshacer en la copia
    mdseparator::restoreFirstItem(doc, clone.get());
    QStringList html;
    mdlink::replaceEmptyLinks(clone.get(), html);
    mdanchor::restoreSource(clone.get());  // desde aquí, las anclas son texto
    mdhtml::replaceBlocks(clone.get(), html);
    // Las imágenes de previsualización de diagramas son presentación: fuera del
    // clon antes de serializar (no aparecen en el Markdown ni cuentan para
    // «modificado», porque isModified compara la salida de esta función).
    mddiagram::removePreviewBlocks(clone.get());
    mdseparator::removeEmptyQuoted(clone.get());
    mdcodespan::markCode(clone.get());
    flattenNestedTables(clone.get());
    splitRows(clone.get());
    fixListLevels(clone.get());
    joinCellBlocks(clone.get());
    mdlistprefix::separateLists(clone.get(), false);
    mdquote::insertSeparators(clone.get());  // con las tablas aún en su cita
    const QHash<const QTextTable *, int> quoteLevels = takeQuoteLevels(clone.get());
    mdhtml::findOpenings(clone.get());
    mdhardbreak::normalize(clone.get());
    mdlistprefix::trimItems(clone.get());
    mdadmonition::markBlocks(clone.get());
    mdcodeblock::markFences(clone.get());
    mdseparator::insert(clone.get());
    mdcodeblock::replaceIndented(clone.get(), html);
    mdadmonition::protectCode(clone.get());
    const mdmath::MathSentinelTable table = mdmath::replaceMathWithSentinels(clone.get(), true);
    const QList<int> paddings = cellPaddings(clone.get());
    const QHash<int, int> headerOnly = headerOnlyEnds(clone.get());
    mdlink::replaceAddresses(clone.get(), html);
    mdlink::escapeTargets(clone.get());
    mdlink::replaceImages(clone.get(), html);
    mdhtml::markOpenings(clone.get(), html);
    mdhtml::replaceTags(clone.get(), html);
    const QStringList codeSpans = mdcodespan::replaceWithSentinels(clone.get());
    mdsupsub::dropUnreadable(clone.get(), html);
    mdescape::replaceWithSentinels(clone.get(), html);
    // Énfasis dentro de un encabezado: toMarkdown lo lee al cargar pero no lo emite al
    // guardar (`## a **b**` volvía a disco como `## a b`), así que a centinelas también.
    // DESPUÉS de las fórmulas: sus runs son cursiva, y si siguieran aquí se emitirían
    // como `*…*` alrededor de una fórmula que ya es su propia sentinela.
    mdemphasis::replaceWithSentinels(clone.get(), html);
    // Super/subíndice de texto: también a centinelas antes de serializar (su
    // formato de vertical-align lo perdería toMarkdown, que no lo sabe emitir).
    mdsupsub::replaceWithSentinels(clone.get());
    mdmath::escapeLooseDollars(clone.get(), table, html);  // con todas las marcas ya en su sitio
    mdhardbreak::replaceWithSentinels(clone.get());
    mdnestedheading::replaceWithSentinels(clone.get());
    mdlink::unifyFormats(clone.get());
    mdescape::markWikiSyntax(clone.get(), html);
    markCellEnds(clone.get());
    markQuotedRows(quoteLevels);
    mdlistprefix::markLoose(clone.get());
    const mdlistprefix::Blocks lists = mdlistprefix::insert(clone.get());
    const QString hardSpaces = mdwrap::insert(clone.get());

    // Primero lo que dice dónde empieza y acaba cada bloque; luego, lo de dentro.
    QString md = mdescape::unescapeWikiSyntax(clone->toMarkdown(mdrender::kMarkdownFeatures));
    md = padCells(mdescape::unescapeTags(mdcodeblock::restoreFences(md)), paddings, headerOnly);
    // Antes de que el código vuelva a la línea de su viñeta: con las marcas de esta no se vería su valla.
    md = injectAlignments(mdwrap::remove(md, hardSpaces, lists), columnAlignments(clone.get()));
    md = mdseparator::remove(md);
    md = mdnestedheading::restoreFromSentinels(md);
    md = mdquote::removeSeparators(quoteRows(md));
    md = mdmath::restoreMathFromSentinels(md, table);
    md = mdsupsub::restoreFromSentinels(md);
    md = mdemphasis::restoreFromSentinels(md);
    // Deshace el escape `> \[!NOTE]` de las admoniciones, salvo el que era del autor.
    md = mdadmonition::restoreLines(mdadmonition::unescapeMarkers(md));
    md = mdescape::restoreFromSentinels(md);
    // Las marcas de las viñetas, antes: con una en medio no se ve la valla que va detrás, y las líneas
    // en blanco de su código se tomarían por las de la lista.
    md = mdlistprefix::restoreLoose(mdcodespan::restoreFromSentinels(md, codeSpans));
    md = mdseparator::joinBlankLines(md);
    md = mdhtml::escapeOpenings(mdhtml::restoreFromSentinels(md, html));
    return mdseparator::joinItems(mdwrap::wrap(mdmath::escapePairs(md)));
}

} // namespace mdtable
