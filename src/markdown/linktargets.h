#ifndef LINKTARGETS_H
#define LINKTARGETS_H

/// \file
/// \brief Destinos de enlaces e imágenes, y el texto alternativo de estas.

#include <QString>
#include <QStringList>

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

/// \brief En `clone`, deja a cada enlace solo su destino y su título. Qt empieza otro enlace donde
/// cambia el formato, y uno con código dentro se guardaba partido en tres. Después de cambiar por
/// marcas el énfasis y el código, que van en el formato.
void unifyFormats(QTextDocument *clone);

/// \brief Al guardar: Qt escribe la imagen y se olvida del enlace en el que está. Las cambia por
/// texto, ya dentro del enlace (ver `mdhtml::placeholder`). Va después de `escapeTargets`.
void replaceLinkedImages(QTextDocument *clone, QStringList &pieces);

/// \brief El destino del enlace del fuente que toca `position`; vacío si no hay ninguno.
QString targetAt(const QString &markdown, qsizetype position);

}  // namespace mdlink

#endif  // LINKTARGETS_H
