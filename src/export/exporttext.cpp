/// \file
/// \brief Exportación a texto plano: lo que `QTextDocument::toPlainText()` se deja.

#include "exporters.h"

#include "exportutil.h"

#include <QStringList>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextFrame>
#include <QTextImageFormat>
#include <QTextList>
#include <QTextTable>

namespace mdexport {

namespace {

QString textOf(const QTextBlock &block)
{
    QString text;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat format = fragment.charFormat();
        if (!format.isImageFormat()) {
            text += fragment.text();
            continue;
        }
        const QString image =
            missingImageText(format.toImageFormat().name(),
                             format.stringProperty(QTextFormat::ImageAltText));
        for (int i = 0; i < fragment.length(); ++i)  // varias iguales van en el mismo fragmento
            text += image;
    }
    // Como toPlainText().
    text.replace(QChar::Nbsp, QLatin1Char(' '));
    text.replace(QChar::LineSeparator, QLatin1Char('\n'));
    return text;
}

QString markerOf(const QTextBlock &block)
{
    const QTextList *list = block.textList();
    if (!list)
        return QString();
    QString marker = isOrderedList(list) ? list->itemText(block) + QLatin1Char(' ')
                                         : QStringLiteral("- ");
    const auto task = block.blockFormat().marker();
    if (task != QTextBlockFormat::MarkerType::NoMarker)
        marker += task == QTextBlockFormat::MarkerType::Checked ? QStringLiteral("[x] ")
                                                                : QStringLiteral("[ ] ");
    return marker;
}

QString lineOf(const QTextBlock &block)
{
    const QTextList *list = block.textList();
    const int level = block.blockFormat().indent() + (list ? list->format().indent() - 1 : 0);
    const QString indent(qsizetype(qMax(0, level)) * 4, QLatin1Char(' '));
    const QString marker = markerOf(block);
    QString text = textOf(block);
    if (text.isEmpty() && marker.isEmpty())
        return QString();
    text.replace(QLatin1Char('\n'),
                 QLatin1Char('\n') + indent + QString(marker.size(), QLatin1Char(' ')));
    return indent + marker + text;
}

void appendFrame(QTextFrame::iterator it, QStringList *lines);

QString rowOf(const QTextTable *table, int row)
{
    QStringList cells;
    for (int column = 0; column < table->columns(); ++column) {
        const QTextTableCell cell = table->cellAt(row, column);
        QStringList lines;
        if (cell.row() == row && cell.column() == column)  // una combinada, solo donde empieza
            appendFrame(cell.begin(), &lines);
        cells << lines.join(QLatin1Char(' ')).simplified();
    }
    return cells.join(QLatin1Char('\t'));
}

void appendFrame(QTextFrame::iterator it, QStringList *lines)
{
    for (; !it.atEnd(); ++it) {
        if (const auto *table = qobject_cast<const QTextTable *>(it.currentFrame())) {
            for (int row = 0; row < table->rows(); ++row)
                *lines << rowOf(table, row);
        } else if (const QTextFrame *frame = it.currentFrame()) {
            appendFrame(frame->begin(), lines);
        } else {
            *lines << lineOf(it.currentBlock());
        }
    }
}

}  // namespace

QString toPlainText(const QTextDocument *doc)
{
    QStringList lines;
    appendFrame(doc->rootFrame()->begin(), &lines);
    return lines.join(QLatin1Char('\n'));
}

}  // namespace mdexport
