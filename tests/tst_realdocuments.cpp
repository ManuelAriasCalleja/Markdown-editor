// Lo que cambiaba al guardar documentos públicos de verdad, reducido a lo mínimo. Cada caso se abre,
// se guarda, y lo guardado se vuelve a abrir y a guardar: no puede cambiar otra vez.
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QtTest>

#include "codeblock.h"
#include "markdownrender.h"
#include "rawhtml.h"
#include "tableedit.h"

class TestRealDocuments : public QObject
{
    Q_OBJECT

private slots:
    void saves_data();
    void saves();
    void blockIsOneParagraph();
    void editedBlockIsNoLongerHtml();
    void typedTagIsHtml();
    void infoGoesWithItsLanguage();
    void linkedImageKeepsItsLink();
    void typedBreaks_data();
    void typedBreaks();
    void nothingOfOursReachesTheText();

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
};

void TestRealDocuments::saves_data()
{
    QTest::addColumn<QString>("in");
    QTest::addColumn<QString>("out");
    const auto same = [](const char *name, const char *md) {
        QTest::newRow(name) << QString::fromUtf8(md) << QString::fromUtf8(md);
    };
    const auto to = [](const char *name, const char *in, const char *out) {
        QTest::newRow(name) << QString::fromUtf8(in) << QString::fromUtf8(out);
    };

    // HTML
    to("lo que era texto no pasa a ser una etiqueta", "a &lt;br&gt; b", "a \\<br> b");
    same("lo mismo, ya guardado", "a \\<br> b");
    same("ampersand en una etiqueta", "a <a href=\"https://x.y/?a=1&b=2\">z</a>");
    same("ampersand escrito como entidad", "a <a href=\"https://x.y/?a=1&amp;b=2\">z</a>");
    same("énfasis dentro de un comentario", "a <!-- b *c* d_e_f $x$ --> d");
    same("dirección dentro de un comentario", "<!-- ver https://x.y/z ya -->");
    same("comentario con líneas en blanco", "<!--\n\na\n* b\n\n-->\n\nc");
    same("pre con sangrías", "<pre>\n  a\n\n    b\n</pre>\n\nc");
    same("etiqueta de varias líneas", "<div\n  class=\"a\"\n  id=\"b_c\">\n\n[a](b)\n\n</div>");
    same("bloque dentro de una lista", "- a\n\n  <details>\n  <summary>b</summary>\n\n  c\n\n  </details>");
    same("bloque dentro de una cita", "> <p>\n> a & b\n> </p>\n> \n> c");
    to("comentario sin cerrar", "a\n\n<!-- b", "a\n\n<!-- b");
    to("entidad que Qt no conoce", "a &quest;b", "a \\?b");

    // Enlaces e imágenes
    same("imagen dentro de un enlace", "[![T](a.svg)](https://x.y) b");
    same("con título", "[![T](a.svg \"u\")](https://x.y \"v\")");
    to("por referencia", "[![T][]][L]\n\n[T]: a.svg\n[L]: x", "[![T](a.svg)](x)");
    same("varias seguidas", "[![A](a.svg)](x) [![B](b.svg)](y)");
    same("imagen sin texto", "a\n\n![](a.png)");
    same("imagen sin texto en un enlace", "[![](a.png)](x)");
    same("enlace que parece una tarea", "- [X](https://x.com/v)\n- [a](b)");
    same("coma tras una dirección en una lista", "- a\n\n  > b <https://x.y/z>, `c` d");

    // Énfasis
    same("enlace en mitad de un subrayado", "_a [b](c)_ d");
    same("subrayado dentro de un enlace", "a [_b c_ d](u)");
    same("dos guiones bajos", "a **b** c");
    to("dos guiones bajos, escritos así", "a __b__ c, d__e__f", "a **b** c, d__e__f");
    same("dos espacios en un encabezado", "### a:  b");
    same("código en negrita en una cabecera", "\n|**`A`**|b|\n|---|---|\n|1|2|");

    // Código
    const QByteArray longLine =
        "    int a = 0;  // una línea bastante más larga que las ochenta columnas a las que se parte";
    same("código sangrado con una línea larga", "a\n\n" + longLine + "\n\nb");
    same("código sangrado con dos dólares", "a\n\n    echo $a:$b\n    c `d\n\ne");
    same("lo que sigue al lenguaje", "```python hl_lines=\"2 3\"\na\n```");
    same("tabuladores", "```make\na:\n\tb\tc\n```");
    same("tabuladores en código sangrado", "a\n\n    b\tc");
    same("vallas de los dos signos dentro de otra", "````\n```\na\n~~~\n```\n````");
    same("lo mismo, junto a otra más larga", "````\n> ```\na\n```\n````");
    same("una valla citada dentro de otra", "```\n> ```\n> a\n```");

    same("código sangrado con un signo de cita", "a\n\n    b\n         >::c;\n    > d\n\ne");
    same("una valla dentro de código sangrado", "a\n\n    ``` b c\n    d\n\ne `f` $g$ <h i=\"&\">\n\n```j k\nl\n```");
    to("lo mismo, en una lista", "- a\n\n      > b\n\n      > c",
       "- a\n\n  ```\n  > b\n\n  > c\n  ```");

    // Bloques
    to("tabla pegada a un párrafo", "uso:\n| a | b |\n|---|---|\n| 1 | 2 |",
       "uso:\n\n\n|a|b|\n|---|---|\n|1|2|");
    same("lista con los elementos separados", "- a\n\n- b\n\n- c");
    same("lista con los elementos juntos", "- a\n- b\n- c");
    // Saltos de línea dentro de un párrafo
    same("salto con dos espacios", "a  \nb");
    same("salto con una barra", "a\\\nb");
    same("salto en una lista", "- a  \n  b\n- c\\\n  d");
    same("salto en una lista numerada", "1.  a  \n    b\n2.  c");
    same("salto en una cita", "> a  \n> b");
    same("salto entre formatos", "**a**  \n*b*, **c  \nd** e.  \n[f](g)\\\n`h`");
    same("salto y dirección", "- <https://a.b>  \n  ![c](d.png)  \n  e");
    same("tras el salto, lo que parecería otra cosa", "a  \n\\- b  \n1\\. c  \n\\# d  \n\\> e");
    to("cita que sigue sin su signo", "> a  \nb", "> a  \n> b");
    to("espacios que no son un salto", "a  \n\n- b  \n- c  \n\n# d  \n\ne", "a\n\n- b\n- c\n\n# d\n\ne");
    to("barra que no es un salto", "`a\\\nb` c", "`a\\ b` c");
    to("definiciones con espacios detrás", "[a][] [b][]\n\n[a]: x  \n[b]: y  \n", "[a](x) [b](y)");
    same("código con espacios detrás", "```\na  \nb\\\nc\n```");
    to("tabla con espacios detrás", "|a|b|  \n|---|---|  \n|1|2|  \n|3|4|",
       "\n|a|b|\n|---|---|\n|1|2|\n|3|4|");
    same("línea larga con un salto",
         "- una línea bastante larga que se parte a las ochenta columnas, como todas las\n"
         "  demás  \n  y otra que va detrás del salto, también larga, y que se parte en el mismo\n"
         "  sitio que las demás");

    to("dos líneas en blanco entre elementos",
       "    n\n```js\n```\n1. a&b\n       ```\n     - 1.5\n2. ![g|h](<x (1).png>)",
       "    n\n\n```js\n```\n1.  a&b\n\n    ````\n    ```\n    ````\n    - 1.5\n\n2.  ![g|h](<x (1).png>)");
    same("lista separada, con tareas", "- [ ] a\n\n- [x] b");
    to("lista separada dentro de una cita", "> - a\n>\n> - b", "> - a\n>\n> - b\n> ");
}

void TestRealDocuments::saves()
{
    QFETCH(QString, in);
    QFETCH(QString, out);
    const auto trimmed = [](QString md) {
        while (md.endsWith(QLatin1Char('\n')))
            md.chop(1);
        return md;
    };
    const QString first = save(in);
    QCOMPARE(trimmed(first), out);
    QCOMPARE(save(first), first);
}

void TestRealDocuments::blockIsOneParagraph()
{
    QTextDocument doc;
    load(doc, QStringLiteral("a\n\n<pre>\n  b\n\nc\n</pre>\n\nd"));
    const QTextBlock html = doc.firstBlock().next();
    QVERIFY(html.blockFormat().boolProperty(mdhtml::BlockProperty));
    QCOMPARE(html.text().split(QChar::LineSeparator).size(), 5);
    QCOMPARE(html.next().text(), QStringLiteral("d"));
}

// Si se le quita el principio, es texto, y se guarda como cualquier otro.
void TestRealDocuments::editedBlockIsNoLongerHtml()
{
    QTextDocument doc;
    load(doc, QStringLiteral("<p>\n*b*\n</p>"));
    QTextCursor c(&doc);
    c.insertText(QStringLiteral("x"));
    const QString md = mdtable::documentMarkdown(&doc);
    QVERIFY2(md.contains(QStringLiteral("\\*b\\*")), qPrintable(md));
}

void TestRealDocuments::typedTagIsHtml()
{
    QTextDocument doc;
    QTextCursor(&doc).insertText(QStringLiteral("a <img src=\"b_c_d.png?x=1&y=2\"> *c*"));
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(),
             QStringLiteral("a <img src=\"b_c_d.png?x=1&y=2\"> \\*c\\*"));
}

void TestRealDocuments::infoGoesWithItsLanguage()
{
    QTextDocument doc;
    load(doc, QStringLiteral("```python title=\"a\"\nb\n```"));
    QTextBlock b = doc.firstBlock();
    QCOMPARE(b.blockFormat().stringProperty(QTextFormat::BlockCodeLanguage),
             QStringLiteral("python"));
    QTextBlockFormat change;
    change.setProperty(QTextFormat::BlockCodeLanguage, QStringLiteral("java"));
    QTextCursor(b).mergeBlockFormat(change);
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(), QStringLiteral("```java\nb\n```"));
}

void TestRealDocuments::linkedImageKeepsItsLink()
{
    QTextDocument doc;
    load(doc, QStringLiteral("[![T](a.svg)](https://x.y)"));
    const QTextCharFormat format = doc.firstBlock().begin().fragment().charFormat();
    QVERIFY(format.isImageFormat());
    QVERIFY(format.isAnchor());
    QCOMPARE(format.anchorHref(), QStringLiteral("https://x.y"));
}

void TestRealDocuments::typedBreaks_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("list");
    QTest::addColumn<QString>("out");
    QTest::newRow("uno") << "a|b" << false << "a  \nb";
    QTest::newRow("en una lista") << "a|b" << true << "- a  \n  b";
    QTest::newRow("con espacios al lado") << "a | b" << false << "a  \nb";
    QTest::newRow("dos seguidos") << "a||b" << false << "a\n\nb";
    QTest::newRow("dos seguidos en una lista") << "a||b" << true << "- a  \n  b";
    QTest::newRow("en los extremos") << "|a|" << false << "a";
    QTest::newRow("delante de un guion") << "a|- b" << false << "a  \n\\- b";
    QTest::newRow("delante de una raya") << "a|---" << false << "a  \n\\---";
}

// Los que se ponen con Mayús+Intro.
void TestRealDocuments::typedBreaks()
{
    QFETCH(QString, text);
    QFETCH(bool, list);
    QFETCH(QString, out);
    QTextDocument doc;
    QTextCursor c(&doc);
    if (list)
        c.createList(QTextListFormat::ListDisc);
    c.insertText(text.replace(QLatin1Char('|'), QChar::LineSeparator));
    const QString md = mdtable::documentMarkdown(&doc);
    QCOMPARE(md.trimmed(), out);
    QCOMPARE(save(md), md);
}

void TestRealDocuments::nothingOfOursReachesTheText()
{
    const QStringList texts = {
        QStringLiteral("- a\n\n- [X](b) _c [d](e)_\n\n- [![](f)](g) [_h_ i](j)"),
        QStringLiteral("|**a**|b|\n|---|---|\n|<b c=\"&\">|&lt;d&gt;|"),
        QStringLiteral("```a b\n\tc\n```\n\n<p>\nd & e\n</p>"),
        QStringLiteral("- a  \n  b\\\n  c  \n\n# d  \ne\\\n"),
        QStringLiteral("- a\n\n- `b`\n\n- $c$\n\n- # d"),
    };
    for (const QString &md : texts) {
        QTextDocument doc;
        load(doc, md);
        const QString text = doc.toPlainText();
        for (const QChar c : text)
            QVERIFY2(!(c.unicode() >= 0xFDD0 && c.unicode() <= 0xFDEF) && c.unicode() != 0xFFFF
                         && !(c.unicode() >= 0x100 && c.unicode() < 0x180),
                     qPrintable(text));
    }
}

QTEST_MAIN(TestRealDocuments)
#include "tst_realdocuments.moc"
