#include <QtTest>

#include <QElapsedTimer>

#include <QMimeData>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextEdit>

#include "docclipboard.h"
#include "markdownrender.h"
#include "richpaste.h"
#include "tableedit.h"

class TestRichPaste : public QObject
{
    Q_OBJECT
private slots:
    void codeKeepsItsLines();
    void plainTextWins_data();
    void plainTextWins();
    void lineBreaksSurviveSaving_data();
    void lineBreaksSurviveSaving();
    void emptyStaysEmpty();
    void convertsCharacterFormat();
    void convertsHeadingAndLink();
    void convertsList();
    void hasNoTrailingNewline();
    void dropsUnsupportedStyling();
    void fragmentEmptyStaysEmpty();
    void fragmentConvertsFormat();
    void fragmentSelectionScoped();
    void fragmentHasNoTrailingNewline();
    void fragmentPreservesTableAlignment();
    void convertsWebPages_data();
    void convertsWebPages();
    void readsTheHtmlOfQt_data();
    void readsTheHtmlOfQt();
    void longParagraphIsFast();
    void copiesTheSelection_data();
    void copiesTheSelection();
    void htmlWinsOverItsPicture_data();
    void htmlWinsOverItsPicture();
};

static QTextCursor all(QTextDocument &doc)
{
    QTextCursor c(&doc);
    c.select(QTextCursor::Document);
    return c;
}

void TestRichPaste::plainTextWins_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<bool>("plain");
    QTest::newRow("texto suelto") << "<html><body>uno\ndos</body></html>" << true;
    QTest::newRow("pre") << "<pre>uno\ndos</pre>" << true;
    QTest::newRow("editor de código")
        << "<div style='white-space:pre'><div><span style='color:#f00'>uno</span></div>"
           "<div>dos</div></div>" << true;
    QTest::newRow("br") << "uno<br>dos" << true;
    QTest::newRow("párrafos") << "<p>uno</p><p>dos</p>" << false;
    QTest::newRow("negrita") << "<b>uno</b><br>dos" << false;
    QTest::newRow("negrita css") << "<span style='font-weight: 700'>uno</span><br>dos" << false;
    QTest::newRow("lista") << "<ul><li>uno<li>dos</ul>" << false;
    QTest::newRow("código web") << "<pre><code>uno\ndos</code></pre>" << false;
}

void TestRichPaste::plainTextWins()
{
    QFETCH(QString, html);
    QFETCH(bool, plain);
    QMimeData mime;
    mime.setText(QStringLiteral("uno\ndos"));
    QVERIFY(!mdrichpaste::prefersPlainText(&mime));  // sin HTML no hay nada que elegir
    mime.setHtml(html);
    QCOMPARE(mdrichpaste::prefersPlainText(&mime), plain);
    mime.setText(QStringLiteral("una línea\n"));
    QVERIFY(!mdrichpaste::prefersPlainText(&mime));
}

void TestRichPaste::lineBreaksSurviveSaving_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("markdown");
    QTest::newRow("párrafo") << "<p>uno<br>dos<br>tres</p>" << "uno  \ndos  \ntres\n\n";
    QTest::newRow("encabezado") << "<h2>uno<br>dos</h2>" << "## uno dos\n\n";
}

void TestRichPaste::lineBreaksSurviveSaving()
{
    QFETCH(QString, html);
    QFETCH(QString, markdown);
    QTextDocument doc;
    doc.setHtml(html);
    const QString saved = mdtable::documentMarkdown(&doc);
    QCOMPARE(saved, markdown);
    QTextEdit reopened;
    mdrender::setMarkdownWithExtensions(&reopened, saved);
    QCOMPARE(mdtable::documentMarkdown(reopened.document()), saved);  // estable
}

void TestRichPaste::emptyStaysEmpty()
{
    QCOMPARE(mdrichpaste::htmlToMarkdown(QString()), QString());
}

void TestRichPaste::convertsCharacterFormat()
{
    const QString md = mdrichpaste::htmlToMarkdown(
        QStringLiteral("<p>texto <b>negrita</b> e <i>cursiva</i></p>"));
    QVERIFY(md.contains(QStringLiteral("**negrita**")));
    QVERIFY(md.contains(QStringLiteral("*cursiva*")));
}

void TestRichPaste::convertsHeadingAndLink()
{
    const QString heading = mdrichpaste::htmlToMarkdown(QStringLiteral("<h1>Título</h1>"));
    QVERIFY(heading.startsWith(QStringLiteral("# Título")));

    const QString link = mdrichpaste::htmlToMarkdown(
        QStringLiteral("<p><a href=\"https://example.com\">sitio</a></p>"));
    QVERIFY(link.contains(QStringLiteral("[sitio](https://example.com)")));
}

void TestRichPaste::convertsList()
{
    const QString md = mdrichpaste::htmlToMarkdown(
        QStringLiteral("<ul><li>uno</li><li>dos</li></ul>"));
    QVERIFY(md.contains(QStringLiteral("uno")));
    QVERIFY(md.contains(QStringLiteral("dos")));
    // Qt serializa las viñetas como «- » (lista Markdown), no como texto plano.
    QVERIFY(md.contains(QStringLiteral("- uno")));
}

void TestRichPaste::hasNoTrailingNewline()
{
    const QString md = mdrichpaste::htmlToMarkdown(QStringLiteral("<p>una línea</p>"));
    QVERIFY(!md.endsWith(u'\n'));
}

void TestRichPaste::dropsUnsupportedStyling()
{
    // Color y fuente no son expresables en Markdown: el texto sobrevive, el estilo
    // se descarta (no se incrusta como en un pegado enriquecido normal).
    const QString md = mdrichpaste::htmlToMarkdown(QStringLiteral(
        "<p style=\"color:red;font-family:Comic Sans\">solo texto</p>"));
    QCOMPARE(md.trimmed(), QStringLiteral("solo texto"));
}

void TestRichPaste::fragmentEmptyStaysEmpty()
{
    QTextDocument doc;
    QCOMPARE(mdclip::markdownOf(QTextCursor(&doc)), QString());
}

void TestRichPaste::fragmentConvertsFormat()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("texto **negrita** y *cursiva*"));
    // El fragmento del documento entero serializa igual que el original.
    const QString md = mdclip::markdownOf(all(doc));
    QVERIFY(md.contains(QStringLiteral("**negrita**")));
    QVERIFY(md.contains(QStringLiteral("*cursiva*")));
}

void TestRichPaste::fragmentSelectionScoped()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Uno\n\nDos\n\n# Tres"));
    // Selecciona solo el primer bloque (el encabezado «Uno»).
    QTextCursor c(&doc);
    c.movePosition(QTextCursor::Start);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    const QString md = mdclip::markdownOf(c);
    QVERIFY(md.contains(QStringLiteral("Uno")));
    QVERIFY(md.startsWith(QStringLiteral("# ")));  // conserva el formato de encabezado
    QVERIFY(!md.contains(QStringLiteral("Tres")));  // no se cuela el resto del documento
}

void TestRichPaste::fragmentHasNoTrailingNewline()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("una línea"));
    const QString md = mdclip::markdownOf(all(doc));
    QVERIFY(!md.endsWith(u'\n'));
}

void TestRichPaste::fragmentPreservesTableAlignment()
{
    // La ruta canónica reinyecta la alineación de columnas que toMarkdown() pierde;
    // copiar como Markdown debe conservarla (al contrario que un toMarkdown directo).
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("| a | b |\n|:--|--:|\n| 1 | 2 |"));
    const QString md = mdclip::markdownOf(all(doc));
    QVERIFY(md.contains(QStringLiteral(":--")) || md.contains(QStringLiteral("--:")));
}

// Las líneas de un <pre> salían separadas por una en blanco, y con el formato como asteriscos.
void TestRichPaste::codeKeepsItsLines()
{
    QCOMPARE(mdrichpaste::htmlToMarkdown(QStringLiteral(
                 "<p>a</p><pre><b>int</b> x;\n\n  y;</pre><pre>otra</pre><p>b</p>")),
             QStringLiteral("a\n\n```\nint x;\n\n  y;\n```\n```\notra\n```\nb"));
    QCOMPARE(mdrichpaste::htmlToMarkdown(QStringLiteral(
                 "<table><tr><td><pre>k\nl</pre></td><td>m</td></tr></table>")).trimmed(),
             QStringLiteral("|`k` `l`|m|\n|---|---|"));
}

// Lo que Qt pierde al leer una página.
void TestRichPaste::convertsWebPages_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("markdown");
    QTest::newRow("código en bloque")
        << "<pre><code>def f():\n    return *a*\n\n    # x\n</code></pre>"
        << "```\ndef f():\n    return *a*\n\n    # x\n```";
    QTest::newRow("código en una lista")
        << "<ul><li><pre>cod\nigo</pre></li><li>b</li></ul>" << "- ```\n  cod\n  igo\n  ```\n- b";
    QTest::newRow("código del HTML de Qt")
        << "<html><head><meta name=\"qrichtext\" content=\"1\" /></head><body>\n<p>a</p>\n"
           "<pre style=\"margin-top:12px; margin-bottom:0px;\">x = <span style=\"color:#a31515;\">1</span></pre>\n"
           "<pre style=\"margin-top:0px; margin-bottom:12px;\">y = *2*</pre></body></html>"
        << "a\n\n```\nx = 1\ny = *2*\n```";
    QTest::newRow("código tras un ancla")
        << "<p><a name=\"x\"></a><code>abc</code> d</p>" << "`abc` d";
    QTest::newRow("código en línea")
        << "<p><code>*.txt</code> y <code>C:\\dir</code> y <code>a[0]*2</code></p>"
        << "`*.txt` y `C:\\dir` y `a[0]*2`";
    QTest::newRow("código con otra letra")
        << "<p><code style='font-family:ui-monospace,Menlo'>a*b</code></p>" << "`a*b`";
    QTest::newRow("cita de dos párrafos")
        << "<blockquote><p>uno</p><p>dos</p></blockquote><p>fuera</p>"
        << "> uno\n> \n> dos\n\nfuera";
    QTest::newRow("cita sin margen")
        << "<blockquote style=\"margin: 0px 0px 16px;\" class='>'><p style='margin:0'>uno</p>"
           "<p>dos</p></blockquote><p>fuera</p>"
        << "> uno\n> \n> dos\n\nfuera";
    QTest::newRow("cita con una lista")
        << "<blockquote><p>c1</p><ul><li>x</li></ul><p>c2</p></blockquote>"
        << "> c1\n> \n> - x\n> \n> c2";
    QTest::newRow("cita dentro de otra")
        << "<blockquote><p>a</p><blockquote><p>b</p><p>c</p></blockquote><p>d</p></blockquote>"
        << "> a\n> \n> > b\n> > \n> > c\n> \n> d";
    QTest::newRow("cita con una tabla")
        << "<blockquote><p>a</p><table><tr><td>t</td></tr></table><p>b</p></blockquote>"
        << "> a\n>\n> |t|\n> |---|\n>\n> b";
    QTest::newRow("cita con una raya")
        << "<!-- <blockquote> --><blockquote><hr width=3><p>a</p><HR><blockquote><p>b</p></blockquote><hr></blockquote>"
           "<hr><p>f</p>"
        << "> - - -\n> \n> a\n> \n> - - -\n> \n> > b\n> \n> - - -\n\n- - -\nf";
    QTest::newRow("cita que empieza con más sangría")
        << "<blockquote><div style='margin:0 20px'><p>a</p></div><p>b</p></blockquote><p>f</p>"
        << "> a\n> \n> b\n\nf";
    QTest::newRow("dos citas que se abren a la vez")
        << "<blockquote><blockquote><p>a</p></blockquote><p>b</p></blockquote>" << "> > a\n> \n> b";
    QTest::newRow("cita con solo una tabla")
        << "<blockquote><table><tr><td>t</td></tr></table></blockquote><p>f</p>" << "> |t|\n> |---|\n\nf";
    QTest::newRow("letra de adorno")
        << "<p style=\"font-family:'Monotype Corsiva'\">Querida Ana</p>" << "Querida Ana";
    QTest::newRow("sangría que no es cita")
        << "<p style='margin-left:40px;margin-right:40px'>uno</p><p>dos</p>" << "uno\n\ndos";
    QTest::newRow("etiquetas")
        << "<p>Usa &lt;b&gt; y &lt;script&gt;, 1 &lt; 2 y <code>&lt;i&gt;</code></p>"
        << "Usa \\<b> y \\<script>, 1 < 2 y `<i>`";
    QTest::newRow("etiqueta que abriría un bloque")
        << "<p>&lt;div&gt; al empezar</p><p>&lt;!-- abre</p>" << "\\<div> al empezar\n\n\\<!-- abre";
}

void TestRichPaste::convertsWebPages()
{
    QFETCH(QString, html);
    QFETCH(QString, markdown);
    const QString md = mdrichpaste::htmlToMarkdown(html);
    QCOMPARE(md, markdown);
    QTextEdit reopened;
    mdrender::setMarkdownWithExtensions(&reopened, md);
    QCOMPARE(mdtable::documentMarkdown(reopened.document()).trimmed(), markdown);  // estable
}

// El de cualquier programa de Qt, guardado en un archivo o en el portapapeles.
void TestRichPaste::readsTheHtmlOfQt_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::newRow("listas anidadas")
        << "x\n\n- uno\n  - dos\n  - tres\n- cuatro\n\ny\n\n1.  a\n2.  b\n    - c\n3.  d";
    QTest::newRow("listas con código en otra parte")
        << "x\n\n- uno\n  - dos\n- tres\n\n```\na = 1\n\n  b\n```";
    QTest::newRow("espacios seguidos") << "Uno dos\n\nUsa `a  b` ya";
    QTest::newRow("empieza por código") << "```\nx = 1\ny = *2*\n```";
}

void TestRichPaste::readsTheHtmlOfQt()
{
    QFETCH(QString, markdown);
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, markdown);
    QCOMPARE(mdrichpaste::htmlToMarkdown(edit.toHtml()), markdown);
    // El del portapapeles lleva señalado dónde empieza y acaba lo copiado.
    QTextCursor all(edit.document());
    all.select(QTextCursor::Document);
    QMimeData mime;
    mime.setHtml(all.selection().toHtml());
    QCOMPARE(mdrichpaste::htmlToMarkdown(mime.html()), markdown);
}

// Con miles de etiquetas o de códigos en un párrafo, el tiempo era cuadrático: 25 s con el doble de estos.
void TestRichPaste::longParagraphIsFast()
{
    for (const char *piece : {"&lt;b&gt; x ", "<code>b</code> x ", "&lt;tag&gt;<br>"}) {
        const QString html = QStringLiteral("<p>%1</p>").arg(QString::fromLatin1(piece).repeated(10000));
        QMimeData mime;
        mime.setHtml(html);
        QTextDocument doc;
        QTextCursor cursor(&doc);
        QElapsedTimer timer;
        timer.start();
        mdclip::insert(cursor, mdclip::read(&mime));
        QVERIFY2(timer.elapsed() < 5000, qPrintable(QString::number(timer.elapsed())));
    }
}

// «Copiar como Markdown» da lo que hay en el archivo, también en el primer bloque.
void TestRichPaste::copiesTheSelection_data()
{
    QTest::addColumn<QString>("source");
    QTest::addColumn<QString>("from");
    QTest::addColumn<QString>("to");
    QTest::addColumn<QString>("markdown");
    const QString code = QStringLiteral("x\n\n```js hl=1\na = 1\n\nb\n```\n\ny\n");
    QTest::newRow("código") << code << "a = 1" << "b" << "```js hl=1\na = 1\n\nb\n```";
    QTest::newRow("trozo de código") << code << "= 1" << "= 1" << "`= 1`";
    QTest::newRow("cita") << "x\n\n> a\n>\n> b\n" << "a" << "b" << "> a\n> \n> b";
    QTest::newRow("palabra de una cita") << "x\n\n> un dos\n" << "dos" << "dos" << "dos";
    QTest::newRow("aviso")
        << "x\n\n> [!NOTE]\n> texto\n" << "[!NOTE]" << "texto" << "> [!NOTE]\n> texto";
    QTest::newRow("encabezado") << "x\n\n## Tit **b** fin\n" << "Tit" << "fin" << "## Tit **b** fin";
    QTest::newRow("trozo de encabezado")
        << "x\n\n## Tit **b** fin\n" << "it" << "fi" << "it **b** fi";
    QTest::newRow("encabezado a medias y más")
        << "## Uno dos\n\ntres\n" << "dos" << "tres" << "## dos\n\ntres";
    QTest::newRow("numeración") << "5. a\n6. b\n7. c\n" << "b" << "c" << "6.  b\n7.  c";
    QTest::newRow("sublista")
        << "- a\n  - b\n  - c\n- d\n" << "b" << "d" << "- b\n- c\n- d";
    QTest::newRow("HTML")
        << "x\n\n<div align=\"center\">\n<b>y</b>\n</div>\n\nz\n" << "<div" << "</div>"
        << "<div align=\"center\">\n<b>y</b>\n</div>";
    QTest::newRow("fórmula a medias") << "x $a^2+b$ z\n" << "+b" << "z" << "$a^2+b$ z";
}

void TestRichPaste::copiesTheSelection()
{
    QFETCH(QString, source);
    QFETCH(QString, from);
    QFETCH(QString, to);
    QFETCH(QString, markdown);
    QTextEdit editor;
    mdrender::setMarkdownWithExtensions(&editor, source);
    const QString before = mdtable::documentMarkdown(editor.document());
    QTextCursor c = editor.document()->find(from);
    const QTextCursor end = editor.document()->find(to, c.selectionStart());
    QVERIFY(!c.isNull() && !end.isNull());
    c.setPosition(c.selectionStart());
    c.setPosition(end.selectionEnd(), QTextCursor::KeepAnchor);
    QCOMPARE(mdclip::markdownOf(c), markdown);
    QCOMPARE(mdtable::documentMarkdown(editor.document()), before);
}

void TestRichPaste::htmlWinsOverItsPicture_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<bool>("wins");
    QTest::newRow("celdas") << "<table><tr><td>1</td><td>2</td></tr></table>" << true;
    QTest::newRow("imagen del navegador") << "<meta charset='utf-8'><img src='http://e.com/a.png'>" << false;
    QTest::newRow("sin HTML") << QString() << false;
}

void TestRichPaste::htmlWinsOverItsPicture()
{
    QFETCH(QString, html);
    QFETCH(bool, wins);
    QMimeData mime;
    if (!html.isEmpty())
        mime.setHtml(html);
    QVERIFY(!mdrichpaste::prefersHtml(&mime));  // sin imagen no hay nada que elegir
    mime.setImageData(QImage(2, 2, QImage::Format_RGB32));
    QCOMPARE(mdrichpaste::prefersHtml(&mime), wins);
}

QTEST_MAIN(TestRichPaste)
#include "tst_richpaste.moc"
