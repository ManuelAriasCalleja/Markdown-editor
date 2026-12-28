#ifndef LINKTARGETS_H
#define LINKTARGETS_H

/// \file
/// \brief Destinos de enlaces e imágenes, y el texto alternativo de estas.

#include <QString>

class QTextDocument;

/// Qt escribe los destinos tal cual: el de `![foto](<mi foto.png>)` salía sin los `<>`, y al
/// reabrir ya no había imagen, sino ese texto. Y al leer inserta una imagen por cada trozo de su
/// texto alternativo: con un salto de línea o una cursiva dentro, salían tres.
namespace mdlink {

/// \brief Carga: deja en una pieza el texto alternativo de las imágenes, y pone a salvo las
/// direcciones de lo que busca fórmulas y subíndices. Va lo primero.
QString protect(const QString &markdown);

/// \brief Tras `setMarkdown`: repone lo que `protect` ha cambiado.
void render(QTextDocument *doc);

/// \brief Prepara los enlaces y las imágenes de `clone`, la copia que se va a serializar.
void escapeTargets(QTextDocument *clone);

}  // namespace mdlink

#endif  // LINKTARGETS_H
