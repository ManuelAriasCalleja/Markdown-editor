#ifndef DIAGRAMDOC_H
#define DIAGRAMDOC_H

/// \file
/// \brief Integración de los diagramas en el QTextDocument: bloques de previsualización marcados.

#include <QTextFormat>

class QTextBlock;
class QTextDocument;

/// Integración de los diagramas en el QTextDocument: las imágenes de
/// previsualización (opción «imagen bajo el bloque») viven en bloques propios
/// MARCADOS como presentación, para poder quitarlas antes de serializar. Así el
/// round-trip Markdown no las ve (ni `isModified`, ni la vista de fuente, ni el
/// guardado), porque todo pasa por `mdtable::documentMarkdown`, que llama aquí.
namespace mddiagram {

/// Propiedades del QTextBlockFormat del bloque de previsualización:
///   PreviewBlockProperty  (bool)   — marca el bloque como preview (presentación).
///   PreviewSourceProperty (QString)— hash de la fuente que representa, para saber
///                                     si la imagen está al día sin re-renderizar.
constexpr int PreviewBlockProperty  = QTextFormat::UserProperty + 30;
constexpr int PreviewSourceProperty = QTextFormat::UserProperty + 31;
/// true si el bloque de preview es un MARCADOR de texto («instala plantuml…»)
/// en vez de la imagen renderizada. Distingue ambos para reemplazar el marcador
/// por la imagen cuando la herramienta aparece.
constexpr int PreviewPlaceholderProperty = QTextFormat::UserProperty + 32;

/// El texto del marcador, para distinguirlo de lo que se haya escrito a su lado.
constexpr int PreviewTextProperty = QTextFormat::UserProperty + 33;

/// En los caracteres del marcador: así se reconocen aunque le falte alguno.
constexpr int PreviewCharProperty = QTextFormat::UserProperty + 34;

/// Cómo empieza el nombre de la imagen de una preview.
inline constexpr char kPreviewImageScheme[] = "diagram://";

/// ¿Es el bloque de una preview?
bool isPreview(const QTextBlock &block);

/// ¿Es de la imagen o del marcador, y no algo escrito a su lado?
bool isPreviewContent(const QTextCharFormat &format);

/// ¿Empieza o acaba en una preview ese tramo del documento?
bool touchesPreview(const QTextDocument *doc, int start, int end);

/// El formato de lo que se escribe detrás de una preview, o en lugar de un bloque de código: sigue en
/// la lista o en la cita del código.
QTextBlockFormat paragraphAfter(const QTextBlock &block);

/// Quita una preview. Lo que el usuario haya escrito en su bloque se queda, como un párrafo.
void removePreview(const QTextBlock &block);

/// Borra del documento todos los bloques de previsualización. Lo llama
/// `documentMarkdown` sobre su clon antes de `toMarkdown`, así que las imágenes de
/// diagrama nunca llegan al Markdown.
void removePreviewBlocks(QTextDocument *doc);

/// ¿Es un marcador («instala plantuml…»), y no la imagen de un diagrama?
bool isPlaceholder(const QTextBlock &block);

/// Marca en `clone`, recién copiado de `doc`, las previews que en `doc` están ocultas (las que repone
/// el historial con la previsualización apagada), que `clone()` no lo copia. Así
/// `removePlaceholders` se las lleva. Devuelve si había alguna; sin `clone`, solo lo dice.
bool markHiddenPreviews(const QTextDocument *doc, QTextDocument *clone = nullptr);

/// Borra solo los marcadores. Es lo que hace falta al exportar: son para quien edita, pero la
/// imagen de un diagrama sí va en lo exportado.
void removePlaceholders(QTextDocument *doc);

} // namespace mddiagram

#endif // DIAGRAMDOC_H
