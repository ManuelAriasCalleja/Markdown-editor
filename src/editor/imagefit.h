#ifndef IMAGEFIT_H
#define IMAGEFIT_H

/// \file
/// \brief Cuánto puede medir de ancho una imagen según dónde esté: lista, cita o celda.

#include <functional>

#include <QHash>
#include <QList>

class QTextBlock;
class QTextImageFormat;
class QTextTable;

/// \brief Lo comparten la pantalla (`ImageObject`) y el papel (`mdexport::clampImagesToWidth`):
/// Qt no encoge las imágenes, y con el ancho de la página entera la que está sangrada se corta y
/// la de una tabla tapa la celda de al lado.
namespace mdimagefit {

/// \brief Ancho de una imagen si nada la limitara, en las mismas unidades que `total`.
using ImageWidth = std::function<qreal(const QTextImageFormat &)>;

/// \brief Lo que necesita cada columna de las tablas ya miradas, para no medir la tabla entera
/// por cada una de sus imágenes. Deja de valer en cuanto cambia el documento, su letra o el
/// tamaño de las imágenes.
using ColumnNeeds = QHash<const QTextTable *, QList<qreal>>;

/// \brief Ancho que queda para el contenido de `block` en un documento de `total` de ancho:
/// sin sus sangrías y, en una tabla, solo el de su columna.
/// \param wanted lo que mide la imagen. Si no cabe en la parte igual de la tabla, se mira
/// cuánto necesitan las demás columnas, que es lo que cuesta.
qreal availableWidth(const QTextBlock &block, qreal total, qreal wanted,
                     const ImageWidth &imageWidth, ColumnNeeds *known);

}  // namespace mdimagefit

#endif // IMAGEFIT_H
