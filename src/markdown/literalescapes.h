#ifndef LITERALESCAPES_H
#define LITERALESCAPES_H

/// \file
/// \brief Pone las barras de escape que hacen falta y Qt no escribe.

#include <QString>
#include <QTextFormat>

class QTextBlock;
class QTextDocument;

/// Al leer, Qt deja solo el carácter escapado, y al escribir no siempre vuelve a poner la
/// barra: `\_así\_` volvía a disco como `_así_`, que es subrayado; `\> a`, como una cita; y
/// `> \[!NOTE]`, como una admonición. El carácter que venía escapado se marca al cargar y se
/// vuelve a escapar al guardar. Se añade además la de lo que se ha tecleado como texto y al
/// reabrir sería otra cosa: el `#` con el que acaba un título, la `|` de una celda, una entidad,
/// un enlace escrito a mano, dos asteriscos que se emparejan…
namespace mdescape {

/// \brief Marca el carácter que en el archivo llevaba una barra delante.
constexpr int LiteralMarkerProperty = QTextFormat::UserProperty + 51;

/// \brief ¿Empieza el bloque por un marcador de admonición escrito con barra?
bool hasLiteralMarker(const QTextBlock &block);

/// \brief Carga: señala los caracteres escapados. Después de proteger las fórmulas, que llevan
/// barras que no son de escape.
QString protect(const QString &markdown);

/// \brief Tras `setMarkdown`: cambia las señales por la propiedad del carácter.
void render(QTextDocument *doc);

/// \brief Quita la propiedad de los caracteres. Para exportar: solo sirve al guardar, y donde
/// cambia el formato un enlace sale partido en varios.
void clearMarks(QTextDocument *doc);

/// \brief Señala en `clone`, la copia que se va a serializar, dónde hace falta la barra.
void replaceWithSentinels(QTextDocument *clone);

/// \brief Quita la barra que Qt pone delante de cada `<`, salvo la que hace falta. Con ella, el
/// HTML del documento dejaría de serlo para los demás programas. Con las vallas ya en su sitio y
/// antes de las fórmulas y del código en línea, donde no hay nada que quitar.
QString unescapeTags(const QString &markdown);

/// \brief Pone las barras en el Markdown ya escrito.
QString restoreFromSentinels(const QString &markdown);

}  // namespace mdescape

#endif  // LITERALESCAPES_H
