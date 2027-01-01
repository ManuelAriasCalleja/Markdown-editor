#include <QtTest>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QMimeData>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>

#if __has_include(<sys/resource.h>)
#include <csignal>
#include <sys/resource.h>
#endif

#include "editorstack.h"
#include "exportcontroller.h"
#include "exporters.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

// La exportación desde la ventana real: qué se copia o exporta según lo que se ve seleccionado, y
// que ninguna exportación estropee un archivo que ya existía. Es friend de MainWindow.
class TestExportController : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup() { QSettings().clear(); }

    void htmlOfTheSelection();
    void markdownOfTheVisibleSelection();
    void htmlOfTheSourceSelection();
    void selectionPdfFromTheSourceView();
    void openDocumentIsNotTheTarget();
    void failedPdfKeepsThePreviousOne();

private:
    QTemporaryDir m_dir;
    QString write(const QString &name, const QByteArray &bytes) const;
    static QByteArray read(const QString &path);
    static void select(QTextEdit *editor, const QString &text);
};

void TestExportController::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QStandardPaths::setTestModeEnabled(true);
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QVERIFY(m_dir.isValid());
}

QString TestExportController::write(const QString &name, const QByteArray &bytes) const
{
    const QString path = m_dir.filePath(name);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size())
        return {};
    return path;
}

QByteArray TestExportController::read(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<ilegible>");
}

void TestExportController::select(QTextEdit *editor, const QString &text)
{
    editor->moveCursor(QTextCursor::Start);
    QVERIFY(editor->find(text));
}

namespace {

// Contesta a los diálogos mientras exista: al de guardar, con `file`.
struct DialogAnswers {
    explicit DialogAnswers(const QString &file)
    {
        QObject::connect(&timer, &QTimer::timeout, &timer, [this, file] {
            QWidget *modal = QApplication::activeModalWidget();
            if (auto *save = qobject_cast<QFileDialog *>(modal)) {
                auto *name = save->findChild<QLineEdit *>(QStringLiteral("fileNameEdit"));
                proposed = name->text();
                name->setText(file);
                static_cast<QDialog *>(save)->done(QDialog::Accepted);
            } else if (auto *box = qobject_cast<QMessageBox *>(modal)) {
                warnings << box->text();
                box->done(QMessageBox::Yes);
            } else if (auto *dialog = qobject_cast<QInputDialog *>(modal)) {
                dialog->accept();
            }
        });
        timer.start(20);
    }
    QTimer timer;
    QString proposed;
    QStringList warnings;
};

}  // namespace

void TestExportController::htmlOfTheSelection()
{
    MainWindow w;
    w.openPathInTab(write(QStringLiteral("a.md"), "uno\n\ndos\n\ntres\n"));
    ExportController *exporter = w.m_stack->exporter();
    exporter->copyHtmlToClipboard();
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("uno\ndos\ntres"));

    select(w.m_stack->activeEditor(), QStringLiteral("dos"));
    exporter->copyHtmlToClipboard();
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("dos"));
    const QString html = QApplication::clipboard()->mimeData()->html();
    QVERIFY(html.contains(QStringLiteral("dos")));
    QVERIFY(!html.contains(QStringLiteral("uno")) && !html.contains(QStringLiteral("tres")));

    w.openPathInTab(write(QStringLiteral("lista.md"), "1. uno\n2. dos\n"));
    select(w.m_stack->activeEditor(), QStringLiteral("dos"));
    w.m_stack->exporter()->copyHtmlToClipboard();
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("dos"));
    QVERIFY(!QApplication::clipboard()->mimeData()->html().contains(QStringLiteral("<li")));
}

void TestExportController::markdownOfTheVisibleSelection()
{
    MainWindow w;
    w.openPathInTab(write(QStringLiteral("b.md"), "uno\n\n**dos**\n\ntres\n"));
    ExportController *exporter = w.m_stack->exporter();
    select(w.m_stack->activeEditor(), QStringLiteral("uno"));  // se queda en el editor oculto
    w.m_sourceModeAction->trigger();
    QVERIFY(w.m_stack->split()->sourceMode());

    exporter->copyMarkdownToClipboard();
    QCOMPARE(QApplication::clipboard()->text(), w.m_stack->activeEditor()->toPlainText());
    select(w.m_stack->activeEditor(), QStringLiteral("*dos*"));
    exporter->copyMarkdownToClipboard();
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("*dos*"));

    w.m_sourceModeAction->trigger();
    select(w.m_stack->activeEditor(), QStringLiteral("dos"));
    exporter->copyMarkdownToClipboard();
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("**dos**"));
}

void TestExportController::htmlOfTheSourceSelection()
{
    MainWindow w;
    w.openPathInTab(write(QStringLiteral("c.md"), "uno\n\n**dos** $x^2$\n\n```cpp\nint a;\n```\n"));
    w.m_sourceModeAction->trigger();
    QTextEdit *source = w.m_stack->activeEditor();
    QTextCursor cursor = source->textCursor();
    cursor.setPosition(5);  // desde «**dos**» hasta el final
    cursor.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
    source->setTextCursor(cursor);
    w.m_stack->exporter()->copyHtmlToClipboard();
    const QString html = QApplication::clipboard()->mimeData()->html();
    QVERIFY(!html.contains(QStringLiteral("uno")) && !html.contains(QStringLiteral("**")));
    QVERIFY(html.contains(QStringLiteral("vertical-align:super")));
    QVERIFY(html.contains(QStringLiteral("color:#0000ff")));  // el código, con sus colores
}

void TestExportController::selectionPdfFromTheSourceView()
{
    MainWindow w;
    w.openPathInTab(write(QStringLiteral("d.md"), "uno\n\ndos\n"));
    w.m_sourceModeAction->trigger();
    select(w.m_stack->activeEditor(), QStringLiteral("dos"));
    const DialogAnswers answers(m_dir.filePath(QStringLiteral("sel.pdf")));
    QVERIFY(w.m_stack->exporter()->exportSelectionPdf());  // decía que no había selección
    QVERIFY(mdexport::isCompletePdf(m_dir.filePath(QStringLiteral("sel.pdf"))));
}

void TestExportController::openDocumentIsNotTheTarget()
{
    const QByteArray original = "\\documentclass{article}\n";
    const QString path = write(QStringLiteral("doc.tex"), original);
    MainWindow w;
    w.openPathInTab(path);
    const DialogAnswers answers(path);  // el usuario insiste en el mismo nombre
    QVERIFY(!w.m_stack->exporter()->exportLatex());
    QCOMPARE(answers.proposed, QStringLiteral("doc-export.tex"));
    QVERIFY(!answers.warnings.isEmpty());
    QCOMPARE(read(path), original);
}

void TestExportController::failedPdfKeepsThePreviousOne()
{
#if __has_include(<sys/resource.h>)
    const QString target = write(QStringLiteral("e.pdf"), "el de antes");
    MainWindow w;
    w.openPathInTab(write(QStringLiteral("e.md"), "uno\n"));
    const DialogAnswers answers(target);

    rlimit before;
    QCOMPARE(getrlimit(RLIMIT_FSIZE, &before), 0);
    rlimit small = before;
    small.rlim_cur = 2048;  // ningún archivo puede pasar de aquí
    const auto handler = signal(SIGXFSZ, SIG_IGN);
    QCOMPARE(setrlimit(RLIMIT_FSIZE, &small), 0);
    const bool written = w.m_stack->exporter()->exportPdf();
    setrlimit(RLIMIT_FSIZE, &before);
    signal(SIGXFSZ, handler);

    QVERIFY(!written);
    QVERIFY(!answers.warnings.isEmpty());
    QCOMPARE(read(target), QByteArray("el de antes"));
    QVERIFY(w.m_stack->exporter()->exportPdf());
    QVERIFY(mdexport::isCompletePdf(target));
#else
    QSKIP("Aquí no se puede limitar el tamaño de los archivos");
#endif
}

QTEST_MAIN(TestExportController)
#include "tst_exportcontroller.moc"
