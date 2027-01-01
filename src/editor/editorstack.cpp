/// \file
/// \brief Implementación de EditorStack: cableado del editor y sus colaboradores por documento.

#include "editorstack.h"

#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMimeData>
#include <QPalette>
#include <QSplitter>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTextFragment>
#include <QTextTable>
#include <QTextFrame>
#include <QTextList>
#include <QTextTable>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

#include "anchorobject.h"
#include "codehighlighter.h"
#include "diagramcontroller.h"
#include "diskwatcher.h"
#include "documentio.h"
#include "exportcontroller.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "formatcontroller.h"
#include "formulacontroller.h"
#include "datacheck.h"
#include "datalayout.h"
#include "dataoutline.h"
#include "quotes.h"
#include "sourcehighlighter.h"
#include "htmlpreview.h"
#include "insertcontroller.h"
#include "linehighlight.h"
#include "literalhighlighter.h"
#include "literaltext.h"
#include "markdownrender.h"
#include "markdowntidy.h"
#include "mathblocks.h"
#include "codeblock.h"
#include "codeedit.h"
#include "codeblockoverlay.h"
#include "tabletoolbar.h"
#include "tableedit.h"
#include "typography.h"
#include "typewriter.h"
#include "webbrowser.h"
#include "outlinepanel.h"
#include "rawhtml.h"
#include "recoverymanager.h"
#include "spellcontroller.h"
#include "docclipboard.h"
#include "richpaste.h"
#include "splitviewcontroller.h"
#include "imageobject.h"
#include "tablecontroller.h"
#include "themecontroller.h"

EditorStack::EditorStack(FindReplaceBar *findBar, OutlinePanel *outline,
                         ThemeController *theme, QWidget *parent)
    : QWidget(parent)
    , m_theme(theme)
    , m_findBar(findBar)
    , m_outline(outline)
{
    m_editor = new FocusEditor(this);
    m_editor->setAcceptRichText(true);
    // Nombre accesible (lectores de pantalla): distingue este editor visual del de
    // código fuente, que comparten clase y son visibles a la vez en vista dividida.
    m_editor->setAccessibleName(tr("Editor del documento"));
    // La descripción aclara que el nombre no transmite: es un editor WYSIWYG.
    m_editor->setAccessibleDescription(
        tr("Editor visual: el formato se aplica sobre el texto renderizado, sin ver "
           "la sintaxis Markdown."));
    // Pista sutil en el documento vacío (solo se ve cuando no hay texto).
    m_editor->setPlaceholderText(
        tr("Empieza a escribir. Da formato con la barra o tecleando Markdown."));
    // Resaltado de sintaxis de los bloques de código.
    m_highlighter = new CodeBlockHighlighter(m_editor->document());
    // Lo que entre en el documento, por donde sea, con el interlineado y el borde de tabla del
    // resto. Qt avisa antes de colocar el texto, así que no hay que colocarlo dos veces.
    connect(m_editor->document(), &QTextDocument::contentsChange, this, [this] { styleDocument(); });

    // Handler de imágenes: las dimensiona al zoom (nativo · factor) sustituyendo al de
    // Qt. El documento del editor es estable (setMarkdown no lo reemplaza), así que
    // basta registrarlo una vez. setContentScale le pasa el factor del zoom.
    m_imageObject = new ImageObject(this);
    ImageObject::registerOn(m_editor->document(), m_imageObject);
    AnchorObject::registerOn(m_editor->document(), new AnchorObject(this));

    // Overlay (etiqueta de lenguaje + copiar) que aparece al pasar el ratón por un
    // bloque de código. Es hijo del viewport; presentación pura, no toca el documento.
    m_codeOverlay = new CodeBlockOverlay(m_editor->viewport());
    m_codeOverlay->hide();
    connect(m_codeOverlay, &CodeBlockOverlay::copyRequested, this, [this] {
        const mdcodeblock::Group g =
            mdcodeblock::groupAt(m_editor->document(), m_codeOverlayFirstBlock);
        if (g.valid)
            QApplication::clipboard()->setText(
                mdcodeblock::groupText(m_editor->document(), g));
    });
    connect(m_codeOverlay, &CodeBlockOverlay::languageRequested, this, [this] {
        m_editor->setFocus();  // ver la barra de tabla
        // Sitúa el cursor en el grupo bajo el ratón y reusa el diálogo de lenguaje.
        const QTextBlock b = m_editor->document()->findBlockByNumber(m_codeOverlayFirstBlock);
        if (b.isValid())
            m_editor->setTextCursor(QTextCursor(b));
        m_format->setCodeLanguage();
        hideCodeBlockOverlay();
    });
    // Al desplazar o cambiar el texto, el overlay quedaría mal colocado: se oculta y
    // reaparece en el próximo movimiento del ratón.
    connect(m_editor->verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this] { hideCodeBlockOverlay(); });
    connect(m_editor->document(), &QTextDocument::contentsChange, this,
            [this] { hideCodeBlockOverlay(); });

    // Fila de herramientas de tabla: aparece encima del editor cuando el cursor está
    // en una tabla. NO flota sobre el documento (antes sí, y tapaba la última línea
    // del párrafo anterior a la tabla, que era ilegible bajo los iconos opacos).
    m_tableBar = new TableToolbar(this);
    m_tableBar->hide();
    connect(m_tableBar, &TableToolbar::operationRequested, this, [this](TableToolbar::Op op) {
        // Con el foco en el panel de código, lo siguiente que se teclee allí borraría el cambio.
        // Al quitárselo, además, se vuelca antes lo que tenga pendiente.
        m_editor->setFocus();
        switch (op) {
        case TableToolbar::RowInsert:   m_table->insertRow(true); break;
        case TableToolbar::RowDelete:   m_table->deleteRow(); break;
        case TableToolbar::ColInsert:   m_table->insertColumn(true); break;
        case TableToolbar::ColDelete:   m_table->deleteColumn(); break;
        case TableToolbar::AlignLeft:   m_table->alignColumn(Qt::AlignLeft); break;
        case TableToolbar::AlignCenter: m_table->alignColumn(Qt::AlignHCenter); break;
        case TableToolbar::AlignRight:  m_table->alignColumn(Qt::AlignRight); break;
        }
        updateTableToolbar();  // el cambio altera la geometría: reposiciona o esconde
    });
    connect(m_editor, &QTextEdit::cursorPositionChanged, this,
            &EditorStack::updateTableToolbar);
    // Ya no hace falta ocultarla al desplazar: al ser una fila, no hay posición sobre
    // el documento que pueda quedarse obsoleta.

    // Previsualización de diagramas (Mermaid/PlantUML) bajo cada bloque de código.
    m_diagrams = new DiagramController(m_editor, this);
    connect(m_editor->document(), &QTextDocument::contentsChanged,
            m_diagrams, &DiagramController::scheduleRefresh);
    // Los fallos de render «asentados» avisan al usuario en la barra de estado.
    connect(m_diagrams, &DiagramController::statusMessage, this, &EditorStack::statusMessage);

    // E/S del documento. El control del tema es ÚNICO de la ventana (lo pasa
    // MainWindow); aquí solo se guarda el puntero —no se posee— y se reapunta a este
    // editor cuando la pestaña se activa (ThemeController::retarget).
    m_documentIo = new DocumentIo(m_editor, this);
    // El color de atenuación del foco de línea se deriva de la paleta; al cambiar
    // de tema hay que rehacerlo (si no, se quedaría con el color del tema anterior).
    connect(m_theme, &ThemeController::themeChanged, this, [this] {
        rebuildExtraSelections(m_editor);
        rebuildExtraSelections(m_split->sourceEditor());
        updateTableToolbar();
        if (styleDocument())
            m_editor->viewport()->update();
    });

    // Corrector ortográfico: posee el motor (lo enchufa al highlighter) y el menú
    // contextual de sugerencias.
    m_spell = new SpellController(m_editor, m_highlighter, m_documentIo, this);
    connect(m_spell, &SpellController::statusMessage, this, &EditorStack::statusMessage);

    m_editor->setBeforeInsertHandler([this] { m_diagrams->prepareInsertion(); });
    // Al pegar/soltar una imagen, guardarla a disco e insertar `![](ruta)` en vez
    // de incrustarla (el lambda consulta m_insert en tiempo de pegado).
    m_editor->setMimeInsertHandler([this](const QMimeData *src) {
        return (!mdrichpaste::prefersHtml(src) && m_insert->handlePastedImage(src))
               || m_insert->handlePastedUrl(src);
    });

    // Vista de código fuente / dividida (posee el editor de fuente y el QSplitter
    // central). Usa la barra de búsqueda y el esquema compartidos de la ventana.
    m_split = new SplitViewController(m_editor, m_findBar, m_outline, this);
    // Una imagen, también en el código; en un documento de texto no hay dónde ponerla.
    m_split->sourceEditor()->setMimeInsertHandler([this](const QMimeData *src) {
        return !m_documentIo->format().literal && !src->hasText()
               && m_insert->handlePastedImage(src, m_split->sourceEditor());
    });
    connect(m_split->sourceEditor(), &QTextEdit::cursorPositionChanged,
            this, &EditorStack::wordCountShouldUpdate);
    connect(m_split->sourceEditor(), &QTextEdit::cursorPositionChanged,
            this, &EditorStack::cursorMoved);
    connect(m_split->sourceEditor(), &QTextEdit::cursorPositionChanged,
            this, [this] { centerCursorLine(m_split->sourceEditor());
                           rebuildExtraSelections(m_split->sourceEditor()); });
    connect(m_split->sourceEditor(), &QTextEdit::selectionChanged,
            this, &EditorStack::wordCountShouldUpdate);
    connect(m_split, &SplitViewController::wordCountShouldUpdate,
            this, &EditorStack::wordCountShouldUpdate);
    connect(m_split, &SplitViewController::formatActionsShouldUpdate,
            this, &EditorStack::refreshFormatActions);
    connect(m_split, &SplitViewController::documentModified, this, [this] {
        // En un literal se compara de verdad (deshacer hasta el principio lo deja
        // limpio); el fuente de un Markdown cuenta como cambio hasta que se vuelca.
        emit windowModifiedChanged(hasChanges());
    });
    // Los formatos literales (texto plano) viven en el editor de fuente.
    m_documentIo->setLiteralEditor(m_split->sourceEditor());
    connect(m_documentIo, &DocumentIo::formatChanged, this,
            [this](const mdformat::Format &format) {
        m_split->setProse(format.prose);
        m_split->setLiteral(format.literal);
        // Solo la prosa literal se corrige; la fuente de un Markdown no lleva resaltador.
        m_literalHighlighter->setDocument(
            format.literal && format.prose ? m_split->sourceEditor()->document() : nullptr);
        m_sourceHighlighter->attach(m_split->sourceEditor()->document(), format.syntax);
        m_split->setPreviewable(format.preview != mdformat::Preview::None, format.webPage);
        m_split->setCommentable(
            !mdcode::commentFor(format.syntax, QString()).open.isEmpty());
        m_split->setLayoutable(mdlayout::supports(format));
        m_split->setOutlined(mddataoutline::supports(format.syntax));
        checkSyntax();  // retira el error del documento anterior
    });
    m_sourceHighlighter = new SourceHighlighter(this);
    m_sourceHighlighter->setSyntaxColors(mdtheme::specFor(m_theme->currentTheme()).syntax);
    connect(m_theme, &ThemeController::themeChanged, m_sourceHighlighter,
            [this](mdtheme::ThemeId id) {
        m_sourceHighlighter->setSyntaxColors(mdtheme::specFor(id).syntax);
    });
    m_literalHighlighter = new LiteralHighlighter(this);
    m_spell->setLiteralEditor(m_split->sourceEditor(), m_literalHighlighter);
    m_split->setRenderBody([this](const QString &body) { setBodyMarkdown(body); });
    m_split->setReplaceBody([this](const QString &body) { replaceBody(body); });
    m_split->setDocumentIo(m_documentIo);

    // La vista (QSplitter con WYSIWYG + fuente) es el contenido de este widget, con la
    // fila de herramientas de tabla encima (oculta salvo dentro de una tabla).
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_tableBar);

    // El JSON y el XML se comprueban en cada pausa al escribir.
    m_checkTimer = new QTimer(this);
    m_checkTimer->setSingleShot(true);
    m_checkTimer->setInterval(400);
    connect(m_checkTimer, &QTimer::timeout, this, &EditorStack::checkSyntax);
    // Con m_documentIo de contexto: al cerrar la pestaña, el resaltador que se suelta emite
    // un último textChanged cuando ese objeto ya no existe.
    connect(m_split->sourceEditor(), &QTextEdit::textChanged, m_documentIo, [this] {
        if (m_documentIo->format().check != mdformat::Check::None)
            m_checkTimer->start();
    });
    connect(m_documentIo, &DocumentIo::documentLoaded, this, &EditorStack::checkSyntax);

    // Vista previa de las páginas web y los dibujos, a la derecha de su código.
    m_preview = new HtmlPreview(this);
    m_previewSplitter = new QSplitter(Qt::Horizontal, this);
    m_previewSplitter->addWidget(m_split->splitView());
    m_previewSplitter->addWidget(m_preview);
    m_previewSplitter->setStretchFactor(0, 1);
    m_previewSplitter->setStretchFactor(1, 1);
    m_preview->hide();
    layout->addWidget(m_previewSplitter);
    m_previewTimer = new QTimer(this);
    m_previewTimer->setSingleShot(true);
    m_previewTimer->setInterval(300);
    connect(m_previewTimer, &QTimer::timeout, this, &EditorStack::refreshPreview);
    connect(m_split->sourceEditor(), &QTextEdit::textChanged, this, [this] {
        if (!m_preview->isHidden())
            m_previewTimer->start();
    });
    connect(m_documentIo, &DocumentIo::folderChanged, this, &EditorStack::refreshPreview,
            Qt::QueuedConnection);  // cuando ya conozca la ruta nueva
    connect(m_documentIo, &DocumentIo::documentLoaded, this, [this] {
        ++m_contentRevision;
        m_preview->clear();  // que no quede el dibujo del documento anterior
        refreshPreview();
    });
    connect(m_split, &SplitViewController::previewShownChanged, this,
            &EditorStack::setPreviewShown);
    connect(m_preview, &HtmlPreview::linkActivated, this, &EditorStack::previewLinkActivated);
    connect(m_preview, &HtmlPreview::browserRequested, this, &EditorStack::openInBrowser);

    // Comandos de formato y sincronización de sus acciones con el cursor.
    m_format = new FormatController(m_editor, m_highlighter, this);
    connect(m_format, &FormatController::statusMessage, this, &EditorStack::statusMessage);

    // Edición de tablas (contextual).
    m_table = new TableController(m_editor, m_split, m_documentIo, this);
    connect(m_split, &SplitViewController::tableActionsShouldUpdate,
            this, &EditorStack::refreshTableActions);
    // Al pasar a modo fuente el cursor del WYSIWYG no se mueve, así que su
    // cursorPositionChanged no llega: sin esto, la fila se quedaría visible sobre un
    // editor de código donde no pinta nada.
    connect(m_split, &SplitViewController::tableActionsShouldUpdate,
            this, &EditorStack::updateTableToolbar);
    connect(m_table, &TableController::modifiedChanged,
            this, &EditorStack::windowModifiedChanged);
    connect(m_format, &FormatController::actionsUpdated,
            this, &EditorStack::refreshTableActions);

    // Fórmulas TeX (insertar/editar/proteger).
    m_formula = new FormulaController(m_editor, this);
    connect(m_formula, &FormulaController::statusMessage, this, &EditorStack::statusMessage);
    connect(m_formula, &FormulaController::aboutToInsert,
            m_diagrams, &DiagramController::prepareInsertion);

    // Inserción (enlaces, imágenes, tablas, regla).
    m_insert = new InsertController(m_editor, m_documentIo, this);
    connect(m_insert, &InsertController::formatActionsShouldRefresh,
            m_format, &FormatController::updateActions);
    connect(m_insert, &InsertController::aboutToInsert, this, &EditorStack::prepareInsertion);

    // Exportación e impresión.
    m_export = new ExportController(m_editor, m_documentIo, m_split, this);
    connect(m_export, &ExportController::statusMessage, this, &EditorStack::statusMessage);

    // Operaciones de archivo + autoguardado del borrador.
    m_recovery = new RecoveryManager(this);
    m_file = new FileController(m_editor, m_documentIo, m_split, m_recovery, this);
    m_file->setRenderBody([this](const QString &body) { setBodyMarkdown(body); });
    m_file->setDiskChanged([this] { return m_diskWatcher->differsFromDisk(); });
    connect(m_file, &FileController::statusMessage, this, &EditorStack::statusMessage);
    connect(m_file, &FileController::windowModifiedChanged,
            this, &EditorStack::windowModifiedChanged);
    connect(m_file, &FileController::loadFailed, this, &EditorStack::loadFailed);
    // Escribir en cualquiera de los dos editores marca el borrador como pendiente.
    connect(m_editor, &QTextEdit::textChanged, m_file, &FileController::markDirty);
    connect(m_split->sourceEditor(), &QTextEdit::textChanged, m_file, &FileController::markDirty);

    // Los botones de formato reflejan lo que hay bajo el cursor.
    connect(m_editor, &QTextEdit::currentCharFormatChanged,
            this, &EditorStack::refreshFormatActions);
    connect(m_editor, &QTextEdit::cursorPositionChanged,
            this, &EditorStack::refreshFormatActions);
    connect(m_editor, &QTextEdit::cursorPositionChanged,
            this, &EditorStack::announceFormulaUnderCursor);
    connect(m_editor, &QTextEdit::cursorPositionChanged,
            this, &EditorStack::cursorMoved);
    connect(m_editor, &QTextEdit::cursorPositionChanged,
            this, [this] { centerCursorLine(m_editor); rebuildExtraSelections(m_editor); });
    // Marca «modificado» comparando con la línea base (DocumentIo).
    m_modifiedTimer = new QTimer(this);
    m_modifiedTimer->setSingleShot(true);
    connect(m_modifiedTimer, &QTimer::timeout, this, &EditorStack::checkModified);
    connect(m_editor->document(), &QTextDocument::contentsChanged,
            this, &EditorStack::scheduleModifiedCheck);
    connect(this, &EditorStack::windowModifiedChanged, this,
            [this](bool modified) { m_shownModified = modified; });
    // Contador al día con el contenido y la selección.
    connect(m_editor, &QTextEdit::textChanged, this, &EditorStack::wordCountShouldUpdate);
    connect(m_editor, &QTextEdit::selectionChanged, this, &EditorStack::wordCountShouldUpdate);
    // La selección puede cambiar sin que se mueva el cursor (al seleccionar todo, p. ej.).
    connect(m_editor, &QTextEdit::selectionChanged,
            this, [this] { updateSelectionColors(m_editor); });
    connect(m_split->sourceEditor(), &QTextEdit::selectionChanged,
            this, [this] { updateSelectionColors(m_split->sourceEditor()); });
    for (FocusEditor *ed : {m_editor, m_split->sourceEditor()}) {
        const auto refresh = [this, ed] { refreshVisibleMatches(ed); };
        connect(ed->verticalScrollBar(), &QScrollBar::valueChanged, this, refresh);
        connect(ed->verticalScrollBar(), &QScrollBar::rangeChanged, this, refresh);
        ed->setResizeHandler([this, ed, refresh] {
            refresh();
            if (ed == activeEditor())
                centerCursorLine(ed);
        });
        ed->viewport()->installEventFilter(this);
    }

    m_centerTimer = new QTimer(this);
    m_centerTimer->setSingleShot(true);
    connect(m_centerTimer, &QTimer::timeout, this, [this] {
        if (!activeEditor()->textCursor().hasSelection())
            centerCursorLine(activeEditor());
    });

    // El archivo actual sube a la ventana (título + recientes + vigilancia).
    connect(m_documentIo, &DocumentIo::currentFileChanged,
            this, &EditorStack::currentFileChanged);
    // Un documento nuevo no pasa por documentLoaded, y vaciarlo quita el interlineado.
    connect(m_documentIo, &DocumentIo::currentFileChanged, this, [this](const QString &path) {
        m_shownModified = false;  // recién abierto, guardado o nuevo
        if (!path.isEmpty())
            return;
        styleDocument();
        m_editor->document()->clearUndoRedoStacks();
    });

    // Vigilancia de cambios externos del archivo abierto.
    m_diskWatcher = new DiskWatcher(this);
    connect(m_documentIo, &DocumentIo::currentFileChanged, m_diskWatcher,
            [this](const QString &path) { m_diskWatcher->watch(path, m_documentIo->diskBytes()); });
    connect(m_diskWatcher, &DiskWatcher::externalChange,
            this, &EditorStack::diskExternalChange);
    const auto setMissing = [this](bool missing) {
        m_documentIo->setMissingOnDisk(missing);
        m_file->markDirty();  // pone o quita la copia de recuperación
        emit windowModifiedChanged(hasChanges());
    };
    connect(m_diskWatcher, &DiskWatcher::vanished, this, [this, setMissing] {
        setMissing(true);
        emit diskVanished();
    });
    connect(m_diskWatcher, &DiskWatcher::returned, this, [setMissing] { setMissing(false); });

    // Al cargar: avisar a la ventana (reconstruye el esquema), aplicar la tipografía y reajustar
    // el idioma del corrector. El orden importa, por eso van en esta secuencia.
    connect(m_documentIo, &DocumentIo::documentLoaded, this, &EditorStack::documentLoaded);
    connect(m_documentIo, &DocumentIo::documentLoaded, this,
            [this] { mdtypography::apply(m_editor->document()); });
    // Con el foco en el código la sincronización no lo toca: seguiría enseñando el documento
    // anterior, y al teclear en él se guardaría encima del recién abierto.
    connect(m_documentIo, &DocumentIo::documentLoaded,
            m_split, &SplitViewController::refreshSourceFromDocument);
    connect(m_documentIo, &DocumentIo::documentLoaded,
            m_spell, &SpellController::applyLanguage);
    // Tras cargar, reaplica el foco de línea: setTypewriterMode pudo correr con el
    // documento aún vacío (al configurar la pestaña), antes de tener contenido.
    connect(m_documentIo, &DocumentIo::documentLoaded, this, [this] {
        rebuildExtraSelections(m_editor);
        rebuildExtraSelections(m_split->sourceEditor());
        // Cargar no es una edición: sin esto, Ctrl+Z nada más abrir un archivo deshacía la
        // carga, y el documento se quedaba en blanco.
        m_editor->document()->clearUndoRedoStacks();
        checkModified();  // una sola vez, por todos los cambios de la carga
    });
}

bool EditorStack::hasChanges() const
{
    return m_split->isSourceDirty() || m_documentIo->isModified();
}

void EditorStack::scheduleModifiedCheck()
{
    // Comparar es escribir el documento entero, y esto pasa con cada tecla: con uno pequeño no se
    // nota, pero con los demás se escribía a saltos.
    constexpr int kSmall = 4000;
    if (m_editor->document()->characterCount() < kSmall)
        checkModified();
    else if (m_shownModified)
        m_modifiedTimer->start(m_modifiedPause);  // falta saber si se ha vuelto a lo guardado
    else if (!m_modifiedTimer->isActive())
        m_modifiedTimer->start(250);
}

void EditorStack::checkModified()
{
    m_modifiedTimer->stop();
    QElapsedTimer spent;
    spent.start();
    const bool modified = m_documentIo->isModified();
    m_modifiedPause = int(qBound(qint64(400), spent.elapsed() * 4, qint64(3000)));
    emit windowModifiedChanged(modified);
}

void EditorStack::refreshTableActions()
{
    if (m_active)
        m_table->updateActions();
}

void EditorStack::refreshFormatActions()
{
    // Con el WYSIWYG oculto, o escribiendo en el código de al lado, sus acciones están
    // deshabilitadas: updateActions() las volvería a habilitar y actuarían sobre el otro editor.
    // De otra pestaña, son las de la que se está viendo.
    if (m_active && activeEditor() == m_editor)
        m_format->updateActions();
}

void EditorStack::setPreviewShown(bool shown)
{
    m_preview->setVisible(shown);
    if (shown) {
        // A medias, salvo que el usuario ya hubiera movido el divisor en esta pestaña.
        const QList<int> sizes = m_previewSplitter->sizes();
        if (!m_previewSized || sizes.value(0) < 50 || sizes.value(1) < 50)
            m_previewSplitter->setSizes({1000, 1000});  // proporciones, no píxeles
        m_previewSized = true;
        refreshPreview();
    } else {
        m_previewTimer->stop();
        m_preview->clear();  // no retener la página ni sus imágenes
    }
}

void EditorStack::refreshPreview()
{
    m_previewTimer->stop();
    if (m_preview->isHidden())
        return;
    QElapsedTimer spent;
    spent.start();
    const QString file = m_documentIo->currentFile();
    m_preview->setFont(m_editor->font());  // sigue al zoom
    if (m_documentIo->format().preview == mdformat::Preview::Image)
        m_preview->setSvg(m_documentIo->literalText());
    else
        m_preview->setContent(m_documentIo->literalText(),
                              file.isEmpty()
                                  ? QUrl()
                                  : QUrl::fromLocalFile(QFileInfo(file).absolutePath()
                                                        + QLatin1Char('/')));
    // Una página grande tarda en dibujarse: se espera a una pausa más larga, para no
    // frenar a quien escribe.
    m_previewTimer->setInterval(int(qBound(qint64(300), spent.elapsed() * 4, qint64(3000))));
}

void EditorStack::checkSyntax()
{
    m_checkTimer->stop();
    QElapsedTimer spent;
    spent.start();
    const mdformat::Format &format = m_documentIo->format();
    const auto problem = format.literal ? mdcheck::check(m_documentIo->literalText(), format.check)
                                        : std::nullopt;
    // Como la vista previa: con un archivo enorme se espera a una pausa más larga.
    m_checkTimer->setInterval(int(qBound(qint64(400), spent.elapsed() * 4, qint64(3000))));
    if (!problem && m_problem.isEmpty())
        return;

    m_problem = problem ? problem->message : QString();
    m_problemAt = QTextCursor();
    if (problem) {
        QTextDocument *doc = m_split->sourceEditor()->document();
        const int last = doc->characterCount() - 1;
        // Un salto de línea no se puede subrayar: se retrocede hasta lo último escrito.
        int at = qBound(0, problem->position, qMax(0, last - 1));
        while (at > 0 && doc->characterAt(at).isSpace())
            --at;
        m_problemAt = QTextCursor(doc);
        m_problemAt.setPosition(at);
        m_problemAt.setPosition(qMin(at + 1, last), QTextCursor::KeepAnchor);
    }
    rebuildExtraSelections(m_split->sourceEditor());
    emit problemChanged();
}

QString EditorStack::problemText() const
{
    if (m_problem.isEmpty())
        return QString();
    const QTextBlock block =
        m_split->sourceEditor()->document()->findBlock(m_problemAt.selectionStart());
    return tr("Línea %1: %2").arg(QString::number(block.blockNumber() + 1), m_problem);
}

void EditorStack::goToProblem()
{
    if (m_problem.isEmpty())
        return;
    FocusEditor *editor = m_split->sourceEditor();
    QTextCursor cursor = m_problemAt;
    cursor.setPosition(cursor.selectionStart());
    editor->setTextCursor(cursor);
    editor->ensureCursorVisible();
    editor->setFocus();
}

QList<QTextEdit::ExtraSelection> EditorStack::problemSelections(QTextEdit *ed) const
{
    if (m_problem.isEmpty() || ed != m_split->sourceEditor() || !m_problemAt.hasSelection())
        return {};
    QTextEdit::ExtraSelection sel;
    sel.cursor = m_problemAt;
    sel.format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
    sel.format.setUnderlineColor(QColor(0xe0, 0x40, 0x40));
    // El subrayado de un solo signo (una coma) casi no se ve.
    sel.format.setBackground(QColor(0xe0, 0x40, 0x40, 0x50));
    return {sel};
}

bool EditorStack::isCode() const
{
    return m_documentIo->format().literal && !m_documentIo->format().prose;
}

QList<QTextEdit::ExtraSelection> EditorStack::bracketSelections(QTextEdit *ed) const
{
    if (ed != m_split->sourceEditor() || !isCode() || ed->textCursor().hasSelection())
        return {};
    const auto pair = mdcode::matchingBrackets(ed->document(), ed->textCursor().position(),
                                               m_documentIo->format().syntax);
    if (!pair)
        return {};
    QList<QTextEdit::ExtraSelection> selections;
    for (const int at : {pair->first, pair->second}) {
        QTextEdit::ExtraSelection sel;
        sel.cursor = QTextCursor(ed->document());
        sel.cursor.setPosition(at);
        sel.cursor.setPosition(at + 1, QTextCursor::KeepAnchor);
        // Translúcido: se distingue sobre el fondo de cualquier tema.
        sel.format.setBackground(QColor(0x40, 0x90, 0xe0, 0x70));
        selections << sel;
    }
    return selections;
}

bool EditorStack::handleCodeKey(const QKeyEvent *event)
{
    if (!isCode())
        return false;
    QTextEdit *ed = m_split->sourceEditor();
    const mdformat::Syntax syntax = m_documentIo->format().syntax;
    const auto mods = event->modifiers() & ~Qt::KeypadModifier;
    const bool plain = mods == Qt::NoModifier || mods == Qt::ShiftModifier;
    QTextCursor cursor = ed->textCursor();
    if (!plain) {
        // AltGr llega como Ctrl+Alt en Windows, y con él se escriben `[` y `{`.
        const bool altGr = mods.testFlag(Qt::GroupSwitchModifier)
                           || (mods & (Qt::ControlModifier | Qt::AltModifier))
                                  == (Qt::ControlModifier | Qt::AltModifier);
        if (!altGr)
            return false;
    }
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (!plain)
            return false;
        mdcode::newLine(cursor, syntax, mdcode::indentUnit(ed->document(), syntax));
        break;
    case Qt::Key_Tab:
        if (mods != Qt::NoModifier)
            return false;
        mdcode::indent(cursor, mdcode::indentUnit(ed->document(), syntax));
        break;
    case Qt::Key_Backtab:
        if (!plain)
            return false;
        mdcode::unindent(cursor, mdcode::indentUnit(ed->document(), syntax));
        break;
    default:
        // Sin saber qué lenguaje es, se escribe lo que se teclea.
        if (syntax == mdformat::Syntax::None || event->text().size() != 1
            || !mdcode::typePair(cursor, event->text().at(0)))
            return false;
    }
    ed->setTextCursor(cursor);
    ed->ensureCursorVisible();
    return true;
}

void EditorStack::toggleComment()
{
    if (!isCode())
        return;
    QTextEdit *ed = m_split->sourceEditor();
    const mdcode::Comment comment =
        mdcode::commentFor(m_documentIo->format().syntax,
                           QFileInfo(m_documentIo->currentFile()).suffix());
    if (comment.open.isEmpty())
        return;
    QTextCursor cursor = ed->textCursor();
    if (!mdcode::toggleComment(cursor, comment)) {
        emit statusMessage(tr("No se puede comentar: dentro ya hay un comentario o «%1»")
                               .arg(comment.forbidden), 5000);
        return;
    }
    ed->setTextCursor(cursor);
    ed->ensureCursorVisible();
}

void EditorStack::layOutData(bool compact)
{
    const mdformat::Format &format = m_documentIo->format();
    if (!mdlayout::supports(format))
        return;
    checkSyntax();  // puede haber una pausa pendiente
    if (!m_problem.isEmpty()) {
        goToProblem();
        emit statusMessage(tr("Antes hay que corregir el error. %1").arg(problemText()), 5000);
        return;
    }
    QTextEdit *ed = m_split->sourceEditor();
    const QString text = m_documentIo->literalText();
    if (text.trimmed().isEmpty())
        return;
    const std::optional<QString> result =
        compact ? mdlayout::compact(text, format.check)
                : mdlayout::pretty(text, format.check,
                                   mdcode::indentUnit(ed->document(), format.syntax));
    if (!result) {
        emit statusMessage(tr("No se le puede dar formato: tiene demasiados niveles"), 5000);
        return;
    }
    if (*result == text) {
        emit statusMessage(tr("No hay nada que cambiar"), 3000);
        return;
    }
    // Con cientos de miles de líneas, Qt tarda segundos en colocarlas.
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    QTextCursor cursor = ed->textCursor();
    const int place = mdlayout::samePlace(text, cursor.position(), *result);
    cursor.beginEditBlock();
    cursor.select(QTextCursor::Document);
    cursor.insertText(*result);
    cursor.endEditBlock();
    cursor.setPosition(place);
    ed->setTextCursor(cursor);
    ed->ensureCursorVisible();
    QGuiApplication::restoreOverrideCursor();
}

void EditorStack::openInBrowser()
{
    if ((m_documentIo->isModified() || m_documentIo->currentFile().isEmpty())
        && !m_file->maybeSave())
        return;
    // Pudo guardarse como otra cosa (.txt), que no es para el navegador.
    const QString file = m_documentIo->format().preview != mdformat::Preview::None
                             ? m_documentIo->currentFile() : QString();
    if (!file.isEmpty() && !mdbrowser::open(file))
        emit statusMessage(tr("No se pudo abrir el navegador."), 5000);
}

QTextEdit *EditorStack::activeEditor() const
{
    return m_split->activeEditor();
}

bool EditorStack::styleDocument()
{
    // De la paleta de la aplicación: al cambiar de tema, a la del editor aún no le ha llegado.
    return mdtypography::styleFormats(m_editor->document(), m_lineSpacing,
                                      QApplication::palette().color(QPalette::Mid));
}

void EditorStack::updateCodeBlockOverlay(const QPoint &viewportPos)
{
    const QTextCursor cur = m_editor->cursorForPosition(viewportPos);
    const mdcodeblock::Group g = mdcodeblock::groupAt(m_editor->document(), cur.blockNumber());
    if (!g.valid) {
        hideCodeBlockOverlay();
        return;
    }
    m_codeOverlayFirstBlock = g.firstBlock;
    m_codeOverlay->setLanguage(g.language);
    // Esquina superior derecha del primer bloque del grupo (cursorRect da coordenadas
    // de viewport, con scroll y columna centrada ya aplicados).
    const QTextBlock top = m_editor->document()->findBlockByNumber(g.firstBlock);
    const QRect r = m_editor->cursorRect(QTextCursor(top));
    const int x = m_editor->viewport()->width() - m_codeOverlay->width() - 6;
    m_codeOverlay->move(qMax(0, x), r.top() + 2);
    m_codeOverlay->show();
    m_codeOverlay->raise();
}

void EditorStack::hideCodeBlockOverlay()
{
    if (m_codeOverlay)
        m_codeOverlay->hide();
}

void EditorStack::updateTableToolbar()
{
    // Solo con el cursor dentro de una tabla, y solo si el editor WYSIWYG está a la
    // vista: en modo fuente el cursor de este editor no se mueve y seguiría diciendo
    // que está en una tabla que el usuario ya no ve.
    const bool inTable = m_editor->textCursor().currentTable() != nullptr
                         && !m_split->sourceMode();
    if (!inTable) {
        m_tableBar->hide();
        return;
    }
    // Los iconos siguen al tema (color del texto) y al zoom (tamaño acorde a la fuente
    // del editor). Se repintan solo cuando alguno de los dos cambia: la fila ahora
    // permanece visible mientras se recorre la tabla, así que no basta con hacerlo al
    // aparecer (se quedaría con el color o el tamaño anteriores), ni conviene rehacerlo
    // en cada movimiento del cursor.
    const QColor ink = QApplication::palette().color(QPalette::Text);  // ver styleDocument
    const int px = qMax(12, int(m_editor->fontMetrics().height() * 0.85));
    if (ink != m_tableBarInk || px != m_tableBarIconPx) {
        m_tableBarInk = ink;
        m_tableBarIconPx = px;
        m_tableBar->applyIcons(ink, px, m_editor->devicePixelRatioF());
    }
    m_tableBar->show();
}

bool EditorStack::navigateTableCell(bool forward)
{
    QTextCursor cursor = m_editor->textCursor();
    QTextTable *table = cursor.currentTable();
    if (!table)
        return false;

    // Selecciona el contenido de una celda (para poder sobrescribirlo al teclear).
    const auto selectCell = [this](const QTextTableCell &cell) {
        QTextCursor c = cell.firstCursorPosition();
        c.setPosition(cell.lastCursorPosition().position(), QTextCursor::KeepAnchor);
        m_editor->setTextCursor(c);
    };

    const QTextTableCell cell = table->cellAt(cursor);
    const int cols = table->columns();
    const int total = table->rows() * cols;
    int index = cell.row() * cols + cell.column();
    // Con celdas fusionadas, cellAt() devuelve la MISMA celda de origen para todas
    // las coordenadas que cubre; hay que SALTARLAS o el Tab se quedaría atascado
    // reseleccionando siempre la misma celda. Se comparan los orígenes (row/column).
    const auto sameCell = [&cell](const QTextTableCell &other) {
        return other.row() == cell.row() && other.column() == cell.column();
    };
    if (forward) {
        while (true) {
            if (++index >= total) {
                // Última celda: añade una fila y baja a su primera celda.
                const int newRow = table->rows();
                mdtable::insertRow(table, newRow);
                selectCell(table->cellAt(newRow, 0));
                return true;
            }
            const QTextTableCell next = table->cellAt(index / cols, index % cols);
            if (!sameCell(next)) {
                selectCell(next);
                return true;
            }
        }
    } else {
        while (true) {
            if (--index < 0)
                return true;  // primera celda: consumido, sin salir de la tabla
            const QTextTableCell prev = table->cellAt(index / cols, index % cols);
            if (!sameCell(prev)) {
                selectCell(prev);
                return true;
            }
        }
    }
}

void EditorStack::setLineSpacing(int percent)
{
    // Solo el editor WYSIWYG: el de fuente repuebla su texto plano en cada
    // sincronización de la vista dividida y perdería el formato de bloque.
    m_lineSpacing = percent;
    QTextDocument *doc = m_editor->document();
    if (styleDocument())
        doc->markContentsDirty(0, doc->characterCount());  // solo recoloca el texto
}

void EditorStack::setContentScale(qreal scale)
{
    m_preview->setFont(m_editor->font());
    const qreal s = scale > 0 ? scale : 1.0;
    if (!m_imageObject || qFuzzyCompare(m_contentScale, s))
        return;  // sin cambio: no re-maquetar
    m_contentScale = s;
    m_imageObject->setScale(s);
    // El handler mide en el trazado, así que hay que invalidar el maquetado para que
    // remida las imágenes al nuevo zoom. No edita el documento: no toca undo/modificado.
    QTextDocument *doc = m_editor->document();
    doc->markContentsDirty(0, doc->characterCount());
    // Los iconos de la fila de tabla se dimensionan con la fuente del editor, que el
    // zoom acaba de cambiar. Si está a la vista hay que repintarlos ya: si no, se
    // quedarían al tamaño anterior hasta el siguiente movimiento del cursor.
    if (m_tableBar && m_tableBar->isVisible())
        updateTableToolbar();
    centerCursorLine(activeEditor());
}

void EditorStack::setBodyMarkdown(const QString &body)
{
    ++m_contentRevision;
    // El flag anti-bucle del controlador envuelve la sustitución para que los
    // contentsChanged que provoca no realimenten la
    // sincronización de la vista dividida. Se guarda/restaura por reentrancia.
    const bool wasSyncing = m_split->beginProgrammaticChange();
    // Suspendemos el repintado mientras se reconstruye: setMarkdown, las pasadas
    // de render y el estilo de tablas repintarían cada uno por separado (parpadeo al
    // volver al WYSIWYG desde la vista de fuente).
    const bool wasUpdating = m_editor->updatesEnabled();
    m_editor->setUpdatesEnabled(false);
    mdrender::setMarkdownWithExtensions(m_editor, body);
    mdtypography::apply(m_editor->document());
    m_editor->document()->clearUndoRedoStacks();  // como al cargar: ver documentLoaded
    m_editor->setUpdatesEnabled(wasUpdating);
    m_outline->rebuild(m_editor->document());
    m_split->endProgrammaticChange(wasSyncing);
}

void EditorStack::replaceBody(const QString &body)
{
    ++m_contentRevision;
    QTextDocument fresh;
    fresh.setBaseUrl(m_editor->document()->baseUrl());
    mdrender::load(&fresh, body);
    const QString wanted = mdtable::documentMarkdown(&fresh);
    const QTextBlock head = fresh.begin();
    QTextBlockFormat first = head.blockFormat();
    first.setObjectIndex(-1);
    // Qt no inserta un elemento de lista sin texto si es lo primero: va detrás de una línea que luego
    // se quita.
    const bool emptyItem = head.textList() && head.length() == 1;
    if (emptyItem) {
        QTextCursor line(&fresh);
        line.insertBlock();
        line.movePosition(QTextCursor::Start);
        line.setBlockFormat(QTextBlockFormat());
        line.insertText(QStringLiteral("x"));
    }

    const bool wasUpdating = m_editor->updatesEnabled();
    m_editor->setUpdatesEnabled(false);
    QTextDocument *doc = m_editor->document();
    const QString before = doc->toRawText();
    const QTextCursor place = m_editor->textCursor();
    const int anchor = place.anchor();
    const int position = place.position();
    const QRect caret = m_editor->cursorRect();
    const bool caretShown = m_editor->viewport()->rect().intersects(caret);
    const int scroll = m_editor->verticalScrollBar()->value();
    QTextCursor c = place;  // con el del usuario, el cursor vuelve a su sitio al deshacer
    c.beginEditBlock();
    c.select(QTextCursor::Document);
    c.removeSelectedText();
    c.setBlockFormat(QTextBlockFormat());
    c.setBlockCharFormat(QTextCharFormat());
    c.insertFragment(QTextDocumentFragment(&fresh));
    // Al insertar, el primer párrafo pierde su formato: se junta con el que había.
    QTextCursor start(doc->begin());
    if (emptyItem) {
        start.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
        start.removeSelectedText();
    } else {
        start.mergeBlockFormat(first);
    }
    mdtypography::apply(doc);
    c.endEditBlock();
    const bool faithful = mdtable::documentMarkdown(doc) == wanted;
    if (!faithful)
        setBodyMarkdown(body);  // sin deshacer, pero sin cambiar nada más

    // Se ha rehecho entero, pero se sigue en el mismo sitio.
    const QString after = doc->toRawText();
    const int last = doc->characterCount() - 1;
    c.setPosition(qBound(0, mdmoveline::movedPosition(before, after, anchor), last));
    c.setPosition(qBound(0, mdmoveline::movedPosition(before, after, position), last),
                  QTextCursor::KeepAnchor);
    m_editor->setTextCursor(c);
    m_editor->verticalScrollBar()->setValue(scroll);
    if (caretShown) {
        m_editor->verticalScrollBar()->setValue(scroll + m_editor->cursorRect().top() - caret.top());
        m_editor->ensureCursorVisible();
    }
    centerCursorLine(m_editor);
    m_editor->setUpdatesEnabled(wasUpdating);
}

QString EditorStack::formulaAtCursor(int *start) const
{
    QTextDocument *doc = m_editor->document();
    const int pos = m_editor->textCursor().position();
    // Formato del carácter que empieza en `p` (el que hay a la derecha de esa
    // posición). Todos los caracteres de un mismo fragmento comparten formato.
    const auto fmtAt = [doc](int p) -> QTextCharFormat {
        if (p < 0)
            return {};
        const QTextBlock b = doc->findBlock(p);
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.isValid() && p >= f.position() && p < f.position() + f.length())
                return f.charFormat();
        }
        return {};
    };
    // El cursor está «sobre» la fórmula si la toca por cualquiera de sus bordes:
    // mira el carácter a la derecha (pos) y, si no, el de la izquierda (pos-1).
    int anchor = pos;
    QTextCharFormat f = fmtAt(pos);
    if (!f.property(mdmath::IsMathProperty).toBool()) {
        anchor = pos - 1;
        f = fmtAt(anchor);
    }
    if (!f.property(mdmath::IsMathProperty).toBool())
        return QString();
    const QString tex = f.property(mdmath::MathTexProperty).toString();
    // Retrocede hasta el inicio de la fórmula para tener un ancla estable con la que
    // deduplicar el anuncio.
    int s = anchor;
    while (s > 0 && mdmath::sameFormula(fmtAt(s - 1), f))
        --s;
    if (start)
        *start = s;
    return tex;
}

QList<QTextEdit::ExtraSelection> EditorStack::focusDimSelections(QTextEdit *ed) const
{
    QList<QTextEdit::ExtraSelection> selections;
    if (!ed || !m_typewriter)
        return selections;

    // Color apagado: el texto mezclado a medias con el fondo del editor. Funciona
    // igual en temas claros y oscuros (acerca el texto al fondo, sin fijar gris). De la
    // paleta de la aplicación: al cambiar de tema, a la del editor aún no le ha llegado.
    const QPalette palette = QApplication::palette();
    const QColor text = palette.color(QPalette::Text);
    const QColor base = palette.color(QPalette::Base);
    const QColor dim(
        (text.red() + base.red()) / 2,
        (text.green() + base.green()) / 2,
        (text.blue() + base.blue()) / 2);

    const QTextCursor cur = ed->textCursor();
    const QTextBlock block = cur.block();
    const auto add = [&](int from, int to) {
        if (from >= to)
            return;
        QTextEdit::ExtraSelection sel;
        sel.cursor = QTextCursor(ed->document());
        sel.cursor.setPosition(from);
        sel.cursor.setPosition(to, QTextCursor::KeepAnchor);
        sel.format.setForeground(dim);
        selections.append(sel);
    };
    // El total es la última posición de cursor VÁLIDA: characterCount() incluye el
    // separador final de bloque, pero setPosition(characterCount()) está fuera de
    // rango (la posición máxima es characterCount()-1). Pasarlo entero dejaría el
    // último tramo con un setPosition fallido → selección vacía → sin atenuar.
    const int lastPos = ed->document()->characterCount() - 1;
    const QTextTable *table = cur.currentTable();
    int focusStart = block.position();
    int focusEnd = block.position() + block.length();
    if (table) {
        // Qt extiende a la tabla entera lo que empiece fuera de ella y acabe dentro: se atenúan
        // aparte lo de fuera y, dentro, las filas y las celdas de alrededor.
        focusStart = table->firstPosition() - 1;
        focusEnd = table->lastPosition() + 1;
        const QTextTableCell cell = table->cellAt(cur);
        const auto addCells = [&](int row, int column, int lastRow, int lastColumn) {
            if (row > lastRow || column > lastColumn)
                return;
            add(table->cellAt(row, column).firstPosition(),
                table->cellAt(lastRow, lastColumn).lastPosition());
        };
        const int row = cell.row();
        const int column = cell.column();
        const int lastColumn = table->columns() - 1;
        addCells(0, 0, row - 1, lastColumn);
        addCells(row, 0, row, column - 1);
        addCells(row, column + 1, row, lastColumn);
        addCells(row + 1, 0, table->rows() - 1, lastColumn);
    }
    for (const mdtypewriter::Range &r : mdtypewriter::dimRanges(lastPos, focusStart, focusEnd))
        add(r.start, r.start + r.length);
    return selections;
}

QList<QTextEdit::ExtraSelection> EditorStack::currentLineSelections(QTextEdit *ed) const
{
    QList<QTextEdit::ExtraSelection> selections;
    if (!ed || !m_currentLineHighlight)
        return selections;
    QTextEdit::ExtraSelection sel;
    // De la paleta de la aplicación, no de la del editor: al cambiar de tema a esta aún
    // no le ha llegado la nueva, y su color de selección puede ser el de una coincidencia.
    const QPalette palette = QApplication::palette();
    sel.format.setBackground(mdlinehighlight::currentLineColor(
        palette.color(QPalette::Base), palette.color(QPalette::Highlight)));
    // FullWidthSelection pinta el fondo de toda la línea; requiere que el cursor no
    // tenga selección propia.
    sel.format.setProperty(QTextFormat::FullWidthSelection, true);
    sel.cursor = ed->textCursor();
    sel.cursor.clearSelection();
    selections.append(sel);
    return selections;
}

EditorStack::~EditorStack()
{
    // Los editores son hijos, y se destruyen cuando de este objeto ya no queda más que el
    // QWidget: lo último que emitan (al vaciarse el documento) no puede llegar aquí.
    for (FocusEditor *ed : {m_editor, m_split->sourceEditor()}) {
        ed->disconnect(this);
        ed->verticalScrollBar()->disconnect(this);
        ed->setResizeHandler({});
    }
}

// Posiciones del documento entre las que está lo que se ve, con `margin` píxeles más por
// arriba y por abajo.
static std::pair<int, int> visibleRange(QTextEdit *ed, int margin)
{
    const QRect view = ed->viewport()->rect().adjusted(0, -margin, 0, margin);
    return {ed->cursorForPosition(view.topLeft()).position(),
            ed->cursorForPosition(view.bottomRight()).position()};
}

void EditorStack::refreshVisibleMatches(FocusEditor *ed)
{
    if (ed != m_matchEditor || m_searchMatches.isEmpty())
        return;
    const auto [from, to] = visibleRange(ed, ed->viewport()->height() / 4);
    if (from < m_drawnMatches.first || to > m_drawnMatches.second)
        rebuildExtraSelections(ed);
}

QList<QTextEdit::ExtraSelection> EditorStack::matchSelections(QTextEdit *ed)
{
    QList<QTextEdit::ExtraSelection> selections;
    if (!ed || ed != m_matchEditor || m_searchMatches.isEmpty())
        return selections;
    const mdtheme::SearchColors &colors = mdtheme::specFor(m_theme->currentTheme()).search;
    QTextCharFormat format;
    format.setBackground(colors.match);
    // La tinta también: la del texto (enlaces, código, fórmulas) está elegida para la
    // página, no para este fondo.
    format.setForeground(colors.matchText);
    m_drawnMatches = visibleRange(ed, ed->viewport()->height());
    const auto [from, to] = m_drawnMatches;
    auto it = std::lower_bound(m_searchMatches.cbegin(), m_searchMatches.cend(), from,
                               [](const mdfind::Match &match, int position) {
                                   return match.start + match.length < position;
                               });
    const int lastPos = ed->document()->characterCount() - 1;
    QTextCursor cursor(ed->document());
    for (; it != m_searchMatches.cend() && it->start <= to; ++it) {
        if (it->length <= 0 || it->start + it->length > lastPos)
            continue;  // vacía si se ha borrado su texto
        cursor.setPosition(it->start);
        cursor.setPosition(it->start + it->length, QTextCursor::KeepAnchor);
        selections.append({cursor, format});
    }
    return selections;
}

void EditorStack::updateSelectionColors(FocusEditor *ed)
{
    const QTextCursor cursor = ed->textCursor();
    const bool current =
        ed == m_matchEditor && cursor.hasSelection()
        && std::any_of(m_searchMatches.cbegin(), m_searchMatches.cend(),
                       [&cursor](const mdfind::Match &match) {
                           return match.start == cursor.selectionStart()
                                  && match.start + match.length == cursor.selectionEnd();
                       });
    if (current) {
        const mdtheme::SearchColors &colors =
            mdtheme::specFor(m_theme->currentTheme()).search;
        ed->setSelectionColors(colors.current, colors.currentText);
    } else {
        ed->setSelectionColors();
    }
}

void EditorStack::rebuildExtraSelections(FocusEditor *ed)
{
    if (!ed)
        return;
    // Fusiona todas las capas y aplica en una sola llamada (este es el único
    // setExtraSelections del componente). El orden importa cuando dos capas se
    // solapan: las posteriores pintan encima. La línea actual va primero (fondo) y las
    // coincidencias al final, para que ninguna otra capa les cambie el fondo o la
    // tinta. Además, Qt descarta una capa de solo tinta (la atenuación del foco) si
    // en ese bloque ya se ha pintado otra que la fija, así que tiene que ir antes.
    QList<QTextEdit::ExtraSelection> selections;
    selections += currentLineSelections(ed);
    selections += focusDimSelections(ed);
    selections += bracketSelections(ed);
    selections += problemSelections(ed);
    selections += matchSelections(ed);
    ed->setExtraSelections(selections);
    updateSelectionColors(ed);
}

void EditorStack::setTypewriterMode(bool on)
{
    m_typewriter = on;
    m_editor->setRoomBelow(on);
    m_split->sourceEditor()->setRoomBelow(on);
    centerCursorLine(activeEditor());  // centra ya, sin esperar a moverse
    // Aplica/limpia la atenuación en ambos editores (cualquiera puede estar visible
    // en la vista dividida).
    rebuildExtraSelections(m_editor);
    rebuildExtraSelections(m_split->sourceEditor());
}

void EditorStack::setCurrentLineHighlight(bool on)
{
    m_currentLineHighlight = on;
    // Recompone las capas en ambos editores (cualquiera puede estar visible).
    rebuildExtraSelections(m_editor);
    rebuildExtraSelections(m_split->sourceEditor());
}

void EditorStack::setSearchMatches(const QList<mdfind::Match> &matches, QTextEdit *editor)
{
    // Las posiciones son del editor donde se ha buscado; solo ahí se pintan.
    m_matchEditor = editor ? editor : activeEditor();
    // Posiciones y no cursores: el documento recoloca en cada edición todos los que ha
    // llegado a tener, y con miles «Reemplazar todo» tardaba segundos.
    m_searchMatches = matches;
    disconnect(m_matchEdits);
    if (!matches.isEmpty())
        m_matchEdits = connect(m_matchEditor->document(), &QTextDocument::contentsChange, this,
                               [this](int position, int removed, int added) {
                                   mdfind::shift(m_searchMatches, position, removed, added);
                               });
    rebuildExtraSelections(m_editor);
    rebuildExtraSelections(m_split->sourceEditor());
}

// Cambia el texto de `ed`, que es `from`, por `to`, tocando solo lo que difiere, y deja el cursor en
// `position`. Al deshacer vuelve a donde está ahora.
static void replaceText(QTextEdit *ed, const QString &from, const QString &to, int position)
{
    const mdmoveline::Change change = mdmoveline::difference(from, to);
    QTextCursor cursor = ed->textCursor();
    cursor.beginEditBlock();
    cursor.setPosition(change.position);
    cursor.setPosition(change.position + change.removed, QTextCursor::KeepAnchor);
    cursor.insertText(change.added);
    cursor.endEditBlock();
    cursor.setPosition(qBound(0, position, ed->document()->characterCount() - 1));
    ed->setTextCursor(cursor);
    ed->ensureCursorVisible();
}

void EditorStack::cleanMarkdown()
{
    QTextEdit *active = activeEditor();
    if (active == m_split->sourceEditor()) {
        const QString source = m_split->sourceText();
        const QString cleaned = mdtidy::tidy(source);
        if (cleaned != source)
            replaceText(active, source, cleaned,
                        mdmoveline::tidiedPosition(source, cleaned,
                                                   active->textCursor().position()));
    } else {
        const QString md = mdtable::documentMarkdown(m_editor->document());
        const QString cleaned = mdtidy::tidy(md);
        // El texto casi siempre cambia, porque Qt deja líneas en blanco de más. Lo que importa es
        // si, al leerlo, sale otro documento.
        QTextDocument fresh;
        fresh.setBaseUrl(m_editor->document()->baseUrl());
        mdrender::load(&fresh, cleaned);
        if (mdtable::documentMarkdown(&fresh) != md)
            replaceBody(cleaned);  // re-render desde el Markdown normalizado
    }
}

void EditorStack::applyLineOp(mdmoveline::Result (*op)(const QStringList &, int))
{
    QTextEdit *ed = activeEditor();
    if (ed != m_split->sourceEditor())
        return;  // los comandos de línea solo tienen sentido en la vista de código
    // textOf y no toPlainText: esta orden reescribe el documento entero, y cambiaría
    // de paso los espacios duros por normales.
    const QString text = mdliteral::textOf(ed->document());
    const QStringList lines = text.split(QLatin1Char('\n'));
    const QTextCursor cur = ed->textCursor();

    const mdmoveline::Result r = op(lines, cur.blockNumber());
    if (r.lines == lines)
        return;  // sin cambios (borde): no ensuciar el documento

    // El cursor queda en la línea resultante, con la misma columna (acotada).
    const int target = qBound(0, r.line, int(r.lines.size()) - 1);
    qsizetype position = qMin(qsizetype(cur.positionInBlock()), r.lines.at(target).size());
    for (int i = 0; i < target; ++i)
        position += r.lines.at(i).size() + 1;
    replaceText(ed, text, r.lines.join(QLatin1Char('\n')), int(position));
    ed->setFocus();
}

void EditorStack::moveLineUp() { applyLineOp(mdmoveline::moveUp); }
void EditorStack::moveLineDown() { applyLineOp(mdmoveline::moveDown); }
void EditorStack::duplicateLine() { applyLineOp(mdmoveline::duplicate); }
void EditorStack::deleteLine() { applyLineOp(mdmoveline::removeLine); }
void EditorStack::joinLines() { applyLineOp(mdmoveline::joinNext); }

void EditorStack::prepareInsertion()
{
    m_diagrams->prepareInsertion();
    // Partida en dos, una fórmula se guardaba dos veces; con algo dentro, se guardaba sin ello.
    const QTextCursor cursor = m_editor->textCursor();
    const QTextCursor whole = mdmath::wholeFormulas(cursor);
    if (whole.anchor() != cursor.anchor() || whole.position() != cursor.position())
        m_editor->setTextCursor(whole);
}

void EditorStack::insertPlainText(const QString &text)
{
    if (activeEditor() != m_editor) {
        activeEditor()->insertPlainText(text);
        return;
    }
    prepareInsertion();
    QTextCursor cursor = m_editor->textCursor();
    mdclip::insertText(cursor, text);
    m_editor->setTextCursor(cursor);
}

void EditorStack::insertMarkdown(const QString &markdown)
{
    if (markdown.isEmpty())
        return;
    QTextEdit *ed = activeEditor();
    if (ed == m_split->sourceEditor()) {
        ed->insertPlainText(markdown);  // la fuente es Markdown literal
    } else {
        prepareInsertion();
        QTextCursor cursor = ed->textCursor();
        const mdclip::Piece beside = mdclip::besideHtml(cursor, markdown);
        mdclip::Piece piece = beside.doc ? beside : mdclip::fromMarkdown(markdown);
        piece.ownBlock = true;
        if (mdclip::isLiteral(cursor) && !beside.doc)
            mdclip::insertLiteral(cursor, markdown);
        else if (cursor.currentTable() && mdrichpaste::hasBlocks(*piece.doc))
            mdrichpaste::insertInline(cursor, *piece.doc);
        else
            mdclip::insert(cursor, piece, m_editor->justEmptied());
        ed->setTextCursor(cursor);
    }
    ed->setFocus();
}

void EditorStack::insertSnippet(const QString &body)
{
    insertMarkdown(body);  // un snippet es Markdown insertado en el editor activo
}

bool EditorStack::eventFilter(QObject *watched, QEvent *event)
{
    // Un clic centra su línea, pero cuando ya no puede ser la mitad de un doble clic: el segundo
    // caería en otra.
    if (event->type() == QEvent::MouseButtonRelease) {
        m_mousePressed = false;
        m_centerTimer->start(QApplication::doubleClickInterval());
    } else if (event->type() == QEvent::MouseButtonPress
               || event->type() == QEvent::MouseButtonDblClick) {
        m_mousePressed = true;
        m_centerTimer->stop();
    }
    return QWidget::eventFilter(watched, event);
}

void EditorStack::centerCursorLine(QTextEdit *ed)
{
    if (!m_typewriter || !ed)
        return;
    QScrollBar *vbar = ed->verticalScrollBar();
    if (!vbar)
        return;
    // Con el botón pulsado, mover el texto bajo el ratón selecciona lo que pasa por debajo. Lo
    // segundo, porque de un arrastre no llega el final.
    if (m_mousePressed && QApplication::mouseButtons() != Qt::NoButton)
        return;
    const int centerY = ed->cursorRect().center().y();
    vbar->setValue(mdtypewriter::centeredScrollValue(
        vbar->value(), centerY, ed->viewport()->height(),
        vbar->minimum(), vbar->maximum()));
}

void EditorStack::announceFormulaUnderCursor()
{
    if (!m_active)
        return;
    int start = -1;
    const QString tex = formulaAtCursor(&start);
    if (tex.isEmpty()) {
        m_lastFormulaStart = -1;
        return;
    }
    if (start == m_lastFormulaStart)
        return;   // misma fórmula (solo nos movemos dentro): no repetir
    m_lastFormulaStart = start;
    emit statusMessage(tr("Fórmula: %1").arg(tex), 0);
}
