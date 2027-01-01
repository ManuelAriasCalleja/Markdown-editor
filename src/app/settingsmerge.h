#ifndef SETTINGSMERGE_H
#define SETTINGSMERGE_H

/// \file
/// \brief Unir una lista editada en un diálogo con lo que otra ventana haya guardado mientras tanto.

#include <QList>

namespace mdsettings {

/// \brief Las mismas altas, bajas y cambios que llevan de `before` a `edited`, hechos sobre
/// `current`, que es lo que hay guardado ahora. Lo cambiado en los dos sitios se queda dos veces:
/// sobra una, pero no se pierde ninguna.
template <typename T>
QList<T> merged(const QList<T> &before, const QList<T> &edited, const QList<T> &current)
{
    QList<T> result;
    for (const T &item : edited)
        if (!before.contains(item) || current.contains(item))  // si no, la quitó la otra ventana
            result << item;
    for (const T &item : current)
        if (!before.contains(item) && !result.contains(item))
            result << item;
    return result;
}

}  // namespace mdsettings

#endif  // SETTINGSMERGE_H
