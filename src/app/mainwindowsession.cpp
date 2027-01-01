/// \file
/// \brief Arranque de sesión, reapertura tras cambio de idioma y vigilancia del archivo en disco.

// Sesión y recarga de disco de MainWindow: arranque de sesión (archivo de línea de
// comandos › recuperar borrador › reabrir las pestañas anteriores), reapertura tras
// cambio de idioma, y la vigilancia del archivo en disco (recarga silenciosa o
// pregunta si hay cambios locales). Son métodos de MainWindow, separados de
// mainwindow.cpp para aligerarlo. La gestión de pestañas en sí (addTab/closeTab/
// setActiveStack) vive en mainwindow.cpp, el shell.

#include "mainwindow.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QTextCursor>
#include <QTextEdit>
#include <QTimer>

#include "appsettings.h"
#include "doctemplates.h"
#include "diskfile.h"
#include "diskwatcher.h"
#include "documentio.h"
#include "editorstack.h"
#include "filecontroller.h"
#include "fileerrors.h"
#include "focuseditor.h"
#include "recentfilesmanager.h"
#include "spellcontroller.h"
#include "singleinstance.h"
#include "recoverymanager.h"
#include "splitviewcontroller.h"

// Cuenta unos archivos entre los abiertos mientras se abren. Con uno grande la ventana no atiende a nada
// más, y otra podría abrirlo también.
class MainWindow::Opening
{
public:
    Opening(MainWindow *window, const QStringList &paths)
        : m_window(window), m_before(window->m_opening)
    {
        window->m_opening += paths;
        emit window->openFilesChanged();
    }
    ~Opening()
    {
        m_window->m_opening = m_before;
        emit m_window->openFilesChanged();
    }
    Q_DISABLE_COPY_MOVE(Opening)

private:
    MainWindow *m_window;
    QStringList m_before;
};

void MainWindow::startAutosave()
{
    m_autosaving = true;
    for (int i = 0; i < m_tabs->count(); ++i)
        if (EditorStack *s = stackAt(i))
            s->file()->startAutosave();
}

void MainWindow::relaunchSession(const QString &reopenPath, const QStringList &openFiles,
                                 bool keepSession)
{
    normalizeOutlineWidth();
    // El estado lo decidió la ventana anterior: sin recuperación de borrador. Se
    // reabren todas las pestañas que estaban abiertas, que no siempre son las de la sesión
    // guardada: esa puede ser de otra ventana.
    m_keepSessionIfEmpty = keepSession;
    const Opening opening(this, openFiles);
    for (const QString &path : openFiles)
        if (QFileInfo::exists(path))
            openPathInTab(path);
    if (hasOpenFile(reopenPath))
        openPathInTab(reopenPath);  // la que se estaba viendo, no la última abierta
    startAutosave();
}

void MainWindow::openPathInTab(const QString &path)
{
    // Si ya está abierto, salta a esa pestaña.
    if (const int open = indexOfFile(path); open >= 0) {
        m_tabs->setCurrentIndex(open);
        return;
    }
    // Reusa la pestaña actual si es un documento nuevo vacío y sin cambios; si no,
    // abre en una pestaña nueva.
    const bool reuse = m_stack->documentIo()->currentFile().isEmpty()
                       && !m_stack->hasChanges();
    const Opening opening(this, {path});
    QWidget *const previous = m_tabs->currentWidget();
    EditorStack *target = reuse ? m_stack : addTab();
    m_tabs->setCurrentWidget(target);
    if (!target->file()->openFile(path) && !reuse) {
        // La carga falló en una pestaña recién creada: no dejar una pestaña vacía
        // huérfana (activa y sin documento). Se vuelve a la que se estaba viendo.
        m_tabs->setCurrentWidget(previous);
        m_tabs->removeTab(m_tabs->indexOf(target));
        target->deleteLater();
    }
}

void MainWindow::openExternalPaths(const QStringList &paths)
{
    const Opening opening(this, paths);
    for (const QString &path : paths)
        openPathInTab(path);
    setWindowState(windowState() & ~Qt::WindowMinimized);
    show();
    raise();
    activateWindow();
}

bool MainWindow::isOpenElsewhere(const QString &path, const EditorStack *self) const
{
    for (int i = 0; i < m_tabs->count(); ++i)
        if (const EditorStack *s = stackAt(i);
            s && s != self && mdfile::sameFile(s->documentIo()->currentFile(), path))
            return true;
    return !m_instanceName.isEmpty() && SingleInstance::isOpenInAnother(path, m_instanceName);
}

int MainWindow::indexOfFile(const QString &path) const
{
    for (int i = 0; i < m_tabs->count(); ++i)
        if (const EditorStack *s = stackAt(i);
            s && mdfile::sameFile(s->documentIo()->currentFile(), path))
            return i;
    return -1;
}

bool MainWindow::hasOpenFile(const QString &path) const
{
    return indexOfFile(path) >= 0;
}

QStringList MainWindow::openFiles() const
{
    QStringList files = m_opening;
    for (int i = 0; i < m_tabs->count(); ++i)
        if (const EditorStack *s = stackAt(i); s && !s->documentIo()->currentFile().isEmpty())
            files << s->documentIo()->currentFile();
    return files;
}

void MainWindow::closeTabForPath(const QString &path)
{
    const int index = indexOfFile(path);
    if (index < 0)
        return;
    closeTabImpl(index, false);
    // closeTab deja un documento nuevo si era la última pestaña. Una ventana
    // que solo tiene eso (y sin tocar) ya no pinta nada: se cierra. Si el
    // cierre de la pestaña se canceló (cambios nuevos), el documento sigue
    // abierto y la ventana también.
    if (m_tabs->count() != 1 || hasOpenFile(path))
        return;
    const EditorStack *rest = stackAt(0);
    if (!rest || !rest->documentIo()->currentFile().isEmpty() || rest->hasChanges())
        return;
    // Durante un arrastre, destruir la ventana tumbaría el QDrag que
    // la espera en exec(): se cierra cuando éste termine.
    m_keepSessionIfEmpty = true;
    if (m_draggingTab)
        m_closeWhenDragEnds = true;
    else
        QTimer::singleShot(0, this, &QWidget::close);
}

void MainWindow::setCursorPosition(int position)
{
    if (position < 0)
        return;  // desconocida (venía del modo fuente): se queda donde la carga la deje
    QTextEdit *ed = m_stack->split()->primaryEditor();
    QTextCursor c = ed->textCursor();
    c.setPosition(qBound(0, position, qMax(0, ed->document()->characterCount() - 1)));
    ed->setTextCursor(c);
    // Diferido: justo tras cargar, la maqueta aún no está asentada y el desplazamiento
    // a la línea quedaría corto.
    QTimer::singleShot(0, ed, [ed] {
        ed->ensureCursorVisible();
        ed->setFocus();
    });
}

void MainWindow::startSession(const QString &cmdLineFile)
{
    // Si el esquema arranca visible, normaliza ya su ancho (con el layout
    // asentado). Si arranca oculto, lo hará el primer F9 (visibilityChanged).
    normalizeOutlineWidth();

    // Si hay OTRA instancia viva (llegamos aquí sin archivo porque no contestó a tiempo,
    // o con --new-window sin ruta), sus borradores de autoguardado y su sesión no son
    // «de una sesión anterior»: ofrecerlos y BORRARLOS se llevaría por delante el
    // trabajo sin guardar de esa ventana, y reabrir sus pestañas duplicaría los
    // documentos. Esta ventana empieza en blanco. Cuentan las anteriores a esta: de dos
    // arrancadas a la vez, la primera se encarga de la sesión.
    const bool othersAlive =
        !m_instanceName.isEmpty() && SingleInstance::earlierInstancesAlive(m_instanceName);
    m_keepSessionIfEmpty = othersAlive;

    // Prioridad: archivo de la línea de comandos > recuperar borradores > reabrir
    // la sesión. Sin returns prematuros: todas las ramas confluyen en el arranque
    // del autoguardado al final.
    if (!cmdLineFile.isEmpty()) {
        const Opening opening(this, {cmdLineFile});
        m_stack->file()->openFile(cmdLineFile);
    } else if (const QList<RecoveryManager::Draft> drafts =
                   othersAlive ? QList<RecoveryManager::Draft>() : RecoveryManager::leftoverDrafts();
               !drafts.isEmpty()) {
        // Quedaron borradores de un cierre anómalo (uno por pestaña con cambios sin
        // guardar): ofrecer recuperarlos TODOS, no solo el último.
        QStringList names;
        for (const RecoveryManager::Draft &d : drafts) {
            const QString name = d.originalPath.isEmpty() ? tr("(sin título)")
                                                          : QFileInfo(d.originalPath).fileName();
            names << (d.outdated ? tr("%1 (el archivo se ha guardado después: lo recuperado se "
                                      "abrirá aparte, sin título)").arg(name)
                                 : name);
        }
        QMessageBox box(this);
        box.setIcon(QMessageBox::Question);
        box.setWindowTitle(tr("Recuperar documentos"));
        box.setText(tr("Se encontraron documentos con cambios sin guardar de una "
                       "sesión anterior:\n%1\n\n¿Quieres recuperarlos?")
                        .arg(names.join(QLatin1Char('\n'))));
        QPushButton *recoverBtn = box.addButton(tr("Recuperar"), QMessageBox::AcceptRole);
        box.addButton(tr("Descartar"), QMessageBox::DestructiveRole);
        box.exec();
        const bool recover = box.clickedButton() == recoverBtn;
        QList<bool> done(drafts.size(), true);
        if (recover) {
            QStringList paths;
            for (const RecoveryManager::Draft &d : drafts)
                paths << d.originalPath;
            const Opening opening(this, paths);
            // El primero reusa la pestaña inicial; los demás, una pestaña nueva.
            for (int i = 0; i < drafts.size(); ++i) {
                EditorStack *s = (i == 0) ? m_stack : addTab();
                done[i] = s->file()->loadRecoveredDraft(
                    drafts[i].originalPath, drafts[i].body, drafts[i].untitledText,
                    drafts[i].outdated, drafts[i].whole);
                s->spell()->applyLanguage();  // sin título no hay documentLoaded que lo haga
            }
        }
        // Descartados, o recuperados y guardados ya bajo el slot nuevo de su pestaña, los
        // borradores viejos salen del disco.
        for (int i = 0; i < drafts.size(); ++i)
            if (done.at(i))
                RecoveryManager::removeDraft(drafts.at(i));
    }

    // Reabrir la sesión de pestañas anterior (documentos guardados). openPathInTab
    // deduplica —si un documento ya está abierto (p. ej. un borrador recuperado con
    // su ruta), salta a él— y reusa la pestaña vacía inicial solo si sigue vacía;
    // así, tras recuperar, se restauran también las pestañas que estaban guardadas.
    if (cmdLineFile.isEmpty() && !othersAlive) {
        QStringList session = AppSettings::openFiles();
        if (session.isEmpty()) {
            const QString last = AppSettings::lastFile();  // compatibilidad: una sola
            if (!last.isEmpty())
                session << last;
        }
        const Opening opening(this, session);
        for (const QString &path : session)
            if (QFileInfo::exists(path))
                openPathInTab(path);
    }

    // Primer arranque sin nada que abrir (ni archivo, ni borrador, ni sesión previa):
    // muestra el documento de bienvenida en la pestaña inicial vacía, una sola vez. Se
    // carga sin marcar como modificado, para que cerrar no dé la lata.
    if (cmdLineFile.isEmpty() && !AppSettings::welcomeShown() && m_tabs->count() == 1) {
        EditorStack *s = stackAt(0);
        if (s && s->documentIo()->currentFile().isEmpty() && !s->documentIo()->isModified()) {
            s->documentIo()->loadFromString(mdtemplate::welcomeDocument(), false);
            AppSettings::setWelcomeShown(true);
        }
    }

    // Decidida la sesión inicial, ya es seguro autoguardar borradores en cada
    // pestaña (no antes: correría durante el diálogo de recuperación con el
    // documento aún vacío).
    startAutosave();
}

void MainWindow::onCurrentFileChanged(const QString &path)
{
    auto *stack = qobject_cast<EditorStack *>(sender());
    emit openFilesChanged();

    // Registra el archivo en recientes y recuerda el último real (para reabrirlo al
    // arrancar; sobrevive a un cierre inesperado). addFile/lastFile ignoran la ruta
    // vacía del documento nuevo.
    if (m_recentFiles)
        m_recentFiles->addFile(path);
    if (!path.isEmpty())
        AppSettings::setLastFile(path);

    if (stack)
        updateTabLabel(stack, false);  // lo mismo que el título, abajo

    // Título e indicador [*]: solo manda el documento activo (o una llamada directa
    // sin remitente). Acaba de cargarse/guardarse, así que está limpio.
    if (!stack || stack == m_stack) {
        setWindowModified(false);
        const QString shown = path.isEmpty() ? tr("Sin título")
                                             : QFileInfo(path).fileName();
        setWindowTitle(tr("%1[*] — md-editor").arg(shown));
    }
}

void MainWindow::onDiskExternalChange(const QByteArray &diskBytes)
{
    EditorStack *const stack = m_stack;
    DiskWatcher *const watcher = stack->diskWatcher();
    // Con un diálogo abierto (buscar un archivo, insertar una fórmula) no se cambia el
    // documento por debajo: se vuelve a mirar después.
    if (QApplication::activeModalWidget()) {
        QTimer::singleShot(500, watcher, [watcher] { watcher->recheck(); });
        return;
    }

    const QString path = stack->documentIo()->currentFile();
    const bool locallyModified =
        stack->documentIo()->hasUserChanges() || stack->split()->isSourceDirty();

    if (!locallyModified) {
        // Sin cambios locales: se recarga sin molestar.
        if (reloadFromDisk(diskBytes))
            showStatusMessage(tr("El archivo cambió en disco: recargado."), 4000);
        return;
    }

    // Hay cambios locales sin guardar: que decida el usuario.
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(tr("Archivo modificado en disco"));
    box.setText(tr("«%1» ha cambiado en disco y tienes cambios sin guardar.")
                    .arg(QFileInfo(path).fileName()));
    box.setInformativeText(
        tr("¿Recargar la versión del disco (perderás tus cambios) o conservar los tuyos?"));
    QPushButton *reloadButton = box.addButton(tr("Recargar"), QMessageBox::AcceptRole);
    QPushButton *keepButton =
        box.addButton(tr("Conservar los míos"), QMessageBox::RejectRole);
    box.setDefaultButton(keepButton);
    // Mientras el diálogo modal está abierto, suspende la comprobación (su exec
    // corre un bucle anidado y el watcher podría volver a dispararse).
    watcher->setSuspended(true);
    box.exec();

    if (box.clickedButton() == reloadButton) {
        reloadFromDisk(diskBytes);
    } else {
        // Conserva lo del usuario; recuerda el contenido del disco como referencia
        // para no volver a preguntar por este mismo cambio externo.
        watcher->setSnapshot(diskBytes);
        // Aunque deshaga hasta lo que abrió, eso ya no está en el disco.
        stack->documentIo()->markDifferentFromDisk();
        setWindowModified(true);
        updateTabLabel(stack, true);
    }
    // Lo último: si el archivo ha vuelto a cambiar entretanto, aquí mismo sale otro aviso, y su
    // respuesta tiene que valer más que esta.
    watcher->setSuspended(false);
}

bool MainWindow::reloadFromDisk(const QByteArray &seen)
{
    const QString path = m_stack->documentIo()->currentFile();
    if (path.isEmpty())
        return false;

    // Lo que se estaba viendo y dónde estaba el cursor, en los dos paneles.
    struct Place { QTextEdit *editor; int caret; int scroll; };
    QList<Place> places;
    for (QTextEdit *ed : {static_cast<QTextEdit *>(m_stack->editor()),
                          static_cast<QTextEdit *>(m_stack->split()->sourceEditor())})
        places << Place{ed, ed->textCursor().position(), ed->verticalScrollBar()->value()};

    // Puede abrir un diálogo (ver onDiskExternalChange): sin suspender, cada cambio nuevo
    // del archivo abriría otro encima.
    EditorStack *const stack = m_stack;
    stack->diskWatcher()->setSuspended(true);
    const bool loaded = stack->file()->loadFromDisk(  // emite currentFileChanged → revigila
            path, tr("No se pudo recargar"),
            tr("No se pudo recargar «%1» desde el disco.").arg(QDir::toNativeSeparators(path)));
    if (!loaded) {
        if (!seen.isNull())
            stack->diskWatcher()->setSnapshot(seen);
        stack->documentIo()->markDifferentFromDisk();
        setWindowModified(true);
        updateTabLabel(stack, true);
        stack->diskWatcher()->setSuspended(false);
        return false;
    }
    for (const Place &place : std::as_const(places)) {
        QTextCursor cursor = place.editor->textCursor();
        cursor.setPosition(qMin(place.caret, place.editor->document()->characterCount() - 1));
        place.editor->setTextCursor(cursor);
        place.editor->verticalScrollBar()->setValue(place.scroll);
    }
    stack->diskWatcher()->setSuspended(false);
    return true;
}

void MainWindow::revertToSaved()
{
    if (!m_stack)
        return;
    const QString path = m_stack->documentIo()->currentFile();
    if (path.isEmpty())
        return;  // sin archivo no hay nada a lo que revertir

    const bool dirty = m_stack->hasChanges();
    if (dirty) {
        const auto answer = QMessageBox::question(
            this, tr("Revertir a lo guardado"),
            tr("Se descartarán los cambios sin guardar de «%1» y se recargará la "
               "versión del disco. ¿Continuar?")
                .arg(QFileInfo(path).fileName()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;
    }
    if (reloadFromDisk())
        showStatusMessage(tr("Revertido a la versión guardada."), 4000);
}
