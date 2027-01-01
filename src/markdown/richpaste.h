#ifndef RICHPASTE_H
#define RICHPASTE_H

/// \file
/// \brief Conversión del HTML del portapapeles a Markdown («Pegar como Markdown»).

#include <QString>

#include <functional>

class QMimeData;
class QTextBlock;
class QTextCursor;
class QTextDocument;

/// Conversión de texto enriquecido (HTML del portapapeles) a Markdown, para
/// «Pegar como Markdown»: en vez de incrustar el formato del origen (con todo el
/// ruido de estilos de navegadores/procesadores de texto), se normaliza a la
/// sintaxis Markdown que el documento sí sabe round-tripear.
namespace mdrichpaste {

/// Convierte un fragmento de HTML a Markdown. Pasa por un QTextDocument auxiliar
/// (`setHtml`) y serializa con la ruta canónica del proyecto
/// (`mdtable::documentMarkdown`), de modo que el resultado es el mismo subconjunto
/// de Markdown que produce el editor. Devuelve el Markdown sin el salto de línea
/// final que añade `toMarkdown()`. Función «pura» (sin GUI, testeable aislada).
/// \param prepare Lo que haya que cambiar en el documento ya leído, antes de escribirlo.
QString htmlToMarkdown(const QString &html,
                       const std::function<void(QTextDocument &)> &prepare = {});

/// En un documento leído de HTML: ¿es `block` una línea de un `<pre>`? ¿Y la primera?
bool isCode(const QTextBlock &block);
bool startsCode(const QTextBlock &block);

/// ¿Conviene pegar el texto plano aunque el origen ofrezca también HTML?
///
/// Quien copia un texto sin formato (un `.txt` en el navegador, un editor de código)
/// manda a menudo un HTML que es solo ese texto, y al leerlo se pierden los saltos de
/// línea (en HTML un salto suelto es un espacio) o cada línea acaba siendo código. Es así
/// cuando hay varias líneas y ni párrafos ni nada que Markdown sepa expresar.
bool prefersPlainText(const QMimeData *source);

/// ¿Lleva `source`, además de una imagen, un HTML con texto? Unas celdas de una hoja de cálculo se
/// ofrecen también como foto. El de una imagen copiada del navegador es solo su `<img>`.
bool prefersHtml(const QMimeData *source);

/// ¿Hay en `doc` algo que no cabe en la celda de una tabla? (otra tabla, una lista, código, una
/// cita, un título, una raya). Un texto de varios párrafos sí: al guardar se unen.
bool hasBlocks(const QTextDocument &doc);

/// Inserta el contenido de `doc` en una sola línea, con el formato de su texto. Una celda de Markdown
/// no puede llevar otra cosa: con una tabla dentro se estropeaban las dos al guardar.
void insertInline(QTextCursor &cursor, const QTextDocument &doc);

}  // namespace mdrichpaste

#endif  // RICHPASTE_H
