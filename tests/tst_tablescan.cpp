#include <QtTest>

#include "mathblocks.h"
#include "tablescan.h"

// Pruebas del reconocimiento de tablas en el fuente (tablescan), y de que una fórmula no pasa de
// una celda a otra.
class TestTableScan : public QObject
{
    Q_OBJECT

private slots:
    void columnsOfEachLine_data();
    void columnsOfEachLine();
    void cells();
    void formulasStayInTheirCell_data();
    void formulasStayInTheirCell();
};

void TestTableScan::columnsOfEachLine_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QList<int>>("expected");
    QTest::newRow("tabla") << "a\n\n|a|b|\n|-|:-:|\n|1|2|\n\nb" << QList<int>{0, 0, 2, 2, 2, 0, 0};
    QTest::newRow("sin barras en los bordes") << "a|b\n-|-\n1|2" << QList<int>{2, 2, 2};
    QTest::newRow("en una cita") << "> |a|b|\n> |-|-|\n> |1|2|" << QList<int>{2, 2, 2};
    QTest::newRow("en un bloque de código") << "```\n|a|b|\n|-|-|\n```" << QList<int>{0, 0, 0, 0};
    QTest::newRow("columnas que no cuadran") << "|a|b|c|\n|-|-|" << QList<int>{0, 0};
    QTest::newRow("encabezado subrayado") << "a|b\n---" << QList<int>{0, 0};
    QTest::newRow("solo barras") << "a | b\nc | d" << QList<int>{0, 0};
}

void TestTableScan::columnsOfEachLine()
{
    QFETCH(QString, md);
    QFETCH(QList<int>, expected);
    QCOMPARE(mdtablescan::columns(md.split(QLatin1Char('\n'))), expected);
}

void TestTableScan::cells()
{
    QCOMPARE(mdtablescan::cellCount(QStringLiteral("|a|b|")), 2);
    QCOMPARE(mdtablescan::cellCount(QStringLiteral(" |a|b| ")), 2);
    QCOMPARE(mdtablescan::cellCount(QStringLiteral("a|b")), 2);
    QCOMPARE(mdtablescan::cellCount(QStringLiteral("|a\\|b|c|")), 2);
    QCOMPARE(mdtablescan::cellCount(QStringLiteral("|a||")), 2);
    QCOMPARE(mdtablescan::cellCount(QStringLiteral("a")), 1);
    QCOMPARE(mdtablescan::bars(QStringLiteral("|a\\|b|")), (QList<qsizetype>{0, 5}));
}

void TestTableScan::formulasStayInTheirCell_data()
{
    QTest::addColumn<QString>("row");
    QTest::addColumn<QStringList>("formulas");
    QTest::newRow("precios") << "|5$|6$|" << QStringList();
    QTest::newRow("una en cada celda") << "|$a$|$b$|" << QStringList{"a", "b"};
    QTest::newRow("barras escapadas") << "|$\\|x\\|$|b|" << QStringList{"\\|x\\|"};
    // Lo que escribían las versiones anteriores: la fila tiene más barras que celdas la tabla.
    QTest::newRow("barras sin escapar") << "|$|x|$|b|" << QStringList{"|x|"};
    QTest::newRow("bloque que no se cierra") << "|$$|b|\n\nfin $$" << QStringList();
}

void TestTableScan::formulasStayInTheirCell()
{
    QFETCH(QString, row);
    QFETCH(QStringList, formulas);
    QStringList found;
    const auto spans = mdmath::findMath(QStringLiteral("|a|b|\n|-|-|\n") + row);
    for (const auto &span : spans)
        found << span.content;
    QCOMPARE(found, formulas);
}

QTEST_APPLESS_MAIN(TestTableScan)
#include "tst_tablescan.moc"
