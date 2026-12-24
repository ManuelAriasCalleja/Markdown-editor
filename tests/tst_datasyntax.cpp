#include <QtTest>

#include "datasyntax.h"
#include "htmlsyntax.h"

using Scan = int (*)(const QString &, int, QList<mdsyntax::Token> *);
Q_DECLARE_METATYPE(Scan)

namespace {
int scanXml(const QString &l, int s, QList<mdsyntax::Token> *t)
{ return mdhtmlsyntax::scanLine(l, s, t, mdhtmlsyntax::Dialect::Xml); }
int scanDtd(const QString &l, int s, QList<mdsyntax::Token> *t)
{ return mdhtmlsyntax::scanLine(l, s, t, mdhtmlsyntax::Dialect::Dtd); }
}  // namespace

// Los tokens se escriben «A:clave S:"x" N:1»: Tag, Attribute, String, Comment, Entity,
// Number, Keyword.
class TestDataSyntax : public QObject
{
    Q_OBJECT

private slots:
    void lines_data();
    void lines();
    void neverRunsOutOfTheLine();
    void hugeLineIsLinear();
};

void TestDataSyntax::lines_data()
{
    QTest::addColumn<Scan>("scan");
    QTest::addColumn<QStringList>("input");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char *name, Scan scan, const QStringList &in, const char *out) {
        QTest::newRow(name) << scan << in << QString::fromUtf8(out);
    };
    using namespace mddatasyntax;
    row("json", scanJson, {R"({"a\"b" : -1.5e3, "c": ["x:y", true, null]})"},
        R"(A:"a\"b" N:-1.5e3 A:"c" S:"x:y" K:true K:null)");
    row("json sin cerrar", scanJson, {R"("abc)", "1"}, "S:\"abc N:1");

    row("css", scanCss, {"a:hover, .b > #c {", "  color: #fff; margin:0 -1.5em !important }"},
        "T:a T::hover T:.b T:#c A:color N:#fff A:margin N:0 N:-1.5em K:!important");
    row("css en una línea", scanCss, {"p{color:red}b{top:1px}"}, "T:p A:color T:b A:top N:1px");
    row("css comentario", scanCss, {"/* a", "b */ p{}"}, "C:/* a C:b */ T:p");
    row("css media", scanCss, {"@media (max-width: 9px) {", "a:hover { top: 0 }", "}"},
        "K:@media T:max-width N:9px T:a T::hover A:top N:0");
    row("css url", scanCss, {"p{background:url(data:a;b//c) red}"},
        "T:p A:background S:data:a;b//c");
    row("css valor en dos líneas", scanCss, {"p{", "font:", "12px;", "}"}, "T:p A:font N:12px");

    row("yaml", scanYaml, {"a b: 1 # c", "- d: \"x\"", "- 'e'", "---", "url: http://x#y"},
        "A:a b N:1 C:# c A:d S:\"x\" S:'e' K:--- A:url");
    row("yaml bloque", scanYaml, {"a: |", "  b: 1", "", "  # no", "c: true"},
        "A:a K:| S:b: 1 S:# no A:c K:true");
    row("yaml bloque en lista", scanYaml, {"- a: >-", "    x", "  b: 2"}, "A:a K:> S:x A:b N:2");
    row("yaml en línea", scanYaml, {"a: {b: 1, c: [2, no]}"}, "A:a A:b N:1 A:c N:2 K:no");
    row("yaml anclas", scanYaml, {"a: &x 1", "b: *x"}, "A:a E:&x N:1 A:b E:*x");
    row("yaml cadena larga", scanYaml, {"a: \"x", "b: y\" # c"}, "A:a S:\"x S:b: y\" C:# c");

    row("ini", scanIni, {"[sec]", "; c", "a b = 12 ; d", "ruta=C:\\x;y"},
        "T:[sec] C:; c A:a b N:12 C:; d A:ruta");
    row("toml", scanIni, {"[[a.b]]", "k.\"x y\" = \"v\" # c", "l = [1, true]"},
        "T:[[a.b]] A:k.\"x y\" S:\"v\" C:# c A:l N:1 K:true");
    row("toml larga", scanIni, {"a = \"\"\"x", "b = 1", "\"\"\"", "c = 2"},
        "A:a S:\"\"\"x S:b = 1 S:\"\"\" A:c N:2");
    row("ini apóstrofo", scanIni, {"a = l'eau", "b = 1"}, "A:a A:b N:1");

    row("xml", scanXml, {"<?xml version=\"1.0\"?>", "<a><![CDATA[<b>", "]]><script>1<b/>"},
        "T:<?xml A:version S:\" S:1.0\" T:> T:<a T:> T:<![CDATA[ T:]]> T:<script T:> T:<b T:/ T:>");
    row("dtd", scanDtd, {"<!ENTITY % e \"x\">", "<!ATTLIST a b CDATA #REQUIRED>", "%e;",
                         "<!ELEMENT a (#PCDATA|%e;)*>"},
        "T:<!ENTITY A:e S:\" S:x\" T:> T:<!ATTLIST A:a A:b K:CDATA K:#REQUIRED T:> E:%e; "
        "T:<!ELEMENT A:a K:#PCDATA E:%e; T:>");
}

void TestDataSyntax::lines()
{
    QFETCH(Scan, scan);
    QFETCH(QStringList, input);
    QFETCH(QString, expected);
    QStringList out;
    int state = -1;
    for (const QString &line : input) {
        QList<mdsyntax::Token> tokens;
        state = scan(line, state, &tokens);
        for (const auto &t : tokens)
            out << QString(QLatin1Char("TASCENK"[int(t.kind)])) + QLatin1Char(':')
                       + line.mid(t.start, t.length);
    }
    QCOMPARE(out.join(QLatin1Char(' ')), expected);
}

void TestDataSyntax::neverRunsOutOfTheLine()
{
    const QString tricky =
        QStringLiteral("- a: |\"b\\'{c:#/*x*/url(@1.e-;[]=\"\"\"'''%d;<![CDATA[&*!>é");
    for (Scan scan : {&mddatasyntax::scanJson, &mddatasyntax::scanCss, &mddatasyntax::scanYaml,
                      &mddatasyntax::scanIni, &scanXml, &scanDtd})
        for (int state = -1; state < 16; ++state)
            for (int n = 0; n <= tricky.size(); ++n)
                for (int from = 0; from <= n; ++from) {
                    QList<mdsyntax::Token> tokens;
                    scan(tricky.mid(from, n - from), state, &tokens);
                    int last = 0;
                    for (const auto &t : tokens) {
                        QVERIFY(t.start >= last && t.length > 0 && t.start + t.length <= n - from);
                        last = t.start + t.length;
                    }
                }
}

void TestDataSyntax::hugeLineIsLinear()
{
    // Archivos comprimidos: todo en una línea.
    const QList<std::pair<Scan, QString>> cases = {
        {&mddatasyntax::scanJson, QStringLiteral("{\"a\":[1,\"b\"]},")},
        {&mddatasyntax::scanCss, QStringLiteral("a:hover{color:red;top:1px}")},
        {&mddatasyntax::scanYaml, QStringLiteral("{a: 1, b: [x y, 2]},")},
        {&mddatasyntax::scanIni, QStringLiteral("[1, \"b\", x y],")},
        {&scanXml, QStringLiteral("<a b='1'>x&amp;</a>")},
        {&scanDtd, QStringLiteral("<!ELEMENT a (%b;)>")}};
    for (const auto &[scan, piece] : cases) {
        QList<mdsyntax::Token> tokens;
        QElapsedTimer t;
        t.start();
        scan(piece.repeated(500000 / piece.size()), -1, &tokens);
        QVERIFY(!tokens.isEmpty());
        QVERIFY2(t.elapsed() < 10000, qPrintable(piece + QString::number(t.elapsed())));
    }
}

QTEST_GUILESS_MAIN(TestDataSyntax)
#include "tst_datasyntax.moc"
