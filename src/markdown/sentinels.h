#ifndef SENTINELS_H
#define SENTINELS_H

/// \file
/// \brief Caracteres centinela: marcas que viajan dentro del texto mientras pasa por el
/// lector y el escritor de Markdown de Qt, y que nunca llegan ni a la pantalla ni al disco.

#include <QChar>

/// Son *noncharacters* de Unicode (U+FDD0–U+FDEF), reservados para el uso interno de los
/// programas y que un texto no puede llevar. Antes eran del área de uso privado, que sí
/// aparece en textos reales (U+F8FF es el logotipo de Apple): se tomaban por marcas y se
/// guardaba otra cosa. Están todos aquí para que no se repita ninguno. U+FDD0 y U+FDD1 no se
/// pueden usar: QTextDocument marca con ellos el principio y el final de cada marco.
namespace mdsentinel {

/// \brief ¿Es uno de los dos de QTextDocument? Separan las celdas de una tabla, y la tabla de
/// lo que la rodea, en `toRawText()` y en `selectedText()`.
constexpr bool isFrameMark(QChar c)
{
    return c.unicode() == 0xFDD0 || c.unicode() == 0xFDD1;
}

// Super/subíndice (mdsupsub): envuelven el interior.
constexpr QChar kSupOpen(0xFDD2);
constexpr QChar kSupClose(0xFDD3);
constexpr QChar kSubOpen(0xFDD4);
constexpr QChar kSubClose(0xFDD5);

// Definición de nota al pie (mdfootnote): ocupa el sitio de los dos puntos.
constexpr QChar kFootnoteColon(0xFDD6);

// Fórmulas (mdmath). Al guardar, envuelven el índice de la fórmula en la tabla.
constexpr QChar kMathOpen(0xFDD7);
constexpr QChar kMathClose(0xFDD8);
constexpr QChar kMathNewline(0xFDD9);  ///< salto de línea dentro de una fórmula de bloque
constexpr QChar kMathSpan(0xFDDA);     ///< distingue la fórmula protegida del código `$x$`
constexpr QChar kMathJoint(0xFDEF);    ///< entre una fórmula y otra (o un código) pegados a ella

// Bloques de una lista (mdlistprefix): envuelven su número. Es la misma de antes, pero aquella
// solo existe mientras se abre un documento y esta mientras se guarda.
constexpr QChar kListBlock = kMathJoint;

// Énfasis dentro de un encabezado (mdemphasis).
constexpr QChar kBoldOpen(0xFDDB);
constexpr QChar kBoldClose(0xFDDC);
constexpr QChar kItalicOpen(0xFDDD);
constexpr QChar kItalicClose(0xFDDE);
constexpr QChar kStrikeOpen(0xFDDF);
constexpr QChar kStrikeClose(0xFDE0);
constexpr QChar kUnderlineOpen(0xFDEC);
constexpr QChar kUnderlineClose(0xFDED);

// Encabezados dentro de una lista o de una cita (mdnestedheading).
constexpr QChar kNestedHeading(0xFDE1);

// Bloques de código (mdcodeblock).
constexpr QChar kFenceStart(0xFDE3);  ///< está pegado al anterior
constexpr QChar kNoEscape = kFenceStart;  ///< al guardar, delante de un signo al que Qt no debe ponerle barra (mdescape)
constexpr QChar kFenceWidth(0xFDE4);  ///< detrás va lo larga que tiene que ser su valla
constexpr QChar kFenceLine(0xFDE5);   ///< línea de código que parece una valla
constexpr QChar kFenceEnd(0xFDEE);    ///< última línea del código

// Final de una celda de tabla (mdtable). Dentro de una celda no hay bloques de código.
constexpr QChar kCellEnd = kFenceEnd;

// Lo que Qt no lee de una tabla. Al cargar, en las celdas de la cabecera: delante de la primera,
// el nivel de cita más uno (con `kItemFiller`; uno solo es una celda vacía), y detrás de cada una,
// uno si va centrada y dos si va a la derecha. Al guardar, el nivel de cita delante de cada fila.
constexpr QChar kCellAlignment(0xFFFF);          // al guardar es `kWordGap`
constexpr QChar kTableDepth = kFenceEnd;        // detrás de las de cita, en cuántos elementos de lista está
constexpr QChar kQuotedRow = kFootnoteColon;     // aquella solo existe al cargar

// Avisos (mdadmonition), detrás del marcador. Al cargar es `kItemFiller`; al guardar, esta, que
// en las fórmulas solo existe al cargar. Cuántas van dice cómo se escribe: ver `admonitions.cpp`.
constexpr QChar kAdmonition = kMathSpan;

// Separación entre bloques (mdseparator).
constexpr QChar kBlockSeparator(0xFDE6);  ///< párrafo de relleno entre dos bloques
constexpr QChar kQuoteEnd = kMathNewline;  ///< entre dos citas, al guardar (en las fórmulas solo existe al cargar)
constexpr QChar kItemFiller(0xFDE7);      ///< elemento de lista que empieza por código, o celda vacía

// Código en línea que Qt no sabe escribir (mdcodespan): envuelven su índice en la tabla.
constexpr QChar kCodeOpen(0xFDE8);
constexpr QChar kCodeClose(0xFDE9);

// Párrafos que Qt parte en líneas (mdwrap). La segunda no es de ese bloque, que está
// lleno, pero es igual de imposible en un texto.
constexpr QChar kHardSpace(0xFDE2);  ///< un espacio que no es el corriente, por el que no se parte
constexpr QChar kWordGap(0xFFFF);    ///< detrás de cada espacio; dos, al final del párrafo

constexpr QChar kNotFirst(0xFFFE);   ///< delante de un signo que no empieza una línea, aunque a Qt se lo parezca

constexpr QChar kBackslash(0xFDEA);    ///< barra de escape que Qt perdería (mdescape)
constexpr QChar kOutlineMark(0xFDEB);  ///< señala cada encabezado al mover secciones (mdoutline)

/// \brief ¿Es una de estas marcas?
constexpr bool isMark(QChar c)
{
    return (c.unicode() >= 0xFDD0 && c.unicode() <= 0xFDEF) || c == kWordGap || c == kNotFirst;
}

}  // namespace mdsentinel

#endif  // SENTINELS_H
