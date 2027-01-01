#ifndef XMLMARKUP_H
#define XMLMARKUP_H

/// \file
/// \brief Recorrido del marcado de un XML sin interpretarlo (lógica pura).

#include <QString>

namespace mdxml {

/// \brief Dónde acaba la etiqueta, comentario, CDATA, instrucción o DOCTYPE que empieza en
/// `start`; el final del texto si no se cierra.
qsizetype markupEnd(const QString &text, qsizetype start);

/// \brief El mismo texto, con las mismas posiciones, para leerlo con `QXmlStreamReader`: el
/// lector de Qt rechaza XML 1.1, que apenas se distingue de la 1.0. Lo demás queda igual.
QString asVersion10(const QString &text);

}  // namespace mdxml

#endif // XMLMARKUP_H
