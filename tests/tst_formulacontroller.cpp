#include <QtTest>

#include <functional>

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QCoreApplication>
#include <QKeyEvent>
#include <QInputMethodEvent>
#include <QSettings>
#include <QTextEdit>

#include "focuseditor.h"
#include "mainwindow.h"
#include "editorstack.h"
#include "formatcontroller.h"
#include "formulacontroller.h"
#include "mathblocks.h"
#include "tableedit.h"

// Pruebas de caracterización de la interacción con fórmulas renderizadas: la
// protección del teclado (handleMathKeyPress) y la extensión de selección antes
// de pegar (guardPasteAgainstMath). Es la lógica más sensible a regresiones (vive
// en el filtro de eventos del editor), así que se fija ANTES de extraerla a
// FormulaController y se vuelve a comprobar después. Es friend de MainWindow.
class TestFormula : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();

    void guardExpandsSelectionInsideFormula();
    void backspaceAtRightEdgeDeletesGroup();
    void deleteAtLeftEdgeDeletesGroup();
    void typingRightAfterFormulaInsertsText();
    void enterAfterFormulaStartsACleanParagraph();
    void whatIsInsertedNextToAFormulaIsSaved();
    void textWithTheFormatOfAFormulaIsSaved();
    void keysOverFormulas_data();
    void keysOverFormulas();
    void wordDeletionStopsAtTheFormula();
    void replacingAFormulaIsOneUndoStep();
    void insertedInAListIsReadBack();
    void insertedOverSeveralCells();
    void highlightGoesAroundTheFormula();
    void boldOnAFormulaIsSaved();
    void dollarNextToAFormulaIsEscaped_data();
    void dollarNextToAFormulaIsEscaped();
    void dialogRejectsWhatCannotBeReadBack();
    void printableInsideFormulaIsBlocked();
    void navigationKeysInsideFormulaPassThrough();
    void formulaUnderCursorIsAnnouncedOnce();

private:
    // Inserta la fórmula `tex` (inline) en el cursor del editor como runs de math,
    // igual que insertFormula pero sin diálogo. Devuelve los límites [start,end).
    static QPair<int, int> insertMath(QTextEdit *editor, const QString &tex);
};

void TestFormula::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

void TestFormula::cleanup()
{
    QSettings().clear();
}

QPair<int, int> TestFormula::insertMath(QTextEdit *editor, const QString &tex)
{
    const QTextCharFormat base = mdmath::mathCharFormat(tex, /*block=*/false);
    QTextCursor cursor = editor->textCursor();
    const int start = cursor.position();
    for (const mdmath::MathRun &r : mdmath::renderTexAsRuns(tex, base))
        cursor.insertText(r.text, r.fmt);
    const int end = cursor.position();
    editor->setCurrentCharFormat(QTextCharFormat());
    return {start, end};
}

void TestFormula::guardExpandsSelectionInsideFormula()
{
    MainWindow w;
    const auto bounds = insertMath(w.m_stack->editor(), QStringLiteral("x^2"));
    QVERIFY(bounds.second - bounds.first >= 2);  // varios runs (base + superíndice)

    // Cursor estrictamente dentro del grupo, sin selección.
    QTextCursor c = w.m_stack->editor()->textCursor();
    c.setPosition(bounds.first + 1);
    w.m_stack->editor()->setTextCursor(c);

    w.m_stack->formula()->guardPasteAgainstMath();

    const QTextCursor sel = w.m_stack->editor()->textCursor();
    QCOMPARE(sel.selectionStart(), bounds.first);
    QCOMPARE(sel.selectionEnd(), bounds.second);
}

void TestFormula::backspaceAtRightEdgeDeletesGroup()
{
    MainWindow w;
    const auto bounds = insertMath(w.m_stack->editor(), QStringLiteral("x^2"));

    // Cursor en el borde derecho del grupo (Backspace debe borrarlo entero).
    QTextCursor c = w.m_stack->editor()->textCursor();
    c.setPosition(bounds.second);
    w.m_stack->editor()->setTextCursor(c);

    QKeyEvent backspace(QEvent::KeyPress, Qt::Key_Backspace, Qt::NoModifier);
    QVERIFY(w.m_stack->formula()->handleMathKeyPress(&backspace));
    // El grupo entero desaparece: no queda ningún fragmento de math.
    QVERIFY(mdmath::mathGroupBounds(w.m_stack->editor()->document()).isEmpty());
}

void TestFormula::deleteAtLeftEdgeDeletesGroup()
{
    // Regresión: Delete con el cursor en el BORDE IZQUIERDO de la fórmula debe
    // borrar el grupo entero (antes, por un desfase en la detección, borraba solo
    // el primer carácter y la fórmula «resucitaba» al guardar).
    MainWindow w;
    QTextEdit *ed = w.m_stack->editor();
    QTextCursor c = ed->textCursor();
    c.insertText(QStringLiteral("ab "));
    const auto bounds = insertMath(ed, QStringLiteral("x^2"));

    c = ed->textCursor();
    c.setPosition(bounds.first);  // justo antes del primer carácter de la fórmula
    ed->setTextCursor(c);

    QKeyEvent del(QEvent::KeyPress, Qt::Key_Delete, Qt::NoModifier);
    QVERIFY(w.m_stack->formula()->handleMathKeyPress(&del));
    QVERIFY(mdmath::mathGroupBounds(ed->document()).isEmpty());
    QCOMPARE(ed->toPlainText(), QStringLiteral("ab "));
}

void TestFormula::typingRightAfterFormulaInsertsText()
{
    // Regresión: teclear justo DESPUÉS de una fórmula inline debe insertar el
    // carácter como texto normal (antes se «tragaba» la tecla sin insertar nada).
    MainWindow w;
    QTextEdit *ed = w.m_stack->editor();
    const auto bounds = insertMath(ed, QStringLiteral("x^2"));

    QTextCursor c = ed->textCursor();
    c.setPosition(bounds.second);  // borde derecho de la fórmula
    ed->setTextCursor(c);

    QTest::keyClick(ed, Qt::Key_Z);
    QVERIFY(ed->toPlainText().endsWith(QLatin1Char('z')));
    // La 'z' es texto normal, no parte de la fórmula: el grupo de math no crece.
    const auto groups = mdmath::mathGroupBounds(ed->document());
    QCOMPARE(groups.size(), 1);
    QCOMPARE(groups.first().second, bounds.second);  // el grupo termina donde estaba
}

// El párrafo nuevo heredaba el formato de la fórmula: la primera letra pasaba a ser parte de ella, y
// al guardar se perdía y salía la fórmula dos veces.
void TestFormula::enterAfterFormulaStartsACleanParagraph()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    for (const char *tex : {"x^2", "\\frac{a}{b}"}) {
        w.m_stack->setBodyMarkdown(QStringLiteral("a $%1$\n").arg(QLatin1String(tex)));
        editor->moveCursor(QTextCursor::End);
        QTest::keyClick(editor, Qt::Key_Return);
        QTest::keyClicks(editor, QStringLiteral("hola"));
        QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(),
                 QStringLiteral("a $%1$\n\nhola").arg(QLatin1String(tex)));
    }
}

// Pegar, insertar o escribir una letra con tilde muerta no pasa por el manejador de teclas.
void TestFormula::whatIsInsertedNextToAFormulaIsSaved()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    const auto saved = [&](const char *md, int position, const std::function<void()> &edit) {
        w.m_stack->setBodyMarkdown(QString::fromUtf8(md));
        QTextCursor c = editor->textCursor();
        c.setPosition(position);
        editor->setTextCursor(c);
        edit();
        return mdtable::documentMarkdown(editor->document()).trimmed();
    };
    const auto insert = [&] { editor->insertPlainText(QStringLiteral("Q")); };
    const auto compose = [&] {
        QInputMethodEvent event;
        event.setCommitString(QStringLiteral("á"));
        QApplication::sendEvent(editor, &event);
    };
    QCOMPARE(saved("a $x^2$ b\n", 4, insert), QStringLiteral("a $x^2$Q b"));
    QCOMPARE(saved("$x^2$ b\n", 0, insert), QStringLiteral("Q$x^2$ b"));
    QCOMPARE(saved("a $x^2$ b\n", 4, compose), QStringLiteral("a $x^2$á b"));
    QCOMPARE(saved("a $\\frac{a}{b}$ b\n", 3, insert), QStringLiteral("a $\\frac{a}{b}$Q b"));
}

// Y si llega a tener su formato por otra vía, tampoco se pierde.
void TestFormula::textWithTheFormatOfAFormulaIsSaved()
{
    QTextEdit editor;
    const auto bounds = insertMath(&editor, QStringLiteral("x^2"));
    QTextCursor c(editor.document());
    c.setPosition(bounds.second);
    const QTextCharFormat format = c.charFormat();
    c.insertText(QStringLiteral("detrás"), format);
    c.setPosition(0);
    c.insertText(QStringLiteral("delante"), format);
    c.movePosition(QTextCursor::End);
    c.insertBlock(QTextBlockFormat(), format);
    c.insertText(QStringLiteral("otro"), format);
    QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(),
             QStringLiteral("delante$x^2$detrás\n\notro"));
}

// Lo que se ve tras escribir o borrar es lo que se guarda.
void TestFormula::keysOverFormulas_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("anchor");
    QTest::addColumn<int>("position");
    QTest::addColumn<QString>("keys");
    QTest::addColumn<QString>("saved");
    const auto row = [](const char *name, const char *md, int anchor, int position, const char *keys,
                        const char *saved) {
        QTest::newRow(name) << QString::fromUtf8(md) << anchor << position << QString::fromUtf8(keys)
                            << QString::fromUtf8(saved);
    };
    // Con «ab $x^2+y$ b», la fórmula va de la posición 3 a la 7. `<` es Retroceso; `|`, Intro; `~`,
    // Ctrl+X.
    row("teclear sobre media fórmula", "ab $x^2+y$ b", 0, 5, "z", "z b");
    row("borrar un trozo", "ab $x^2+y$ b", 4, 6, "<", "ab  b");
    row("cortar un trozo", "ab $x^2+y$ b", 4, 6, "~", "ab  b");
    row("cortar un trozo y el espacio", "ab $x^2+y$ b", 5, 8, "~", "ab b");
    row("teclear sobre la fórmula", "$x^2$ cd", 0, 2, "Zeta", "Zeta cd");
    row("teclear sobre una en dos alturas", "a $\\frac{a}{b}$ cd", 2, 3, "Zeta", "a Zeta cd");
    row("paréntesis alrededor", "ab $x^2$ cd", 3, 5, "(", "ab ($x^2$) cd");
    row("paréntesis desde media fórmula", "ab $x^2$ cd", 0, 4, "(", "(ab $x^2$) cd");
    row("Intro sobre la fórmula", "ab $x^2$ cd", 3, 5, "|z", "ab \n\nz cd");
    row("Intro dentro", "a $x^2+y$ b", 3, 3, "|", "a $x^2+y$\n\nb");
    row("Intro y texto dentro", "a $x^2+y$b", 3, 3, "|z", "a $x^2+y$\n\nzb");
    row("tabulador dentro", "a $x^2+y$ b", 3, 3, "\t", "a $x^2+y$\t b");
    row("lista delante", "$x$ y", 0, 0, "- ", "- $x$ y");
    row("encabezado delante", "$x$ y", 0, 0, "# ", "# $x$ y");
    row("cita delante", "$x$ y", 0, 0, "> ", "> $x$ y");
    row("símbolo detrás", "a $x$", 3, 3, ":alpha:", "a $x$α");
}

void TestFormula::keysOverFormulas()
{
    QFETCH(QString, md);
    QFETCH(int, anchor);
    QFETCH(int, position);
    QFETCH(QString, keys);
    QFETCH(QString, saved);
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    w.m_stack->setBodyMarkdown(md + QLatin1Char('\n'));
    QTextCursor c = editor->textCursor();
    c.setPosition(anchor);
    c.setPosition(position, QTextCursor::KeepAnchor);
    editor->setTextCursor(c);
    for (const QChar key : std::as_const(keys)) {
        if (key == QLatin1Char('<'))
            QTest::keyClick(editor, Qt::Key_Backspace);
        else if (key == QLatin1Char('|'))
            QTest::keyClick(editor, Qt::Key_Return);
        else if (key == QLatin1Char('~'))
            QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
        else if (key == QLatin1Char('\t'))
            QTest::keyClick(editor, Qt::Key_Tab);
        else
            QTest::keyClicks(editor, QString(key));
    }
    const auto trimmed = [](const QString &text) {
        QStringList lines = text.trimmed().split(QLatin1Char('\n'));
        for (QString &line : lines)
            line = line.trimmed();
        return lines.join(QLatin1Char('\n'));
    };
    QCOMPARE(trimmed(mdtable::documentMarkdown(editor->document())), trimmed(saved));
}

// Ctrl+Retroceso y Ctrl+Supr sobre una palabra pegada a una fórmula se llevaban un trozo de ella.
void TestFormula::wordDeletionStopsAtTheFormula()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    const auto saved = [&](const char *md, int position, Qt::Key key) {
        w.m_stack->setBodyMarkdown(QString::fromUtf8(md));
        QTextCursor c = editor->textCursor();
        c.setPosition(position);
        editor->setTextCursor(c);
        QTest::keyClick(editor, key, Qt::ControlModifier);
        const QString out = mdtable::documentMarkdown(editor->document()).trimmed();
        editor->undo();
        [&] { QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(), QString::fromUtf8(md)); }();
        return out;
    };
    QCOMPARE(saved("a $x+y$ab z", 7, Qt::Key_Backspace), QStringLiteral("a $x+y$ z"));
    QCOMPARE(saved("a bc$x+y$ z", 2, Qt::Key_Delete), QStringLiteral("a $x+y$ z"));
    QCOMPARE(saved("a $x+y$ z", 5, Qt::Key_Backspace), QStringLiteral("a  z"));
    QCOMPARE(saved("a bcd e", 3, Qt::Key_Delete), QStringLiteral("a be"));
}

// Al pegar, y al escribir una letra con tilde muerta, sobre una parte.
void TestFormula::replacingAFormulaIsOneUndoStep()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    const QString md = QStringLiteral("ab $x^2+y$ b");
    const auto replaced = [&](const std::function<void()> &edit) {
        w.m_stack->setBodyMarkdown(md);
        QTextCursor c = editor->textCursor();
        c.setPosition(6);
        c.setPosition(7, QTextCursor::KeepAnchor);
        editor->setTextCursor(c);
        edit();
        QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(), QStringLiteral("ab á b"));
        editor->undo();
        QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(), md);
    };
    replaced([&] {
        QApplication::clipboard()->setText(QStringLiteral("á"));
        QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    });
    replaced([&] {
        QInputMethodEvent event;
        event.setCommitString(QStringLiteral("á"));
        QApplication::sendEvent(editor, &event);
    });
}

// Una línea que empieza por un signo se tomaba al reabrir por otro elemento.
void TestFormula::insertedInAListIsReadBack()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    for (const QString &tex : {QStringLiteral("a\n+ b"), QStringLiteral("x\n- y\n= z")}) {
        w.m_stack->setBodyMarkdown(QStringLiteral("- a\n- b\n"));
        editor->moveCursor(QTextCursor::End);
        QTimer::singleShot(0, &w, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            dialog->findChild<QPlainTextEdit *>()->setPlainText(tex);
            dialog->findChild<QComboBox *>()->setCurrentIndex(1);
            dialog->accept();
        });
        w.m_stack->formula()->insertFormula();
        const QString md = mdtable::documentMarkdown(editor->document());
        QVERIFY2(md.contains(QStringLiteral("\n  ") + tex.section(QLatin1Char('\n'), 1, 1)), qPrintable(md));
        w.m_stack->setBodyMarkdown(md);
        QCOMPARE(mdmath::mathGroupBounds(editor->document()).size(), 1);
        QCOMPARE(mdtable::documentMarkdown(editor->document()), md);
    }
}

// Con varias celdas seleccionadas, la fórmula sigue siéndolo, y es un solo paso de deshacer.
void TestFormula::insertedOverSeveralCells()
{
    MainWindow w;
    w.m_stack->setBodyMarkdown(QStringLiteral("|a|b|\n|---|---|\n|c|d|\n"));
    QTextEdit *editor = w.m_stack->editor();
    QTextCursor cells = editor->document()->find(QStringLiteral("c"));
    cells.setPosition(cells.selectionStart());
    cells.setPosition(editor->document()->find(QStringLiteral("d")).position(), QTextCursor::KeepAnchor);
    QVERIFY(cells.hasComplexSelection());
    editor->setTextCursor(cells);
    const QString before = mdtable::documentMarkdown(editor->document());
    QTimer::singleShot(0, &w, [] {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->findChild<QPlainTextEdit *>()->setPlainText(QStringLiteral("x^2+1"));
        dialog->accept();
    });
    w.m_stack->formula()->insertFormula();
    QVERIFY(mdtable::documentMarkdown(editor->document()).contains(QStringLiteral("$x^2+1$")));
    QVERIFY(!editor->textCursor().hasSelection());
    editor->undo();
    QCOMPARE(mdtable::documentMarkdown(editor->document()), before);
}

void TestFormula::highlightGoesAroundTheFormula()
{
    MainWindow w;
    QTextEdit *editor = w.m_stack->editor();
    const auto highlighted = [&](int from, int to) {
        w.m_stack->setBodyMarkdown(QStringLiteral("La masa $E=m_0c^2$ fin\n"));
        QTextCursor c = editor->textCursor();
        c.setPosition(from);
        c.setPosition(to, QTextCursor::KeepAnchor);
        editor->setTextCursor(c);
        w.m_stack->format()->insertHighlight();
        QCOMPARE(mdmath::mathGroupBounds(editor->document()).size(), 1);
        QCOMPARE(mdmath::hasStrays(editor->document()), false);
        QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(),
                 QStringLiteral("La masa ==$E=m_0c^2$== fin"));
    };
    highlighted(8, 14);
    highlighted(10, 12);  // una parte
}

void TestFormula::boldOnAFormulaIsSaved()
{
    MainWindow w;
    QTextEdit *editor = w.m_stack->editor();
    const auto select = [&](const char *md, int from, int to) {
        w.m_stack->setBodyMarkdown(QString::fromUtf8(md));
        QTextCursor c = editor->textCursor();
        c.setPosition(from);
        c.setPosition(to, QTextCursor::KeepAnchor);
        editor->setTextCursor(c);
    };
    const auto merge = [&](int weight) {
        QTextCharFormat format;
        format.setFontWeight(QFont::Weight(weight));
        editor->textCursor().mergeCharFormat(format);
        return mdtable::documentMarkdown(editor->document()).trimmed();
    };
    select("ab $x^2$ cd\n", 3, 5);
    QCOMPARE(merge(QFont::Bold), QStringLiteral("ab **$x^2$** cd"));
    QCOMPARE(merge(QFont::Normal), QStringLiteral("ab $x^2$ cd"));
    select("ab **$x^2$** cd\n", 3, 5);
    QCOMPARE(merge(QFont::Normal), QStringLiteral("ab $x^2$ cd"));
}

// Un `$` escrito junto a una fórmula se emparejaba con los de ella al reabrir.
void TestFormula::dollarNextToAFormulaIsEscaped_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("formula");
    QTest::addColumn<QString>("after");
    QTest::addColumn<QString>("saved");
    QTest::newRow("delante") << "US$" << "$x$" << " y" << "US\\$$x$ y";
    QTest::newRow("detrás") << "a " << "$x$" << "$" << "a $x$\\$";
    QTest::newRow("en dos alturas") << "$" << "$\\frac{a}{b}$" << "" << "\\$$\\frac{a}{b}$";
    QTest::newRow("con letras por medio") << "a$b" << "$x$" << "" << "a\\$b$x$";
    QTest::newRow("lejos no hace falta") << "cuesta $5 y " << "$x$" << " o $6" << "cuesta $5 y $x$ o $6";
    QTest::newRow("fórmula en negrita") << "Cuesta $5 y " << "**$x$**" << " vale" << "Cuesta \\$5 y **$x$** vale";
}

void TestFormula::dollarNextToAFormulaIsEscaped()
{
    QFETCH(QString, before);
    QFETCH(QString, formula);
    QFETCH(QString, after);
    QFETCH(QString, saved);
    MainWindow w;
    QTextEdit *editor = w.m_stack->editor();
    w.m_stack->setBodyMarkdown(formula + QLatin1Char('\n'));
    QTextCursor c(editor->document());
    c.insertText(before, QTextCharFormat());
    c.movePosition(QTextCursor::End);
    c.insertText(after, QTextCharFormat());
    const QString md = mdtable::documentMarkdown(editor->document());
    QCOMPARE(md.trimmed(), saved);
    w.m_stack->setBodyMarkdown(md);
    QCOMPARE(mdmath::mathGroupBounds(editor->document()).size(), 1);
    QCOMPARE(mdtable::documentMarkdown(editor->document()), md);
}

void TestFormula::dialogRejectsWhatCannotBeReadBack()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    const auto typed = [&](const QString &tex, bool block, bool *accepted) {
        w.m_stack->setBodyMarkdown(QString());
        QTimer::singleShot(0, &w, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            dialog->findChild<QPlainTextEdit *>()->setPlainText(tex);
            dialog->findChild<QComboBox *>()->setCurrentIndex(block ? 1 : 0);
            auto *ok = dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
            *accepted = ok->isEnabled();
            *accepted ? ok->click() : dialog->reject();
        });
        w.m_stack->formula()->insertFormula();
        return mdtable::documentMarkdown(editor->document()).trimmed();
    };
    bool accepted = false;
    QCOMPARE(typed(QStringLiteral("\\frac{a}{b} +\nb"), false, &accepted), QStringLiteral("$\\frac{a}{b} + b$"));
    QCOMPARE(typed(QStringLiteral("$x^2$"), true, &accepted), QStringLiteral("$$x^2$$"));
    QVERIFY(accepted);
    typed(QStringLiteral("x\\"), false, &accepted);
    QVERIFY(!accepted);
}

void TestFormula::printableInsideFormulaIsBlocked()
{
    MainWindow w;
    const auto bounds = insertMath(w.m_stack->editor(), QStringLiteral("x^2"));
    const QString before = w.m_stack->editor()->toPlainText();

    QTextCursor c = w.m_stack->editor()->textCursor();
    c.setPosition(bounds.first + 1);  // dentro del grupo
    w.m_stack->editor()->setTextCursor(c);

    QKeyEvent typeA(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("a"));
    QVERIFY(w.m_stack->formula()->handleMathKeyPress(&typeA));          // consumido
    QCOMPARE(w.m_stack->editor()->toPlainText(), before);    // no se insertó nada
}

void TestFormula::navigationKeysInsideFormulaPassThrough()
{
    // No keyboard trap: con el cursor DENTRO de una fórmula, las teclas de
    // navegación y Tab/Esc no deben consumirse (handleMathKeyPress devuelve false),
    // para que el foco/cursor pueda moverse y salir. Solo se bloquean las teclas
    // imprimibles (probado arriba) y Backspace/Delete en los bordes.
    MainWindow w;
    const auto bounds = insertMath(w.m_stack->editor(), QStringLiteral("x^2"));

    QTextCursor c = w.m_stack->editor()->textCursor();
    c.setPosition(bounds.first + 1);  // dentro del grupo
    w.m_stack->editor()->setTextCursor(c);

    const struct { Qt::Key key; const char *name; } navKeys[] = {
        {Qt::Key_Left, "Left"},   {Qt::Key_Right, "Right"},
        {Qt::Key_Up, "Up"},       {Qt::Key_Down, "Down"},
        {Qt::Key_Home, "Home"},   {Qt::Key_End, "End"},
        {Qt::Key_Tab, "Tab"},     {Qt::Key_Escape, "Escape"},
    };
    for (const auto &k : navKeys) {
        QKeyEvent ev(QEvent::KeyPress, k.key, Qt::NoModifier);
        QVERIFY2(!w.m_stack->formula()->handleMathKeyPress(&ev),
                 QByteArray("la tecla ") + k.name + " no debe consumirse dentro de la fórmula");
    }
}

void TestFormula::formulaUnderCursorIsAnnouncedOnce()
{
    // Accesibilidad: al situar el cursor sobre una fórmula, EditorStack anuncia su
    // TeX (statusMessage → QAccessibleAnnouncementEvent) una sola vez por fórmula.
    MainWindow w;
    QTextEdit *ed = w.m_stack->editor();
    QTextCursor c = ed->textCursor();
    c.insertText(QStringLiteral("ab "));
    const auto bounds = insertMath(ed, QStringLiteral("x^2"));
    c = ed->textCursor();
    c.insertText(QStringLiteral(" cd"));

    // Sitúa el cursor fuera de la fórmula para partir de un estado conocido.
    c.setPosition(0);
    ed->setTextCursor(c);

    QSignalSpy spy(w.m_stack, &EditorStack::statusMessage);

    // Entrar en la fórmula la anuncia una vez, con su TeX.
    c.setPosition(bounds.first + 1);
    ed->setTextCursor(c);
    QCOMPARE(spy.count(), 1);
    QVERIFY(spy.last().at(0).toString().contains(QStringLiteral("x^2")));

    // Moverse DENTRO del mismo grupo no vuelve a anunciar.
    c.setPosition(bounds.first + 2);
    ed->setTextCursor(c);
    QCOMPARE(spy.count(), 1);

    // Salir de la fórmula no anuncia nada (pero permite re-anunciar al volver).
    c.setPosition(0);
    ed->setTextCursor(c);
    QCOMPARE(spy.count(), 1);
    c.setPosition(bounds.first + 1);
    ed->setTextCursor(c);
    QCOMPARE(spy.count(), 2);
}

QTEST_MAIN(TestFormula)
#include "tst_formulacontroller.moc"
