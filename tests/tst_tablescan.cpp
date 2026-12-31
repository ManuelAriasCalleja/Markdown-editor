#include <QtTest>

#include <QTextBlock>
#include <QTextEdit>
#include <QTextTable>

#include "markdownrender.h"
#include "mathblocks.h"
#include "tableedit.h"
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
    void headerOnlyTables_data();
    void headerOnlyTables();
    void emptyCellsStayInPlace_data();
    void emptyCellsStayInPlace();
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

void TestTableScan::headerOnlyTables_data()
{
    QTest::addColumn<QString>("md");
    QTest::newRow("sola") << "|a|b|\n|---|---|";
    QTest::newRow("celdas vacías") << "|a|||\n|---|---|---|";
    QTest::newRow("entre párrafos") << "uno\n\n|a|b|\n|---|---|\n\ndos";
    QTest::newRow("con otra detrás") << "|a|b|\n|---|---|\n\nx\n\n|c|d|\n|---|:-:|\n|1|2|";
}

void TestTableScan::headerOnlyTables()
{
    QFETCH(QString, md);
    for (int pass = 0; pass < 2; ++pass) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        // Qt deja dos líneas en blanco delante de una tabla.
        QCOMPARE(mdtable::documentMarkdown(edit.document())
                     .replace(QLatin1String("\n\n\n"), QLatin1String("\n\n")).trimmed(), md);
    }
}

void TestTableScan::emptyCellsStayInPlace_data()
{
    QTest::addColumn<QString>("rows");
    QTest::addColumn<QStringList>("cells");  // las de la última fila
    const QString head = QStringLiteral("|a|b|c|d|\n|-|-|-|-|\n");
    QTest::newRow("pegadas") << head + "|1|||2|" << QStringList{"1", "", "", "2"};
    QTest::newRow("con espacios") << head + "| 1 |  | | 2 |" << QStringList{"1", "", "", "2"};
    QTest::newRow("al principio") << head + "||||2|" << QStringList{"", "", "", "2"};
    QTest::newRow("al final") << head + "|1||||" << QStringList{"1", "", "", ""};
    QTest::newRow("todas") << head + "|||||" << QStringList{"", "", "", ""};
    QTest::newRow("fila corta") << head + "|1|" << QStringList{"1", "", "", ""};
    QTest::newRow("sin barras en los bordes") << "a|b|c|d\n-|-|-|-\n1|||2" << QStringList{"1", "", "", "2"};
    QTest::newRow("corta y sin barras") << "a|b|c|d\n-|-|-|-\n1||2" << QStringList{"1", "", "2", ""};
    QTest::newRow("en una cita") << "> |a|b|c|d|\n> |-|-|-|-|\n> |1|||2|" << QStringList{"1", "", "", "2"};
    QTest::newRow("cabecera") << "|a|||d|\n|-|-|-|-|\n|1|2||4|" << QStringList{"1", "2", "", "4"};
    QTest::newRow("barra escapada") << head + "|1\\|||2|3|" << QStringList{"1|", "", "2", "3"};
}

void TestTableScan::emptyCellsStayInPlace()
{
    QFETCH(QString, rows);
    QFETCH(QStringList, cells);
    QString md = rows;
    for (int pass = 0; pass < 3; ++pass) {  // y guardar y reabrir no las mueve
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        const QTextTable *table = nullptr;
        for (QTextBlock b = edit.document()->begin(); b.isValid() && !table; b = b.next())
            table = QTextCursor(b).currentTable();
        QVERIFY(table);
        QCOMPARE(table->columns(), 4);
        const int row = table->rows() - 1;
        for (int c = 0; c < 4; ++c) {
            const QTextTableCell cell = table->cellAt(row, c);
            QCOMPARE(cell.column(), c);  // no está combinada con la anterior
            QCOMPARE(cell.firstCursorPosition().block().text(), cells.at(c));
        }
        for (int c = 0; c < 4; ++c)
            QCOMPARE(table->cellAt(0, c).column(), c);
        const QString saved = mdtable::documentMarkdown(edit.document());
        if (pass > 0)
            QCOMPARE(saved, md);
        md = saved;
    }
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

QTEST_MAIN(TestTableScan)
#include "tst_tablescan.moc"
