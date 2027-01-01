#ifndef LITERALESCAPES_H
#define LITERALESCAPES_H

/// \file
/// \brief Pone las barras de escape que hacen falta y Qt no escribe.

#include <QList>
#include <QPair>
#include <QString>
#include <QTextFormat>

class QTextBlock;
class QTextDocument;

/// Al leer, Qt deja solo el carácter escapado, y al escribir no siempre vuelve a poner la
/// barra: `\_así\_` volvía a disco como `_así_`, que es subrayado; `\> a`, como una cita; y
/// `> \[!NOTE]`, como una admonición. El carácter que venía escapado se marca al cargar y se
/// vuelve a escapar al guardar. Se añade además la de lo que se ha tecleado como texto y al
/// reabrir sería otra cosa: el `#` con el que acaba un título, la `|` de una celda, una entidad,
/// un enlace escrito a mano, dos asteriscos que se emparejan…
namespace mdescape {

/// \brief Marca el carácter que en el archivo llevaba una barra delante.
constexpr int LiteralMarkerProperty = QTextFormat::UserProperty + 51;

/// \brief ¿Empieza el bloque por un marcador de admonición escrito con barra?
bool hasLiteralMarker(const QTextBlock &block);

/// \brief Carga: señala los caracteres escapados. Después de proteger las fórmulas, que llevan
/// barras que no son de escape.
QString protect(const QString &markdown);

/// \brief Tras `setMarkdown`: cambia las señales por la propiedad del carácter.
void render(QTextDocument *doc);

/// \brief Quita la propiedad de los caracteres. Para exportar: solo sirve al guardar, y donde
/// cambia el formato un enlace sale partido en varios.
void clearMarks(QTextDocument *doc);

/// \brief Señala en `clone`, la copia que se va a serializar, dónde hace falta la barra. En `pieces`, los trozos
/// de `mdhtml::placeholder`: ahí están las definiciones, que pueden hacer un enlace de `[[a]][b]`.
void replaceWithSentinels(QTextDocument *clone, const QStringList &pieces);

/// \brief Señala en `clone`, con las demás marcas ya puestas, lo que va sin la barra que le pondría Qt: un enlace
/// de Obsidian (`[[Nota]]`, `![[foto.png]]`), el marcador de uno de sus avisos, una etiqueta (`#idea`)
/// o unos corchetes que no son un enlace (`[/]`, `[TOC]`, `^[nota]`). Aquí son texto con ella o sin
/// ella, pero allí dejarían de valer. `pieces`, como en `replaceWithSentinels`.
void markWikiSyntax(QTextDocument *clone, const QStringList &pieces);

/// \brief Quita esas barras, y las marcas.
QString unescapeWikiSyntax(const QString &markdown);

/// \brief Los enlaces de Obsidian que hay en una línea de Markdown: dónde empieza y dónde acaba cada uno.
QList<QPair<qsizetype, qsizetype>> wikiLinksIn(const QString &line);

/// \brief Quita la barra que Qt pone delante de cada `<`, salvo la que hace falta. Con ella, el
/// HTML del documento dejaría de serlo para los demás programas. Con las vallas ya en su sitio y
/// antes de las fórmulas y del código en línea, donde no hay nada que quitar.
QString unescapeTags(const QString &markdown);

/// \brief Pone las barras en el Markdown ya escrito.
QString restoreFromSentinels(const QString &markdown);

/// \brief El texto `text`, ajeno, para una celda de una tabla escrita a mano: con una barra delante de
/// lo que se leería como formato, como una etiqueta o como el final de la celda.
/// \param whole Es la celda entera: el signo que no tiene pareja en ella se queda como está.
QString literalCell(const QString &text, bool whole = true);

}  // namespace mdescape

#endif  // LITERALESCAPES_H
