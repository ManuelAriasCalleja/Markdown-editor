#ifndef PANDOCIMPORT_H
#define PANDOCIMPORT_H

/// \file
/// \brief Importación de otros formatos (DOCX, ODT, RTF, LaTeX, reST…) mediante la
///        herramienta externa Pandoc, si está instalada. Mismo enfoque que los
///        diagramas: sin dependencia enlazada (solo se ejecuta por QProcess), con
///        degradación elegante cuando falta. La ejecución del proceso vive en
///        MainWindow; aquí, solo la lógica pura y testeable.

#include <QString>
#include <QStringList>

namespace mdimport {

/// ¿Está `pandoc` en el PATH? (búsqueda del ejecutable, sin lanzarlo).
bool pandocAvailable();

/// Argumentos para convertir `inputPath` a Markdown GitHub por la salida estándar:
/// Pandoc infiere el formato de entrada por la extensión. `--wrap=none` evita partir
/// los párrafos en líneas (mejor para el editor visual). Si `mediaDir` no está
/// vacío se añade `--extract-media`: sin él, las imágenes incrustadas en el .docx
/// (o .odt, .epub…) se PIERDEN —Pandoc deja una referencia a una ruta que solo
/// existe dentro del paquete—. Con `sandbox`, Pandoc no lee ningún otro archivo ni
/// sale a la red: el documento puede ser de cualquiera. Función pura.
QStringList pandocArguments(const QString &inputPath, const QString &mediaDir = QString(),
                            bool sandbox = true);

/// ¿Ha fallado porque esta versión de Pandoc no conoce `--sandbox` (anterior a la 2.15)?
bool lacksSandbox(const QString &pandocErrors);

/// Los archivos que el documento incluye (`\input`, `.. include::`) y no se han leído.
QStringList skippedIncludes(const QString &pandocErrors);

/// El archivo sin el que Pandoc, protegido, no ha podido convertir nada (el `:file:` de una tabla de
/// reST), o "". También es una dirección si lo que falta es de internet.
QString neededFile(const QString &pandocErrors);

/// Las carpetas del `\graphicspath` de un documento de LaTeX, tal como las escribe. Función pura.
QStringList graphicsFolders(const QString &latex);

/// Carpeta donde extraer las imágenes de `inputPath`: `<nombre>-media`, junto al
/// documento de origen, que es donde el usuario espera encontrarlas (y donde
/// guardará el Markdown). "" si `inputPath` está vacío. Función pura.
QString mediaDirFor(const QString &inputPath);

/// La misma carpeta, o `<nombre>-media-2`… si ya hay algo en ella: Pandoc llama igual a las
/// imágenes de todos los documentos, y las de otra importación cambiarían. Si junto al
/// documento no se puede escribir, una de los datos de la aplicación.
QString freeMediaDirFor(const QString &inputPath);

/// El destino de una imagen relativa a `baseDir`, con su ruta entera; los demás, como están.
QString resolvedImage(const QString &destination, const QString &baseDir);

/// Deja las imágenes de la salida de Pandoc en la forma que el editor sabe cargar.
/// Todos los arreglos evitan que la imagen SE PIERDA:
///   - `<img src="…" style="…">` → `![alt](ruta)`. Pandoc cae a HTML crudo cuando
///     la imagen lleva tamaño (GFM no lo expresa), y el editor carga con
///     `MarkdownNoHTML`: esa etiqueta se vería como texto literal.
///   - texto alternativo vacío → el nombre del fichero. `QTextDocument::setMarkdown`
///     **descarta** `![](ruta)`: sin alt no inserta nada, ni imagen ni texto.
///   - las rutas con espacios o paréntesis se envuelven en `<...>`, que Pandoc no pone;
///   - las de `mediaDir`, la carpeta de lo extraído, se escriben como una dirección;
///   - las relativas, desde `baseDir`, la carpeta del original;
///   - las que LaTeX cita sin extensión, o que están en una de `folders`, se buscan en el disco.
/// En \p missing deja las que no están en el equipo, tal como las cita el documento.
/// De los enlaces, arregla los que Pandoc escribe con un paréntesis sin pareja.
/// No toca lo que esté en código. Va después de `htmlTablesToMarkdown`.
QString repairImages(const QString &markdown, const QString &mediaDir = QString(),
                     const QString &baseDir = QString(), const QStringList &folders = {},
                     QStringList *missing = nullptr);

/// Convierte a tabla Markdown los bloques `<table>` que Pandoc emite cuando GFM no
/// sabe expresar la tabla: celdas combinadas (`colspan`/`rowspan`), celdas con
/// varios párrafos o listas, y tablas ANIDADAS. Con `MarkdownNoHTML` ese HTML se
/// vería como texto literal, así que la tabla se perdía entera.
///
/// La conversión APLANA lo que Markdown no tiene: una celda con varios bloques (o
/// con una tabla dentro) queda como una sola línea con sus textos separados por
/// espacios, y un `colspan` o un `rowspan` se reparten en celdas vacías. Se conserva el
/// formato en línea (negrita, cursiva, código, enlaces) y el resto del texto va literal. Si el bloque no se puede
/// parsear se deja intacto, que es mejor que perderlo. Función pura.
QString htmlTablesToMarkdown(const QString &markdown);

/// Deja en Markdown las etiquetas en línea que emite Pandoc, que en el editor se verían como texto:
/// `<sub>` y `<sup>` (`H~2~O`, `x^2^`), `<u>` (`_x_`) y las anclas (`<span id="x"></span>`), que solo se
/// quedan si algún enlace lleva a ellas. Lo que esas marcas no admiten queda como texto corriente.
/// Una referencia de nota al pie que se exportó como texto elevado vuelve a serlo.
/// No toca lo que esté en código. Va la última. Función pura.
QString inlineTagsToMarkdown(const QString &markdown);

/// Patrón de extensiones de archivo que Pandoc sabe importar (para el filtro del
/// diálogo de abrir), p. ej. "*.docx *.odt *.rtf …". Solo datos; el rótulo
/// traducible del filtro lo pone quien abre el diálogo. Función pura.
QString pandocFilePattern();

/// Orden de instalación de Pandoc según el sistema en ejecución (y su distribución,
/// ver `mdinstall`), para sugerirla cuando no está instalado.
QString pandocInstallCommand();

}  // namespace mdimport

#endif  // PANDOCIMPORT_H
