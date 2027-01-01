#include <QtTest>

#include <QCoreApplication>
#include <QSettings>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextEdit>

#include "editorstack.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

// Integración de los comandos de línea (#17) sobre el editor de código: mover,
// duplicar, borrar y unir, con el cursor donde toca. Friend de MainWindow.
class TestLineCommands : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();

    void moveLineUpInSource();
    void duplicateLineInSource();
    void deleteLineInSource();
    void joinLinesInSource();
    void typographyKeepsTheSyntaxInSource();
    void noOpInWysiwyg();
    void undoComesBackToTheLine();
    void cleaningKeepsTheLine();

private:
    QTextEdit *source(MainWindow &w) { return w.m_stack->split()->sourceEditor(); }
    // Coloca el cursor del editor `ed` en la línea `n` (0-based).
    static void putCursorAtLine(QTextEdit *ed, int n);
};

void TestLineCommands::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

void TestLineCommands::cleanup()
{
    QSettings().clear();
}

void TestLineCommands::putCursorAtLine(QTextEdit *ed, int n)
{
    QTextCursor c = ed->textCursor();
    c.movePosition(QTextCursor::Start);
    for (int i = 0; i < n; ++i)
        c.movePosition(QTextCursor::NextBlock);
    ed->setTextCursor(c);
}

void TestLineCommands::moveLineUpInSource()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);  // el editor activo pasa a ser el fuente
    source(w)->setPlainText(QStringLiteral("a\nb\nc"));
    putCursorAtLine(source(w), 1);  // «b»

    w.m_stack->moveLineUp();
    QCOMPARE(source(w)->toPlainText(), QStringLiteral("b\na\nc"));
    QCOMPARE(source(w)->textCursor().blockNumber(), 0);  // el cursor sigue a «b»
}

void TestLineCommands::duplicateLineInSource()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    source(w)->setPlainText(QStringLiteral("uno\ndos"));
    putCursorAtLine(source(w), 0);

    w.m_stack->duplicateLine();
    QCOMPARE(source(w)->toPlainText(), QStringLiteral("uno\nuno\ndos"));
}

void TestLineCommands::deleteLineInSource()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    source(w)->setPlainText(QStringLiteral("a\nb\nc"));
    putCursorAtLine(source(w), 1);

    w.m_stack->deleteLine();
    QCOMPARE(source(w)->toPlainText(), QStringLiteral("a\nc"));
}

void TestLineCommands::joinLinesInSource()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    source(w)->setPlainText(QStringLiteral("hola  \n   mundo\nfin"));
    putCursorAtLine(source(w), 0);

    w.m_stack->joinLines();
    QCOMPARE(source(w)->toPlainText(), QStringLiteral("hola mundo\nfin"));
}

void TestLineCommands::typographyKeepsTheSyntaxInSource()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    source(w)->setPlainText(QStringLiteral(
        "---\ntitle: \"a -- b\"\n---\n\"uno\" -- `x -- y`\n\n---\n\n|a|\n|---|\n"));
    source(w)->selectAll();
    const QList<QAction *> actions = w.findChildren<QAction *>();
    for (QAction *action : actions)
        if (action->text().remove(QLatin1Char('&')) == QStringLiteral("Tipografía inteligente"))
            action->trigger();
    QCOMPARE(source(w)->toPlainText(),
             QStringLiteral("---\ntitle: \"a -- b\"\n---\n“uno” – `x -- y`\n\n---\n\n|a|\n|---|\n"));
}

void TestLineCommands::noOpInWysiwyg()
{
    MainWindow w;
    w.show();
    // En WYSIWYG (editor activo = el visual), los comandos de línea no hacen nada.
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos\n"));
    const QString before = w.m_stack->editor()->toPlainText();
    w.m_stack->moveLineDown();
    w.m_stack->duplicateLine();
    QCOMPARE(w.m_stack->editor()->toPlainText(), before);
}

void TestLineCommands::undoComesBackToTheLine()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    QCoreApplication::processEvents();
    QTextEdit *ed = source(w);
    QStringList lines;
    for (int i = 0; i < 300; ++i)
        lines << QStringLiteral("linea %1").arg(i);
    const QString text = lines.join(QLatin1Char('\n'));
    using Order = void (EditorStack::*)();
    for (const Order order : {&EditorStack::moveLineUp, &EditorStack::moveLineDown,
                              &EditorStack::duplicateLine, &EditorStack::deleteLine,
                              &EditorStack::joinLines}) {
        ed->setPlainText(text);
        putCursorAtLine(ed, 100);
        (w.m_stack->*order)();
        const QString changed = ed->toPlainText();
        QVERIFY(changed != text);
        ed->undo();
        QCOMPARE(ed->toPlainText(), text);
        QCOMPARE(ed->textCursor().blockNumber(), 100);
        QVERIFY(ed->viewport()->rect().intersects(ed->cursorRect()));
        ed->redo();
        QCOMPARE(ed->toPlainText(), changed);
        QVERIFY(qAbs(ed->textCursor().blockNumber() - 100) <= 2);
    }
}

void TestLineCommands::cleaningKeepsTheLine()
{
    MainWindow w;
    w.show();
    QTextEdit *visual = w.m_stack->editor();
    // Ya limpio: no es una edición.
    w.m_stack->setBodyMarkdown(QStringLiteral("a\n\n|x|y|\n|---|---|\n|1|2|\n\nb\n"));
    putCursorAtLine(visual, 1);
    const int position = visual->textCursor().position();
    w.m_stack->cleanMarkdown();
    QVERIFY(!visual->document()->isUndoAvailable());
    QCOMPARE(visual->textCursor().position(), position);

    w.m_stack->split()->toggleSourceMode(true);
    QString text;
    for (int i = 0; i < 100; ++i)
        text += QStringLiteral("* linea %1  \t\n\n\n\n").arg(i);
    for (const int column : {0, 5}) {
        source(w)->setPlainText(text);
        QTextCursor c(source(w)->document()->findBlockByNumber(200));
        c.setPosition(c.position() + column);
        QCOMPARE(c.block().text().trimmed(), QStringLiteral("* linea 50"));
        source(w)->setTextCursor(c);
        w.m_stack->cleanMarkdown();
        QVERIFY(source(w)->toPlainText() != text);
        QCOMPARE(source(w)->textCursor().block().text(), QStringLiteral("- linea 50"));
        QCOMPARE(source(w)->textCursor().positionInBlock(), column);
    }
}

QTEST_MAIN(TestLineCommands)
#include "tst_linecommands.moc"
