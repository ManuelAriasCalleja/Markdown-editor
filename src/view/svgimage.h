#ifndef SVGIMAGE_H
#define SVGIMAGE_H

/// \file
/// \brief Dibujo de un SVG ajeno sin que pueda leer otros archivos ni bloquear el programa.

#include <QImage>
#include <QString>

namespace mdsvg {

/// \brief El dibujo, ajustado a `box` sin deformarlo; nulo si está mal escrito o es demasiado
/// complejo.
///
/// - Sin referencias a otros archivos: Qt los abriría (`<image href>`, `<?xml-stylesheet?>`),
///   y en Windows una ruta puede ser de red. Quedan las internas (`#id`) y las imágenes
///   incrustadas que sean mapas de bits.
/// - Con tope de tamaño **contando las repeticiones**: `<use>` copia un grupo, y con diez
///   copias por nivel, ocho niveles ya no terminan de dibujarse. Cuentan también lo que miden los
///   trazos (`svgcost.h`) y las reglas de CSS: un solo trazo puede tardar más que todo lo demás.
QImage render(const QString &svg, const QSize &box);

/// \brief El dibujo a su propio tamaño; nulo si no se puede dibujar.
QImage image(const QString &svg);

}  // namespace mdsvg

#endif // SVGIMAGE_H
