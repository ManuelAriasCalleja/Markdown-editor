#include <QtTest>

#include <QTextEdit>
#include <QTextTable>

#include "markdownrender.h"
#include "selectiontext.h"
#include "tableedit.h"
#include "texttransform.h"

// Transformar texto y Ordenar líneas reescribían la selección con el formato de lo último que
// había en ella: si era una fórmula, se guardaba esa fórmula en lugar del texto.
class TestSelectionText : public QObject
{
    Q_OBJECT

private slots:
    void transformKeepsTheRest_data();
    void transformKeepsTheRest();
    void sourceSyntaxIsKept();
    void transformsPartOfTheText();
    void transformsCellByCell();
    void sortMovesWholeLines_data();
    void sortMovesWholeLines();
    void sortIsOneUndoStep();
    void sortLeavesTheNextLineAlone();
    void sortRefusesTables();

private:
    static QString saved(const QTextEdit &e) { return mdtable::documentMarkdown(e.document()); }
};

void TestSelectionText::transformKeepsTheRest_data()
{
    QTest::addColumn<QString>("order");
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("after");
    const QString upper = QStringLiteral("upper");
    const QString lower = QStringLiteral("lower");
    const QString words = QStringLiteral("words");
    const QString smart = QStringLiteral("smart");
    QTest::newRow("acaba en fórmula") << upper << "Primero.\n\nTercero $x^2$\n" << "PRIMERO.\n\nTERCERO $x^2$\n";
    QTest::newRow("fórmula 2D") << upper << "uno $\\frac{a}{b}$ dos\n" << "UNO $\\frac{a}{b}$ DOS\n";
    QTest::newRow("formatos") << upper << "uno **dos** *tres* `cua` ~~c~~ fin\n"
                              << "UNO **DOS** *TRES* `CUA` ~~C~~ FIN\n";
    QTest::newRow("enlace e imagen") << upper << "uno ![a](b.png) [e](http://x.y) fin\n"
                                     << "UNO ![a](b.png) [E](http://x.y) FIN\n";
    QTest::newRow("bloques") << lower << "# UNO\n\n- DOS\n- [x] TRES\n\n> CUATRO\n"
                             << "# uno\n\n- dos\n- [x] tres\n\n> cuatro\n";
    QTest::newRow("tabla") << upper << "ab\n\n|a|b|\n|-|-|\n|z|y|\n" << "AB\n\n|A|B|\n|-|-|\n|Z|Y|\n";
    QTest::newRow("salto forzado") << upper << "uno  \ndos\n" << "UNO  \nDOS\n";
    QTest::newRow("alarga") << upper << "stra**ße** a\n" << "STRA**SSE** A\n";
    // La palabra sigue de un formato a otro.
    QTest::newRow("capitalizar") << words << "ho**la** mun**do** $x$y\n" << "Ho**la** Mun**do** $x$Y\n";
    QTest::newRow("tipografía") << smart << "dice \"si\" $x^2$ -- fin...\n" << "dice “si” $x^2$ – fin…\n";
    QTest::newRow("tipografía y código") << smart << "a -- `b -- \"c\"`\"\n\n```\nx -- y\n```\n"
                                         << "a – `b -- \"c\"`”\n\n```\nx -- y\n```\n";
    QTest::newRow("comillas y formato") << smart << "\"**a**\" (\"*b*\")\n" << "“**a**” (“*b*”)\n";
    QTest::newRow("dirección a la vista") << smart << "<http://x.y/a--b> --\n" << "<http://x.y/a--b> –\n";
    QTest::newRow("direcciones sueltas")
        << smart << "ver www.a--b.com y https://a.b/x--y... \"a--b@c.de\" -- \"https://a.b/**x--y**\"\n"
        << "ver www.a--b.com y <https://a.b/x--y>… “a--b@c.de” – “https://a.b/**x--y**”\n";
    QTest::newRow("etiquetas")
        << smart << "a <span style=\"color:red\">\"x\"</span> \"b\" <!-- c --> -- fin\n"
        << "a <span style=\"color:red\">“x”</span> “b” <!-- c --> – fin\n";
    QTest::newRow("dirección sin esquema") << smart << "ver a--b.com/x -- \"fin\"\n" << "ver a--b.com/x – “fin”\n";
    QTest::newRow("menor que") << smart << "si a < b -- \"c\" > d\n" << "si a < b – “c” > d\n";
}

void TestSelectionText::transformKeepsTheRest()
{
    QFETCH(QString, order);
    QFETCH(QString, before);
    QFETCH(QString, after);
    QTextEdit expected;
    mdrender::setMarkdownWithExtensions(&expected, after);

    QTextEdit e;
    mdrender::setMarkdownWithExtensions(&e, before);
    e.document()->clearUndoRedoStacks();
    const QString original = saved(e);
    const bool smart = order == QLatin1String("smart");
    const auto change = smart ? mdtext::smartTypography
                        : order == QLatin1String("upper") ? mdtext::toUpper
                        : order == QLatin1String("lower") ? mdtext::toLower : mdtext::capitalize;
    QTextCursor c = e.textCursor();
    c.select(QTextCursor::Document);
    c.beginEditBlock();
    mdselection::transform(c, change, smart ? mdselection::Code::Keep : mdselection::Code::Change);
    c.endEditBlock();
    QCOMPARE(saved(e), saved(expected));
    QCOMPARE(c.selectionStart(), 0);
    QCOMPARE(c.selectionEnd(), e.document()->characterCount() - 1);
    e.undo();
    QCOMPARE(saved(e), original);
}

// En la vista de código, lo que es sintaxis de Markdown no es texto que se lea.
void TestSelectionText::sourceSyntaxIsKept()
{
    const QString before = QStringLiteral(
        "uno -- \"dos\"...\n\n---\n\n- - -\n\nTítulo\n--\n\n"
        "|a--b|\"c\"|\n|---|:---:|\n|--- x|d...|\n\n"
        "a `x -- \"y\"`\" y $a--b$ [e](f--g.md \"h...\") \"i\" [j--k] \\-- \\\"l\n\n"
        "```sh\nls --all \"m\"...\n```\n\n    n -- \"o\"\n\n"
        "<a title=\"p--q\"\nid='r'>\"s\"</a> nota[^t--u] <code>v -- w</code>\n\n"
        "- ---\n- x -- a--b.com/y\n\n"
        "[j--k]: http://x.y/z \"título\"\n\n[^t--u]: fin...\n");
    const QString after = QStringLiteral(
        "uno – “dos”…\n\n---\n\n- - -\n\nTítulo\n--\n\n"
        "|a–b|“c”|\n|---|:---:|\n|— x|d…|\n\n"
        "a `x -- \"y\"`” y $a--b$ [e](f--g.md \"h...\") “i” [j--k] \\-- \\\"l\n\n"
        "```sh\nls --all \"m\"...\n```\n\n    n -- \"o\"\n\n"
        "<a title=\"p--q\"\nid='r'>“s”</a> nota[^t--u] <code>v -- w</code>\n\n"
        "- ---\n- x – a--b.com/y\n\n"
        "[j--k]: http://x.y/z \"título\"\n\n[^t--u]: fin…\n");
    QTextEdit e;
    e.setPlainText(before);
    QTextCursor c = e.textCursor();
    c.select(QTextCursor::Document);
    mdselection::transform(c, mdtext::smartTypography, mdselection::Code::Keep,
                           mdsource::syntaxIn(before));
    QCOMPARE(e.toPlainText().split(QLatin1Char('\n')), after.split(QLatin1Char('\n')));
}

void TestSelectionText::transformsPartOfTheText()
{
    QTextEdit e;
    e.setPlainText(QStringLiteral("uno\ndos\ntres"));
    QTextCursor c = e.textCursor();
    c.setPosition(9);
    c.setPosition(1, QTextCursor::KeepAnchor);
    mdselection::transform(c, mdtext::toUpper, mdselection::Code::Change);
    QCOMPARE(e.toPlainText(), QStringLiteral("uNO\nDOS\nTres"));
    QCOMPARE(c.anchor(), 9);  // hacia el mismo lado
    QCOMPARE(c.position(), 1);
}

void TestSelectionText::transformsCellByCell()
{
    QTextEdit e;
    mdrender::setMarkdownWithExtensions(
        &e, QStringLiteral("|uno|ße|no|\n|-|-|-|\n|dos|**y**|no|\n"));
    auto *table = qobject_cast<QTextTable *>(e.document()->rootFrame()->childFrames().value(0));
    QVERIFY(table);
    QTextCursor c = table->cellAt(0, 0).firstCursorPosition();
    c.setPosition(table->cellAt(1, 1).lastPosition(), QTextCursor::KeepAnchor);
    QVERIFY(c.hasComplexSelection());
    mdselection::transform(c, mdtext::toUpper, mdselection::Code::Change);
    QCOMPARE(saved(e).simplified().remove(QLatin1Char(' ')),
             QStringLiteral("|UNO|SSE|no||---|---|---||DOS|**Y**|no|"));
    int row = 0;
    int rows = 0;
    int column = 0;
    int columns = 0;
    c.selectedTableCells(&row, &rows, &column, &columns);
    QCOMPARE(rows, 2);
    QCOMPARE(columns, 2);
}

void TestSelectionText::sortMovesWholeLines_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("after");
    QTest::newRow("párrafos") << "c\n\nb **x**\n\na\n" << "a\n\nb **x**\n\nc\n";
    QTest::newRow("acaba en fórmula") << "- c **n**\n- [a](http://x.y)\n- b $x^2$\n"
                                      << "- [a](http://x.y)\n- b $x^2$\n- c **n**\n";
    QTest::newRow("tareas") << "- [x] c\n- [ ] a\n" << "- [ ] a\n- [x] c\n";
    QTest::newRow("numerada") << "1. c\n2. ![b](b.png)\n3. a $\\frac{1}{2}$\n"
                              << "1. ![b](b.png)\n2. a $\\frac{1}{2}$\n3. c\n";
    QTest::newRow("lo que cuelga") << "- b\n  - z\n  - y\n- a\n  - x\n\n    más\n"
                                   << "- a\n  - x\n\n    más\n- b\n  - z\n  - y\n";
    QTest::newRow("separadas") << "- c\n\n- b\n\n- a\n" << "- a\n\n- b\n\n- c\n";
    QTest::newRow("líneas de código") << "```py\nc\n\na\n```\n" << "```py\n\na\nc\n```\n";
    QTest::newRow("bloque entero") << "c\n\n```py\nb\na\n```\n\na\n" << "a\n\n```py\nb\na\n```\n\nc\n";
    QTest::newRow("cita y título") << "> c\n\n# b\n\na\n" << "a\n\n# b\n\n> c\n";
    QTest::newRow("dos listas") << "- b\n\ntexto\n\n1. a\n" << "1. a\n- b\n\ntexto\n";
}

void TestSelectionText::sortMovesWholeLines()
{
    QFETCH(QString, before);
    QFETCH(QString, after);
    QTextEdit expected;
    mdrender::setMarkdownWithExtensions(&expected, after);
    QTextEdit e;
    mdrender::setMarkdownWithExtensions(&e, before);
    QTextCursor c = e.textCursor();
    c.select(QTextCursor::Document);
    QVERIFY(mdselection::sortLines(c));
    QCOMPARE(saved(e), saved(expected));
    QCOMPARE(c.selectionStart(), 0);
    QCOMPARE(c.selectionEnd(), e.document()->characterCount() - 1);
}

void TestSelectionText::sortIsOneUndoStep()
{
    QTextEdit e;
    mdrender::setMarkdownWithExtensions(&e, QStringLiteral("- c\n- b\n- a\n\nfin\n"));
    e.document()->clearUndoRedoStacks();
    const QString before = saved(e);
    QTextCursor c = e.textCursor();
    c.setPosition(0);
    c.setPosition(5, QTextCursor::KeepAnchor);
    QVERIFY(mdselection::sortLines(c));
    const QString after = saved(e);
    QCOMPARE(after, QStringLiteral("- a\n- b\n- c\n\nfin\n\n"));
    e.undo();
    QCOMPARE(saved(e), before);
    QVERIFY(!e.document()->isUndoAvailable());
    e.redo();
    QCOMPARE(saved(e), after);
    // Ya ordenadas, no hay nada que deshacer.
    e.document()->clearUndoRedoStacks();
    c.setPosition(0);
    c.setPosition(5, QTextCursor::KeepAnchor);
    QVERIFY(mdselection::sortLines(c));
    QVERIFY(!e.document()->isUndoAvailable());
}

// Seleccionar líneas con Mayús+Abajo acaba al principio de la siguiente.
void TestSelectionText::sortLeavesTheNextLineAlone()
{
    QTextEdit e;
    mdrender::setMarkdownWithExtensions(&e, QStringLiteral("c\n\nb\n\na\n"));
    QTextCursor c = e.textCursor();
    c.setPosition(0);
    c.setPosition(4, QTextCursor::KeepAnchor);
    QVERIFY(mdselection::sortLines(c));
    QCOMPARE(saved(e), QStringLiteral("b\n\nc\n\na\n\n"));
}

void TestSelectionText::sortRefusesTables()
{
    QTextEdit e;
    mdrender::setMarkdownWithExtensions(&e, QStringLiteral("c\n\n|b|a|\n|-|-|\n|z|y|\n\na\n"));
    const QString before = saved(e);
    QTextCursor c = e.textCursor();
    c.select(QTextCursor::Document);
    QVERIFY(!mdselection::sortLines(c));
    QCOMPARE(saved(e), before);
}

// El orden alfabético y el diccionario dependen del idioma del sistema, y en un servidor suele ser «C».
int main(int argc, char *argv[])
{
    qputenv("LC_ALL", "en_US.UTF-8");
    QApplication app(argc, argv);
    TestSelectionText test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_selectiontext.moc"
