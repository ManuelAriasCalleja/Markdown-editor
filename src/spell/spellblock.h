#ifndef SPELLBLOCK_H
#define SPELLBLOCK_H

/// \file
/// \brief Qué palabras de un párrafo del documento se corrigen.

#include <QList>

#include "spellscan.h"

class QTextBlock;

namespace mdspell {

/// \brief Las palabras de un párrafo que hay que corregir; ninguna si es de código. Lo usan el
/// subrayado y el menú, que tienen que estar de acuerdo.
///
/// Se miran en el texto entero y no fragmento a fragmento: `sub**raya**do` es una palabra. No se
/// corrige lo que toca un código en línea, una fórmula o un enlace (`$n$ésimo`), ni lo que es
/// sintaxis: etiquetas de HTML, el rótulo de un aviso (`[!NOTE]`) o de una nota (`[^id]`) y los
/// atajos de símbolos (`:smile:`).
QList<Word> wordsIn(const QTextBlock &block);

}  // namespace mdspell

#endif  // SPELLBLOCK_H
