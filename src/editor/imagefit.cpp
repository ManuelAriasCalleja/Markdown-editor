/// \file
/// \brief Implementación del ancho disponible para una imagen.

#include "imagefit.h"

#include <QAbstractTextDocumentLayout>
#include <QFontMetricsF>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextFrame>
#include <QTextImageFormat>
#include <QTextList>
#include <QTextObjectInterface>
#include <QTextTable>

#include <algorithm>
#include <numeric>

namespace mdimagefit {

namespace {

qreal indentOf(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    const QTextList *list = block.textList();
    const int levels = format.indent() + (list ? list->format().indent() : 0);
    return levels * block.document()->indentWidth() + format.leftMargin() + format.rightMargin();
}

// Lo que ocuparía el bloque en una sola línea. Con cada letra de verdad: la media no vale para el
// chino, ni para las mayúsculas.
qreal widthOf(const QTextBlock &block, const ImageWidth &imageWidth)
{
    auto *doc = const_cast<QTextDocument *>(block.document());
    qreal text = 0;
    qreal widest = 0;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat format = fragment.charFormat();
        if (format.isImageFormat()) {
            widest = std::max(widest, imageWidth(format.toImageFormat()));
        } else if (format.objectType() != QTextFormat::NoObject) {
            // Una fórmula. Solo entonces se pide la maqueta: en un clon que aún no la tiene, cada
            // cambio posterior la reharía.
            if (QTextObjectInterface *object =
                    doc->documentLayout()->handlerForObject(format.objectType()))
                text += object->intrinsicSize(doc, fragment.position(), format).width();
        } else {
            text += QFontMetricsF(format.font().resolve(doc->defaultFont()))
                        .horizontalAdvance(fragment.text());
        }
    }
    // Algo de holgura: en la impresora las letras no miden exactamente lo mismo.
    return std::max(widest, text * 1.05) + indentOf(block);
}

QList<qreal> columnNeeds(const QTextTable *table, const ImageWidth &imageWidth)
{
    const int columns = table->columns();
    QList<qreal> needs(columns, 0);
    const auto measure = [&](bool spanning) {
        for (int row = 0; row < table->rows(); ++row) {
            for (int column = 0; column < columns; ++column) {
                const QTextTableCell c = table->cellAt(row, column);
                if (c.row() != row || c.column() != column || (c.columnSpan() > 1) != spanning)
                    continue;
                qreal need = 0;
                for (auto it = c.begin(); !it.atEnd(); ++it)
                    if (it.currentBlock().isValid())
                        need = std::max(need, widthOf(it.currentBlock(), imageWidth));
                const auto first = needs.begin() + column;
                const qreal have = std::accumulate(first, first + c.columnSpan(), qreal(0));
                needs[column + c.columnSpan() - 1] += std::max<qreal>(0, need - have);
            }
        }
    };
    measure(false);
    measure(true);  // lo que le falte a una celda combinada, en su última columna
    return needs;
}

qreal cellWidth(const QTextTable *table, const QTextTableCell &cell, qreal total, qreal wanted,
                const ImageWidth &imageWidth, ColumnNeeds *known)
{
    const QTextTableFormat format = table->format();
    const int columns = table->columns();
    const qreal around = 2 * format.cellPadding() + format.cellSpacing() + 2 * format.border();
    const qreal content = std::max<qreal>(
        0, total - around * columns - format.cellSpacing() - 2 * format.border());
    const qreal share = content / columns;
    if (wanted <= share * cell.columnSpan())
        return share * cell.columnSpan();

    // A cada columna, lo que necesite; si no llega para todas, las que piden de más se reparten
    // lo que dejan las otras.
    auto found = known->constFind(table);
    if (found == known->constEnd())
        found = known->insert(table, columnNeeds(table, imageWidth));
    QList<qreal> needs = *found;

    QList<int> order(columns);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&needs](int a, int b) { return needs[a] < needs[b]; });
    qreal left = content;
    for (int i = 0; i < columns; ++i) {
        qreal &need = needs[order[i]];
        need = std::min(need, left / (columns - i));
        left -= need;
    }
    const auto first = needs.constBegin() + cell.column();
    return std::accumulate(first, first + cell.columnSpan(), qreal(0));
}

// El ancho que da `frame` (la página o una tabla) en `position`.
qreal frameWidth(const QTextFrame *frame, int position, qreal total, qreal wanted,
                 const ImageWidth &imageWidth, ColumnNeeds *known)
{
    if (!frame || !frame->parentFrame())
        return total;
    const QTextFrameFormat format = frame->frameFormat();
    const qreal width =
        frameWidth(frame->parentFrame(), position, total, wanted, imageWidth, known)
        - format.leftMargin() - format.rightMargin();
    const auto *table = qobject_cast<const QTextTable *>(frame);
    return table ? cellWidth(table, table->cellAt(position), width, wanted, imageWidth, known)
                 : width;
}

}  // namespace

qreal availableWidth(const QTextBlock &block, qreal total, qreal wanted,
                     const ImageWidth &imageWidth, ColumnNeeds *known)
{
    if (!block.isValid())
        return total;
    const qreal indent = indentOf(block);
    return frameWidth(block.document()->frameAt(block.position()), block.position(), total,
                      wanted + indent, imageWidth, known)
           - indent;
}

}  // namespace mdimagefit
