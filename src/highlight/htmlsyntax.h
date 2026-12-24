#ifndef HTMLSYNTAX_H
#define HTMLSYNTAX_H

/// \file
/// \brief Análisis léxico de HTML, línea a línea, para el resaltado (lógica pura).

#include <QList>
#include <QString>

namespace mdhtmlsyntax {

enum class Kind { Tag, Attribute, String, Comment, Entity };

struct Token {
    int start = 0;
    int length = 0;
    Kind kind = Kind::Tag;
};

/// \brief Trocea una línea. `state` es el valor que devolvió la anterior (0 o negativo
/// para la primera): un comentario, una etiqueta, un valor entre comillas y el contenido
/// de `<script>`/`<style>` pueden ocupar varias.
/// \return El estado con el que empieza la línea siguiente.
int scanLine(const QString &line, int state, QList<Token> *tokens);

}  // namespace mdhtmlsyntax

#endif // HTMLSYNTAX_H
