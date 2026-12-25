#ifndef CODEEDIT_H
#define CODEEDIT_H

/// \file
/// \brief Ayudas al escribir código y datos: sangría, comentarios y signos emparejados.

#include <QChar>
#include <QString>

#include <optional>
#include <utility>

#include "docformat.h"

class QTextCursor;
class QTextDocument;

/// \brief Lógica pura sobre QTextCursor, para los documentos literales que no son prosa.
/// Lo que depende del lenguaje se decide con la sintaxis del catálogo (`mdformat`); con
/// `Syntax::None` (una extensión desconocida) solo se hace lo que vale para cualquiera.
/// Cada función es un único paso de deshacer.
namespace mdcode {

using mdformat::Syntax;

/// \brief Cómo se escribe un comentario. Sin `open`, el formato no los tiene.
struct Comment {
    QString open;
    QString close;      ///< vacío si el comentario acaba con la línea
    QString forbidden;  ///< lo que no puede haber dentro
};
/// \param suffix extensión del archivo: un `.ini` comenta con `;` y un `.toml` con `#`.
Comment commentFor(Syntax syntax, const QString &suffix);

/// \brief Lo que añade un nivel de sangría: la que ya use el documento o, si no se ve
/// ninguna, dos espacios; un tabulador si no se sabe qué es (podría ser un `.tsv`). En YAML,
/// siempre espacios.
QString indentUnit(const QTextDocument *document, Syntax syntax);

/// \brief Intro: conserva la sangría y la aumenta tras `{`, `[` o lo que abra un bloque de
/// YAML, cuyas listas además continúa.
void newLine(QTextCursor &cursor, Syntax syntax, const QString &unit);
/// \brief Tabulador: sangra las líneas seleccionadas o, sin ellas, avanza hasta el tope.
void indent(QTextCursor &cursor, const QString &unit);
/// \brief Mayús+Tabulador: quita un nivel a las líneas de la selección o a la del cursor.
void unindent(QTextCursor &cursor, const QString &unit);

/// \brief Comenta las líneas de la selección (o la del cursor), o las descomenta si ya lo
/// estaban.
/// \return false, sin tocar nada, si no se puede: ya hay un comentario dentro.
bool toggleComment(QTextCursor &cursor, const Comment &comment);

/// \brief Cierra solo `( [ { "` al teclearlo.
/// \return true si se ha ocupado del carácter.
bool typePair(QTextCursor &cursor, QChar typed);

/// \brief El signo `()[]{}` que toca el cursor y su pareja, sin contar los que estén en
/// cadenas o comentarios. Nada si no la tiene o queda demasiado lejos.
std::optional<std::pair<int, int>> matchingBrackets(const QTextDocument *document, int position,
                                                    Syntax syntax);

}  // namespace mdcode

#endif // CODEEDIT_H
