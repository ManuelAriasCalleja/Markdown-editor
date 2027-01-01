/// \file
/// \brief Implementación de la vista de fuente, la vista dividida y su sincronización con debounce.

#include "splitviewcontroller.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QFont>
#include <QScrollBar>
#include <QSplitter>
#include <QTextCursor>
#include <QTextEdit>
#include <QTimer>

#include "appsettings.h"
#include "documentio.h"
#include "findreplacebar.h"
#include "focuseditor.h"
#include "literaltext.h"
#include "moveline.h"
#include "outlinepanel.h"
#include "tableedit.h"
#include "themecontroller.h"

namespace {

// A partir de aquí los volcados vacían el historial del documento: cada uno guarda el texto entero.
constexpr qsizetype kMaxUndoableText = 20'000'000;

// Cambia \p from por \p to en \p doc como una edición, tocando solo lo que difiere: se puede
// deshacer, y el cursor se queda donde estaba.
void replaceText(QTextDocument *doc, const QString &from, const QString &to)
{
    const mdmoveline::Change change = mdmoveline::difference(from, to);
    QTextCursor cursor(doc);
    cursor.setPosition(change.position);
    cursor.setPosition(change.position + change.removed, QTextCursor::KeepAnchor);
    cursor.insertText(change.added);
}

}  // namespace

SplitViewController::SplitViewController(FocusEditor *editor,
                                         FindReplaceBar *findBar,
                                         OutlinePanel *outline,
                                         QWidget *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_findBar(findBar)
    , m_outline(outline)
{
    // Vista de código Markdown crudo: texto plano monoespaciado. El widget central
    // es un divisor que puede mostrar el editor WYSIWYG, este, o ambos lado a lado
    // (vista dividida). WYSIWYG a la izquierda, fuente a la derecha.
    m_sourceEditor = new FocusEditor(parent);
    m_sourceEditor->setAcceptRichText(false);
    m_sourceEditor->setAccessibleName(tr("Código fuente Markdown"));
    QFont mono = QFont(QStringLiteral("monospace"));
    mono.setStyleHint(QFont::Monospace);
    m_sourceEditor->setFont(mono);
    m_splitView = new QSplitter(Qt::Horizontal, parent);
    m_splitView->addWidget(m_editor);
    m_splitView->addWidget(m_sourceEditor);
    m_splitView->setStretchFactor(0, 1);  // ambos paneles crecen por igual
    m_splitView->setStretchFactor(1, 1);
    m_sourceEditor->hide();  // arranca en WYSIWYG
    applyLineNumbers();
    m_splitView->restoreState(AppSettings::splitterState());  // proporciones previas

    // En modo fuente, escribir marca el documento como modificado y actualiza el
    // contador (el contenido vive en m_sourceEditor hasta que se vuelca).
    connect(m_sourceEditor, &QTextEdit::textChanged,
            this, &SplitViewController::onSourceTextChanged);

    // Mientras el foco está en el WYSIWYG, refresca el panel de fuente tras una
    // pausa. El índice (que también escucha contentsChanged) lo lleva MainWindow.
    connect(m_editor->document(), &QTextDocument::contentsChanged,
            this, &SplitViewController::onDocumentContentsChanged);

    // Temporizadores de debounce de la vista dividida (~250 ms): refrescan el
    // panel SIN foco con lo editado en el otro.
    m_syncToSourceTimer = new QTimer(this);
    m_syncToSourceTimer->setSingleShot(true);
    m_syncToSourceTimer->setInterval(250);
    connect(m_syncToSourceTimer, &QTimer::timeout, this, [this] {
        if (!m_sourceEditor->hasFocus() || !m_sourceDirty)  // lo que se esté tecleando manda
            syncSourceFromDocument();
    });
    m_syncToDocTimer = new QTimer(this);
    m_syncToDocTimer->setSingleShot(true);
    m_syncToDocTimer->setInterval(250);
    connect(m_syncToDocTimer, &QTimer::timeout, this, &SplitViewController::syncDocumentFromSource);

    // Al cambiar el foco entre los dos paneles, vacía de inmediato el sync
    // pendiente para que el panel al que llegas esté al día.
    connect(qApp, &QApplication::focusChanged, this, &SplitViewController::onFocusChanged);
}

void SplitViewController::setModeActions(QAction *sourceModeAction, QAction *splitAction)
{
    m_sourceModeAction = sourceModeAction;
    m_splitAction = splitAction;
}

QTextEdit *SplitViewController::activeEditor() const
{
    // En fuente a pantalla completa manda el editor de fuente; en vista dividida,
    // el que tenga el foco o lo haya tenido el último: una orden puede venir de un menú, de la
    // barra de búsqueda o de la paleta; en WYSIWYG, el editor.
    if (m_sourceMode)
        return m_sourceEditor;
    if (m_splitMode && !m_editor->hasFocus() && (m_sourceActive || m_sourceEditor->hasFocus()))
        return m_sourceEditor;
    return m_editor;
}

bool SplitViewController::beginProgrammaticChange()
{
    const bool previous = m_syncing;
    m_syncing = true;
    return previous;
}

void SplitViewController::setWysiwygActionsEnabled(bool enabled)
{
    for (QAction *a : m_wysiwygActions)
        a->setEnabled(enabled);
}

void SplitViewController::syncActionsToMode()
{
    if (m_sourceMode)
        setWysiwygActionsEnabled(false);             // fuente-completo: sin WYSIWYG
    else if (m_splitMode)
        setWysiwygActionsEnabled(activeEditor() == m_editor);  // según el panel con foco
    else
        setWysiwygActionsEnabled(true);              // WYSIWYG puro: todas activas

    // Un documento literal no tiene render: ni otras vistas, ni órdenes de Markdown.
    for (QAction *a : m_markdownActions)
        a->setEnabled(!m_literal);
    if (m_sourceModeAction)
        m_sourceModeAction->setEnabled(!m_literal);
    if (m_splitAction)
        m_splitAction->setEnabled(!m_literal || m_previewable);
    for (QAction *a : m_previewOnlyActions)
        a->setEnabled(m_previewable);
    for (QAction *a : m_webNeverActions)
        a->setEnabled(!m_webPage);
    if (m_commentAction)
        m_commentAction->setEnabled(m_commentable);
    for (QAction *a : m_layoutActions)
        a->setEnabled(m_layoutable);
    m_outline->setEnabled(!m_sourceMode || (m_literal && m_outlined));
    syncLineNumbersAction();
}

void SplitViewController::setCommentable(bool on)
{
    if (on == m_commentable)
        return;
    m_commentable = on;
    syncActionsToMode();
}

void SplitViewController::setLayoutable(bool on)
{
    if (on == m_layoutable)
        return;
    m_layoutable = on;
    syncActionsToMode();
}

void SplitViewController::setOutlined(bool on)
{
    if (on == m_outlined)
        return;
    m_outlined = on;
    syncActionsToMode();
}

void SplitViewController::setProse(bool on)
{
    if (on == m_prose)
        return;
    m_prose = on;
    applyLineNumbers();
    syncLineNumbersAction();
}

void SplitViewController::applyLineNumbers()
{
    m_sourceEditor->setLineNumbersShown(AppSettings::lineNumbers(m_prose));
}

void SplitViewController::syncLineNumbersAction()
{
    if (!m_lineNumbersAction)
        return;
    // En la vista renderizada no hay líneas del archivo que numerar.
    m_lineNumbersAction->setEnabled(m_sourceMode || m_splitMode);
    applyLineNumbers();  // otra ventana ha podido cambiar el ajuste desde que se pusieron
    m_lineNumbersAction->setChecked(AppSettings::lineNumbers(m_prose));
}

void SplitViewController::setLiteral(bool on)
{
    if (on == m_literal)
        return;
    if (on && m_splitMode)
        toggleSplitView(false);
    m_literal = on;
    m_sourceMode = on;
    m_sourceDirty = false;
    m_frontMatterInSource = false;
    if (!on) {
        const bool wasSyncing = beginProgrammaticChange();
        m_sourceEditor->clear();  // era el documento anterior, no la fuente del nuevo
        endProgrammaticChange(wasSyncing);
    }
    // En sentencias separadas: dentro de un ?: junto a translate(), lupdate atribuye
    // el tr() a otro contexto.
    if (on)
        m_sourceEditor->setAccessibleName(
            QCoreApplication::translate("EditorStack", "Editor del documento"));
    else
        m_sourceEditor->setAccessibleName(tr("Código fuente Markdown"));

    updateEditorVisibility();
    m_findBar->setEditor(activeEditor());
    // Desmarcada también en un literal: no se está viendo la fuente de nada.
    if (m_sourceModeAction)
        m_sourceModeAction->setChecked(false);
    syncActionsToMode();
    emit tableActionsShouldUpdate();
    activeEditor()->setFocus();
    emit wordCountShouldUpdate();
}

void SplitViewController::setPreviewable(bool on, bool webPage)
{
    if (on == m_previewable && webPage == m_webPage)
        return;
    const bool changed = on != m_previewable;
    m_previewable = on;
    m_webPage = webPage;
    if (changed)
        setPreviewShown(on);
    syncActionsToMode();
}

void SplitViewController::setPreviewShown(bool on)
{
    if (on == m_previewShown)
        return;
    m_previewShown = on;
    emit previewShownChanged(on);
    if (m_splitAction && m_splitAction->isChecked() != on)
        m_splitAction->setChecked(on);  // mantiene el menú en sincronía
}

void SplitViewController::updateEditorVisibility()
{
    m_editor->setVisible(!m_sourceMode);                       // oculto solo en fuente-completo
    m_sourceEditor->setVisible(m_sourceMode || m_splitMode);   // visible en fuente y en dividido
    syncLineNumbersAction();
}

void SplitViewController::updateActionsForFocus()
{
    if (!m_splitMode)
        return;  // en los otros modos lo gestiona toggleSourceMode
    const bool wysiwygFocused = activeEditor() == m_editor;
    // El formato/inserción solo tiene sentido sobre el WYSIWYG.
    setWysiwygActionsEnabled(wysiwygFocused);
    // La búsqueda actúa sobre el panel donde está el cursor.
    m_findBar->setEditor(wysiwygFocused ? m_editor : m_sourceEditor);
    if (wysiwygFocused)
        emit formatActionsShouldUpdate();  // refina habilitado (encabezado, lista, fence…) y marcas
    else
        emit tableActionsShouldUpdate();   // deja las de tabla inhabilitadas con el foco en el fuente
}

void SplitViewController::onSourceTextChanged()
{
    if (m_literal) {
        // Este editor ES el documento: no hay nada que volcar al WYSIWYG.
        emit documentModified();
        emit wordCountShouldUpdate();
        return;
    }
    // Edición real del usuario en el panel de fuente (no un refresco programático,
    // que va con m_syncing): marca el fuente como la versión más fresca, en modo
    // fuente o en vista dividida.
    if (!m_syncing && (m_sourceMode || m_splitMode)) {
        m_sourceDirty = true;
        emit documentModified();
        // En vista dividida, vuelca al WYSIWYG tras una pausa (debounce), salvo que el
        // foco esté en él: solo se toca el panel sin foco. No hace falta que esté en el
        // fuente: al reemplazar lo tiene la barra de búsqueda.
        if (m_splitMode && !m_editor->hasFocus())
            m_syncToDocTimer->start();
    }
    emit wordCountShouldUpdate();
}

void SplitViewController::onDocumentContentsChanged()
{
    // En vista dividida, refresca el panel de fuente tras una pausa. m_syncing distingue
    // los cambios del usuario de los provocados por la propia sincronización (anti-bucle).
    // Con el foco en el fuente también puede cambiar el documento (un botón, un diálogo).
    if (m_splitMode && !m_syncing)
        m_syncToSourceTimer->start();
}

void SplitViewController::onFocusChanged(QWidget *old, QWidget *now)
{
    flushPendingSync(old);
    if (now == m_editor || now == m_sourceEditor)
        m_sourceActive = now == m_sourceEditor;
    // Solo reaccionamos al pasar el foco a uno de los dos editores (no a menús,
    // diálogos o la barra de búsqueda).
    if (m_splitMode && (now == m_editor || now == m_sourceEditor))
        updateActionsForFocus();
}

void SplitViewController::clearSourceDirty()
{
    if (!m_sourceDirty)
        return;
    m_sourceDirty = false;
    // Los avisos que dio el documento al cambiar salieron con el fuente aún por volcar.
    emit documentModified();
}

void SplitViewController::commitSourceToDocument()
{
    // Vuelca los cambios del editor de fuente al documento WYSIWYG, que es el que
    // se serializa al guardar/exportar. El re-render lo hace m_renderBody, que deja
    // el modelo al día. Funciona tanto en modo fuente como en vista dividida (el
    // disparador es m_sourceDirty, no el modo).
    if (!m_sourceDirty)
        return;
    QString body = sourceText();
    QString frontMatter;
    if (takeFrontMatter(&body, &frontMatter) || m_frontMatterInSource) {
        m_documentIo->setFrontMatter(frontMatter);
        m_frontMatterInSource = !frontMatter.isEmpty();
    }

    // Se rehace el documento entero: el cursor y la vista vuelven a donde estaban.
    const QString before = m_editor->document()->toRawText();
    const int anchor = m_editor->textCursor().anchor();
    const int position = m_editor->textCursor().position();
    const QRect caret = m_editor->cursorRect();
    const bool caretShown = m_editor->viewport()->rect().intersects(caret);
    const int scroll = m_editor->verticalScrollBar()->value();

    const bool wasSyncing = beginProgrammaticChange();
    m_undoableText = m_splitMode ? m_undoableText + before.size() + body.size() : 0;
    if (m_splitMode && m_replaceBody && m_undoableText < kMaxUndoableText) {
        m_replaceBody(body);
    } else {
        m_undoableText = 0;
        if (m_renderBody)
            m_renderBody(body);
    }
    const QString after = m_editor->document()->toRawText();
    const int last = m_editor->document()->characterCount() - 1;
    QTextCursor cursor(m_editor->document());
    cursor.setPosition(qBound(0, mdmoveline::movedPosition(before, after, anchor), last));
    cursor.setPosition(qBound(0, mdmoveline::movedPosition(before, after, position), last),
                       QTextCursor::KeepAnchor);
    m_editor->setTextCursor(cursor);
    m_editor->verticalScrollBar()->setValue(scroll);
    if (caretShown)  // lo que se estaba viendo no se mueve, aunque cambie lo de encima
        m_editor->verticalScrollBar()->setValue(scroll + m_editor->cursorRect().top() - caret.top());
    endProgrammaticChange(wasSyncing);

    m_syncedMarkdown = mdtable::documentMarkdown(m_editor->document());
    clearSourceDirty();
}

QString SplitViewController::sourceText() const
{
    // textOf y no toPlainText, que cambia los espacios duros por normales.
    return mdliteral::textOf(m_sourceEditor->document())
        .replace(QChar(QChar::LineSeparator), QLatin1Char('\n'));
}

bool SplitViewController::takeFrontMatter(QString *text, QString *frontMatter) const
{
    // Si el documento ya traía uno, no se ve en el panel: lo que haya en él es texto.
    if (!m_documentIo || (m_documentIo->hasFrontMatter() && !m_frontMatterInSource))
        return false;
    *frontMatter = DocumentIo::takeFrontMatter(*text);
    return !frontMatter->isEmpty();
}

QString SplitViewController::sourceWithFrontMatter() const
{
    const QString text = sourceText();
    return m_documentIo && !m_frontMatterInSource ? m_documentIo->withFrontMatter(text) : text;
}

QList<mdsource::Syntax> SplitViewController::sourceSyntax() const
{
    if (m_literal)
        return {};
    QString body = sourceText();
    const qsizetype size = body.size();
    QString frontMatter;
    takeFrontMatter(&body, &frontMatter);
    const qsizetype offset = size - body.size();
    QList<mdsource::Syntax> found = mdsource::syntaxIn(body);
    for (mdsource::Syntax &syntax : found) {
        syntax.start += offset;
        syntax.end += offset;
    }
    if (offset > 0)
        found << mdsource::Syntax{0, offset, false};
    return found;
}

void SplitViewController::fillSource()
{
    m_syncing = true;
    m_syncedMarkdown = mdtable::documentMarkdown(m_editor->document());
    m_sourceEditor->setPlainText(m_syncedMarkdown);
    m_syncing = false;
    m_frontMatterInSource = false;
    clearSourceDirty();
}

void SplitViewController::refreshSourceFromDocument()
{
    m_undoableText = 0;
    if (!m_literal && (m_sourceMode || m_splitMode))
        fillSource();
}

void SplitViewController::toggleSourceMode(bool on)
{
    if (on == m_sourceMode || m_literal)
        return;

    if (on) {
        // Fuente a pantalla completa y vista dividida son excluyentes.
        if (m_splitMode)
            toggleSplitView(false);
        // Entrar: vuelca el Markdown actual al editor de fuente (con la alineación
        // de tablas preservada, igual que al guardar).
        fillSource();
        m_findBar->setEditor(m_sourceEditor);
    } else {
        // Salir: aplica los cambios del fuente y vuelve al WYSIWYG.
        commitSourceToDocument();
        m_findBar->setEditor(m_editor);
    }
    m_sourceMode = on;
    clearSourceDirty();
    const int scroll = m_editor->verticalScrollBar()->value();
    updateEditorVisibility();
    m_editor->verticalScrollBar()->setValue(scroll);

    // Las acciones de formato/inserción no aplican al texto plano: se desactivan
    // (también sus atajos) en modo fuente.
    setWysiwygActionsEnabled(!on);
    if (!on)
        emit formatActionsShouldUpdate();  // refina lo que se acaba de habilitar, y las marcas
    emit tableActionsShouldUpdate();  // y las de tabla (en fuente, siempre inhabilitadas)

    // El índice se nutre de la estructura del documento WYSIWYG, no del texto
    // plano: se deshabilita en modo fuente y se reconstruye al volver (el contenido
    // pudo cambiar en el editor de fuente).
    m_outline->setEnabled(!on);
    if (!on)
        m_outline->rebuild(m_editor->document());

    if (m_sourceModeAction && m_sourceModeAction->isChecked() != on)
        m_sourceModeAction->setChecked(on);  // mantiene el menú en sincronía
    activeEditor()->setFocus();
    emit wordCountShouldUpdate();
}

void SplitViewController::toggleSplitView(bool on)
{
    if (m_previewable) {
        setPreviewShown(on);
        return;
    }
    if (on == m_splitMode || m_literal)
        return;

    if (on) {
        // Vista dividida y fuente a pantalla completa son excluyentes.
        if (m_sourceMode)
            toggleSourceMode(false);
        // Rellena el panel de fuente con el Markdown actual del documento.
        fillSource();
    } else {
        // Salir: vuelca cualquier edición pendiente del fuente al documento.
        commitSourceToDocument();
    }
    m_splitMode = on;
    m_sourceActive = false;
    updateEditorVisibility();

    if (on) {
        // Si el panel de fuente quedó sin anchura (p. ej. estaba oculto y no había
        // estado guardado), reparte el espacio a partes iguales.
        const QList<int> sizes = m_splitView->sizes();
        if (sizes.size() == 2 && (sizes[0] < 50 || sizes[1] < 50)) {
            const int half = qMax(1, m_splitView->width() / 2);
            m_splitView->setSizes({half, half});
        }
    } else {
        // Al volver a WYSIWYG, reactiva el formato (pudo quedar deshabilitado si el
        // foco estaba en el fuente) y refresca su estado.
        setWysiwygActionsEnabled(true);
        m_findBar->setEditor(m_editor);
        emit formatActionsShouldUpdate();
    }

    if (m_splitAction && m_splitAction->isChecked() != on)
        m_splitAction->setChecked(on);  // mantiene el menú en sincronía
    m_editor->setFocus();
    emit wordCountShouldUpdate();
}

void SplitViewController::syncSourceFromDocument()
{
    // WYSIWYG -> fuente. La guarda de "no pisar el panel con foco" la aplica el
    // disparador del temporizador; flushPendingSync llama aquí directamente al
    // salir del WYSIWYG (cuando el foco ya está en el fuente) para dejarlo al día
    // justo antes de que el usuario lo edite.
    if (!m_splitMode)
        return;
    // El documento avisa también de lo que no cambia su Markdown (el tema, el interlineado, la
    // imagen de un diagrama): rehacer el panel borraría lo que aún no tiene sitio en el documento,
    // como una definición de enlace sin usar.
    const QString markdown = mdtable::documentMarkdown(m_editor->document());
    if (markdown == m_syncedMarkdown)
        return;
    m_syncedMarkdown = markdown;
    m_syncing = true;
    const int scroll = m_sourceEditor->verticalScrollBar()->value();
    const QString text = mdliteral::textOf(m_sourceEditor->document());
    replaceText(m_sourceEditor->document(), text,
                m_frontMatterInSource ? m_documentIo->withFrontMatter(markdown) : markdown);
    m_sourceEditor->verticalScrollBar()->setValue(scroll);  // no saltar la vista
    m_syncing = false;
    clearSourceDirty();  // el fuente acaba de igualarse al documento
}

void SplitViewController::syncDocumentFromSource()
{
    // fuente -> WYSIWYG. Solo si seguimos en split y el WYSIWYG no tiene el foco.
    if (!m_splitMode || m_editor->hasFocus() || !m_sourceDirty)
        return;
    commitSourceToDocument();
}

void SplitViewController::flushPendingSync(QWidget *losingFocus)
{
    if (!m_splitMode)
        return;
    // Con un volcado pendiente del fuente, aplícalo ya (para que el WYSIWYG esté al día
    // al llegar), y al revés. El foco puede venir de otro sitio: la barra de búsqueda
    // reemplaza en un panel sin dárselo.
    if (losingFocus != m_editor && m_syncToDocTimer->isActive()) {
        m_syncToDocTimer->stop();
        commitSourceToDocument();
    } else if (losingFocus != m_sourceEditor && m_syncToSourceTimer->isActive()) {
        m_syncToSourceTimer->stop();
        syncSourceFromDocument();
    }
}
