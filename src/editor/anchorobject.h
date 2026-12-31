#ifndef ANCHOROBJECT_H
#define ANCHOROBJECT_H

/// \file
/// \brief QTextObjectInterface que dibuja las anclas de HTML del documento.

#include <QObject>
#include <QTextObjectInterface>

class QTextDocument;

/// \brief Dibuja cada ancla (`mdanchor::AnchorObjectType`) como un ancla pequeña y tenue. Se mide
/// con la fuente del documento, así que sigue al zoom.
class AnchorObject : public QObject, public QTextObjectInterface
{
    Q_OBJECT
    Q_INTERFACES(QTextObjectInterface)

public:
    using QObject::QObject;

    /// \brief Tamaño de la marca.
    QSizeF intrinsicSize(QTextDocument *doc, int posInDocument,
                         const QTextFormat &format) override;
    /// \brief Pinta la marca dentro de `rect`.
    void drawObject(QPainter *painter, const QRectF &rect, QTextDocument *doc,
                    int posInDocument, const QTextFormat &format) override;

    /// \brief Registra `handler` en el layout de `doc` (idempotente).
    static void registerOn(QTextDocument *doc, AnchorObject *handler);
};

#endif  // ANCHOROBJECT_H
