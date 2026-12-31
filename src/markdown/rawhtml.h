#ifndef RAWHTML_H
#define RAWHTML_H

/// \file
/// \brief El HTML de un documento: se ve como texto y se guarda sin cambiarle nada.

#include <QString>
#include <QStringList>
#include <QTextFormat>

class QTextDocument;

/// Qt lee el HTML como texto corriente: descifra sus `&amp;`, convierte en enlaces las direcciones
/// de sus atributos, junta sus líneas y, al guardar, escapa sus signos. Ahí dentro una barra no es
/// un escape: cambiaba las direcciones y dejaba comentarios sin cerrar.
///
/// Al cargar, un bloque de HTML (según las reglas de CommonMark) pasa a ser un solo párrafo con sus
/// saltos de línea, y los signos de una etiqueta dentro de un texto se protegen. Al guardar, los dos
/// salen tal cual. Lo que en el archivo era texto (`&lt;br&gt;`) conserva una barra: `\<br>`.
namespace mdhtml {

/// El párrafo es un bloque de HTML. Deja de serlo si lo que se teclea ya no lo parece.
constexpr int BlockProperty = QTextFormat::UserProperty + 72;

/// Antes de `setMarkdown`, y antes que las demás.
QString protect(const QString &markdown);

/// Tras `setMarkdown`: los bloques de HTML, con su texto. Lo demás lo repone mdlink::render.
void render(QTextDocument *doc);

/// ¿Empezaría un bloque de HTML una línea con este texto, aunque siguiera a un párrafo?
bool opensBlock(const QString &text);

/// Al guardar, en la copia: cambian los bloques y las etiquetas por marcas, y los añaden a `pieces`.
void replaceBlocks(QTextDocument *clone, QStringList &pieces);
void replaceTags(QTextDocument *clone, QStringList &pieces);
QString restoreFromSentinels(const QString &markdown, const QStringList &pieces);

/// La marca que ocupa el sitio del trozo número `index`. Sirve para cualquier texto que se tenga que
/// escribir tal cual.
QString placeholder(qsizetype index);

}  // namespace mdhtml

#endif  // RAWHTML_H
