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

/// \brief Los primeros `length` caracteres de `text`, o uno menos si el último queda partido:
/// medio carácter no es texto válido.
inline QStringView leftWhole(QStringView text, qsizetype length)
{
    QStringView piece = text.left(length);
    if (piece.size() < text.size() && !piece.isEmpty() && piece.last().isHighSurrogate())
        piece.chop(1);
    return piece;
}

/// \brief Lo que `re` reconoce justo en `at`, mirando como mucho `limit` caracteres.
///
/// Buscar en la línea entera la recorre cada vez (Qt valida todo el texto antes), y en un
/// archivo comprimido la línea es el archivo: un mega tardaba casi un minuto.
/// \return Longitud reconocida, o 0.
inline int matchAt(const QRegularExpression &re, const QString &line, qsizetype at,
                   qsizetype limit = 200)
{
    const QStringView piece = leftWhole(QStringView(line).mid(at), limit);
    const QRegularExpressionMatch m = re.matchView(
        piece, 0, QRegularExpression::NormalMatch, QRegularExpression::AnchorAtOffsetMatchOption);
    return m.hasMatch() ? int(m.capturedLength()) : 0;
}

}  // namespace mdsyntax

#endif // SYNTAXTOKEN_H
