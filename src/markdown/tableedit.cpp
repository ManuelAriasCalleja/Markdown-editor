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
#include <QStringList>

#include <memory>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>
#include <QTextTableCell>

namespace mdtable {

namespace {

// ¿La línea es una separadora de tabla? (solo '|', '-', ':' y espacios, y con al
// menos un guion). Es lo que distingue la 2ª fila de una tabla de una de datos.
bool isSeparatorLine(const QString &line)
{
    const QString s = line.trimmed();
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
    const QString s = line.trimmed();
    return s.length() > 1 && s.startsWith(QLatin1Char('|')) && s.endsWith(QLatin1Char('|'));
}

// Análisis de una posible línea de fence de código vallado, para no confundir una
// tabla de EJEMPLO dentro de un bloque de código con una tabla real.
struct FenceLine {
    bool ok = false;
    QChar ch;
    int len = 0;
    bool bare = false;           // tras el run solo hay espacios (requisito de cierre)
    bool backtickAfter = false;  // backticks tras el run (invalida un fence de `` ` ``)
};

FenceLine fenceOf(const QString &line)
{
    FenceLine f;
    int i = 0;
    while (i < line.size()
           && (line.at(i) == QLatin1Char(' ') || line.at(i) == QLatin1Char('\t')))
        ++i;
    if (line.size() - i < 3)
        return f;
    const QChar c = line.at(i);
    if (c != QLatin1Char('`') && c != QLatin1Char('~'))
        return f;
    int run = 0;
    while (i < line.size() && line.at(i) == c) {
        ++i;
        ++run;
    }
    if (run < 3)
        return f;
    bool onlySpaces = true;
    bool hasBacktick = false;
    for (int j = i; j < line.size(); ++j) {
        const QChar x = line.at(j);
        if (x != QLatin1Char(' ') && x != QLatin1Char('\t'))
            onlySpaces = false;
        if (x == QLatin1Char('`'))
            hasBacktick = true;
    }
    f.ok = true;
    f.ch = c;
    f.len = run;
    f.bare = onlySpaces;
    f.backtickAfter = hasBacktick;
    return f;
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
    QChar fenceChar;  // nulo = fuera de un bloque de código vallado
    int fenceLen = 0;
    for (int i = 0; i + 1 < lines.size() && table < alignments.size(); ++i) {
        // Salta el contenido de los fences: una tabla de ejemplo dentro de un
        // bloque de código no es una tabla real y no debe consumir una entrada de
        // alineación ni reescribirse.
        const FenceLine f = fenceOf(lines[i]);
        if (f.ok) {
            if (fenceChar.isNull()) {
                if (!(f.ch == QLatin1Char('`') && f.backtickAfter)) {
                    fenceChar = f.ch;  // abre (un fence de `` ` `` no lleva backticks tras el run)
                    fenceLen = f.len;
                }
            } else if (f.ch == fenceChar && f.len >= fenceLen && f.bare) {
                fenceChar = QChar();  // cierra
                fenceLen = 0;
            }
            continue;
        }
        if (!fenceChar.isNull())
            continue;  // dentro de un fence: intacto
        // Cabecera de tabla = fila de tubos seguida de una separadora.
        if (!isPipeRow(lines[i]) || !isSeparatorLine(lines[i + 1]))
            continue;

        const QList<Qt::Alignment> &cols = alignments[table];
        // El nº de columnas de la separadora = celdas entre tubos extremos.
        const int sepCols = lines[i + 1].trimmed().count(QLatin1Char('|')) - 1;
        if (sepCols == cols.size()) {
            QString sep = QStringLiteral("|");
            for (const Qt::Alignment a : cols)
                sep += alignmentToken(a) + QLatin1Char('|');
            lines[i + 1] = sep;
        }
        ++table;
        ++i;  // ya tratada la separadora: saltarla
    }
    return lines.join(QLatin1Char('\n'));
}

// Un salto dentro del párrafo (Mayús+Intro, un `<br>` pegado) Qt lo escribe como un salto
// simple, que en Markdown no es nada: al reabrir, las dos líneas salían seguidas. Se parte
// en párrafos, que es también como se leen los saltos duros al cargar. Donde partir el
// bloque cambiaría la estructura se deja como estaba (listas) o es un espacio (encabezados
// y celdas, que no admiten saltos).
static void splitLineSeparators(QTextDocument *doc)
{
    QTextCursor cursor = doc->find(QString(QChar::LineSeparator));
    while (!cursor.isNull()) {
        const QTextBlock block = cursor.block();
        const QTextBlockFormat format = block.blockFormat();
        if (format.headingLevel() > 0 || cursor.currentTable())
            cursor.insertText(QStringLiteral(" "));
        else if (!block.textList() && !format.hasProperty(QTextFormat::BlockCodeFence)
                 && !format.nonBreakableLines())
            cursor.insertBlock();
        cursor = doc->find(QString(QChar::LineSeparator), cursor.selectionEnd());
    }
}

// Las tablas de `doc`, en orden, celda a celda.
template<typename Function>
static void forEachCell(const QTextDocument *doc, Function visit)
{
    const QTextTable *last = nullptr;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextTable *table = QTextCursor(b).currentTable();
        if (table && table != last)
            for (int row = 0; row < table->rows(); ++row)
                for (int col = 0; col < table->columns(); ++col) {
                    const QTextTableCell cell = table->cellAt(row, col);
                    if (cell.row() == row && cell.column() == col)
                        visit(table, cell);
                }
        last = table;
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

static QList<QTextTable *> tablesOf(const QTextDocument *doc)
{
    QList<QTextTable *> tables;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (QTextTable *table = QTextCursor(b).currentTable(); table && !tables.contains(table))
            tables << table;
    return tables;
}

void applyMarks(QTextDocument *doc)
{
    if (!doc)
        return;
    static const QRegularExpression quoteRe(QStringLiteral("^[\\x{FDE7}]{2,} ?"));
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
            }
            const auto readBold = [&] {
                const QTextBlock cell = table->cellAt(0, col).firstCursorPosition().block();
                if (!cell.text().startsWith(mdsigns::kBoldHeader))
                    return;
                c.setPosition(cell.position());
                c.setPosition(cell.position() + int(mdsigns::kBoldHeader.size()),
                              QTextCursor::KeepAnchor);
                c.removeSelectedText();
                c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
                QTextCharFormat bold;
                bold.setProperty(mdemphasis::ExplicitBoldProperty, true);
                c.mergeCharFormat(bold);
            };
            const QRegularExpressionMatch quote =
                col == 0 ? quoteRe.match(block.text()) : QRegularExpressionMatch();
            if (!quote.hasMatch()) {
                readBold();
                continue;
            }
            const int level =
                int(quote.capturedView().count(mdsentinel::kItemFiller)) - 1;
            c.setPosition(block.position());
            c.setPosition(block.position() + int(quote.capturedLength()), QTextCursor::KeepAnchor);
            c.removeSelectedText();
            readBold();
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
        levels.insert(table, level);
        setQuoteLevel(table, 0);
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
        out += QString(paddings.value(cell), QLatin1Char(' '));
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
    mdanchor::restoreSource(clone.get());  // desde aquí, las anclas son texto
    QStringList html;
    mdhtml::replaceBlocks(clone.get(), html);
    // Las imágenes de previsualización de diagramas son presentación: fuera del
    // clon antes de serializar (no aparecen en el Markdown ni cuentan para
    // «modificado», porque isModified compara la salida de esta función).
    mddiagram::removePreviewBlocks(clone.get());
    mdquote::insertSeparators(clone.get());  // con las tablas aún en su cita
    const QHash<const QTextTable *, int> quoteLevels = takeQuoteLevels(clone.get());
    splitLineSeparators(clone.get());
    mdadmonition::markBlocks(clone.get());
    mdcodeblock::markFences(clone.get());
    mdcodeblock::replaceIndented(clone.get(), html);
    mdseparator::insert(clone.get());
    const mdmath::MathSentinelTable table = mdmath::replaceMathWithSentinels(clone.get(), true);
    const QList<int> paddings = cellPaddings(clone.get());
    const QHash<int, int> headerOnly = headerOnlyEnds(clone.get());
    mdlink::escapeTargets(clone.get());
    mdlink::replaceLinkedImages(clone.get(), html);
    mdhtml::replaceTags(clone.get(), html);
    const QStringList codeSpans = mdcodespan::replaceWithSentinels(clone.get());
    mdescape::replaceWithSentinels(clone.get());
    // Énfasis dentro de un encabezado: toMarkdown lo lee al cargar pero no lo emite al
    // guardar (`## a **b**` volvía a disco como `## a b`), así que a centinelas también.
    // DESPUÉS de las fórmulas: sus runs son cursiva, y si siguieran aquí se emitirían
    // como `*…*` alrededor de una fórmula que ya es su propia sentinela.
    mdemphasis::replaceWithSentinels(clone.get());
    // Super/subíndice de texto: también a centinelas antes de serializar (su
    // formato de vertical-align lo perdería toMarkdown, que no lo sabe emitir).
    mdsupsub::replaceWithSentinels(clone.get());
    mdnestedheading::replaceWithSentinels(clone.get());
    mdlink::unifyFormats(clone.get());
    markCellEnds(clone.get());
    markQuotedRows(quoteLevels);
    mdlistprefix::markLoose(clone.get());
    const mdlistprefix::Blocks lists = mdlistprefix::insert(clone.get());
    const QString hardSpaces = mdwrap::insert(clone.get());

    // Primero lo que dice dónde empieza y acaba cada bloque; luego, lo de dentro.
    QString md = clone->toMarkdown(mdrender::kMarkdownFeatures);
    md = padCells(mdescape::unescapeTags(mdcodeblock::restoreFences(md)), paddings, headerOnly);
    md = mdwrap::remove(md, hardSpaces, lists);
    md = mdseparator::remove(md);
    md = mdnestedheading::restoreFromSentinels(md);
    md = mdquote::removeSeparators(
        quoteRows(injectAlignments(md, columnAlignments(clone.get()))));
    md = mdmath::restoreMathFromSentinels(md, table);
    md = mdsupsub::restoreFromSentinels(md);
    md = mdemphasis::restoreFromSentinels(md);
    // Deshace el escape `> \[!NOTE]` de las admoniciones, salvo el que era del autor.
    md = mdadmonition::restoreLines(mdadmonition::unescapeMarkers(md));
    md = mdescape::restoreFromSentinels(md);
    md = mdseparator::joinBlankLines(mdcodespan::restoreFromSentinels(md, codeSpans));
    md = mdlistprefix::restoreLoose(md);
    return mdwrap::wrap(mdhtml::restoreFromSentinels(md, html));
}

} // namespace mdtable
