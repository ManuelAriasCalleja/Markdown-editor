#include <QtTest>

#include <QElapsedTimer>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeWidget>

#include "dataoutline.h"
#include "editorstack.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "outlinepanel.h"
#include "splitviewcontroller.h"

using mdformat::Syntax;

// Esquema de los archivos de datos.
class TestPlainText : public QObject  // friend de MainWindow
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup() { QSettings().clear(); }

    void outline_data();
    void outline();
    void longNames();
    void places();
    void neverJumpsLevels();
    void tooMany();
    void hugeInputs();
    void supportedFormats();
    void inTheWindow();
    void foldingSurvivesTyping();
    void hiddenPanelCatchesUp();

private:
    // «nivel·texto», una entrada por línea y con dos espacios por nivel.
    static QString drawn(const mddataoutline::Result &r)
    {
        QStringList lines;
        for (const OutlineHeading &h : r.items)
            lines << QString(qsizetype(h.level - 1) * 2, QLatin1Char(' ')) + h.text;
        return lines.join(QLatin1Char('\n'));
    }
    QString write(const QString &name, const QByteArray &bytes)
    {
        QFile f(m_dir.filePath(name));
        if (!f.open(QIODevice::WriteOnly))
            return {};
        f.write(bytes);
        return f.fileName();
    }
    static QTreeWidget *tree(MainWindow &w) { return w.m_outline->findChild<QTreeWidget *>(); }
    QTemporaryDir m_dir;
};

void TestPlainText::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QSettings().clear();
}

void TestPlainText::outline_data()
{
    QTest::addColumn<Syntax>("syntax");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char *name, Syntax syntax, const char *text, const char *expected) {
        QTest::newRow(name) << syntax << QString::fromUtf8(text) << QString::fromUtf8(expected);
    };

    row("json", Syntax::Json,
        "{\"a\": 1, \"b\": {\"c\": [1, 2], \"d\\\"x\": {}}, \"e\": \"{no}\"}",
        "a\nb\n  c\n  d\\\"x\ne");
    row("json, lista", Syntax::Json,
        "{\"l\": [1, {\"t\": \"El Quijote\", \"u\": 2}, [ {\"id\": 7} ], {}]}",
        "l\n  [1] · El Quijote\n    t\n    u\n  [2]\n    [0] · 7\n      id\n  [3]");
    row("json, raíz lista", Syntax::Json, "[{\"o\": {\"p\": 1}, \"q\": true}]",
        "[0] · true\n  o\n    p\n  q");
    row("json a medias", Syntax::Json, "{\"a\": {\"b\": 1,, \"c\n \"d\": 2}, ] \"e\": [", "a\n  b\n  c\n  d\ne");
    row("json sin una coma", Syntax::Json, "{\"a\": 1\n\"b\": \"x\" \"c\" : 2}", "a\nb\nc");

    row("xml", Syntax::Xml,
        "<?xml version='1.0'?><!DOCTYPE r [<!ELEMENT r (a)>]>\n<r><!-- <no/> --><a id=\"1\" name='x'/>"
        "<b name='n>1'><![CDATA[<no>]]></b></r>",
        "r\n  a · 1\n  b · n>1");
    row("xml, primer hijo", Syntax::Xml,
        "<r><libro><titulo>La\n Regenta</titulo><a>x</a></libro><libro><v><w/></v></libro></r>",
        "r\n  libro · La Regenta\n    titulo\n    a\n  libro\n    v\n      w");
    row("xml a medias", Syntax::Xml, "<r><a><b></a></c><d x=\"1\" <e/></r><f", "r\n  a\n    b\n  d\n    e\nf");

    row("yaml", Syntax::Yaml,
        "# no: 1\na: 1\nb:\n  c: x # y: 2\n  \"d e\": 2\n\n# z\n  f:\n    g: 1\nh: http://x:80\n",
        "a\nb\n  c\n  d e\n  f\n    g\nh");
    row("yaml, listas", Syntax::Yaml,
        "l:\n- uno\n- t: 'El Quijote'  # c\n  u: 2\n-\n  v: 3\nm:\n  - - w: 1\n    - 2\n  - x: {y: 1}\n",
        "l\n  [1] · El Quijote\n    t\n    u\n  [2] · 3\n    v\nm\n  [0]\n    [0] · 1\n      w\n  [1]\n    x");
    row("yaml, textos", Syntax::Yaml,
        "a: |\n  no: 1\n  - no: 2\n\n  no: 3\nb: \"x\n  no: 4\"\nc: 5\n", "a\nb\nc");
    row("yaml, claves con signos", Syntax::Yaml,
        "paths:\n  /users:\n    get: 1\n  /users/{id}:\n    delete: 1\nc#: 1\n${{ if x }}:\n  z: 1\na, b[0]: 1\n",
        "paths\n  /users\n    get\n  /users/{id}\n    delete\nc#\n${{ if x }}\n  z\na, b[0]");
    row("yaml, documentos", Syntax::Yaml, "a:\n  b: 1\n---\n  c: 2\n", "a\n  b\nc");

    row("toml", Syntax::Ini,
        "t = 1\n[a]\nx.y = 2 # z\n[a.b]\n\"k 1\" = '''\nno = 1\n[no]\n'''\n[ab]\n[[p]]\nn = \"uno\"\nm = 1\n[[p]]\nn = \"dos\"\n",
        "t\na\n  x.y\n  a.b\n    k 1\nab\np · uno\n  n\n  m\np · dos\n  n");
    row("toml, lista de varias líneas", Syntax::Ini,
        "a = [\n  [1, 2],\n  [3, 4]\n]\nb = [\n  { c = 1 },\n  \"]\", # ]\n]\nd = 1\n", "a\nb\nd");
    row("toml, lista sin cerrar", Syntax::Ini, "a = [\n  1,\n[s]\nb = 1\n", "a\ns\n  b");
    row("ini con corchetes", Syntax::Ini,
        "[a]\nformato=[%H:%M\notra=1\nmas=2\n[b] ; [c]\nName[es]=x\nuser[www] = www\n", "a\n  formato\n  otra\n  mas\nb\n  Name[es]\n  user[www]");
    row("toml, tabla en línea partida", Syntax::Ini, "a = [\n  {\n    c = 1\n  }\n]\nb = 1\n", "a\nb");
    row("toml, horas en una lista", Syntax::Ini,
        "[a]\nh = [\n08:30:00,\n1979-05-27 07:32:00\n]\ny = 2\n[b]\n", "a\n  h\n  y\nb");
    row("ini", Syntax::Ini, "; c\n[remote \"origin\"]\n\turl = x\n[vacía]\n", "remote \"origin\"\n  url\nvacía");

    for (const auto &[name, syntax] : {std::pair("json", Syntax::Json), std::pair("xml", Syntax::Xml),
                                       std::pair("yaml", Syntax::Yaml), std::pair("ini", Syntax::Ini)})
        QTest::addRow("vacío, %s", name) << syntax << QString() << QString();
}

void TestPlainText::outline()
{
    QFETCH(Syntax, syntax);
    QFETCH(QString, text);
    QFETCH(QString, expected);
    const auto result = mddataoutline::outlineOf(text, syntax);
    QCOMPARE(drawn(result), expected);
    QVERIFY(!result.partial);
}

// Ni una clave larga desaparece, ni al recortarla queda medio emoji.
void TestPlainText::longNames()
{
    const QString key = QString(210, QLatin1Char('k'));
    const QString emoji = QString(59, QLatin1Char('a')) + QString::fromUtf8("😀b");
    const QString kept = QString(59, QLatin1Char('a')) + QChar(0x2026);
    for (const auto &[syntax, text] :
         {std::pair(Syntax::Yaml, QStringLiteral("%1:\n  b: 1\n%2: 1")),
          std::pair(Syntax::Ini, QStringLiteral("[%1]\nb=1\n[%2]"))}) {
        const auto items = mddataoutline::outlineOf(text.arg(key, emoji), syntax).items;
        QCOMPARE(items.size(), 3);
        QCOMPARE(items.at(0).text, key.left(60) + QChar(0x2026));
        QCOMPARE(items.at(1).level, 2);
        QCOMPARE(items.at(2).text, kept);
    }
    const QString json = QStringLiteral("[{\"%1\": \"%1\"}]").arg(emoji);
    QCOMPARE(drawn(mddataoutline::outlineOf(json, Syntax::Json)),
             QStringLiteral("[0] · %1\n  %1").arg(kept));
}

// Cada entrada lleva a donde está escrita.
void TestPlainText::places()
{
    const auto check = [](const char *text, Syntax syntax, const QStringList &starts) {
        const QStringList lines = QString::fromUtf8(text).split(QLatin1Char('\n'));
        const auto items = mddataoutline::outlineOf(QString::fromUtf8(text), syntax).items;
        QCOMPARE(items.size(), starts.size());
        for (qsizetype i = 0; i < items.size(); ++i)
            QVERIFY2(lines.at(items.at(i).blockNumber).mid(items.at(i).column).startsWith(starts.at(i)),
                     qPrintable(starts.at(i)));
    };
    check("{\"a\": 1,\n  \"b\": [ {\"c\": 1}] }", Syntax::Json,
          {QStringLiteral("\"a"), QStringLiteral("\"b"), QStringLiteral("{\"c"), QStringLiteral("\"c")});
    check("<a>\n <b/><c/></a>", Syntax::Xml,
          {QStringLiteral("<a"), QStringLiteral("<b"), QStringLiteral("<c")});
    check("a:\n  -\n    b: 1\n  - c: 1", Syntax::Yaml,
          {QStringLiteral("a"), QStringLiteral("-"), QStringLiteral("b"), QStringLiteral("- c"),
           QStringLiteral("c")});
    check("[s]\n  k = 1", Syntax::Ini, {QStringLiteral("[s"), QStringLiteral("k")});
}

// Con texto cortado por cualquier sitio, como mientras se escribe.
void TestPlainText::neverJumpsLevels()
{
    const QList<std::pair<Syntax, QString>> samples = {
        {Syntax::Json, QStringLiteral("{\"a\": [{\"b\\\"\": {\"c\": [1, \"x\", {}]}}, 2], \"d\": null}")},
        {Syntax::Xml, QStringLiteral("<?x?><!-- - --><a b='>'><c><![CDATA[<]]></c><d id=\"1\"/>t</a>")},
        {Syntax::Yaml, QStringLiteral("a:\n - b: \"x\n   y\"\n   c: |\n    t\n - - d: 1\n---\ne: [1]")},
        {Syntax::Ini, QStringLiteral("a = [\n 1]\n[b.c]\nd = \"\"\"\nx\"\"\"\n[[e]]\nf='g' # h")}};
    for (const auto &[syntax, text] : samples) {
        const int lines = int(text.count(QLatin1Char('\n'))) + 1;
        for (qsizetype from = 0; from < text.size(); ++from) {
            for (qsizetype size = 0; from + size <= text.size(); ++size) {
                int previous = 0;
                for (const OutlineHeading &h :
                     mddataoutline::outlineOf(text.mid(from, size), syntax).items) {
                    QVERIFY(h.level >= 1 && h.level <= previous + 1);
                    QVERIFY(h.blockNumber >= 0 && h.blockNumber < lines && h.column >= 0);
                    previous = h.level;
                }
            }
        }
    }
}

void TestPlainText::tooMany()
{
    // 3000 de primer nivel y 6000 de segundo: se quedan los primeros enteros.
    const QString text = QLatin1Char('[') + QStringLiteral("{\"a\":1,\"b\":2},").repeated(3000)
                         + QLatin1Char(']');
    const auto result = mddataoutline::outlineOf(text, Syntax::Json);
    QVERIFY(result.partial);
    QCOMPARE(result.items.size(), 3000);
    QCOMPARE(result.items.constLast().text, QStringLiteral("[2999] · 1"));
    const auto flat = mddataoutline::outlineOf(QStringLiteral("a: 1\n").repeated(9000), Syntax::Yaml);
    QVERIFY(flat.partial);
    QCOMPARE(flat.items.size(), mddataoutline::kMaxItems);
}

void TestPlainText::hugeInputs()
{
    QElapsedTimer spent;
    spent.start();
    const int n = 50000;
    for (const QString &text : {QString(n, QLatin1Char('[')), QStringLiteral("{\"a\":").repeated(n)})
        QVERIFY(mddataoutline::outlineOf(text, Syntax::Json).partial);
    QVERIFY(mddataoutline::outlineOf(QStringLiteral("<a>").repeated(n) + QStringLiteral("</b>").repeated(n),
                                     Syntax::Xml).partial);
    QVERIFY(mddataoutline::outlineOf(QStringLiteral("- ").repeated(n) + QStringLiteral("a: 1"),
                                     Syntax::Yaml).partial);
    mddataoutline::outlineOf(QStringLiteral("a=[").repeated(n), Syntax::Ini);
    mddataoutline::outlineOf(QStringLiteral("[a.a]\n").repeated(n), Syntax::Ini);
    QVERIFY2(spent.elapsed() < 10000, qPrintable(QString::number(spent.elapsed())));
}

void TestPlainText::supportedFormats()
{
    for (const char *name : {"a.json", "a.xml", "a.svg", "a.yaml", "a.toml", "a.ini"})
        QVERIFY2(mddataoutline::supports(mdformat::forPath(QLatin1String(name)).syntax), name);
    for (const char *name : {"a.md", "a.txt", "a.html", "a.css", "a.dtd", "a.java"})
        QVERIFY2(!mddataoutline::supports(mdformat::forPath(QLatin1String(name)).syntax), name);
}

void TestPlainText::inTheWindow()
{
    MainWindow w;
    w.show();
    w.m_outline->show();
    w.openPathInTab(write(QStringLiteral("a.json"), "{\"a\": {\"b\": 1}, \"c\": 2}"));
    QTreeWidget *t = tree(w);
    QVERIFY(w.m_outline->isEnabled());
    QCOMPARE(t->topLevelItemCount(), 2);
    QVERIFY(!t->dragEnabled());

    // Lleva a la clave aunque todo esté en una línea.
    FocusEditor *e = w.m_stack->split()->sourceEditor();
    emit t->itemActivated(t->topLevelItem(0)->child(0), 0);
    QCOMPARE(e->textCursor().position(), 7);

    // Sigue a lo que se escribe.
    e->moveCursor(QTextCursor::Start);
    e->moveCursor(QTextCursor::Right);
    e->insertPlainText(QStringLiteral("\"nueva\": 0, "));
    QTRY_COMPARE(t->topLevelItemCount(), 3);

    // Y a la pestaña: sin esquema en CSS, encabezados en Markdown.
    w.openPathInTab(write(QStringLiteral("a.css"), "a { b: c }"));
    QVERIFY(!w.m_outline->isEnabled());
    QVERIFY(!t->topLevelItem(0)->data(0, Qt::UserRole).isValid());
    w.openPathInTab(write(QStringLiteral("a.md"), "# Uno\n\n## Dos\n"));
    QVERIFY(w.m_outline->isEnabled() && t->dragEnabled());
    QCOMPARE(t->topLevelItem(0)->text(0), QStringLiteral("Uno"));
    w.openPathInTab(m_dir.filePath(QStringLiteral("a.json")));
    QCOMPARE(t->topLevelItemCount(), 3);
    e->document()->setPlainText(QString());
}

void TestPlainText::foldingSurvivesTyping()
{
    OutlinePanel panel;
    auto *t = panel.findChild<QTreeWidget *>();
    const auto show = [&](const char *text) {
        panel.rebuild(mddataoutline::outlineOf(QString::fromUtf8(text), Syntax::Xml));
    };
    show("<r><l><t>Uno</t><u><v/></u></l><l><t>Dos</t><u><v/></u></l></r>");
    QTreeWidgetItem *root = t->topLevelItem(0);
    QVERIFY(root->isExpanded());
    QVERIFY(!root->child(0)->isExpanded() && !root->child(1)->isExpanded());
    root->child(1)->setExpanded(true);
    // Los dos se llaman igual: solo se abre el que se abrió, aunque cambie su texto.
    show("<r><l><t>Uno</t><u><v/></u></l><l><t>Dos y medio</t><u><v/></u></l></r>");
    root = t->topLevelItem(0);
    QVERIFY(root->isExpanded());
    QVERIFY(!root->child(0)->isExpanded() && root->child(1)->isExpanded());
    root->setExpanded(false);
    show("<r><l><t>Uno</t></l></r>");
    QVERIFY(!t->topLevelItem(0)->isExpanded());

    const QList<QToolButton *> buttons = panel.findChildren<QToolButton *>();
    for (QToolButton *b : buttons)
        if (b->text() == QStringLiteral("⊞"))
            b->click();
    QVERIFY(t->topLevelItem(0)->isExpanded() && t->topLevelItem(0)->child(0)->isExpanded());
    for (QToolButton *b : buttons)
        if (b->text() == QStringLiteral("⊟"))
            b->click();
    QVERIFY(!t->topLevelItem(0)->isExpanded() && !t->topLevelItem(0)->child(0)->isExpanded());
}

void TestPlainText::hiddenPanelCatchesUp()
{
    MainWindow w;
    w.show();
    w.m_outline->hide();
    w.openPathInTab(write(QStringLiteral("b.yaml"), "a: 1\nb: 2\n"));
    w.m_outline->show();
    QCOMPARE(tree(w)->topLevelItemCount(), 2);
    QCOMPARE(tree(w)->topLevelItem(1)->text(0), QStringLiteral("b"));
}

QTEST_MAIN(TestPlainText)
#include "tst_dataoutline.moc"
