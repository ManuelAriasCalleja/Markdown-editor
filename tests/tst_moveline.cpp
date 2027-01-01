#include <QtTest>
#include <QTextDocument>

#include "moveline.h"

// Pruebas de los comandos de línea puros (mdmoveline).
class TestMoveLine : public QObject
{
    Q_OBJECT
private slots:
    void moveUpSwaps();
    void moveUpAtTopIsNoOp();
    void moveDownSwaps();
    void moveDownAtBottomIsNoOp();
    void duplicateInsertsCopyBelow();
    void removeLineDropsIt();
    void removeOnlyLineLeavesEmpty();
    void joinNextMergesTrimming();
    void joinAtBottomIsNoOp();
    void outOfRangeIsNoOp();
    void findsTheSamePlace();
    void tellsIfTheLineHasChanged();
    void findsTheSameLineWhenTidied();
    void differenceIsTheShortest();
};

static QStringList L(std::initializer_list<const char *> xs)
{
    QStringList out;
    for (const char *x : xs)
        out << QString::fromUtf8(x);
    return out;
}

void TestMoveLine::moveUpSwaps()
{
    const auto r = mdmoveline::moveUp(L({"a", "b", "c"}), 1);
    QCOMPARE(r.lines, L({"b", "a", "c"}));
    QCOMPARE(r.line, 0);
}

void TestMoveLine::moveUpAtTopIsNoOp()
{
    const auto r = mdmoveline::moveUp(L({"a", "b"}), 0);
    QCOMPARE(r.lines, L({"a", "b"}));
    QCOMPARE(r.line, 0);
}

void TestMoveLine::moveDownSwaps()
{
    const auto r = mdmoveline::moveDown(L({"a", "b", "c"}), 1);
    QCOMPARE(r.lines, L({"a", "c", "b"}));
    QCOMPARE(r.line, 2);
}

void TestMoveLine::moveDownAtBottomIsNoOp()
{
    const auto r = mdmoveline::moveDown(L({"a", "b"}), 1);
    QCOMPARE(r.lines, L({"a", "b"}));
    QCOMPARE(r.line, 1);
}

void TestMoveLine::duplicateInsertsCopyBelow()
{
    const auto r = mdmoveline::duplicate(L({"a", "b"}), 0);
    QCOMPARE(r.lines, L({"a", "a", "b"}));
    QCOMPARE(r.line, 0);
}

void TestMoveLine::removeLineDropsIt()
{
    const auto r = mdmoveline::removeLine(L({"a", "b", "c"}), 1);
    QCOMPARE(r.lines, L({"a", "c"}));
    QCOMPARE(r.line, 1);  // el cursor pasa a la que ocupa su lugar
    const auto last = mdmoveline::removeLine(L({"a", "b"}), 1);
    QCOMPARE(last.line, 0);  // borrar la última sube el cursor
}

void TestMoveLine::removeOnlyLineLeavesEmpty()
{
    const auto r = mdmoveline::removeLine(L({"solo"}), 0);
    QCOMPARE(r.lines, QStringList{QString()});
    QCOMPARE(r.line, 0);
}

void TestMoveLine::joinNextMergesTrimming()
{
    const auto r = mdmoveline::joinNext(L({"hola  ", "   mundo"}), 0);
    QCOMPARE(r.lines, L({"hola mundo"}));
    QCOMPARE(r.line, 0);
    // Línea vacía + siguiente: sin espacio sobrante al principio.
    QCOMPARE(mdmoveline::joinNext(L({"", "x"}), 0).lines, L({"x"}));
}

void TestMoveLine::joinAtBottomIsNoOp()
{
    const auto r = mdmoveline::joinNext(L({"a", "b"}), 1);
    QCOMPARE(r.lines, L({"a", "b"}));
}

void TestMoveLine::outOfRangeIsNoOp()
{
    QCOMPARE(mdmoveline::moveUp(L({"a"}), 5).lines, L({"a"}));
    QCOMPARE(mdmoveline::duplicate(L({"a"}), -1).lines, L({"a"}));
    QCOMPARE(mdmoveline::removeLine(L({"a"}), 9).lines, L({"a"}));
}

void TestMoveLine::findsTheSamePlace()
{
    const auto moved = [](const char *before, int position, const char *after) {
        return mdmoveline::movedPosition(QString::fromUtf8(before), QString::fromUtf8(after),
                                         position, QLatin1Char('\n'));
    };
    QCOMPARE(moved("a\nb\nc", 2, "a\nb\nX\nc"), 2);   // cambia lo de detrás
    QCOMPARE(moved("a\nb\nc", 4, "X\na\nb\nc"), 6);   // y lo de delante
    QCOMPARE(moved("A\nx\nB\ny\nC\nz", 7, "A\nx\nC\nz\nB\ny"), 11);  // un trozo que se mueve
    // Dos párrafos iguales: el que tiene lo mismo alrededor, y no el más cercano.
    QCOMPARE(moved("0\nB\nx\nq\nC\nx\nr\n1", 5, "0\nC\nx\nr\nB\nx\nq\n1"), 11);
    // En el borde de lo que cambia: el párrafo se ha movido, aunque empiece o acabe como el otro.
    QCOMPARE(moved("0\nA\nx\nB\ny\n1", 2, "0\nB\ny\nA\nx\n1"), 6);
    QCOMPARE(moved("0\nA\nx\nB\ny\n1", 9, "0\nB\ny\nA\nx\n1"), 5);
    QCOMPARE(moved("0\nCap 1\nx\nCap 2\ny", 5, "0\nCap 2\ny\nCap 1\nx"), 13);
    QCOMPARE(moved("a\nx\nx\nb", 5, "a\nx\nxy\nb"), 5);  // ha cambiado él, no se ha ido al de arriba
    QCOMPARE(moved("a\nx\nb", 0, "\nx\nb"), 0);
    QCOMPARE(moved("a\nb", 3, ""), 0);
    // Las celdas de una tabla son párrafos: cambiar lo de encima no cambia el suyo.
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("uno\n\n|a|b|\n|-|-|\n|c|dos|\n\nfin"));
    const QString before = doc.toRawText();
    const QString after = QString(before).replace(QLatin1String("uno"), QLatin1String("uno dos"))
                          + QLatin1String(" y otra");
    const int position = int(before.indexOf(QLatin1String("dos"))) + 1;
    QCOMPARE(mdmoveline::movedPosition(before, after, position), position + 4);
}

void TestMoveLine::tellsIfTheLineHasChanged()
{
    const auto changed = [](const char *before, int position, const char *after) {
        return mdmoveline::paragraphChanged(QString::fromUtf8(before), QString::fromUtf8(after),
                                            position, QLatin1Char('\n'));
    };
    QVERIFY(!changed("a\nb\nc", 2, "c\nb\na"));  // se ha movido
    QVERIFY(changed("a\nb\nc", 2, "a\nbx\nc"));
    QVERIFY(changed("a\na", 0, "ax\na"));
    QVERIFY(!changed("x\n\n\ny", 2, "xx\n\n\ny"));
    QVERIFY(changed("a", 1, ""));
}

void TestMoveLine::findsTheSameLineWhenTidied()
{
    const QString before = QStringLiteral("* a  \t\n\n\n\n* bc\n\n\n* d\n");
    const QString after = QStringLiteral("- a\n\n- bc\n\n- d\n");
    QCOMPARE(mdmoveline::tidiedPosition(before, after, 0), 0);
    QCOMPARE(mdmoveline::tidiedPosition(before, after, int(before.indexOf(QLatin1String("* bc")))), 5);
    QCOMPARE(mdmoveline::tidiedPosition(before, after, int(before.indexOf(QLatin1Char('c')))), 8);
    QCOMPARE(mdmoveline::tidiedPosition(before, after, 8), 4);  // en una línea en blanco
    QCOMPARE(mdmoveline::tidiedPosition(before, after, int(before.size())), int(after.size()));
}

void TestMoveLine::differenceIsTheShortest()
{
    const mdmoveline::Change change =
        mdmoveline::difference(QStringLiteral("a\nb\nc"), QStringLiteral("a\nb\nb\nc"));
    QCOMPARE(change.position, 4);
    QCOMPARE(change.removed, 0);
    QCOMPARE(change.added, QStringLiteral("b\n"));
    // No parte por la mitad un signo de dos unidades.
    const mdmoveline::Change emoji =
        mdmoveline::difference(QStringLiteral("😀"), QStringLiteral("😁"));
    QCOMPARE(emoji.removed, 2);
    QCOMPARE(emoji.added, QStringLiteral("😁"));
}

QTEST_MAIN(TestMoveLine)
#include "tst_moveline.moc"
