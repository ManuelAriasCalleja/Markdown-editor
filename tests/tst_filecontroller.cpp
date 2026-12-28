#include <QtTest>

#include <QAbstractButton>
#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QMessageBox>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QTextStream>
#include <QTimer>

#include "diskwatcher.h"
#include "documentio.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "savepath.h"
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

private:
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
}

void TestFileController::cleanup()
{
    QSettings().clear();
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

    // El archivo contiene la serialización canónica del documento.
    QCOMPARE(readFile(path), mdtable::documentMarkdown(w.m_stack->editor()->document()));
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
    answer(QMessageBox::Yes);
    QCOMPARE(mdsavepath::withExtension(nullptr, bare, md), bare + QStringLiteral(".md"));
}

QTEST_MAIN(TestFileController)
#include "tst_filecontroller.moc"
