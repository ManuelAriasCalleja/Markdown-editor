#include <QtTest>

#include "urldetect.h"

class TestUrlDetect : public QObject
{
    Q_OBJECT
private slots:
    void acceptsSchemedUrls();
    void rejectsNonUrls();
    void trimsSurroundingSpace();
    void findsAddresses_data();
    void findsAddresses();
};

void TestUrlDetect::acceptsSchemedUrls()
{
    QVERIFY(mdurl::looksLikeUrl(QStringLiteral("https://example.com")));
    QVERIFY(mdurl::looksLikeUrl(QStringLiteral("http://a.b/c?d=1&e=2")));
    QVERIFY(mdurl::looksLikeUrl(QStringLiteral("HTTPS://EXAMPLE.COM")));  // sin distinción de caso
    QVERIFY(mdurl::looksLikeUrl(QStringLiteral("ftp://files.example.org/x")));
    QVERIFY(mdurl::looksLikeUrl(QStringLiteral("mailto:user@example.com")));
}

void TestUrlDetect::rejectsNonUrls()
{
    QVERIFY(!mdurl::looksLikeUrl(QString()));
    QVERIFY(!mdurl::looksLikeUrl(QStringLiteral("hola mundo")));
    QVERIFY(!mdurl::looksLikeUrl(QStringLiteral("www.example.com")));      // sin esquema
    QVERIFY(!mdurl::looksLikeUrl(QStringLiteral("http://a b")));           // espacio interno
    QVERIFY(!mdurl::looksLikeUrl(QStringLiteral("texto http://x.y final")));
    QVERIFY(!mdurl::looksLikeUrl(QStringLiteral("example.com")));
}

void TestUrlDetect::trimsSurroundingSpace()
{
    QVERIFY(mdurl::looksLikeUrl(QStringLiteral("  https://example.com \n")));
}

void TestUrlDetect::findsAddresses_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QStringList>("expected");
    QTest::newRow("ninguna") << "a -- b, \"c\" @ d ://" << QStringList{};
    QTest::newRow("varias") << "ver www.a--b.com, (https://a.b/x_(y)--z). a--b@c.de..."
                            << QStringList{"www.a--b.com", "https://a.b/x_(y)--z", "a--b@c.de"};
    QTest::newRow("pegada") << "fin...https://a.b--\"c\"" << QStringList{"https://a.b--"};
    QTest::newRow("espacio duro") << QStringLiteral("http://a.b\u00A0-- x\u2028www.c.d")
                                  << QStringList{"http://a.b", "www.c.d"};
    QTest::newRow("sin esquema") << "ver a--b.com/x--y, (c--d.es) y x--y.org:80/z... \"e--f.txt\" -- ana.b@c.de"
                                 << QStringList{"a--b.com/x--y", "c--d.es", "x--y.org:80/z", "e--f.txt",
                                                "ana.b@c.de"};
    QTest::newRow("prosa pegada") << QStringLiteral("hola--adiós.Luego dijo--eso.Pero 1--2.5/3 y/o i.e. fin...luego")
                                  << QStringList{};
}

void TestUrlDetect::findsAddresses()
{
    QFETCH(QString, text);
    QStringList found;
    for (const auto &[start, length] : mdurl::addressesIn(text))
        found << text.mid(start, length);
    QTEST(found, "expected");
}

QTEST_MAIN(TestUrlDetect)
#include "tst_urldetect.moc"
