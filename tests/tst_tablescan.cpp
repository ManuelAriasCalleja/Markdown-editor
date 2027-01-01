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
    void ticksStayInTheirCell_data();
    void ticksStayInTheirCell();
    void rowWithoutBars();
    void lineAfterNestedTable_data();
    void lineAfterNestedTable();
    void separatorTooShort_data();
    void separatorTooShort();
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
    QTest::newRow("en código sangrado") << "x\n\n    |a|b|\n    |-|-|\n    | |1|" << QList<int>{0, 0, 0, 0, 0};
    QTest::newRow("en código sangrado de una cita")
        << ">     a | b\n>     --|--\n>     1 | 2" << QList<int>{0, 0, 0};
    QTest::newRow("columnas que no cuadran") << "|a|b|c|\n|-|-|" << QList<int>{0, 0};
    QTest::newRow("encabezado subrayado") << "a|b\n---" << QList<int>{0, 0};
    QTest::newRow("fuera de la cita") << "> a|b\n> -|-\n> c\nd" << QList<int>{2, 2, 2, 0};
    QTest::newRow("fuera de la lista") << "- a\n\n  a|b\n  -|-\n  c\nd" << QList<int>{0, 0, 2, 2, 2, 0};
    QTest::newRow("título debajo") << "a|b\n-|-\n# c\nd" << QList<int>{2, 2, 0, 0};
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

// Una comilla invertida suelta se cerraba con la de otra celda, y las dos quedaban en una.
void TestTableScan::ticksStayInTheirCell_data()
{
    QTest::addColumn<QString>("row");
    QTest::addColumn<QStringList>("cells");
    QTest::newRow("una en cada celda") << "|tecla `|otra `|z|" << QStringList{"tecla `", "otra `", "z"};
    QTest::newRow("dos") << "|``|dos|``|" << QStringList{"``", "dos", "``"};
    QTest::newRow("con un código en medio") << "|`|`x`|`|" << QStringList{"`", "x", "`"};
    QTest::newRow("barra escapada") << "|`a\\|b`|`|c|" << QStringList{"a|b", "`", "c"};
    QTest::newRow("escapadas") << "|\\`|a|\\`|" << QStringList{"`", "a", "`"};
    // Una fila con más barras que celdas: alguna es de un código, y partirlo perdería lo último.
    QTest::newRow("barra sin escapar") << "|`a|b`|c|d|" << QStringList{"a|b", "c", "d"};
}

void TestTableScan::ticksStayInTheirCell()
{
    QFETCH(QString, row);
    QFETCH(QStringList, cells);
    QString md = QStringLiteral("|a|b|c|\n|-|-|-|\n") + row;
    for (int pass = 0; pass < 2; ++pass) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        const QTextTable *table = QTextCursor(edit.document()->find(QStringLiteral("a"))).currentTable();
        QVERIFY(table);
        for (int c = 0; c < 3; ++c)
            QCOMPARE(table->cellAt(1, c).firstCursorPosition().block().text(), cells.at(c));
        md = mdtable::documentMarkdown(edit.document());
    }
}

// Sus celdas de más se combinaban, y toda la tabla tomaba la alineación de la primera columna.
void TestTableScan::rowWithoutBars()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("|a|b|c|\n|:-:|--:|---|\nx\n|1|2|3|\n- d"));
    QCOMPARE(mdtable::documentMarkdown(edit.document()).trimmed(),
             QStringLiteral("|a|b|c|\n|:-:|--:|---|\n|x| | |\n|1|2|3|\n\n- d"));
}

// La línea sin barras solo es una fila si está en la misma cita y en el mismo elemento que la tabla.
void TestTableScan::lineAfterNestedTable_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("saved");
    QTest::newRow("fuera de la cita") << "> |a|b|\n> |---|---|\n> |1|2|\nAna vino ayer.\nY se fue."
                                      << "> |a|b|\n> |---|---|\n> |1|2|\n\nAna vino ayer. Y se fue.";
    QTest::newRow("con una barra") << "> |a|b|c|\n> |:-:|--:|---|\nAna | vino"
                                   << "> |a|b|c|\n> |:-:|--:|---|\n\nAna | vino";
    QTest::newRow("en la cita de fuera") << "> > |a|b|\n> > |---|---|\n> x"
                                         << "> > |a|b|\n> > |---|---|\n>\n> x";
    QTest::newRow("en la cita") << "> |a|b|\n> |---|---|\n> x" << "> |a|b|\n> |---|---|\n> |x| |";
    QTest::newRow("en la lista") << "- a\n\n  |a|b|\n  |---|---|\n  x"
                                 << "- a\n\n  |a|b|\n  |---|---|\n  |x| |";
    QTest::newRow("en una numerada") << "1. a\n\n   |a|b|\n   |---|---|\n   |1|2|\n   `x`"
                                     << "1.  a\n\n    |a|b|\n    |---|---|\n    |1|2|\n    |`x`| |";
    QTest::newRow("fuera de la lista") << "- a\n\n  |a|b|\n  |---|---|\nx y\nz"
                                       << "- a\n\n  |a|b|\n  |---|---|\n\nx y z";
}

void TestTableScan::lineAfterNestedTable()
{
    QFETCH(QString, md);
    QFETCH(QString, saved);
    for (int pass = 0; pass < 2; ++pass) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        md = mdtable::documentMarkdown(edit.document()).trimmed();
        QCOMPARE(md, saved);
    }
}

// Con menos columnas que la cabecera no es una tabla. Qt la leía igual, y perdía las que sobraban.
void TestTableScan::separatorTooShort_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("saved");
    QTest::newRow("sin barra") << "| Opción | Qué hace\n|-----------\n| -v | Más"
                               << "| Opción | Qué hace |----------- | -v | Más";
    QTest::newRow("una menos") << "|a|b|c|\n|---|---|\n|1|2|3|" << "|a|b|c| |---|---| |1|2|3|";
    QTest::newRow("sin barra delante") << "a | b\n---|\n1 | 2" << "a | b ---| 1 | 2";
    QTest::newRow("en una cita") << "> |a|b|c|\n> |:--|---|" << "> |a|b|c| |:--|---|";
    QTest::newRow("en una lista") << "- |a|b|c|\n  |---|---|" << "- |a|b|c| |---|---|";
    QTest::newRow("la barra es de un código") << "|`a|b`|c|\n|---|---|\n|1|2|"
                                              << "|`a\\|b`|c|\n|---|---|\n|1  |2|";
}

void TestTableScan::separatorTooShort()
{
    QFETCH(QString, md);
    QFETCH(QString, saved);
    for (int pass = 0; pass < 2; ++pass) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        md = mdtable::documentMarkdown(edit.document()).trimmed();
        QCOMPARE(md, saved);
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
