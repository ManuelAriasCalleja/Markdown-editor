#include <QtTest>

#include <limits>
#include <QTextCursor>
#include <QElapsedTimer>
#include <QTextBlock>
#include <QTextDocument>

#include "tableedit.h"
#include "codeblock.h"
#include "markdownrender.h"

// Pruebas de la localización del grupo de un bloque de código (mdcodeblock).
class TestCodeBlock : public QObject
{
    Q_OBJECT
private slots:
    void lineSeparatorIsAnotherLine_data();
    void lineSeparatorIsAnotherLine();
    void joinedTextTakesTheFormatOfTheCode_data();
    void joinedTextTakesTheFormatOfTheCode();
    void deeplyNestedCodeLoadsInLinearTime();
    void entitiesInALongParagraphLoadInLinearTime();
    void groupSpansTheFenceAndReadsLanguage();
    void groupTextJoinsLines();
    void invalidOutsideAFence();

private:
    static void load(QTextDocument &doc, const QString &md)
    {
        doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
        mdrender::renderPasses(&doc);
    }
    // Número del primer bloque cuyo texto empieza por `prefix`.
    static int blockNumStarting(const QTextDocument &doc, const QString &prefix)
    {
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next())
            if (b.text().startsWith(prefix))
                return b.blockNumber();
        return -1;
    }
};

void TestCodeBlock::groupSpansTheFenceAndReadsLanguage()
{
    QTextDocument doc;
    load(doc, QStringLiteral("Antes\n\n```python\nx = 1\ny = 2\n```\n\nDespués\n"));
    const int inside = blockNumStarting(doc, QStringLiteral("x = 1"));
    QVERIFY(inside >= 0);
    const mdcodeblock::Group g = mdcodeblock::groupAt(&doc, inside);
    QVERIFY(g.valid);
    QCOMPARE(g.language, QStringLiteral("python"));
    // El grupo abarca ambas líneas de código y ninguna de prosa.
    QCOMPARE(blockNumStarting(doc, QStringLiteral("y = 2")), g.lastBlock);
    QCOMPARE(g.firstBlock, inside);
}

void TestCodeBlock::groupTextJoinsLines()
{
    QTextDocument doc;
    load(doc, QStringLiteral("```\nuno\ndos\n```\n"));
    const int inside = blockNumStarting(doc, QStringLiteral("uno"));
    const mdcodeblock::Group g = mdcodeblock::groupAt(&doc, inside);
    QVERIFY(g.valid);
    QCOMPARE(mdcodeblock::groupText(&doc, g), QStringLiteral("uno\ndos"));
}

void TestCodeBlock::invalidOutsideAFence()
{
    QTextDocument doc;
    load(doc, QStringLiteral("Solo prosa, sin código.\n"));
    QVERIFY(!mdcodeblock::groupAt(&doc, 0).valid);
}

// Un U+2028 dentro del código se guardaba como tal, y el programa de quien lo leyera no lo veía.
void TestCodeBlock::lineSeparatorIsAnotherLine_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("saved");
    QTest::newRow("suelto") << "```c\ncod\ndos\n```" << "```c\ncod\nxyz\ndos\n```";
    QTest::newRow("en una cita") << "> ```c\n> cod\n> dos\n> ```"
                                 << "> ```c\n> cod\n> xyz\n> dos\n> ```";
    QTest::newRow("en una lista") << "- a\n\n  ```c\n  cod\n  dos\n  ```"
                                  << "- a\n\n  ```c\n  cod\n  xyz\n  dos\n  ```";
    QTest::newRow("sangrado") << "a\n\n    cod\n    dos" << "a\n\n    cod\n    xyz\n    dos";
}

void TestCodeBlock::lineSeparatorIsAnotherLine()
{
    QFETCH(QString, md);
    QFETCH(QString, saved);
    QTextDocument doc;
    load(doc, md);
    QTextCursor c = doc.find(QStringLiteral("cod"));
    c.setPosition(c.selectionEnd());
    c.insertText(QString(QChar::LineSeparator) + QStringLiteral("xyz"));
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(), saved);
}

// Suprimir al final de un código le une el párrafo siguiente, con sus formatos: Qt escribía las
// marcas dentro de la valla, y se veían como texto.
void TestCodeBlock::joinedTextTakesTheFormatOfTheCode_data()
{
    QTest::addColumn<QString>("rest");
    QTest::addColumn<QString>("saved");
    QTest::newRow("énfasis") << "uno **neg** *cur*" << "```c\ncoduno neg cur\n```";
    QTest::newRow("enlace, código e imagen") << "[e](http://a.b) y `c` ![f](g.png)"
                                             << "```c\ncode y c ![f](g.png)\n```";
    QTest::newRow("fórmula") << "uno $x^2$ y" << "```c\ncoduno $x^2$ y\n```";
}

void TestCodeBlock::joinedTextTakesTheFormatOfTheCode()
{
    QFETCH(QString, rest);
    QFETCH(QString, saved);
    QTextDocument doc;
    load(doc, QStringLiteral("```c\ncod\n```\n") + rest);
    QTextCursor c = doc.find(QStringLiteral("cod"));
    c.setPosition(c.selectionEnd());
    c.deleteChar();
    const QString first = mdtable::documentMarkdown(&doc).trimmed();
    QCOMPARE(first, saved);
    QTextDocument again;
    load(again, first);
    QCOMPARE(mdtable::documentMarkdown(&again).trimmed(), saved);
}

// Cada línea se comparaba con todas las de arriba. La cuenta es de líneas, no de milisegundos.
void TestCodeBlock::deeplyNestedCodeLoadsInLinearTime()
{
    const auto time = [](int count) {
        QString md = QStringLiteral("- a\n");
        for (int i = 0; i < count; ++i)
            md += QStringLiteral("\n      <b>c</b>\n      ```\n");
        qint64 best = std::numeric_limits<qint64>::max();
        for (int i = 0; i < 3; ++i) {
            QElapsedTimer timer;
            timer.start();
            mdrender::protect(md);
            best = qMin(best, timer.nsecsElapsed());
        }
        return best;
    };
    const qint64 one = time(1500);
    const qint64 four = time(6000);
    QVERIFY2(four < one * 9, qPrintable(QStringLiteral("%1 → %2").arg(one).arg(four)));
}

// Muchas entidades en un mismo párrafo: cada una se cambiaba releyéndolo entero.
void TestCodeBlock::entitiesInALongParagraphLoadInLinearTime()
{
    const auto time = [](int count) {
        const QString md = QStringLiteral("a &amp; b &copy; **c &lt; d**\n").repeated(count);
        qint64 best = std::numeric_limits<qint64>::max();
        for (int i = 0; i < 3; ++i) {
            QTextDocument doc;
            QElapsedTimer timer;
            timer.start();
            load(doc, md);
            best = qMin(best, timer.nsecsElapsed());
        }
        return best;
    };
    const qint64 one = time(1000);
    const qint64 four = time(4000);
    QVERIFY2(four < one * 9, qPrintable(QStringLiteral("%1 → %2").arg(one).arg(four)));
}

QTEST_MAIN(TestCodeBlock)
#include "tst_codeblock.moc"
