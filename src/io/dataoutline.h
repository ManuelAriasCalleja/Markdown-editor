#ifndef DATAOUTLINE_H
#define DATAOUTLINE_H

/// \file
/// \brief Esquema de un archivo de datos: sus claves, secciones o elementos (lógica pura).

#include <QList>
#include <QString>

#include "docformat.h"
#include "outline.h"

/// \brief Se lee con tolerancia: mientras se escribe, el archivo está a medias casi siempre, y
/// el esquema no puede vaciarse por eso.
///
/// Un elemento de una lista no tiene nombre: se muestra su posición y, para distinguirlo, el
/// primer valor que lleve dentro (`[0] · Don Quijote`). En XML, su `id` o su `name`.
namespace mddataoutline {

struct Result {
    QList<OutlineHeading> items;  ///< `level` empieza en 1 y no da saltos
    bool partial = false;         ///< había demasiados: faltan los niveles más profundos
};

/// \brief ¿Tienen esquema los documentos de esta sintaxis?
bool supports(mdformat::Syntax syntax);
/// \brief Entradas de `text`, en orden.
Result outlineOf(const QString &text, mdformat::Syntax syntax);

/// \brief Cuántas entradas se dan como mucho.
constexpr int kMaxItems = 5000;

}  // namespace mddataoutline

#endif // DATAOUTLINE_H
