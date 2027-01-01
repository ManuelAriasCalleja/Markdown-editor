#ifndef RAWHTML_H
#define RAWHTML_H

/// \file
/// \brief El HTML de un documento: se ve como texto y se guarda sin cambiarle nada.

#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QTextFormat>

class QTextBlock;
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

/// De cada línea, si es de un bloque de HTML.
QList<bool> blockLines(const QString &markdown, QList<bool> *starts = nullptr);
/// \brief Las mismas, sin las de las definiciones de enlace.
QList<bool> htmlLines(const QString &markdown);

/// Tras `setMarkdown`: los bloques de HTML, con su texto. Lo demás lo repone mdlink::render.
void render(QTextDocument *doc);

/// Dónde están (posición y longitud) las etiquetas y los comentarios de `text`, y el contenido de
/// un `<script>` o un `<style>`.
QList<QPair<qsizetype, qsizetype>> markupIn(const QString &text);

/// ¿Empezaría un bloque de HTML una línea con este texto, aunque siguiera a un párrafo?
bool opensBlock(const QString &text);

/// ¿Es `text` una etiqueta y nada más? Sola en la línea que empieza un párrafo, lo haría un bloque de HTML.
bool isLoneTag(QStringView text);

/// ¿Acaba en la línea `line` el bloque de HTML que empieza con `first`?
bool endsBlock(const QString &first, const QString &line);

/// ¿Es un ancla sola en su línea? La conserva mdanchor, y lo que lleva debajo es Markdown.
bool isLoneAnchor(const QString &text);

/// ¿Se guardará `block` como un bloque de HTML? Entonces solo su texto: ni formato, ni imágenes, ni
/// fórmulas.
bool isBlock(const QTextBlock &block);

/// ¿Son las líneas `lines`, las primeras de un párrafo, bloques de HTML que ya han acabado (un comentario)?
/// Entonces la que va detrás no continúa un texto.
bool isClosed(const QStringList &lines);

/// ¿Sigue siendo del bloque de HTML `block` lo que quede detrás de una línea nueva en `position`?
/// Entonces Intro no puede partirlo en dos párrafos: ninguno sería ya HTML.
bool breaksInside(const QTextBlock &block, int position);

/// ¿Son unas definiciones de enlace que no usa nadie (`[//]: # (un comentario)`)? Van en un bloque como
/// los de HTML, y no se exportan: en una página no se ven.
bool isDefinitions(const QTextBlock &block);
void removeDefinitions(QTextDocument *clone);

/// Al guardar, en la copia: cambian los bloques y las etiquetas por marcas, y los añaden a `pieces`.
void replaceBlocks(QTextDocument *clone, QStringList &pieces);
void replaceTags(QTextDocument *clone, QStringList &pieces);
/// Lo que abre un bloque que no se cierra en su párrafo (un comentario al que se le ha quitado el `-->`).
/// Se señala en la copia y, con el Markdown ya escrito, se escapa solo si al reabrir se
/// tragaría lo de debajo. `findOpenings` va antes de que una línea en
/// blanco parta el párrafo: después ya no se ve que lo cierra otra línea del mismo.
constexpr int OpeningProperty = QTextFormat::UserProperty + 77;
void findOpenings(QTextDocument *clone);
void markOpenings(QTextDocument *clone, QStringList &pieces);
QString escapeOpenings(const QString &markdown);
QString restoreFromSentinels(const QString &markdown, const QStringList &pieces);

/// La marca que ocupa el sitio del trozo número `index`. Sirve para cualquier texto que se tenga que
/// escribir tal cual.
QString placeholder(qsizetype index);

}  // namespace mdhtml

#endif  // RAWHTML_H
