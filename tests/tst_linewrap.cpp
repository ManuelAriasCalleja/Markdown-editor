#include <QtTest>

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "markdownrender.h"
#include "tableedit.h"

// Pruebas de los saltos de línea de los párrafos largos (linewrap): Qt parte a 80 columnas
// también donde no hay ningún espacio, y al reabrir aparecía uno que nadie había escrito.
class TestLineWrap : public QObject
{
    Q_OBJECT

private slots:
    void textIsNotChanged_data();
    void textIsNotChanged();
    void longWordsKeepEveryLetter_data();
    void longWordsKeepEveryLetter();
    void longParagraphsAreWrapped();
    void linesNeverOpenABlock_data();
    void linesNeverOpenABlock();
    void prefixIsRepeated();
    void hardSpacesSurvive();
    void linksAndHeadingsStayInOneLine();
    void quoteSignsAreKept_data();
    void quoteSignsAreKept();
    void loneTagDoesNotStartALine_data();
    void loneTagDoesNotStartALine();

private:
    static void load(QTextDocument &doc, const QString &md)
    {
        doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
        mdrender::renderPasses(&doc);
    }
    static QString save(const QString &md)
    {
        QTextDocument doc;
        load(doc, md);
        return mdtable::documentMarkdown(&doc);
    }
    static QString textOf(const QString &md)
    {
        QTextDocument doc;
        load(doc, md);
        QStringList out;
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next())
            if (!b.text().isEmpty())
                out << b.text();
        return out.join(QLatin1Char('\n'));
    }
    static QString filler(int columns)
    {
        return QStringLiteral("abc ").repeated(columns / 4 + 1).left(columns).trimmed();
    }
};

void TestLineWrap::textIsNotChanged_data()
{
    QTest::addColumn<QString>("tail");
    QTest::newRow("código y coma") << "`uno`, `dos`, `tres`, `cuatro`.";
    QTest::newRow("negrita y coma") << "**uno**, **dos**, **tres**, **cuatro**.";
    QTest::newRow("cursivas con espacios") << "*uno dos* tres *cuatro cinco* seis *siete ocho*.";
    QTest::newRow("tachado") << "~~uno~~; ~~dos~~; ~~tres~~";
    QTest::newRow("enlaces") << "([uno](u)), ([dos dos](v)), ([tres](w)).";
    QTest::newRow("paréntesis") << "(`uno`) (`dos`) (`tres`) (`cuatro`)";
    QTest::newRow("palabra larguísima") << QStringLiteral("x").repeated(120) + QStringLiteral(" `y` z");
    QTest::newRow("fórmula") << "$a+b$, $c+d$, $e+f$, $g+h$.";
    QTest::newRow("super y subíndice") << "x^2^, H~2~O, y^3^, CO~2~.";
    QTest::newRow("nota al pie") << "uno[^1], dos[^2], tres[^3], cuatro[^4].";
}

void TestLineWrap::textIsNotChanged()
{
    QFETCH(QString, tail);
    // Que el corte de las 80 columnas vaya cayendo en cada sitio de `tail`.
    for (int columns = 40; columns <= 84; ++columns) {
        for (const char *prefix : {"", "- ", "> ", "1.  "}) {
            const QString md = QLatin1String(prefix) + filler(columns) + QLatin1Char(' ') + tail;
            const QString once = save(md);
            QCOMPARE(textOf(once), textOf(md));
            QCOMPARE(save(once), once);
        }
    }
}

// Qt se come un carácter cada vez que parte una palabra: una dirección larga, o cualquier
// párrafo en chino.
void TestLineWrap::longWordsKeepEveryLetter_data()
{
    QTest::addColumn<QString>("word");
    QString letters;
    for (int i = 0; i < 400; ++i)
        letters += QChar(u'a' + i % 26);
    QString chinese;
    for (int i = 0; i < 400; ++i)
        chinese += i % 23 == 22 ? QChar(0xFF0C) : QChar(0x4E00 + i);
    QString emoji;
    for (int i = 0; i < 200; ++i)
        emoji += QString::fromUcs4(U"\U0001F600", 1);
    QTest::newRow("letras") << letters;
    QTest::newRow("chino") << chinese;
    QTest::newRow("emojis") << emoji;
    QTest::newRow("signos") << QStringLiteral("=+-*_~#.").repeated(40);
    QTest::newRow("dirección") << QStringLiteral("www/a_b-c?d=1&e=%20;").repeated(12);
}

void TestLineWrap::longWordsKeepEveryLetter()
{
    QFETCH(QString, word);
    for (const char *place : {"%1", "a %1 b", "- %1", "> %1", "## %1", "**%1**", "[%1](u)", "`%1`",
                              "|%1|b|\n|---|---|\n|c|%1|", "1. a\n\n   %1 `b` %1"}) {
        QTextDocument doc;
        load(doc, QString::fromLatin1(place).replace(QLatin1String("%1"), QStringLiteral("PALABRA")));
        // Como si se tecleara, para que los signos sean texto.
        for (QTextCursor c = doc.find(QStringLiteral("PALABRA")); !c.isNull();
             c = doc.find(QStringLiteral("PALABRA"), c))
            c.insertText(word, c.charFormat());
        const QString once = mdtable::documentMarkdown(&doc);
        QTextDocument again;
        load(again, once);
        QVERIFY2(again.toPlainText().simplified() == doc.toPlainText().simplified(),
                 qPrintable(QLatin1String(place) + QLatin1Char('\n') + once));
        QCOMPARE(mdtable::documentMarkdown(&again), once);
    }
}

void TestLineWrap::longParagraphsAreWrapped()
{
    const QStringList lines =
        save(QStringLiteral("palabra ").repeated(100).trimmed()).trimmed().split(QLatin1Char('\n'));
    QVERIFY(lines.size() > 9);
    for (const QString &line : lines) {
        QVERIFY2(line.size() <= 80, qPrintable(line));
        QVERIFY2(!line.endsWith(QLatin1Char(' ')), qPrintable(line));
    }
}

void TestLineWrap::linesNeverOpenABlock_data()
{
    QTest::addColumn<QString>("word");
    for (const char *word : {"-", "+", "*", "1.", "2024.", "3)", "#", "##", ">", "=", "===", "---", "```", "~~~", "|"})
        QTest::newRow(word) << word;
}

void TestLineWrap::linesNeverOpenABlock()
{
    QFETCH(QString, word);
    for (int columns = 60; columns <= 84; ++columns) {
        QTextDocument doc;
        doc.setPlainText(filler(columns) + QLatin1Char(' ') + word + QLatin1Char(' ')
                         + filler(20));
        const QString once = mdtable::documentMarkdown(&doc);
        QVERIFY2(textOf(once) == doc.toPlainText(), qPrintable(once));
    }
}

void TestLineWrap::prefixIsRepeated()
{
    const QString text = QStringLiteral("palabra ").repeated(20).trimmed();
    const auto secondLine = [](const QString &md) { return save(md).split(QLatin1Char('\n')).value(1); };
    QVERIFY(secondLine(QStringLiteral("> ") + text).startsWith(QStringLiteral("> palabra")));
    QVERIFY(secondLine(QStringLiteral("- ") + text).startsWith(QStringLiteral("  palabra")));
    QVERIFY(secondLine(QStringLiteral("10. ") + text).startsWith(QStringLiteral("    palabra")));
}

void TestLineWrap::hardSpacesSurvive()
{
    const QString hard = QStringLiteral("10") + QChar(QChar::Nbsp) + QStringLiteral("km ");
    const QString md = hard.repeated(40).trimmed();
    QCOMPARE(textOf(save(md)), textOf(md));
    QCOMPARE(save(md).count(QChar(QChar::Nbsp)), 40);
}

void TestLineWrap::linksAndHeadingsStayInOneLine()
{
    const QString link = QStringLiteral("[") + filler(70) + QStringLiteral("](https://a.es/b)");
    QVERIFY2(save(filler(40) + QLatin1Char(' ') + link).contains(link), qPrintable(link));
    const QString heading = QStringLiteral("## ") + filler(150) + QStringLiteral(" `a` *b c*");
    QCOMPARE(save(heading).trimmed(), heading);
}

// Si al partir la línea una `>` del texto quedaba la primera, se tomaba por la de una cita.
void TestLineWrap::quoteSignsAreKept_data()
{
    QTest::addColumn<QString>("prefix");
    QTest::addColumn<QString>("end");
    for (const char *prefix : {"", "* ", "> ", "> 1.  "})
        for (const char *end : {"<<tjf@gmail.com>>", "[ab](u)>, c d", "`x`> z", "**z**>"})
            QTest::addRow("%s%s", prefix, end) << QString::fromLatin1(prefix) << QString::fromLatin1(end);
}

void TestLineWrap::quoteSignsAreKept()
{
    QFETCH(QString, prefix);
    QFETCH(QString, end);
    for (int length = 4; length < 90; ++length) {
        const QString md = prefix + filler(length) + QLatin1Char(' ') + end;
        const QString once = save(md);
        QCOMPARE(textOf(once), textOf(md));
        QVERIFY2(textOf(once).contains(QLatin1Char('>')), qPrintable(once));
        QCOMPARE(save(once), once);
    }
}

void TestLineWrap::loneTagDoesNotStartALine_data()
{
    QTest::addColumn<QString>("md");
    const QString link = QStringLiteral("[un enlace que es largo](http://ejemplo.com/una/direccion/muy/larga/de/verdad.html)");
    QTest::newRow("br") << QStringLiteral("<br> ") + link;
    QTest::newRow("de cierre") << QStringLiteral("</b> ") + link;
    QTest::newRow("en una lista") << QStringLiteral("- <br> ") + link;
    QTest::newRow("en una cita") << QStringLiteral("> <br> ") + link;
    QTest::newRow("con atributos")
        << QStringLiteral("<img src=\"logo.png\" width=\"50\" alt=\"una imagen con un texto muy largo de verdad\"> **Nombre**");
    QTest::newRow("en una nota al pie") << QStringLiteral("x[^1]\n\n[^1]: <br> ") + link;
    QTest::newRow("en una nota citada") << QStringLiteral("x[^1]\n\n> [^1]: <br> ") + link;
    // Lo que va en la línea de debajo del rótulo solo ya no es de la nota.
    QTest::newRow("nota que empieza por un enlace") << QStringLiteral("x[^nota]\n\n[^nota]: ") + link;
}

void TestLineWrap::loneTagDoesNotStartALine()
{
    QFETCH(QString, md);
    const QString once = save(md);
    QCOMPARE(once.trimmed(), md);
    QCOMPARE(save(once), once);
}

QTEST_MAIN(TestLineWrap)
#include "tst_linewrap.moc"
