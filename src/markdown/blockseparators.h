#ifndef BLOCKSEPARATORS_H
#define BLOCKSEPARATORS_H

/// \file
/// \brief Separadores entre bloques que el escritor de Markdown de Qt juntaría al guardar.

#include <QString>
#include <QTextFormat>

class QTextBlock;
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

/// \brief `QTextDocument::clone` saca de su lista (o de su cita, o de su bloque de código, o de ser un título) el
/// primer párrafo si está vacío: lo devuelve a ella en `clone`, la copia recién hecha de `original`.
void restoreFirstItem(const QTextDocument *original, QTextDocument *clone);

/// \brief Quita `block`, sin que el siguiente pierda su formato. Entre dos tablas solo lo vacía: ahí hace
/// falta un párrafo. Devuelve el que queda en su sitio.
QTextBlock removeBlock(const QTextBlock &block);

/// \brief Guardado: quita los párrafos vacíos de las citas, como hace Qt con los de fuera de ellas. Los
/// escribía como líneas con un `>`, que al reabrir y guardar desaparecían. También los de fuera que parten
/// una lista citada, si lo de detrás está dentro de un elemento de antes.
void removeEmptyQuoted(QTextDocument *clone);

/// \brief Quita del Markdown lo que han dejado los párrafos de relleno.
QString remove(const QString &markdown);

/// \brief Al leer una tabla detrás de una cita o de código, Qt mete un párrafo vacío en la
/// primera celda, que al guardar sale como una columna de más. Se quita tras `setMarkdown`.
void removeStrayCellBlocks(QTextDocument *doc);

/// \brief Carga: separa de su viñeta el código que va en la misma línea (`- ```c`). Qt daría
/// a los demás elementos el formato de este, y la lista entera se guardaba como código. En el
/// documento queda un elemento vacío con el código debajo.
QString protectItemCode(const QString &markdown);

/// \brief Carga, antes que nada: lo mismo con la cita, la tabla o el código sangrado que va en la línea de
/// su viñeta (`- > a`). Qt metía en ella los demás elementos, y así las demás pasadas la ven como cualquiera.
QString splitItemBlocks(const QString &markdown);

/// \brief Guardado, en el texto ya terminado: los devuelve a la línea de su viñeta. Detrás de una
/// viñeta sola y una línea en blanco, para los demás programas estarían fuera del elemento.
QString joinItems(const QString &markdown);

/// \brief Deja en una las líneas en blanco seguidas dentro de un elemento de lista, al cargar y al
/// guardar. Con dos, el lector de Qt mira como si fuera un bloque lo que es una posición del
/// texto, y una de cada 256 veces da la lista por acabada: lo de detrás pasaba a ser código.
/// Tras el cierre de una valla basta una: con `afterFences` se quita también, que solo vale al cargar.
QString joinBlankLines(const QString &markdown, bool afterFences = false);

/// \brief Carga: una viñeta o un número sin nada detrás no interrumpen un párrafo, son texto suyo. Para
/// Qt sí, si llevan un espacio, y lo de alrededor pasaba a ser una lista. Se les quita.
QString trimLoneMarkers(const QString &markdown);

/// \brief Tras `setMarkdown`: vacía esos elementos, y las celdas de `mdtablescan::fillEmptyCells`.
void clearItemFillers(QTextDocument *doc);

}  // namespace mdseparator

#endif  // BLOCKSEPARATORS_H
