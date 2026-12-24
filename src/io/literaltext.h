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

/// \brief ¿Se pueden leer estos bytes como texto Unicode sin perder nada? Vale UTF-8
/// (con o sin BOM) y también UTF-16/32 con BOM, que QTextStream reconoce solo.
bool isUnicodeText(const QByteArray &bytes);
/// \brief Interpreta los bytes de un archivo.
Decoded decode(const QByteArray &bytes);
/// \brief Inversa de decode().
QByteArray encode(const QString &text, bool bom, Eol eol);

/// \brief Texto de un documento sin las sustituciones de QTextDocument::toPlainText(),
/// que cambia los espacios duros (U+00A0) por espacios normales.
QString textOf(const QTextDocument *doc);

}  // namespace mdliteral

#endif // LITERALTEXT_H
