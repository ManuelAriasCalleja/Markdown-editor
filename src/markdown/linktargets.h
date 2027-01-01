#ifndef LINKTARGETS_H
#define LINKTARGETS_H

/// \file
/// \brief Destinos de enlaces e imágenes, y el texto alternativo de estas.

#include <QString>
#include <QStringList>
#include <QTextFormat>

class QTextCursor;
class QTextDocument;

/// Qt escribe los destinos tal cual: el de `![foto](<mi foto.png>)` salía sin los `<>`, y al
/// reabrir ya no había imagen, sino ese texto. Y al leer inserta una imagen por cada trozo de su
/// texto alternativo: con un salto de línea o una cursiva dentro, salían tres.
namespace mdlink {

/// \brief El texto de la imagen es el que se lee. Sin ella puede llevar entidades (`&copy;`), como en el
/// archivo.
constexpr int LiteralAltProperty = QTextFormat::UserProperty + 97;

/// \brief Carga: las definiciones que usa algún enlace, al principio del documento. Qt las quita de donde
/// estén, y con ellas el elemento de lista que solo tuviera eso o la separación con lo de al lado. Lo que
/// va pegado debajo de una queda como el párrafo que es. Va antes que `protect`.
QString gatherDefinitions(const QString &markdown);

/// \brief Distingue un enlace de otro al mismo sitio que tiene pegado delante. Para Qt serían uno.
constexpr int LinkIdProperty = QTextFormat::UserProperty + 98;

/// \brief Carga: deja en una pieza el texto alternativo de las imágenes, y pone a salvo las
/// direcciones de lo que busca fórmulas y subíndices. Va lo primero.
QString protect(const QString &markdown);

/// \brief Tras `setMarkdown`: repone lo que `protect` ha cambiado.
void render(QTextDocument *doc);

/// \brief De un formato, solo el enlace: su destino y su título. Vacío si no está en ninguno.
QTextCharFormat linkOnly(const QTextCharFormat &format);

/// \brief El mismo formato, fuera del enlace en el que estuviera.
QTextCharFormat withoutLink(const QTextCharFormat &format);

/// \brief Sin selección y en un enlace, o justo detrás, lo selecciona entero. Si no, el cursor tal cual.
QTextCursor wholeLink(const QTextCursor &cursor);

/// \brief El destino del primer enlace de la selección; vacío si no hay ninguno.
QString firstTarget(const QTextCursor &selection);

/// \brief Enlaza a `href` lo seleccionado, o le quita el enlace si está vacío. Lo que hay dentro
/// (fórmulas, imágenes, negritas) se queda como está. Los bloques de código y de HTML, también.
void setLink(const QTextCursor &selection, const QString &href);
/// \brief `format` con un enlace a `href`, o sin ninguno si está vacío.
QTextCharFormat linkedTo(const QTextCharFormat &format, const QString &href);

/// \brief Prepara los enlaces y las imágenes de `clone`, la copia que se va a serializar.
void escapeTargets(QTextDocument *clone);

/// \brief En `clone`, deja a cada enlace solo su destino y su título. Qt empieza otro enlace donde
/// cambia el formato, y uno con código dentro se guardaba partido en tres. Después de cambiar por
/// marcas el énfasis y el código, que van en el formato.
void unifyFormats(QTextDocument *clone);

/// \brief Al guardar: cambia las imágenes por texto (ver `mdhtml::placeholder`), dentro del enlace en el
/// que estén. Qt se olvida de ese enlace, escribe una sola de varias iguales y no escapa los títulos.
/// Va después de `escapeTargets`.
void replaceImages(QTextDocument *clone, QStringList &pieces);

/// \brief Lo mismo con las direcciones que son su propio texto: van entre `<>`, y ahí dentro una barra
/// es parte de la dirección. Va antes de `escapeTargets`.
void replaceAddresses(QTextDocument *clone, QStringList &pieces);

/// \brief Lo mismo con los enlaces sin texto (`[](#x)`), que en el documento son una marca como la de
/// las anclas. Va antes de `mdanchor::restoreSource`, que los dejaría en texto.
void replaceEmptyLinks(QTextDocument *clone, QStringList &pieces);

/// \brief El destino del enlace del fuente que toca `position`; vacío si no hay ninguno.
QString targetAt(const QString &markdown, qsizetype position);

}  // namespace mdlink

#endif  // LINKTARGETS_H
