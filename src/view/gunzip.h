#ifndef GUNZIP_H
#define GUNZIP_H

/// \file
/// \brief Descompresión con tope: los SVG comprimidos (`.svgz`) y lo que hay dentro de un EPUB.

#include <QByteArray>

namespace mdgzip {

bool isCompressed(const QByteArray &bytes);

/// \brief El contenido de \p bytes; vacío si está mal o si pasa de \p maxSize.
///
/// Qt no ofrece nada con tope: unos pocos kilobytes pueden dar mil veces más, y aquí llegan archivos
/// de cualquiera.
QByteArray unpacked(const QByteArray &bytes, qsizetype maxSize);

/// \brief Lo mismo con los datos a secas (`deflate`), que es como van en un ZIP. En \p tooBig, si es
/// que pasan de \p maxSize.
QByteArray inflated(const QByteArray &bytes, qsizetype maxSize, bool *tooBig = nullptr);

}  // namespace mdgzip

#endif // GUNZIP_H
