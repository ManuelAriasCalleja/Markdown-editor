#include <QtTest>

#include "tablesort.h"

// Pruebas de la ordenación pura de filas (mdtablesort): autodetección numérica y
// permutación estable ascendente/descendente.
class TestTableSort : public QObject
{
    Q_OBJECT
private slots:
    void detectsNumericColumn();
    void detectsNonNumericColumn();
    void emptyCellsDontBreakNumeric();
    void sortsNumericAscending();
    void sortsNumericDescending();
    void sortsAlphabeticalCaseInsensitive();
    void stableOnTies();
    void nonNumbersGoLastInNumericAscending();
    void readsNumbersAsWritten_data();
    void readsNumbersAsWritten();
    void otherTextIsNotANumber();
};

void TestTableSort::detectsNumericColumn()
{
    QVERIFY(mdtablesort::looksNumeric({"3", "10", "-2.5"}));
}

void TestTableSort::detectsNonNumericColumn()
{
    QVERIFY(!mdtablesort::looksNumeric({"3", "diez", "5"}));
    QVERIFY(!mdtablesort::looksNumeric({}));  // sin ningún número
}

void TestTableSort::emptyCellsDontBreakNumeric()
{
    QVERIFY(mdtablesort::looksNumeric({"3", "", "  ", "7"}));
}

void TestTableSort::sortsNumericAscending()
{
    // "10" debe ir DESPUÉS de "9" (numérico, no alfabético).
    const QStringList keys{"10", "9", "100", "2"};
    QCOMPARE(mdtablesort::sortedOrder(keys, true, true), (QList<int>{3, 1, 0, 2}));
}

void TestTableSort::sortsNumericDescending()
{
    const QStringList keys{"10", "9", "100", "2"};
    QCOMPARE(mdtablesort::sortedOrder(keys, true, false), (QList<int>{2, 0, 1, 3}));
}

void TestTableSort::sortsAlphabeticalCaseInsensitive()
{
    const QStringList keys{"banana", "Ana", "cereza"};
    QCOMPARE(mdtablesort::sortedOrder(keys, false, true), (QList<int>{1, 0, 2}));
}

void TestTableSort::stableOnTies()
{
    // Dos "5": conservan su orden original (índices 0 y 2).
    const QStringList keys{"5", "1", "5"};
    QCOMPARE(mdtablesort::sortedOrder(keys, true, true), (QList<int>{1, 0, 2}));
}

void TestTableSort::nonNumbersGoLastInNumericAscending()
{
    const QStringList keys{"2", "texto", "1"};
    QCOMPARE(mdtablesort::sortedOrder(keys, true, true), (QList<int>{2, 0, 1}));
}

void TestTableSort::readsNumbersAsWritten_data()
{
    QTest::addColumn<QStringList>("sorted");
    QTest::newRow("coma decimal") << QStringList{"2,25", "9,5", "10,5", "100"};
    QTest::newRow("millares") << QStringList{"200", "900", "1.000", "1.500"};
    QTest::newRow("millares y decimales") << QStringList{"2,5", "1.000", "1.234.567", "2.000.000,5"};
    QTest::newRow("punto decimal") << QStringList{"1.125", "1.5", "2", "10.5"};
    QTest::newRow("notación inglesa") << QStringList{"2.5", "1,000", "1,234.5"};
    QTest::newRow("monedas") << QStringList{"9 €", "10 €", "100 €", "$1.000,50"};
    QTest::newRow("porcentajes") << QStringList{"9%", "10 %", "100%"};
    QTest::newRow("menos tipográfico") << QStringList{QStringLiteral("\u22125"), QStringLiteral("\u22121"), "3"};
    QTest::newRow("punto al final") << QStringList{"1.", "2.", "3.5", "10."};
    QTest::newRow("una raya es vacío") << QStringList{"9", "20", "100", "-"};
    QTest::newRow("espacio de millar") << QStringList{"900", "1 000", QStringLiteral("10\u00A0000,5")};
    QTest::newRow("fechas") << QStringList{"15/01/2023", "01/12/2024", "03/05/2025"};
    QTest::newRow("fechas dudosas") << QStringList{"02/01/2024", "01/02/2024"};
    QTest::newRow("fechas ISO") << QStringList{"2023-12-01", "2024-1-5", "2024-01-15"};
    QTest::newRow("fechas con el mes delante") << QStringList{"1/15/2024", "2/1/2024"};
}

void TestTableSort::readsNumbersAsWritten()
{
    QFETCH(QStringList, sorted);
    const QLocale spanish(QLocale::Spanish, QLocale::Spain);
    const QStringList keys(sorted.crbegin(), sorted.crend());
    QVERIFY(mdtablesort::looksNumeric(keys, spanish));
    QStringList result;
    for (const int i : mdtablesort::sortedOrder(keys, true, true, spanish))
        result << keys.at(i);
    QCOMPARE(result, sorted);
}

void TestTableSort::otherTextIsNotANumber()
{
    const QStringList texts{"1.2.3", "31/02/2024", "nan", "inf", "1 2", "3 m", "1/2"};
    for (const QString &text : texts)
        QVERIFY2(!mdtablesort::looksNumeric({text}), qPrintable(text));
    // Lo ambiguo, según el idioma.
    const QStringList keys{"1.000", "200"};
    QCOMPARE(mdtablesort::sortedOrder(keys, true, true, QLocale(QLocale::English)), (QList<int>{0, 1}));
    QCOMPARE(mdtablesort::sortedOrder(keys, true, true, QLocale(QLocale::Spanish)), (QList<int>{1, 0}));
}

QTEST_MAIN(TestTableSort)
#include "tst_tablesort.moc"
