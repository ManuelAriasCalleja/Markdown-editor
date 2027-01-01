#ifndef SPLITVIEWCONTROLLER_H
#define SPLITVIEWCONTROLLER_H

/// \file
/// \brief Vista del Markdown crudo: modo fuente, vista dividida y sincronización entre paneles.

#include <QObject>
#include <QList>

#include <functional>

#include "sourcesyntax.h"

class QAction;
class QSplitter;
class QTextEdit;
class QTimer;
class QWidget;
class FocusEditor;
class FindReplaceBar;
class OutlinePanel;
class DocumentIo;

/// Controla la vista del código Markdown crudo: el modo fuente a pantalla
/// completa, la vista dividida (WYSIWYG + fuente lado a lado, ambos editables) y
/// la sincronización con debounce entre los dos paneles.
///
/// Posee el editor de fuente, el QSplitter central y los dos temporizadores de
/// sincronización, junto con la maquinaria de los flags de modo, «fuente sucio» y
/// anti-bucle. El editor WYSIWYG y los colaboradores que necesita (barra de
/// búsqueda, índice, tema) se inyectan por referencia, no son propiedad suya. Los
/// refrescos propios de MainWindow (contador de palabras, acciones contextuales,
/// marca de modificado) se piden por señal.
///
/// Regla de sincronización: solo se actualiza el panel SIN foco, nunca el que el
/// usuario está editando, para no provocar saltos de cursor ni reescribirle el
/// texto. Ver syncSourceFromDocument / syncDocumentFromSource.
///
/// Modo fuente a pantalla completa y vista dividida son excluyentes.
class SplitViewController : public QObject
{
    Q_OBJECT

    friend class TestSplitView;  // pruebas de caracterización (sync interno)

public:
    /// `parent` actúa como padre QObject y como padre de los widgets creados (el
    /// QSplitter y el editor de fuente). `editor` es el editor WYSIWYG ya creado.
    SplitViewController(FocusEditor *editor,
                        FindReplaceBar *findBar,
                        OutlinePanel *outline,
                        QWidget *parent);

    /// Editor de fuente. MainWindow lo necesita para el zoom, el modo sin
    /// distracciones y el filtro de eventos.
    FocusEditor *sourceEditor() const { return m_sourceEditor; }
    /// \brief QSplitter central (para zoom y guardado del estado del divisor).
    QSplitter *splitView() const { return m_splitView; }

    /// Acciones de menú que reflejan/disparan los modos (se conectan a los toggles).
    /// Se fijan tras crear los menús.
    void setModeActions(QAction *sourceModeAction, QAction *splitAction);
    /// \brief Fija la lista de acciones válidas solo en WYSIWYG (se deshabilitan en fuente).
    void setWysiwygActions(const QList<QAction *> &actions) { m_wysiwygActions = actions; }
    /// \brief Fija las acciones que solo tienen sentido en un documento Markdown (valen
    /// en WYSIWYG y en fuente, pero no en un documento literal).
    void setMarkdownActions(const QList<QAction *> &actions) { m_markdownActions = actions; }
    /// \brief Fija las acciones que piden vista previa y las que no valen en una página web.
    void setPreviewActions(const QList<QAction *> &previewOnly, const QList<QAction *> &webNever)
    {
        m_previewOnlyActions = previewOnly;
        m_webNeverActions = webNever;
    }
    /// \brief Fija la acción de comentar, que solo vale en los formatos con comentarios.
    void setCommentAction(QAction *action) { m_commentAction = action; }
    /// \brief ¿El formato del documento tiene comentarios?
    void setCommentable(bool on);
    /// \brief Fija las acciones de dar formato y compactar, que solo valen en datos.
    void setLayoutActions(const QList<QAction *> &actions) { m_layoutActions = actions; }
    /// \brief ¿Se puede dar formato al documento (`mdlayout`)?
    void setLayoutable(bool on);
    /// \brief ¿Tiene esquema el documento literal (`mddataoutline`)?
    void setOutlined(bool on);
    /// \brief Fija la acción «Números de línea», cuyo estado depende del documento.
    void setLineNumbersAction(QAction *action) { m_lineNumbersAction = action; }
    /// \brief Si el contenido es prosa o código: cada uno recuerda aparte si lleva
    /// números de línea.
    void setProse(bool on);
    /// \brief ¿El documento es prosa (Markdown, texto plano)?
    bool isProse() const { return m_prose; }
    /// \brief Muestra u oculta los números de línea según el ajuste guardado.
    void applyLineNumbers();
    /// Renderiza un cuerpo Markdown en el documento WYSIWYG dejándolo plenamente al
    /// día (MainWindow::setBodyMarkdown). Es el único punto de re-render.
    void setRenderBody(std::function<void(const QString &)> fn) { m_renderBody = std::move(fn); }
    /// Lo mismo, pero como una edición más, que se puede deshacer (EditorStack::replaceBody). Es lo
    /// que se usa en la vista dividida, donde el volcado llega en cada pausa.
    void setReplaceBody(std::function<void(const QString &)> fn) { m_replaceBody = std::move(fn); }
    /// \brief De quién es el front matter, por si se escribe uno en el panel de fuente.
    void setDocumentIo(DocumentIo *io) { m_documentIo = io; }

    /// Editor actualmente visible/activo (fuente en modo fuente; en dividido, el que
    /// tenga o haya tenido el último el foco; WYSIWYG en otro caso).
    QTextEdit *activeEditor() const;
    /// \brief Pasa a (o sale de) documento **literal**: el editor de fuente es el único
    /// panel y ES el documento, sin volcado ni sincronización con el WYSIWYG. Para los
    /// demás cuenta como modo fuente (sourceMode() es cierto), pero no se puede salir
    /// de él con los conmutadores de vista: lo decide el formato del archivo.
    void setLiteral(bool on);
    /// \brief El documento literal tiene (o deja de tener) vista previa: «Vista dividida»
    /// pasa a mostrarla, y aparece abierta. Va después de setLiteral().
    /// \param webPage además es una página web.
    void setPreviewable(bool on, bool webPage);
    /// \brief ¿Hay un segundo panel a la vista (la vista dividida o la vista previa)?
    bool hasSidePanel() const { return m_splitMode || m_previewShown; }
    /// \brief ¿El documento es literal (texto plano)?
    bool isLiteral() const { return m_literal; }
    /// \brief Editor donde vive el documento: el de fuente si es literal, si no el
    /// WYSIWYG (aunque se esté viendo su fuente).
    FocusEditor *primaryEditor() const { return m_literal ? m_sourceEditor : m_editor; }
    /// \brief Indica si el modo fuente a pantalla completa está activo.
    bool sourceMode() const { return m_sourceMode; }
    /// \brief Indica si la vista dividida está activa.
    bool splitMode() const { return m_splitMode; }
    /// \brief Indica si el panel de fuente tiene cambios sin volcar al documento.
    bool isSourceDirty() const { return m_sourceDirty; }

    /// \brief Lo escrito en el panel de fuente, con sus espacios duros.
    QString sourceText() const;
    /// \brief El panel de fuente como quedaría en disco: con el front matter del documento delante,
    /// si no está ya escrito en él.
    QString sourceWithFrontMatter() const;
    /// \brief Lo que no es prosa en el panel de fuente; nada si el documento no es Markdown.
    QList<mdsource::Syntax> sourceSyntax() const;

    /// \brief Si el panel de fuente tiene cambios sin volcar, los aplica al documento.
    void commitSourceToDocument();
    /// Refresca el panel de fuente con el Markdown actual del documento (si está
    /// visible). Lo usa MainWindow tras recargar el archivo desde disco.
    void refreshSourceFromDocument();

    /// Guarda/restaura el flag anti-bucle para envolver una sustitución
    /// programática del documento (la usa MainWindow::setBodyMarkdown): los
    /// contentsChanged que provoque no deben realimentar la sincronización.
    /// \return El valor previo del flag, que debe pasarse a endProgrammaticChange().
    bool beginProgrammaticChange();
    /// \brief Restaura el flag anti-bucle al valor devuelto por beginProgrammaticChange().
    void endProgrammaticChange(bool previous) { m_syncing = previous; }

public slots:
    /// \brief Entra/sale del modo fuente a pantalla completa.
    void toggleSourceMode(bool on);
    /// \brief Entra/sale de la vista dividida.
    void toggleSplitView(bool on);
    /// \brief Re-sincroniza el estado habilitado de las acciones WYSIWYG (que son
    /// únicas y compartidas entre pestañas) con el modo de vista de ESTA pestaña.
    /// Lo llama MainWindow::setActiveStack al cambiar de documento, porque la
    /// pestaña anterior pudo dejarlas deshabilitadas (modo fuente).
    void syncActionsToMode();

signals:
    /// \brief El contador de palabras debe recalcularse.
    void wordCountShouldUpdate();
    /// \brief El estado de las acciones de tabla debe refrescarse.
    void tableActionsShouldUpdate();
    /// \brief El estado de las acciones de formato/marcas debe refrescarse.
    void formatActionsShouldUpdate();
    /// \brief El documento se modificó (escritura en el panel de fuente).
    void documentModified();
    /// \brief Hay que mostrar u ocultar la vista previa.
    void previewShownChanged(bool shown);

private:
    void clearSourceDirty();
    void syncSourceFromDocument();
    void syncDocumentFromSource();
    // Llena el panel de fuente desde cero con el Markdown del documento.
    void fillSource();
    // ¿Empieza el panel por un front matter que es (o va a ser) el del documento?
    bool takeFrontMatter(QString *text, QString *frontMatter) const;
    void flushPendingSync(QWidget *losingFocus);
    void onSourceTextChanged();
    void onDocumentContentsChanged();
    void onFocusChanged(QWidget *old, QWidget *now);
    void updateEditorVisibility();
    void setPreviewShown(bool on);
    void updateActionsForFocus();
    void setWysiwygActionsEnabled(bool enabled);
    void syncLineNumbersAction();

    FocusEditor *m_editor = nullptr;        // WYSIWYG (no es propiedad nuestra)
    FocusEditor *m_sourceEditor = nullptr;  // vista de código Markdown crudo
    QSplitter *m_splitView = nullptr;       // contiene WYSIWYG y fuente lado a lado
    FindReplaceBar *m_findBar = nullptr;
    OutlinePanel *m_outline = nullptr;
    QAction *m_sourceModeAction = nullptr;
    QAction *m_splitAction = nullptr;
    QAction *m_lineNumbersAction = nullptr;
    QAction *m_commentAction = nullptr;
    QList<QAction *> m_layoutActions;
    QList<QAction *> m_wysiwygActions;
    QList<QAction *> m_markdownActions;
    QList<QAction *> m_previewOnlyActions;
    QList<QAction *> m_webNeverActions;
    std::function<void(const QString &)> m_renderBody;
    std::function<void(const QString &)> m_replaceBody;
    DocumentIo *m_documentIo = nullptr;
    // El front matter se ha escrito en el panel de fuente, y ahí sigue: lo que diga el panel manda.
    bool m_frontMatterInSource = false;
    // El Markdown del documento la última vez que los dos paneles coincidieron.
    QString m_syncedMarkdown;
    qsizetype m_undoableText = 0;  // lo que llevan guardado los volcados en el historial

    bool m_literal = false;                 // documento de texto plano (implica m_sourceMode)
    bool m_prose = true;                    // Markdown o texto plano, no código
    bool m_commentable = false;
    bool m_layoutable = false;
    bool m_outlined = false;
    bool m_previewable = false;             // literal con vista previa
    bool m_webPage = false;
    bool m_previewShown = false;
    bool m_sourceMode = false;              // fuente a pantalla completa
    bool m_splitMode = false;               // WYSIWYG + fuente lado a lado
    bool m_sourceDirty = false;             // el fuente tiene cambios sin volcar
    bool m_sourceActive = false;            // el último panel con el foco es el de fuente
    bool m_syncing = false;                 // actualización programática en curso (anti-bucle)
    QTimer *m_syncToSourceTimer = nullptr;  // debounce WYSIWYG -> fuente
    QTimer *m_syncToDocTimer = nullptr;     // debounce fuente -> WYSIWYG
};

#endif // SPLITVIEWCONTROLLER_H
