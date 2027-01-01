#ifndef INPUTRULES_H
#define INPUTRULES_H

/// \file
/// \brief Reglas de entrada: reconocer un marcador Markdown de bloque recién tecleado.

#include <QChar>
#include <QString>

namespace mdinputrules {

/// Tipo de transformación de bloque que dispara un marcador tecleado.
enum class Kind { None, Heading, Quote, BulletList, NumberedList, Task };

/// Regla a aplicar; `level` (1..6) solo se usa con Heading, y `number` y `suffix`, con NumberedList.
struct Rule
{
    Kind kind = Kind::None;
    int level = 0;
    int number = 1;                   ///< en el que empieza la lista
    QChar suffix = QLatin1Char('.');  ///< el signo que lo sigue: `.` o `)`
    bool done = false;                ///< con Task, si la casilla está marcada
};

/// A partir del texto del bloque DESDE SU INICIO hasta el cursor (lo que precede al
/// espacio que se acaba de teclear), devuelve la regla si ese texto es exactamente un
/// marcador de bloque: `#`…`######`, `>`, `-`/`*`/`+`, o `N.`/`N)` (hasta nueve cifras,
/// como en Markdown). También la casilla de una tarea, `[ ]` o `[x]`, que solo lo es al principio de
/// un elemento de lista. Si no, None.
/// Función pura (sin GUI), probada aislada.
Rule ruleForPrefix(const QString &beforeCursor);

}  // namespace mdinputrules

#endif  // INPUTRULES_H
