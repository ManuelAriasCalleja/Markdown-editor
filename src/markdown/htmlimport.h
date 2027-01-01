#ifndef HTMLIMPORT_H
#define HTMLIMPORT_H

/// \file
/// \brief Importación de páginas HTML: decodificación de los bytes a texto,
///        respetando el juego de caracteres declarado. La conversión a Markdown la
///        hace mdrichpaste::htmlToMarkdown sobre el texto ya decodificado.

#include <QList>
#include <QString>

#include <functional>

#include "legacytext.h"

class QByteArray;
class QTextDocument;

namespace mdimport {

/// Juego de caracteres declarado en la cabecera del HTML (`<meta charset=…>` o
/// `<meta http-equiv="Content-Type" content="…; charset=…">`), en minúsculas, o
/// cadena vacía si no se declara ninguno; también el de la declaración XML de un XHTML.
/// Función pura (sin GUI, testeable aislada).
QString charsetOf(const QByteArray &bytes);

/// Decodifica los bytes de un HTML a texto: BOM › UTF-8, si lo son › el juego declarado › la
/// codificación antigua más probable en `language`, el idioma de la interfaz. Función pura.
QString decodeHtml(const QByteArray &bytes, const QString &language = QString());

/// Las codificaciones entre las que tiene que elegir el usuario, la más probable primero; vacía si
/// no hay duda (es Unicode, o la página la declara bien). Función pura.
QList<mdlegacy::Encoding> doubtfulEncodings(const QByteArray &bytes, const QString &language);

/// Convierte a Markdown una página de la carpeta `baseDir`: sus imágenes relativas quedan con la
/// ruta entera, porque el documento importado aún no está en ninguna carpeta.
QString htmlFileToMarkdown(const QString &html, const QString &baseDir);

/// Cambia el origen de cada imagen de `doc` por lo que devuelva `change`.
void changeImages(QTextDocument &doc, const std::function<QString(const QString &)> &change);

}  // namespace mdimport

#endif  // HTMLIMPORT_H
