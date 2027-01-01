#include <QtTest>

#include "htmlentities.h"

class TestHtmlEntities : public QObject
{
    Q_OBJECT

private slots:
    void decodes_data();
    void decodes();
};

void TestHtmlEntities::decodes_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("text");
    const auto row = [](const char *name, const QString &text) {
        QTest::newRow(name) << QString::fromLatin1(name) << text;
    };
    row("amp", QStringLiteral("&"));
    row("rarr", QStringLiteral("→"));
    row("Rarr", QStringLiteral("↠"));  // con mayúscula es otra
    row("langle", QStringLiteral("⟨"));
    row("check", QStringLiteral("✓"));
    row("nbsp", QString(QChar::Nbsp));
    row("Afr", QStringLiteral("𝔄"));  // fuera del plano básico
    row("NotEqualTilde", QStringLiteral("≂̸"));  // de dos caracteres
    row("zwnj", QString(QChar(0x200C)));  // la última
    row("AElig", QStringLiteral("Æ"));    // la primera
    row("foo", QString());
    row("RARR", QString());
    row("#169", QStringLiteral("©"));
    row("#xA9", QStringLiteral("©"));
    row("#X1F600", QStringLiteral("😀"));
    row("#150", QStringLiteral("–"));  // de Windows-1252
    row("#0", QString(QChar::ReplacementCharacter));
    row("#xD800", QString(QChar::ReplacementCharacter));
    row("#x110000", QString(QChar::ReplacementCharacter));
    row("#", QString());
    row("#x", QString());
}

void TestHtmlEntities::decodes()
{
    QFETCH(QString, name);
    QFETCH(QString, text);
    QCOMPARE(mdentity::decoded(name), text);
}

QTEST_APPLESS_MAIN(TestHtmlEntities)
#include "tst_htmlentities.moc"
