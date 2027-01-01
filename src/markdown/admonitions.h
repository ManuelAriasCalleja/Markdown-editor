#ifndef ADMONITIONS_H
#define ADMONITIONS_H

/// \file
/// \brief Admoniciones / «callouts» estilo GitHub: detección de marcadores
///        `[!NOTE]`/`[!TIP]`/… y estilo de «callout» sobre el documento.

#include <QColor>
#include <QList>
#include <QString>
#include <QTextFormat>

class QTextBlock;
class QTextDocument;

/// Admoniciones / «callouts» estilo GitHub: una cita cuya primera línea es un
/// marcador `[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]` o `[!CAUTION]`.
///
/// Para Qt es una cita normal, y hace dos cosas que la estropean: junta el marcador con el texto de
/// la línea de debajo, y une dos avisos seguidos en una sola cita. GitHub ya no los reconocería.
/// `protect` separa el marcador al cargar y anota cómo venía, `applyMarks` lo pasa al bloque, y al
/// guardar `markBlocks` y `restoreLines` lo escriben igual. Además, el módulo da el estilo de
/// «callout» y el esqueleto que inserta el menú.
namespace mdadmonition {

/// Cómo estaba escrito el marcador, en su bloque (combinación de `Layout`).
constexpr int LayoutProperty = QTextFormat::UserProperty + 70;
enum Layout {
    Tight = 1,        ///< el texto va en la línea de debajo, sin una en blanco
    InsideQuote = 2,  ///< no empieza la cita: va detrás de otra cosa de la misma
};

/// Antes de `setMarkdown`, y antes que lo que mire dónde acaba un párrafo: deja cada marcador en uno propio.
QString protect(const QString &markdown);

/// Tras `setMarkdown`: guarda en cada bloque lo que ha anotado `protect`.
void applyMarks(QTextDocument *doc);

/// Al guardar: marca en la copia los marcadores, y sobre el Markdown pone o quita las líneas en
/// blanco que piden.
void markBlocks(QTextDocument *clone);
QString restoreLines(const QString &markdown);

/// Al guardar, con el código sangrado ya aparte: que `unescapeMarkers` no toque un `\[!NOTE]` del código.
/// La marca que pone la quita `restoreLines`.
void protectCode(QTextDocument *clone);

/// Un tipo de admonición reconocido.
struct Type {
    QString keyword;  ///< marcador canónico en mayúsculas, p. ej. "NOTE"
    QColor accent;    ///< color del título y del tinte de fondo
};

/// Los cinco tipos reconocidos, en orden de menú.
const QList<Type> &types();

/// Si la primera línea de `blockText` es exactamente un marcador `[!TIPO]` (admite
/// espacios alrededor y cualquier combinación de mayúsculas/minúsculas), devuelve
/// el keyword canónico en mayúsculas; si no, "".
QString markerKeyword(const QString &blockText);

/// ¿Es `line`, sin sus `>`, el título de un aviso que GitHub no tiene, pero Obsidian sí (`[!info]- Título`)?
/// Aquí es texto, pero se guarda como venía: allí el título acaba con su línea.
bool isForeignTitle(const QString &line);

/// ¿Es ese bloque el marcador de un aviso? No, si es código o si lleva la barra que lo hace texto.
bool isMarker(const QTextBlock &block);

/// Color de acento de un keyword (devuelto por markerKeyword), o un color por
/// defecto si no se reconoce.
QColor accentFor(const QString &keyword);

/// El color del título de un aviso para que se lea sobre su fondo (el acento, translúcido) en una
/// página de color `page`: el acento, aclarado u oscurecido lo que haga falta.
QColor titleColor(const QString &keyword, const QColor &page);

/// El Markdown de un esqueleto de admonición del tipo dado, listo para insertar:
///   > [!TIPO]
///   >
///   > (contenido)
QString skeleton(const QString &keyword);

/// Da estilo de «callout» a todas las citas del documento que empiezan por un
/// marcador. No cambia ningún texto (idempotente, seguro para el round-trip).
void renderAdmonitionsInDocument(QTextDocument *doc);

/// `QTextDocument::toMarkdown()` escapa el corchete del marcador (`> \[!NOTE]`),
/// lo que GitHub ya no reconoce como admonición. Esta función deshace ese escape
/// en las líneas de cita (`> [!NOTE]`). La aplica la serialización canónica
/// (`mdtable::documentMarkdown`) sobre la salida de `toMarkdown`. Función pura.
QString unescapeMarkers(const QString &markdown);

}  // namespace mdadmonition

#endif  // ADMONITIONS_H
