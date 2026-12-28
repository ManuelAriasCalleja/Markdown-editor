#include <QtTest>

#include "legacytext.h"

class TestLegacyText : public QObject
{
    Q_OBJECT

private slots:
    void westernIsAlwaysAvailable();
    void alphabets();
    void dosIsToldApart();
    void binaryIsNotText();
    void utf16();
    void languageAndDeclarationDecide();
    void sampleShowsTheDoubtfulLines();
    void validUtf8IsNotConverted();
    void latin9KeepsTheEuro();
    void charsetAfterALongHead();
    void htmlCharset_data();
    void htmlCharset();

private:
    static bool supported(const char *name) { return QStringDecoder(name).isValid(); }
};

void TestLegacyText::westernIsAlwaysAvailable()
{
    const QByteArray bytes = "espa\xF1" "a \x93" "hola\x94 \x80\n";
    const auto found = mdlegacy::candidates(bytes, QStringLiteral("es"));
    QVERIFY(!found.isEmpty());
    QCOMPARE(found.first().name, QStringLiteral("windows-1252"));
    bool ok = false;
    QCOMPARE(mdlegacy::decode(bytes, found.first().name, &ok),
             QStringLiteral("españa “hola” €\n"));
    QVERIFY(ok);
    mdlegacy::decode("\x81", QStringLiteral("windows-1252"), &ok);
    QVERIFY(!ok);  // sin asignar
}

void TestLegacyText::dosIsToldApart()
{
    if (!supported("IBM850"))
        QSKIP("Qt sin ICU");
    const QByteArray bytes = "A\xA4o, acci\xA2n, r\xA0pido\r\n";
    const auto found = mdlegacy::candidates(bytes, QStringLiteral("es"));
    QCOMPARE(found.first().name, QStringLiteral("IBM850"));
    QCOMPARE(mdlegacy::decode(bytes, found.first().name),
             QStringLiteral("Año, acción, rápido\r\n"));
}

void TestLegacyText::binaryIsNotText()
{
    QVERIFY(mdlegacy::candidates(QByteArray("\x89PNG\r\n\x1A\n\0\0\0\rIHDR\xFF", 17),
                                 QStringLiteral("es")).isEmpty());
    QVERIFY(mdlegacy::candidates("a\x01\xF1", QStringLiteral("es")).isEmpty());
}

void TestLegacyText::utf16()
{
    const QByteArray bytes("\xFF\xFE\xF1\0o\0\r\0\n\0", 10);
    const auto found = mdlegacy::candidates(bytes, QStringLiteral("es"));
    QCOMPARE(found.size(), 1);
    QCOMPARE(mdlegacy::decode(bytes, found.first().name), QStringLiteral("ño\r\n"));
}

void TestLegacyText::languageAndDeclarationDecide()
{
    if (!supported("windows-1250") || !supported("windows-1251"))
        QSKIP("Qt sin ICU");
    const QByteArray bytes = "za\xBF\xF3\xB3\xE6";
    const auto first = [&](const QString &lang, const QString &declared) {
        return mdlegacy::candidates(bytes, lang, declared).first().name;
    };
    QCOMPARE(first(QStringLiteral("pl"), {}), QStringLiteral("windows-1250"));
    QCOMPARE(first(QStringLiteral("pl"), QStringLiteral("Windows-1251")),
             QStringLiteral("windows-1251"));
    QCOMPARE(first(QStringLiteral("pl"), QStringLiteral("ISO-8859-1")),
             QStringLiteral("windows-1252"));
}

void TestLegacyText::sampleShowsTheDoubtfulLines()
{
    QCOMPARE(mdlegacy::sample(QStringLiteral("a\n  ñu\r\nb\né\n")), QStringLiteral("ñu\né"));
    const QString longLine = QString(500, QLatin1Char('x')) + QStringLiteral("ñ");
    QVERIFY(mdlegacy::sample(longLine).contains(QStringLiteral("ñ")));
    QVERIFY(mdlegacy::sample(longLine).size() <= 100);
}

void TestLegacyText::validUtf8IsNotConverted()
{
    // U+2029 impide abrirlo, pero ya es UTF-8: «convertirlo» estropearía la ñ.
    QVERIFY(mdlegacy::candidates("espa\xC3\xB1" "a\xE2\x80\xA9" "b", QStringLiteral("es"))
                .isEmpty());
}

void TestLegacyText::latin9KeepsTheEuro()
{
    const QByteArray bytes = "10 \xA4 \xBD a\xF1o";
    const auto found =
        mdlegacy::candidates(bytes, QStringLiteral("es"), QStringLiteral("iso-8859-15"));
    QCOMPARE(found.first().name, QStringLiteral("ISO-8859-15"));
    bool ok = false;
    QCOMPARE(mdlegacy::decode(bytes, found.first().name, &ok), QStringLiteral("10 € œ año"));
    QVERIFY(ok);
}

void TestLegacyText::charsetAfterALongHead()
{
    const QString before = QStringLiteral("<head><!--") + QString(9000, QLatin1Char('x'))
                           + QStringLiteral("-->");
    const QString body = QStringLiteral("</head><body><meta charset=latin1>");
    const QString page = before + QStringLiteral("<meta charset=latin1>") + body;
    QCOMPARE(mdlegacy::declaredCharset(page.toLatin1()), QStringLiteral("latin1"));
    QCOMPARE(mdlegacy::withUtf8Charset(page),
             before + QStringLiteral("<meta charset=utf-8>") + body);
    QVERIFY(mdlegacy::foreignCharsets(QStringLiteral("<meta charset=UTF-8>")).isEmpty());
}

void TestLegacyText::htmlCharset_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("charset");
    QTest::addColumn<QString>("converted");
    QTest::newRow("html5") << "<meta charset=\"iso-8859-1\">" << "iso-8859-1"
                           << "<meta charset=\"utf-8\">";
    QTest::newRow("html4")
        << "<META http-equiv=Content-Type content='text/html; charset=windows-1252'>"
        << "windows-1252" << "<META http-equiv=Content-Type content='text/html; charset=utf-8'>";
    QTest::newRow("xml") << "<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?><html>"
                         << "ISO-8859-1" << "<?xml version=\"1.0\" encoding=\"utf-8\"?><html>";
    QTest::newRow("sin declarar") << "<p>charset=latin1</p>" << "" << "<p>charset=latin1</p>";
}

void TestLegacyText::htmlCharset()
{
    QFETCH(QString, html);
    QFETCH(QString, charset);
    QFETCH(QString, converted);
    QCOMPARE(mdlegacy::declaredCharset(html.toLatin1()), charset);
    QCOMPARE(mdlegacy::withUtf8Charset(html), converted);
}

void TestLegacyText::alphabets()
{
    // Los nombres, como los escriben los diccionarios.
    const QString latin2 = mdlegacy::alphabet(QStringLiteral("ISO8859-2"));
    QCOMPARE(latin2.size(), 256);
    QCOMPARE(latin2.at(0xB3), QChar(u'ł'));
    QCOMPARE(latin2.at(0xF3), QChar(u'ó'));
    QCOMPARE(latin2.at(0xFF), QChar(u'˙'));
    QCOMPARE(mdlegacy::alphabet(QStringLiteral("ISO8859-15")).at(0xA4), QChar(u'€'));
    QCOMPARE(mdlegacy::alphabet(QStringLiteral("ISO8859-1")).at(0xF1), QChar(u'ñ'));
    if (QStringDecoder("windows-1251").isValid()) {  // con ICU
        QCOMPARE(mdlegacy::alphabet(QStringLiteral("microsoft-cp1251")).at(0xE0), QChar(u'а'));
        QCOMPARE(mdlegacy::alphabet(QStringLiteral("KOI8-R")).at(0xC1), QChar(u'а'));
    }
    QVERIFY(mdlegacy::alphabet(QStringLiteral("inventada")).isEmpty());
    QCOMPARE(mdlegacy::decode("za\xBF\xF3\xB3\xE6", QStringLiteral("ISO-8859-2")),
             QStringLiteral("zażółć"));
}

QTEST_GUILESS_MAIN(TestLegacyText)
#include "tst_legacytext.moc"
