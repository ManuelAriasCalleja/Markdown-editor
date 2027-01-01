#include <QtTest>

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextTable>

#include "csvtable.h"
#include "markdownrender.h"
#include "tableedit.h"

// Pruebas de la detección TSV/CSV y su conversión a tabla Markdown (mdcsvtable).
class TestCsvTable : public QObject
{
    Q_OBJECT
private slots:
    void detectsTabSeparated();
    void detectsCommaWithMultipleRows();
    void prefersTabOverComma();
    void rejectsProseWithCommas();
    void rejectsSingleColumn();
    void rejectsEmpty();
    void padsShortRows();
    void toMarkdownBuildsHeaderAndSeparator();
    void escapesPipeInCells();
    void roundTripsThroughMarkdown();
    void quotedFields_data();
    void quotedFields();
    void cellsAreLiteral_data();
    void cellsAreLiteral();
    void signsDoNotReachTheNextCell();
};

void TestCsvTable::detectsTabSeparated()
{
    const auto d = mdcsvtable::detectDelimited(QStringLiteral("a\tb\tc\n1\t2\t3"));
    QVERIFY(d.ok);
    QCOMPARE(d.rows.size(), 2);
    QCOMPARE(d.rows.at(0), (QStringList{"a", "b", "c"}));
    QCOMPARE(d.rows.at(1), (QStringList{"1", "2", "3"}));
}

void TestCsvTable::detectsCommaWithMultipleRows()
{
    const auto d = mdcsvtable::detectDelimited(QStringLiteral("a,b\n1,2\n3,4"));
    QVERIFY(d.ok);
    QCOMPARE(d.rows.size(), 3);
    QCOMPARE(d.rows.at(2), (QStringList{"3", "4"}));
}

void TestCsvTable::prefersTabOverComma()
{
    // Una celda con coma pero separada por tabuladores: el TAB manda.
    const auto d = mdcsvtable::detectDelimited(QStringLiteral("a\t1,5\nb\t2,5"));
    QVERIFY(d.ok);
    QCOMPARE(d.rows.at(0), (QStringList{"a", "1,5"}));
}

void TestCsvTable::rejectsProseWithCommas()
{
    // Una sola línea con comas es probablemente prosa, no una tabla.
    QVERIFY(!mdcsvtable::detectDelimited(QStringLiteral("uno, dos y tres")).ok);
    // Dos líneas pero solo una con coma: tampoco.
    QVERIFY(!mdcsvtable::detectDelimited(QStringLiteral("uno, dos\nsin coma aquí")).ok);
}

void TestCsvTable::rejectsSingleColumn()
{
    QVERIFY(!mdcsvtable::detectDelimited(QStringLiteral("solo\ntexto\nsin\ndelimitador")).ok);
}

void TestCsvTable::rejectsEmpty()
{
    QVERIFY(!mdcsvtable::detectDelimited(QString()).ok);
    QVERIFY(!mdcsvtable::detectDelimited(QStringLiteral("\n\n")).ok);
}

void TestCsvTable::padsShortRows()
{
    const auto d = mdcsvtable::detectDelimited(QStringLiteral("a\tb\tc\n1\t2"));
    QVERIFY(d.ok);
    QCOMPARE(d.rows.at(1).size(), 3);       // rellenada a 3 columnas
    QCOMPARE(d.rows.at(1).at(2), QString());  // celda vacía añadida
}

void TestCsvTable::toMarkdownBuildsHeaderAndSeparator()
{
    const QString md = mdcsvtable::toMarkdownTable({{"a", "b"}, {"1", "2"}});
    const QStringList lines = md.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    QCOMPARE(lines.at(0), QStringLiteral("| a | b |"));
    QCOMPARE(lines.at(1), QStringLiteral("| --- | --- |"));
    QCOMPARE(lines.at(2), QStringLiteral("| 1 | 2 |"));
}

void TestCsvTable::escapesPipeInCells()
{
    const QString md = mdcsvtable::toMarkdownTable({{"a|b", "c"}});
    QVERIFY(md.contains(QStringLiteral("a\\|b")));  // la barra se escapa, no parte la celda
}

void TestCsvTable::roundTripsThroughMarkdown()
{
    // El Markdown generado debe parsearse de vuelta como una QTextTable real.
    const QString md = mdcsvtable::toMarkdownTable({{"Col A", "Col B"}, {"1", "2"}});
    QTextDocument doc;
    doc.setMarkdown(md);

    QTextTable *table = nullptr;
    for (QTextBlock b = doc.begin(); b != doc.end() && !table; b = b.next())
        table = QTextCursor(b).currentTable();
    QVERIFY(table != nullptr);
    QCOMPARE(table->columns(), 2);
    QCOMPARE(table->rows(), 2);  // cabecera + una fila de datos
}

void TestCsvTable::quotedFields_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QList<QStringList>>("rows");
    QTest::newRow("separador dentro") << "nombre,ciudad\n\"Perez, Ana\", \"C/ Mayor, 3\""
                                      << QList<QStringList>{{"nombre", "ciudad"}, {"Perez, Ana", "C/ Mayor, 3"}};
    QTest::newRow("comillas dobladas") << "a,b\n\"di \"\"hola\"\"\",x"
                                       << QList<QStringList>{{"a", "b"}, {"di \"hola\"", "x"}};
    QTest::newRow("salto dentro") << "a,b\n\"uno\ndos\",x" << QList<QStringList>{{"a", "b"}, {"uno dos", "x"}};
    QTest::newRow("salto dentro, con tabuladores")
        << "a\tb\r\n\"uno\r\ndos\"\tx\r\n" << QList<QStringList>{{"a", "b"}, {"uno dos", "x"}};
    QTest::newRow("comillas sueltas") << "a\tb\n\"Ana\" y otros\t5\" x"
                                      << QList<QStringList>{{"a", "b"}, {"\"Ana\" y otros", "5\" x"}};
    QTest::newRow("comillas de ídem") << "p\tq\nPan\t1\n\"\t2\n\"\t3"
        << QList<QStringList>{{"p", "q"}, {"Pan", "1"}, {"\"", "2"}, {"\"", "3"}};
    QTest::newRow("comillas de ídem al final") << "a\tb\nx\t\"\n\"\ty"
        << QList<QStringList>{{"a", "b"}, {"x", "\""}, {"\"", "y"}};
    QTest::newRow("comillas de celdas distintas") << "a\tb\n\"hola\tx\ny\tmundo\""
        << QList<QStringList>{{"a", "b"}, {"\"hola", "x"}, {"y", "mundo\""}};
    QTest::newRow("tabulador dentro") << "a\tb\n\"uno\tdos\"\tx"
                                      << QList<QStringList>{{"a", "b"}, {"uno dos", "x"}};
    QTest::newRow("tabulador dentro, en todas las filas")
        << "\"a\tb\"\tc\n\"d\te\"\tf" << QList<QStringList>{{"a b", "c"}, {"d e", "f"}};
    QTest::newRow("tabulador y salto dentro") << "a\tb\tc\n\"uno\tdos\ntres\"\tx\ty"
                                              << QList<QStringList>{{"a", "b", "c"}, {"uno dos tres", "x", "y"}};
    QTest::newRow("dos celdas entre comillas") << "a\tb\n\"hola\tmundo\""
                                               << QList<QStringList>{{"a", "b"}, {"\"hola", "mundo\""}};
    QTest::newRow("sin cerrar") << "a\tb\n\"x\ty" << QList<QStringList>{{"a", "b"}, {"\"x", "y"}};
    QTest::newRow("punto y coma") << "a;b\n1,5;2,5" << QList<QStringList>{{"a", "b"}, {"1,5", "2,5"}};
    QTest::newRow("coma con puntos y comas sueltos")
        << "a,b\nx; y,2" << QList<QStringList>{{"a", "b"}, {"x; y", "2"}};
    const QList<QStringList> notes{{"id", "nota", "valor"}, {"1", "uno dos", "3"}, {"2", "tres", "4"}};
    QTest::newRow("coma con un tabulador dentro") << "id,nota,valor\n1,uno\tdos,3\n2,tres,4" << notes;
    QTest::newRow("coma con un tabulador entre comillas")
        << "id,nota,valor\n1,\"uno\tdos\",3\n2,tres,4" << notes;
    QTest::newRow("punto y coma con un tabulador dentro")
        << "id;nota;valor\n1;uno\tdos;3\n2;tres;4" << notes;
    QTest::newRow("tabuladores con una fila sin ninguno")
        << "a\tb\n1,5\t2\nx,y" << QList<QStringList>{{"a", "b"}, {"1,5", "2"}, {"x,y", ""}};
    QTest::newRow("tabuladores bajo un título con una coma")
        << "Concepto, importe\nPan\t1,5\nVino\t2,5"
        << QList<QStringList>{{"Concepto, importe", ""}, {"Pan", "1,5"}, {"Vino", "2,5"}};
    QTest::newRow("tabuladores bajo un título con un punto y coma")
        << "Ventas; 2024\nEne\ta; b" << QList<QStringList>{{"Ventas; 2024", ""}, {"Ene", "a; b"}};
}

void TestCsvTable::quotedFields()
{
    QFETCH(QString, text);
    const auto d = mdcsvtable::detectDelimited(text);
    QVERIFY(d.ok);
    QTEST(d.rows, "rows");
}

void TestCsvTable::cellsAreLiteral_data()
{
    QTest::addColumn<QString>("text");
    for (const char *text : {"C:\\dir\\|x", "C:\\dir\\", "<b>x</b>", "List<int>", "1*2*3", "**x**", "H~2~O", "$x^2$",
                             "x^2^", "`a`", "``", "[x](y)", "[^1]", "![a](b)", "_a_ b_c", "&amp; &lt;", "a|b",
                             "https://x.es/a_b_c?d=1&e", "https://x.es/a_b]", "([https://x.es/a_b_c*)", "https://x.es/a_b_c>c",
                             "<.http://x.es/a_b_c#://", "_<*a://", ".><http://x.es/a_b__>", "~~[[^1] [^1](u)", "a[^1]<b>",
                             "https://x.es/a_b_c/[^1]<http://x.es>", "=www.x.es*a*[b]", "ftp://x.es[x]a@b.com",
                             "5 * 3 = 15", "x < y"})
        QTest::newRow(text) << QString::fromUtf8(text);
}

void TestCsvTable::cellsAreLiteral()
{
    QFETCH(QString, text);
    const QString md = mdcsvtable::toMarkdownTable({{"a", "b"}, {text, "z"}, {"3", "4"}});
    QTextEdit edit;
    // Recién pegada, y otra vez tras guardarla y abrirla.
    for (const QString &source : {md, QString()}) {
        mdrender::setMarkdownWithExtensions(
            &edit, source.isNull() ? mdtable::documentMarkdown(edit.document()) : source);
        QTextTable *table = nullptr;
        for (QTextBlock b = edit.document()->begin(); b.isValid() && !table; b = b.next())
            table = QTextCursor(b).currentTable();
        QVERIFY(table);
        QCOMPARE(table->rows(), 3);
        QCOMPARE(table->columns(), 2);
        const auto textAt = [table](int r, int c) {
            return table->cellAt(r, c).firstCursorPosition().block().text();
        };
        QCOMPARE(textAt(1, 0), text);
        for (auto it = table->cellAt(1, 0).firstCursorPosition().block().begin(); !it.atEnd(); ++it) {
            const QTextCharFormat format = it.fragment().charFormat();
            QVERIFY2(!format.fontItalic() && !format.fontStrikeOut() && !format.fontFixedPitch()
                         && format.verticalAlignment() == QTextCharFormat::AlignNormal,
                     qPrintable(it.fragment().text()));
        }
        QCOMPARE(textAt(1, 1), QStringLiteral("z"));
        QCOMPARE(textAt(2, 1), QStringLiteral("4"));
    }
}

// Un signo suelto de una celda no puede emparejarse con el de la siguiente.
void TestCsvTable::signsDoNotReachTheNextCell()
{
    const QStringList cells{"!x y[[&amp;", ".[^1](u)<T>", "<a://", "x> [", "http://x.es/a[", "[^1](u)",
                            "_<*a://", "_>-__"};
    for (qsizetype i = 0; i < cells.size(); i += 2) {
        QTextEdit edit;
        const QString md = mdcsvtable::toMarkdownTable({{"a", "b"}, cells.mid(i, 2)});
        for (const QString &source : {md, QString()}) {
            mdrender::setMarkdownWithExtensions(
                &edit, source.isNull() ? mdtable::documentMarkdown(edit.document()) : source);
            QStringList found;
            for (QTextBlock b = edit.document()->begin(); b.isValid(); b = b.next())
                if (const QTextCursor c(b); c.currentTable() && c.currentTable()->cellAt(c).row() == 1)
                    found << b.text();
            QCOMPARE(found, cells.mid(i, 2));
        }
    }
}

QTEST_MAIN(TestCsvTable)
#include "tst_csvtable.moc"
