#include <QtTest>

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "linktargets.h"
#include "markdownrender.h"
#include "tableedit.h"

// Pruebas de los destinos de enlaces e imágenes (linktargets): Qt los escribía tal cual, y con un
// espacio o un paréntesis suelto dejaban de ser un enlace o una imagen al reabrir.
class TestLinkTargets : public QObject
{
    Q_OBJECT

private slots:
    void targetsSurvive_data();
    void targetsSurvive();
    void imageTextStaysInOnePiece_data();
    void imageTextStaysInOnePiece();
    void textThatIsNotALinkIsLeftAlone_data();
    void textThatIsNotALinkIsLeftAlone();
    void linkingSeveralMakesOne_data();
    void linkingSeveralMakesOne();
    void linksStayInOnePiece_data();
    void linksStayInOnePiece();
    void targetInTheSource_data();
    void targetInTheSource();

private:
    static void load(QTextDocument &doc, const QString &md)
    {
        doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
        mdrender::renderPasses(&doc);
    }
    static QTextCharFormat formatAt(const QTextDocument &doc, int position)
    {
        QTextCursor c(const_cast<QTextDocument *>(&doc));
        c.setPosition(position + 1);
        return c.charFormat();
    }
};

void TestLinkTargets::targetsSurvive_data()
{
    QTest::addColumn<QString>("target");
    QTest::newRow("espacios") << "mi archivo (1).md";
    QTest::newRow("cierra sin abrir") << "a)b.md";
    QTest::newRow("abre sin cerrar") << "a(b.md";
    QTest::newRow("paréntesis por parejas") << "http://e.com/a_(b)";
    QTest::newRow("barras de Windows") << "C:\\temp\\_a.md";
    QTest::newRow("signos de énfasis") << "http://e.com/*a*/~b~/__c__";
    QTest::newRow("signos de fórmula") << "http://e.com/?p=$a$&q=^x^";
    QTest::newRow("comillas") << "a\"b.md";
    QTest::newRow("porcentajes") << "mi%20archivo.md";
}

void TestLinkTargets::targetsSurvive()
{
    QFETCH(QString, target);
    QTextDocument doc;
    QTextCursor c(&doc);
    QTextCharFormat link;
    link.setAnchor(true);
    link.setAnchorHref(target);
    QTextImageFormat image;
    image.setName(target);
    image.setProperty(QTextFormat::ImageAltText, QStringLiteral("al]t"));
    c.insertText(QStringLiteral("a[b]c"), link);
    c.insertText(QStringLiteral(" y "), QTextCharFormat());
    c.insertImage(image);

    const QString saved = mdtable::documentMarkdown(&doc);
    QTextDocument reopened;
    load(reopened, saved);
    QCOMPARE(reopened.toPlainText(), doc.toPlainText());
    QCOMPARE(formatAt(reopened, 0).anchorHref(), target);
    QCOMPARE(formatAt(reopened, 4).anchorHref(), target);
    const QTextImageFormat again = formatAt(reopened, 8).toImageFormat();
    QCOMPARE(again.name(), target);
    QCOMPARE(again.stringProperty(QTextFormat::ImageAltText), QStringLiteral("al]t"));
    QCOMPARE(mdtable::documentMarkdown(&reopened), saved);
}

void TestLinkTargets::imageTextStaysInOnePiece_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("alt");
    QTest::newRow("cursiva") << "![una *foto* bonita](x.png)" << "una *foto* bonita";
    QTest::newRow("dos líneas") << "![una foto\nlarga](x.png)" << "una foto larga";
    QTest::newRow("dos líneas en una cita") << "> ![una foto\n> larga](x.png)" << "una foto larga";
    QTest::newRow("corchete escapado") << "![a\\]b](x.png)" << "a]b";
    QTest::newRow("dirección") << "![ver http://a.es](x.png)" << "ver http://a.es";
    QTest::newRow("fórmula") << "![área $\\pi r^2$](x.png)" << "área $\\pi r^2$";
    QTest::newRow("acento grave suelto") << "![a ` b](x.png)" << "a ` b";
}

void TestLinkTargets::imageTextStaysInOnePiece()
{
    QFETCH(QString, md);
    QFETCH(QString, alt);
    QTextDocument doc;
    load(doc, md);
    QCOMPARE(doc.toPlainText(), QString(QChar::ObjectReplacementCharacter));
    QCOMPARE(formatAt(doc, 0).stringProperty(QTextFormat::ImageAltText), alt);

    QTextDocument reopened;
    load(reopened, mdtable::documentMarkdown(&doc));
    QCOMPARE(reopened.toPlainText(), doc.toPlainText());
    QCOMPARE(formatAt(reopened, 0).stringProperty(QTextFormat::ImageAltText), alt);
}

void TestLinkTargets::textThatIsNotALinkIsLeftAlone_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("text");
    QTest::newRow("en código") << "`![a*b](c~d~)`" << "![a*b](c~d~)";
    QTest::newRow("en un bloque de código") << "```\n![a*b](<c d>)\n```" << "![a*b](<c d>)";
    QTest::newRow("sin destino") << "vale![a~b][c^d" << "vale![a~b][c^d";
    QTest::newRow("escapado") << "\\![a](b)" << "!a";
}

void TestLinkTargets::textThatIsNotALinkIsLeftAlone()
{
    QFETCH(QString, md);
    QFETCH(QString, text);
    QTextDocument doc;
    load(doc, md);
    QCOMPARE(doc.toPlainText().trimmed(), text);
}

void TestLinkTargets::linksStayInOnePiece_data()
{
    QTest::addColumn<QString>("md");
    QTest::newRow("código") << "[a `b` c](#x)";
    QTest::newRow("solo código") << "[`b`](#x)";
    QTest::newRow("código al final") << "x [pareja `const`](#f2) y";
    QTest::newRow("en un título") << "# [a `b` c](#x)";
    QTest::newRow("énfasis y código") << "[a **b** *c* `d`](#x)";
    QTest::newRow("en negrita") << "**x [a `b`](#x) y**";
    QTest::newRow("tachado") << "[a ~~b~~ c](#x)";
    QTest::newRow("título del enlace") << "[a `b`](u \"t\")";
    QTest::newRow("dos seguidos") << "[a `b`](#x)[`c`](#y)";
    QTest::newRow("dirección") << "<https://a.es/b>";
    QTest::newRow("en una celda") << "|a          |\n|---|\n|[a `b` c](#x)|";
}

void TestLinkTargets::linksStayInOnePiece()
{
    QFETCH(QString, md);
    QTextDocument doc;
    load(doc, md);
    const QString saved = mdtable::documentMarkdown(&doc).trimmed();
    if (md.startsWith(QLatin1Char('|')))  // el relleno de las celdas no viene al caso
        QVERIFY2(saved.contains(QLatin1String("|[a `b` c](#x)|")), qPrintable(saved));
    else
        QCOMPARE(saved, md);
}

void TestLinkTargets::targetInTheSource_data()
{
    QTest::addColumn<QString>("md");  // el cursor, en ^
    QTest::addColumn<QString>("target");
    QTest::newRow("en el texto") << "x [a^b](#x) y" << "#x";
    QTest::newRow("en la dirección") << "[ab](#^x) y" << "#x";
    QTest::newRow("al principio") << "x ^[ab](#x)" << "#x";
    QTest::newRow("al final") << "[ab](#x)^ y" << "#x";
    QTest::newRow("fuera") << "[ab](#x) ^y" << "";
    QTest::newRow("en dos líneas") << "[la\nsa^lida](a.md#x)" << "a.md#x";
    QTest::newRow("con espacios") << "[a^](<a b.md>)" << "a b.md";
    QTest::newRow("con paréntesis") << "[a^](u/a_(b))" << "u/a_(b)";
    QTest::newRow("con título") << "[a^](u \"t\")" << "u";
    QTest::newRow("con código") << "[a^ `b`](#x)" << "#x";
    QTest::newRow("el segundo") << "[a](#x) [b^](#y)" << "#y";
    QTest::newRow("dirección suelta") << "ver https://a^.es/b y" << "https://a.es/b";
    QTest::newRow("entre ángulos") << "<https://a^.es>" << "https://a.es";
    QTest::newRow("texto vacío") << "^" << "";
    QTest::newRow("por referencia") << "[u^no][r]\n\n[r]: b.md" << "b.md";
    QTest::newRow("por su rótulo") << "[u^no][]\n\n[Uno]: <b c.md> \"t\"" << "b c.md";
    QTest::newRow("rótulo a secas") << "[u^no]\n\n[uno]: b.md" << "b.md";
    QTest::newRow("rótulo sin definición") << "[u^no][r]" << "";
    QTest::newRow("título entre paréntesis") << "[u^no](b.md (t))" << "b.md";
    QTest::newRow("título con comillas") << "[u^no](b.md \"a \\\"b\\\" c\")" << "b.md";
    QTest::newRow("con corchetes dentro") << "[u [x] n^o](b.md)" << "b.md";
    QTest::newRow("www") << "ver www.ejemp^lo.com y" << "http://www.ejemplo.com";
    QTest::newRow("correo") << "a ana@e^.com." << "mailto:ana@e.com";
    QTest::newRow("con el punto de la frase") << "ver https://a^.b/c." << "https://a.b/c";
    QTest::newRow("con una coma") << "ver https://a^.b/c, y" << "https://a.b/c";
    QTest::newRow("con paréntesis en la suelta") << "(https://a^.b/c_(d))" << "https://a.b/c_(d)";
    QTest::newRow("en un código") << "`[uno](b^.md)` [a](c)" << "";
    QTest::newRow("dirección en un código") << "`https://a^.b/c`" << "";
    QTest::newRow("imagen con enlace") << "[![a^](i.png)](u)" << "u";
    QTest::newRow("destino escapado") << "[a^](b\\_c)" << "b_c";
    QTest::newRow("otro párrafo") << "[a](#x)\n\nb^" << "";
    QTest::newRow("sin punto en el dominio") << "ver http://local^host:3000/x." << "http://localhost:3000/x";
    QTest::newRow("en una definición") << "[r]: http://z^.com/a" << "http://z.com/a";
    QTest::newRow("en una definición usada") << "[x][r]\n\n[r]: <b^ c.md> \"t\"" << "b c.md";
    QTest::newRow("con un signo no ASCII") << "ver https://a^.b/c–d y" << "https://a.b/c–d";
    QTest::newRow("suelta con una entidad") << "https://a^.b/?c=1&amp;d=2 y" << "https://a.b/?c=1&d=2";
    QTest::newRow("rótulo partido en una cita") << "> [u^no][la\n> dos]\n\n[la dos]: b.md" << "b.md";
    QTest::newRow("definición bajo un comentario") << "[u^no][r]\n\n<!-- c -->\n[r]: b.md" << "b.md";
}

void TestLinkTargets::targetInTheSource()
{
    QFETCH(QString, md);
    QFETCH(QString, target);
    const qsizetype position = md.indexOf(QLatin1Char('^'));
    md.remove(position, 1);
    QCOMPARE(mdlink::targetAt(md, position), target);
}

void TestLinkTargets::linkingSeveralMakesOne_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("target");
    QTest::addColumn<QString>("expected");
    QTest::newRow("dos a otro sitio") << "[uno](u)[dos](v) fin" << 0 << 10 << "z" << "[unodos fin](z)";
    QTest::newRow("dos iguales") << "[uno](u)[dos](u) fin" << 0 << 10 << "z" << "[unodos fin](z)";
    QTest::newRow("dos iguales, al suyo") << "[uno](u)[dos](u) fin" << 0 << 6 << "u" << "[unodos](u) fin";
    QTest::newRow("parte de cada uno") << "[uno](u)[dos](u) fin" << 1 << 5 << "u" << "[unodos](u) fin";
    QTest::newRow("lo de detrás") << "[uno](u)[dos](u) fin" << 6 << 10 << "u" << "[uno](u)[dos fin](u)";
    QTest::newRow("lo de en medio") << "[uno](u) y [dos](u)" << 3 << 6 << "u" << "[uno y dos](u)";
    QTest::newRow("uno solo, sin cambiarlo") << "[uno](u)[dos](u) fin" << 3 << 6 << "u" << "[uno](u)[dos](u) fin";
}

void TestLinkTargets::linkingSeveralMakesOne()
{
    QFETCH(QString, md);
    QFETCH(int, from);
    QFETCH(int, to);
    QFETCH(QString, target);
    QFETCH(QString, expected);
    QTextDocument doc;
    mdrender::load(&doc, md);
    QTextCursor c(&doc);
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    mdlink::setLink(c, target);
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(), expected);
}

QTEST_MAIN(TestLinkTargets)
#include "tst_linktargets.moc"
