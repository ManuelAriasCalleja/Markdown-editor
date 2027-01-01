/// \file
/// \brief Filtro de eventos y manejo de entrada de MainWindow (eventFilter y sus sub-manejadores).

// Filtro de eventos y manejo de entrada de MainWindow: el despachador
// eventFilter y sus sub-manejadores (rueda+Ctrl para zoom, arrastrar-soltar,
// enlaces, tareas, notas al pie, menú contextual del corrector, continuación de
// listas en el fuente, protección de fórmulas/shortcodes), más helpers de
// interacción (openLink, goToHeading, footnotes, shortcode). Son métodos de
// MainWindow, separados de mainwindow.cpp para aligerarlo.

#include "mainwindow.h"

#include "docformat.h"
#include "editorstack.h"
#include "blockconstructs.h"
#include "codeblock.h"
#include "fencescan.h"
#include "footnotes.h"
#include "headingedit.h"
#include "hittest.h"
#include "literaltext.h"
#include "tasklist.h"
#include "distractionfreecontroller.h"
#include "documentio.h"
#include "exportcontroller.h"
#include "exporters.h"
#include "filecontroller.h"
#include "formatcontroller.h"
#include "formulacontroller.h"
#include "insertcontroller.h"
#include "tablecontroller.h"
#include "findreplacebar.h"
#include "focuseditor.h"
#include "htmlanchors.h"
#include "htmlpage.h"
#include "markdownrender.h"
#include "linksafety.h"
#include "localresource.h"
#include "linktargets.h"
#include "listcontinuation.h"
#include "gotoheadingdialog.h"
#include "commandpalettedialog.h"
#include "inputrules.h"
#include "nav.h"
#include "diagramcontroller.h"
#include "autopair.h"
#include "splitviewcontroller.h"
#include "mathblocks.h"
#include "moveline.h"
#include "outline.h"
#include "outlinepanel.h"
#include "rawhtml.h"
#include "shortcodes.h"
#include "spellcontroller.h"
#include "splitviewcontroller.h"
#include "tableedit.h"
#include "themecontroller.h"
#include "singleinstance.h"
#include "tabdrag.h"
#include <QApplication>
#include <QTextList>
#include <QCursor>
#include <QDrag>
#include <QTabBar>
#include <QTimer>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QStatusBar>
#include <QAction>
#include <QDesktopServices>
#include <QDialog>
#include <QDropEvent>
#include <QMouseEvent>
#include <QEvent>
#include <QFileInfo>
#include <QKeyEvent>
#include <QKeySequence>
#include <QToolTip>
#include <QContextMenuEvent>
#include <QInputDialog>
#include <QInputMethodEvent>
#include <QScrollBar>
#include <QSplitter>
#include <QTextCharFormat>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextEdit>
#include <QTextFragment>
#include <QUrl>
#include <QWheelEvent>

#include <algorithm>

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // Zoom de los diálogos. Este filtro está instalado también en QApplication, así
    // que ve el «pulido» (Polish) de cualquier widget de la aplicación: el momento
    // justo antes de mostrarse, y el primero en el que Qt ya sabe de qué clase es
    // (durante el constructor todavía no). Es la única forma de alcanzarlos a TODOS
    // sin escalarlos uno a uno: los abren MainWindow, EditorStack y sus
    // controladores, y unos cuantos son de Qt (QMessageBox, QInputDialog). Nunca
    // consume el evento: el diálogo tiene que seguir puliéndose.
    if (event->type() == QEvent::Polish) {
        if (auto *dialog = qobject_cast<QDialog *>(watched))
            applyDialogZoom(dialog);
    }
    // Pestaña arrastrada desde otra ventana, soltada en cualquier punto de ESTA.
    // (Se mira primero el tipo: este filtro ve TODOS los eventos de la aplicación.)
    const QEvent::Type type = event->type();
    if (type == QEvent::DragEnter || type == QEvent::DragMove || type == QEvent::Drop) {
        if (auto *w = qobject_cast<QWidget *>(watched); w && w->window() == this
                                                       && handleTabDropEvent(event))
            return true;
    }
    // Barra de pestañas (el filtro está en QApplication, así que la ve).
    if ((type == QEvent::MouseButtonPress || type == QEvent::MouseButtonRelease
         || type == QEvent::MouseMove)
        && m_tabs && watched == m_tabs->tabBar() && handleTabBarEvent(event))
        return true;
    // El documento activo aún puede no estar fijado mientras se construye una
    // pestaña (llegan eventos de layout antes); en ese caso, procesamiento normal.
    if (!m_stack)
        return QMainWindow::eventFilter(watched, event);
    // Despachador: delega en el sub-manejador del objeto vigilado. El primero que
    // consume el evento gana; si ninguno lo hace, sigue el procesamiento normal.
    if (watched == m_stack->editor()->viewport()) {
        if (handleViewportEvent(event))
            return true;
    } else if (watched == m_stack->editor() && event->type() == QEvent::KeyPress) {
        if (handleEditorKeyPress(static_cast<QKeyEvent *>(event)))
            return true;
    } else if (watched == m_stack->editor() && event->type() == QEvent::InputMethod) {
        // Una tecla muerta o un método de entrada: no pasan por las teclas.
        const auto *input = static_cast<QInputMethodEvent *>(event);
        if (!input->preeditString().isEmpty() || !input->commitString().isEmpty())
            m_stack->diagrams()->prepareInsertion();
    }
    // Se comprueba m_stack->split() porque durante su construcción (al reparentar el editor
    // en el QSplitter) ya llegan eventos aquí, antes de que el puntero esté asignado.
    else if (m_stack->split() && watched == m_stack->split()->sourceEditor()
             && event->type() == QEvent::KeyPress) {
        if (handleSourceKeyPress(static_cast<QKeyEvent *>(event)))
            return true;
    } else if (m_stack->split() && watched == m_stack->split()->sourceEditor()->viewport()) {
        // En un literal, el menú del corrector; la fuente de un Markdown no se corrige.
        if (event->type() == QEvent::ContextMenu && m_stack->split()->isLiteral())
            return m_stack->spell()->showContextMenu(static_cast<QContextMenuEvent *>(event));
        if (handleZoomAndFileDrop(event))
            return true;
    }
    return QMainWindow::eventFilter(watched, event);
}

bool MainWindow::handleTabBarEvent(QEvent *event)
{
    QTabBar *bar = m_tabs->tabBar();
    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        const auto *me = static_cast<QMouseEvent *>(event);
        m_tabPressStack = nullptr;
        if (me->button() != Qt::LeftButton)
            return false;
        const QPoint pos = me->position().toPoint();
        const int index = bar->tabAt(pos);
        // Pulsar sobre el botón de cerrar no es agarrar la pestaña.
        for (const auto side : {QTabBar::LeftSide, QTabBar::RightSide})
            if (const QWidget *button = index >= 0 ? bar->tabButton(index, side) : nullptr;
                button && button->geometry().contains(pos))
                return false;
        m_tabPressStack = stackAt(index);
        return false;
    }
    case QEvent::MouseButtonRelease:
        m_tabPressStack = nullptr;
        return false;
    case QEvent::MouseMove: {
        const auto *me = static_cast<QMouseEvent *>(event);
        if (!m_tabPressStack || !(me->buttons() & Qt::LeftButton))
            return false;
        if (m_tabs->indexOf(m_tabPressStack) < 0) {  // se cerró mientras tanto
            m_tabPressStack = nullptr;
            return false;
        }
        if (!mdtabdrag::leftBar(me->position().toPoint(), bar->rect(),
                                QApplication::startDragDistance() * 4))
            return false;
        EditorStack *stack = m_tabPressStack;
        m_tabPressStack = nullptr;  // una vez por pulsación
        // «Sin título»: nada que llevar. No se consume el movimiento, que el
        // reordenado de la barra siga su curso.
        if (stack->documentIo()->currentFile().isEmpty())
            return false;
        // Sin socket propio la ventana destino no sabría a quién avisar.
        if (m_instanceName.isEmpty()) {
            showStatusMessage(tr("Arrastrar entre ventanas no está disponible en esta sesión."));
            return false;
        }
        // Con una sola pestaña también se puede: al adoptarla, esta ventana se cierra sola.
        startTabDrag(stack);
        return true;
    }
    default:
        return false;
    }
}

void MainWindow::startTabDrag(EditorStack *stack)
{
    const QString path = stack->documentIo()->currentFile();
    if (path.isEmpty())
        return;  // «Sin título»: no hay nada que abrir en la otra ventana
    QTabBar *bar = m_tabs->tabBar();
    const int index = m_tabs->indexOf(stack);
    // Termina el movimiento interno de la pestaña (QTabBar cree que sigue en curso):
    // sin esto, el QDrag y el arrastre de la barra pelean por el ratón.
    const QPoint global = QCursor::pos();
    QMouseEvent release(QEvent::MouseButtonRelease, QPointF(bar->mapFromGlobal(global)),
                        QPointF(global), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(bar, &release);
    // La ventana destino carga lo que hay en disco: se guarda (o descarta) antes,
    // con la pregunta de siempre; cancelar aborta el arrastre.
    m_tabs->setCurrentWidget(stack);
    if (!stack->file()->maybeHandOver())
        return;
    const mdtabdrag::Payload payload{path, handoffCursor(stack), m_instanceName};
    auto *drag = new QDrag(bar);
    drag->setMimeData(mdtabdrag::toMime(payload));
    drag->setPixmap(bar->grab(bar->tabRect(index)));
    // La pestaña no se cierra aquí: lo hace closeTabForPath cuando la ventana destino
    // confirma (kAdopted) que la abrió. Soltar en el vacío o cancelar no pierde nada.
    // Ojo: durante exec() llega ese mensaje y la pestaña puede desaparecer: `stack`
    // no se toca después.
    m_draggingTab = true;
    drag->exec(Qt::MoveAction);
    m_draggingTab = false;
    if (m_closeWhenDragEnds) {
        m_closeWhenDragEnds = false;
        QTimer::singleShot(0, this, &QWidget::close);
    }
}

bool MainWindow::handleTabDropEvent(QEvent *event)
{
    const QEvent::Type type = event->type();
    if (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop)
        return false;
    auto *drop = static_cast<QDropEvent *>(event);
    mdtabdrag::Payload payload;
    if (!mdtabdrag::fromMime(drop->mimeData(), payload))
        return false;  // otro tipo de arrastre: lo trata quien corresponda
    if (!mdtabdrag::accepts(payload, m_instanceName)) {
        drop->ignore();  // el nuestro: reordenar es cosa de la barra
        return true;
    }
    drop->setDropAction(Qt::MoveAction);
    drop->accept();
    if (type != QEvent::Drop)
        return true;
    // Se abre tras volver del evento: el origen espera dentro de QDrag::exec() y
    // un diálogo modal (archivo que no abre) con el arrastre aún activo sería un lío.
    QTimer::singleShot(0, this, [this, payload] {
        openExternalPaths({payload.path});
        if (!hasOpenFile(payload.path))
            return;  // la carga falló: la pestaña original se conserva
        setCursorPosition(payload.cursor);  // -1 (venía del modo fuente): no mueve nada
        // Sin bloquear: el origen está dentro de QDrag::exec(), pero si tarda no se
        // congela esta ventana esperándolo.
        SingleInstance::sendAsync(payload.source, {SingleInstance::kAdopted, {payload.path}});
    });
    return true;
}

bool MainWindow::handleZoomAndFileDrop(QEvent *event)
{
    if (event->type() == QEvent::Wheel) {
        auto *wheel = static_cast<QWheelEvent *>(event);
        if (wheel->modifiers() & Qt::ControlModifier) {
            if (wheel->angleDelta().y() > 0)
                zoomInText();
            else if (wheel->angleDelta().y() < 0)
                zoomOutText();
            return true;  // consumimos el evento: no desplazar
        }
    }
    // Arrastrar y soltar archivos los abre (en lugar de que el editor los inserte
    // como texto). El arrastre de texto interno no trae URLs y pasa, y un enlace o una
    // imagen del navegador, que no son archivos, los inserta el editor.
    else if (event->type() == QEvent::DragEnter ||
             event->type() == QEvent::DragMove ||
             event->type() == QEvent::Drop) {
        auto *drop = static_cast<QDropEvent *>(event);
        QStringList paths;
        const QList<QUrl> urls = drop->mimeData()->urls();
        for (const QUrl &url : urls)
            if (const QString path = url.toLocalFile(); !path.isEmpty())
                paths << path;
        if (!paths.isEmpty()) {
            // Cada uno en su pestaña (como Archivo → Abrir), tras volver del evento: abrirlos puede
            // preguntar algo, y quien los suelta está esperando.
            if (event->type() == QEvent::Drop)
                QTimer::singleShot(0, this, [this, paths] { openExternalPaths(paths); });
            drop->acceptProposedAction();
            return true;
        }
    }
    return false;
}

bool MainWindow::handleViewportEvent(QEvent *event)
{
    if (event->type() == QEvent::ContextMenu) {
        return m_stack->spell()->showContextMenu(static_cast<QContextMenuEvent *>(event));
    }
    if (handleZoomAndFileDrop(event))
        return true;
    // Al pasar por encima de un enlace: cursor de mano y pista de cómo abrirlo.
    // (El clic normal coloca el cursor para editar; Ctrl+clic abre.)
    if (event->type() == QEvent::MouseMove) {
        auto *me = static_cast<QMouseEvent *>(event);
        if (me->buttons() == Qt::NoButton) {
            // Overlay del bloque de código (etiqueta de lenguaje + copiar): se muestra
            // u oculta según el ratón esté o no sobre un fence. No consume el evento.
            m_stack->updateCodeBlockOverlay(me->position().toPoint());
            // Sobre la casilla de una tarea: cursor de mano y pista de clic.
            if (mdtask::isCheckboxAt(m_stack->editor(), me->position().toPoint())) {
                m_stack->editor()->viewport()->setCursor(Qt::PointingHandCursor);
                statusBar()->showMessage(tr("Clic para marcar o desmarcar la tarea"));
                return true;
            }
            // Sobre una referencia de nota al pie: cursor de mano y pista.
            if (!footnoteRefIdAt(me->position().toPoint()).isEmpty()) {
                m_stack->editor()->viewport()->setCursor(Qt::PointingHandCursor);
                statusBar()->showMessage(tr("Clic para ir a la nota al pie"));
                return true;
            }
            // Sobre un ancla: cómo se llama, que es lo que hay que poner en el enlace.
            if (const QString name = anchorNameAt(me->position().toPoint()); !name.isEmpty()) {
                m_stack->editor()->viewport()->setCursor(Qt::PointingHandCursor);
                QToolTip::showText(me->globalPosition().toPoint(),
                                   tr("Ancla: aquí llevan los enlaces a #%1").arg(name),
                                   m_stack->editor()->viewport());
                return true;
            }
            const QString href = m_stack->editor()->anchorAt(me->position().toPoint());
            if (!href.isEmpty()) {
                m_stack->editor()->viewport()->setCursor(Qt::PointingHandCursor);
                statusBar()->showMessage(
                    tr("Ctrl+clic para abrir el enlace: %1").arg(href));
                // Popover junto al cursor con el destino (no hay que mirar la barra de
                // estado). Repetir showText con el mismo texto no parpadea.
                QToolTip::showText(me->globalPosition().toPoint(), href,
                                   m_stack->editor()->viewport());
                return true;  // si no, QTextEdit restablecería el cursor a I-beam
            }
            // Acabamos de salir de un enlace: restablece cursor y pista.
            if (m_stack->editor()->viewport()->cursor().shape() == Qt::PointingHandCursor) {
                m_stack->editor()->viewport()->setCursor(Qt::IBeamCursor);
                statusBar()->clearMessage();
                QToolTip::hideText();
            }
        }
    }
    // Doble clic sobre una fórmula renderizada: abre el diálogo de edición con el
    // TeX precargado. Sin esto las fórmulas serían de solo lectura.
    else if (event->type() == QEvent::MouseButtonDblClick) {
        auto *me = static_cast<QMouseEvent *>(event);
        if (me->button() == Qt::LeftButton
            && m_stack->formula()->editFormulaAt(me->position().toPoint()))
            return true;
    }
    else if (event->type() == QEvent::MouseButtonPress) {
        auto *me = static_cast<QMouseEvent *>(event);
        // Ctrl+clic izquierdo sobre un enlace lo abre en la aplicación externa.
        if (me->button() == Qt::LeftButton
            && (me->modifiers() & Qt::ControlModifier)) {
            const QString href = m_stack->editor()->anchorAt(me->position().toPoint());
            if (!href.isEmpty()) {
                openLink(href);
                return true;  // no mover el cursor de texto
            }
        }
        // Clic izquierdo simple sobre una referencia de nota al pie: salta a su
        // definición al final del documento.
        if (me->button() == Qt::LeftButton && me->modifiers() == Qt::NoModifier
            && jumpToFootnoteAt(me->position().toPoint()))
            return true;
        // Clic izquierdo simple sobre la casilla de un ítem de tarea: la
        // marca/desmarca (round-trip a `- [x]`/`- [ ]` lo da Qt solo).
        if (me->button() == Qt::LeftButton && me->modifiers() == Qt::NoModifier
            && mdtask::toggleCheckboxAt(m_stack->editor(), me->position().toPoint()))
            return true;  // consumido: no coloca el cursor ni inicia selección
    }
    return false;
}

namespace {

// Lo que un párrafo tiene por estar en su celda: la alineación de la columna y la cita de la tabla.
QTextBlockFormat cellFormat(const QTextBlock &block)
{
    QTextBlockFormat format;
    if (!QTextCursor(block).currentTable())
        return format;
    const QTextBlockFormat from = block.blockFormat();
    for (const int property : {int(QTextFormat::BlockAlignment), int(QTextFormat::BlockQuoteLevel)})
        if (from.hasProperty(property))
            format.setProperty(property, from.property(property));
    return format;
}

// Un párrafo corriente sin texto: no hay lista, cita ni otro formato del que salir.
bool isEmptyParagraph(const QTextBlock &block)
{
    QTextBlockFormat format = block.blockFormat();
    if (block.length() > 1 || format.headingLevel() > 0 || format.indent() > 0
        || format.marker() != QTextBlockFormat::MarkerType::NoMarker)
        return false;
    for (const int own : {QTextFormat::LineHeight, QTextFormat::LineHeightType, QTextFormat::BlockTopMargin,
                          QTextFormat::BlockBottomMargin, QTextFormat::HeadingLevel,
                          QTextFormat::BlockIndent, QTextFormat::BlockMarker})
        format.clearProperty(own);
    return format == cellFormat(block);
}

// Intro en un bloque que no es un párrafo con texto.
bool handleReturn(QTextEdit *editor, const QKeyEvent *ke)
{
    if (ke->key() != Qt::Key_Return && ke->key() != Qt::Key_Enter)
        return false;
    const auto mods = ke->modifiers() & ~Qt::KeypadModifier;
    QTextCursor c = editor->textCursor();
    const QTextBlock block = editor->document()->findBlock(c.selectionStart());
    const QTextBlockFormat format = block.blockFormat();
    if (mods == Qt::ShiftModifier
        && (format.hasProperty(QTextFormat::BlockCodeFence)
            || format.hasProperty(QTextFormat::BlockCodeLanguage))) {
        c.insertBlock();  // en el código, un U+2028 no es otra línea para casi ningún programa
    } else if (mods == Qt::NoModifier && format.boolProperty(mdhtml::BlockProperty)) {
        const int position = c.selectionStart() - block.position();
        if (mdhtml::breaksInside(block, position)) {
            c.insertText(QString(QChar::LineSeparator));  // otra línea del mismo HTML
        } else if (position > 0) {
            c.insertBlock();
            QTextBlockFormat text = c.blockFormat();
            text.clearProperty(mdhtml::BlockProperty);
            c.setBlockFormat(text);
        } else {
            return false;
        }
    } else if (mods == Qt::NoModifier && !c.hasSelection() && isEmptyParagraph(block)) {
        // Aquí Qt solo quita el formato, si tiene alguno, y siempre tiene el interlineado: no bajaría nunca.
        c.insertBlock(cellFormat(block), QTextCharFormat());
    } else {
        return false;
    }
    editor->setTextCursor(c);
    editor->ensureCursorVisible();
    return true;
}

// Retroceso al principio de una línea de código de una lista: Qt solo saca de ella esa línea. La
// primera saca el bloque entero, y las demás se unen a la de encima.
bool handleCodeBackspace(QTextEdit *editor, const QKeyEvent *ke)
{
    QTextCursor c = editor->textCursor();
    if (ke->key() != Qt::Key_Backspace || (ke->modifiers() & ~(Qt::ShiftModifier | Qt::KeypadModifier))
        || c.hasSelection() || !c.atBlockStart() || c.blockFormat().indent() < 1)
        return false;
    const mdcodeblock::Group group = mdcodeblock::groupAt(editor->document(), c.blockNumber());
    if (!group.valid)
        return false;
    if (c.blockNumber() > group.firstBlock) {
        c.deletePreviousChar();
    } else {
        QTextBlockFormat format;
        format.setIndent(c.blockFormat().indent() - 1);
        QTextCursor lines = c;
        lines.setPosition(editor->document()->findBlockByNumber(group.lastBlock).position(),
                          QTextCursor::KeepAnchor);
        lines.mergeBlockFormat(format);
    }
    editor->setTextCursor(c);
    editor->ensureCursorVisible();
    return true;
}

// Lo que parte un encabezado o lo une con otro párrafo: Qt deja en el texto la negrita y el tamaño que
// tenía, y se guardaría en negrita.
bool handleHeadingKeys(QTextEdit *editor, const QKeyEvent *ke)
{
    QTextCursor c = editor->textCursor();
    const auto mods = ke->modifiers() & ~Qt::KeypadModifier;
    const QString text = ke->text();
    const bool cuts = ke->matches(QKeySequence::Cut);  // también Mayús+Supr
    const bool erases = !cuts && (ke->key() == Qt::Key_Backspace || ke->key() == Qt::Key_Delete);
    if ((ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) && mods == Qt::NoModifier) {
        if (!mdheading::splitBlock(c))
            return false;
    } else if (!c.hasSelection() && erases && !(mods & ~(Qt::ShiftModifier | Qt::ControlModifier))) {
        const bool back = ke->key() == Qt::Key_Backspace;
        const bool word = mods & Qt::ControlModifier;
        // En una lista o con sangría, Retroceso no une: la quita.
        if (back ? !c.atBlockStart() || (!word && (c.currentList() || c.blockFormat().indent() > 0))
                 : !c.atBlockEnd())
            return false;
        if (back)
            c.movePosition(word ? QTextCursor::PreviousWord : QTextCursor::PreviousCharacter,
                           QTextCursor::KeepAnchor);
        else
            c.movePosition(word ? QTextCursor::NextWord : QTextCursor::NextCharacter,
                           QTextCursor::KeepAnchor);
        // Junto a una tabla, Qt selecciona la tabla entera.
        const int blocks = c.document()->findBlock(c.selectionEnd()).blockNumber()
                           - c.document()->findBlock(c.selectionStart()).blockNumber();
        if (blocks != 1 || !mdheading::joinsLevels(c))
            return false;
        mdheading::removeSelection(c);
    } else if (!mdheading::joinsLevels(c)) {
        return false;
    } else if (erases || cuts) {
        if (cuts)
            editor->copy();
        mdheading::removeSelection(c);
    } else {
        const auto &pairs = mdautopair::defaultPairs();
        const bool wraps = std::any_of(pairs.begin(), pairs.end(), [&text](const mdautopair::Pair &p) {
            return text == QString(p.open);
        });
        const bool tab = ke->key() == Qt::Key_Tab && mods == Qt::NoModifier;
        if (text.isEmpty() || !(text.at(0).isPrint() || text.at(0).isHighSurrogate() || tab) || wraps
            || mods == Qt::ControlModifier || mods == (Qt::ControlModifier | Qt::ShiftModifier))
            return false;
        c.beginEditBlock();
        mdheading::removeSelection(c);
        c.insertText(text, mdmath::plainFormat(c.charFormat()));
        c.endEditBlock();
    }
    editor->setTextCursor(c);
    editor->ensureCursorVisible();
    return true;
}

}  // namespace

bool MainWindow::handleEditorKeyPress(QKeyEvent *ke)
{
    // Interceptación de teclas sobre el editor WYSIWYG para proteger las fórmulas
    // renderizadas frente a edición accidental con el teclado.
    //
    // Antes de un pegado, ajusta la selección para que coja los grupos de math
    // enteros (no a media fórmula). El paste real lo sigue haciendo QTextEdit con
    // la selección ya extendida, así que aquí NO se consume.
    if (m_stack->diagrams()->handleKeyPress(ke))
        return true;
    if (ke->matches(QKeySequence::Paste))
        m_stack->formula()->guardPasteAgainstMath();
    if (m_stack->formula()->handleMathKeyPress(ke))
        return true;
    // Tab / Mayús+Tab dentro de una tabla: salta a la celda siguiente / anterior
    // (en la última celda, Tab añade una fila), como en una hoja de cálculo. Fuera
    // de una tabla devuelve false y Tab sigue su curso normal.
    if ((ke->key() == Qt::Key_Tab || ke->key() == Qt::Key_Backtab)
        && !(ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        && m_stack->navigateTableCell(ke->key() == Qt::Key_Tab))
        return true;
    if (handleReturn(m_stack->editor(), ke) || handleCodeBackspace(m_stack->editor(), ke)
        || handleHeadingKeys(m_stack->editor(), ke) || handleListTab(ke))
        return true;
    // Shortcodes `:nombre:`: al teclear el ':' de cierre, si delante hay un
    // `:nombre:` conocido se sustituye por su símbolo. Insertamos el ':' y
    // expandimos nosotros (solo en el editor WYSIWYG, solo al teclear).
    if (ke->text() == QStringLiteral(":")
        && !(ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
        QTextCursor cursor = m_stack->editor()->textCursor();
        cursor.insertText(QStringLiteral(":"));
        expandShortcodeBefore(cursor);
        return true;
    }
    // Reglas de entrada: al teclear espacio tras un marcador de bloque al inicio de
    // línea (`#`, `>`, `-`, `1.`…), transforma el bloque en su formato (sin dejar el
    // marcador literal), igual que la barra/atajos. Corre antes del auto-emparejado.
    if (ke->text() == QStringLiteral(" ")
        && !(ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        && applyInputRule())
        return true;  // consumido: no se inserta el espacio literal
    return applyAutoPair(m_stack->editor(), ke);
}

// Tab al principio de un elemento de lista lo sangra, como en cualquier editor. Un tabulador ahí,
// al guardarse, convertía el elemento en código.
bool MainWindow::handleListTab(const QKeyEvent *ke)
{
    const bool forward = ke->key() == Qt::Key_Tab && ke->modifiers() == Qt::NoModifier;
    if (!forward && ke->key() != Qt::Key_Backtab)
        return false;
    const QTextCursor c = m_stack->editor()->textCursor();
    if ((ke->modifiers() & ~Qt::ShiftModifier) || c.hasSelection() || !c.atBlockStart()
        || !c.currentList())
        return false;
    if (!forward)
        m_stack->format()->outdentList();
    else
        m_stack->format()->indentList();
    return true;
}

bool MainWindow::applyInputRule()
{
    QTextEdit *ed = m_stack->editor();
    QTextCursor c = ed->textCursor();
    if (c.hasSelection())
        return false;
    const QTextBlock block = c.block();
    // Solo en párrafo normal: no re-disparar dentro de un encabezado o una lista ya
    // formateados (donde `applyList`/`applyHeading` harían un toggle no deseado).
    // Y donde quepa: en el código, en el HTML y en una celda, lo tecleado es texto.
    if (block.blockFormat().headingLevel() != 0 || !mdblock::admitsBlocks(block)
        || block.blockFormat().boolProperty(mdhtml::BlockProperty))
        return false;
    QTextCursor written(ed->document());  // el formato de lo que hay, no el de lo que se escriba
    written.setPosition(c.position());
    if ((written.charFormat().boolProperty(mdmath::IsMathProperty) || written.charFormat().fontFixedPitch())
        && !written.atBlockStart())
        return false;  // una fórmula o un código no son un marcador
    const QString before = block.text().left(c.positionInBlock());
    const mdinputrules::Rule r = mdinputrules::ruleForPrefix(before);
    // En una cita, lo mismo: la orden es un conmutador, y la quitaría.
    // Y la casilla es la única que va en una lista. Si el elemento ya la tiene, la ha heredado del de
    // antes con Intro, y quien la teclea quiere una sola: vale la que escribe.
    const bool task = r.kind == mdinputrules::Kind::Task;
    if (r.kind == mdinputrules::Kind::None || task != (c.currentList() != nullptr)
        || (r.kind == mdinputrules::Kind::Quote
            && block.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) > 0))
        return false;

    // Borra el marcador y aplica el formato, todo en un solo paso de deshacer.
    QTextCursor guard(ed->document());
    guard.beginEditBlock();
    QTextCursor del = c;
    del.movePosition(QTextCursor::StartOfBlock, QTextCursor::KeepAnchor);
    del.removeSelectedText();
    ed->setTextCursor(del);
    switch (r.kind) {
    case mdinputrules::Kind::Heading:
        m_stack->format()->applyHeading(r.level);
        break;
    case mdinputrules::Kind::Quote:
        m_stack->format()->toggleBlockquote();
        break;
    case mdinputrules::Kind::BulletList:
        m_stack->format()->applyList(QTextListFormat::ListDisc);
        break;
    case mdinputrules::Kind::NumberedList:
        m_stack->format()->startNumberedList(r.number, r.suffix);
        break;
    case mdinputrules::Kind::Task:
        m_stack->format()->startTask(r.done);
        break;
    case mdinputrules::Kind::None:
        break;
    }
    guard.endEditBlock();
    return true;
}

bool MainWindow::handleSourceKeyPress(QKeyEvent *ke)
{
    const auto mods = ke->modifiers() & ~Qt::KeypadModifier;

    // Comandos de línea (solo en la vista de código; este manejador solo corre para
    // el editor de fuente). Ctrl+Shift+K no choca con «Bloque de código» porque esa
    // acción está deshabilitada mientras el fuente tiene el foco.
    if (mods == Qt::AltModifier && ke->key() == Qt::Key_Up) {
        m_stack->moveLineUp();
        return true;
    }
    if (mods == Qt::AltModifier && ke->key() == Qt::Key_Down) {
        m_stack->moveLineDown();
        return true;
    }
    if (mods == Qt::ControlModifier && ke->key() == Qt::Key_D) {
        m_stack->duplicateLine();
        return true;
    }
    if (mods == Qt::ControlModifier && ke->key() == Qt::Key_J) {
        m_stack->joinLines();
        return true;
    }
    if (mods == (Qt::ControlModifier | Qt::ShiftModifier) && ke->key() == Qt::Key_K) {
        m_stack->deleteLine();
        return true;
    }

    if (m_stack->split()->isLiteral()) {
        if (m_stack->handleCodeKey(ke))
            return true;
        // Texto plano: ni listas ni pares automáticos, se escribe lo que se teclea. Y
        // Mayús+Intro es un salto normal: QTextEdit insertaría un U+2028, que acabaría
        // en el archivo y casi ningún otro programa trata como salto de línea.
        if ((ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter)
            && mods == Qt::ShiftModifier) {
            m_stack->activeEditor()->textCursor().insertBlock();
            m_stack->activeEditor()->ensureCursorVisible();
            return true;
        }
        return false;
    }

    // Continuación inteligente de listas en el editor de código fuente.
    if ((ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter)
        && mods == Qt::NoModifier && continueSourceList())
        return true;
    return applyAutoPair(m_stack->split()->sourceEditor(), ke);
}

bool MainWindow::applyAutoPair(QTextEdit *ed, QKeyEvent *ke)
{
    // Solo caracteres imprimibles sin modificadores de comando (Shift sí: hace
    // falta para `(`, `{`…). Backspace/Enter/flechas traen texto vacío o de
    // control y `mdautopair::apply` los ignoraría igualmente.
    if (ke->text().isEmpty()
        || (ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)))
        return false;
    QTextCursor cursor = ed->textCursor();
    if (!mdautopair::apply(cursor, ke->text().at(0), mdautopair::defaultPairs()))
        return false;
    ed->setTextCursor(cursor);
    return true;
}

bool MainWindow::continueSourceList()
{
    QTextEdit *source = m_stack->split()->sourceEditor();
    QTextCursor cursor = source->textCursor();
    if (cursor.hasSelection())
        return false;  // con selección, Enter la reemplaza: comportamiento normal

    const mdlist::Continuation c = mdlist::analyze(cursor.block().text());
    // Delante del texto, Intro solo abre una línea: otro marcador iría delante del que ya hay.
    if (!c.isItem || cursor.positionInBlock() < c.contentStart)
        return false;
    // Dentro de una valla es código.
    const QStringList lines = source->toPlainText().left(cursor.position()).split(QLatin1Char('\n'));
    const QList<bool> indented = mdfence::indentedCode(lines);
    mdfence::Tracker fences;
    for (qsizetype i = 0; i + 1 < lines.size(); ++i)
        fences.feed(lines.at(i), indented.at(i));
    if (fences.inside())
        return false;

    cursor.beginEditBlock();
    if (c.empty) {
        // Ítem vacío: se sale de la lista quitando el marcador (la línea queda en
        // blanco), en vez de insertar otro ítem.
        cursor.movePosition(QTextCursor::StartOfBlock);
        cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
    } else {
        // Nueva línea con la misma sangría y marcador (número incrementado,
        // tarea sin marcar).
        cursor.insertText(QLatin1Char('\n') + c.nextPrefix);
    }
    cursor.endEditBlock();
    source->setTextCursor(cursor);
    return true;
}

void MainWindow::openLink(const QString &href)
{
    if (href.isEmpty())
        return;
    // Los enlaces relativos se resuelven respecto al directorio del documento
    // (la misma baseUrl con la que se cargaron imágenes/enlaces al abrir).
    QUrl url(href);
    const QString fragment = url.fragment(QUrl::FullyDecoded);
    const Place origin = currentPlace();
    if (href.startsWith(QLatin1Char('#'))) {
        if (goToFragment(fragment))
            rememberPlace(origin);
        return;
    }
    if (url.isRelative())
        url = m_stack->editor()->document()->baseUrl().resolved(url);
    if (url.isRelative()) {
        showStatusMessage(tr("Guarda antes el documento: «%1» se busca en su carpeta").arg(href));
        return;
    }
    url = mdresource::located(url);  // en Windows, `C:/x.md`
    const QUrl base = m_stack->editor()->document()->baseUrl();
    // Un archivo de otro equipo no se mira hasta que se haya dicho que sí.
    const bool remote = mdlinksafety::isNetworkFile(url)
                        && mdlinksafety::needsConfirmation(url, base);
    if (remote && !confirmLink(url))
        return;
    // Si el enlace apunta a un archivo local de los nuestros (.md, .txt, .html), lo abrimos en una
    // pestaña (como Archivo → Abrir) en vez de delegar en el SO: como md-editor es
    // el manejador por defecto de los .md, QDesktopServices lanzaría otra instancia
    // de la propia aplicación en lugar de reusar esta ventana.
    if (url.isLocalFile()) {
        const QString path = url.toLocalFile();
        if (mdformat::isKnown(path) && QFileInfo(path).isFile()) {
            openPathInTab(path);
            // Si no se ha podido abrir, la pestaña activa es otro documento.
            if (m_stack->documentIo()->currentFile() != path)
                return;
            const bool moved = !fragment.isEmpty() && !m_stack->split()->isLiteral()
                               && goToFragment(fragment);
            if (moved || m_stack != origin.stack)
                rememberPlace(origin);
            return;
        }
        if (!QFileInfo::exists(path)) {
            showStatusMessage(tr("No existe %1").arg(mdlinksafety::displayed(url)));
            return;
        }
    }
    if (!remote && mdlinksafety::needsConfirmation(url, base) && !confirmLink(url))
        return;
    if (!QDesktopServices::openUrl(url))
        showStatusMessage(tr("No se pudo abrir %1").arg(mdlinksafety::displayed(url)));
}

bool MainWindow::confirmLink(const QUrl &url)
{
    QMessageBox box(QMessageBox::Warning, tr("Abrir enlace"),
                    tr("Este enlace abre algo de fuera del programa, y podría ejecutarse en tu "
                       "equipo. ¿Abrirlo?"),
                    QMessageBox::Cancel, this);
    box.setTextFormat(Qt::PlainText);
    box.setInformativeText(mdlinksafety::displayed(url));
    const QPushButton *open = box.addButton(tr("Abrir"), QMessageBox::AcceptRole);
    box.setDefaultButton(QMessageBox::Cancel);
    box.exec();
    return box.clickedButton() == open;
}

bool MainWindow::goToFragment(const QString &fragment)
{
    if (fragment.isEmpty())
        return false;
    const bool source = m_stack->split()->sourceMode();
    const QTextEdit *ed = m_stack->activeEditor();
    const int position = source ? mdanchor::findTargetInSource(ed->toPlainText(), fragment)
                                : mdanchor::findTarget(ed->document(), fragment);
    if (position < 0) {
        showStatusMessage(tr("No se encuentra «%1» en este documento").arg(fragment));
        return false;
    }
    showPosition(position);
    return true;
}

void MainWindow::showPosition(int position)
{
    QTextEdit *ed = m_stack->activeEditor();
    QTextCursor cursor(ed->document());
    cursor.setPosition(position);
    ed->setTextCursor(cursor);
    ed->ensureCursorVisible();
    // Arriba del todo: lo que se quiere leer es lo que viene después.
    QScrollBar *bar = ed->verticalScrollBar();
    bar->setValue(bar->value() + ed->cursorRect().top());
    ed->setFocus();
}

void MainWindow::followLink()
{
    const QTextEdit *ed = m_stack->activeEditor();
    const QTextCursor cursor = ed->textCursor();
    QString href;
    if (ed == m_stack->editor()) {
        // El enlace del que se está dentro, y si no, el que empieza o acaba en el cursor.
        const QTextBlock block = cursor.block();
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.charFormat().isAnchor() && f.position() <= cursor.position()
                && cursor.position() <= f.position() + f.length())
                href = f.charFormat().anchorHref();
        }
    } else {
        href = mdlink::targetAt(ed->toPlainText(), cursor.position());
    }
    if (href.isEmpty())
        showStatusMessage(tr("No hay ningún enlace en el cursor"));
    else
        openLink(href);
}

MainWindow::Place MainWindow::currentPlace() const
{
    const QTextCursor cursor = m_stack->activeEditor()->textCursor();
    QTextCursor line(cursor.block());
    line.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    return {m_stack, m_stack->documentIo()->currentFile(), cursor, line, cursor.position(),
            m_stack->activeEditor() != m_stack->editor(), m_stack->contentRevision(),
            m_stack->activeEditor()->document()->toRawText()};
}

void MainWindow::rememberPlace(const Place &place)
{
    constexpr int kMaxPlaces = 100;
    m_places.append(place);
    // Seguidos desde el mismo documento, una sola copia de su texto.
    for (const Place &other : std::as_const(m_places))
        if (other.text == place.text) {
            m_places.last().text = other.text;
            break;
        }
    if (m_places.size() > kMaxPlaces)
        m_places.removeFirst();
    m_backAction->setEnabled(true);
}

// ¿Tiene `now` en `caret` lo mismo alrededor, en su línea, que `before` en `position`?
static bool sameSurroundings(const QString &before, int position, const QString &now, int caret)
{
    const auto around = [](const QString &text, int at) {
        constexpr int kLetters = 20;
        const auto start = at > 0 ? text.lastIndexOf(QChar::ParagraphSeparator, at - 1) + 1 : 0;
        const auto end = text.indexOf(QChar::ParagraphSeparator, at);
        const qsizetype from = qMax(start, qsizetype(at) - kLetters);
        return std::pair(text.mid(from, at - from),
                         text.mid(at, qMin(end < 0 ? text.size() : end, qsizetype(at) + kLetters) - at));
    };
    return around(before, position) == around(now, caret);
}

// ¿Sigue `caret` en su línea, seleccionada en `line`, aunque esta haya cambiado? No, si se ha
// reescrito entera o de una vez con las de antes.
static bool staysInLine(const QTextCursor &line, const QTextCursor &caret)
{
    return line.hasSelection() && caret.position() >= line.anchor() && caret.position() <= line.position()
           && caret.document()->findBlock(line.anchor()) == caret.block();
}

void MainWindow::goBack()
{
    while (!m_places.isEmpty()) {
        const Place place = m_places.takeLast();
        m_backAction->setEnabled(!m_places.isEmpty());
        // Una pestaña reutilizada tiene ya otro documento.
        const bool open = place.stack && m_tabs->indexOf(place.stack) >= 0
                          && place.stack->documentIo()->currentFile() == place.path;
        if (open) {
            m_tabs->setCurrentWidget(place.stack);
        } else {
            if (place.path.isEmpty() || !QFileInfo::exists(place.path))
                continue;  // ya no hay adónde volver: al anterior
            openPathInTab(place.path);
            if (m_stack->documentIo()->currentFile() != place.path)
                return;  // no se ha podido o no se ha querido abrir, y ya se ha dicho
        }
        const QTextEdit *ed = m_stack->activeEditor();
        if ((ed != m_stack->editor()) != place.source)
            return;  // en la otra vista, la posición es otra: se queda donde estuviera
        // Al recargar el documento, reescribirlo desde el código o deshacer eso, los cursores se
        // van al principio o al final: el sitio se busca entonces por el texto.
        const int last = ed->document()->characterCount() - 1;
        const int caret = place.cursor.position();
        // En el código, al limpiarlo o igualarlo al documento solo cambia un trozo, y se quedan en su
        // borde: valen si tienen lo mismo alrededor, o si lo que ha cambiado es su propia línea.
        const QString text = ed->document()->toRawText();
        const bool kept = open && caret > 0 && caret < last
                          && (place.source ? sameSurroundings(place.text, place.position, text, caret)
                                                 || (staysInLine(place.line, place.cursor)
                                                     && mdmoveline::paragraphChanged(place.text, text,
                                                                                     place.position))
                                           : place.revision == place.stack->contentRevision());
        const int position =
            kept ? caret : mdmoveline::movedPosition(place.text, text, place.position);
        showPosition(qBound(0, position, last));
        return;
    }
}

QString MainWindow::anchorNameAt(const QPoint &viewportPos) const
{
    const QTextEdit *ed = m_stack->editor();
    const QTextCursor near = ed->cursorForPosition(viewportPos);
    for (const int position : {near.position() - 1, near.position()}) {
        const QString name = mdanchor::nameAt(ed->document(), position);
        if (name.isEmpty())
            continue;
        QTextCursor c(ed->document());
        c.setPosition(position);
        const QRect from = ed->cursorRect(c);
        c.setPosition(position + 1);
        if (from.united(ed->cursorRect(c)).contains(viewportPos))
            return name;
    }
    return {};
}

void MainWindow::openPreviewLink(const QUrl &url)
{
    // La página puede ser de cualquiera, y aquí basta un clic: solo se abre lo que se
    // edita en el programa y lo que va al navegador o al correo, nunca otro archivo local
    // (podría ser un ejecutable).
    static const QStringList schemes = {QStringLiteral("http"), QStringLiteral("https"),
                                        QStringLiteral("mailto")};
    if (schemes.contains(url.scheme())
        || (mdhtmlpage::isRegularLocalFile(url) && mdformat::isKnown(url.toLocalFile())))
        openLink(url.toString());
    else
        showStatusMessage(tr("No se abre desde la vista previa: %1").arg(url.toDisplayString()));
}

void MainWindow::normalizeOutlineWidth()
{
    // El ancho del dock se persiste en windowState y puede volver
    // desproporcionado (p. ej. heredado del modo sin distracciones, que lo
    // ensancha a propósito). Solo aplica fuera de ese modo y con el dock
    // visible; si ocupa más de un tercio de la ventana lo devolvemos a un
    // ancho de lectura cómodo para que el editor no quede en una franja.
    if (!m_outline->isVisible() || (m_distraction && m_distraction->isActive()))
        return;
    constexpr int kNormalOutlineWidth = 280;
    if (m_outline->width() > qMax(kNormalOutlineWidth, width() / 3))
        resizeDocks({m_outline}, {kNormalOutlineWidth}, Qt::Horizontal);
}

void MainWindow::goToHeading()
{
    // En la vista de código, los de su texto, que puede no estar aún en el documento.
    QTextEdit *ed = m_stack->split()->sourceMode() ? m_stack->activeEditor() : m_stack->editor();
    const QList<OutlineHeading> headings =
        ed == m_stack->editor() ? mdoutline::headingsOf(ed->document())
                                : mdanchor::headingsInSource(mdliteral::textOf(ed->document()));
    if (headings.isEmpty()) {
        showStatusMessage(tr("El documento no tiene encabezados."));
        return;
    }
    GoToHeadingDialog dialog(headings, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const int blockNumber = dialog.selectedBlockNumber();
    const QTextBlock block = ed->document()->findBlockByNumber(blockNumber);
    if (!block.isValid())
        return;
    QTextCursor cursor(block);
    ed->setTextCursor(cursor);
    ed->ensureCursorVisible();
    ed->setFocus();
}

void MainWindow::goToLine()
{
    // Sobre el editor activo (no solo el WYSIWYG): en la vista de fuente las líneas
    // son las del Markdown, en la WYSIWYG son los bloques renderizados.
    QTextEdit *ed = m_stack->activeEditor();
    const int lineCount = ed->document()->blockCount();
    const int current = ed->textCursor().blockNumber() + 1;  // 1-based para el usuario

    bool ok = false;
    const int requested = QInputDialog::getInt(
        this, tr("Ir a línea"), tr("Número de línea (1–%1):").arg(lineCount),
        current, 1, lineCount, /*step=*/1, &ok);
    if (!ok)
        return;

    const QTextBlock block =
        ed->document()->findBlockByNumber(mdnav::clampLine(requested, lineCount) - 1);
    if (!block.isValid())
        return;
    QTextCursor cursor(block);
    ed->setTextCursor(cursor);
    ed->ensureCursorVisible();
    ed->setFocus();
}

void MainWindow::commandPalette()
{
    // Se recolectan las acciones EN EL MOMENTO de abrir: así la lista refleja el
    // contexto actual (solo las visibles y habilitadas del editor activo). Lo que los menús
    // ponen al día al abrirse, aquí hay que pedirlo.
    updateRevertAction();
    refreshUserMenus();
    const QList<mdcommands::Command> commands = mdcommands::collectCommands(menuBar());
    if (commands.isEmpty())
        return;
    CommandPaletteDialog dialog(commands, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (QAction *action = dialog.selectedAction())
        action->trigger();
}

void MainWindow::expandShortcodeBefore(const QTextCursor &cursor)
{
    const QTextBlock block = cursor.block();
    const int blockStart = block.position();
    const int end = cursor.position() - blockStart;  // tras el ':' de cierre, en el bloque
    const QString text = block.text();
    if (end < 2 || text.at(end - 1) != QLatin1Char(':'))
        return;
    // En el código, `a[1:pi:2]` es lo que se ha querido escribir.
    if (mdcodeblock::isCode(block.blockFormat())
        || block.blockFormat().boolProperty(mdhtml::BlockProperty)
        || cursor.charFormat().fontFixedPitch())
        return;
    // Busca el ':' de apertura hacia atrás; el nombre solo admite [A-Za-z0-9_].
    int open = -1;
    for (int i = end - 2; i >= 0; --i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char(':')) {
            open = i;
            break;
        }
        if (!(c.isLetterOrNumber() || c == QLatin1Char('_')))
            return;  // carácter inválido en el nombre: no es un shortcode
    }
    if (open < 0)
        return;
    const QString name = text.mid(open + 1, (end - 1) - (open + 1));
    const QString symbol = mdshortcode::expand(name);
    if (symbol.isEmpty())
        return;
    // Sustituye `:nombre:` (ambos dos puntos incluidos) por el símbolo.
    QTextCursor replace(m_stack->editor()->document());
    replace.setPosition(blockStart + open);
    replace.setPosition(blockStart + end, QTextCursor::KeepAnchor);
    replace.insertText(symbol);
}

QString MainWindow::footnoteRefIdAt(const QPoint &viewportPos) const
{
    const QTextEdit *ed = m_stack->editor();
    const int pos = ed->cursorForPosition(viewportPos).position();
    const QTextBlock block = ed->document()->findBlock(pos);
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        const int end = f.position() + f.length();
        if (f.position() <= pos && pos <= end
            && f.charFormat().boolProperty(mdfootnote::IsFootnoteRefProperty)
            && mdhit::covers(ed, f.position(), end, viewportPos))
            return f.charFormat().property(mdfootnote::FootnoteIdProperty).toString();
    }
    return QString();
}

bool MainWindow::jumpToFootnoteAt(const QPoint &viewportPos)
{
    const QString id = footnoteRefIdAt(viewportPos);
    if (id.isEmpty())
        return false;
    const int blockNo = mdfootnote::definitionBlockNumber(m_stack->editor()->document(), id);
    if (blockNo < 0) {
        showStatusMessage(tr("La nota [^%1] no tiene definición").arg(id));
        return false;
    }
    rememberPlace(currentPlace());
    const QTextBlock block = m_stack->editor()->document()->findBlockByNumber(blockNo);
    QTextCursor dest(block);
    dest.movePosition(QTextCursor::EndOfBlock);
    m_stack->editor()->setTextCursor(dest);
    m_stack->editor()->ensureCursorVisible();
    m_stack->editor()->setFocus();
    return true;
}
