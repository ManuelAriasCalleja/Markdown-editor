/// \file
/// \brief Implementación de FileController: nuevo/abrir/guardar, maybeSave y autoguardado.

#include "filecontroller.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>

#include <algorithm>

#include "appsettings.h"
#include "diskfile.h"
#include "documentio.h"
#include "fileerrors.h"
#include "focuseditor.h"
#include "legacyencodingdialog.h"
#include "legacytext.h"
#include "recoverymanager.h"
#include "savepath.h"
#include "splitviewcontroller.h"
#include "tableedit.h"

// Los textos visibles conservan el contexto de traducción "MainWindow": se usan
// con QCoreApplication::translate("MainWindow", ...) en vez de tr() para no
// re-hogar en los 8 .ts las cadenas ya traducidas al moverlas desde MainWindow
// (lupdate las atribuye a "MainWindow" al ver el literal). Ver CLAUDE.md.

FileController::FileController(QTextEdit *editor, DocumentIo *documentIo,
                               SplitViewController *split, RecoveryManager *recovery,
                               QWidget *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_documentIo(documentIo)
    , m_split(split)
    , m_recovery(recovery)
    , m_parent(parent)
{
    m_autosaveTimer = new QTimer(this);
    m_autosaveTimer->setInterval(5000);
    connect(m_autosaveTimer, &QTimer::timeout, this, &FileController::autosaveDraft);
}

void FileController::startAutosave()
{
    // Lo abierto al arrancar no cuenta como cambio pendiente.
    m_autosaveDirty = m_documentIo->isModified() || m_split->isSourceDirty();
    m_autosaveTimer->start();
}

QString FileController::currentBody() const
{
    if (m_documentIo->isLiteral())
        return m_documentIo->literalText();
    return m_split->isSourceDirty() ? m_split->sourceText()
                                    : mdtable::documentMarkdown(m_editor->document());
}

void FileController::newFromTemplate(const QString &body)
{
    if (!maybeSave())  // antes de tocar la vista: si se cancela, no cambia nada
        return;
    m_split->toggleSourceMode(false);  // la plantilla se edita en WYSIWYG
    rememberCursorPosition();  // guarda dónde estaba el documento que se reemplaza
    m_documentIo->loadFromString(body);
}

bool FileController::openFile(const QString &path)
{
    // maybeSave PRIMERO: si el usuario cancela, no cambiamos nada (antes ya se había
    // salido del modo fuente, expulsando al usuario de su vista aunque cancelara).
    if (!maybeSave())
        return false;
    m_split->toggleSourceMode(false);  // el archivo cargado se muestra en WYSIWYG

    rememberCursorPosition();  // guarda dónde estaba el documento que se reemplaza

    bool failed = false;
    if (!loadFromDisk(path, QCoreApplication::translate("MainWindow", "No se pudo abrir"),
                      QCoreApplication::translate("MainWindow", "No se pudo abrir «%1».")
                          .arg(QDir::toNativeSeparators(path)),
                      &failed)) {
        if (failed)
            emit loadFailed(path);  // si venía de recientes y ya no es accesible
        return false;
    }
    // El front matter se conserva pero no se muestra: avisamos para que no
    // parezca que se ha perdido. Los avisos se suman: uno no puede tapar a otro.
    QString message = path;
    if (m_documentIo->hasFrontMatter())
        message = QCoreApplication::translate("MainWindow",
                                              "%1 — front matter conservado").arg(message);
    if (m_documentIo->isModified())
        message = QCoreApplication::translate("MainWindow",
                               "%1 — convertido a UTF-8: guárdalo para conservar el cambio")
                               .arg(message);
    if (m_documentIo->hadMixedEol())
        message = QCoreApplication::translate("MainWindow",
                               "%1 — mezcla finales de línea: se unificarán al guardar")
                               .arg(message);
    emit statusMessage(message, 0);

    restoreCursorPosition();  // reabre el documento donde se dejó
    return true;
}

bool FileController::loadFromDisk(const QString &path, const QString &title,
                                  const QString &what, bool *failed)
{
    QString error;
    // Al recargar un archivo que se convirtió y no se ha guardado vale la respuesta de entonces.
    const QString known =
        path == m_documentIo->currentFile() ? m_documentIo->legacyEncoding() : QString();
    if (m_documentIo->load(path, &error))
        return true;

    if (QByteArray bytes; m_documentIo->decodeFailed() && mdfile::read(path, &bytes, &error)) {
        QString language = AppSettings::language();
        if (language.isEmpty())
            language = QLocale::system().name();
        const QString declared =
            mdlegacy::declaredCharset(bytes, mdformat::forPath(path).charset);
        const QList<mdlegacy::Encoding> encodings =
            mdlegacy::candidates(bytes, language, declared);
        const bool stillValid = std::any_of(
            encodings.cbegin(), encodings.cend(),
            [&known](const mdlegacy::Encoding &e) { return e.name == known; });
        if (stillValid && m_documentIo->load(path, &error, known)) {
            emit windowModifiedChanged(m_documentIo->isModified());
            return true;
        }
        if (!encodings.isEmpty()) {
            LegacyEncodingDialog dialog(path, bytes, encodings, m_parent);
            if (dialog.exec() != QDialog::Accepted)
                return false;
            if (m_documentIo->load(path, &error, dialog.encoding())) {
                emit windowModifiedChanged(m_documentIo->isModified());
                return true;
            }
        }
    }
    if (failed)
        *failed = true;
    mdfileerr::showError(m_parent, title, what, path, error,
                         m_documentIo->decodeFailed() ? mdfileerr::Op::Decode
                                                      : mdfileerr::Op::Read);
    return false;
}

void FileController::openContainingFolder()
{
    const QString file = m_documentIo->currentFile();
    if (file.isEmpty()) {
        QMessageBox::information(
            m_parent,
            QCoreApplication::translate("MainWindow", "Abrir carpeta contenedora"),
            QCoreApplication::translate("MainWindow",
                "Guarda el documento primero para abrir su carpeta."));
        return;
    }
    QDesktopServices::openUrl(
        QUrl::fromLocalFile(QFileInfo(file).absolutePath()));
}

bool FileController::save()
{
    const QString currentFile = m_documentIo->currentFile();
    if (currentFile.isEmpty())
        return saveAs();
    // El aviso de que el archivo ha cambiado puede no haber llegado (o no haberse atendido) y
    // aquí se perdería lo que haya escrito el otro programa.
    if (m_diskChanged && m_diskChanged()) {
        const auto answer = QMessageBox::warning(
            m_parent, QCoreApplication::translate("MainWindow", "Archivo modificado"),
            QCoreApplication::translate("MainWindow",
                "Otro programa ha cambiado «%1» desde que lo abriste. Si guardas, se perderá "
                "lo que haya escrito.\n¿Quieres guardar de todos modos?")
                .arg(QFileInfo(currentFile).fileName()),
            QMessageBox::Save | QMessageBox::Cancel, QMessageBox::Cancel);
        if (answer != QMessageBox::Save)
            return false;
    }
    return writeToFile(currentFile);
}

bool FileController::saveAs()
{
    const QString currentFile = m_documentIo->currentFile();
    const mdformat::Format &current = m_documentIo->format();
    const auto filterFor = [](const mdformat::Format &f) {
        return QCoreApplication::translate("MainWindow", f.filterLabel).arg(mdformat::patterns(f));
    };
    QStringList filters;
    if (!current.extensions.isEmpty())
        filters << filterFor(current);
    // Un texto (no una página web ni un JSON, que no son prosa) se puede convertir en Markdown
    // con solo cambiarle la extensión. Al
    // revés no se ofrece: quien quiere el texto SIN las marcas tiene Exportar.
    const mdformat::Format &markdown = mdformat::byId(mdformat::Id::Markdown);
    if (current.literal && current.syntax == mdformat::Syntax::None)
        filters << filterFor(markdown);
    // Un archivo de otra extensión (.java) no se vería con ninguno de los filtros.
    const QString everything =
        QCoreApplication::translate("MainWindow", "Todos los archivos (*)");
    if (current.extensions.isEmpty())
        filters.prepend(everything);
    else
        filters << everything;

    QString chosenFilter;
    QString path = QFileDialog::getSaveFileName(
        m_parent,
        QCoreApplication::translate("MainWindow", "Guardar como"),
        currentFile.isEmpty() ? QDir::homePath() : currentFile,
        filters.join(QStringLiteral(";;")), &chosenFilter);

    if (path.isEmpty())
        return false;
    // Con «Todos los archivos» o en un texto literal, lo que va detrás del punto es lo que se
    // ha pedido. Un Markdown con otra extensión se abriría como código.
    const bool asMarkdown = chosenFilter == filterFor(markdown);
    if (asMarkdown || QFileInfo(path).suffix().isEmpty()) {
        const bool toMarkdown = current.literal && asMarkdown;
        const QStringList &extensions = (toMarkdown ? markdown : current).extensions;
        path = mdsavepath::withExtension(m_parent, path,
                                         extensions.isEmpty() ? QFileInfo(currentFile).suffix()
                                                              : extensions.constFirst());
        if (path.isEmpty())
            return false;
    }
    if (m_openElsewhere && m_openElsewhere(path)) {
        // Quedarían dos pestañas del mismo archivo, cada una pisando lo que guarda la otra.
        QMessageBox::warning(
            m_parent, QCoreApplication::translate("MainWindow", "No se pudo guardar"),
            QCoreApplication::translate("MainWindow",
                "«%1» está abierto en otra pestaña, en esta ventana o en otra. Ciérrala antes de "
                "reemplazarlo, o guarda este documento con otro nombre.")
                .arg(QFileInfo(path).fileName()));
        return false;
    }

    return writeToFile(path);
}

bool FileController::writeToFile(const QString &path)
{
    m_split->commitSourceToDocument();  // si estamos en fuente, aplica los cambios primero
    QString error;
    if (!m_documentIo->write(path, &error)) {
        // El documento sigue abierto y con sus cambios: decirlo evita que el usuario
        // crea que los ha perdido y cierre sin guardarlos en otro sitio.
        mdfileerr::showError(m_parent,
                             QCoreApplication::translate("MainWindow", "No se pudo guardar"),
                             QCoreApplication::translate("MainWindow",
                                 "No se pudo guardar «%1». Tus cambios siguen en el "
                                 "editor: no cierres el documento hasta guardarlo.")
                                 .arg(QDir::toNativeSeparators(path)),
                             path, error, mdfileerr::Op::Write);
        return false;
    }
    // Guardado en disco: el borrador de recuperación ya no hace falta.
    m_recovery->clearDraft();
    m_autosaveDirty = false;
    // Guardado con la extensión de otro formato (nota.txt → nota.md): se vuelve a
    // abrir como lo que ahora es, igual que se vería al abrirlo la próxima vez.
    if (mdformat::forPath(path).id != m_documentIo->format().id)
        loadFromDisk(path, QCoreApplication::translate("MainWindow", "No se pudo abrir"),
                     QCoreApplication::translate("MainWindow", "No se pudo abrir «%1».")
                         .arg(QDir::toNativeSeparators(path)));
    emit statusMessage(QCoreApplication::translate("MainWindow", "Guardado: %1").arg(path), 4000);
    return true;
}

bool FileController::maybeSave()
{
    m_split->commitSourceToDocument();  // que isModified vea también los cambios del fuente
    if (!m_documentIo->isModified())
        return true;

    const QMessageBox::StandardButton ret = QMessageBox::warning(
        m_parent, QCoreApplication::translate("MainWindow", "md-editor"),
        QCoreApplication::translate("MainWindow",
            "El documento tiene cambios sin guardar.\n¿Quieres guardarlos?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

    switch (ret) {
    case QMessageBox::Save:
        return save();
    case QMessageBox::Cancel:
        return false;
    default:
        return true;  // Discard
    }
}

bool FileController::maybeHandOver()
{
    if (!maybeSave())
        return false;
    m_discarded.reset();
    if (m_documentIo->isModified())
        m_discarded = draftText();
    return true;
}

bool FileController::handedOverAsIs() const
{
    return m_discarded && *m_discarded == draftText();
}

QString FileController::draftText() const
{
    if (m_documentIo->isLiteral())
        return currentBody();
    return m_split->isSourceDirty() ? m_split->sourceWithFrontMatter()
                                    : m_documentIo->withFrontMatter(currentBody());
}

bool FileController::autosaveDraft()
{
    if (!m_autosaveDirty)
        return true;  // nada cambió desde el último volcado: no reescribir

    // Hay cambios sin guardar si el documento difiere de lo último guardado, o si
    // se está editando en modo fuente (cuyos cambios aún no se han volcado).
    const bool modified = m_documentIo->isModified() || m_split->isSourceDirty();
    if (!modified) {
        m_recovery->clearDraft();  // el documento coincide con el disco
    } else if (!m_recovery->saveDraft(m_documentIo->currentFile(), draftText(),
                                      m_documentIo->isLiteral())) {
        // Sigue pendiente: se vuelve a intentar en el próximo ciclo.
        if (!m_autosaveFailed)
            emit statusMessage(QCoreApplication::translate("MainWindow",
                                   "No se puede escribir la copia de recuperación: guarda el "
                                   "documento para no arriesgar los cambios."), 0);
        m_autosaveFailed = true;
        return false;
    }
    m_autosaveDirty = false;
    m_autosaveFailed = false;
    return true;
}

void FileController::rememberCursorPosition()
{
    const QString file = m_documentIo->currentFile();
    if (!file.isEmpty())
        AppSettings::setCursorPosition(file, m_split->primaryEditor()->textCursor().position());
}

void FileController::restoreCursorPosition()
{
    const QString file = m_documentIo->currentFile();
    if (file.isEmpty())
        return;
    const int pos = AppSettings::cursorPosition(file);
    if (pos <= 0)
        return;  // se queda al principio, donde lo deja la carga
    QTextEdit *editor = m_split->primaryEditor();
    QTextCursor cursor = editor->textCursor();
    // characterCount() incluye el carácter final de bloque; el último índice
    // válido es uno menos. Acotamos por si el archivo encogió desde la última vez.
    cursor.setPosition(qMin(pos, editor->document()->characterCount() - 1));
    editor->setTextCursor(cursor);
    editor->ensureCursorVisible();
}

void FileController::restoreBody(const QString &body, bool whole)
{
    if (m_documentIo->isLiteral()) {
        m_split->sourceEditor()->setPlainText(body);
        return;
    }
    QString text = body;
    // Un borrador de una versión anterior no los trae: se quedan los del archivo. En uno de ahora,
    // si no están es que se han quitado.
    if (const QString frontMatter = DocumentIo::takeFrontMatter(text); whole || !frontMatter.isEmpty())
        m_documentIo->setFrontMatter(frontMatter);
    if (m_renderBody)
        m_renderBody(text);
    m_editor->moveCursor(QTextCursor::Start);
    m_split->refreshSourceFromDocument();
}

void FileController::loadUntitledBody(mdformat::Id format, const QString &body)
{
    m_split->toggleSourceMode(false);
    if (!mdformat::byId(format).literal) {
        m_documentIo->loadFromString(body);
        return;
    }
    // Conserva el formato aunque falte el archivo: un .txt renderizado como Markdown
    // perdería saltos de línea y espacios.
    m_documentIo->reset(format);
    restoreBody(body);
}

bool FileController::recoverDraft()
{
    if (!m_recovery->hasDraft())
        return false;
    return loadRecoveredDraft(m_recovery->draftOriginalPath(), m_recovery->draftBody(),
                              m_recovery->draftIsUntitledText(), false, m_recovery->draftIsWhole());
}

bool FileController::loadRecoveredDraft(const QString &original, const QString &body,
                                        bool untitledText, bool apart, bool whole)
{
    if (!apart && !original.isEmpty() && QFileInfo::exists(original)) {
        // Abre el documento guardado (fija ruta, baseUrl y la línea base) y le
        // superpone el cuerpo del borrador: así queda asociado a su archivo pero
        // marcado como modificado (el borrador difiere de lo guardado).
        if (openFile(original))
            restoreBody(body, whole);
        else
            loadUntitledBody(mdformat::forPath(original).id, body);
    } else {
        // Sin archivo asociado (o ya no existe): se recupera como sin título.
        loadUntitledBody(untitledText ? mdformat::Id::PlainText
                                      : mdformat::forPath(original).id, body);
    }

    emit windowModifiedChanged(m_documentIo->isModified());
    emit statusMessage(QCoreApplication::translate("MainWindow",
                           "Documento recuperado de la sesión anterior"), 5000);
    // Ya, y no en el próximo ciclo: quien llama va a borrar el borrador de antes.
    m_autosaveDirty = true;
    return autosaveDraft();
}
