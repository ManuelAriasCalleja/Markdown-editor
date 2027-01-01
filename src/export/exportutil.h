#ifndef EXPORTUTIL_H
#define EXPORTUTIL_H

/// \file
/// \brief Piezas compartidas por los serializadores de exportación. Cabecera
///        **interna**: la usan entre sí los `export*.cpp`, no los consumidores
///        (que solo incluyen `exporters.h`).

#include <functional>

#include <QByteArray>
#include <QImage>
#include <QTextBlock>
#include <QString>
#include <QStringList>

class QTextDocument;
class QUrl;
class QZipWriter;

class QTextList;

namespace mdexport {

/// \brief Una imagen del documento ya resuelta a bytes, lista para meterla en el
/// paquete (EPUB), en un fichero al lado (LaTeX) o en un `data:` URI (HTML).
struct ImageData {
    QByteArray bytes;   ///< contenido: los originales, o un PNG rasterizado
    QString extension;  ///< "png", "jpg", "svg"… (en minúsculas)
    QString mediaType;  ///< "image/png", "image/svg+xml"…

    bool isNull() const { return bytes.isEmpty(); }
};

/// \brief ¿El punto de código es de una ESCRITURA CJK (no un símbolo suelto)?
///
/// Ideogramas chinos (incluidos los planos astrales), kana japonés —también el de
/// ancho medio—, hangul coreano y bopomofo. La distinción es la clave de dos arreglos
/// distintos, y por eso la tabla de rangos vive en un solo sitio: un emoji que no se
/// puede componer se descarta y no pasa nada, pero descartar una escritura entera es
/// borrar el documento. En LaTeX, lo que caiga aquí se emite siempre y obliga a
/// xelatex (`latexEscape`); en el PDF, obliga a comprobar que hay fuente que lo
/// dibuje (`cjkScriptsIn`).
bool isCjkScriptChar(uint cp);

/// \brief ¿Es un ACOMPAÑANTE de esas escrituras (`，。「」`, formas de ancho completo)?
///
/// Va aparte de `isCjkScriptChar` porque no dice nada de la escritura del documento:
/// acompaña a las tres por igual y aparece suelto en documentos que no son CJK, de
/// donde llega pegado. Tratarlo como escritura le cambiaba el preámbulo entero a un
/// documento en español por un solo «，» (y `cjkScriptsIn` ya aplicaba la regla
/// contraria para el aviso de fuentes, así que los dos consumidores de la misma tabla
/// no estaban de acuerdo). Quien decide si aquí hay texto o un rastro de un pegado es
/// el llamante, mirando si el documento trae la escritura de verdad.
bool isCjkCompanionChar(uint cp);

/// \brief ¿Es una línea de código? La de un bloque de Markdown o la de un `<pre>`.
///
/// Un `white-space: nowrap` tampoco se parte, pero su letra no es de ancho fijo.
bool isCodeLine(const QTextBlock &block);

/// \brief ¿Lista numerada? También con letras o números romanos (`<ol type="a">`).
bool isOrderedList(const QTextList *list);

/// \brief Ruta local legible del recurso `name` resuelta contra `baseUrl` (las rutas
/// relativas del Markdown), o "" si es remota o no es un archivo corriente. Nunca la busca en
/// el directorio de trabajo: lo que hubiera ahí no es del documento.
QString localFileFor(const QString &name, const QUrl &baseUrl);

/// \brief Media type de una extensión de imagen ("svg" → "image/svg+xml"). Lo que no
/// reconoce cae a "image/png", que es a lo que se rasteriza (ver `imageData`).
QString imageMediaType(const QString &extension);

/// \brief Recupera del documento la imagen `name`.
///
/// El formato se mira en el CONTENIDO: el nombre lo escribe el autor del documento, y con
/// `../clave?.png` se colaba en lo exportado cualquier archivo del usuario.
///
/// Si su formato está en `keepFormats` y el fichero se puede leer del disco,
/// devuelve los **bytes originales**: reencodearlo todo a PNG conserva el aspecto
/// pero infla una foto JPEG y convierte un SVG vectorial en un mapa de bits. Si no
/// (formato que el destino no admite, fichero ilegible, imagen remota), la
/// **rasteriza a PNG** con `doc->resource()`, que resuelve la ruta relativa por la
/// baseUrl y rasteriza el SVG con el mismo plugin que ya lo pinta en el editor.
/// Con `keepFormats` vacío siempre rasteriza (es lo que necesita el DOCX, que solo
/// declara PNG en sus tipos de contenido).
///
/// Devuelve un `ImageData` nulo si no hay manera de obtenerla.
ImageData imageData(const QString &name, const QTextDocument *doc,
                    const QStringList &keepFormats);

/// \brief La imagen `name` ya decodificada, o nula si no se puede obtener.
QImage decodedImage(const QString &name, const QTextDocument *doc);

/// \brief Lo que se escribe en el sitio de una imagen que no se puede traer. Vacío si no tiene ni
/// texto alternativo ni nombre de archivo.
QString missingImageText(const QString &name, const QString &alt);

/// \brief El `toHtml()` de Qt, con lo que se deja: las reglas que son un elemento de lista y todas
/// las anclas de cada texto. Lo que se exporte a partir del HTML sale de aquí.
QString htmlOf(const QTextDocument *doc);

/// \brief Cambia en el HTML de Qt el destino de cada `<img>` por lo que devuelva `replacement`
/// al darle el nombre de la imagen (sin entidades). Si devuelve "", se queda como está.
QString replaceImageSources(const QString &html,
                            const std::function<QString(const QString &)> &replacement);

/// \brief Escribe en `path` el ZIP que rellene `fill`. Solo sustituye lo que hubiera si se ha
/// escrito entero: un disco lleno dejaba un paquete roto en lugar del anterior, y sin avisar.
/// `zipError` es el mensaje para cuando falla el empaquetado.
bool writePackage(const QString &path, const char *zipError, QString *error,
                  const std::function<void(QZipWriter &)> &fill);

/// \brief Quita los caracteres que XML 1.0 no admite (ver `xmlEsc`), sin escapar nada.
QString xmlChars(const QString &s);

/// \brief Escapa para XML y descarta lo que XML 1.0 no admite como carácter: los de
/// control C0 (salvo tabulador, salto de línea y retorno), U+FFFE/U+FFFF y los
/// suplentes sueltos. No es un adorno: basta uno de esos —pegado desde otra
/// aplicación, o leído de un .md con basura binaria— para dejar el XML mal formado,
/// y entonces Word (o el lector de EPUB) rechaza el fichero entero sin decir por qué.
QString xmlEsc(const QString &s);

}  // namespace mdexport

#endif  // EXPORTUTIL_H
