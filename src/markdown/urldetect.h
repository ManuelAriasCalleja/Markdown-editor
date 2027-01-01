#ifndef URLDETECT_H
#define URLDETECT_H

/// \file
/// \brief Detección de URLs «pegables» para auto-enlazar al pegar sobre una selección.

#include <QList>
#include <QPair>
#include <QString>

/// Detección de URLs «pegables», para auto-enlazar al pegar sobre una selección.
namespace mdurl {

/// ¿`text` es una sola URL con esquema (http/https/ftp/mailto) y sin espacios?
/// Se exige esquema a propósito: sin él (p. ej. «www.ejemplo.com») el Markdown lo
/// tomaría por enlace relativo. Función pura, para poder probarla aislada.
bool looksLikeUrl(const QString &text);

/// Dónde están (posición y longitud) las direcciones escritas dentro de `text`: las que llevan
/// esquema o empiezan por `www.`, las que empiezan por un dominio y las de correo. Sin la puntuación de la frase que las siga.
QList<QPair<qsizetype, qsizetype>> addressesIn(const QString &text);

}  // namespace mdurl

#endif  // URLDETECT_H
