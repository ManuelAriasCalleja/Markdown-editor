#ifndef HTMLENTITIES_H
#define HTMLENTITIES_H

/// \file
/// \brief Los caracteres que HTML y Markdown escriben por su nombre o su número (`&rarr;`).

#include <QString>

namespace mdentity {

/// \brief Lo que vale `name`, lo que va entre el `&` y el `;`: un nombre de HTML5, `#169` o `#xa9`.
/// Vacío si no es ninguno.
QString decoded(QStringView name);

/// \brief El texto, ya en Markdown, con una barra delante de cada `&` que abriría uno de ellos.
QString escaped(const QString &markdown);

}  // namespace mdentity

#endif  // HTMLENTITIES_H
