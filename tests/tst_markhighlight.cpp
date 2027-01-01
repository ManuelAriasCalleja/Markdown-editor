#include <QtTest>

#include <QTextBlock>
#include <QTextEdit>
#include <QTextLayout>

#include "codehighlighter.h"
#include "languageregistry.h"
#include "codescan.h"
#include "mark.h"
#include "markdownrender.h"

// Pruebas de la localización pura de marcas `==texto==` (mdmark::spansIn).
class TestMarkHighlight : public QObject
{
    Q_OBJECT
private slots:
    void findsSingleMark();
    void findsMultipleMarks();
    void ignoresUnpaired();
    void ignoresEmptyAndEqualsRuns();
    void spanIncludesDelimiters();
    void marksCrossFormats_data();
    void marksCrossFormats();
    void codeStringsAndComments_data();
    void codeStringsAndComments();
    void codeInTheDocument();
};

void TestMarkHighlight::findsSingleMark()
{
    const auto s = mdmark::spansIn(QStringLiteral("un ==texto== normal"));
    QCOMPARE(s.size(), 1);
    QCOMPARE(s.at(0).start, 3);
    QCOMPARE(s.at(0).length, 9);  // "==texto==" (2 + 5 + 2)
}

void TestMarkHighlight::findsMultipleMarks()
{
    const auto s = mdmark::spansIn(QStringLiteral("==a== y ==bb=="));
    QCOMPARE(s.size(), 2);
    QCOMPARE(s.at(1).length, 6);  // "==bb=="
}

void TestMarkHighlight::ignoresUnpaired()
{
    QVERIFY(mdmark::spansIn(QStringLiteral("solo == suelto")).isEmpty());
    QVERIFY(mdmark::spansIn(QStringLiteral("a == b (comparación)")).isEmpty());
}

void TestMarkHighlight::ignoresEmptyAndEqualsRuns()
{
    QVERIFY(mdmark::spansIn(QStringLiteral("====")).isEmpty());   // interior vacío
    QVERIFY(mdmark::spansIn(QStringLiteral("======")).isEmpty()); // solo signos igual
}

void TestMarkHighlight::spanIncludesDelimiters()
{
    const auto s = mdmark::spansIn(QStringLiteral("==x=="));
    QCOMPARE(s.size(), 1);
    QCOMPARE(s.at(0).start, 0);
    QCOMPARE(s.at(0).length, 5);
}

// Lo resaltado se escribe entre «».
void TestMarkHighlight::marksCrossFormats_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char *in, const char *out) {
        QTest::newRow(in) << QString::fromUtf8(in) << QString::fromUtf8(out);
    };
    row("una ==marca== y ==otra==", "una ==«marca»== y ==«otra»==");
    row("una ==con **negrita** dentro== aquí", "una ==«con negrita dentro»== aquí");
    row("==con `cod` y [en](x)==", "==«con cod y en»==");
    row("`a == b` y `c == d`", "a == b y c == d");
    row("==a `==` b==", "==«a == b»==");
}

void TestMarkHighlight::marksCrossFormats()
{
    QFETCH(QString, markdown);
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, markdown);
    QTextDocument &doc = *edit.document();
    CodeBlockHighlighter hl(&doc);
    mdtheme::SyntaxColors colors = mdtheme::specFor(mdtheme::ThemeId::Light).syntax;
    colors.mark = Qt::yellow;
    hl.setSyntaxColors(colors);
    const QTextBlock block = doc.firstBlock();
    QString drawn;
    bool inside = false;
    const auto formats = block.layout()->formats();
    for (int i = 0; i <= block.text().size(); ++i) {
        bool marked = false;
        for (const QTextLayout::FormatRange &r : formats)
            marked = marked || (i >= r.start && i < r.start + r.length
                                && r.format.background().style() != Qt::NoBrush);
        if (marked != inside)
            drawn += QString::fromUtf8(marked ? "«" : "»");
        inside = marked;
        drawn += block.text().mid(i, 1);
    }
    QTEST(drawn, "expected");
}

// «S:"x" C:# y»: cadenas y comentarios.
void TestMarkHighlight::codeStringsAndComments_data()
{
    QTest::addColumn<QString>("language");
    QTest::addColumn<QString>("code");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char *language, const char *code, const char *expected) {
        QTest::addRow("%s: %s", language, code)
            << language << QString::fromUtf8(code) << QString::fromUtf8(expected);
    };
    row("json", R"("p": {"@/*": ["src/*"]},)", R"(S:"p" S:"@/*" S:"src/*")");
    row("json", R"("u": "https://x.y")", R"(S:"u" S:"https://x.y")");
    row("cpp", R"(glob("s/*.c"); // don't "x")", R"(S:"s/*.c" C:// don't "x")");
    row("cpp", R"(f('"', '\''); /* 'a" */ "b")", R"(S:'"' S:'\'' C:/* 'a" */ S:"b")");
    row("cpp", "int x = 1'000; // it's", "C:// it's");
    row("rust", "fn f(x: &'a str) {} // it's", "C:// it's");
    row("js", "f(`http://x/${a}`) // `b`", "S:`http://x/${a}` C:// `b`");
    row("php", "$a = 'http://x'; // b", "S:'http://x' C:// b");
    row("python", R"(c = "#ff0000"#n)", R"(S:"#ff0000" C:#n)");
    row("python", "x = rb'#a' # don't can't", "S:'#a' C:# don't can't");
    row("bash", "echo ${#a[@]} $# don\\'t # it's", "C:# it's");
    row("bash", "#!/bin/sh", "C:#!/bin/sh");
    row("yaml", "u: http://x/a#b # it's", "C:# it's");
    row("css", "#menu { background: url(http://x) } /* y */", "C:/* y */");
    row("scss", "#menu { } // y", "C:// y");
    row("", "don't # can't", "C:# can't");
    // Las comillas de una expresión regular no abren nada.
    row("js", R"(s.replace(/"/g, '') // quita las " del texto)", R"(S:'' C:// quita las " del texto)");
    row("js", "const r = /'/; // it's", "C:// it's");
    row("js", R"(return /[/"]\/"/.test("a") // "b)", R"(S:"a" C:// "b)");
    row("js", R"(x = a / b; y = "c/d" // "e)", R"(S:"c/d" C:// "e)");
    row("js", R"(i++ / 2 + "a" / 3)", R"(S:"a")");
    row("jsx", R"(<b>x</b> <a href="http://x"/> // "y")", R"(S:"http://x" C:// "y")");
    row("ruby", R"(x =~ /"/ # it's "y")", R"(C:# it's "y")");
    // Plantillas dentro de plantillas.
    row("js", "`${a.map(x => `http://${x}`)}` // `b`", "S:`${a.map(x => `http://${x}`)}` C:// `b`");
    // Textos de varias líneas.
    row("js", "a(`x // y\n${b(\"`\")} it's\n`; // fin `x`", "S:`x // y S:${b(\"`\")} it's S:` C:// fin `x`");
    row("js", "a = `${b.map(c => `\n<i>${c}</i>\n`)}`; // d", "S:`${b.map(c => ` S:`)}` C:// d");
    row("python", "'''it's # a\n\"b''' # it's \"c\"", "S:'''it's # a S:\"b''' C:# it's \"c\"");
    row("java", "a = \"\"\"\n  b\n\"\"\"; // \"c\"", "S:\"\"\" S:  b S:\"\"\" C:// \"c\"");
    // Las de Perl, y el cierre de un texto de varias líneas entre comillas normales.
    row("perl", R"(s/"//g; # quita ")", R"(C:# quita ")");
    row("perl", R"(s{"} {'}g; tr/'/"/; $x = qq(it's); print "a" # "b)", R"(S:"a" C:# "b)");
    row("perl", R"(m!'! and $h{s} = "a"; s => "b" # it's)", R"(S:"a" S:"b" C:# it's)");
    row("bash", "awk '{\n  print $1 }' archivo # it's", "C:# it's");
    row("bash", "awk '{\n  # \"$1\"\n}' 'a b' \"c\" # \"x\"", "C:# \"$1\" S:'a b' S:\"c\" C:# \"x\"");
    row("php", "$a = \"\nhola\" . \"b\"; // quita \"", "S:\"b\" C:// quita \"");
    row("ruby", "a = \"\n\" # una \"\nb = \"# c\"", "C:# una \" S:\"# c\"");
    row("perl", "a = '\nx' . \"b\" # it's", "S:\"b\" C:# it's");
    // Una comilla suelta no cambia lo que viene detrás.
    row("bash", "cat <<EOF\nit's\nEOF\necho ' # ' 'x'", "S:' # ' S:'x'");
    row("php", "<p>it's</p>\n$a = 'http://x';", "S:'http://x'");
    // En Go, entre acentos graves nada es un escape.
    row("go", "a := `\"\\` // \"b\"", "S:`\"\\` C:// \"b\"");
    row("go", "a := `it's ${\n\"` + \"c\" // `", "S:`it's ${ S:\"` S:\"c\" C:// `");
    // Una expresión regular detrás de un paréntesis o de una llave.
    row("js", R"(if (a(b)) /"/.test(c) // quita ")", R"(C:// quita ")");
    row("js", R"(} /'/g.exec(a); // it's)", R"(C:// it's)");
    row("js", R"(x = (a + b) / 2 + "c" / (d) / "e")", R"(S:"c" S:"e")");
    row("js", R"(x = {a: 1}/2 + "c" / 3)", R"(S:"c")");
    row("python", "a = \"\" + '' # \"b\"", "S:\"\" S:'' C:# \"b\"");
}

void TestMarkHighlight::codeStringsAndComments()
{
    QFETCH(QString, language);
    QFETCH(QString, code);
    QStringList out;
    int state = -1;
    for (const QString &line : code.split(QLatin1Char('\n'))) {
        QList<mdsyntax::Token> tokens;
        state = mdcodescan::scanLine(line, LanguageRegistry::specFor(language), state, &tokens);
        for (const mdsyntax::Token &t : std::as_const(tokens))
            out << (t.kind == mdsyntax::Kind::Comment ? QStringLiteral("C:") : QStringLiteral("S:"))
                       + line.mid(t.start, t.length);
    }
    QCOMPARE(state, 0);
    QTEST(out.join(QLatin1Char(' ')), "expected");
}

void TestMarkHighlight::codeInTheDocument()
{
    const QString longText = QLatin1Char('"') + QString(50000, QLatin1Char('A')) + QLatin1Char('"');
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(
        &edit, QStringLiteral("```js\n\"a/*\" /* b\nc */ 1\n%1\n/* d\n```\n\n```js\ne\n```\n").arg(longText));
    QTextDocument &doc = *edit.document();
    CodeBlockHighlighter hl(&doc);
    hl.rehighlight();
    const mdtheme::SyntaxColors colors = mdtheme::specFor(mdtheme::ThemeId::Light).syntax;
    const auto colorAt = [&doc](int line, int at) {
        const auto formats = doc.findBlockByNumber(line).layout()->formats();
        for (const QTextLayout::FormatRange &r : formats)
            if (at >= r.start && at < r.start + r.length)
                return r.format.foreground().color();
        return QColor();
    };
    QCOMPARE(colorAt(0, 3), colors.string);
    QCOMPARE(colorAt(0, 7), colors.comment);
    QCOMPARE(colorAt(1, 0), colors.comment);
    QCOMPARE(colorAt(1, 5), colors.number);
    QCOMPARE(colorAt(2, 0), colors.string);
    QCOMPARE(colorAt(2, 50001), colors.string);
    QCOMPARE(colorAt(3, 0), colors.comment);
    QCOMPARE(colorAt(4, 0), QColor());  // el comentario abierto no pasa a la otra valla
}

QTEST_MAIN(TestMarkHighlight)
#include "tst_markhighlight.moc"
