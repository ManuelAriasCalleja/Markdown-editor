#ifndef SOURCESYNTAX_H
#define SOURCESYNTAX_H

/// \file
/// \brief Qué partes de un Markdown sin renderizar no son texto que se lea.

#include <QList>
#include <QString>

/// La tipografía cambia guiones, puntos y comillas. En la vista de código son además sintaxis: `---`
/// es una raya, `"` encierra el título de un enlace.
namespace mdsource {

/// \brief Un trozo que no es prosa: de `start` al carácter anterior a `end`.
struct Syntax {
    qsizetype start = 0;
    qsizetype end = 0;
    bool shown = false;  ///< deja algo a la vista (código, una fórmula): lo de al lado va pegado a eso
};

/// \brief El código, las fórmulas, las rayas, las separadoras de tabla, las etiquetas de HTML, los
/// destinos de los enlaces y lo escapado. Sin orden, y uno puede ir dentro de otro.
QList<Syntax> syntaxIn(const QString &markdown);

}  // namespace mdsource

#endif  // SOURCESYNTAX_H
