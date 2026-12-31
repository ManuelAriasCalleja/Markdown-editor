#ifndef MATHCLIPBOARD_H
#define MATHCLIPBOARD_H

/// \file
/// \brief Copiar y pegar fórmulas (y anclas de HTML) dentro del editor.

class QMimeData;
class QTextCursor;

/// Qt copia el texto como HTML, donde no cabe lo que distingue a una fórmula: se pegaba como un
/// `x2` cualquiera, y las que se dibujan en dos alturas no se pegaban. Aquí se añade a lo copiado
/// un formato propio con el mismo HTML, una marca en el sitio de cada fórmula y su TeX aparte. Las
/// anclas (`mdanchor`) van en él como su etiqueta, y al pegar vuelven a ser anclas.
namespace mdmath {

/// \brief Añade a \p data, lo que se ha copiado de \p selection, sus fórmulas. Si no tiene, no
/// hace nada. En el texto plano, el de los demás programas, quedan como `$tex$`.
void addFormulasTo(QMimeData *data, const QTextCursor &selection);

/// \brief Pega \p data en \p cursor si trae fórmulas, en un solo paso de deshacer.
/// \return false si no las trae: que lo pegue el editor como siempre.
bool pasteWithFormulas(QTextCursor &cursor, const QMimeData *data);

}  // namespace mdmath

#endif  // MATHCLIPBOARD_H
