#ifndef DATACHECK_H
#define DATACHECK_H

/// \file
/// \brief Comprobación de que un JSON o un XML está bien escrito (lógica pura).

#include <QString>

#include <optional>

#include "docformat.h"

namespace mdcheck {

/// \brief El primer error del texto. Lo que venga detrás puede ser consecuencia suya.
struct Problem {
    int position = 0;  ///< en el texto, siempre dentro de él (o al final)
    QString message;   ///< ya traducido
};

/// \brief Comprueba `text`; vacío si está bien, si no hay nada escrito o si el formato no
/// se comprueba.
///
/// El JSON lo analiza el propio programa: `QJsonDocument` señala mal el sitio y dice, por
/// ejemplo, que falta una llave cuando lo que falta es una coma.
std::optional<Problem> check(const QString &text, mdformat::Check what);

}  // namespace mdcheck

#endif // DATACHECK_H
