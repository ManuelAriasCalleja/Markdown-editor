#ifndef SYNTAXTOKEN_H
#define SYNTAXTOKEN_H

/// \file
/// \brief Trozo de una línea de código con su papel, común a todos los analizadores
/// léxicos de los documentos literales.

#include <QRegularExpression>
#include <QString>

namespace mdsyntax {

enum class Kind {
    Tag,        ///< etiqueta, selector, sección
    Attribute,  ///< atributo, clave, propiedad
    String,
    Comment,
    Entity,     ///< `&amp;`, `%param;`, ancla de YAML
    Number,
    Keyword,
};

struct Token {
    int start = 0;
    int length = 0;
    Kind kind = Kind::Tag;
};

/// \brief Lo que `re` reconoce justo en `at`, mirando como mucho `limit` caracteres.
///
/// Buscar en la línea entera la recorre cada vez (Qt valida todo el texto antes), y en un
/// archivo comprimido la línea es el archivo: un mega tardaba casi un minuto.
/// \return Longitud reconocida, o 0.
inline int matchAt(const QRegularExpression &re, const QString &line, qsizetype at,
                   qsizetype limit = 200)
{
    QStringView piece = QStringView(line).mid(at, limit);
    if (!piece.isEmpty() && piece.last().isHighSurrogate())
        piece.chop(1);  // medio carácter no es texto válido
    const QRegularExpressionMatch m = re.matchView(
        piece, 0, QRegularExpression::NormalMatch, QRegularExpression::AnchorAtOffsetMatchOption);
    return m.hasMatch() ? int(m.capturedLength()) : 0;
}

}  // namespace mdsyntax

#endif // SYNTAXTOKEN_H
