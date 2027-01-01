#ifndef CODESCAN_H
#define CODESCAN_H

/// \file
/// \brief Cadenas y comentarios de una línea de un bloque de código (lógica pura).

#include <QList>
#include <QString>

#include "languageregistry.h"
#include "syntaxtoken.h"

namespace mdcodescan {

/// \brief Localiza las cadenas y los comentarios de `line` de una sola pasada: lo que empieza
/// antes manda, así que ni un `//` dentro de una cadena abre un comentario ni un apóstrofo
/// dentro de un comentario abre una cadena.
/// \param state lo que devolvió la línea anterior; 0 o negativo si no la hay.
/// \return lo que esta deja abierto: un `/*` o un texto de varias líneas; 0 si nada.
int scanLine(const QString &line, const LangSpec &spec, int state,
             QList<mdsyntax::Token> *tokens);

}  // namespace mdcodescan

#endif // CODESCAN_H
