#ifndef SVGIMAGE_H
#define SVGIMAGE_H

/// \file
/// \brief Dibujo de un SVG ajeno sin que pueda leer otros archivos ni bloquear el programa.

#include <QByteArray>
#include <QImage>
#include <QString>

namespace mdsvg {

/// \brief Copia de `svg` que solo contiene lo que se puede dibujar sin peligro, o vacío si
/// está mal escrito o es demasiado complejo.
///
/// - Sin referencias a otros archivos: Qt los abriría (`<image href>`, `<?xml-stylesheet?>`),
///   y en Windows una ruta puede ser de red. Quedan las internas (`#id`) y las imágenes
///   incrustadas que sean mapas de bits. Se vuelve a escribir desde el XML ya leído, no se
///   busca en el texto: con una entidad se puede disfrazar cualquier etiqueta.
/// - Con tope de tamaño **contando las repeticiones**: `<use>` copia un grupo, y con diez
///   copias por nivel, ocho niveles ya no terminan de dibujarse.
QByteArray sanitized(const QString &svg);

/// \brief El dibujo, ajustado a `box` sin deformarlo; nulo si no se puede dibujar.
QImage render(const QString &svg, const QSize &box);

}  // namespace mdsvg

#endif // SVGIMAGE_H
