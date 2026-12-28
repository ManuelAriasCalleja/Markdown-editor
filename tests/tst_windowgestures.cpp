#include <QtTest>

#include <QAbstractButton>
#include <QActionGroup>
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QMessageBox>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextLayout>
#include <QTimer>

#include "appsettings.h"
#include "codeblockoverlay.h"
#include "diagramcontroller.h"
#include "diagramdoc.h"
#include "diskwatcher.h"
#include "editorstack.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "outlinepanel.h"
#include "splitviewcontroller.h"
#include "symbolpicker.h"
#include "tableedit.h"
#include "themecontroller.h"

// Gestos que cruzan varias piezas de la ventana: deshacer, mover secciones, el mapa de
// caracteres con varias pestañas, los diálogos que se cancelan. Friend de MainWindow.
class TestWindowGestures : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test")); }
    void cleanup() { QSettings().clear(); }

    void undoAfterOpeningKeepsTheDocument();
    void themeChangeIsNotAnUndoStep();
    void movedSectionCanBeUndone();
    void cleanedMarkdownCanBeUndone();
    void symbolsGoToTheVisibleTab();
    void symbolsGoToTheSourcePanel();
    void cancelledLanguageChangeKeepsTheMark();
    void diskChangeWaitsForTheDialog();
    void codeOverlayHidesWhenTheTextChanges();
    void missingToolNoticeStaysOutOfTheCode();
    void equalDiagramsAllGetTheImage();
    void undoWithDiagrams();

private:
    // Pulsa `button` en el próximo aviso que se abra.
    static void answer(QMessageBox::StandardButton button)
    {
        auto *timer = new QTimer(qApp);
        connect(timer, &QTimer::timeout, timer, [timer, button] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!box)
                return;
            timer->deleteLater();
            box->button(button)->click();
        });
        timer->start(10);
    }
    // Un «plantuml» de mentira en `dir`, delante en el PATH, que devuelve siempre la misma imagen.
    static bool installFakeTool(const QTemporaryDir &dir)
    {
        QImage image(20, 10, QImage::Format_RGB32);
        image.fill(Qt::red);
        QFile tool(dir.filePath(QStringLiteral("plantuml")));
        return image.save(dir.filePath(QStringLiteral("out.png")), "PNG")
            && tool.open(QIODevice::WriteOnly)
            && tool.write("#!/bin/sh\ncat > /dev/null\ncat '" + dir.path().toUtf8() + "/out.png'\n") > 0
            && tool.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)
            && qputenv("PATH", dir.path().toLocal8Bit() + ':' + qgetenv("PATH"));
    }
    static int previewImages(const QTextDocument *doc)
    {
        int count = 0;
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
            count += b.blockFormat().boolProperty(mddiagram::PreviewBlockProperty)
                     && !b.blockFormat().boolProperty(mddiagram::PreviewPlaceholderProperty);
        return count;
    }
    static QString body(MainWindow &w)
    {
        return mdtable::documentMarkdown(w.m_stack->editor()->document()).trimmed();
    }
    static bool open(MainWindow &w, const QString &path, const QByteArray &bytes)
    {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size()
            && (file.close(), w.m_stack->file()->openFile(path));
    }
};

void TestWindowGestures::undoAfterOpeningKeepsTheDocument()
{
    QTemporaryDir dir;
    MainWindow w;
    const QByteArray text = "# Título\n\nUn [enlace](http://a.b) y $x^2$.\n\n|a|b|\n|-|-|\n|1|2|\n";
    QVERIFY(open(w, dir.filePath(QStringLiteral("a.md")), text));
    const QString before = body(w);
    QVERIFY(!w.m_stack->editor()->document()->isUndoAvailable());
    w.m_stack->editor()->undo();
    QCOMPARE(body(w), before);

    // Y tampoco al volver de la vista de código.
    w.m_stack->split()->toggleSourceMode(true);
    w.m_stack->split()->sourceEditor()->insertPlainText(QStringLiteral("hola\n\n"));
    w.m_stack->split()->toggleSourceMode(false);
    const QString edited = body(w);
    w.m_stack->editor()->undo();
    QCOMPARE(body(w), edited);
}

void TestWindowGestures::themeChangeIsNotAnUndoStep()
{
    QTemporaryDir dir;
    MainWindow w;
    QVERIFY(open(w, dir.filePath(QStringLiteral("a.md")), "[enlace](http://a.b)\n"));
    QTextEdit *editor = w.m_stack->editor();
    QTextDocument *doc = editor->document();
    editor->moveCursor(QTextCursor::End);
    editor->insertPlainText(QStringLiteral("!"));
    const QString typed = body(w);
    const int steps = doc->availableUndoSteps();
    w.m_theme->applyTheme(mdtheme::ThemeId::Monokai);
    QCOMPARE(doc->availableUndoSteps(), steps);
    QCOMPARE(body(w), typed);

    const auto formats = doc->firstBlock().layout()->formats();
    QVERIFY(!formats.isEmpty());
    QCOMPARE(formats.first().format.foreground().color(),
             mdtheme::specFor(mdtheme::ThemeId::Monokai).link);

    editor->undo();
    QCOMPARE(body(w), QStringLiteral("[enlace](http://a.b)"));
}

void TestWindowGestures::movedSectionCanBeUndone()
{
    QTemporaryDir dir;
    MainWindow w;
    // Los encabezados de dentro de una lista y de una cita también salen en el índice.
    QVERIFY(open(w, dir.filePath(QStringLiteral("a.md")),
                 "# A\n\n- # en lista\n- dos\n\n> # en cita\n\n```\n# código\n```\n\n"
                 "# B\n\nb con $x$ y **negrita**\n\n|a|b|\n|:-:|-|\n|1|2|\n\n# C\n\nc\n"));
    const QString before = body(w);
    QCOMPARE(before.count(QStringLiteral("# ")), 6);

    emit w.m_outline->sectionMoveRequested(3, 4, true);  // «B», tras «C»
    QCoreApplication::processEvents();
    const QString moved = body(w);
    QVERIFY(moved != before);
    QVERIFY(moved.indexOf(QStringLiteral("# C")) < moved.indexOf(QStringLiteral("# B")));
    QVERIFY(moved.indexOf(QStringLiteral("# B")) < moved.indexOf(QStringLiteral("b con $x$")));
    QVERIFY(moved.startsWith(before.left(before.indexOf(QStringLiteral("# B")))));
    QVERIFY(w.isWindowModified());

    w.m_stack->editor()->undo();
    QCOMPARE(body(w), before);
    w.m_stack->editor()->redo();
    QCOMPARE(body(w), moved);

    // Lo de dentro de una lista no es una sección: no se mueve.
    emit w.m_outline->sectionMoveRequested(1, 3, true);
    QCoreApplication::processEvents();
    QCOMPARE(body(w), moved);
}

void TestWindowGestures::cleanedMarkdownCanBeUndone()
{
    QTemporaryDir dir;
    MainWindow w;
    QVERIFY(open(w, dir.filePath(QStringLiteral("a.md")), "- uno\n\nhola\n\n* dos\n\n1. tres\n"));
    const QString before = body(w);
    w.m_stack->cleanMarkdown();
    const QString cleaned = body(w);
    if (cleaned == before)
        QSKIP("nada que limpiar en este texto");
    w.m_stack->editor()->undo();
    QCOMPARE(body(w), before);
}

void TestWindowGestures::symbolsGoToTheVisibleTab()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->insertPlainText(QStringLiteral("uno"));
    w.showSymbolPicker();
    w.newTab();
    w.m_stack->editor()->insertPlainText(QStringLiteral("dos"));
    w.showSymbolPicker();
    QCOMPARE(w.findChildren<SymbolPicker *>().size(), 1);
    emit w.findChild<SymbolPicker *>()->symbolChosen(QStringLiteral("∑"));
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("dos∑"));
    QCOMPARE(w.stackAt(0)->editor()->toPlainText(), QStringLiteral("uno"));
}

void TestWindowGestures::symbolsGoToTheSourcePanel()
{
    // Cada ventana, activa de verdad antes de seguir, como con el ratón: en Windows la activación
    // llega después, y hasta entonces Qt no atiende a un cambio de foco.
    MainWindow w;
    w.show();
    QTRY_COMPARE(QApplication::activeWindow(), &w);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    w.m_stack->split()->toggleSourceMode(true);
    w.showSymbolPicker();
    auto *picker = w.findChild<SymbolPicker *>();
    QTRY_COMPARE(QApplication::activeWindow(), picker);
    emit picker->symbolChosen(QStringLiteral("π"));
    QCOMPARE(source->toPlainText(), QStringLiteral("π"));

    w.activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), &w);
    w.m_stack->split()->toggleSourceMode(false);
    w.m_stack->split()->toggleSplitView(true);
    source->moveCursor(QTextCursor::End);
    source->setFocus();
    QTRY_VERIFY(source->hasFocus());
    picker->activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), picker);
    QTRY_VERIFY(!source->hasFocus());
    emit picker->symbolChosen(QStringLiteral("∞"));
    QVERIFY(source->toPlainText().contains(QStringLiteral("∞")));
}

void TestWindowGestures::cancelledLanguageChangeKeepsTheMark()
{
    AppSettings::setLanguage(QStringLiteral("es"));
    MainWindow w;
    w.show();
    w.m_stack->editor()->insertPlainText(QStringLiteral("sin guardar"));
    QAction *german = nullptr;
    for (QAction *a : w.m_languageGroup->actions())
        if (a->data().toString() == QLatin1String("de"))
            german = a;
    QVERIFY(german);
    answer(QMessageBox::Cancel);
    german->trigger();
    QCOMPARE(AppSettings::language(), QStringLiteral("es"));
    QCOMPARE(w.m_languageGroup->checkedAction()->data().toString(), QStringLiteral("es"));
    w.m_stack->editor()->clear();
}

void TestWindowGestures::diskChangeWaitsForTheDialog()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    MainWindow w;
    QVERIFY(open(w, path, "uno\n"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("dos\n");
    file.close();

    QDialog dialog(&w);
    dialog.setModal(true);
    dialog.show();
    QCOMPARE(QApplication::activeModalWidget(), &dialog);
    w.m_stack->diskWatcher()->recheck();
    QCOMPARE(body(w), QStringLiteral("uno"));
    dialog.close();
    QTRY_COMPARE_WITH_TIMEOUT(body(w), QStringLiteral("dos"), 5000);
}

void TestWindowGestures::codeOverlayHidesWhenTheTextChanges()
{
    QTemporaryDir dir;
    MainWindow w;
    w.show();
    QVERIFY(open(w, dir.filePath(QStringLiteral("a.md")), "uno\n\n```cpp\nint a;\n```\n"));
    QTextEdit *editor = w.m_stack->editor();
    const QTextBlock code = editor->document()->lastBlock();
    w.m_stack->updateCodeBlockOverlay(editor->cursorRect(QTextCursor(code)).center());
    auto *overlay = editor->findChild<CodeBlockOverlay *>();
    QVERIFY(overlay && !overlay->isHidden());
    editor->moveCursor(QTextCursor::Start);
    editor->insertPlainText(QStringLiteral("x\n"));
    QVERIFY(overlay->isHidden());
}

void TestWindowGestures::missingToolNoticeStaysOutOfTheCode()
{
    const QByteArray path = qgetenv("PATH");
    QTemporaryDir empty;
    qputenv("PATH", empty.path().toLocal8Bit());
    QTextEdit editor;
    editor.setMarkdown(QStringLiteral("```plantuml\nA -> B\nB -> C\n```\n\ntexto\n\n"
                                      "```mermaid\ngraph TD\nA --> B\n```\n\nfin\n"));
    const QString before = mdtable::documentMarkdown(editor.document());
    DiagramController diagrams(&editor);
    diagrams.refresh();
    qputenv("PATH", path);

    int notices = 0;
    for (QTextBlock b = editor.document()->begin(); b.isValid(); b = b.next()) {
        if (!b.blockFormat().boolProperty(mddiagram::PreviewBlockProperty))
            continue;
        ++notices;
        QVERIFY(b.previous().blockFormat().hasProperty(QTextFormat::BlockCodeFence));
        QVERIFY(!b.next().blockFormat().hasProperty(QTextFormat::BlockCodeFence));
    }
    QCOMPARE(notices, 2);
    QCOMPARE(mdtable::documentMarkdown(editor.document()), before);
}

void TestWindowGestures::equalDiagramsAllGetTheImage()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    const QByteArray path = qgetenv("PATH");
    QTemporaryDir dir;
    QVERIFY(installFakeTool(dir));

    QTextEdit editor;
    const QString fence = QStringLiteral("```plantuml\nA -> B\n```\n\ntexto\n\n");
    editor.setMarkdown(fence + fence + fence);
    DiagramController diagrams(&editor);
    diagrams.refresh();
    QTRY_COMPARE_WITH_TIMEOUT(previewImages(editor.document()), 3, 10000);
    qputenv("PATH", path);
}

void TestWindowGestures::undoWithDiagrams()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    const QByteArray path = qgetenv("PATH");
    QTemporaryDir dir;
    QVERIFY(installFakeTool(dir));

    QTextEdit editor;
    QTextDocument *doc = editor.document();
    editor.setMarkdown(QStringLiteral("hola\n\n```plantuml\nA -> B\n```\n\nfin\n"));
    doc->clearUndoRedoStacks();
    DiagramController diagrams(&editor);
    connect(doc, &QTextDocument::contentsChanged, &diagrams, &DiagramController::scheduleRefresh);
    const QString first = mdtable::documentMarkdown(doc);
    diagrams.refresh();
    QTRY_COMPARE_WITH_TIMEOUT(previewImages(doc), 1, 10000);
    QVERIFY(!doc->isUndoAvailable());  // la imagen no es algo que haya hecho el usuario

    editor.insertPlainText(QStringLiteral("X"));
    const QString second = mdtable::documentMarkdown(doc);
    // Cambiar el diagrama quita su imagen y pone otra.
    QTextCursor(doc->findBlockByNumber(1)).insertText(QStringLiteral("C -> D\n"));
    const QString third = mdtable::documentMarkdown(doc);
    QTest::qWait(900);  // el refresco, que espera a que se deje de escribir
    QTRY_COMPARE_WITH_TIMEOUT(previewImages(doc), 1, 10000);

    // Cada Ctrl+Z deshace lo que se escribió, con tiempo de sobra para que se refresque.
    editor.undo();
    QTest::qWait(900);
    QCOMPARE(mdtable::documentMarkdown(doc), second);
    QCOMPARE(previewImages(doc), 1);
    editor.undo();
    QTest::qWait(900);
    QCOMPARE(mdtable::documentMarkdown(doc), first);
    editor.redo();
    editor.redo();
    QCOMPARE(mdtable::documentMarkdown(doc), third);
    QCOMPARE(previewImages(doc), 1);
    qputenv("PATH", path);
}

QTEST_MAIN(TestWindowGestures)
#include "tst_windowgestures.moc"
