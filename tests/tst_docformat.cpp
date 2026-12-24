#include <QtTest>

#include "docformat.h"

// Catálogo de formatos: qué extensión lleva a cuál, y que dos formatos no se pisen.
class TestDocFormat : public QObject
{
    Q_OBJECT

private slots:
    void formatByExtension_data();
    void formatByExtension();
    void extensionsBelongToOneFormat();
    void patternsCoverEveryFormat();
};

void TestDocFormat::formatByExtension_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("literal");
    QTest::newRow("md") << "/a/b.md" << false;
    QTest::newRow("markdown") << "/a/b.markdown" << false;
    QTest::newRow("txt") << "/a/b.txt" << true;
    QTest::newRow("mayúsculas") << "/a/LEEME.TXT" << true;
    QTest::newRow("manda la última extensión") << "/a/b.md.txt" << true;
    QTest::newRow("sin extensión") << "/a/README" << false;
    QTest::newRow("la carpeta no cuenta") << "/a.txt/README" << false;
    QTest::newRow("desconocida") << "/a/b.xyz" << false;
    QTest::newRow("vacía") << "" << false;
}

void TestDocFormat::formatByExtension()
{
    QFETCH(QString, path);
    QFETCH(bool, literal);
    QCOMPARE(mdformat::forPath(path).literal, literal);
}

void TestDocFormat::extensionsBelongToOneFormat()
{
    QStringList seen;
    for (const mdformat::Format &f : mdformat::all()) {
        QVERIFY(!f.extensions.isEmpty());
        QCOMPARE(mdformat::byId(f.id).extensions, f.extensions);
        for (const QString &ext : f.extensions) {
            QCOMPARE(ext, ext.toLower());
            QVERIFY2(!seen.contains(ext), qPrintable(ext));
            seen << ext;
        }
    }
}

void TestDocFormat::patternsCoverEveryFormat()
{
    QCOMPARE(mdformat::allPatterns(), QStringLiteral("*.md *.markdown *.txt"));
}

QTEST_GUILESS_MAIN(TestDocFormat)
#include "tst_docformat.moc"
