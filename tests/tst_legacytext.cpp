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
    void declaredEncodingOutsideTheList_data();
    void declaredEncodingOutsideTheList();
    void sourceCharset_data();
    void sourceCharset();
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
    // Un UTF-16 puede no tener ninguna: una muestra vacía parecería un archivo ilegible.
    QCOMPARE(mdlegacy::sample(QStringLiteral("Name\tValue\r\n\r\nfoo\n")),
             QStringLiteral("Name\tValue\nfoo"));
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
    // Sin declaración, el navegador supondría una codificación antigua.
    QTest::newRow("sin declarar") << "<p>charset=latin1</p>" << ""
                                  << "<meta charset=\"utf-8\"><p>charset=latin1</p>";
    QTest::newRow("sin declarar, con cabecera")
        << "<!DOCTYPE html>\r\n<html lang=\"es\">\r\n<head>\r\n<title>a</title></head>" << ""
        << "<!DOCTYPE html>\r\n<html lang=\"es\">\r\n<head><meta charset=\"utf-8\">\r\n"
           "<title>a</title></head>";
    QTest::newRow("sin declarar ni cabecera") << "<!DOCTYPE html>\n<p>a" << ""
                                              << "<!DOCTYPE html><meta charset=\"utf-8\">\n<p>a";
    QTest::newRow("xhtml sin declarar")
        << "<html xmlns=\"http://www.w3.org/1999/xhtml\"><head></head></html>" << ""
        << "<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><meta charset=\"utf-8\"/></head></html>";
    QTest::newRow("cierre de cabecera en un comentario")
        << "<head><!-- antes de <body> --><meta charset=latin1>" << "latin1"
        << "<head><!-- antes de <body> --><meta charset=utf-8>";
    QTest::newRow("cierre de cabecera en un script")
        << "<head><script>var s='</head>';</script><meta charset=latin1>" << "latin1"
        << "<head><script>var s='</head>';</script><meta charset=utf-8>";
    const QString closed = QStringLiteral(
        "<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title/><style/><script src=\"a.js\"/>"
        "<meta charset=\"%1\"/><script>var s='<meta charset=\"big5\">';</script></head></html>");
    QTest::newRow("xhtml con un script autocerrado")
        << closed.arg(QStringLiteral("windows-1251")) << "windows-1251"
        << closed.arg(QStringLiteral("utf-8"));
    QTest::newRow("html con un script autocerrado")
        << "<head><script src=\"a.js\"/><meta charset=latin1></head>" << "latin1"
        << "<head><script src=\"a.js\"/><meta charset=utf-8></head>";
    QTest::newRow("html con un script que solo parece autocerrado")
        << "<head><script src=\"a.js\"/><meta charset=big5></script><meta charset=latin1></head>"
        << "latin1"
        << "<head><script src=\"a.js\"/><meta charset=big5></script><meta charset=utf-8></head>";
    // Fuera de la raíz, un XML deja de serlo; y sin declaración ya es UTF-8.
    for (const char *fragment :
         {"<?xml version=\"1.0\"?>\n<div xmlns=\"http://www.w3.org/1999/xhtml\"><p>a</p></div>",
          "<?xml version=\"1.0\"?>\n<div><p>a</p></div>",
          "<div xmlns=\"http://www.w3.org/1999/xhtml\"><p>a</p></div>"})
        QTest::newRow(fragment) << fragment << "" << fragment;
    QTest::newRow("xml con cabecera")
        << "<?xml version=\"1.0\"?><html><head></head></html>" << ""
        << "<?xml version=\"1.0\"?><html><head><meta charset=\"utf-8\"/></head></html>";
    // Lo que solo habla de codificaciones no es la declaración.
    const QString talk = QStringLiteral(
        "<head><title><meta charset=latin1></title><!-- <meta charset=\"latin1\"> -->"
        "<meta name=\"description\" content=\"usa > charset=iso-8859-1\">"
        "<script>var p='<meta charset=\"windows-1252\">';</script>"
        "<style>/* <meta charset=latin1> */</style><meta charset=\"%1\">");
    QTest::newRow("texto del usuario") << talk.arg(QStringLiteral("utf-8")) << "utf-8"
                                       << talk.arg(QStringLiteral("utf-8"));
    QTest::newRow("texto del usuario y declaración antigua")
        << talk.arg(QStringLiteral("cp1252")) << "cp1252" << talk.arg(QStringLiteral("utf-8"));
    QTest::newRow("content antes que http-equiv")
        << "<meta content=\"text/html;charset=big5\" http-equiv=\"content-type\">" << "big5"
        << "<meta content=\"text/html;charset=utf-8\" http-equiv=\"content-type\">";
}

void TestLegacyText::htmlCharset()
{
    QFETCH(QString, html);
    QFETCH(QString, charset);
    QFETCH(QString, converted);
    QCOMPARE(mdlegacy::declaredCharset(html.toLatin1()), charset);
    QCOMPARE(mdlegacy::withUtf8Charset(html), converted);
    // Lo mismo, con la extensión como único indicio de que es XML.
    const QString bare = QStringLiteral("<div><p>a</p></div>");
    QCOMPARE(mdlegacy::withUtf8Charset(bare, mdformat::Charset::Html, true), bare);
}

void TestLegacyText::declaredEncodingOutsideTheList_data()
{
    QTest::addColumn<QString>("declared");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("text");
    QTest::newRow("griego") << "windows-1253" << "windows-1253" << "Καλημέρα κόσμε";
    QTest::newRow("turco") << "windows-1254" << "windows-1254" << "ağaç şişe";
    QTest::newRow("ruso") << "koi8-r" << "koi8-r" << "Привет, мир";
    QTest::newRow("japonés") << "euc-jp" << "euc-jp" << "日本語のページ";
    QTest::newRow("otro nombre de una de la lista") << "x-sjis" << "Shift_JIS" << "日本語のページ";
}

void TestLegacyText::declaredEncodingOutsideTheList()
{
    QFETCH(QString, declared);
    QFETCH(QString, name);
    QFETCH(QString, text);
    QStringEncoder encoder(name.toLatin1().constData());
    if (!encoder.isValid())
        QSKIP("Qt sin ICU");
    const QByteArray bytes = encoder.encode(text);
    const auto found = mdlegacy::candidates(bytes, QStringLiteral("es"), declared);
    QCOMPARE(found.first().name, name);
    QCOMPARE(mdlegacy::decode(bytes, found.first().name), text);
    // Una declaración que no puede ser cierta no se propone.
    for (const char *wrong : {"utf-16", "IBM037", "utf-8", "inventada"})
        QCOMPARE(mdlegacy::candidates("espa\xF1" "a!", QStringLiteral("es"),
                                      QString::fromLatin1(wrong)).first().name,
                 QStringLiteral("windows-1252"));
}

void TestLegacyText::sourceCharset_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("charset");
    QTest::addColumn<QString>("converted");
    QTest::newRow("latex") << "\\documentclass{article}\n\\usepackage[latin1]{inputenc}\n" << "latin1"
                           << "\\documentclass{article}\n\\usepackage[utf8]{inputenc}\n";
    QTest::newRow("latex, comentado") << "a\nb\n% \\usepackage[latin1]{inputenc}\n" << ""
                                      << "a\nb\n% \\usepackage[latin1]{inputenc}\n";
    QTest::newRow("latex, ya en utf-8") << "\\usepackage[utf8x]{inputenc}\n" << "utf8x"
                                        << "\\usepackage[utf8x]{inputenc}\n";
    QTest::newRow("python") << "#!/usr/bin/python\n# -*- coding: latin-1 -*-\nx = 1\n" << "latin-1"
                            << "#!/usr/bin/python\n# -*- coding: utf-8 -*-\nx = 1\n";
    QTest::newRow("vim") << "# vim: set fileencoding=iso-8859-15 :\n" << "iso-8859-15"
                         << "# vim: set fileencoding=utf-8 :\n";
    QTest::newRow("emacs") << ";; -*- coding: latin-1-unix -*-\n" << "latin-1"
                           << ";; -*- coding: utf-8-unix -*-\n";
    QTest::newRow("de otra cosa") << "# About coding: rules\n" << "" << "# About coding: rules\n";
    QTest::newRow("en la tercera línea") << "a\nb\n# coding: latin-1\n" << ""
                                         << "a\nb\n# coding: latin-1\n";
}

void TestLegacyText::sourceCharset()
{
    QFETCH(QString, text);
    QFETCH(QString, charset);
    QFETCH(QString, converted);
    QCOMPARE(mdlegacy::declaredCharset(text.toLatin1(), mdformat::Charset::Source), charset);
    QCOMPARE(mdlegacy::withUtf8Charset(text, mdformat::Charset::Source), converted);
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
