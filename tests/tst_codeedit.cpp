#include <QtTest>

#include <QAction>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QTextDocument>

#include "codeedit.h"
#include "editorstack.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "sourcehighlighter.h"
#include "splitviewcontroller.h"

using mdformat::Syntax;

// Ayudas al escribir código. En los textos, `|` es el cursor y, si hay dos, la selección.
class TestPlainText : public QObject  // friend de MainWindow
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup() { QSettings().clear(); }

    void newLine_data();
    void newLine();
    void newLineInABlockItem();
    void indentUnit_data();
    void indentUnit();
    void indentAndUnindent_data();
    void indentAndUnindent();
    void repeatedIndentKeepsTheLine();
    void comment_data();
    void comment();
    void refusesNestedComments_data();
    void refusesNestedComments();
    void pairs_data();
    void pairs();
    void brackets_data();
    void brackets();
    void emptyScriptInXhtml();
    void oneUndoStep();
    void keysInTheWindow();
    void proseIsLeftAlone();
    void commentActionFollowsTheFormat();

private:
    // Documento con el cursor puesto donde digan las marcas.
    struct Doc {
        explicit Doc(QString marked)
        {
            const int a = int(marked.indexOf(QLatin1Char('|')));
            marked.remove(a, 1);
            int b = int(marked.indexOf(QLatin1Char('|')));
            if (b >= 0)
                marked.remove(b, 1);
            else
                b = a;
            text.setPlainText(marked);
            cursor = QTextCursor(&text);
            cursor.setPosition(a);
            cursor.setPosition(b, QTextCursor::KeepAnchor);
        }
        QString marked() const
        {
            QString s = text.toPlainText();
            s.insert(cursor.selectionEnd(), QLatin1Char('|'));
            if (cursor.hasSelection())
                s.insert(cursor.selectionStart(), QLatin1Char('|'));
            return s;
        }
        QTextDocument text;
        QTextCursor cursor;
    };
    QString write(const QString &name, const QByteArray &bytes) const;
    QTemporaryDir m_dir;
};

void TestPlainText::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());
}

QString TestPlainText::write(const QString &name, const QByteArray &bytes) const
{
    const QString path = m_dir.filePath(name);
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() ? path : QString();
}

void TestPlainText::newLine_data()
{
    QTest::addColumn<Syntax>("syntax");
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("after");
    const auto row = [](const char *name, Syntax s, const char *before, const char *after) {
        QTest::newRow(name) << s << QString::fromUtf8(before) << QString::fromUtf8(after);
    };
    row("conserva", Syntax::Json, "  \"a\": 1,|", "  \"a\": 1,\n  |");
    row("desconocido", Syntax::None, "\tx = {|", "\tx = {\n\t|");
    row("xml", Syntax::Xml, "    <a/>|", "    <a/>\n    |");
    row("llave", Syntax::Json, "  {|", "  {\n    |");
    row("llave cerrada", Syntax::Json, "  {|}", "  {\n    |\n  }");
    row("corchete con espacios", Syntax::Json, "[| ]", "[\n  |\n]");
    row("en cadena", Syntax::Json, "\"a {|", "\"a {\n|");
    row("css", Syntax::Css, "a {|}", "a {\n  |\n}");
    row("css: por id", Syntax::Css, "#menu {|}", "#menu {\n  |\n}");
    row("comentario de ini", Syntax::Ini, "# a [|", "# a [\n|");
    row("sección de ini", Syntax::Ini, "[uno]|", "[uno]\n|");
    row("lista de toml", Syntax::Ini, "a = [|", "a = [\n  |");
    row("parte la línea", Syntax::Json, "  1,|2", "  1,\n  |2");
    row("en la sangría", Syntax::Json, "  |  1", "  \n  |  1");
    row("con selección", Syntax::Json, "  a|b|c", "  a\n  |c");
    row("yaml: clave", Syntax::Yaml, "a:|", "a:\n  |");
    row("yaml: valor", Syntax::Yaml, "  a: 1|", "  a: 1\n  |");
    row("yaml: bloque", Syntax::Yaml, "a: >-|", "a: >-\n  |");
    row("yaml: comentario", Syntax::Yaml, "  # nota:|", "  # nota:\n  |");
    row("yaml: lista", Syntax::Yaml, "  - uno|", "  - uno\n  - |");
    row("yaml: lista anidada", Syntax::Yaml, "- - uno|", "- - uno\n  - |");
    row("yaml: lista de claves", Syntax::Yaml, "- a: 1|", "- a: 1\n  |");
    row("yaml: elemento que abre", Syntax::Yaml, "- a:|", "- a:\n    |");
    row("yaml: elemento vacío", Syntax::Yaml, "- uno\n- |", "- uno\n|");
    row("yaml: elemento de texto plegado", Syntax::Yaml, "- >-|", "- >-\n    |");
    row("yaml: acaba en >", Syntax::Yaml, "- echo a >|", "- echo a >\n- |");
    row("yaml: clave con #", Syntax::Yaml, "- c#: 1|", "- c#: 1\n  |");
    row("yaml: url", Syntax::Yaml, "- http://x|", "- http://x\n- |");
    row("yaml: separador", Syntax::Yaml, "---|", "---\n|");
    row("yaml: llave", Syntax::Yaml, "a: {|}", "a: {\n  |\n}");
}

void TestPlainText::newLine()
{
    QFETCH(Syntax, syntax);
    QFETCH(QString, before);
    Doc d(before);
    mdcode::newLine(d.cursor, syntax, QStringLiteral("  "));
    QTEST(d.marked(), "after");
}

// Aparte: el «|» de YAML es también la marca del cursor.
void TestPlainText::newLineInABlockItem()
{
    QTextDocument text(QStringLiteral("a:\n  - |"));
    QTextCursor cursor(&text);
    cursor.movePosition(QTextCursor::End);
    mdcode::newLine(cursor, Syntax::Yaml, QStringLiteral("  "));
    QCOMPARE(text.toPlainText(), QStringLiteral("a:\n  - |\n      "));
}

void TestPlainText::indentUnit_data()
{
    QTest::addColumn<Syntax>("syntax");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("unit");
    const QString two(2, QLatin1Char(' '));
    const QString four(4, QLatin1Char(' '));
    const QString tab(QLatin1Char('\t'));
    QTest::newRow("vacío") << Syntax::Json << QString() << two;
    QTest::newRow("cuatro") << Syntax::Json << QStringLiteral("{\n    a\n        b\n}") << four;
    QTest::newRow("tabuladores") << Syntax::Xml << QStringLiteral("<a>\n\t<b/>\n</a>") << tab;
    QTest::newRow("yaml nunca") << Syntax::Yaml << QStringLiteral("a:\n\tb: 1\n") << two;
    QTest::newRow("tsv") << Syntax::None << QStringLiteral("a\tb\n1\t2") << tab;
    QTest::newRow("python") << Syntax::None << QStringLiteral("def f():\n    pass\n") << four;
    QTest::newRow("comentario css") << Syntax::Css << QStringLiteral("/*\n * a\n */") << two;
}

void TestPlainText::indentUnit()
{
    QFETCH(Syntax, syntax);
    QFETCH(QString, text);
    const QTextDocument doc(text);
    QTEST(mdcode::indentUnit(&doc, syntax), "unit");
}

void TestPlainText::indentAndUnindent_data()
{
    QTest::addColumn<bool>("more");
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("after");
    const auto row = [](const char *name, bool more, const char *before, const char *after) {
        QTest::newRow(name) << more << QString::fromUtf8(before) << QString::fromUtf8(after);
    };
    row("hasta el tope", true, "a|", "a |");
    row("en el tope", true, "ab|c", "ab  |c");
    row("varias", true, "|a\n\nb|\nc", "  |a\n\n  b|\nc");
    row("sin la última", true, "|a\n|b", "  |a\n|b");
    row("trozo de línea", true, "ab|c|d", "ab  |d");
    row("quita", false, "    a|", "  a|");
    row("quita lo que haya", false, " a|", "a|");
    row("quita un tabulador", false, "\t\ta|", "\ta|");
    row("nada que quitar", false, "a|", "a|");
    row("quita a varias", false, "|  a\n    b|", "|a\n  b|");
    // Pasa de línea aunque no toque la siguiente: sangrar, no sustituir por un tabulador.
    row("de media línea a la siguiente", true, "a|b\n|c", "  a|b\n|c");
}

void TestPlainText::indentAndUnindent()
{
    QFETCH(bool, more);
    QFETCH(QString, before);
    Doc d(before);
    if (more)
        mdcode::indent(d.cursor, QStringLiteral("  "));
    else
        mdcode::unindent(d.cursor, QStringLiteral("  "));
    QTEST(d.marked(), "after");
}

void TestPlainText::repeatedIndentKeepsTheLine()
{
    // Tras sangrar una línea entera, la selección ya no empieza en la columna 0: el
    // segundo tabulador no puede sustituirla.
    Doc d(QStringLiteral("|abc|"));
    mdcode::indent(d.cursor, QStringLiteral("  "));
    mdcode::indent(d.cursor, QStringLiteral("  "));
    QCOMPARE(d.text.toPlainText(), QStringLiteral("    abc"));
}

void TestPlainText::comment_data()
{
    QTest::addColumn<Syntax>("syntax");
    QTest::addColumn<QString>("suffix");
    QTest::addColumn<QString>("plain");
    QTest::addColumn<QString>("commented");
    QTest::newRow("yaml") << Syntax::Yaml << QString() << "  a: |1" << "  # a: |1";
    QTest::newRow("varias, con hueco") << Syntax::Yaml << QString()
                                       << "|a:\n\n  b: 1|" << "# |a:\n\n#   b: 1|";
    QTest::newRow("toml") << Syntax::Ini << "toml" << "a|" << "# a|";
    QTest::newRow("ini") << Syntax::Ini << "INI" << "a|" << "; a|";
    QTest::newRow("css") << Syntax::Css << QString() << "  a|b: c;" << "  /* a|b: c; */";
    QTest::newRow("xml") << Syntax::Xml << QString() << "|<a>\n</a>|" << "<!-- |<a>\n</a>| -->";
    QTest::newRow("html con --") << Syntax::Html << QString() << "<a class=\"b--c|\">"
                                 << "<!-- <a class=\"b--c|\"> -->";
}

void TestPlainText::comment()
{
    QFETCH(Syntax, syntax);
    QFETCH(QString, suffix);
    QFETCH(QString, plain);
    QFETCH(QString, commented);
    const mdcode::Comment style = mdcode::commentFor(syntax, suffix);
    Doc d(plain);
    const QString original = d.text.toPlainText();
    QVERIFY(mdcode::toggleComment(d.cursor, style));
    QCOMPARE(d.text.toPlainText(), commented.remove(QLatin1Char('|')));
    QVERIFY(mdcode::toggleComment(d.cursor, style));  // y vuelta
    QCOMPARE(d.text.toPlainText(), original);
}

void TestPlainText::refusesNestedComments_data()
{
    QTest::addColumn<Syntax>("syntax");
    QTest::addColumn<QString>("text");
    QTest::newRow("dentro") << Syntax::Css << QStringLiteral("|a /* b */ c|");
    QTest::newRow("dos") << Syntax::Css << QStringLiteral("|/* a */ b /* c */|");
    QTest::newRow("-- en xml") << Syntax::Xml << QStringLiteral("<a b=\"--\"/>|");
    QTest::newRow("json") << Syntax::Json << QStringLiteral("1|");
}

void TestPlainText::refusesNestedComments()
{
    QFETCH(Syntax, syntax);
    QFETCH(QString, text);
    Doc d(text);
    QVERIFY(!mdcode::toggleComment(d.cursor, mdcode::commentFor(syntax, QString())));
    QCOMPARE(d.marked(), text);
}

void TestPlainText::pairs_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QChar>("typed");
    QTest::addColumn<QString>("after");  // vacío: se escribe sin más
    const auto row = [](const char *name, const char *before, char typed, const char *after) {
        QTest::newRow(name) << QString::fromUtf8(before) << QChar(QLatin1Char(typed))
                            << QString::fromUtf8(after);
    };
    row("llave", "|", '{', "{|}");
    row("salta el cierre", "{|}", '}', "{}|");
    row("comillas", "a: |", '"', "a: \"|\"");
    row("salta las comillas", "\"a|\"", '"', "\"a\"|");
    row("cierra una cadena", "\"a |", '"', "");
    row("escapadas", "\"a\\|\"", '"', "");
    row("pegadas a palabra", "5|", '"', "");
    row("llave en una cadena", "\"a |\"", '{', "");
    row("envuelve", "|ab|", '"', "\"|ab|\"");
    row("apóstrofo", "|", '\'', "");
}

void TestPlainText::pairs()
{
    QFETCH(QString, before);
    QFETCH(QChar, typed);
    QFETCH(QString, after);
    Doc d(before);
    QCOMPARE(mdcode::typePair(d.cursor, typed), !after.isEmpty());
    QCOMPARE(d.marked(), after.isEmpty() ? before : after);
}

void TestPlainText::brackets_data()
{
    QTest::addColumn<Syntax>("syntax");
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::newRow("delante") << Syntax::Json << QStringLiteral("|{[]}") << 0 << 3;
    QTest::newRow("detrás") << Syntax::Json << QStringLiteral("{[]}|") << 3 << 0;
    QTest::newRow("otra línea") << Syntax::Json << QStringLiteral("{\n [1]\n|}") << 7 << 0;
    QTest::newRow("salta cadenas") << Syntax::Json << QStringLiteral("|[\"]\", 1]") << 0 << 7;
    QTest::newRow("y claves") << Syntax::Json << QStringLiteral("|{\"}\": 1}") << 0 << 7;
    QTest::newRow("en una cadena") << Syntax::Json << QStringLiteral("[\"|{}\"]") << -1 << -1;
    QTest::newRow("comentario") << Syntax::Css << QStringLiteral("a |{/*\n}\n*/}") << 2 << 10;
    QTest::newRow("sin pareja") << Syntax::Json << QStringLiteral("|{[]") << -1 << -1;
    QTest::newRow("sin signo") << Syntax::Json << QStringLiteral("{ | }") << -1 << -1;
    QTest::newRow("desconocido") << Syntax::None << QStringLiteral("f|(x)") << 1 << 3;
}

void TestPlainText::brackets()
{
    QFETCH(Syntax, syntax);
    QFETCH(QString, text);
    QFETCH(int, from);
    QFETCH(int, to);
    Doc d(text);
    SourceHighlighter highlighter(&d.text);
    highlighter.attach(&d.text, syntax);
    highlighter.rehighlight();
    const auto pair = mdcode::matchingBrackets(&d.text, d.cursor.position(), syntax);
    QCOMPARE(pair.has_value(), from >= 0);
    if (pair) {
        QCOMPARE(pair->first, from);
        QCOMPARE(pair->second, to);
    }
}

// En XHTML un `<script/>` está vacío; en HTML, la barra no cuenta.
void TestPlainText::emptyScriptInXhtml()
{
    const auto colouredAfter = [](const QString &file) {
        const Syntax syntax = mdformat::forPath(file).syntax;
        QList<mdsyntax::Token> tokens;
        const int state = SourceHighlighter::scan(syntax, QStringLiteral("<script src=\"x\"/>"), -1, &tokens);
        tokens.clear();
        SourceHighlighter::scan(syntax, QStringLiteral("<b>t</b>"), state, &tokens);
        return !tokens.isEmpty();
    };
    QVERIFY(colouredAfter(QStringLiteral("a.xhtml")));
    QVERIFY(!colouredAfter(QStringLiteral("a.html")));
}

void TestPlainText::oneUndoStep()
{
    Doc d(QStringLiteral("|a\nb\nc|"));
    mdcode::indent(d.cursor, QStringLiteral("  "));
    d.text.undo();
    QCOMPARE(d.text.toPlainText(), QStringLiteral("a\nb\nc"));
    QVERIFY(!d.text.isUndoAvailable());
}

void TestPlainText::keysInTheWindow()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("a.json"), ""));
    FocusEditor *e = w.m_stack->split()->sourceEditor();
    QTest::keyClicks(e, QStringLiteral("{"));
    QTest::keyClick(e, Qt::Key_Return);
    QTest::keyClicks(e, QStringLiteral("\"a\": ["));
    QTest::keyClick(e, Qt::Key_Return);
    QTest::keyClicks(e, QStringLiteral("1"));
    QCOMPARE(e->toPlainText(), QStringLiteral("{\n  \"a\": [\n    1\n  ]\n}"));

    // La pareja se marca al tocar un signo.
    e->moveCursor(QTextCursor::Start);
    QCOMPARE(e->extraSelections().size(), 2);
    QCOMPARE(e->extraSelections().constLast().cursor.selectedText(), QStringLiteral("}"));

    e->selectAll();
    QTest::keyClick(e, Qt::Key_Tab);
    QVERIFY(e->toPlainText().startsWith(QStringLiteral("  {\n    \"a\"")));
    QTest::keyClick(e, Qt::Key_Backtab, Qt::ShiftModifier);
    QCOMPARE(e->toPlainText(), QStringLiteral("{\n  \"a\": [\n    1\n  ]\n}"));
    QVERIFY(w.m_stack->split()->activeEditor() == e);
    e->document()->setPlainText(QString());
}

void TestPlainText::proseIsLeftAlone()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("a.txt"), ""));
    FocusEditor *e = w.m_stack->split()->sourceEditor();
    QTest::keyClicks(e, QStringLiteral("  {"));
    QTest::keyClick(e, Qt::Key_Return);
    QTest::keyClick(e, Qt::Key_Tab);
    QCOMPARE(e->toPlainText(), QStringLiteral("  {\n\t"));
    QVERIFY(e->extraSelections().isEmpty());
    e->document()->setPlainText(QString());
}

void TestPlainText::commentActionFollowsTheFormat()
{
    MainWindow w;
    w.show();
    QVERIFY(!w.m_commentAction->isEnabled());  // Markdown
    w.openPathInTab(write(QStringLiteral("b.json"), "{}\n"));
    QVERIFY(!w.m_commentAction->isEnabled());  // JSON no tiene comentarios
    w.openPathInTab(write(QStringLiteral("b.ini"), "a=1\n"));
    QVERIFY(w.m_commentAction->isEnabled());
    FocusEditor *e = w.m_stack->split()->sourceEditor();
    w.m_commentAction->trigger();
    QCOMPARE(e->toPlainText(), QStringLiteral("; a=1\n"));
    w.m_commentAction->trigger();
    QCOMPARE(e->toPlainText(), QStringLiteral("a=1\n"));
    w.openPathInTab(write(QStringLiteral("b.txt"), "a\n"));
    QVERIFY(!w.m_commentAction->isEnabled());
}

QTEST_MAIN(TestPlainText)
#include "tst_codeedit.moc"
