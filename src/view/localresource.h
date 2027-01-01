#ifndef LOCALRESOURCE_H
#define LOCALRESOURCE_H

/// \file
/// \brief Carga de las imágenes y las hojas de estilo que cita un documento.

#include <QUrl>
#include <QVariant>

class QTextDocument;

/// \brief Lo que cita un documento lo decide su autor, que puede ser cualquiera: no puede sacar al
/// programa a la red, ni agotar la memoria, ni dejarlo bloqueado. Por aquí pasan el editor, la
/// vista previa de las páginas web y las exportaciones; Qt, por su cuenta, abre cualquier cosa.
namespace mdresource {

/// \brief La dirección de archivo de una ruta que Qt leería como tal: sin esquema (un documento sin
/// guardar no tiene dirección base) o con una unidad de Windows (`C:/x%231.png`). Las demás, igual.
QUrl located(const QUrl &url);

/// \brief ¿Es un archivo corriente, de este equipo y de un tamaño razonable? `/dev/zero` no se acaba
/// nunca, y los de `/proc`, que dicen medir cero, a veces tampoco.
///
/// Una ruta de red solo vale si es del mismo servidor que \p baseUrl, del que ya se ha leído el
/// propio documento.
bool canRead(const QUrl &url, const QUrl &baseUrl);

/// \brief ¿Hay que evitar que Qt intente abrirlo? No es lo mismo que no poder leerlo: una imagen que
/// falta no hace daño.
bool isForbidden(const QUrl &url, const QUrl &baseUrl);

/// \brief El recurso \p url (ya resuelto) para `QTextDocument::loadResource()`. Los SVG llegan
/// dibujados por `mdsvg`, que no abre otros archivos ni se queda colgado; en vez de lo que no se debe
/// leer llega `mdhtmlpage::blockedImage()`; nulo si falta, que así se vuelve a buscar la próxima vez,
/// o si no es un archivo ni va incrustado.
QVariant load(int type, const QUrl &url, const QUrl &baseUrl);

/// \brief Deja en \p clone las imágenes que Qt no debe cargar por su cuenta: un clon no pasa por
/// `loadResource()` del original.
void guardImages(QTextDocument *clone);

}  // namespace mdresource

#endif // LOCALRESOURCE_H
