#ifndef HITTEST_H
#define HITTEST_H

/// \file
/// \brief Saber si un punto del editor cae encima de unos caracteres.

#include <QPoint>

class QTextEdit;

/// \brief `QTextEdit::cursorForPosition` da la posición más cercana, aunque el punto esté en el hueco de la
/// derecha de la línea.
namespace mdhit {

/// \brief ¿Está `point` (del viewport) sobre alguno de los caracteres `start`..`end` (sin incluirlo)?
bool covers(const QTextEdit *editor, int start, int end, const QPoint &point);

}  // namespace mdhit

#endif  // HITTEST_H
