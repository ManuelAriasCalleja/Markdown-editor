#ifndef DATALAYOUT_H
#define DATALAYOUT_H

/// \file
/// \brief Dar formato a un JSON o un XML y compactarlo (lógica pura).

#include <QString>

#include <optional>

#include "docformat.h"

/// \brief Solo se cambia el espacio que hay ENTRE los signos; lo demás se copia tal cual.
/// Volver a escribir el archivo desde los datos ya leídos cambiaría los números, el orden de
/// las claves o las entidades.
///
/// En XML el espacio puede ser contenido, así que se deja como está el interior de los
/// elementos que mezclan texto y etiquetas, de los que solo tienen texto, de los que piden
/// `xml:space="preserve"`, de los párrafos de un SVG o de XHTML y de los que separan sus
/// hijos con espacios en la misma línea (`<b>uno</b> <i>dos</i>`).
namespace mdlayout {

/// \brief ¿Se puede dar formato a estos documentos? A una página web no: entre sus etiquetas,
/// un espacio se ve.
bool supports(const mdformat::Format &format);

/// \brief Una línea por elemento, sangradas con `unit`. El texto tiene que haber pasado
/// `mdcheck::check`.
/// \return nada si, por anidado, el resultado sería desmesurado.
std::optional<QString> pretty(const QString &text, mdformat::Check kind, const QString &unit);
/// \brief Sin los espacios ni los saltos de línea que no hacen falta. Mismas condiciones.
QString compact(const QString &text, mdformat::Check kind);

/// \brief Dónde queda en `to` lo que en `from` estaba en `position`, si solo cambian los
/// espacios.
int samePlace(const QString &from, int position, const QString &to);

}  // namespace mdlayout

#endif // DATALAYOUT_H
