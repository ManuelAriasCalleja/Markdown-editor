/// \file
/// \brief Implementación de las órdenes que reescriben la selección.

#include "selectiontext.h"

#include <QByteArray>
#include <QList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>

#include <algorithm>

#include "codeblock.h"
#include "listprefix.h"
#include "mathblocks.h"
#include "rawhtml.h"
#include "tableedit.h"
#include "urldetect.h"

namespace mdselection {

namespace {

struct Range {
    int start;
    int end;
};

struct Run {
    int position;
    QString text;
    QTextCharFormat format;
};

QList<Run> runsOf(const QTextBlock &block)
{
    QList<Run> runs;
    for (auto it = block.begin(); !it.atEnd(); ++it)
        if (const QTextFragment f = it.fragment(); f.isValid())
            runs << Run{f.position(), f.text(), f.charFormat()};
    return runs;
}

bool isCodeBlock(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    return format.hasProperty(QTextFormat::BlockCodeLanguage)
           || format.hasProperty(QTextFormat::BlockCodeFence)
           || format.boolProperty(mdhtml::BlockProperty);
}

bool isCodeRun(const Run &run)
{
    // La dirección a la vista de un enlace es la dirección, no prosa.
    return run.format.fontFixedPitch()
           || (run.format.isAnchor() && run.format.anchorHref() == run.text);
}

enum Kind : char { Prose, Address, Markup };

// Qué es cada carácter del párrafo. Las direcciones y las etiquetas de HTML son texto corriente en el
// documento, y pueden ir repartidas entre varios formatos.
QByteArray kindsIn(const QTextBlock &block, const QList<mdsource::Syntax> &syntax)
{
    const QString text = block.text();
    QByteArray kinds(text.size(), Prose);
    const auto mark = [&kinds](const QList<QPair<qsizetype, qsizetype>> &ranges, Kind kind) {
        for (const auto &[start, length] : ranges)
            std::fill_n(kinds.begin() + start, length, char(kind));
    };
    QList<QPair<qsizetype, qsizetype>> shown;
    QList<QPair<qsizetype, qsizetype>> hidden;
    for (const mdsource::Syntax &s : syntax) {
        const qsizetype from = qMax<qsizetype>(s.start - block.position(), 0);
        const qsizetype to = qMin<qsizetype>(s.end - block.position(), text.size());
        if (from < to)
            (s.shown ? shown : hidden).append({from, to - from});
    }
    mark(mdurl::addressesIn(text), Address);
    mark(shown, Address);
    mark(mdhtml::markupIn(text), Markup);
    mark(hidden, Markup);
    return kinds;
}

// Los mismos tramos, partidos donde cambia la clase de texto.
QList<Run> splitByKind(const QList<Run> &runs, const QByteArray &kinds, int blockPosition)
{
    QList<Run> split;
    for (const Run &run : runs) {
        const qsizetype offset = run.position - blockPosition;
        for (qsizetype i = 0, end = 0; i < run.text.size(); i = end) {
            while (end < run.text.size() && kinds.at(offset + end) == kinds.at(offset + i))
                ++end;
            split << Run{int(run.position + i), run.text.mid(i, end - i), run.format};
        }
    }
    return split;
}

// Lo que se ha alargado el texto de `range`.
int transformRange(QTextDocument *doc, const Range &range,
                   const std::function<QString(const QString &)> &change, Code code,
                   const QList<mdsource::Syntax> &syntax = {})
{
    struct Edit {
        int position;
        int length;
        QString text;
        QTextCharFormat format;
    };
    QList<Edit> edits;
    for (QTextBlock b = doc->findBlock(range.start); b.isValid() && b.position() < range.end;
         b = b.next()) {
        if (code == Code::Keep && isCodeBlock(b))
            continue;
        // El cambio de un trozo depende de lo que lleva delante (si ahí empieza palabra, si unas
        // comillas abren): se mira con todo lo anterior del párrafo.
        QString before;
        QList<Run> runs = runsOf(b);
        QByteArray kinds;
        if (code == Code::Keep) {
            kinds = kindsIn(b, syntax);
            runs = splitByKind(runs, kinds, b.position());
        }
        for (const Run &run : std::as_const(runs)) {
            const int from = qMax(range.start, run.position);
            const int to = qMin(range.end, run.position + int(run.text.size()));
            if (from >= to)
                continue;
            const char kind = kinds.isEmpty() ? char(Prose) : kinds.at(run.position - b.position());
            if (kind == Markup)
                continue;  // no se ve al leer: lo que la sigue va detrás del texto de antes
            const QString text = run.text.mid(from - run.position, to - from);
            if (run.format.boolProperty(mdmath::IsMathProperty)
                || kind == Address || (code == Code::Keep && isCodeRun(run))) {
                before += QString(text.size(), QChar::ObjectReplacementCharacter);
                continue;
            }
            const QString head = change(before);
            before += text;
            const QString whole = change(before);
            // Unos puntos suspensivos a medias entre dos formatos no se pueden juntar.
            const QString changed =
                whole.startsWith(head) ? whole.mid(head.size()) : change(text);
            if (changed != text)
                edits << Edit{from, to - from, changed, run.format};
        }
    }
    int grown = 0;
    QTextCursor c(doc);
    for (auto it = edits.crbegin(); it != edits.crend(); ++it) {
        c.setPosition(it->position);
        c.setPosition(it->position + it->length, QTextCursor::KeepAnchor);
        c.insertText(it->text, it->format);
        grown += int(it->text.size()) - it->length;
    }
    return grown;
}

// La celda en la que está un párrafo, por su posición, o -1 fuera de las tablas.
int cellOf(const QTextBlock &block)
{
    const QTextCursor c(block);
    const QTextTable *table = c.currentTable();
    return table ? table->cellAt(c).firstPosition() : -1;
}

int quoteLevel(const QTextBlock &block)
{
    return block.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
}

bool sameFence(const QTextBlock &a, const QTextBlock &b)
{
    return a.isValid() && b.isValid() && isCodeBlock(a) && isCodeBlock(b)
           && mdcodeblock::sameFence(a.blockFormat(), b.blockFormat());
}

struct Line {
    QList<Run> runs;
    QTextBlockFormat format;
    QTextCharFormat charFormat;
};

// Lo que se mueve junto: un párrafo, un bloque de código o un elemento con lo que cuelga de él.
struct Unit {
    QString key;
    QList<Line> lines;
};

}  // namespace

bool belongsTo(const QTextBlock &b, int level, int quotes)
{
    if (!b.isValid())
        return false;
    // Una tabla no está en la lista para Qt: su nivel va en ella. El párrafo vacío de detrás es suyo.
    if (const QTextTable *table = QTextCursor(mdtable::isTableFiller(b) ? b.previous() : b).currentTable())
        return mdtable::listLevel(table) >= level && mdtable::quoteLevel(table) >= quotes;
    if (quoteLevel(b) < quotes)
        return false;
    const QTextList *list = b.textList();
    return list ? list->format().indent() > level : b.blockFormat().indent() >= level;
}

void transform(QTextCursor &cursor, const std::function<QString(const QString &)> &change,
               Code code, const QList<mdsource::Syntax> &syntax)
{
    QTextDocument *doc = cursor.document();
    QTextTable *table = cursor.hasComplexSelection() ? cursor.currentTable() : nullptr;
    if (table) {
        int row = 0;
        int rows = 0;
        int column = 0;
        int columns = 0;
        cursor.selectedTableCells(&row, &rows, &column, &columns);
        for (int i = rows * columns - 1; i >= 0; --i) {
            const QTextTableCell cell = table->cellAt(row + i / columns, column + i % columns);
            transformRange(doc, {cell.firstPosition(), cell.lastPosition()}, change, code);
        }
        cursor.setPosition(table->cellAt(row, column).firstPosition());
        cursor.setPosition(table->cellAt(row + rows - 1, column + columns - 1).lastPosition(),
                           QTextCursor::KeepAnchor);
        return;
    }
    const bool backwards = cursor.position() < cursor.anchor();
    Range range{cursor.selectionStart(), cursor.selectionEnd()};
    range.end += transformRange(doc, range, change, code, syntax);
    cursor.setPosition(backwards ? range.end : range.start);
    cursor.setPosition(backwards ? range.start : range.end, QTextCursor::KeepAnchor);
}

bool sortLines(QTextCursor &cursor)
{
    QTextDocument *doc = cursor.document();
    QTextBlock first = doc->findBlock(cursor.selectionStart());
    QTextBlock last = doc->findBlock(cursor.selectionEnd());
    // Seleccionando líneas con Mayús+Abajo se acaba al principio de la siguiente, que no es de ellas.
    if (last != first && cursor.selectionEnd() == last.position())
        last = last.previous();

    // Dentro de un bloque de código se ordenan sus líneas; con algo más, el bloque va entero.
    bool insideFence = isCodeBlock(first);
    for (QTextBlock b = first; insideFence && b != last; b = b.next())
        insideFence = sameFence(b, b.next());
    if (!insideFence) {
        while (sameFence(first.previous(), first))
            first = first.previous();
        while (sameFence(last, last.next()))
            last = last.next();
    }

    QList<Unit> units;
    int level = 0;  // del elemento que encabeza la unidad; 0 si no es de una lista
    int quotes = 0;
    for (QTextBlock b = first; b.isValid(); b = b.next()) {
        const bool below = level > 0 && belongsTo(b, level, quotes);
        if (b.blockNumber() > last.blockNumber() && !below)
            break;
        if (cellOf(b) != cellOf(first))
            return false;
        if (!below && (insideFence || units.isEmpty() || !sameFence(b.previous(), b))) {
            units << Unit{b.text(), {}};
            level = b.textList() ? b.textList()->format().indent() : 0;
            quotes = quoteLevel(b);
        }
        units.last().lines << Line{runsOf(b), b.blockFormat(), b.charFormat()};
        last = b.blockNumber() > last.blockNumber() ? b : last;
    }

    QList<Unit> sorted = units;
    std::stable_sort(sorted.begin(), sorted.end(), [](const Unit &a, const Unit &b) {
        return QString::localeAwareCompare(a.key, b.key) < 0;
    });
    if (std::equal(units.cbegin(), units.cend(), sorted.cbegin(),
                   [](const Unit &a, const Unit &b) { return a.key == b.key; }))
        return true;

    // Las líneas en blanco entre elementos son del sitio, no de quien lo ocupa: si se movieran, la
    // primera dejaría la lista partida.
    for (qsizetype i = 0; i < units.size(); ++i) {
        QTextBlockFormat &format = sorted[i].lines.first().format;
        const QTextBlockFormat &place = units.at(i).lines.constFirst().format;
        if (place.boolProperty(mdlistprefix::LooseProperty))
            format.setProperty(mdlistprefix::LooseProperty, true);
        else
            format.clearProperty(mdlistprefix::LooseProperty);
    }

    // Se escriben detrás y luego se quitan los de antes: una lista que se quedara un momento sin
    // elementos desaparecería.
    const int start = first.position();
    const int end = last.position() + last.length() - 1;
    QTextCursor c(doc);
    c.beginEditBlock();
    c.setPosition(end);
    for (const Unit &unit : std::as_const(sorted)) {
        for (const Line &line : unit.lines) {
            c.insertBlock(line.format, line.charFormat);
            for (const Run &run : line.runs)
                c.insertText(run.text, run.format);
        }
    }
    c.setPosition(start);
    c.setPosition(end + 1, QTextCursor::KeepAnchor);
    c.removeSelectedText();
    c.endEditBlock();
    cursor.setPosition(start);
    cursor.setPosition(end, QTextCursor::KeepAnchor);
    return true;
}

}  // namespace mdselection
