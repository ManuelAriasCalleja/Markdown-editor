#ifndef DOCUMENTIO_H
#define DOCUMENTIO_H

/// \file
/// \brief Lectura/escritura del documento sobre un QTextEdit.

#include <QObject>
#include <QString>

#include "docformat.h"
#include "literaltext.h"

class QTextEdit;

/// \brief Lee y escribe el documento Markdown sobre un QTextEdit: gestiona la
/// codificación (UTF-8), la baseUrl para los recursos relativos, la
/// serialización (setMarkdown/toMarkdown) y la ruta del archivo actual.
///
/// No muestra diálogos ni mensajes: informa de los errores por el valor de
/// retorno y de los cambios de estado por señales, para no acoplarse a la vista.
///
/// El formato del documento (mdformat) sale de la extensión del archivo. Los
/// formatos **literales** (texto plano) no pasan por el QTextEdit WYSIWYG, que se
/// queda vacío: su contenido vive en el editor de texto que fija setLiteralEditor(),
/// y todo —cargar, guardar, «modificado»— trabaja sobre él.
class DocumentIo : public QObject
{
    Q_OBJECT

public:
    explicit DocumentIo(QTextEdit *editor, QObject *parent = nullptr);

    /// \brief Editor de texto donde viven los documentos de formato literal (el de
    /// fuente). Sin él, todo se trata como Markdown.
    void setLiteralEditor(QTextEdit *editor) { m_literalEditor = editor; }

    /// \brief Formato del documento actual.
    const mdformat::Format &format() const { return mdformat::byId(m_format); }
    /// \brief ¿Es un documento literal (texto plano), sin render ni Markdown?
    bool isLiteral() const { return format().literal; }
    /// \brief Contenido editable del documento literal actual.
    QString literalText() const;
    /// \brief El archivo literal cargado mezclaba finales de línea (se unifican al
    /// guardar: es lo único que no se conserva).
    bool hadMixedEol() const { return m_mixedEol; }
    /// \brief El último load() falló porque el archivo no es texto UTF-8, no por un
    /// problema de lectura. El documento que hubiera abierto queda intacto.
    bool decodeFailed() const { return m_decodeFailed; }

    /// \brief Carga `path` en el editor. Devuelve false y rellena *errorString si falla.
    /// Con `legacyEncoding` (mdlegacy), convierte el archivo a UTF-8 al cargarlo; queda
    /// como modificado, porque el del disco sigue en la codificación antigua.
    bool load(const QString &path, QString *errorString,
              const QString &legacyEncoding = QString());
    /// \brief Escribe el documento en `path`. Devuelve false y rellena *errorString.
    bool write(const QString &path, QString *errorString);

    /// \brief Ruta del archivo asociado al documento actual ("" si no hay).
    QString currentFile() const;
    /// \brief Modificado = el contenido (Markdown) difiere del último guardado/cargado.
    /// Se compara con una línea base en vez de fiarse de QTextDocument::isModified,
    /// que QTextEdit ensucia espuriamente al trazar por primera vez.
    bool isModified() const;
    /// \brief El disco ya no tiene lo que hay aquí (cambió y no se quiso o no se pudo
    /// recargar): cuenta como modificado, para no pisar esa versión sin avisar.
    void markDifferentFromDisk();

    /// \brief Empieza un documento nuevo y vacío (sin archivo asociado).
    void reset(mdformat::Id format = mdformat::Id::Markdown);

    /// \brief Carga `content` (Markdown) como documento nuevo sin archivo asociado: para
    /// «Nuevo desde plantilla». Separa el front matter como en load(), pero deja el
    /// documento como modificado y sin ruta (Guardar pedirá nombre), de modo que la
    /// plantilla no se pierda sin avisar.
    // Carga `content` como documento nuevo sin archivo. `asModified` true (plantillas)
    // lo deja como modificado; false (bienvenida) fija la línea base al contenido para
    // que no cuente como cambio sin guardar.
    void loadFromString(const QString &content, bool asModified = true);

    /// \brief ¿El documento cargado tenía front matter (--- … --- o +++ … +++) al
    /// principio? Se conserva verbatim, sin renderizarlo, y se reescribe al
    /// guardar.
    bool hasFrontMatter() const;
    /// \brief El bloque de front matter verbatim (delimitadores incluidos), o "". Útil
    /// para leer metadatos como el idioma del documento al exportar.
    QString frontMatter() const;

signals:
    /// \brief Cambió el formato. Se emite ANTES de poner el contenido nuevo, para que
    /// la vista ya esté en el modo que toca cuando llegue.
    void formatChanged(const mdformat::Format &format);
    /// \brief El archivo asociado cambió (al cargar, guardar o empezar uno nuevo).
    void currentFileChanged(const QString &path);
    /// \brief Se acaba de cargar contenido (p. ej. para que la vista recoloree enlaces).
    void documentLoaded();

private:
    void setCurrentFile(const QString &path);
    void setFormat(mdformat::Id id);
    QString currentContent() const;  // lo que se compara con la línea base
    bool loadLiteral(const QString &path, const mdformat::Format &fmt, QString *errorString,
                     const QString &legacyEncoding);

    QTextEdit *m_editor;
    QTextEdit *m_literalEditor = nullptr;
    mdformat::Id m_format = mdformat::Id::Markdown;
    bool m_bom = false;                           // solo literales: se reescribe igual
    mdliteral::Eol m_eol = mdliteral::Eol::Lf;    // ídem
    bool m_mixedEol = false;
    bool m_decodeFailed = false;
    QString m_currentFile;
    // Una página que declara otra codificación pasa a declarar UTF-8, que es lo que se
    // escribe. No toca las que son solo ASCII: se leen igual de las dos maneras.
    void declareUtf8();
    QString m_baseline;     // contenido en el último guardado/carga (para isModified)
    QString m_frontMatter;  // bloque de front matter a conservar (vacío = sin él)
};

#endif // DOCUMENTIO_H
