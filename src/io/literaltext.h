#ifndef LITERALTEXT_H
#define LITERALTEXT_H

/// \file
/// \brief Conversión sin pérdidas entre los bytes de un archivo de texto y el editor.

#include <QByteArray>
#include <QString>

class QTextDocument;

/// \brief Lectura y escritura de los formatos «literales» (ver mdformat::Format):
/// abrir y guardar sin tocar nada tiene que dejar el archivo idéntico byte a byte.
namespace mdliteral {

enum class Eol { Lf, CrLf, Cr };

struct Decoded {
    bool ok = false;        ///< false: no es texto UTF-8/ASCII que se pueda conservar
    QString text;           ///< con los saltos normalizados a '\n' y sin BOM
    bool bom = false;       ///< empezaba por el BOM de UTF-8
    Eol eol = Eol::Lf;      ///< final de línea (el mayoritario, si hay varios)
    bool mixedEol = false;  ///< mezclaba finales de línea: al guardar se unifican
};

/// \brief Interpreta los bytes de un archivo. Solo entiende UTF-8: lo demás, UTF-16 incluido,
/// se convierte antes (mdlegacy). Los caracteres que QTextDocument usa como separadores
/// estropearían un literal; con `allowSeparators` (Markdown) se dejan pasar.
Decoded decode(const QByteArray &bytes, bool allowSeparators = false);
/// \brief Inversa de decode().
QByteArray encode(const QString &text, bool bom, Eol eol);
/// \brief Final de línea de los archivos nuevos en este sistema.
Eol nativeEol();

/// \brief Texto de un documento sin las sustituciones de QTextDocument::toPlainText(),
/// que cambia los espacios duros (U+00A0) por espacios normales.
QString textOf(const QTextDocument *doc);

}  // namespace mdliteral

#endif // LITERALTEXT_H
