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
/// pregunta por la capacidad (`literal`, `webPage`…), nunca por un formato concreto: así añadir
/// otro (un lenguaje de programación) es añadir una fila, no repartir `if`.
namespace mdformat {

enum class Id {
    Markdown,   ///< se renderiza y se edita en el WYSIWYG
    PlainText,  ///< .txt
    Html,       ///< página web: código con vista previa
    OtherText,  ///< cualquier otra extensión (código, configuración…), sin nada propio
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
    /// Es una página web: se resalta como HTML, tiene vista previa y se abre en el
    /// navegador; al exportar o imprimir sale la página, no su código.
    bool webPage;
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
