#ifndef TABLEEDIT_H
#define TABLEEDIT_H

/// \file
/// \brief Serialización canónica del documento a Markdown preservando la
///        alineación de columnas de las tablas.

#include <QList>
#include <QString>
#include <QTextFormat>
#include <Qt>

class QBrush;
class QTextBlock;
class QTextDocument;
class QTextTable;

/// Preservación de la alineación de columnas de las tablas Markdown.
///
/// QTextDocument::toMarkdown() de Qt NO emite los marcadores de alineación
/// (`:--`, `:-:`, `--:`): los lee al abrir (alinea las celdas) pero los descarta
/// al guardar. Para que la alineación sobreviva al round-trip, reinyectamos los
/// marcadores en las líneas separadoras a partir de la alineación real de las
/// celdas del documento. Toda la serialización canónica del documento pasa por
/// `documentMarkdown()`.
namespace mdtable {

/// Alineación horizontal de cada columna de cada tabla del documento, en orden de
/// aparición. Cada elemento es la lista de alineaciones (una por columna) de una
/// tabla. Solo se conservan los bits horizontales (AlignLeft/HCenter/Right).
QList<QList<Qt::Alignment>> columnAlignments(const QTextDocument *doc);

/// Reescribe las líneas separadoras de las tablas de `md` con el marcador de
/// alineación de cada columna, según `alignments` (en orden de aparición). Si el
/// nº de columnas no cuadra con una tabla, esa se deja intacta. Función pura.
QString injectAlignments(const QString &md,
                         const QList<QList<Qt::Alignment>> &alignments);

/// \brief En cuántos elementos de lista está la tabla. Qt la deja fuera de la lista, y sin esto lo que
/// hubiera detrás de ella en su elemento también salía al guardar.
constexpr int ListLevelProperty = QTextFormat::UserProperty + 77;
int listLevel(const QTextTable *table);
void setListLevel(QTextTable *table, int level);

/// Nivel de la cita en la que está la tabla (0, en ninguna). Lo llevan sus celdas.
int quoteLevel(const QTextTable *table);

/// Mete la tabla en una cita de nivel `level`, o la saca con 0.
void setQuoteLevel(QTextTable *table, int level);

/// Fondo de todas las celdas (el de la tabla no lo pinta Qt donde toca si hay margen).
void setBackground(QTextTable *table, const QBrush &brush);
QBrush background(const QTextTable *table);

/// Inserta una fila vacía en `row`, con la alineación y la cita de las que tiene al lado.
void insertRow(QTextTable *table, int row);

/// ¿Es el párrafo vacío que Qt pone detrás de una tabla? No ocupa sitio: se pinta a su lado.
bool isTableFiller(const QTextBlock &block);

/// Tras `setMarkdown`: aplica a las tablas lo que ha anotado `mdtablescan::protect`.
void applyMarks(QTextDocument *doc);

/// Markdown del documento con la alineación de las tablas preservada. Es la ruta
/// de serialización canónica del proyecto (reinyecta tablas, fórmulas y
/// admoniciones).
QString documentMarkdown(const QTextDocument *doc);

} // namespace mdtable

#endif // TABLEEDIT_H
