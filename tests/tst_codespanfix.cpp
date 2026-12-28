#include <QtTest>

#include <QTextEdit>

#include "codespanfix.h"
#include "markdownrender.h"
#include "tableedit.h"

// Pruebas de mdcodespan: el código en línea se guarda con el contenido que tiene. Qt le añade
// barras (`\ & < * [ !`), que se duplicaban en cada guardado, y no sabe escribir uno que lleve
// comillas invertidas.
class TestCodeSpanFix : public QObject
{
    Q_OBJECT

private slots:
    void fenceIsLongEnough_data();
    void fenceIsLongEnough();
    void savedAsWritten_data();
    void savedAsWritten();

private:
    static QString save(const QString &md)
    {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        return mdtable::documentMarkdown(edit.document()).trimmed();
    }
};

void TestCodeSpanFix::fenceIsLongEnough_data()
{
    QTest::addColumn<QString>("code");
    QTest::addColumn<QString>("markdown");
    QTest::newRow("sin nada especial") << "a\\b" << "`a\\b`";
    QTest::newRow("una dentro") << "a`b" << "``a`b``";
    QTest::newRow("en el borde") << "`a" << "`` `a ``";
    QTest::newRow("dos dentro") << "a``b" << "`a``b`";
    QTest::newRow("una y dos") << "a`b``c" << "```a`b``c```";
    QTest::newRow("espacios a los lados") << " a " << "`  a  `";
}

void TestCodeSpanFix::fenceIsLongEnough()
{
    QFETCH(QString, code);
    QFETCH(QString, markdown);
    QCOMPARE(mdcodespan::spanMarkdown(code), markdown);
}

void TestCodeSpanFix::savedAsWritten_data()
{
    QTest::addColumn<QString>("md");
    QTest::newRow("barra") << "x `C:\\x` y";
    QTest::newRow("dos barras") << "x `a\\\\b` y";
    QTest::newRow("los seis") << "`\\ & < * [ !` y `\\\\ \\& \\< \\* \\[ \\!`";
    QTest::newRow("varios") << "`a\\b` y `c&d`, y ``e`f``";
    QTest::newRow("al lado, escapes de verdad") << "texto \\*no\\* y `a*b*`";
    QTest::newRow("en negrita") << "**`a\\b`** y *x `c&d`*";
    QTest::newRow("en un enlace") << "[`a\\b`](http://a.b)";
    QTest::newRow("en una lista") << "- `a\\b`\n  - `c&d`";
    QTest::newRow("en una cita") << "> `a\\b` y `c&d`";
    QTest::newRow("en un título") << "## `a\\b` y `c&d`";
    QTest::newRow("en una tabla") << "|`a\\b`|x    |\n|------|-----|\n|`a\\|b`|`<c>`|";
}

void TestCodeSpanFix::savedAsWritten()
{
    QFETCH(QString, md);
    const QString once = save(md);
    if (md.startsWith(QLatin1Char('|'))) {  // Qt alinea las columnas a su manera
        for (const char *code : {"`a\\b`", "`a\\|b`", "`<c>`"})
            QVERIFY2(once.contains(QLatin1String(code)), qPrintable(once));
    } else {
        QCOMPARE(once, md);
    }
    QCOMPARE(save(once), once);
}

QTEST_MAIN(TestCodeSpanFix)
#include "tst_codespanfix.moc"
