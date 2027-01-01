#ifndef EMPHASIS_H
#define EMPHASIS_H

/// \file
/// \brief Lee y escribe la negrita, la cursiva, el tachado y el subrayado.

#include <QString>
#include <QTextFormat>

class QTextBlock;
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

// De fuera adentro, cuando dos empiezan y acaban a la vez. Los de asterisco, fuera: junto a unos
// `~~` y a un signo (`~~**(`) no se sabría si abren o cierran.
constexpr int Bold = 1;
constexpr int Italic = 2;
constexpr int Strike = 4;
constexpr int Underline = 8;  ///< `_así_`: Qt lo lee como subrayado

/// \brief El énfasis que Markdown escribe para un formato (0, ninguno), en la forma en la que lo
/// guarda `StyleProperty`. En un encabezado, `heading`, la negrita propia no cuenta.
int styleOf(const QTextCharFormat &format, bool heading);

/// \brief Qué tiene a los lados una tira de marcas, de lo que depende lo que puede hacer.
struct Flanking {
    bool left = false;   ///< va pegada a lo que la sigue: puede abrir
    bool right = false;  ///< va pegada a lo de antes: puede cerrar
    bool afterPunctuation = false;
    bool beforePunctuation = false;
};

/// \brief Las reglas de CommonMark para la tira que va de `start` a `end` en `text`.
Flanking flanking(const QString &text, qsizetype start, qsizetype end);

/// \brief El énfasis del texto recién leído de `block` que tiene ese formato, para ponérselo a lo que Qt
/// inserta sin ninguno (una imagen).
QTextCharFormat importedStyle(const QTextCharFormat &format, const QTextBlock &block);

/// \brief Anota que un enlace está dentro de un `_…_`: su propio subrayado no lo dice.
void addUnderline(QTextDocument *doc, int start, int end);

/// \brief Carga: pone una marca delante de cada código en línea, y anota lo que Qt no entiende de los
/// `_`. La última de las protecciones.
QString protect(const QString &source);

/// \brief Tras `setMarkdown`, y antes de `mdlink::render`: pone la negrita de los `__`.
void renderStrong(QTextDocument *doc);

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
/// \param pieces Los trozos de `mdhtml::placeholder` que hay ya en la copia: sus etiquetas no se parten.
void replaceWithSentinels(QTextDocument *clone, const QStringList &pieces = {});

/// \brief Cambia en el Markdown ya escrito los centinelas por `**` / `*` / `_` / `~~`.
QString restoreFromSentinels(const QString &markdown);

}  // namespace mdemphasis

#endif  // EMPHASIS_H
