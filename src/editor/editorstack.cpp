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
#include "recoverymanager.h"
#include "spellcontroller.h"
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
    });

    // Corrector ortográfico: posee el motor (lo enchufa al highlighter) y el menú
    // contextual de sugerencias.
    m_spell = new SpellController(m_editor, m_highlighter, m_documentIo, this);
    connect(m_spell, &SpellController::statusMessage, this, &EditorStack::statusMessage);

    // Al pegar/soltar una imagen, guardarla a disco e insertar `![](ruta)` en vez
    // de incrustarla (el lambda consulta m_insert en tiempo de pegado).
    m_editor->setMimeInsertHandler([this](const QMimeData *src) {
        if (m_insert->handlePastedImage(src) || m_insert->handlePastedUrl(src))
            return true;
        if (!mdrichpaste::prefersPlainText(src))
            return false;
        m_editor->insertPlainText(src->text());
        return true;
    });

    // Vista de código fuente / dividida (posee el editor de fuente y el QSplitter
    // central). Usa la barra de búsqueda y el esquema compartidos de la ventana.
    m_split = new SplitViewController(m_editor, m_findBar, m_outline, this);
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
            this, [this] { m_format->updateActions(); });
    connect(m_split, &SplitViewController::documentModified, this, [this] {
        // En un literal se compara de verdad (deshacer hasta el principio lo deja
        // limpio); el fuente de un Markdown aún no se ha volcado y cuenta como cambio.
        emit windowModifiedChanged(!m_documentIo->isLiteral() || m_documentIo->isModified());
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
    connect(m_documentIo, &DocumentIo::documentLoaded, this, [this] {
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
            m_table, &TableController::updateActions);
    // Al pasar a modo fuente el cursor del WYSIWYG no se mueve, así que su
    // cursorPositionChanged no llega: sin esto, la fila se quedaría visible sobre un
    // editor de código donde no pinta nada.
    connect(m_split, &SplitViewController::tableActionsShouldUpdate,
            this, &EditorStack::updateTableToolbar);
    connect(m_table, &TableController::modifiedChanged,
            this, &EditorStack::windowModifiedChanged);
    connect(m_format, &FormatController::actionsUpdated,
            m_table, &TableController::updateActions);

    // Fórmulas TeX (insertar/editar/proteger).
    m_formula = new FormulaController(m_editor, this);
    connect(m_formula, &FormulaController::statusMessage, this, &EditorStack::statusMessage);

    // Inserción (enlaces, imágenes, tablas, regla).
    m_insert = new InsertController(m_editor, m_documentIo, this);
    connect(m_insert, &InsertController::formatActionsShouldRefresh,
            m_format, &FormatController::updateActions);
    connect(m_insert, &InsertController::tableInserted, this, [this] { styleTables(); });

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
    connect(m_editor->document(), &QTextDocument::contentsChanged, this,
            [this] { emit windowModifiedChanged(m_documentIo->isModified()); });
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
        ed->setResizeHandler(refresh);
    }

    // El archivo actual sube a la ventana (título + recientes + vigilancia).
    connect(m_documentIo, &DocumentIo::currentFileChanged,
            this, &EditorStack::currentFileChanged);

    // Vigilancia de cambios externos del archivo abierto.
    m_diskWatcher = new DiskWatcher(this);
    connect(m_documentIo, &DocumentIo::currentFileChanged,
            m_diskWatcher, &DiskWatcher::watch);
    connect(m_diskWatcher, &DiskWatcher::externalChange,
            this, &EditorStack::diskExternalChange);
    connect(m_diskWatcher, &DiskWatcher::vanished, this, &EditorStack::diskVanished);

    // Al cargar: avisar a la ventana (reconstruye el esquema), dar borde a las tablas,
    // aplicar interlineado y tipografía, y reajustar el idioma del corrector. El orden
    // importa (esquema › tablas › interlineado › tipografía › corrector), por eso van en
    // esta secuencia.
    connect(m_documentIo, &DocumentIo::documentLoaded, this, &EditorStack::documentLoaded);
    connect(m_documentIo, &DocumentIo::documentLoaded, this, [this] { styleTables(); });
    connect(m_documentIo, &DocumentIo::documentLoaded, this,
            [this] { applyLineSpacing(m_editor); });
    connect(m_documentIo, &DocumentIo::documentLoaded, this,
            [this] { mdtypography::apply(m_editor->document()); });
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
    });
}

void EditorStack::refreshFormatActions()
{
    // Con el WYSIWYG oculto sus acciones están deshabilitadas: updateActions() las
    // volvería a habilitar y actuarían sobre un editor que no se ve.
    if (!m_split->sourceMode())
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

void EditorStack::styleTables()
{
    QTextDocument *doc = m_editor->document();
    const QColor borderColor = m_editor->palette().color(QPalette::Mid);

    // El borde es presentación pura: no lo serializa toMarkdown(), así que ni el
    // round-trip ni el estado «modificado» se ven afectados. Aun así preservamos
    // la marca de modificado de Qt, como hace recolorLinks().
    const bool wasModified = doc->isModified();
    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    const QList<QTextFrame *> frames = doc->rootFrame()->childFrames();
    for (QTextFrame *frame : frames) {
        auto *table = qobject_cast<QTextTable *>(frame);
        if (!table)
            continue;
        QTextTableFormat fmt = table->format();
        fmt.setBorder(1);
        fmt.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
        fmt.setBorderBrush(borderColor);
        fmt.setBorderCollapse(true);  // un solo trazo entre celdas, no doble
        fmt.setCellPadding(4);
        fmt.setCellSpacing(0);
        table->setFormat(fmt);
    }
    cursor.endEditBlock();
    doc->setModified(wasModified);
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
    const QColor ink = m_editor->viewport()->palette().color(QPalette::Text);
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
                table->appendRows(1);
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

void EditorStack::applyLineSpacing(QTextEdit *ed)
{
    QTextDocument *doc = ed->document();
    // Presentación pura: el interlineado no lo serializa toMarkdown(), así que ni
    // el round-trip ni «modificado» se ven afectados. Preservamos la marca de Qt
    // como en styleTables()/recolorLinks().
    const bool wasModified = doc->isModified();
    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    QTextBlockFormat fmt;
    fmt.setLineHeight(m_lineSpacing, QTextBlockFormat::ProportionalHeight);
    cursor.select(QTextCursor::Document);
    cursor.mergeBlockFormat(fmt);
    cursor.endEditBlock();
    doc->setModified(wasModified);
}

void EditorStack::setLineSpacing(int percent)
{
    // Solo el editor WYSIWYG: el de fuente repuebla su texto plano en cada
    // sincronización de la vista dividida y perdería el formato de bloque.
    m_lineSpacing = percent;
    applyLineSpacing(m_editor);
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
}

void EditorStack::setBodyMarkdown(const QString &body)
{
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
    styleTables();
    applyLineSpacing(m_editor);
    mdtypography::apply(m_editor->document());
    m_editor->document()->clearUndoRedoStacks();  // como al cargar: ver documentLoaded
    m_editor->setUpdatesEnabled(wasUpdating);
    m_outline->rebuild(m_editor->document());
    m_split->endProgrammaticChange(wasSyncing);
}

void EditorStack::replaceBody(const QString &body)
{
    QTextDocument fresh;
    fresh.setBaseUrl(m_editor->document()->baseUrl());
    fresh.setMarkdown(mdrender::protect(body), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&fresh);
    const QString wanted = mdtable::documentMarkdown(&fresh);

    const bool wasUpdating = m_editor->updatesEnabled();
    m_editor->setUpdatesEnabled(false);
    QTextDocument *doc = m_editor->document();
    QTextCursor c(doc);
    c.beginEditBlock();
    c.select(QTextCursor::Document);
    c.removeSelectedText();
    c.setBlockFormat(QTextBlockFormat());
    c.setBlockCharFormat(QTextCharFormat());
    c.insertFragment(QTextDocumentFragment(&fresh));
    // Al insertar, el primer párrafo pierde su formato: se junta con el que había.
    QTextBlockFormat first = fresh.begin().blockFormat();
    first.setObjectIndex(-1);
    QTextCursor(doc->begin()).mergeBlockFormat(first);
    styleTables();
    applyLineSpacing(m_editor);
    mdtypography::apply(doc);
    c.endEditBlock();
    const bool faithful = mdtable::documentMarkdown(doc) == wanted;
    m_editor->setUpdatesEnabled(wasUpdating);
    if (!faithful)
        setBodyMarkdown(body);  // sin deshacer, pero sin cambiar nada más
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
    // El total es la última posición de cursor VÁLIDA: characterCount() incluye el
    // separador final de bloque, pero setPosition(characterCount()) está fuera de
    // rango (la posición máxima es characterCount()-1). Pasarlo entero dejaría el
    // último tramo con un setPosition fallido → selección vacía → sin atenuar.
    const int lastPos = ed->document()->characterCount() - 1;
    for (const mdtypewriter::Range &r :
         mdtypewriter::dimRanges(lastPos,
                                 block.position(), block.position() + block.length())) {
        QTextEdit::ExtraSelection sel;
        sel.cursor = QTextCursor(ed->document());
        sel.cursor.setPosition(r.start);
        sel.cursor.setPosition(r.start + r.length, QTextCursor::KeepAnchor);
        sel.format.setForeground(dim);
        selections.append(sel);
    }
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
                               [](const QTextCursor &match, int position) {
                                   return match.selectionEnd() < position;
                               });
    for (; it != m_searchMatches.cend() && it->selectionStart() <= to; ++it)
        if (it->hasSelection())  // vacía si se ha borrado su texto
            selections.append({*it, format});
    return selections;
}

void EditorStack::updateSelectionColors(FocusEditor *ed)
{
    const QTextCursor cursor = ed->textCursor();
    const bool current =
        ed == m_matchEditor && cursor.hasSelection()
        && std::any_of(m_searchMatches.cbegin(), m_searchMatches.cend(),
                       [&cursor](const QTextCursor &match) {
                           return match.selectionStart() == cursor.selectionStart()
                                  && match.selectionEnd() == cursor.selectionEnd();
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
    m_searchMatches.clear();
    m_searchMatches.reserve(matches.size());
    QTextCursor cursor(m_matchEditor->document());
    const int lastPos = m_matchEditor->document()->characterCount() - 1;
    for (const mdfind::Match &m : matches) {
        if (m.start < 0 || m.length <= 0 || m.start + m.length > lastPos)
            continue;  // defensivo: el documento pudo cambiar desde el cálculo
        cursor.setPosition(m.start);
        cursor.setPosition(m.start + m.length, QTextCursor::KeepAnchor);
        m_searchMatches.append(cursor);
    }
    rebuildExtraSelections(m_editor);
    rebuildExtraSelections(m_split->sourceEditor());
}

void EditorStack::cleanMarkdown()
{
    QTextEdit *active = activeEditor();
    if (active == m_split->sourceEditor()) {
        const QString cleaned = mdtidy::tidy(active->toPlainText());
        if (cleaned == active->toPlainText())
            return;
        QTextCursor c = active->textCursor();
        c.beginEditBlock();
        c.select(QTextCursor::Document);
        c.insertText(cleaned);
        c.endEditBlock();
    } else {
        const QString md = mdtable::documentMarkdown(m_editor->document());
        const QString cleaned = mdtidy::tidy(md);
        if (cleaned != md)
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
    const QStringList lines = mdliteral::textOf(ed->document()).split(QLatin1Char('\n'));
    const QTextCursor cur = ed->textCursor();
    const int line = cur.blockNumber();
    const int col = cur.positionInBlock();

    const mdmoveline::Result r = op(lines, line);
    if (r.lines == lines)
        return;  // sin cambios (borde): no ensuciar el documento

    QTextCursor edit(ed->document());
    edit.beginEditBlock();
    edit.select(QTextCursor::Document);
    edit.insertText(r.lines.join(QLatin1Char('\n')));
    edit.endEditBlock();

    // Restaura el cursor en la línea resultante, con la misma columna (acotada).
    const int target = qBound(0, r.line, ed->document()->blockCount() - 1);
    const QTextBlock nb = ed->document()->findBlockByNumber(target);
    QTextCursor nc(nb);
    nc.setPosition(nb.position() + qMin(col, qMax(0, nb.length() - 1)));
    ed->setTextCursor(nc);
    ed->setFocus();
}

void EditorStack::moveLineUp() { applyLineOp(mdmoveline::moveUp); }
void EditorStack::moveLineDown() { applyLineOp(mdmoveline::moveDown); }
void EditorStack::duplicateLine() { applyLineOp(mdmoveline::duplicate); }
void EditorStack::deleteLine() { applyLineOp(mdmoveline::removeLine); }
void EditorStack::joinLines() { applyLineOp(mdmoveline::joinNext); }

void EditorStack::insertMarkdown(const QString &markdown)
{
    if (markdown.isEmpty())
        return;
    QTextEdit *ed = activeEditor();
    if (ed == m_split->sourceEditor()) {
        ed->insertPlainText(markdown);  // la fuente es Markdown literal
    } else {
        QTextCursor cursor = ed->textCursor();
        cursor.beginEditBlock();
        cursor.insertFragment(QTextDocumentFragment::fromMarkdown(markdown));
        cursor.endEditBlock();
    }
    ed->setFocus();
}

void EditorStack::insertSnippet(const QString &body)
{
    insertMarkdown(body);  // un snippet es Markdown insertado en el editor activo
}

void EditorStack::centerCursorLine(QTextEdit *ed)
{
    if (!m_typewriter || !ed)
        return;
    QScrollBar *vbar = ed->verticalScrollBar();
    if (!vbar)
        return;
    const int centerY = ed->cursorRect().center().y();
    vbar->setValue(mdtypewriter::centeredScrollValue(
        vbar->value(), centerY, ed->viewport()->height(),
        vbar->minimum(), vbar->maximum()));
}

void EditorStack::announceFormulaUnderCursor()
{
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
