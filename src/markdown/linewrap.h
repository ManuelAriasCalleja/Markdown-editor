#ifndef LINEWRAP_H
#define LINEWRAP_H

/// \file
/// \brief Repara los saltos de línea que `toMarkdown` mete en los párrafos largos.

#include <QString>

#include "listprefix.h"

class QTextDocument;

/// El escritor de Qt parte los párrafos a 80 columnas, y no se puede evitar. Lo normal es que
/// cambie un espacio por un salto, que en Markdown es lo mismo; pero donde cambia el formato
/// salta sin que hubiera espacio, y también dentro de una palabra larga: al reabrir aparecían
/// espacios nuevos (`` `a` , b``), y una cursiva que se abría justo ahí dejaba de serlo. Un
/// espacio duro en el sitio del salto se perdía, y una línea que quedara empezando por `- ` o
/// `1. ` se volvía una lista.
///
/// Se marca cada espacio y el final de cada párrafo, y con eso se sabe después qué era cada
/// salto. Se quitan todos y se vuelven a poner al final, con las mismas 80 columnas, donde no
/// cambian nada.
namespace mdwrap {

/// \brief Pone las marcas en `clone`, la copia que se va a serializar. Va lo último: lo que ya
/// son marcas (código, fórmulas) no se parte.
/// \return Los espacios que no son el corriente, en orden; los necesita `remove`.
QString insert(QTextDocument *clone);

/// \brief Deja en una línea cada párrafo del Markdown ya escrito. De paso pone a los bloques de
/// `lists` su prefijo: aquí se sabe qué líneas son de cada uno.
QString remove(const QString &markdown, const QString &hardSpaces,
               const mdlistprefix::Blocks &lists = {});

/// \brief Parte los párrafos largos y quita las últimas marcas. Va lo último, con el texto
/// definitivo.
QString wrap(const QString &markdown);

}  // namespace mdwrap

#endif  // LINEWRAP_H
