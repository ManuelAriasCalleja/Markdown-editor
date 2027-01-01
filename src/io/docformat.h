#ifndef DOCFORMAT_H
#define DOCFORMAT_H

/// \file
/// \brief Catálogo de formatos de documento que edita el programa (lógica pura).

#include <QList>
#include <QString>
#include <QStringList>

/// \brief Qué formato tiene cada archivo y qué se puede hacer con él.
///
/// Es el ÚNICO sitio que relaciona extensiones con formatos. El resto del programa
/// pregunta por la capacidad (`literal`, `preview`…), nunca por un formato concreto: así añadir
/// otro (un lenguaje de programación) es añadir una fila, no repartir `if`.
namespace mdformat {

enum class Id {
    Markdown,   ///< se renderiza y se edita en el WYSIWYG
    PlainText,  ///< .txt
    Html,       ///< página web: código con vista previa
    Xhtml,      ///< ídem, y además tiene que ser XML correcto
    Svg,        ///< dibujo: XML con vista previa
    Xml,
    Dtd,
    Json,
    Css,
    Yaml,
    Config,     ///< TOML, INI y otros de `clave = valor`
    OtherText,  ///< cualquier otra extensión (código, configuración…), sin nada propio
};

/// \brief Con qué analizador se colorea el texto.
enum class Syntax { None, Html, Xhtml, Xml, Dtd, Json, Css, Yaml, Ini };
/// \brief Qué se comprueba mientras se escribe (`mdcheck`).
enum class Check { None, Xml, Json };
/// \brief Qué enseña el panel de vista previa.
enum class Preview { None, Page, Image };
/// \brief Dónde declara el propio archivo su codificación, que hay que corregir al pasarlo
/// a UTF-8.
enum class Charset {
    None,
    Html,
    Xml,
    Css,
    Source,  ///< código: `coding: x` en un comentario del principio, o el `inputenc` de LaTeX
};

struct Format {
    Id id;
    QStringList extensions;  ///< en minúsculas y sin punto; la primera es la de defecto;
                             ///< vacía en OtherText, que recoge lo que nadie reclama
    /// Rótulo para los diálogos de archivo, con %1 = patrones. Marcado con
    /// QT_TRANSLATE_NOOP("MainWindow", …): lo traduce quien lo muestra.
    const char *filterLabel;
    /// El archivo ES su texto: se edita y se guarda tal cual, sin pasar por el
    /// documento WYSIWYG ni por ninguna ayuda de Markdown.
    bool literal;
    /// El contenido es prosa: se le pasa el corrector ortográfico.
    bool prose;
    Syntax syntax = Syntax::None;
    Check check = Check::None;
    Preview preview = Preview::None;  ///< con vista previa, también se abre en el navegador
    Charset charset = Charset::None;
    /// Es una página web: al exportar o imprimir sale la página, no su código.
    bool webPage = false;
};

/// \brief Todos los formatos; el primero (Markdown) es el de un documento nuevo.
const QList<Format> &all();
/// \brief Descriptor de `id`.
const Format &byId(Id id);
/// \brief Formato de `path` según su extensión (sin distinguir mayúsculas). Sin
/// extensión es Markdown (README, documento nuevo); con una desconocida, texto literal:
/// tratar como Markdown un archivo de código lo estropearía al guardarlo.
const Format &forPath(const QString &path);
/// \brief ¿Tiene `path` una extensión de las que el programa declara como suyas?
bool isKnown(const QString &path);

/// \brief Patrones de un formato: "*.md *.markdown".
QString patterns(const Format &format);
/// \brief Patrones de todos los formatos, para el diálogo de abrir.
QString allPatterns();

}  // namespace mdformat

#endif // DOCFORMAT_H
