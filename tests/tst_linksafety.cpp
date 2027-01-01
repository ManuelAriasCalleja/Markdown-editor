// Qué enlaces de un documento, que puede ser de cualquiera, se abren sin preguntar.
#include <QtTest>

#include <QFile>
#include <QDir>
#include <QTemporaryDir>
#include <QUrl>

#include "linksafety.h"

class TestLinkSafety : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void asks_data();
    void asks();
    void networkFileOfTheSameServer();
    void showsTheWholeTarget();

private:
    QTemporaryDir m_dir;
};

void TestLinkSafety::initTestCase()
{
    const QDir dir(m_dir.path());
    for (const char *name : {"x.desktop", "x.sh", "x.exe", "x", "x.PDF", "x.png", "x.pdf.sh", "x.html"}) {
        QFile file(dir.filePath(QLatin1String(name)));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    QVERIFY(dir.mkdir(QStringLiteral("carpeta")) && dir.mkdir(QStringLiteral("x.app")));
}

void TestLinkSafety::asks_data()
{
    QTest::addColumn<QString>("href");
    QTest::addColumn<bool>("asks");
    for (const char *href : {"https://ejemplo.es/x.exe", "HTTP://ejemplo.es", "mailto:a@b.es", "x.PDF",
                             "x.png", "x.html", "carpeta", "carpeta/"})
        QTest::newRow(href) << href << false;
    for (const char *href : {"x.desktop", "x.sh", "x.exe", "x", "x.pdf.sh", "x.app", "x.app/", "x.app//",
                             "x.app/.", "x.app/?q", "x.app/Contents/..", "noexiste.pdf",
                             "//servidor/r/x.pdf", "file:///%2Fservidor/r/x.pdf", "smb://s/x",
                             "search-ms:q", "vbscript:x", "javascript:alert(1)", "ftp://x.es/a"})
        QTest::newRow(href) << href << true;
}

void TestLinkSafety::asks()
{
    QFETCH(QString, href);
    const QUrl base = QUrl::fromLocalFile(m_dir.path() + QLatin1Char('/'));
    QTEST(mdlinksafety::needsConfirmation(base.resolved(QUrl(href)), base), "asks");
}

// En un documento que ya está en un servidor, sus archivos son los de al lado: se miran como los de aquí.
void TestLinkSafety::networkFileOfTheSameServer()
{
    const QUrl base(QStringLiteral("file://Servidor/r/"));
    QVERIFY(mdlinksafety::isNetworkFile(base));
    QVERIFY(mdlinksafety::isNetworkFile(base.resolved(QUrl(QStringLiteral("x.pdf")))));
    QVERIFY(!mdlinksafety::isNetworkFile(QUrl::fromLocalFile(m_dir.path())));
    QVERIFY(mdlinksafety::needsConfirmation(QUrl(QStringLiteral("file://otro/r/")), base));
}

void TestLinkSafety::showsTheWholeTarget()
{
    const QString name = QStringLiteral("/a/x\u202Efdp.exe");
    const QString shown = mdlinksafety::displayed(QUrl::fromLocalFile(name));
    QVERIFY(!shown.contains(QChar(0x202E)));
    QVERIFY(shown.endsWith(QLatin1String("fdp.exe")));
}

QTEST_MAIN(TestLinkSafety)
#include "tst_linksafety.moc"
