#include <QtTest>

#include <QAction>
#include <QElapsedTimer>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>

#include "datacheck.h"
#include "datalayout.h"
#include "editorstack.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

using mdformat::Check;

// Dar formato a JSON y XML, y compactarlos.
class TestPlainText : public QObject  // friend de MainWindow
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup() { QSettings().clear(); }

    void layout_data();
    void layout();
    void onlyBlanksChange();
    void hugeInputs();
    void samePlace();
    void supportedFormats();
    void inTheWindow();
    void refusesWrongData();

private:
    QString write(const QString &name, const QByteArray &bytes)
    {
        QFile f(m_dir.filePath(name));
        if (!f.open(QIODevice::WriteOnly))
            return {};
        f.write(bytes);
        return f.fileName();
    }
    QTemporaryDir m_dir;
};

void TestPlainText::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QSettings().clear();
}

void TestPlainText::layout_data()
{
    QTest::addColumn<bool>("json");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("pretty");
    QTest::addColumn<QString>("compact");
    const auto row = [](const char *name, bool json, const char *text, const char *pretty,
                        const char *compact) {
        QTest::newRow(name) << json << QString::fromUtf8(text) << QString::fromUtf8(pretty)
                            << QString::fromUtf8(compact);
    };

    row("json", true, "{\"b\":1,\"a\":[1, 2,{\"c\":null}]}",
        "{\n  \"b\": 1,\n  \"a\": [\n    1,\n    2,\n    {\n      \"c\": null\n    }\n  ]\n}",
        "{\"b\":1,\"a\":[1,2,{\"c\":null}]}");
    row("vacíos", true, "{\"a\":{ },\"b\":[\n]}\n", "{\n  \"a\": {},\n  \"b\": []\n}\n",
        "{\"a\":{},\"b\":[]}\n");
    row("cadenas intactas", true, "[\"a: {b,  c}\\\"  ]\",\"\\\\\", \"\\u00e1\\/\"]",
        "[\n  \"a: {b,  c}\\\"  ]\",\n  \"\\\\\",\n  \"\\u00e1\\/\"\n]",
        "[\"a: {b,  c}\\\"  ]\",\"\\\\\",\"\\u00e1\\/\"]");
    row("números y claves repetidas", true, "{\"n\":1.0e+2,\"n\":12345678901234567890}",
        "{\n  \"n\": 1.0e+2,\n  \"n\": 12345678901234567890\n}",
        "{\"n\":1.0e+2,\"n\":12345678901234567890}");
    row("valor suelto", true, " 3 ", "3", "3");

    row("xml", false, "<?xml version=\"1.0\"?><a><b x='1>2'  y=\"\"/><c>t &amp; u</c></a>\n",
        "<?xml version=\"1.0\"?>\n<a>\n  <b x='1>2'  y=\"\"/>\n  <c>t &amp; u</c>\n</a>\n",
        "<?xml version=\"1.0\"?><a><b x='1>2'  y=\"\"/><c>t &amp; u</c></a>\n");
    row("compactar", false, "<a>\n  <b>\n    <c/>\n  </b>\n</a>",
        "<a>\n  <b>\n    <c/>\n  </b>\n</a>", "<a><b><c/></b></a>");
    row("contenido mixto", false, "<a><p>uno <b><i>dos</i><u/></b>\n tres</p><q/></a>",
        "<a>\n  <p>uno <b><i>dos</i><u/></b>\n tres</p>\n  <q/>\n</a>",
        "<a><p>uno <b><i>dos</i><u/></b>\n tres</p><q/></a>");
    row("espacio entre elementos", false, "<a>\n<p><b>uno</b> <i>dos</i></p>\n<q/></a>",
        "<a>\n  <p><b>uno</b> <i>dos</i></p>\n  <q/>\n</a>",
        "<a><p><b>uno</b> <i>dos</i></p><q/></a>");
    row("comentario entre elementos", false, "<a><p><b>uno</b> <!-- c --> <i>dos</i></p><q/></a>",
        "<a>\n  <p><b>uno</b> <!-- c --> <i>dos</i></p>\n  <q/>\n</a>",
        "<a><p><b>uno</b> <!-- c --> <i>dos</i></p><q/></a>");
    row("instrucción entre elementos", false, "<a><p><b/><?x y?> <!-- c --><i/></p><q/></a>",
        "<a>\n  <p><b/><?x y?> <!-- c --><i/></p>\n  <q/>\n</a>",
        "<a><p><b/><?x y?> <!-- c --><i/></p><q/></a>");
    row("solo espacios", false, "<a>\n<b>  </b>\n<c>\n</c></a>",
        "<a>\n  <b>  </b>\n  <c>\n</c>\n</a>", "<a><b>  </b><c>\n</c></a>");
    row("espacio duro", false, "<a><b>\u00a0<c/></b></a>", "<a>\n  <b>\u00a0<c/></b>\n</a>",
        "<a><b>\u00a0<c/></b></a>");
    row("cdata", false, "<a><b><![CDATA[ <x> ]]><c/></b></a>",
        "<a>\n  <b><![CDATA[ <x> ]]><c/></b>\n</a>", "<a><b><![CDATA[ <x> ]]><c/></b></a>");
    row("xml:space", false, "<a><b xml:space=\"preserve\"><c/><d/></b></a>",
        "<a>\n  <b xml:space=\"preserve\"><c/><d/></b>\n</a>",
        "<a><b xml:space=\"preserve\"><c/><d/></b></a>");
    row("comentarios", false, "<a>\n<b/>   <!-- uno -->\n\n\n<!-- dos\n  tres --><c/><d><!-- x --></d>\n\n</a>",
        "<a>\n  <b/> <!-- uno -->\n\n  <!-- dos\n  tres -->\n  <c/>\n  <d><!-- x --></d>\n</a>",
        "<a><b/><!-- uno --><!-- dos\n  tres --><c/><d><!-- x --></d></a>");
    row("doctype", false,
        "<!DOCTYPE a [ <!-- it's > ] --> <!ENTITY e \"]>\"> <?p '> ?> ]><a><b/></a>",
        "<!DOCTYPE a [ <!-- it's > ] --> <!ENTITY e \"]>\"> <?p '> ?> ]>\n<a>\n  <b/>\n</a>",
        "<!DOCTYPE a [ <!-- it's > ] --> <!ENTITY e \"]>\"> <?p '> ?> ]><a><b/></a>");
    row("texto de un svg", false,
        "<svg xmlns=\"http://www.w3.org/2000/svg\"><g><path d=\"M0 0\"/></g>"
        "<text><tspan>a</tspan><tspan>b</tspan></text></svg>",
        "<svg xmlns=\"http://www.w3.org/2000/svg\">\n  <g>\n    <path d=\"M0 0\"/>\n  </g>\n"
        "  <text><tspan>a</tspan><tspan>b</tspan></text>\n</svg>",
        "<svg xmlns=\"http://www.w3.org/2000/svg\"><g><path d=\"M0 0\"/></g>"
        "<text><tspan>a</tspan><tspan>b</tspan></text></svg>");
    row("xhtml incrustado", false,
        "<a><p xmlns=\"http://www.w3.org/1999/xhtml\"><b>a</b><i>b</i></p></a>",
        "<a>\n  <p xmlns=\"http://www.w3.org/1999/xhtml\"><b>a</b><i>b</i></p>\n</a>",
        "<a><p xmlns=\"http://www.w3.org/1999/xhtml\"><b>a</b><i>b</i></p></a>");
    row("xhtml con prefijo", false,
        "<a xmlns:x=\"http://www.w3.org/1999/xhtml\"><x:p><x:b>a</x:b>\n<x:i>b</x:i></x:p><q/></a>",
        "<a xmlns:x=\"http://www.w3.org/1999/xhtml\">\n  <x:p><x:b>a</x:b>\n<x:i>b</x:i></x:p>\n  <q/>\n</a>",
        "<a xmlns:x=\"http://www.w3.org/1999/xhtml\"><x:p><x:b>a</x:b>\n<x:i>b</x:i></x:p><q/></a>");
    row("el prefijo acaba con su elemento", false,
        "<a xmlns:x='u'><x:p xmlns:x='http://www.w3.org/1999/xhtml'><x:b/><x:b/></x:p><x:c><x:d/><x:d/></x:c></a>",
        "<a xmlns:x='u'>\n  <x:p xmlns:x='http://www.w3.org/1999/xhtml'><x:b/><x:b/></x:p>\n"
        "  <x:c>\n    <x:d/>\n    <x:d/>\n  </x:c>\n</a>",
        "<a xmlns:x='u'><x:p xmlns:x='http://www.w3.org/1999/xhtml'><x:b/><x:b/></x:p><x:c><x:d/><x:d/></x:c></a>");
    row("xslt con xhtml heredado", false,
        "<s:s xmlns:s='http://www.w3.org/1999/XSL/Transform' xmlns='http://www.w3.org/1999/xhtml'><p><b/></p></s:s>",
        "<s:s xmlns:s='http://www.w3.org/1999/XSL/Transform' xmlns='http://www.w3.org/1999/xhtml'>\n"
        "  <p>\n    <b/>\n  </p>\n</s:s>",
        "<s:s xmlns:s='http://www.w3.org/1999/XSL/Transform' xmlns='http://www.w3.org/1999/xhtml'><p><b/></p></s:s>");
    row("xslt que genera xhtml", false,
        "<x:s xmlns:x=\"u\" xmlns=\"http://www.w3.org/1999/xhtml\"><x:t/></x:s>",
        "<x:s xmlns:x=\"u\" xmlns=\"http://www.w3.org/1999/xhtml\">\n  <x:t/>\n</x:s>",
        "<x:s xmlns:x=\"u\" xmlns=\"http://www.w3.org/1999/xhtml\"><x:t/></x:s>");
}

void TestPlainText::layout()
{
    QFETCH(bool, json);
    QFETCH(QString, text);
    QFETCH(QString, pretty);
    QFETCH(QString, compact);
    const Check kind = json ? Check::Json : Check::Xml;
    const QString unit = QStringLiteral("  ");
    QVERIFY(!mdcheck::check(text, kind));
    QCOMPARE(mdlayout::pretty(text, kind, unit).value_or(QString()), pretty);
    QCOMPARE(mdlayout::compact(text, kind), compact);
    // Repetirlo no cambia nada, y lo que sale sigue siendo correcto.
    QCOMPARE(mdlayout::pretty(pretty, kind, unit).value_or(QString()), pretty);
    QCOMPARE(mdlayout::compact(compact, kind), compact);
    QVERIFY(!mdcheck::check(pretty, kind));
    QVERIFY(!mdcheck::check(compact, kind));
}

// Con archivos de verdad: los que trae el propio programa.
void TestPlainText::onlyBlanksChange()
{
    static const QRegularExpression blanks(QStringLiteral("[ \\t\\r\\n]+"));
    QDir icons(QStringLiteral(SOURCE_DIR "/src/icons"));
    QStringList files;
    for (const QString &name : icons.entryList({QStringLiteral("*.svg")}))
        files << icons.filePath(name);
    files << QStringLiteral(SOURCE_DIR "/src/resources.qrc")
          << QStringLiteral(SOURCE_DIR "/translations/md-editor_de.ts");
    QVERIFY(files.size() > 2);
    for (const QString &path : std::as_const(files)) {
        QFile f(path);
        QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text), qPrintable(path));
        const QString text = QString::fromUtf8(f.readAll());
        const QString pretty =
            mdlayout::pretty(text, Check::Xml, QStringLiteral("    ")).value_or(QString());
        const QString compact = mdlayout::compact(text, Check::Xml);
        const auto bare = [](QString s) { return s.remove(blanks); };
        QVERIFY2(bare(pretty) == bare(text) && bare(compact) == bare(text), qPrintable(path));
        QVERIFY2(!mdcheck::check(pretty, Check::Xml) && !mdcheck::check(compact, Check::Xml),
                 qPrintable(path));
        QVERIFY2(compact.size() <= text.size(), qPrintable(path));
    }
}

void TestPlainText::hugeInputs()
{
    const QString unit = QStringLiteral("  ");
    QElapsedTimer spent;
    spent.start();
    const int levels = 20000;
    QVERIFY(!mdlayout::pretty(QString(levels, QLatin1Char('[')) + QString(levels, QLatin1Char(']')),
                              Check::Json, unit));
    const QString tags = QStringLiteral("<a>").repeated(levels) + QStringLiteral("<b/>")
                         + QStringLiteral("</a>").repeated(levels);
    QVERIFY(!mdlayout::pretty(tags, Check::Xml, unit));
    QCOMPARE(mdlayout::compact(tags, Check::Xml), tags);

    const QString many = QStringLiteral("<r>") + QStringLiteral("<a x=\"1\"><b>t</b></a>").repeated(20000)
                         + QStringLiteral("</r>");
    QCOMPARE(mdlayout::pretty(many, Check::Xml, unit)->count(QLatin1Char('\n')), 60001);
    QVERIFY2(spent.elapsed() < 10000, qPrintable(QString::number(spent.elapsed())));
}

void TestPlainText::samePlace()
{
    const QString from = QStringLiteral("{\"a\":1,\"b\":2}");
    const QString to = QStringLiteral("{\n  \"a\": 1,\n  \"b\": 2\n}");
    QCOMPARE(mdlayout::samePlace(from, 0, to), 0);
    QCOMPARE(mdlayout::samePlace(from, int(from.indexOf(QLatin1Char('b'))) + 1, to),
             int(to.indexOf(QLatin1Char('b'))) + 1);
    QCOMPARE(mdlayout::samePlace(from, int(from.size()), to), int(to.size()));
}

void TestPlainText::supportedFormats()
{
    for (const char *name : {"a.json", "a.xml", "a.xsd", "a.svg"})
        QVERIFY2(mdlayout::supports(mdformat::forPath(QLatin1String(name))), name);
    for (const char *name : {"a.md", "a.txt", "a.html", "a.xhtml", "a.yaml", "a.css", "a.java"})
        QVERIFY2(!mdlayout::supports(mdformat::forPath(QLatin1String(name))), name);
}

void TestPlainText::inTheWindow()
{
    MainWindow w;
    w.show();
    QVERIFY(!w.m_prettyAction->isEnabled());  // Markdown
    const QString original = QStringLiteral("{\"a\":[1],\"b\":\"x\u00a0y\"}");
    w.openPathInTab(write(QStringLiteral("a.json"), original.toUtf8()));
    QVERIFY(w.m_prettyAction->isEnabled() && w.m_compactAction->isEnabled());
    FocusEditor *e = w.m_stack->split()->sourceEditor();
    QTextCursor c = e->textCursor();
    c.setPosition(int(original.indexOf(QLatin1Char('b'))));
    e->setTextCursor(c);

    w.m_prettyAction->trigger();
    QCOMPARE(e->document()->blockCount(), 6);
    QCOMPARE(e->document()->characterAt(e->textCursor().position()), QLatin1Char('b'));
    QVERIFY(e->document()->toRawText().contains(QStringLiteral("x\u00a0y")));
    w.m_compactAction->trigger();
    QCOMPARE(e->document()->toRawText(), original);
    QCOMPARE(e->document()->characterAt(e->textCursor().position()), QLatin1Char('b'));
    // Cada orden es un paso de deshacer.
    e->undo();
    QCOMPARE(e->document()->blockCount(), 6);
    e->undo();
    QCOMPARE(e->document()->toRawText(), original);

    w.openPathInTab(write(QStringLiteral("a.yaml"), "a: 1\n"));
    QVERIFY(!w.m_prettyAction->isEnabled() && !w.m_compactAction->isEnabled());
}

void TestPlainText::refusesWrongData()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("mal.json"), "{\"a\":1,}"));
    FocusEditor *e = w.m_stack->split()->sourceEditor();
    QVERIFY(e->textCursor().atStart());
    w.m_prettyAction->trigger();
    QCOMPARE(e->toPlainText(), QStringLiteral("{\"a\":1,}"));
    QCOMPARE(e->textCursor().position(), 6);  // en la coma que sobra
    QVERIFY(!w.statusBar()->currentMessage().isEmpty());
}

QTEST_MAIN(TestPlainText)
#include "tst_datalayout.moc"
