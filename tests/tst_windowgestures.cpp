#include <QtTest>

#include <QAbstractButton>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QContextMenuEvent>
#include <QDialog>
#include <QDropEvent>
#include <QFile>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QScrollBar>
#include <QSettings>
#include <QStatusBar>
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
#include "findreplacebar.h"
#include "focuseditor.h"
#include "formatcontroller.h"
#include "gotoheadingdialog.h"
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
    void tabIndentsTheListItem_data();
    void tabIndentsTheListItem();
    void tabAndBack();
    void indentSeveralItems();
    void blankLineInsideHtml_data();
    void blankLineInsideHtml();
    void returnInsideSpecialBlocks_data();
    void returnInsideSpecialBlocks();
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
    void sourceReturnInLists_data();
    void sourceReturnInLists();
    void clickBesideTheText();
    void goToHeadingInTheSource();
    void ordersGoToTheLastPanel();
    void dropsFilesAndLinks();
    void linksThatCouldRunAsk_data();
    void linksThatCouldRunAsk();
    void linksToNowhereSaySo();
    void pasteAcrossAHeading();
    void unquoteKeepsTheEmptyParagraph();
    void cutAcrossAHeading();
    void undoFromTheContextMenu();

public slots:
    void catchUrl(const QUrl &url) { m_opened << url; }

private:
    QList<QUrl> m_opened;  // lo que se habría dado al sistema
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

    // Lo mismo tecleando letra a letra, que Qt apunta de otra manera, y borrando.
    editor.setTextCursor(QTextCursor(doc->findBlockByNumber(2)));
    editor.moveCursor(QTextCursor::EndOfBlock);
    QTest::keyClicks(&editor, QStringLiteral("abc"));
    const QString typed = mdtable::documentMarkdown(doc);
    QVERIFY(typed.contains(QStringLiteral("A -> Babc")));
    QTest::qWait(900);
    QTRY_COMPARE_WITH_TIMEOUT(previewImages(doc), 1, 10000);
    for (int i = 0; i < 2; ++i)
        QTest::keyClick(&editor, Qt::Key_Backspace);
    const QString erased = mdtable::documentMarkdown(doc);
    QTest::qWait(900);
    QTRY_COMPARE_WITH_TIMEOUT(previewImages(doc), 1, 10000);
    for (const QString &expected : {typed, third}) {
        editor.undo();
        QTest::qWait(700);
        QCOMPARE(mdtable::documentMarkdown(doc), expected);
        QCOMPARE(previewImages(doc), 1);
    }
    for (const QString &expected : {typed, erased}) {
        editor.redo();
        QTest::qWait(50);
        QCOMPARE(mdtable::documentMarkdown(doc), expected);
        QCOMPARE(previewImages(doc), 1);
    }
    QVERIFY(!doc->isRedoAvailable());
    qputenv("PATH", path);
}

void TestWindowGestures::tabIndentsTheListItem_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<bool>("back");
    QTest::addColumn<QString>("saved");
    QTest::newRow("numerada") << "1. aa\n2. bb\n3. cc" << false << "1.  aa\n    1.  bb\n2.  cc";
    QTest::newRow("en una sublista") << "- s\n  - aa\n  - bb" << false << "- s\n  - aa\n    - bb";
    QTest::newRow("el primero se queda") << "- bb\n- aa" << false << "- bb\n- aa";
    // Lo que cuelga del elemento va con él.
    QTest::newRow("con un párrafo") << "- aa\n- bb\n\n  par\n- cc" << false
                                    << "- aa\n  - bb\n\n    par\n\n- cc";
    QTest::newRow("con código") << "- aa\n- bb\n\n  ```\n  x\n  ```\n- cc" << false
                                << "- aa\n  - bb\n\n    ```\n    x\n    ```\n\n- cc";
    QTest::newRow("con una sublista") << "- aa\n- bb\n  - cc\n    1. x\n  - dd\n- ee" << false
                                      << "- aa\n  - bb\n    - cc\n      1.  x\n    - dd\n- ee";
    QTest::newRow("se une a la que ya hay") << "1. aa\n   1. x\n   2. y\n2. bb\n3. cc" << false
                                            << "1.  aa\n    1.  x\n    2.  y\n    3.  bb\n2.  cc";
    QTest::newRow("Mayús+Tab, con lo que cuelga") << "- s\n  - bb\n    - cc\n\n    par\n- z" << true
                                                  << "- s\n- bb\n  - cc\n\n  par\n\n- z";
    QTest::newRow("Mayús+Tab en una numerada") << "1. aa\n   1. bb\n2. cc" << true
                                               << "1.  aa\n2.  bb\n3.  cc";
    QTest::newRow("Mayús+Tab") << "- s\n  - aa\n  - bb" << true << "- s\n  - aa\n- bb";
}

// Tab ponía un tabulador delante del texto, y al guardar el elemento pasaba a ser código.
void TestWindowGestures::tabIndentsTheListItem()
{
    QFETCH(QString, md);
    QFETCH(bool, back);
    QFETCH(QString, saved);
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(md);
    QTextEdit *editor = w.m_stack->editor();
    QTextCursor c = editor->document()->find(QStringLiteral("bb"));
    c.setPosition(c.selectionStart());
    editor->setTextCursor(c);
    QTest::keyClick(editor, back ? Qt::Key_Backtab : Qt::Key_Tab,
                    back ? Qt::ShiftModifier : Qt::NoModifier);
    QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(), saved);
}

// Tab y Mayús+Tab dejan la lista como estaba, y cada uno es un solo paso de deshacer.
void TestWindowGestures::tabAndBack()
{
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(QStringLiteral("1. aa\n2. bb\n   - x\n\n   par\n3. cc"));
    QTextEdit *editor = w.m_stack->editor();
    const auto saved = [editor] { return mdtable::documentMarkdown(editor->document()); };
    const QString before = saved();
    QTextCursor c = editor->document()->find(QStringLiteral("bb"));
    c.setPosition(c.selectionStart());
    editor->setTextCursor(c);
    QTest::keyClick(editor, Qt::Key_Tab);
    const QString inside = saved();
    QVERIFY(inside != before);
    QTest::keyClick(editor, Qt::Key_Backtab, Qt::ShiftModifier);
    QCOMPARE(saved(), before);
    editor->undo();
    QCOMPARE(saved(), inside);
    editor->undo();
    QCOMPARE(saved(), before);
}

void TestWindowGestures::indentSeveralItems()
{
    MainWindow w;
    w.show();
    const QString before = QStringLiteral("- aa\n- bb\n  - x\n- cc\n  - y\n- dd");
    w.m_stack->setBodyMarkdown(before);
    QTextEdit *editor = w.m_stack->editor();
    const auto saved = [editor] { return mdtable::documentMarkdown(editor->document()).trimmed(); };
    QTextCursor c = editor->document()->find(QStringLiteral("bb"));
    c.setPosition(c.selectionStart());
    c.setPosition(editor->document()->find(QStringLiteral("cc")).position(), QTextCursor::KeepAnchor);
    editor->setTextCursor(c);
    w.m_stack->format()->indentList();
    QCOMPARE(saved(), QStringLiteral("- aa\n  - bb\n    - x\n  - cc\n    - y\n- dd"));
    w.m_stack->format()->outdentList();
    QCOMPARE(saved(), before);
}

// Una línea vacía dentro de un bloque de HTML: lo demás se guarda como estaba.
void TestWindowGestures::blankLineInsideHtml_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("at");
    QTest::addColumn<bool>("before");
    QTest::addColumn<int>("times");
    QTest::addColumn<QString>("saved");
    QTest::newRow("al principio de una línea")
        << "<div>\na *b* c\nd *e* f\n</div>\n\nfin" << "d *e*" << true << 1
        << "<div>\na *b* c\n\nd *e* f\n\n</div>\n\nfin";
    QTest::newRow("dos en un details")
        << "<details>\n<summary>Ver *x*</summary>\n  <img src=\"a_b_c.png\"> 2 * 3 * 4\n</details>"
        << "* 4" << false << 2
        << "<details>\n<summary>Ver *x*</summary>\n  <img src=\"a_b_c.png\"> 2 * 3 * 4\n\n</details>";
    QTest::newRow("en una tabla")
        << "<table>\n  <tr>\n    <td>*a*</td>\n  </tr>\n</table>" << "</tr>" << false << 2
        << "<table>\n  <tr>\n    <td>*a*</td>\n  </tr>\n\n</table>";
    QTest::newRow("en una lista")
        << "- x\n\n  <p>\n  *a*\n  b\n  </p>" << "*a*" << false << 2
        << "- x\n\n  <p>\n  *a*\n\n  b\n\n  </p>";
}

void TestWindowGestures::blankLineInsideHtml()
{
    QFETCH(QString, md);
    QFETCH(QString, at);
    QFETCH(bool, before);
    QFETCH(int, times);
    QFETCH(QString, saved);
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(md);
    QTextEdit *editor = w.m_stack->editor();
    QTextCursor c = editor->document()->find(at);
    c.setPosition(before ? c.selectionStart() : c.selectionEnd());
    editor->setTextCursor(c);
    for (int i = 0; i < times; ++i)
        QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(), saved);
    // Y al final del bloque, Intro sale de él aunque tenga la línea vacía.
    const int blocks = editor->document()->blockCount();
    c = editor->textCursor();
    c.movePosition(QTextCursor::EndOfBlock);
    editor->setTextCursor(c);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->document()->blockCount(), blocks + 1);
    w.m_stack->setBodyMarkdown(saved);
    QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(), saved);
}

void TestWindowGestures::returnInsideSpecialBlocks_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("after");  // dónde se pulsa Intro
    QTest::addColumn<bool>("shift");
    QTest::addColumn<QString>("saved");
    QTest::newRow("HTML") << "<div>\n  hola\n</div>" << "hola" << false
                          << "<div>\n  hola\nxyz\n</div>";
    QTest::newRow("HTML con asteriscos") << "<pre>\na *b* c\n*d*\n</pre>" << "c" << false
                                         << "<pre>\na *b* c\nxyz\n*d*\n</pre>";
    QTest::newRow("detrás del HTML") << "<pre>\na\n</pre>\n\nfin" << "</pre>" << false
                                     << "<pre>\na\n</pre>\n\nxyz\n\nfin";
    QTest::newRow("código") << "> ```c\n> cod\n> dos\n> ```" << "cod" << true
                            << "> ```c\n> cod\n> xyz\n> dos\n> ```";
}

// Intro partía el bloque de HTML en dos párrafos, y ninguno era ya HTML; Mayús+Intro ponía en el
// código un signo que solo Qt lee como otra línea.
void TestWindowGestures::returnInsideSpecialBlocks()
{
    QFETCH(QString, md);
    QFETCH(QString, after);
    QFETCH(bool, shift);
    QFETCH(QString, saved);
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(md);
    QTextEdit *editor = w.m_stack->editor();
    QTextCursor c = editor->document()->find(after);
    c.setPosition(c.selectionEnd());
    editor->setTextCursor(c);
    QTest::keyClick(editor, Qt::Key_Return, shift ? Qt::ShiftModifier : Qt::NoModifier);
    QTest::keyClicks(editor, QStringLiteral("xyz"));
    QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(), saved);
    QCOMPARE(editor->document()->findBlock(editor->textCursor().position())
                 .text().contains(QChar::LineSeparator), !shift && after != QLatin1String("</pre>"));
}

void TestWindowGestures::sourceReturnInLists_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<int>("position");
    QTest::addColumn<QString>("after");
    const auto row = [](const char *name, const char *before, int position, const char *after) {
        QTest::newRow(name) << QString::fromUtf8(before) << position << QString::fromUtf8(after);
    };
    row("al final", "- uno", 5, "- uno\n- ");
    row("en medio", "- uno", 3, "- u\n- no");
    row("delante del texto", "- uno", 2, "- \n- uno");
    row("al principio", "- uno\n- dos", 6, "- uno\n\n- dos");
    row("tras el guion", "- uno", 1, "-\n uno");
    row("delante de la casilla", "- [x] dos", 2, "- \n[x] dos");
    row("numerada", "1. uno\n2. dos", 7, "1. uno\n\n2. dos");
    row("raya", "- - -", 5, "- - -\n");
    row("en una valla", "```\n- a\n```", 7, "```\n- a\n\n```");
    row("detrás de una valla", "```\na\n```\n- a", 13, "```\na\n```\n- a\n- ");
}

void TestWindowGestures::sourceReturnInLists()
{
    QFETCH(QString, before);
    QFETCH(int, position);
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->setPlainText(before);
    QTextCursor c = source->textCursor();
    c.setPosition(position);
    source->setTextCursor(c);
    QTest::keyClick(source, Qt::Key_Return);
    QTEST(source->toPlainText(), "after");
}

// A la derecha de una línea se pincha para seguir escribiendo en ella.
void TestWindowGestures::clickBesideTheText()
{
    MainWindow w;
    w.resize(900, 600);
    w.show();
    w.m_stack->setBodyMarkdown(QStringLiteral("nota[^1]\n\nfin $x^2$\n\n[^1]: La nota.\n\n$$\\frac{a}{b}$$"));
    QTextEdit *ed = w.m_stack->editor();
    const auto middleOf = [ed](const QString &text) {
        QTextCursor c = ed->document()->find(text);
        const QRect to = ed->cursorRect(c);
        c.setPosition(c.selectionStart());
        return (ed->cursorRect(c).center() + to.center()) / 2;
    };
    const QPoint note = middleOf(QStringLiteral("[^1]"));
    QTest::mouseClick(ed->viewport(), Qt::LeftButton, {}, note + QPoint(250, 0));
    QCOMPARE(ed->textCursor().position(), 8);
    QTest::mouseClick(ed->viewport(), Qt::LeftButton, {}, note);
    QCOMPARE(ed->textCursor().blockNumber(), 2);

    int dialogs = 0;
    QTimer timer;
    connect(&timer, &QTimer::timeout, this, [&dialogs] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            ++dialogs;
            dialog->reject();
        }
    });
    timer.start(10);
    const QPoint formula = middleOf(QStringLiteral("x2"));
    QTest::mouseDClick(ed->viewport(), Qt::LeftButton, {}, formula + QPoint(250, 0));
    QCOMPARE(dialogs, 0);
    QTest::mouseDClick(ed->viewport(), Qt::LeftButton, {}, formula);
    QCOMPARE(dialogs, 1);
    const QPoint drawn = middleOf(QString(QChar(QChar::ObjectReplacementCharacter)));
    QTest::mouseDClick(ed->viewport(), Qt::LeftButton, {}, drawn + QPoint(250, 0));
    QCOMPARE(dialogs, 1);
    QTest::mouseDClick(ed->viewport(), Qt::LeftButton, {}, drawn);
    QCOMPARE(dialogs, 2);
}

void TestWindowGestures::goToHeadingInTheSource()
{
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(QStringLiteral("# A\n\n## B\n\nfin"));
    w.m_stack->split()->toggleSourceMode(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->moveCursor(QTextCursor::End);
    source->insertPlainText(QStringLiteral("\n\n# Nuevo"));
    source->moveCursor(QTextCursor::Start);
    QTimer::singleShot(0, this, [] {
        auto *dialog = qobject_cast<GoToHeadingDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->findChild<QLineEdit *>()->setText(QStringLiteral("nuevo"));
        dialog->accept();
    });
    w.goToHeading();
    QCOMPARE(source->textCursor().block().text(), QStringLiteral("# Nuevo"));
}

// Una orden que viene de un menú, de la paleta o de la barra de búsqueda es para el panel en el que se
// estaba, aunque ya no tenga el foco.
void TestWindowGestures::ordersGoToTheLastPanel()
{
    MainWindow w;
    w.show();
    QTRY_COMPARE(QApplication::activeWindow(), &w);
    w.m_stack->setBodyMarkdown(QStringLiteral("uno dos uno"));
    SplitViewController *split = w.m_stack->split();
    split->toggleSplitView(true);
    QCOMPARE(w.m_stack->activeEditor(), w.m_stack->editor());
    split->sourceEditor()->setFocus();
    QTRY_VERIFY(split->sourceEditor()->hasFocus());
    split->sourceEditor()->selectAll();
    split->sourceEditor()->insertPlainText(QStringLiteral("X dos X"));
    w.m_findBar->showFind();
    QTRY_VERIFY(!split->sourceEditor()->hasFocus());
    QCOMPARE(w.m_stack->activeEditor(), split->sourceEditor());
    w.stepHistory(false);
    QCOMPARE(split->sourceEditor()->toPlainText().trimmed(), QStringLiteral("uno dos uno"));
    w.m_stack->editor()->setFocus();
    QTRY_VERIFY(w.m_stack->editor()->hasFocus());
    w.m_findBar->showFind();
    QCOMPARE(w.m_stack->activeEditor(), w.m_stack->editor());
}

void TestWindowGestures::dropsFilesAndLinks()
{
    QTemporaryDir dir;
    QList<QUrl> files;
    for (const char *name : {"b.md", "c.md"}) {
        QFile file(dir.filePath(QLatin1String(name)));
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write(name) > 0);
        files << QUrl::fromLocalFile(file.fileName());
    }
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(QStringLiteral("hola"));
    const auto drop = [&w](const QMimeData &data) {
        QWidget *target = w.m_stack->editor()->viewport();
        QDragEnterEvent enter(QPoint(5, 5), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(target, &enter);
        QDropEvent event(QPointF(5, 5), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(target, &event);
    };
    QMimeData link;
    link.setUrls({QUrl(QStringLiteral("https://ejemplo.es/a"))});
    link.setText(QStringLiteral("https://ejemplo.es/a"));
    link.setHtml(QStringLiteral("<a href=\"https://ejemplo.es/a\">sitio</a>"));
    drop(link);
    QVERIFY2(body(w).contains(QLatin1String("](https://ejemplo.es/a)")), qPrintable(body(w)));

    QMimeData local;
    local.setUrls(QList<QUrl>{QUrl(QStringLiteral("https://ejemplo.es/a"))} + files);
    drop(local);
    QTRY_COMPARE(w.m_tabs->count(), 3);
    QVERIFY(w.hasOpenFile(files.at(0).toLocalFile()) && w.hasOpenFile(files.at(1).toLocalFile()));
}

void TestWindowGestures::linksThatCouldRunAsk_data()
{
    QTest::addColumn<QString>("href");
    QTest::addColumn<bool>("asks");
    QTest::newRow("script") << "x.sh" << true;
    QTest::newRow("otro esquema") << "smb://s/x" << true;
    QTest::newRow("otro equipo") << "//servidor/r/x.exe" << true;
    QTest::newRow("PDF") << "x.pdf" << false;
    QTest::newRow("web") << "https://ejemplo.es/" << false;
}

void TestWindowGestures::linksThatCouldRunAsk()
{
    QFETCH(QString, href);
    QFETCH(bool, asks);
    QTemporaryDir dir;
    for (const char *name : {"x.sh", "x.pdf"}) {
        QFile file(dir.filePath(QLatin1String(name)));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    for (const char *scheme : {"file", "https", "smb"})
        QDesktopServices::setUrlHandler(QLatin1String(scheme), this, "catchUrl");
    m_opened.clear();
    MainWindow w;
    w.show();
    QVERIFY(open(w, dir.filePath(QStringLiteral("a.md")), "hola"));
    if (asks)
        answer(QMessageBox::Cancel);
    w.openLink(href);
    QCOMPARE(m_opened.size(), asks ? 0 : 1);
    if (asks && !href.startsWith(QLatin1String("//"))) {  // ese no existe
        QTimer::singleShot(20, this, [] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(box);
            for (QAbstractButton *button : box->buttons())
                if (box->buttonRole(button) == QMessageBox::AcceptRole)
                    button->click();
        });
        w.openLink(href);
        QCOMPARE(m_opened.size(), 1);
    }
    for (const char *scheme : {"file", "https", "smb"})
        QDesktopServices::unsetUrlHandler(QLatin1String(scheme));
}

void TestWindowGestures::linksToNowhereSaySo()
{
    QDesktopServices::setUrlHandler(QStringLiteral("file"), this, "catchUrl");
    m_opened.clear();
    QTemporaryDir dir;
    MainWindow w;
    w.show();
    w.openLink(QStringLiteral("otro.md"));  // sin guardar: no hay carpeta
    QVERIFY(w.statusBar()->currentMessage().contains(QLatin1String("otro.md")));
    QVERIFY(open(w, dir.filePath(QStringLiteral("a.md")), "hola"));
    w.openLink(QStringLiteral("noexiste.md"));
    QVERIFY(w.statusBar()->currentMessage().contains(QLatin1String("noexiste.md")));
    QVERIFY(m_opened.isEmpty());
    QDesktopServices::unsetUrlHandler(QStringLiteral("file"));
}

void TestWindowGestures::pasteAcrossAHeading()
{
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(QStringLiteral("para\n\n# Titulo"));
    QTextEdit *ed = w.m_stack->editor();
    QTextCursor c(ed->document());
    c.setPosition(3);
    c.setPosition(7, QTextCursor::KeepAnchor);
    ed->setTextCursor(c);
    QApplication::clipboard()->setText(QStringLiteral("X"));
    ed->paste();
    QCOMPARE(body(w), QStringLiteral("parXtulo"));
    ed->undo();
    QCOMPARE(body(w), QStringLiteral("para\n\n# Titulo"));
}

// Con el cursor en el párrafo vacío del final, lo siguiente que se tecleara iba pegado al de antes.
void TestWindowGestures::unquoteKeepsTheEmptyParagraph()
{
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(QStringLiteral("> # uno"));
    QTextEdit *ed = w.m_stack->editor();
    ed->moveCursor(QTextCursor::End);
    QTest::keyClick(ed, Qt::Key_Return);
    w.m_stack->format()->toggleBlockquote();
    QTest::keyClicks(ed, QStringLiteral("dos"));
    QCOMPARE(body(w), QStringLiteral("# uno\n\ndos"));

    // La de un código no es un párrafo: se sigue dentro de él.
    w.m_stack->setBodyMarkdown(QStringLiteral("> ```\n> c\n> ```"));
    ed->moveCursor(QTextCursor::End);
    QTest::keyClick(ed, Qt::Key_Return);
    w.m_stack->format()->toggleBlockquote();
    QTest::keyClicks(ed, QStringLiteral("dos"));
    QCOMPARE(body(w), QStringLiteral("```\nc\ndos\n```"));
}

// Mayús+Supr también es cortar, y el menú del editor corta por su cuenta.
void TestWindowGestures::cutAcrossAHeading()
{
    MainWindow w;
    w.show();
    QTextEdit *ed = w.m_stack->editor();
    for (const bool fromMenu : {false, true}) {
        w.m_stack->setBodyMarkdown(QStringLiteral("para\n\n# Titulo"));
        QTextCursor c(ed->document());
        c.setPosition(2);
        c.setPosition(7, QTextCursor::KeepAnchor);
        ed->setTextCursor(c);
        QApplication::clipboard()->setText(QStringLiteral("viejo"));
        if (fromMenu) {
            QTimer::singleShot(50, this, [] {
                auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
                QVERIFY(menu);
                auto *cut = menu->findChild<QAction *>(QStringLiteral("edit-cut"));
                if (cut)
                    cut->trigger();
                menu->close();
                QVERIFY(cut);
            });
            QContextMenuEvent event(QContextMenuEvent::Mouse, QPoint(5, 5),
                                    ed->viewport()->mapToGlobal(QPoint(5, 5)));
            QApplication::sendEvent(ed->viewport(), &event);
        } else {
            QTest::keyClick(ed, Qt::Key_Delete, Qt::ShiftModifier);
        }
        QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("ra\nTi"));
        QCOMPARE(body(w), QStringLiteral("patulo"));
    }
    // Sin nada seleccionado, cortar no une párrafos.
    w.m_stack->setBodyMarkdown(QStringLiteral("para\n\n# Titulo"));
    ed->moveCursor(QTextCursor::EndOfBlock);
    QTest::keyClick(ed, Qt::Key_Delete, Qt::ShiftModifier);
    QCOMPARE(body(w), QStringLiteral("para\n\n# Titulo"));
}

// Con un diagrama, el cursor se quedaba en el dibujo, y lo que se tecleara después no iba al código.
void TestWindowGestures::undoFromTheContextMenu()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    const QByteArray path = qgetenv("PATH");
    QTemporaryDir dir;
    QVERIFY(installFakeTool(dir));
    MainWindow w;
    w.show();
    QTextEdit *ed = w.m_stack->editor();
    w.m_stack->setBodyMarkdown(QStringLiteral("```plantuml\nA -> B\n```\n\nfin"));
    w.m_stack->diagrams()->refresh();
    QTRY_COMPARE_WITH_TIMEOUT(previewImages(ed->document()), 1, 10000);
    ed->moveCursor(QTextCursor::Start);
    ed->moveCursor(QTextCursor::EndOfBlock);
    QTest::keyClick(ed, Qt::Key_C, Qt::NoModifier);
    QTest::qWait(900);  // el refresco, que espera a que se deje de escribir
    QTRY_COMPARE_WITH_TIMEOUT(previewImages(ed->document()), 1, 10000);

    const auto choose = [&](const QString &name) {
        bool found = false;
        QTimer::singleShot(50, this, [&] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            auto *order = menu ? menu->findChild<QAction *>(name) : nullptr;
            found = order && order->isEnabled();
            if (found)
                order->trigger();
            if (menu)
                menu->close();
        });
        QContextMenuEvent event(QContextMenuEvent::Mouse, QPoint(5, 5), ed->viewport()->mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(ed->viewport(), &event);
        return found;
    };
    const QString code = ed->document()->begin().text();
    QCOMPARE(code.size(), 7);
    QVERIFY(choose(QStringLiteral("edit-undo")));
    QCOMPARE(ed->textCursor().blockNumber(), 0);
    QTRY_COMPARE(ed->document()->begin().text(), QStringLiteral("A -> B"));
    QVERIFY(choose(QStringLiteral("edit-redo")));
    QCOMPARE(ed->textCursor().blockNumber(), 0);
    QTRY_COMPARE(ed->document()->begin().text(), code);
    qputenv("PATH", path);
}

QTEST_MAIN(TestWindowGestures)
#include "tst_windowgestures.moc"
