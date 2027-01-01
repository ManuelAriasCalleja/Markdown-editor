#ifndef SELECTIONTEXT_H
#define SELECTIONTEXT_H

/// \file
/// \brief Cambiar el texto seleccionado, u ordenar sus líneas, sin perder lo que no es texto.

#include <QList>
#include <QString>

#include <functional>

#include "sourcesyntax.h"

class QTextBlock;
class QTextCursor;

/// `QTextCursor::insertText(selectedText())` da a todo el texto el formato de lo último que había:
/// se perdían enlaces, imágenes y negritas y, si lo último era una fórmula, el párrafo entero se
/// guardaba como esa fórmula. Aquí cada trozo conserva el suyo.
namespace mdselection {

/// Qué hacer con el código (en línea, en bloque o HTML, también las etiquetas sueltas) y con las
/// direcciones a la vista de la selección.
enum class Code { Change, Keep };

/// \brief Pasa por `change` el texto seleccionado (también si son celdas), párrafo a párrafo. No toca
/// las fórmulas ni los objetos. La selección se queda sobre lo mismo.
/// \param syntax En la vista de código, con `Code::Keep`, lo que tampoco se toca: las posiciones son las
/// del documento.
void transform(QTextCursor &cursor, const std::function<QString(const QString &)> &change,
               Code code, const QList<mdsource::Syntax> &syntax = {});

/// \brief Ordena alfabéticamente los párrafos que toca la selección, cada uno con su formato y con lo
/// que cuelga de él si es de una lista. \return false, sin tocar nada, si hay una tabla por medio.
bool sortLines(QTextCursor &cursor);

/// \brief ¿Es `b` de lo que cuelga de un elemento de nivel `level` que está en `quotes` citas? Qt no
/// anida las listas en el documento: se saca de los niveles.
bool belongsTo(const QTextBlock &b, int level, int quotes);

}  // namespace mdselection

#endif  // SELECTIONTEXT_H
