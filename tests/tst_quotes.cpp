#include <QtTest>

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextEdit>

#include "admonitions.h"
#include "blockconstructs.h"
#include "markdownrender.h"
#include "quotes.h"
#include "tableedit.h"

class TestQuotes : public QObject
{
    Q_OBJECT
private slots:
    void savedAsWritten_data();
    void savedAsWritten();
    void typingStaysInTheQuote();
    void quoteAfterAdmonitionIsPlain();
    void buttonTakesOnlyItsQuote();
    void undoAndRedo();
};

namespace {

// Lo que se guarda, sin los espacios finales ni las líneas en blanco de más que pone Qt.
QString saved(const QTextEdit &edit)
{
    static const QRegularExpression trailing(QStringLiteral(" +(?=\n|$)"));
    static const QRegularExpression blanks(QStringLiteral("\n{3,}"));
    static const QRegularExpression afterList(QStringLiteral("\n>[> ]*(?=\n\n|$)"));
    return mdtable::documentMarkdown(edit.document())
        .remove(trailing).replace(blanks, QStringLiteral("\n\n")).trimmed().remove(afterList);
}

}  // namespace

void TestQuotes::savedAsWritten_data()
{
    QTest::addColumn<QString>("md");
    // Todas las parejas de lo que puede haber en una cita, seguidas y en la misma.
    const QList<QPair<const char *, QString>> kinds = {
        {"párrafo", QStringLiteral("a")},
        {"dos párrafos", QStringLiteral("a\n\nb")},
        {"encabezado", QStringLiteral("## t")},
        {"lista", QStringLiteral("- a\n- b")},
        {"código", QStringLiteral("```\nc\n```")},
        {"tabla", QStringLiteral("|a|b|\n|---|---|\n|1|2|")},
        {"tabla sin filas", QStringLiteral("|a|b|\n|---|:-:|")},
        {"aviso", QStringLiteral("[!TIP]\na")},
        {"fórmula", QStringLiteral("$x^2$")},
        {"cita", QStringLiteral("> a")},
    };
    const auto quoted = [](const QString &md) {
        QStringList lines = md.split(QLatin1Char('\n'));
        for (QString &line : lines)
            line = line.isEmpty() ? QStringLiteral(">") : QStringLiteral("> ") + line;
        return lines.join(QLatin1Char('\n'));
    };
    for (const auto &a : kinds)
        for (const auto &b : kinds) {
            const QString apart = quoted(a.second) + "\n\n" + quoted(b.second);
            QTest::addRow("%s y %s", a.first, b.first) << apart;
            QTest::addRow("%s y %s, dentro de otra", a.first, b.first)
                << quoted(apart);
        }
    QTest::newRow("la misma") << "> a\n>\n> b";
    QTest::newRow("tres") << "> a\n\n> b\n\n> c";
    QTest::newRow("dos de dos") << "> a\n>\n> b\n\n> c\n>\n> d";
    QTest::newRow("con otra dentro") << "> a\n\n> > b\n>\n> > c\n>\n> d\n\n> e";
    QTest::newRow("dos niveles de golpe") << "> > a\n\n> > b";
    QTest::newRow("en una lista") << "- a\n\n  > b\n\n  > c\n\n- d";
    QTest::newRow("con texto en medio") << "> a\n\nb\n\n> c";
    QTest::newRow("código sangrado") << "a\n\n    > b\n\n    > c";
    QTest::newRow("código vallado") << "```\n> b\n\n> c\n```";
}

void TestQuotes::savedAsWritten()
{
    QFETCH(QString, md);
    for (int pass = 0; pass < 2; ++pass) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, md);
        for (QTextBlock b = edit.document()->begin(); b.isValid(); b = b.next())
            QVERIFY(!b.text().contains(QChar(0xFDE6)));
        QCOMPARE(saved(edit), md);
    }
}

// Los párrafos que se escriben en una cita son de ella.
void TestQuotes::typingStaysInTheQuote()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("> a\n\n> b"));
    QTextCursor c = edit.document()->find(QStringLiteral("b"));
    c.movePosition(QTextCursor::EndOfBlock);
    c.insertBlock();
    c.insertText(QStringLiteral("c"));
    c = edit.document()->find(QStringLiteral("a"));
    c.movePosition(QTextCursor::EndOfBlock);
    c.insertBlock();
    c.insertText(QStringLiteral("z"));
    QCOMPARE(saved(edit), QStringLiteral("> a\n>\n> z\n\n> b\n>\n> c"));
}

void TestQuotes::quoteAfterAdmonitionIsPlain()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("> [!NOTE]\n> uno\n\n> dos"));
    const auto tinted = [&edit](const char *text) {
        return edit.document()->find(QString::fromUtf8(text)).block().blockFormat()
                   .background().style() != Qt::NoBrush;
    };
    QVERIFY(tinted("uno"));
    QVERIFY(!tinted("dos"));
}

void TestQuotes::buttonTakesOnlyItsQuote()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("> a\n>\n> b\n\n> c"));
    edit.setTextCursor(edit.document()->find(QStringLiteral("a")));
    Blockquote().toggle(&edit);
    QCOMPARE(saved(edit), QStringLiteral("a\n\nb\n\n> c"));
}

void TestQuotes::undoAndRedo()
{
    const QString md = QStringLiteral("> a\n\n> b");
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, md);
    edit.document()->clearUndoRedoStacks();
    QTextCursor c = edit.document()->find(QStringLiteral("b"));
    c.insertText(QStringLiteral("x"));
    edit.undo();
    QCOMPARE(saved(edit), md);
}

QTEST_MAIN(TestQuotes)
#include "tst_quotes.moc"
