#ifndef EMPHASIS_H
#define EMPHASIS_H

/// \file
/// \brief Lee y escribe la negrita, la cursiva, el tachado y el subrayado.

#include <QString>
#include <QTextFormat>

class QTextDocument;

/// Qt lee bien casi todo el énfasis, pero lo escribe mal, y se perdía al guardar:
/// - en un encabezado no lo escribe;
/// - anidado, cierra las marcas en el orden en que las abrió (`**a _b**_`), y si el tramo acaba
///   en un espacio las deja donde no valen (`` **a **`b` ``): al reabrir eran asteriscos;
/// - al código le quita el énfasis ya al leer (`` **`a`** ``);
/// - un énfasis sobre parte de un enlace lo parte en dos enlaces.
///
/// Por eso no lo escribe él: al guardar se cambia por centinelas en todos los bloques, y al
/// cargar se marca el código para saber qué énfasis llevaba.
namespace mdemphasis {

/// Marca de carga: el run venía en **negrita** en el Markdown fuente, no la hereda del
/// encabezado. La pone `markExplicitBold` y la lee `replaceWithSentinels`.
constexpr int ExplicitBoldProperty = QTextFormat::UserProperty + 40;

/// Lo que lleva encima una fórmula, que no puede usar el formato: su cursiva es de ser fórmula.
constexpr int StyleProperty = QTextFormat::UserProperty + 41;

/// \brief El énfasis que Markdown escribe para un formato (0, ninguno), en la forma en la que lo
/// guarda `StyleProperty`. En un encabezado, `heading`, la negrita propia no cuenta.
int styleOf(const QTextCharFormat &format, bool heading);

/// \brief Anota que un enlace está dentro de un `_…_`: su propio subrayado no lo dice.
void addUnderline(QTextDocument *doc, int start, int end);

/// \brief Carga: pone una marca delante de cada código en línea. La última de las protecciones.
QString protect(const QString &source);

/// \brief Tras `setMarkdown`: quita esas marcas y da al código el énfasis que tenía la suya.
void render(QTextDocument *doc);

/// Carga: anota con `ExplicitBoldProperty` los runs de encabezado que están en negrita
/// por el `**` del fuente y no por ser encabezado.
///
/// Los distingue por el tamaño: Qt le pone `FontSizeAdjustment` (el paso del nivel, y
/// lo pone en los seis niveles, también el 0 del h4) al run estructural del encabezado,
/// pero no al span de énfasis. Hay que llamarla ANTES de `repairHeadingRuns`, que
/// repone ese ajuste —y la negrita— en TODOS los fragmentos y borra la pista; por eso
/// la llama esa misma función, y no el pipeline. Idempotente.
void markExplicitBold(QTextDocument *doc);

/// \brief En `clone`, la copia que se va a serializar, cambia el énfasis por centinelas bien
/// anidados. Lo que Markdown no puede decir se recorta sin tocar el texto: los espacios y los
/// signos de los extremos (`**«x»**y` no es negrita) o el subrayado de media palabra.
void replaceWithSentinels(QTextDocument *clone);

/// \brief Cambia en el Markdown ya escrito los centinelas por `**` / `*` / `_` / `~~`.
QString restoreFromSentinels(const QString &markdown);

}  // namespace mdemphasis

#endif  // EMPHASIS_H
