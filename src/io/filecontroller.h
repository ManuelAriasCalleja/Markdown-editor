#ifndef FILECONTROLLER_H
#define FILECONTROLLER_H

/// \file
/// \brief Operaciones de archivo (nuevo/abrir/guardar) y autoguardado del borrador.

#include <QObject>
#include <QString>

#include <functional>
#include <optional>

#include "docformat.h"

class QTextEdit;
class QTimer;
class QWidget;
class DocumentIo;
class RecoveryManager;
class SplitViewController;

/// \brief Operaciones de archivo del documento: nuevo, abrir, guardar / guardar como,
/// «¿guardar cambios?» antes de descartar, y el autoguardado del borrador de
/// recuperación. Orquesta DocumentIo (E/S) y RecoveryManager (borrador), volcando
/// antes el panel de fuente a través del SplitViewController y mostrando los
/// diálogos necesarios con `parent` como padre.
///
/// No posee DocumentIo ni RecoveryManager (siguen en MainWindow, con su cableado
/// de señales): se le inyectan. Sí posee el temporizador de autoguardado. Los
/// mensajes de estado, la marca «modificado» de la ventana y el fallo de carga se
/// comunican por señal, para no acoplarse a la ventana.
class FileController : public QObject
{
    Q_OBJECT

public:
    FileController(QTextEdit *editor, DocumentIo *documentIo, SplitViewController *split,
                   RecoveryManager *recovery, QWidget *parent);

    /// \brief Re-render del cuerpo Markdown en el documento (MainWindow::setBodyMarkdown),
    /// usado al recuperar un borrador. Se inyecta porque toca tema e índice.
    void setRenderBody(std::function<void(const QString &)> fn) { m_renderBody = std::move(fn); }

    /// \brief Cómo saber si el archivo ha cambiado en disco por su cuenta (lo sabe
    /// DiskWatcher). Se consulta antes de sobrescribirlo.
    void setDiskChanged(std::function<bool()> fn) { m_diskChanged = std::move(fn); }

    /// \brief Cómo saber si un archivo está abierto en otra pestaña, de esta ventana o de otra
    /// (lo sabe MainWindow). Se consulta en «Guardar como».
    void setOpenElsewhere(std::function<bool(const QString &)> fn)
    {
        m_openElsewhere = std::move(fn);
    }

    /// \brief Cuerpo Markdown editable: del panel de fuente si tiene cambios sin volcar
    /// (modo fuente o vista dividida); si no, serializado del documento WYSIWYG.
    QString currentBody() const;
    /// \brief Lo mismo con los metadatos del documento delante: lo que se guarda en el borrador.
    QString draftText() const;

    /// \brief Guarda el documento en `path` (vuelca antes el fuente). false si falla.
    bool writeToFile(const QString &path);
    /// \brief Si hay cambios sin guardar, pregunta. Devuelve false solo si el usuario
    /// cancela (true si guarda o descarta). Llámalo antes de descartar el documento.
    bool maybeSave();
    /// \brief `maybeSave` antes de pasar el documento a otra ventana. Si se descartan los cambios,
    /// los recuerda para no volver a preguntar por ellos cuando la otra ventana lo tenga.
    bool maybeHandOver();
    /// \brief ¿Sigue todo como cuando se descartaron los cambios en `maybeHandOver`?
    bool handedOverAsIs() const;
    /// \brief Recupera el borrador de ESTA pestaña, si lo hay. Devuelve false si no
    /// había borrador.
    bool recoverDraft();

    /// \brief Carga en este documento un cuerpo de borrador recuperado y su ruta
    /// original ("" = sin título): abre el archivo asociado (si existe) y le
    /// superpone el cuerpo, dejándolo marcado como modificado. Lo usa el arranque
    /// (`untitledText`: sin título, pero de texto plano)
    /// para repartir varios borradores huérfanos entre pestañas. Con `apart`, se recupera
    /// como documento sin título aunque el archivo exista. `whole`: ver `RecoveryManager::Draft`.
    /// \return false si lo recuperado no se ha podido guardar en un borrador nuevo: el
    /// viejo es entonces la única copia y no se puede borrar.
    bool loadRecoveredDraft(const QString &originalPath, const QString &body,
                            bool untitledText = false, bool apart = false, bool whole = false);

    /// \brief Marca que hubo cambios desde el último autoguardado (lo conecta MainWindow a
    /// los textChanged de los editores).
    void markDirty() { m_autosaveDirty = true; }
    /// \brief Arranca el autoguardado periódico. Se llama al final de startSession (no
    /// antes: correría durante el diálogo de recuperación con el documento vacío).
    void startAutosave();

    /// \brief Guarda en AppSettings la posición del cursor del archivo actual, para
    /// reabrirlo donde se dejó. Lo llama MainWindow al cerrar (los cambios de
    /// documento ya lo hacen internamente).
    void rememberCursorPosition();

public slots:
    /// \brief Documento nuevo prerrellenado con el cuerpo Markdown de una plantilla.
    void newFromTemplate(const QString &body);
    /// \brief Carga y renderiza `path` (preguntando antes si hay cambios sin guardar).
    /// \brief Abre `path` en el documento. Devuelve true si se cargó; false si el
    /// usuario canceló el guardado previo o la carga falló (ya avisó por su cuenta).
    bool openFile(const QString &path);
    /// \brief Carga `path` del disco en el documento, sin preguntar por los cambios sin
    /// guardar. Si está en una codificación antigua, ofrece convertirlo. Devuelve false
    /// si no se cargó: con *failed (y el aviso `title`/`what` ya mostrado) si hubo un
    /// error, sin él si el usuario no quiso convertirlo.
    bool loadFromDisk(const QString &path, const QString &title, const QString &what,
                      bool *failed = nullptr);
    /// \brief Guarda en la ruta actual, o pide una con «Guardar como» si no la hay.
    bool save();
    /// \brief Pide una ruta con un diálogo y guarda en ella.
    bool saveAs();
    /// \brief Abre, en el gestor de archivos del sistema, la carpeta del documento actual
    /// (multiplataforma vía QDesktopServices). Avisa si aún no está guardado.
    void openContainingFolder();

signals:
    /// \brief Mensaje para la barra de estado (`timeoutMs` 0 = permanente).
    void statusMessage(const QString &text, int timeoutMs);
    /// \brief Cambió el estado «modificado» de la ventana.
    void windowModifiedChanged(bool modified);
    /// \brief La carga de `path` falló (p. ej. para quitarlo de los recientes).
    void loadFailed(const QString &path);

private:
    // Escribe el borrador si hace falta. False si no se ha podido.
    bool autosaveDraft();
    // Superpone el cuerpo de un borrador al documento abierto, según su formato.
    void restoreBody(const QString &body, bool whole = false);
    // Lo mismo, pero sin archivo asociado.
    void loadUntitledBody(mdformat::Id format, const QString &body);
    // Lleva el cursor a la posición recordada del archivo actual (si la hay).
    void restoreCursorPosition();

    QTextEdit *m_editor = nullptr;          // editor WYSIWYG (no es propiedad nuestra)
    DocumentIo *m_documentIo = nullptr;
    SplitViewController *m_split = nullptr;
    RecoveryManager *m_recovery = nullptr;
    QWidget *m_parent = nullptr;            // padre de los diálogos
    std::function<void(const QString &)> m_renderBody;
    std::function<bool()> m_diskChanged;
    std::function<bool(const QString &)> m_openElsewhere;

    QTimer *m_autosaveTimer = nullptr;
    bool m_autosaveDirty = false;           // hubo cambios desde el último autoguardado
    std::optional<QString> m_discarded;     // lo que se descartó al pasarlo a otra ventana
    bool m_autosaveFailed = false;          // ya se ha avisado de que no se puede escribir
};

#endif // FILECONTROLLER_H
