#ifndef HTMLSYNTAX_H
#define HTMLSYNTAX_H

/// \file
/// \brief Análisis léxico de HTML, XML y DTD, línea a línea, para el resaltado (lógica pura).

#include <QList>
#include <QString>

#include "syntaxtoken.h"

namespace mdhtmlsyntax {

using mdsyntax::Kind;
using mdsyntax::Token;

enum class Dialect {
    Html,  ///< el contenido de `<script>` y `<style>` no son etiquetas
    Xml,   ///< con `<![CDATA[…]]>`
    Dtd,   ///< como XML, y con sus palabras clave (`CDATA`, `#REQUIRED`) y `%entidades;`
};

/// \brief Trocea una línea. `state` es el valor que devolvió la anterior (0 o negativo
/// para la primera): un comentario, una etiqueta, un valor entre comillas y el contenido
/// de `<script>`/`<style>` pueden ocupar varias.
/// \return El estado con el que empieza la línea siguiente.
int scanLine(const QString &line, int state, QList<Token> *tokens,
             Dialect dialect = Dialect::Html);

}  // namespace mdhtmlsyntax

#endif // HTMLSYNTAX_H
