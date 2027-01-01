#ifndef TYPOGRAPHY_H
#define TYPOGRAPHY_H

/// \file
/// \brief Pasada de tipografía del documento: ritmo de encabezados, espacio entre
///        párrafos, panel de bloque de código y cita tintada. Presentación pura (no
///        toca el Markdown ni el round-trip); se aplica al cargar.

#include <QBrush>
#include <QColor>
#include <QTextFormat>

class QTextDocument;
class QString;

namespace mdtypography {

/// Margen superior (px) del encabezado de nivel `level` (1..6). Más aire sobre los
/// encabezados grandes: da el «ritmo» vertical del que carece el render plano de Qt.
qreal headingTopMargin(int level);
/// Margen inferior (px) del encabezado de nivel `level` (1..6).
qreal headingBottomMargin(int level);
/// Margen inferior (px) de un párrafo de cuerpo (separación entre párrafos).
qreal paragraphBottomMargin();

/// Fondo translúcido del panel de bloque de código. Translúcido a propósito: compone
/// sobre cualquier tema (claro u oscuro) y sigue legible sin re-derivar el color al
/// cambiar de tema, así que basta aplicarlo al cargar (no en cada cambio de tema).
QColor codeBackground();
/// Fondo translúcido de una cita normal (más sutil que el del código).
QColor quoteBackground();

/// El tinte que le toca a una raya (`---`) de dentro de una cita o de un aviso. No puede ser su fondo:
/// Qt pinta la raya con él, y no se vería. Lo ponen y lo quitan apply() y styleFormats().
constexpr int RuleTintProperty = QTextFormat::UserProperty + 79;

/// El tinte de la cita o del aviso en el que está un bloque, también si es una raya.
QBrush tint(const QTextBlockFormat &format);

/// Color de la barra lateral de una cita, a partir del fondo del bloque y del color
/// del texto. Si el fondo es de acento (una admonición, no un gris neutro) devuelve
/// ese acento opaco (barra de «callout»); si es neutro o inválido (cita normal),
/// una barra derivada del texto, semitransparente. La pinta FocusEditor::paintEvent.
QColor quoteBarColor(const QColor &blockBackground, const QColor &textColor);

/// Aplica la tipografía a `doc` recorriendo sus bloques (encabezados, párrafos,
/// bloques de código y citas). Presentación pura: preserva isModified(); no toca las
/// tablas ni las citas que ya son admoniciones (ya tintadas por mdadmonition).
/// Idempotente: reaplicarla no cambia el resultado.
void apply(QTextDocument *doc);

/// \brief Pone a las tablas de `doc` su borde fino, de ese color. Presentación pura.
void frameTables(QTextDocument *doc, const QColor &color);

/// \brief El color del borde de las tablas en un papel o una página blanca.
QColor paperBorder();

/// \brief El aspecto que es de todo el documento, y no de un párrafo: el interlineado (en tanto por
/// ciento), el borde de las tablas y que las rayas citadas se vean. Cambia los formatos del documento
/// en su sitio, también los que guarda el historial: así no es un paso que deshacer, no impide rehacer
/// y vale para lo que vuelva al deshacer. No recoloca el texto; llamada desde `contentsChange`, Qt lo hace después.
/// \return true si ha cambiado algo.
bool styleFormats(QTextDocument *doc, int lineSpacing, const QColor &tableBorder);

/// \brief El mismo borde, puesto celda a celda: a la resolución de una impresora, el que lleva la tabla
/// sale doble. Solo para una copia que se va a imprimir.
void frameCells(QTextDocument *doc);

/// \brief El borde de las tablas, en el HTML de Qt, como lo entienden los demás programas.
void fixTableBorders(QString &html);

}  // namespace mdtypography

#endif  // TYPOGRAPHY_H
