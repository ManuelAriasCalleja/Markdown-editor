/// \file
/// \brief Implementación de AnchorObject: medición y dibujo de las anclas.

#include "anchorobject.h"

#include <QAbstractTextDocumentLayout>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QTextDocument>

#include "htmlanchors.h"

QSizeF AnchorObject::intrinsicSize(QTextDocument *doc, int /*posInDocument*/,
                                   const QTextFormat & /*format*/)
{
    const qreal side = QFontMetricsF(doc ? doc->defaultFont() : QFont()).ascent() * 0.75;
    return {side * 1.15, side};
}

void AnchorObject::drawObject(QPainter *painter, const QRectF &rect, QTextDocument * /*doc*/,
                              int /*posInDocument*/, const QTextFormat & /*format*/)
{
    const qreal s = rect.height();
    const QPointF top(rect.left() + s / 2, rect.top());
    QPainterPath path;
    path.addEllipse(top + QPointF(0, s * 0.17), s * 0.11, s * 0.11);  // argolla
    path.moveTo(top + QPointF(0, s * 0.28));                          // caña
    path.lineTo(top + QPointF(0, s * 0.92));
    path.moveTo(top + QPointF(-s * 0.2, s * 0.42));                   // cepo
    path.lineTo(top + QPointF(s * 0.2, s * 0.42));
    path.moveTo(top + QPointF(-s * 0.38, s * 0.58));                  // brazos
    path.quadTo(top + QPointF(-s * 0.32, s * 0.92), top + QPointF(0, s * 0.92));
    path.quadTo(top + QPointF(s * 0.32, s * 0.92), top + QPointF(s * 0.38, s * 0.58));

    QColor color = painter->pen().color();
    color.setAlphaF(color.alphaF() * 0.5F);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(color, qMax(1.0, s * 0.08), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path);
    painter->restore();
}

void AnchorObject::registerOn(QTextDocument *doc, AnchorObject *handler)
{
    if (doc && doc->documentLayout())
        doc->documentLayout()->registerHandler(mdanchor::AnchorObjectType, handler);
}
