/// \file
/// \brief Implementación de `mdhit`.

#include "hittest.h"

#include <QAbstractTextDocumentLayout>
#include <QRectF>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextLayout>

bool mdhit::covers(const QTextEdit *editor, int start, int end, const QPoint &point)
{
    const QTextDocument *doc = editor->document();
    const QPointF at = QPointF(point)
                       + QPointF(editor->horizontalScrollBar()->value(),
                                 editor->verticalScrollBar()->value());
    for (QTextBlock b = doc->findBlock(start); b.isValid() && b.position() < end; b = b.next()) {
        const QPointF inBlock = at - doc->documentLayout()->blockBoundingRect(b).topLeft();
        const int from = qMax(0, start - b.position());
        const int to = qMin(b.length() - 1, end - b.position());
        for (int i = 0; i < b.layout()->lineCount(); ++i) {
            const QTextLine line = b.layout()->lineAt(i);
            // Hasta el final de la línea: lo que sigue en otra no es de esta.
            const int first = qMax(from, line.textStart());
            const int last = qMin(to, line.textStart() + line.textLength());
            if (first >= last)
                continue;
            const qreal a = line.cursorToX(first);
            const qreal z = line.cursorToX(last);
            if (QRectF(qMin(a, z), line.y(), qAbs(z - a), line.height()).contains(inBlock))
                return true;
        }
    }
    return false;
}
