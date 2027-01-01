#ifndef LEGACYTEXT_H
#define LEGACYTEXT_H

/// \file
/// \brief Textos en codificaciones anteriores a UTF-8: reconocerlos y convertirlos.

#include <QByteArray>
#include <QList>
#include <QString>

#include <utility>

#include "docformat.h"

/// \brief Qué codificaciones antiguas podría tener un archivo que no es UTF-8, y su
/// conversión (lógica pura). Ninguna se puede saber con certeza mirando los bytes: los
/// mismos valen para varias. Por eso se proponen candidatas y decide el usuario viendo
/// cómo queda su texto.
namespace mdlegacy {

struct Encoding {
    QString name;       ///< nombre para decode()
    const char *label;  ///< para mostrar; QT_TRANSLATE_NOOP("MainWindow", …). %1 = name
};

/// \brief Codificaciones con las que `bytes` se lee entero y sin caracteres imposibles,
/// la más probable primero. Vacía: no es texto (o no hay con qué leerlo).
/// \param language idioma de la interfaz, que desempata entre las candidatas.
/// \param declared codificación que declara el propio archivo (declaredCharset), o "".
QList<Encoding> candidates(const QByteArray &bytes, const QString &language,
                           const QString &declared = QString());

/// \brief ¿Se lee `bytes` entero con la codificación que declara el propio archivo?
bool readsAs(const QByteArray &bytes, const QString &declared);

/// \brief Texto de `bytes` leído como `encoding`; *ok=false si algo no se entiende.
QString decode(const QByteArray &bytes, const QString &encoding, bool *ok = nullptr);

/// \brief Los 256 caracteres de una codificación de un byte por letra, en orden, o "" si no
/// lo es o no hay con qué leerla. Admite los nombres que usan los diccionarios de Hunspell
/// (`ISO8859-2`, `microsoft-cp1251`).
QString alphabet(const QString &encoding);

/// \brief Unas líneas de `text` con caracteres no ASCII, que son las que delatan una
/// codificación equivocada; si no hay ninguna, las primeras.
QString sample(const QString &text);

/// \brief Codificación que declara el propio archivo en el sitio que dice `where`
/// (`<meta charset>`, `<?xml encoding>`, `@charset`, `coding:`), o "".
QString declaredCharset(const QByteArray &bytes,
                        mdformat::Charset where = mdformat::Charset::Html);
/// \brief El texto con esa declaración cambiada a UTF-8: si se dejara la antigua, el
/// navegador (o cualquier lector de XML) leería mal el archivo ya convertido. A una página que
/// no declara ninguna se le añade, por lo mismo.
/// \param xml el archivo se lee como XML aunque su texto no lo diga (por su extensión).
QString withUtf8Charset(const QString &text,
                        mdformat::Charset where = mdformat::Charset::Html, bool xml = false);

/// \brief Dónde declara el texto una codificación que no es UTF-8 (posición y longitud
/// del nombre), de atrás adelante para poder sustituirlas en ese orden.
QList<std::pair<qsizetype, qsizetype>> foreignCharsets(
    const QString &text, mdformat::Charset where = mdformat::Charset::Html);

}  // namespace mdlegacy

#endif // LEGACYTEXT_H
