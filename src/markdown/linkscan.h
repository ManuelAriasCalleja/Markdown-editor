#ifndef LINKSCAN_H
#define LINKSCAN_H

/// \file
/// \brief Dónde están los enlaces y las imágenes de un texto en Markdown.

#include <QList>
#include <QSet>
#include <QString>

/// Una expresión regular no basta para saber qué es un enlace: su texto puede llevar código,
/// corchetes o una imagen, y `[a]` solo lo es si `a` está definido. Aquí se buscan con las reglas de
/// CommonMark, párrafo a párrafo.
namespace mdlinkscan {

/// \brief Lo que puede llevar el rótulo de una definición, como expresión regular. Un salto de línea
/// también, si no acaba ahí el párrafo.
constexpr char kLabelPart[] =
    "(?:\\\\.|\\\\(?=\\n)|[^\\]\\[\\\\\\n]"
    "|\\n(?![ \\t>]*(?:=+|-+|(?:[-*_][ \\t]*){3,})?[ \\t]*(?:\\n|$)))";

/// \brief Un enlace o una imagen. Todo son posiciones en el texto.
struct Link {
    enum class Form {
        Inline,     ///< `[a](b)`
        Reference,  ///< `[a][b]`
        Collapsed,  ///< `[a][]`
        Shortcut,   ///< `[a]`
    };
    Form form = Form::Inline;
    bool image = false;
    qsizetype start = 0;      ///< su `[`, o su `!`
    qsizetype textStart = 0;
    qsizetype textEnd = 0;
    qsizetype end = 0;
    qsizetype targetStart = 0;  ///< el destino, con sus `<>`; solo en los que lo llevan
    qsizetype targetEnd = 0;
    qsizetype titleStart = 0;  ///< el título, con sus comillas; vacío si no hay
    qsizetype titleEnd = 0;
    QString label;            ///< de los que van por referencia, tal como está escrito
    qsizetype parent = -1;    ///< en la lista, el más pequeño de los que lo contienen
};

/// \brief Una definición: `[a]: dirección "título"`.
struct Definition {
    qsizetype start = 0;  ///< su `[`
    qsizetype end = 0;
    QString label;
    qsizetype targetStart = 0;
    qsizetype targetEnd = 0;
    qsizetype titleStart = 0;
    qsizetype titleEnd = 0;
};

/// \brief Una dirección escrita tal cual, con las reglas de GitHub.
struct Address {
    qsizetype start = 0;
    qsizetype end = 0;
};

/// \brief El texto con el código en línea lleno de acentos graves y lo que separa un párrafo (o una
/// celda) de otro puesto a cero. No mueve nada de sitio.
QString masked(const QString &markdown);

/// \brief Las definiciones, en orden.
QList<Definition> definitions(const QString &markdown);

/// \brief Las que no usa nadie (`[//]: # (un comentario)`): si no se guardan aparte, Qt las borra.
QList<Definition> unusedDefinitions(const QString &markdown);

/// \brief ¿Es todo el texto una definición detrás de otra?
bool isDefinitions(const QString &text);

/// \brief Los enlaces y las imágenes, por orden de comienzo. Si se le da `referenced`, pone ahí los
/// rótulos (normalizados) de todo lo que podría ser una referencia.
QList<Link> links(const QString &markdown, QSet<QString> *referenced = nullptr);

/// \brief Las direcciones de web sueltas, sin contar las de dentro de un enlace.
QList<Address> addresses(const QString &markdown, const QList<Link> &links);

/// \brief El rótulo en una línea: sin el prefijo de la cita en la que siga, y con un solo espacio entre
/// palabras.
QString singleLine(const QString &label);

/// \brief El rótulo como se compara: en una línea y sin mayúsculas.
QString normalized(const QString &label);

/// \brief ¿Es un signo de puntuación de los que admiten una barra delante?
bool isAsciiPunct(QChar c);

}  // namespace mdlinkscan

#endif  // LINKSCAN_H
