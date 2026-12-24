#include <QtTest>

#include "htmlsyntax.h"

// Los tokens se escriben «T:<a A:href S:"x" T:>».
class TestHtmlSyntax : public QObject
{
    Q_OBJECT

private slots:
    void lines_data();
    void lines();
    void neverRunsOutOfTheLine();
};

void TestHtmlSyntax::lines_data()
{
    QTest::addColumn<QStringList>("input");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char *name, const QStringList &in, const char *out) {
        QTest::newRow(name) << in << QString::fromUtf8(out);
    };
    row("etiqueta", {"<a href=\"x>y\">t</a>"}, "T:<a A:href S:\" S:x>y\" T:> T:</a T:>");
    row("sin comillas", {"<img width=20>"}, "T:<img A:width S:20 T:>");
    row("doctype", {"<!DOCTYPE html>"}, "T:<!DOCTYPE A:html T:>");
    row("entidades", {"a &amp; b & c &#241;"}, "E:&amp; E:&#241;");
    row("menor suelto", {"1 < 2 <3"}, "");
    row("comentario en dos líneas", {"<!-- <b>", "x --> <i>"},
        "C:<!-- C: <b> C:x --> T:<i T:>");
    row("valor en dos líneas", {"<a title='u", "v' b>"}, "T:<a A:title S:' S:u S:v' A:b T:>");
    row("script no es HTML", {"<script>", "if (a<b) x(\"<p>\")", "</script><p>"},
        "T:<script T:> T:</script T:> T:<p T:>");
    row("script partido", {"<script", "src=a>", "<b>"}, "T:<script A:src S:a T:>");
    row("style", {"<style>p{}</style>&lt;"}, "T:<style T:> T:</style T:> E:&lt;");
}

void TestHtmlSyntax::lines()
{
    QFETCH(QStringList, input);
    QFETCH(QString, expected);
    QStringList out;
    int state = -1;
    for (const QString &line : input) {
        QList<mdhtmlsyntax::Token> tokens;
        state = mdhtmlsyntax::scanLine(line, state, &tokens);
        for (const auto &t : tokens)
            out << QString(QLatin1Char("TASCE"[int(t.kind)])) + QLatin1Char(':')
                       + line.mid(t.start, t.length);
    }
    QCOMPARE(out.join(QLatin1Char(' ')), expected);
}

void TestHtmlSyntax::neverRunsOutOfTheLine()
{
    const QString tricky = QStringLiteral("<a b='c\"d><!--&#x;/=</script >é<é></");
    for (int state = 0; state < 24; ++state)
        for (int n = 0; n <= tricky.size(); ++n)
            for (int from = 0; from <= n; ++from) {
                QList<mdhtmlsyntax::Token> tokens;
                mdhtmlsyntax::scanLine(tricky.mid(from, n - from), state, &tokens);
                for (const auto &t : tokens)
                    QVERIFY(t.start >= 0 && t.length > 0 && t.start + t.length <= n - from);
            }
}

QTEST_GUILESS_MAIN(TestHtmlSyntax)
#include "tst_htmlsyntax.moc"
