#ifndef XMLMARKUP_H
#define XMLMARKUP_H

/// \file
/// \brief Recorrido del marcado de un XML sin interpretarlo (lógica pura).

#include <QString>

namespace mdxml {

/// \brief Dónde acaba la etiqueta, comentario, CDATA, instrucción o DOCTYPE que empieza en
/// `start`; el final del texto si no se cierra.
qsizetype markupEnd(const QString &text, qsizetype start);

}  // namespace mdxml

#endif // XMLMARKUP_H
