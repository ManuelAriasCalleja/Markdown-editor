#include <QtTest>

#include <QAbstractButton>
#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QFileDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QTextStream>
#include <QThread>
#include <QTimer>

#include "diskwatcher.h"
#include "documentio.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "legacyencodingdialog.h"
#include "mainwindow.h"
#include "recoverymanager.h"
#include "savepath.h"
#include "singleinstance.h"
#include "editorstack.h"
#include "splitviewcontroller.h"
#include "tableedit.h"

// Pruebas de caracterización de las operaciones de archivo de MainWindow
// (guardar, abrir, cuerpo actual). Fijan el comportamiento observable —contenido
// escrito a disco, estado «modificado», contenido cargado, fuente de
// `currentBody`— ANTES de extraer la lógica a FileController, para demostrar que
// la refactorización no cambia la conducta. Evitan los diálogos modales (no
// modifican antes de abrir, no llaman a maybeSave con cambios). Es friend de
// MainWindow para invocar las operaciones privadas y leer los colaboradores.
class TestFileController : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();

    void writeToFileRoundTrips();
    void openFileLoadsContent();
    void currentBodyComesFromDocument();
    void currentBodyComesFromSourcePanel();
    void saveToExistingFileUpdatesDisk();
    void loadRecoveredDraftMarksModified();
    void savingAsksBeforeOverwritingAnotherProgram();
    void recreatedFileIsWatchedAgain();
    void cancelledTemplateKeepsTheView();
    void missingExtensionAsksBeforeReplacing();
    void utf16IsConvertedAsking();
    void warningsAddUp();
    void legacySourceDeclaresUtf8();
    void recoveredDraftIsBackedUpAtOnce();
    void draftKeepsTheFrontMatter_data();
    void draftKeepsTheFrontMatter();
    void draftWithoutTheFrontMatter();
    void draftOlderThanItsFileOpensApart();
    void failedAutosaveWarnsOnceAndRetries();
    void openingWithTheFocusOnTheSourceFillsIt();
    void saveAsAddsTheMissingExtension_data();
    void saveAsAddsTheMissingExtension();
    void saveAsRefusesAFileOpenInAnotherTab();
    void saveAsRefusesAFileOpenInAnotherWindow();
    void cursorStartsAtTheTop();
    void changeWhileLoadingIsNoticed();
    void unreadableFileIsNotAChange();
    void lastAnswerToADiskChangeWins_data();
    void lastAnswerToADiskChangeWins();
    void keepingMineStaysModifiedAfterUndo();
    void convertedFileReloadsWithoutAsking();
    void reloadKeepsBothViewsInPlace();

private:
    static void removeDrafts()
    {
        for (const auto &draft : RecoveryManager::leftoverDrafts())
            RecoveryManager::removeDraft(draft);
    }
    // No espera a los cinco segundos del ciclo.
    static void autosaveNow(EditorStack *stack)
    {
        const auto timers = stack->file()->findChildren<QTimer *>(Qt::FindDirectChildrenOnly);
        QCOMPARE(timers.size(), 1);
        QSignalSpy spy(timers.first(), &QTimer::timeout);
        timers.first()->start(1);
        QVERIFY(spy.wait(5000));  // en una máquina ocupada no llega en 1 ms
        timers.first()->start(5000);
    }
    // Pulsa el botón de rótulo `text` en el próximo aviso; en *shown deja su texto.
    static void press(const QString &text, QString *shown = nullptr, int waitMs = 0)
    {
        auto *timer = new QTimer(qApp);
        connect(timer, &QTimer::timeout, timer, [timer, text, shown, waitMs] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!box)
                return;
            timer->stop();
            timer->deleteLater();
            if (shown)
                *shown = box->text();
            QTimer::singleShot(waitMs, box, [box, text] {
                const auto buttons = box->buttons();
                for (QAbstractButton *button : buttons)
                    if (button->text() == text)
                        return button->click();
                box->reject();
            });
        });
        timer->start(10);
    }
    // Acepta el diálogo «Guardar como» con ese nombre y, si se da, ese filtro.
    static void chooseName(const QString &path, const QString &filterStart = QString())
    {
        auto *timer = new QTimer(qApp);
        connect(timer, &QTimer::timeout, timer, [timer, path, filterStart] {
            auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
            if (!dialog)
                return;
            timer->stop();
            timer->deleteLater();
            const QStringList filters = dialog->nameFilters();
            for (const QString &filter : filters)
                if (!filterStart.isEmpty() && filter.startsWith(filterStart))
                    dialog->selectNameFilter(filter);
            dialog->setOption(QFileDialog::DontConfirmOverwrite);
            dialog->findChild<QLineEdit *>()->setText(path);
            QMetaObject::invokeMethod(dialog, "accept");
        });
        timer->start(10);
    }
    static bool writeFile(const QString &path, const QByteArray &bytes)
    {
        QFile f(path);
        return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
    }
    // Pulsa `button` en el próximo aviso que se abra; *seen dice si se abrió.
    static void answer(QMessageBox::StandardButton button, bool *seen = nullptr)
    {
        auto *timer = new QTimer(qApp);
        connect(timer, &QTimer::timeout, timer, [timer, button, seen] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!box)
                return;
            timer->deleteLater();
            if (seen)
                *seen = true;
            box->button(button)->click();
        });
        timer->start(10);
    }
    static QString readFile(const QString &path);
};

void TestFileController::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QStandardPaths::setTestModeEnabled(true);  // los borradores, fuera de los del usuario
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);  // en el de Windows no se puede escribir
    removeDrafts();
}

void TestFileController::cleanup()
{
    QSettings().clear();
    removeDrafts();
}

QString TestFileController::readFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    QTextStream in(&f);
    in.setEncoding(QStringConverter::Utf8);
    return in.readAll();
}

void TestFileController::writeToFileRoundTrips()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("out.md"));

    MainWindow w;
    w.m_stack->editor()->setMarkdown(QStringLiteral("# Título\n\nUn párrafo.\n"));
    QVERIFY(w.m_stack->file()->writeToFile(path));

    // El archivo contiene la serialización canónica del documento, y acaba en un solo salto.
    QCOMPARE(readFile(path),
             mdtable::documentMarkdown(w.m_stack->editor()->document()).trimmed()
                 + QLatin1Char('\n'));
    // Tras guardar, el documento ya no está modificado respecto a lo escrito.
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QCOMPARE(w.m_stack->documentIo()->currentFile(), path);
}

void TestFileController::openFileLoadsContent()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("in.md"));
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&f);
        out.setEncoding(QStringConverter::Utf8);
        out << QStringLiteral("# Encabezado\n\nCuerpo del documento.\n");
    }

    MainWindow w;  // documento nuevo: no modificado, openFile no pregunta
    w.m_stack->file()->openFile(path);
    QCOMPARE(w.m_stack->documentIo()->currentFile(), path);
    const QString md = mdtable::documentMarkdown(w.m_stack->editor()->document());
    QVERIFY(md.contains(QStringLiteral("Encabezado")));
    QVERIFY(md.contains(QStringLiteral("Cuerpo del documento")));
}

void TestFileController::currentBodyComesFromDocument()
{
    MainWindow w;
    w.m_stack->editor()->setMarkdown(QStringLiteral("texto plano\n"));
    // Sin panel de fuente sucio: el cuerpo se serializa del documento WYSIWYG.
    QCOMPARE(w.m_stack->file()->currentBody(), mdtable::documentMarkdown(w.m_stack->editor()->document()));
}

void TestFileController::currentBodyComesFromSourcePanel()
{
    MainWindow w;
    w.m_stack->split()->toggleSplitView(true);
    w.m_stack->split()->sourceEditor()->setPlainText(QStringLiteral("# Desde el fuente\n"));
    // Con el fuente sucio, currentBody toma su texto literal.
    QVERIFY(w.m_stack->split()->isSourceDirty());
    QCOMPARE(w.m_stack->file()->currentBody(), QStringLiteral("# Desde el fuente\n"));
}

void TestFileController::saveToExistingFileUpdatesDisk()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("doc.md"));

    MainWindow w;
    w.m_stack->editor()->setMarkdown(QStringLiteral("versión 1\n"));
    QVERIFY(w.m_stack->file()->writeToFile(path));

    // Edita y guarda con save() (usa el archivo actual, sin diálogo).
    w.m_stack->editor()->setMarkdown(QStringLiteral("versión 2 corregida\n"));
    QVERIFY(w.m_stack->file()->save());
    QVERIFY(readFile(path).contains(QStringLiteral("versión 2 corregida")));
    QVERIFY(!w.m_stack->documentIo()->isModified());
}

// loadRecoveredDraft (lo usa el arranque para repartir varios borradores entre
// pestañas) carga el cuerpo recuperado y lo deja marcado como modificado, para
// que un cierre posterior no lo pierda sin avisar.
void TestFileController::loadRecoveredDraftMarksModified()
{
    MainWindow w;
    QVERIFY(w.m_stack->file()->loadRecoveredDraft(
        QString(), QStringLiteral("# Recuperado\n\nTexto rescatado.\n")));
    QVERIFY(w.m_stack->editor()->toPlainText().contains(QStringLiteral("Recuperado")));
    QVERIFY(w.m_stack->editor()->toPlainText().contains(QStringLiteral("Texto rescatado")));
    QVERIFY(w.m_stack->documentIo()->isModified());  // difiere del disco: no se pierde
}

void TestFileController::savingAsksBeforeOverwritingAnotherProgram()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    QVERIFY(writeFile(path, "uno\n"));
    MainWindow w;
    QVERIFY(w.m_stack->file()->openFile(path));
    w.m_stack->editor()->moveCursor(QTextCursor::End);
    w.m_stack->editor()->insertPlainText(QStringLiteral(" mío"));
    QVERIFY(writeFile(path, "de otro programa\n"));  // y sin dar tiempo a que llegue el aviso

    bool asked = false;
    answer(QMessageBox::Cancel, &asked);
    QVERIFY(!w.m_stack->file()->save());
    QVERIFY(asked);
    QCOMPARE(readFile(path), QStringLiteral("de otro programa\n"));

    answer(QMessageBox::Save);
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(readFile(path).trimmed(), QStringLiteral("uno mío"));
    // Con lo propio en disco ya no hay nada que preguntar.
    w.m_stack->editor()->insertPlainText(QStringLiteral(" más"));
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(readFile(path).trimmed(), QStringLiteral("uno mío más"));
}

void TestFileController::recreatedFileIsWatchedAgain()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    QVERIFY(writeFile(path, "uno\n"));
    MainWindow w;
    QVERIFY(w.m_stack->file()->openFile(path));
    QSignalSpy vanished(w.m_stack->diskWatcher(), &DiskWatcher::vanished);
    QVERIFY(QFile::remove(path));
    QTRY_COMPARE_WITH_TIMEOUT(vanished.count(), 1, 5000);
    QVERIFY(writeFile(path, "dos\n"));
    QTRY_COMPARE_WITH_TIMEOUT(w.m_stack->editor()->toPlainText(), QStringLiteral("dos"), 5000);
    // Y desde ahí, como cualquier otro.
    QVERIFY(writeFile(path, "tres\n"));
    QTRY_COMPARE_WITH_TIMEOUT(w.m_stack->editor()->toPlainText(), QStringLiteral("tres"), 5000);
    QCOMPARE(vanished.count(), 1);
}

void TestFileController::cancelledTemplateKeepsTheView()
{
    MainWindow w;
    w.m_stack->split()->toggleSourceMode(true);
    w.m_stack->split()->sourceEditor()->insertPlainText(QStringLiteral("a medias"));
    answer(QMessageBox::Cancel);
    w.m_stack->file()->newFromTemplate(QStringLiteral("# Plantilla\n"));
    QVERIFY(w.m_stack->split()->sourceMode());
    QCOMPARE(w.m_stack->split()->sourceEditor()->toPlainText(), QStringLiteral("a medias"));
}

void TestFileController::missingExtensionAsksBeforeReplacing()
{
    QTemporaryDir dir;
    const QString md = QStringLiteral("md");
    const QString bare = dir.filePath(QStringLiteral("notas"));
    QCOMPARE(mdsavepath::withExtension(nullptr, bare, md), bare + QStringLiteral(".md"));
    QCOMPARE(mdsavepath::withExtension(nullptr, bare + QStringLiteral(".txt"), md),
             bare + QStringLiteral(".txt"));
    // El diálogo del sistema preguntó por «notas», que no existe; «notas.md» sí.
    QVERIFY(writeFile(bare + QStringLiteral(".md"), "importante\n"));
    bool asked = false;
    answer(QMessageBox::No, &asked);
    const QString refused = mdsavepath::withExtension(nullptr, bare, md);
    QVERIFY(asked);
    QVERIFY(refused.isEmpty());
    // Un punto en el nombre no es una extensión.
    const QString dotted = dir.filePath(QStringLiteral("Informe v1.5"));
    QCOMPARE(mdsavepath::withExtension(nullptr, dotted, md), dotted + QStringLiteral(".md"));
    QCOMPARE(mdsavepath::withExtension(nullptr, dotted, QStringLiteral("pdf")),
             dotted + QStringLiteral(".pdf"));
    QCOMPARE(mdsavepath::withExtension(nullptr, dotted + QStringLiteral(".PDF"),
                                       QStringLiteral("pdf")), dotted + QStringLiteral(".PDF"));
    answer(QMessageBox::Yes);
    QCOMPARE(mdsavepath::withExtension(nullptr, bare, md), bare + QStringLiteral(".md"));
}

// Acepta el diálogo de conversión con la codificación que propone.
static void acceptConversion(bool *seen)
{
    auto *timer = new QTimer(qApp);
    QObject::connect(timer, &QTimer::timeout, timer, [timer, seen] {
        auto *dialog = qobject_cast<LegacyEncodingDialog *>(QApplication::activeModalWidget());
        if (!dialog)
            return;
        timer->deleteLater();
        *seen = !dialog->findChild<QPlainTextEdit *>()->toPlainText().isEmpty();
        dialog->accept();
    });
    timer->start(10);
}

void TestFileController::utf16IsConvertedAsking()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    QVERIFY(writeFile(path, QByteArray("\xFF\xFE#\0 \0a\0\r\0\n\0\r\0\n\0b\0", 18)));
    MainWindow w;
    bool seen = false;
    acceptConversion(&seen);
    QVERIFY(w.m_stack->file()->openFile(path));
    QVERIFY(seen);
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("a\nb"));
    QVERIFY(w.m_stack->documentIo()->isModified());
    QVERIFY(w.m_stack->file()->save());
    QFile saved(path);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    QCOMPARE(saved.readAll(), QByteArray("# a\r\n\r\nb\r\n"));
}

void TestFileController::warningsAddUp()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    QVERIFY(writeFile(path, "---\r\ntitle: x\r\n---\r\nuno\r\n\r\ndos\ntres\n"));
    MainWindow w;
    QSignalSpy spy(w.m_stack->file(), &FileController::statusMessage);
    QVERIFY(w.m_stack->file()->openFile(path));
    QCOMPARE(spy.size(), 1);
    const QString message = spy.first().first().toString();
    QVERIFY2(message.startsWith(path), qPrintable(message));
    QVERIFY(message.contains(QStringLiteral("front matter conservado")));
    QVERIFY(message.contains(QStringLiteral("mezcla finales de línea")));
}

void TestFileController::legacySourceDeclaresUtf8()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.tex"));
    QVERIFY(writeFile(path, "\\usepackage[latin1]{inputenc}\ncanci\xF3n\n"));
    MainWindow w;
    bool seen = false;
    acceptConversion(&seen);
    QVERIFY(w.m_stack->file()->openFile(path));
    QVERIFY(seen);
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(readFile(path), QStringLiteral("\\usepackage[utf8]{inputenc}\ncanción\n"));
}

// Hasta que se tecleaba algo no había copia: otro cierre inesperado lo perdía todo.
void TestFileController::recoveredDraftIsBackedUpAtOnce()
{
    RecoveryManager crashed;
    QVERIFY(crashed.saveDraft(QString(), QStringLiteral("trabajo")));
    MainWindow w;
    press(QStringLiteral("Recuperar"));
    w.startSession(QString());
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("trabajo"));
    QVERIFY(!crashed.hasDraft());  // el viejo ya no está
    const auto drafts = RecoveryManager::leftoverDrafts();
    QCOMPARE(drafts.size(), 1);
    QCOMPARE(drafts.first().body.trimmed(), QStringLiteral("trabajo"));
}

void TestFileController::draftKeepsTheFrontMatter_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<bool>("vanishes");
    QTest::newRow("sin título") << QString() << false;
    QTest::newRow("con archivo") << QStringLiteral("d.md") << false;
    QTest::newRow("archivo borrado") << QStringLiteral("d.md") << true;
}

void TestFileController::draftKeepsTheFrontMatter()
{
    QFETCH(QString, name);
    QFETCH(bool, vanishes);
    const QString content = QStringLiteral("---\ntitle: T\nlang: es\n---\n\ncuerpo\n");
    QTemporaryDir dir;
    const QString path = name.isEmpty() ? QString() : dir.filePath(name);
    RecoveryManager::Draft draft;
    {
        MainWindow w;
        w.m_stack->file()->startAutosave();
        if (name.isEmpty()) {
            w.m_stack->file()->newFromTemplate(content);
        } else {
            QVERIFY(writeFile(path, content.toUtf8()));
            QVERIFY(w.m_stack->file()->openFile(path));
        }
        w.m_stack->editor()->moveCursor(QTextCursor::Start);
        w.m_stack->editor()->insertPlainText(QStringLiteral("Mi "));
        autosaveNow(w.m_stack);
        const auto drafts = RecoveryManager::leftoverDrafts();
        QCOMPARE(drafts.size(), 1);
        draft = drafts.first();
    }
    QCOMPARE(draft.originalPath, path);
    if (vanishes)
        QVERIFY(QFile::remove(path));
    MainWindow w;
    QVERIFY(w.m_stack->file()->loadRecoveredDraft(draft.originalPath, draft.body));
    QVERIFY(w.m_stack->documentIo()->isModified());
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("Mi cuerpo"));
    const QString saved = dir.filePath(QStringLiteral("salida.md"));
    QVERIFY(w.m_stack->file()->writeToFile(saved));
    QCOMPARE(readFile(saved), QString(content).replace(QStringLiteral("cuerpo"),
                                                       QStringLiteral("Mi cuerpo")));
}

// Unos metadatos que se han quitado no vuelven al recuperar. Uno de una versión anterior no los
// guardaba: se quedan los del archivo.
void TestFileController::draftWithoutTheFrontMatter()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("m.md"));
    QVERIFY(writeFile(path, "---\nt: 1\n---\n\nhola\n"));
    RecoveryManager crashed;
    QVERIFY(crashed.saveDraft(path, QStringLiteral("adios\n")));
    for (const bool old : {false, true}) {
        RecoveryManager::Draft draft = RecoveryManager::leftoverDrafts().first();
        QCOMPARE(draft.originalPath, path);
        if (old) {
            QVERIFY(writeFile(draft.metaFile, path.toUtf8()));
            draft = RecoveryManager::leftoverDrafts().first();
            QCOMPARE(draft.originalPath, path);
        }
        QCOMPARE(draft.whole, !old);
        MainWindow w;
        QVERIFY(w.m_stack->file()->loadRecoveredDraft(draft.originalPath, draft.body, false, false,
                                                      draft.whole));
        QCOMPARE(w.m_stack->documentIo()->frontMatter().isEmpty(), !old);
        QVERIFY(w.m_stack->documentIo()->isModified());
        w.m_stack->recovery()->clearDraft();
    }
    crashed.clearDraft();
}

// Encima del archivo, guardar borraba lo escrito después sin decir nada.
void TestFileController::draftOlderThanItsFileOpensApart()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("o.md"));
    QVERIFY(writeFile(path, "nuevo\n"));
    const auto age = [](const QString &file, int seconds) {
        QFile f(file);
        return f.open(QIODevice::ReadWrite)
               && f.setFileTime(QDateTime::currentDateTime().addSecs(-seconds),
                                QFileDevice::FileModificationTime);
    };
    RecoveryManager crashed;
    QVERIFY(crashed.saveDraft(path, QStringLiteral("viejo")));
    QVERIFY(age(path, 60));
    QVERIFY(!RecoveryManager::leftoverDrafts().first().outdated);
    QVERIFY(age(RecoveryManager::leftoverDrafts().first().bodyFile, 120));
    QVERIFY(RecoveryManager::leftoverDrafts().first().outdated);

    MainWindow w;
    QString shown;
    press(QStringLiteral("Recuperar"), &shown);
    w.startSession(QString());
    QVERIFY2(shown.contains(QStringLiteral("se ha guardado después")), qPrintable(shown));
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("viejo"));
    QVERIFY(w.m_stack->documentIo()->currentFile().isEmpty());
    QVERIFY(w.m_stack->documentIo()->isModified());
    QCOMPARE(readFile(path), QStringLiteral("nuevo\n"));
}

void TestFileController::failedAutosaveWarnsOnceAndRetries()
{
    // Un archivo donde iría la carpeta: como si no se pudiera escribir en ella.
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir(folder).removeRecursively();
    QVERIFY(QDir().mkpath(QFileInfo(folder).absolutePath()));
    QVERIFY(writeFile(folder, "x"));

    MainWindow w;
    w.m_stack->file()->startAutosave();
    QSignalSpy spy(w.m_stack->file(), &FileController::statusMessage);
    w.m_stack->editor()->insertPlainText(QStringLiteral("hola"));
    autosaveNow(w.m_stack);
    autosaveNow(w.m_stack);
    const int warnings = int(spy.count());
    QVERIFY(QFile::remove(folder));
    QCOMPARE(warnings, 1);
    autosaveNow(w.m_stack);  // sin haber tecleado nada más
    QCOMPARE(RecoveryManager::leftoverDrafts().size(), 1);
}

// El panel seguía vacío, y al teclear en él y guardar se borraba el archivo entero.
void TestFileController::openingWithTheFocusOnTheSourceFillsIt()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("b.md"));
    QVERIFY(writeFile(path, "# b\n\nimportante\n"));
    MainWindow w;
    w.show();
    w.activateWindow();
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->setFocus();
    QTRY_VERIFY(source->hasFocus());
    w.openPathInTab(path);
    QCOMPARE(w.m_tabs->count(), 1);
    QVERIFY(source->toPlainText().contains(QStringLiteral("importante")));
    source->insertPlainText(QStringLiteral("hola "));
    QVERIFY(w.m_stack->file()->save());
    QVERIFY(readFile(path).contains(QStringLiteral("importante")));
}

void TestFileController::saveAsAddsTheMissingExtension_data()
{
    QTest::addColumn<QString>("typed");
    QTest::addColumn<QString>("filter");
    QTest::addColumn<QString>("saved");
    const QString none;
    QTest::newRow("punto en el nombre") << "Informe v1.5" << none << "Informe v1.5.md";
    QTest::newRow("abreviatura") << QStringLiteral("Sr. Pérez") << none
                                 << QStringLiteral("Sr. Pérez.md");
    QTest::newRow("sin punto") << "Informe" << none << "Informe.md";
    QTest::newRow("otra del programa") << "nota.txt" << none << "nota.txt";
    QTest::newRow("todos los archivos") << "a.java" << "Todos" << "a.java";
}

void TestFileController::saveAsAddsTheMissingExtension()
{
    QFETCH(QString, typed);
    QFETCH(QString, filter);
    QFETCH(QString, saved);
    QTemporaryDir dir;
    MainWindow w;
    w.m_stack->editor()->insertPlainText(QStringLiteral("hola"));
    chooseName(dir.filePath(typed), filter);
    QVERIFY(w.m_stack->file()->saveAs());
    QCOMPARE(w.m_stack->documentIo()->currentFile(), dir.filePath(saved));
    QCOMPARE(QDir(dir.path()).entryList(QDir::Files), QStringList{saved});
}

void TestFileController::saveAsRefusesAFileOpenInAnotherTab()
{
    QTemporaryDir dir;
    const QString one = dir.filePath(QStringLiteral("uno.md"));
    const QString two = dir.filePath(QStringLiteral("dos.md"));
    QVERIFY(writeFile(one, "uno\n"));
    QVERIFY(writeFile(two, "dos\n"));
    MainWindow w;
    w.openPathInTab(one);
    w.openPathInTab(two);
    bool warned = false;
    chooseName(one);
    answer(QMessageBox::Ok, &warned);
    QVERIFY(!w.m_stack->file()->saveAs());
    QVERIFY(warned);
    QCOMPARE(readFile(one), QStringLiteral("uno\n"));
    QCOMPARE(w.m_stack->documentIo()->currentFile(), two);
    chooseName(two);  // el suyo sí
    QVERIFY(w.m_stack->file()->saveAs());
}

void TestFileController::saveAsRefusesAFileOpenInAnotherWindow()
{
    if (QSysInfo::kernelType() == QLatin1String("winnt"))
        QSKIP("el registro de instancias no se puede apartar en Windows");
    QTemporaryDir dir;
    QTemporaryDir runtime(QStringLiteral("/tmp/md-XXXXXX"));  // corta, para que quepa el socket
    const QByteArray own = qgetenv("XDG_RUNTIME_DIR");
    qputenv("XDG_RUNTIME_DIR", QFile::encodeName(runtime.path()));
    const auto restore = qScopeGuard([&] {
        own.isNull() ? qunsetenv("XDG_RUNTIME_DIR") : qputenv("XDG_RUNTIME_DIR", own);
    });
    const QString one = dir.filePath(QStringLiteral("uno.md"));
    const QString two = dir.filePath(QStringLiteral("dos.md"));
    QVERIFY(writeFile(one, "uno\n"));
    QVERIFY(writeFile(two, "dos\n"));
    // La otra ventana es otro programa: aquí, otro hilo que contesta por ella.
    QThread thread;
    auto *there = new QObject;
    there->moveToThread(&thread);
    connect(&thread, &QThread::finished, there, &QObject::deleteLater);
    thread.start();
    const auto stop = qScopeGuard([&] {
        thread.quit();
        thread.wait();
    });
    bool listening = false;
    QMetaObject::invokeMethod(there, [&] {
        auto *other = new SingleInstance(there);
        other->setOpenFilesProvider([one](const QStringList &paths) { return paths.filter(one); });
        listening = other->listen(SingleInstance::instanceName(1));
    }, Qt::BlockingQueuedConnection);
    QVERIFY(listening);

    MainWindow w;
    w.setInstanceName(QStringLiteral("esta"));
    w.openPathInTab(two);
    bool warned = false;
    chooseName(one);
    answer(QMessageBox::Ok, &warned);
    QVERIFY(!w.m_stack->file()->saveAs());
    QVERIFY(warned);
    QCOMPARE(readFile(one), QStringLiteral("uno\n"));
}

void TestFileController::cursorStartsAtTheTop()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    QVERIFY(writeFile(path, "uno\n\ndos\n\ntres\n"));
    MainWindow w;
    QVERIFY(w.m_stack->file()->openFile(path));
    QCOMPARE(w.m_stack->editor()->textCursor().position(), 0);
    w.m_stack->file()->rememberCursorPosition();
    MainWindow again;
    QVERIFY(again.m_stack->file()->openFile(path));
    QCOMPARE(again.m_stack->editor()->textCursor().position(), 0);
    again.m_stack->file()->newFromTemplate(QStringLiteral("# Plantilla\n\ntexto\n"));
    QCOMPARE(again.m_stack->editor()->textCursor().position(), 0);
}

void TestFileController::changeWhileLoadingIsNoticed()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("g.md"));
    QVERIFY(writeFile(path, "leído\n"));
    MainWindow w;
    // Otro programa escribe con el archivo ya leído y sin terminar de interpretarlo.
    connect(w.m_stack->editor()->document(), &QTextDocument::contentsChanged, &w,
            [path] { writeFile(path, "de otro\n"); }, Qt::SingleShotConnection);
    QVERIFY(w.m_stack->file()->openFile(path));
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("leído"));
    QVERIFY(w.m_stack->diskWatcher()->differsFromDisk());
    QTRY_COMPARE_WITH_TIMEOUT(w.m_stack->editor()->toPlainText(), QStringLiteral("de otro"), 5000);
}

void TestFileController::unreadableFileIsNotAChange()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("c.md"));
    QVERIFY(writeFile(path, "uno\n"));
    MainWindow w;
    QVERIFY(w.m_stack->file()->openFile(path));
    QSignalSpy changes(w.m_stack->diskWatcher(), &DiskWatcher::externalChange);
    // Una carpeta en su sitio: existe y no se puede leer, también para el administrador.
    QVERIFY(QFile::remove(path));
    QVERIFY(QDir().mkdir(path));
    w.m_stack->diskWatcher()->recheck();
    QVERIFY(!w.m_stack->diskWatcher()->differsFromDisk());
    QVERIFY(QDir().rmdir(path));
    QVERIFY(writeFile(path, "uno\n"));
    QTest::qWait(1600);  // el reintento
    QCOMPARE(changes.count(), 0);
    QVERIFY(!w.m_stack->documentIo()->isModified());
    // Y se sigue vigilando.
    QVERIFY(writeFile(path, "dos\n"));
    QTRY_COMPARE_WITH_TIMEOUT(w.m_stack->editor()->toPlainText(), QStringLiteral("dos"), 5000);
}

void TestFileController::lastAnswerToADiskChangeWins_data()
{
    QTest::addColumn<QStringList>("answers");
    QTest::addColumn<QString>("text");
    const QString reload = QStringLiteral("Recargar");
    const QString keep = QStringLiteral("Conservar los míos");
    // Al recargar se lee ya lo último: no hay nada más que preguntar.
    QTest::newRow("recargar") << QStringList{reload} << "v3";
    QTest::newRow("conservar y recargar") << QStringList{keep, reload} << "v3";
    QTest::newRow("conservar dos veces") << QStringList{keep, keep} << QStringLiteral("mío v1");
}

void TestFileController::lastAnswerToADiskChangeWins()
{
    QFETCH(QStringList, answers);
    QFETCH(QString, text);
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("c.md"));
    QVERIFY(writeFile(path, "v1\n"));
    MainWindow w;
    w.openPathInTab(path);
    w.m_stack->editor()->moveCursor(QTextCursor::Start);
    w.m_stack->editor()->insertPlainText(QStringLiteral("mío "));

    int asked = 0;
    QTimer timer;
    connect(&timer, &QTimer::timeout, &timer, [&] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box || box->property("visto").toBool())
            return;
        box->setProperty("visto", true);
        const QString wanted = answers.value(asked++);
        if (asked == 1)
            writeFile(path, "v3\n");  // cambia otra vez con el aviso abierto
        QTimer::singleShot(700, box, [box, wanted] {
            const auto buttons = box->buttons();
            for (QAbstractButton *button : buttons)
                if (button->text() == wanted)
                    return button->click();
            box->reject();
        });
    });
    timer.start(10);
    QVERIFY(writeFile(path, "v2\n"));
    QTRY_COMPARE_WITH_TIMEOUT(asked, int(answers.size()), 8000);
    QTRY_VERIFY(!QApplication::activeModalWidget());
    QTest::qWait(500);
    QCOMPARE(asked, int(answers.size()));
    QCOMPARE(w.m_stack->editor()->toPlainText(), text);
    QVERIFY(!w.m_stack->diskWatcher()->differsFromDisk());  // lo que hay ya se ha contestado
}

void TestFileController::keepingMineStaysModifiedAfterUndo()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("k.md"));
    QVERIFY(writeFile(path, "viejo\n"));
    MainWindow w;
    w.openPathInTab(path);
    w.m_stack->editor()->insertPlainText(QStringLiteral("Z"));
    QVERIFY(writeFile(path, "otro programa\n"));
    press(QStringLiteral("Conservar los míos"));
    w.m_stack->diskWatcher()->recheck();
    w.m_stack->editor()->undo();
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("viejo"));
    QVERIFY(w.m_stack->documentIo()->isModified());
    QVERIFY(w.isWindowModified());
    QVERIFY(w.m_stack->file()->save());
    QVERIFY(!w.m_stack->documentIo()->isModified());
}

void TestFileController::convertedFileReloadsWithoutAsking()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("log.txt"));
    QVERIFY(writeFile(path, "canci\xF3n\n"));
    MainWindow w;
    bool seen = false;
    acceptConversion(&seen);
    w.openPathInTab(path);
    QVERIFY(seen);
    // Cualquier diálogo dejaría la prueba parada: se cierra, y se nota.
    int dialogs = 0;
    QTimer timer;
    connect(&timer, &QTimer::timeout, &timer, [&dialogs] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            ++dialogs;
            dialog->reject();
        }
    });
    timer.start(20);
    QVERIFY(writeFile(path, "canci\xF3n\nma\xF1" "ana\n"));
    QTRY_COMPARE_WITH_TIMEOUT(w.m_stack->documentIo()->literalText(),
                              QStringLiteral("canción\nmañana\n"), 5000);
    QCOMPARE(dialogs, 0);
    QVERIFY(w.m_stack->documentIo()->isModified());  // sigue sin estar en UTF-8 en el disco
    QVERIFY(w.isWindowModified());
    // Con algo escrito sí hay qué perder.
    w.m_stack->activeEditor()->insertPlainText(QStringLiteral("x"));
    QVERIFY(writeFile(path, "canci\xF3n\n"));
    QTRY_COMPARE_WITH_TIMEOUT(dialogs, 1, 5000);
}

void TestFileController::reloadKeepsBothViewsInPlace()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("l.md"));
    QByteArray text;
    for (int i = 0; i < 400; ++i)
        text += "linea " + QByteArray::number(i) + "\n\n";
    QVERIFY(writeFile(path, text));
    MainWindow w;
    w.resize(900, 600);
    w.show();
    w.openPathInTab(path);
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *visual = w.m_stack->editor();
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    QTest::qWait(50);
    for (QTextEdit *ed : {visual, source}) {
        ed->moveCursor(QTextCursor::Start);
        for (int i = 0; i < 100; ++i)
            ed->moveCursor(QTextCursor::Down);
        ed->verticalScrollBar()->setValue(ed->verticalScrollBar()->value() + 200);
    }
    const auto place = [](const QTextEdit *ed) {
        return std::make_pair(ed->verticalScrollBar()->value(), ed->textCursor().position());
    };
    const auto visualBefore = place(visual);
    const auto sourceBefore = place(source);
    QVERIFY(visualBefore.first > 0 && sourceBefore.first > 0);
    QVERIFY(writeFile(path, text + "una más\n"));
    QTRY_VERIFY_WITH_TIMEOUT(source->toPlainText().contains(QStringLiteral("una más")), 5000);
    QTest::qWait(50);
    QCOMPARE(place(visual), visualBefore);
    QCOMPARE(place(source), sourceBefore);
}

QTEST_MAIN(TestFileController)
#include "tst_filecontroller.moc"
