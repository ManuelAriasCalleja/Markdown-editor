#include <QtTest>

#include <QTextEdit>

#include "literaltext.h"

using mdliteral::Eol;

// Bytes → editor → bytes. Se pasa por un QTextEdit de verdad, que es donde se
// perderían cosas: toPlainText() cambia los espacios duros por normales.
class TestLiteralText : public QObject
{
    Q_OBJECT

private slots:
    void roundTripsByteForByte_data();
    void roundTripsByteForByte();
    void mixedEolIsReportedAndUsesTheMajority();
    void rejectsWhatItCannotPreserve_data();
    void rejectsWhatItCannotPreserve();
    void markdownAllowsSeparators();
};

void TestLiteralText::roundTripsByteForByte_data()
{
    QTest::addColumn<QByteArray>("bytes");
    QTest::newRow("vacío") << QByteArray();
    QTest::newRow("ascii") << QByteArray("hola\nmundo\n");
    QTest::newRow("sin salto final") << QByteArray("hola\nmundo");
    QTest::newRow("solo saltos") << QByteArray("\n\n\n");
    QTest::newRow("utf-8") << QByteArray("ñandú — 混合 \xF0\x9F\x98\x80\n");
    QTest::newRow("sintaxis markdown") << QByteArray("# a\n* b\n_c_ \\* 1. <x>\n---\n");
    QTest::newRow("espacios y tabuladores") << QByteArray("  a   b\t\tc  \n\n\n   \n");
    QTest::newRow("crlf") << QByteArray("a\r\nb\r\n\r\n");
    QTest::newRow("cr") << QByteArray("a\rb\r");
    QTest::newRow("bom") << QByteArray("\xEF\xBB\xBFhola\r\n");
    QTest::newRow("dos bom") << QByteArray("\xEF\xBB\xBF\xEF\xBB\xBFhola\n");
    QTest::newRow("espacio duro") << QByteArray("10\xC2\xA0km\n");
    QTest::newRow("separador de línea") << QByteArray("a\xE2\x80\xA8" "b\n");
    QTest::newRow("salto de página") << QByteArray("a\n\f\nb\n");
}

void TestLiteralText::roundTripsByteForByte()
{
    QFETCH(QByteArray, bytes);
    const mdliteral::Decoded d = mdliteral::decode(bytes);
    QVERIFY(d.ok);
    QVERIFY(!d.mixedEol);
    QTextEdit edit;
    edit.setAcceptRichText(false);
    edit.setPlainText(d.text);
    QCOMPARE(mdliteral::encode(mdliteral::textOf(edit.document()), d.bom, d.eol), bytes);
}

void TestLiteralText::mixedEolIsReportedAndUsesTheMajority()
{
    const mdliteral::Decoded d = mdliteral::decode("a\r\nb\r\nc\n");
    QVERIFY(d.ok);
    QVERIFY(d.mixedEol);
    QCOMPARE(d.eol, Eol::CrLf);
    QCOMPARE(mdliteral::encode(d.text, d.bom, d.eol), QByteArray("a\r\nb\r\nc\r\n"));
}

void TestLiteralText::rejectsWhatItCannotPreserve_data()
{
    QTest::addColumn<QByteArray>("bytes");
    QTest::newRow("latin-1") << QByteArray("espa\xF1" "a\n");
    QTest::newRow("utf-8 cortado") << QByteArray("a\xC3");
    QTest::newRow("utf-16") << QByteArray("\xFF\xFEh\0o\0", 6);
    QTest::newRow("binario") << QByteArray("a\0b", 3);
    QTest::newRow("separador interno de Qt") << QByteArray("a\xE2\x80\xA9" "b");
}

void TestLiteralText::rejectsWhatItCannotPreserve()
{
    QFETCH(QByteArray, bytes);
    QVERIFY(!mdliteral::decode(bytes).ok);
}

void TestLiteralText::markdownAllowsSeparators()
{
    QVERIFY(mdliteral::decode("a\xE2\x80\xA9" "b", true).ok);
    QVERIFY(!mdliteral::decode("espa\xF1" "a", true).ok);
    QVERIFY(!mdliteral::decode(QByteArray("a\0b", 3), true).ok);
    QVERIFY(!mdliteral::decode(QByteArray("\xFF\xFEh\0o\0", 6), true).ok);  // se convierte antes
}

QTEST_MAIN(TestLiteralText)
#include "tst_literaltext.moc"
