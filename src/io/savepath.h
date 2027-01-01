#ifndef SAVEPATH_H
#define SAVEPATH_H

/// \file
/// \brief La extensión que falta en el nombre elegido para guardar o exportar.

#include <QString>

class QWidget;

namespace mdsavepath {

/// \brief `path` con la extensión `ext` si no lleva ninguna. Lo que va detrás de un punto solo
/// es una extensión si es `ext` o una de las del programa: en «Informe v1.5» es parte del
/// nombre. El diálogo de guardar pregunta
/// si se sobrescribe el nombre que se escribió, no el que queda al completarlo: si ese ya
/// existe, se pregunta aquí. Devuelve vacío si el usuario no quiere reemplazarlo.
QString withExtension(QWidget *parent, const QString &path, const QString &ext);

}  // namespace mdsavepath

#endif  // SAVEPATH_H
