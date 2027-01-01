#ifndef MARKDOWNTIDY_H
#define MARKDOWNTIDY_H

/// \file
/// \brief Limpieza/normalización conservadora del texto Markdown
///        (acción «Limpiar Markdown»).

#include <QString>

/// Limpieza/normalización del texto Markdown (acción «Limpiar Markdown»). Puro y
/// deliberadamente conservador: NO toca los bloques de código (con valla o
/// sangrados), las fórmulas de varias líneas ni los bloques de HTML, preserva los
/// saltos de línea duros (2+ espacios al final) y los separadores temáticos / reglas (`---`, `***`, `* * *`). Sobre el resto:
///   - recorta los espacios finales,
///   - colapsa varias líneas en blanco seguidas en una sola,
///   - normaliza las viñetas a «- », salvo las de dos listas seguidas que solo se
///     distinguen por el signo, y sin descolocar lo que cuelgue de ellas, y el espacio tras los `#` de los encabezados,
///   - quita las líneas en blanco al principio y al final y deja un único salto
///     de línea final.
namespace mdtidy {

/// \brief Devuelve `markdown` normalizado según las reglas descritas arriba.
QString tidy(const QString &markdown);

} // namespace mdtidy

#endif // MARKDOWNTIDY_H
