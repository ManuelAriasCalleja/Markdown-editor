#include <QtTest>

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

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

QTEST_MAIN(TestLinkTargets)
#include "tst_linktargets.moc"
