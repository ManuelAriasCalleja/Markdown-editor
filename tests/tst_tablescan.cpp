#include <QtTest>

#include <QTextBlock>
#include <QTextEdit>
#include <QTextTable>

#include "blockconstructs.h"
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
    void quotedTables_data();
    void quotedTables();
    void quoteButton_data();
    void quoteButton();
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
    QTest::newRow("alineada") << "|a.|b|c|\n|:-:|--:|---|";
    QTest::newRow("alineada y citada") << "> |a|b|\n> |:-:|--:|";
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

void TestTableScan::quotedTables_data()
{
    QTest::addColumn<QString>("md");
    const QString table = QStringLiteral("> |a|b|\n> |---|:-:|\n> |1|2|");
    QTest::newRow("sola") << table;
    QTest::newRow("dentro de una cita") << "> x\n>\n" + table + "\n>\n> y";
    QTest::newRow("en una admonición") << "> [!NOTE]\n>\n> x\n>\n" + table + "\n>\n> y\n\nz";
    QTest::newRow("detrás, fuera") << table + "\n\nz";
    QTest::newRow("de segundo nivel") << "> x\n>\n> > |a|b|\n> > |---|---|\n> > |1|2|\n>\n> y";
    QTest::newRow("dos") << table + "\n>\n> y\n>\n" + table;
    QTest::newRow("primera celda vacía") << "> | |b|\n> |---|---|\n> |1|2|";
    QTest::newRow("y otra sin cita") << table + "\n\nz\n\n|c|d|\n|---|--:|\n|3|4|";
    QTest::newRow("en código") << "```\n> |a|b|\n> |---|---|\n```";
}

void TestTableScan::quotedTables()
{
    QFETCH(QString, md);
    for (int pass = 0; pass < 2; ++pass) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        QCOMPARE(mdtable::documentMarkdown(edit.document())
                     .replace(QLatin1String("\n> \n"), QLatin1String("\n>\n"))
                     .replace(QLatin1String("\n\n\n"), QLatin1String("\n\n")).trimmed(), md);
    }
}

void TestTableScan::quoteButton_data()
{
    QTest::addColumn<QString>("plain");
    QTest::addColumn<QString>("quoted");
    QTest::addColumn<QString>("at");      // dónde está el cursor
    QTest::addColumn<bool>("everything");  // o todo seleccionado
    const QString plain = QStringLiteral("|a|b|\n|---|---|\n|1|2|");
    const QString quoted = QStringLiteral("> |a|b|\n> |---|---|\n> |1|2|");
    QTest::newRow("desde una celda") << plain << quoted << "2" << false;
    QTest::newRow("desde la primera") << plain << quoted << "a" << false;
    QTest::newRow("no arrastra lo de al lado")
        << "x\n\n" + plain + "\n\ny" << "x\n\n" + quoted + "\n\ny" << "1" << false;
    QTest::newRow("todo") << "x\n\n" + plain + "\n\ny" << "> x\n>\n" + quoted + "\n>\n> y" << "x" << true;
}

void TestTableScan::quoteButton()
{
    QFETCH(QString, plain);
    QFETCH(QString, quoted);
    QFETCH(QString, at);
    QFETCH(bool, everything);
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, plain);
    const auto saved = [&edit] {
        return mdtable::documentMarkdown(edit.document())
            .replace(QLatin1String("\n\n\n"), QLatin1String("\n\n")).trimmed();
    };
    QTextCursor c = edit.document()->find(at);
    if (everything)
        c.select(QTextCursor::Document);
    edit.setTextCursor(c);
    edit.document()->clearUndoRedoStacks();
    const Blockquote quote;
    quote.toggle(&edit);
    QCOMPARE(saved(), quoted);
    edit.undo();
    QCOMPARE(saved(), plain);
    edit.redo();
    // Para quitarla basta con estar dentro.
    c = edit.document()->find(at);
    edit.setTextCursor(c);
    quote.toggle(&edit);
    QCOMPARE(saved(), plain);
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
