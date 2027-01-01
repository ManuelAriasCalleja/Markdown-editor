#ifndef FIND_H
#define FIND_H

/// \file
/// \brief Lógica pura de búsqueda: todas las coincidencias y su ordinal («N de M»).

#include <QList>
#include <QString>
#include <QStringList>

namespace mdfind {

/// Una coincidencia: posición inicial y longitud (en caracteres del texto, que en un
/// QTextDocument se corresponden 1:1 con posiciones del documento).
struct Match
{
    int start = 0;
    int length = 0;
};

/// Todas las coincidencias de `needle` en `text`, en orden de aparición. `text` es el
/// `QTextDocument::toRawText()` del documento, que a diferencia de `toPlainText()` distingue
/// los bordes de las celdas: ninguna coincidencia los cruza. Camino
/// ÚNICO de coincidencias (lo usan el contador, el resaltado, la navegación y los
/// reemplazos):
/// - `useRegex`: `needle` es un patrón; si no, se busca literal (se escapa). Se aplica
///   línea a línea, salvo que nombre el salto (`\n`).
/// - `caseSensitive`: distingue mayúsculas/minúsculas.
/// - `wholeWord`: solo palabras completas (bordes de palabra Unicode); donde el término acaba
///   en un signo (`C++`) no hay borde que exigir.
/// Un espacio duro y uno normal son lo mismo, en `text` y en `needle`.
/// Las coincidencias vacías se ignoran (evita bucles). Patrón inválido → vacío.
/// Función pura (sin GUI), probada aislada.
QList<Match> findAll(const QString &text, const QString &needle, bool useRegex,
                     bool caseSensitive, bool wholeWord);

/// Lo que hay que poner en el sitio de cada coincidencia de `findAll`, en su mismo orden. Con
/// `useRegex`, `$1` y `\1` son lo capturado por el grupo 1 (y `$0`, todo); con una barra delante,
/// o si el patrón no tiene ese grupo, se quedan como están.
QStringList replacements(const QString &text, const QString &needle, bool useRegex,
                         bool caseSensitive, bool wholeWord, const QString &replacement);

/// Ordinal (1-based) de la coincidencia que EMPIEZA en `pos`, o 0 si ninguna
/// empieza ahí (p. ej. el cursor no está sobre una coincidencia). Sirve para el
/// «N de M» tras mover el cursor a una coincidencia (su selectionStart == start).
int matchOrdinal(const QList<Match> &matches, int pos);

/// Primera coincidencia que empieza en `pos` o después; si no la hay, da la vuelta y
/// devuelve la primera de todas. `matches`, ordenada y no vacía.
Match firstFrom(const QList<Match> &matches, int pos);
/// Lo mismo hacia atrás: la última que acaba en `pos` o antes o, si no la hay, la última.
Match lastBefore(const QList<Match> &matches, int pos);

/// Recoloca `matches` tras una edición del documento (`QTextDocument::contentsChange`). Las que
/// han perdido su texto se quedan con longitud 0.
void shift(QList<Match> &matches, int position, int removed, int added);

}  // namespace mdfind

#endif  // FIND_H
