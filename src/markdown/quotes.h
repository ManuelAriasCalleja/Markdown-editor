#ifndef QUOTES_H
#define QUOTES_H

/// \file
/// \brief Citas seguidas: que dos separadas por una línea en blanco no se unan en una.

#include <QString>
#include <QTextFormat>

class QTextBlock;
class QTextDocument;

/// Para Qt solo cuenta el nivel de cita de cada bloque: dos citas seguidas son una, y así las
/// escribe. Al cargar se pone entre ellas un párrafo marcado, que dice dónde acaba cada una, y los
/// bloques de las dos se quedan con un número. Al guardar se pone otro donde cambia el número.
namespace mdquote {

/// Números de las citas en las que está el bloque, de fuera adentro y separados por comas. Solo lo
/// llevan las que tenían otra al lado: una cita sin número es parte de la que tenga pegada.
constexpr int PathProperty = QTextFormat::UserProperty + 71;

/// \brief Si entre dos bloques seguidos acaba una cita y empieza otra, el nivel de la que contiene
/// a ambas (0, ninguna). Si no, -1.
int splitLevel(const QTextBlockFormat &before, const QTextBlockFormat &after);

/// \brief Al guardar, en la copia: si `after` está en otra cita que `before`, hace una de las dos, hasta el
/// nivel `quotes`.
void joinQuotes(const QTextBlock &before, const QTextBlock &after, int quotes);

/// Antes de `setMarkdown`: el párrafo marcado entre dos citas.
QString protect(const QString &markdown);

/// Tras `setMarkdown`, con el nivel de las tablas ya puesto: numera las citas y quita el párrafo.
void render(QTextDocument *doc);

/// Al guardar, en la copia y sobre su Markdown.
void insertSeparators(QTextDocument *clone);
QString removeSeparators(const QString &markdown);

}  // namespace mdquote

#endif  // QUOTES_H
