#ifndef HARDBREAKS_H
#define HARDBREAKS_H

/// \file
/// \brief Los saltos de línea dentro de un párrafo: dos espacios, o una barra, al final de la línea.

#include <QString>
#include <QTextFormat>

class QTextDocument;

/// Qt lee un salto forzado como el final del párrafo: en una lista era otra viñeta. Y el que lleva el
/// documento (Mayús+Intro, un U+2028) lo escribe como un salto simple, que en Markdown no es nada.
///
/// Al cargar, una señal lo lleva hasta el documento, donde es un U+2028. Al guardar es una marca que
/// `mdwrap::wrap` cambia por el salto, porque es quien sabe con qué prefijo sigue la línea.
namespace mdhardbreak {

/// El salto venía escrito con una barra. Sin ella, con dos espacios.
constexpr int BackslashProperty = QTextFormat::UserProperty + 75;

/// Es el que hay detrás del título de un aviso de Obsidian, que para Markdown no es un salto: se escribe sin más.
constexpr int TitleProperty = QTextFormat::UserProperty + 76;

/// Antes de `setMarkdown`, y después de las demás.
QString protect(const QString &markdown);

/// Tras `setMarkdown`, y antes que mdlink::render, que borra las señales.
void render(QTextDocument *doc);

/// Al guardar, en la copia y antes que nada: quita los saltos que Markdown no admite (en un
/// encabezado o una celda, varios seguidos, al principio o al final de un párrafo).
void normalize(QTextDocument *clone);

/// Al guardar, en la copia: los cambia por marcas. Va después del énfasis, para el que son espacios.
void replaceWithSentinels(QTextDocument *clone);

/// Dónde está la primera marca de `line` desde `from`, o -1. `written` es lo que va en su sitio,
/// con el salto de línea.
qsizetype next(const QString &line, qsizetype from, QString *written);

/// ¿Es la línea solo un signo que, con un espacio o nada detrás, abre un bloque? (`-`, `1.`, `#`,
/// `---`). También dentro de un elemento de lista. Un `=` solo lo es si `below` un párrafo.
bool isLoneSign(const QString &line, bool below);

/// Detrás de una línea de un párrafo, ¿sigue siendo de él aunque empiece como un elemento de lista?
/// Uno vacío, o con un número que no sea el 1, no puede interrumpirlo.
bool staysInParagraph(const QString &line);

/// Pone `text` delante de cada marca de `line`.
QString insertBeforeMarks(const QString &line, const QString &text);

/// Lo que ocupa una marca.
constexpr int kMarkLength = 3;

}  // namespace mdhardbreak

#endif  // HARDBREAKS_H
