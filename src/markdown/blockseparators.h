#ifndef BLOCKSEPARATORS_H
#define BLOCKSEPARATORS_H

/// \file
/// \brief Separadores entre bloques que el escritor de Markdown de Qt juntaría al guardar.

#include <QString>

class QTextDocument;

/// El escritor de Qt cierra una valla de código cuando le toca escribir un párrafo que no es
/// código. Si lo siguiente es una tabla, la cierra dentro de la primera celda, y si es otro
/// bloque de código, no la cierra. Con una cita, le añade columnas a la tabla de detrás. Un
/// párrafo de relleno entre ambos lo evita, y también que se pierda la raya (`---`) con la
/// que acaba un documento o que quede mal cerrado el código con el que acaba. Se pone en la copia del documento que se va a
/// serializar y se quita del texto ya escrito.
namespace mdseparator {

/// \brief Pone los párrafos de relleno que hagan falta en `clone`, la copia desechable.
void insert(QTextDocument *clone);

/// \brief `QTextDocument::clone` saca de su lista (o de su cita, o de su bloque de código) el
/// primer párrafo si está vacío: lo devuelve a ella en `clone`, la copia recién hecha de `original`.
void restoreFirstItem(const QTextDocument *original, QTextDocument *clone);

/// \brief Quita del Markdown lo que han dejado los párrafos de relleno.
QString remove(const QString &markdown);

/// \brief Al leer una tabla detrás de una cita o de código, Qt mete un párrafo vacío en la
/// primera celda, que al guardar sale como una columna de más. Se quita tras `setMarkdown`.
void removeStrayCellBlocks(QTextDocument *doc);

/// \brief Carga: separa de su viñeta el código que va en la misma línea (`- ```c`). Qt daría
/// a los demás elementos el formato de este, y la lista entera se guardaba como código. En el
/// documento queda un elemento vacío con el código debajo.
QString protectItemCode(const QString &markdown);

/// \brief Deja en una las líneas en blanco seguidas dentro de un elemento de lista, al cargar y al
/// guardar. Con dos, el lector de Qt mira como si fuera un bloque lo que es una posición del
/// texto, y una de cada 256 veces da la lista por acabada: lo de detrás pasaba a ser código.
QString joinBlankLines(const QString &markdown);

/// \brief Tras `setMarkdown`: vacía esos elementos, y las celdas de `mdtablescan::fillEmptyCells`.
void clearItemFillers(QTextDocument *doc);

}  // namespace mdseparator

#endif  // BLOCKSEPARATORS_H
