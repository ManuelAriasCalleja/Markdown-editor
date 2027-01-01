#include <QtTest>

#include "htmlimport.h"
#include "richpaste.h"

// Pruebas de la importación de HTML: la decodificación charset-aware (mdimport) y la
// conversión completa a Markdown (reusando mdrichpaste::htmlToMarkdown).
class TestHtmlImport : public QObject
{
    Q_OBJECT
private slots:
    void charsetFromMetaCharset();
    void charsetFromHttpEquiv();
    void charsetAbsentIsEmpty();
    void decodesUtf8ByDefault();
    void decodesLatin1WhenDeclared();
    void decodesUtf8Bom();
    void convertsSimpleHtmlToMarkdown();
    void decodesLegacyPages_data();
    void decodesLegacyPages();
    void relativeImagesGetTheirFolder();
    void cellsOfSeveralRowsKeepTheColumns();
};

void TestHtmlImport::charsetFromMetaCharset()
{
    QCOMPARE(mdimport::charsetOf("<html><head><meta charset=\"ISO-8859-1\"></head>"),
             QStringLiteral("iso-8859-1"));
    // Sin comillas y con espacios también.
    QCOMPARE(mdimport::charsetOf("<meta charset = utf-8 >"), QStringLiteral("utf-8"));
}

void TestHtmlImport::charsetFromHttpEquiv()
{
    QCOMPARE(mdimport::charsetOf(
                 "<meta http-equiv=\"Content-Type\" content=\"text/html; charset=UTF-8\">"),
             QStringLiteral("utf-8"));
}

void TestHtmlImport::charsetAbsentIsEmpty()
{
    QVERIFY(mdimport::charsetOf("<html><head><title>x</title></head>").isEmpty());
}

void TestHtmlImport::decodesUtf8ByDefault()
{
    // «Título» en UTF-8, sin declaración: debe decodificarse como UTF-8.
    const QByteArray bytes = QString::fromUtf8("<p>Título</p>").toUtf8();
    QCOMPARE(mdimport::decodeHtml(bytes), QStringLiteral("<p>Título</p>"));
}

void TestHtmlImport::decodesLatin1WhenDeclared()
{
    // «ó» en Latin-1 es el byte 0xF3; declarado el charset, debe salir «ó», no basura.
    QByteArray bytes = "<meta charset=\"iso-8859-1\"><p>a";
    bytes += char(0xF3);  // ó en Latin-1
    bytes += "b</p>";
    const QString decoded = mdimport::decodeHtml(bytes);
    QVERIFY2(decoded.contains(QStringLiteral("aób")), qPrintable(decoded));
}

void TestHtmlImport::decodesUtf8Bom()
{
    QByteArray bytes;
    bytes += char(0xEF);
    bytes += char(0xBB);
    bytes += char(0xBF);  // BOM UTF-8
    bytes += QString::fromUtf8("<p>ñ</p>").toUtf8();
    const QString decoded = mdimport::decodeHtml(bytes);
    QVERIFY(decoded.contains(QStringLiteral("ñ")));
    QVERIFY(!decoded.startsWith(QChar(0xFEFF)));  // el BOM se consume, no queda en el texto
}

void TestHtmlImport::convertsSimpleHtmlToMarkdown()
{
    // Extremo a extremo: bytes HTML → texto → Markdown.
    const QByteArray bytes = QString::fromUtf8(
                                 "<h1>Título</h1><p>Un <strong>párrafo</strong> con "
                                 "<a href=\"https://ej.com\">enlace</a>.</p>")
                                 .toUtf8();
    const QString md = mdrichpaste::htmlToMarkdown(mdimport::decodeHtml(bytes));
    QVERIFY2(md.contains(QStringLiteral("# Título")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("**párrafo**")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("[enlace](https://ej.com)")), qPrintable(md));
}

void TestHtmlImport::decodesLegacyPages_data()
{
    QTest::addColumn<QByteArray>("bytes");
    QTest::addColumn<QString>("expected");
    QTest::addColumn<bool>("doubtful");
    const QString text = QStringLiteral("España 5 €");
    QTest::newRow("windows-1252") << QByteArray("<meta charset=windows-1252>Espa\xF1" "a 5 \x80") << text << false;
    QTest::newRow("iso-8859-1, como los navegadores")
        << QByteArray("<meta charset=iso-8859-1>Espa\xF1" "a 5 \x80") << text << false;
    QTest::newRow("iso-8859-15") << QByteArray("<meta charset=iso-8859-15>Espa\xF1" "a 5 \xA4") << text << false;
    QTest::newRow("declaración XML")
        << QByteArray("<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?><p>Espa\xF1" "a 5 \x80</p>") << text << false;
    QTest::newRow("sin declarar") << QByteArray("<p>Espa\xF1" "a 5 \x80</p>") << text << true;
    QTest::newRow("dice UTF-8 y no lo es")
        << QByteArray("<meta charset=utf-8>Espa\xF1" "a 5 \x80") << text << true;
    QTest::newRow("UTF-8") << QStringLiteral("<p>España 5 €</p>").toUtf8() << text << false;
}

void TestHtmlImport::decodesLegacyPages()
{
    QFETCH(QByteArray, bytes);
    QFETCH(QString, expected);
    const QString decoded = mdimport::decodeHtml(bytes, QStringLiteral("es"));
    QVERIFY2(decoded.contains(expected), qPrintable(decoded));
    QTEST(!mdimport::doubtfulEncodings(bytes, QStringLiteral("es")).isEmpty(), "doubtful");
}

void TestHtmlImport::relativeImagesGetTheirFolder()
{
    const QString md = mdimport::htmlFileToMarkdown(
        QStringLiteral("<p><img src=\"img/a.png\" alt=\"a\"> <img src=\"http://x.es/b.png\" alt=\"b\"> "
                       "<img src=\"/c.png\" alt=\"c\"></p>"),
        QStringLiteral("/casa/Mis documentos/100% mío"));
    QVERIFY2(md.contains(QStringLiteral("![a](</casa/Mis documentos/100%25 mío/img/a.png>)")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("![b](http://x.es/b.png)")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("![c](/c.png)")), qPrintable(md));
}

void TestHtmlImport::cellsOfSeveralRowsKeepTheColumns()
{
    const QString md = mdrichpaste::htmlToMarkdown(QStringLiteral(
        "<table><tr><td>a</td><td>b</td></tr><tr><td rowspan=\"2\">Lunes</td><td>8h</td></tr>"
        "<tr><td>9h</td></tr></table>"));
    const QString last = md.trimmed().section(QLatin1Char('\n'), -1);
    QVERIFY2(QRegularExpression(QStringLiteral("^\\|\\s*\\|9h\\s*\\|$")).match(last).hasMatch(), qPrintable(md));
}

QTEST_MAIN(TestHtmlImport)
#include "tst_htmlimport.moc"
