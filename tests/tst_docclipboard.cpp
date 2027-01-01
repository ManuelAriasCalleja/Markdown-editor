#include <QtTest>

#include <memory>

#include <QClipboard>
#include <QElapsedTimer>
#include <QInputDialog>
#include <QMimeData>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>
#include <QTimer>

#include "blockconstructs.h"
#include "diagramdoc.h"
#include "docclipboard.h"
#include "focuseditor.h"
#include "markdownrender.h"
#include "richpaste.h"
#include "tableedit.h"

#include "editorstack.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

// Copiar y pegar trozos del documento (mdclip), por el editor de verdad.
class TestDocClipboard : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void whatIsCopiedIsPasted_data();
    void whatIsCopiedIsPasted();
    void everyCutCanBeUndoneByPasting_data();
    void everyCutCanBeUndoneByPasting();
    void cutCellsGoWhereTheyArePasted();
    void columnsKeepTheirAlignment();
    void onlyWhatWasCutIsPutBack_data();
    void onlyWhatWasCutIsPutBack();
    void pasteInsideAContainer_data();
    void pasteInsideAContainer();
    void plainTextInAContainer();
    void pastedInCode_data();
    void pastedInCode();
    void partOfABlockIsOnlyText_data();
    void partOfABlockIsOnlyText();
    void lineBreaksAtTheEnds();
    void previewsAreNotCopied();
    void otherProgramsCanReadIt();
    void textOfAWebPage_data();
    void textOfAWebPage();
    void lineAfterAHeading();
    void codeBeforeAnItem();
    void onARule();
    void newBlockInAnEmptyDocument();
    void imageInLiteralText_data();
    void imageInLiteralText();
    void snippets();
    void stylesOfAWebPageAreNotKept();
    void nestedTablesAreFast();
    void oneUndoStep();
    void imageInTheSourceView();
    void quoteBarIsLeftOfTheBullet();

private:
    class Editor : public FocusEditor
    {
    public:
        using FocusEditor::createMimeDataFromSelection;
        using FocusEditor::insertFromMimeData;
        explicit Editor(const QString &md = QString())
        {
            setAcceptRichText(true);
            if (!md.isEmpty())
                mdrender::setMarkdownWithExtensions(this, md);
        }
        QString markdown() const { return mdtable::documentMarkdown(document()).trimmed(); }
        // Selecciona `text` o, si es vacío, deja el cursor al final de `after`.
        void select(const QString &text)
        {
            const QTextCursor found = document()->find(text);
            QVERIFY2(!found.isNull(), qPrintable(text));
            setTextCursor(found);
        }
        void placeAfter(const QString &text)
        {
            select(text);
            QTextCursor c = textCursor();
            c.setPosition(c.selectionEnd());
            setTextCursor(c);
        }
    };
    using Mime = std::unique_ptr<QMimeData>;
    static Mime copy(const QString &md, const QString &part = QString())
    {
        Editor from(md);
        if (part.isEmpty())
            from.selectAll();
        else
            from.select(part);
        return Mime(from.createMimeDataFromSelection());
    }
    static void addBlocks();
    static void pasteImage(FocusEditor *editor);
};

void TestDocClipboard::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void TestDocClipboard::addBlocks()
{
    QTest::addColumn<QString>("md");
    QTest::newRow("código") << "uno\n\n```py t=1\na = 1\n\n  b = 2 * 3 * 4\n```\nfin";
    QTest::newRow("código sangrado") << "uno\n\n    a = 1\n      b\n\nfin";
    QTest::newRow("cita") << "uno\n\n> a\n>\n> b\n\nfin";
    QTest::newRow("cita anidada") << "> a\n>\n> > b";
    QTest::newRow("HTML") << "<pre>\na\n  *b* c\n</pre>";
    QTest::newRow("super y subíndice") << "hola x^2^ y H~2~O fin";
    QTest::newRow("encabezado") << "## Uno\n\np";
    QTest::newRow("encabezado con negrita") << "## Tit **b** fin\n\np";
    QTest::newRow("encabezado en una lista") << "- # T";
    QTest::newRow("título de un enlace") << "ver [uno](http://e.com/a \"tit\") ya";
    QTest::newRow("imagen") << "a ![alt](a.png \"t\") **b** [c](http://d)";
    QTest::newRow("listas") << "- a\n  - b\n\n    c\n- d\n\n1.  x\n2.  y";
    QTest::newRow("tareas") << "- [ ] t\n- [x] u";
    QTest::newRow("numerada") << "3.  tres\n4.  cuatro";
    QTest::newRow("código en una lista") << "- a\n  ```js\n  x\n  ```\n- b";
    QTest::newRow("tabla") << "p\n\n|a|b  |\n|:--|--:|\n|1  |*2*|\n\nq";
    QTest::newRow("comentario") << "uno\n\n<!-- ab\ncd -->\n\ndos";
    QTest::newRow("tabla citada") << "> |a|b|\n> |--|--|\n> |1|2|\n\nx";
}

void TestDocClipboard::whatIsCopiedIsPasted_data()
{
    addBlocks();
    QTest::newRow("dos códigos") << "```\na\n```\n```\nb\n```";
    QTest::newRow("dos citas") << "> a\n\n> b";
    QTest::newRow("aviso") << "> [!NOTE]\n> texto";
    QTest::newRow("regla antes de una tabla") << "uno\n\n---\n\n|a|\n|---|\n|1|\n\nfin";
    QTest::newRow("elemento vacío antes de una tabla") << "- x\n-\n\n|a|\n|---|\n|1|\n\nfin";
    QTest::newRow("código acabado en blanco y tabla") << "```\nx\n\n```\n\n|a|\n|---|\n|1|\n\nfin";
    QTest::newRow("dos tablas citadas") << "> |a|\n> |---|\n> |1|\n>\n> b\n>\n> |c|\n> |---|\n> |2|";
    QTest::newRow("acaba en código") << "uno\n\n- a\n\n```\nb\n```";
}

void TestDocClipboard::whatIsCopiedIsPasted()
{
    QFETCH(QString, md);
    const QString saved = Editor(md).markdown();
    Editor to;
    to.insertFromMimeData(copy(md).get());
    QCOMPARE(to.markdown(), saved);
    for (const char *before : {"uno\n\n---", "---\n\nuno", "- a\n- b", "> a\n>\n> b"}) {
        Editor over(QString::fromUtf8(before));
        over.selectAll();
        over.insertFromMimeData(copy(md).get());
        // Un solo párrafo sí toma el formato de lo que sustituye.
        const Editor alone(md);
        if (mdrichpaste::hasBlocks(*alone.document()) || mdclip::isLiteral(alone.document()->begin()))
            QCOMPARE(over.markdown(), saved);
    }
    to.selectAll();
    to.cut();
    to.insertFromMimeData(copy(md).get());
    QCOMPARE(to.markdown(), saved);

    // Detrás de un texto, lo que no es un párrafo empieza el suyo.
    Editor after(QStringLiteral("x\n\ny"));
    after.placeAfter(QStringLiteral("x"));
    after.insertFromMimeData(copy(QStringLiteral("> c\n\n") + md).get());
    QVERIFY2(after.markdown().startsWith(QStringLiteral("x\n\n> c\n")), qPrintable(after.markdown()));
    QVERIFY2(after.markdown().endsWith(QStringLiteral("y")), qPrintable(after.markdown()));
    QCOMPARE(Editor(after.markdown()).markdown(), after.markdown());
}

void TestDocClipboard::everyCutCanBeUndoneByPasting_data()
{
    addBlocks();
    QTest::newRow("enlaces pegados") << "a [uno](u)[dos](v) b";
    QTest::newRow("enlaces iguales pegados") << "a [uno](u)[dos](u)[tres](u) b";
    QTest::newRow("direcciones pegadas") << "<http://e.es><http://f.es>";
    QTest::newRow("lista y párrafo") << "- a\n- b\n\nparrafo\n\nfin";
    QTest::newRow("lista y título") << "- a\n- b\n\n# T\n\nfin";
    QTest::newRow("lista y código") << "- a\n\n```c\ncod\n```\nfin";
    QTest::newRow("cita y lista") << "> q\n\n- a\n\nfin";
    QTest::newRow("título y tabla") << "# Tit\n\n|a|b|\n|---|---|\n|1|2|\n\nfin";
    QTest::newRow("lista y tabla") << "- x\n- y\n\n|a|b|\n|---|---|\n|1|2|\n\nfin";
}

// Cada trozo posible, cortado y pegado en el mismo sitio.
void TestDocClipboard::everyCutCanBeUndoneByPasting()
{
    QFETCH(QString, md);
    const Editor original(md);
    const QString saved = original.markdown();
    const int count = original.document()->characterCount();
    for (int from = 0; from < count; ++from) {
        for (int to = from + 1; to < count; ++to) {
            Editor editor(md);
            QTextCursor c(editor.document());
            c.setPosition(from);
            c.setPosition(to, QTextCursor::KeepAnchor);
            editor.setTextCursor(c);
            const Mime data(editor.createMimeDataFromSelection());
            c = editor.textCursor();
            c.removeSelectedText();
            editor.setTextCursor(c);
            editor.insertFromMimeData(data.get());
            QVERIFY2(editor.markdown() == saved,
                     qPrintable(QStringLiteral("de %1 a %2:\n%3").arg(from).arg(to).arg(editor.markdown())));
        }
    }
}

// Las celdas cortadas se reponen en su sitio, y en otro se pegan como cualquier otra cosa.
void TestDocClipboard::cutCellsGoWhereTheyArePasted()
{
    const QString md = QStringLiteral("|a|b|\n|---|---|\n|1|2|\n|3|4|\n\ndos\n\n|x|y|\n|---|---|\n|8|9|");
    const auto pasted = [&](const QString &place) {
        Editor editor(md);
        QTextTable *table = editor.document()->find(QStringLiteral("1")).currentTable();
        QTextCursor c = table->cellAt(1, 0).firstCursorPosition();
        c.setPosition(table->cellAt(1, 1).lastPosition(), QTextCursor::KeepAnchor);
        editor.setTextCursor(c);
        const Mime data(editor.createMimeDataFromSelection());
        c.removeSelectedText();
        editor.setTextCursor(c);
        if (!place.isEmpty())
            editor.placeAfter(place);
        editor.insertFromMimeData(data.get());
        return editor.markdown();
    };
    const QString original = Editor(md).markdown();
    QString cut = original;
    cut.replace(QLatin1String("|1|2|"), QLatin1String("| | |"));
    QCOMPARE(pasted(QString()), original);

    const QString below = pasted(QStringLiteral("dos"));
    QVERIFY2(below.contains(QLatin1String("|1|2|")), qPrintable(below));
    QVERIFY2(below.indexOf(QLatin1String("|1|2|")) > below.indexOf(QLatin1String("dos")), qPrintable(below));
    for (const QString &cell : {QStringLiteral("3"), QStringLiteral("8")}) {
        const QString md2 = pasted(cell);
        QVERIFY2(!md2.contains(QLatin1String("|1|2|")), qPrintable(md2));
        QVERIFY2(md2.contains(QLatin1Char('|') + cell + QLatin1String("1 2|")), qPrintable(md2));
    }
}

// Lo pegado ocupa la celda entera, pero la alineación sigue siendo la de la columna.
void TestDocClipboard::columnsKeepTheirAlignment()
{
    const QString md = QStringLiteral("|a|b|\n|:-:|--:|\n|1|2|\n|3|4|\n\nfin **neg** z");
    QMimeData html;
    html.setHtml(QStringLiteral("<p>99</p>"));
    Mime copied[] = {copy(md, QStringLiteral("4")), copy(md, QStringLiteral("neg")), copy(md, QStringLiteral("fin"))};
    for (const QMimeData *data : std::initializer_list<const QMimeData *>{
             copied[0].get(), copied[1].get(), copied[2].get(), &html}) {
        for (const char *cell : {"1", "2"}) {
            for (const bool emptied : {false, true}) {
                Editor editor(md);
                editor.select(QLatin1String(cell));
                if (emptied)
                    editor.textCursor().removeSelectedText();
                editor.insertFromMimeData(data);
                QVERIFY2(!editor.markdown().contains(QLatin1String("|1|2|")), cell);
                QVERIFY2(editor.markdown().contains(QRegularExpression(QStringLiteral("\\|:-+:\\|-+:\\|"))),
                         qPrintable(editor.markdown()));
            }
        }
    }
    MainWindow w;
    w.m_stack->setBodyMarkdown(md);
    w.m_stack->editor()->setTextCursor(w.m_stack->editor()->document()->find(QStringLiteral("2")));
    w.m_stack->insertMarkdown(QStringLiteral("**k**"));
    const QString saved = mdtable::documentMarkdown(w.m_stack->editor()->document());
    QVERIFY2(saved.contains(QLatin1String("--:|")), qPrintable(saved));
}

void TestDocClipboard::onlyWhatWasCutIsPutBack_data()
{
    QTest::addColumn<QString>("other");
    QTest::addColumn<QString>("expected");
    QTest::newRow("un enlace") << "x [hola](http://e.com) y" << "uno [hola](http://e.com) dos";
    QTest::newRow("negrita") << "x **hola** y" << "uno **hola** dos";
    QTest::newRow("lo mismo") << "x hola y" << "uno hola dos";
}

// Entre cortar y pegar se ha copiado en otra pestaña el mismo texto con otro formato.
void TestDocClipboard::onlyWhatWasCutIsPutBack()
{
    QFETCH(QString, other);
    QFETCH(QString, expected);
    Editor editor(QStringLiteral("uno hola dos"));
    editor.select(QStringLiteral("hola"));
    const Mime cut(editor.createMimeDataFromSelection());
    editor.textCursor().removeSelectedText();
    const Mime copied = copy(other, QStringLiteral("hola"));
    editor.insertFromMimeData(copied.get());
    QCOMPARE(editor.markdown(), expected);
}

void TestDocClipboard::pasteInsideAContainer_data()
{
    QTest::addColumn<QString>("copied");  // "<…" es HTML de fuera
    QTest::addColumn<QString>("md");      // se pega detrás de «dos»
    QTest::addColumn<bool>("newLine");
    QTest::addColumn<QString>("expected");
    QTest::newRow("párrafos en una cita")
        << "a\n\nb\n\nc" << "> dos\n>\n> tres" << true << "> dos\n>\n> a\n>\n> b\n>\n> c\n>\n> tres";
    QTest::newRow("párrafos de una web en una cita")
        << "<p>a</p><p>b</p>" << "> dos\n>\n> tres" << false << "> dosa\n>\n> b\n>\n> tres";
    QTest::newRow("párrafos de otra cita")
        << "> a\n>\n> b" << "> dos\n>\n> tres" << true << "> dos\n>\n> a\n>\n> b\n>\n> tres";
    QTest::newRow("una tabla en una cita")
        << "|a|\n|---|\n|1|" << "> dos\n>\n> tres" << true
        << "> dos\n>\n> |a|\n> |---|\n> |1|\n>\n> tres";
    QTest::newRow("párrafos en un elemento")
        << "a\n\nb" << "- dos\n- tres" << true << "- dos\n- a\n\n  b\n\n- tres";
    QTest::newRow("una lista en un elemento vacío")
        << "- a\n- d" << "- uno\n- dos\n- tres" << true << "- uno\n- dos\n- a\n- d\n- tres";
    QTest::newRow("una lista detrás de un elemento")
        << "- a\n- d" << "- uno\n- dos\n- tres" << false << "- uno\n- dos\n- a\n- d\n- tres";
    QTest::newRow("una lista de una web")
        << "<ul><li>a</li><li>d</li></ul>" << "- dos\n- tres" << true << "- dos\n- a\n- d\n- tres";
    QTest::newRow("una lista en otra de más adentro")
        << "- a\n  - d" << "- uno\n  - dos\n- tres" << true << "- uno\n  - dos\n  - a\n    - d\n- tres";
    QTest::newRow("código en un elemento")
        << "```js\nx\ny\n```" << "- dos\n- tres" << false << "- dos\n\n  ```js\n  x\n  y\n  ```\n- tres";
    // Un elemento recién abierto tiene dentro lo que se pegue.
    QTest::newRow("código en un elemento vacío")
        << "```js\nx\ny\nz\n```" << "- dos\n- tres" << true
        << "- dos\n-\n  ```js\n  x\n  y\n  z\n  ```\n- tres";
    QTest::newRow("una cita en un elemento vacío")
        << "> a\n>\n> b" << "- dos\n- tres" << true << "- dos\n- > a\n  >\n  > b\n\n- tres";
    QTest::newRow("un aviso en un elemento vacío")
        << "> [!NOTE]\n> texto" << "- dos\n- tres" << true
        << "- dos\n- > [!NOTE]\n  > texto\n\n- tres";
    QTest::newRow("una lista citada en un elemento vacío")
        << "> - a\n> - b" << "- dos\n- tres" << true << "- dos\n- > - a\n  > - b\n\n- tres";
    QTest::newRow("una lista citada detrás de un elemento")
        << "> - a\n> - b" << "- dos\n- tres" << false << "- dos\n\n  > - a\n  > - b\n\n- tres";
    QTest::newRow("una regla en un elemento vacío")
        << "---\n\na" << "- dos\n- tres" << true << "- dos\n- ___\n\n  a\n\n- tres";
    QTest::newRow("código en un elemento vacío de más adentro")
        << "```js\nx\ny\n```" << "- uno\n  - dos\n- tres" << true
        << "- uno\n  - dos\n  -\n    ```js\n    x\n    y\n    ```\n- tres";
    QTest::newRow("código en una tarea vacía")
        << "```js\nx\ny\n```" << "- [ ] dos\n- [ ] tres" << true
        << "- [ ] dos\n- [ ]\n  ```js\n  x\n  y\n  ```\n- [ ] tres";
    QTest::newRow("un encabezado en un párrafo")
        << "## Un **a**" << "uno dos tres" << false << "uno dosUn **a** tres";
    QTest::newRow("un encabezado en otro") << "# a" << "## dos b" << false << "## dosa b";
}

void TestDocClipboard::pasteInsideAContainer()
{
    QFETCH(QString, copied);
    QFETCH(QString, md);
    QFETCH(bool, newLine);
    QFETCH(QString, expected);
    Mime data;
    if (copied.startsWith(QLatin1Char('<'))) {
        data = std::make_unique<QMimeData>();
        data->setHtml(copied);
    } else {
        data = copy(copied);
    }
    Editor to(md);
    to.placeAfter(QStringLiteral("dos"));
    if (newLine)
        QTest::keyClick(&to, Qt::Key_Return);
    to.insertFromMimeData(data.get());
    // Como lo escribe el editor, con sus blancos.
    QCOMPARE(to.markdown(), Editor(expected).markdown());
}

void TestDocClipboard::plainTextInAContainer()
{
    QMimeData data;
    data.setText(QStringLiteral("a\nb"));
    Editor quote(QStringLiteral("> dos\n>\n> tres"));
    quote.placeAfter(QStringLiteral("dos"));
    quote.insertFromMimeData(&data);
    QCOMPARE(quote.markdown(), Editor(QStringLiteral("> dosa\n>\n> b\n>\n> tres")).markdown());
    Editor list(QStringLiteral("- dos\n- tres"));
    list.placeAfter(QStringLiteral("dos"));
    list.insertFromMimeData(&data);
    QCOMPARE(list.markdown(), QStringLiteral("- dosa\n- b\n- tres"));
}

void TestDocClipboard::pastedInCode_data()
{
    QTest::addColumn<QString>("copied");  // "=…" es texto plano, y "<…", HTML
    QTest::addColumn<QString>("expected");
    QTest::newRow("varias líneas") << "=a\nb" << "uno\ndosa\nb\ntres";
    QTest::newRow("líneas de Windows") << "=a\r\nb" << "uno\ndosa\nb\ntres";
    QTest::newRow("líneas de código") << "```py\na\n  b\n```" << "uno\ndosa\n  b\ntres";
    QTest::newRow("con formato") << "a **b** [c](http://x) d ![z](a.png)"
                                 << "uno\ndosa b c d ![z](a.png)\ntres";
    QTest::newRow("de una web") << "<p>a <b>b</b> <a href='http://x'>c</a> d</p>"
                                << "uno\ndosa b c d\ntres";
}

void TestDocClipboard::pastedInCode()
{
    QFETCH(QString, copied);
    QFETCH(QString, expected);
    Mime data = std::make_unique<QMimeData>();
    if (copied.startsWith(QLatin1Char('='))) {
        data->setText(copied.mid(1));
    } else if (copied.startsWith(QLatin1Char('<'))) {
        data->setHtml(copied);  // no todos los programas ponen también el texto
    } else {
        data = copy(copied);
    }
    Editor to(QStringLiteral("```js\nuno\ndos\ntres\n```"));
    to.placeAfter(QStringLiteral("dos"));
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), QStringLiteral("```js\n") + expected + QStringLiteral("\n```"));

    Editor html(QStringLiteral("<pre>\ndos\n</pre>"));
    html.placeAfter(QStringLiteral("dos"));
    html.insertFromMimeData(data.get());
    QCOMPARE(html.document()->blockCount(), 1);
    QCOMPARE(html.markdown(), QStringLiteral("<pre>\n") + expected.mid(4).chopped(5)
                                  + QStringLiteral("\n</pre>"));
}

void TestDocClipboard::partOfABlockIsOnlyText_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("part");
    QTest::addColumn<QString>("expected");
    QTest::newRow("encabezado") << "## Uno dos" << "dos" << "dos";
    QTest::newRow("negrita de un encabezado") << "## Uno **dos**" << "dos" << "**dos**";
    QTest::newRow("cita") << "> Uno dos" << "dos" << "dos";
    QTest::newRow("elemento") << "- Uno dos" << "dos" << "dos";
    QTest::newRow("código") << "```\nUno dos\n```" << "dos" << "`dos`";
    QTest::newRow("cabecera de una tabla") << "|Uno|\n|---|\n|dos|" << "Uno" << "Uno";
    QTest::newRow("con blancos") << "Uno dos tres" << " dos " << " dos ";
}

void TestDocClipboard::partOfABlockIsOnlyText()
{
    QFETCH(QString, md);
    QFETCH(QString, part);
    QFETCH(QString, expected);
    Editor to(QStringLiteral("xy"));
    to.placeAfter(QStringLiteral("x"));
    const Mime data = copy(md, part);
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), QStringLiteral("x%1y").arg(expected));
    if (!part.startsWith(QLatin1Char(' ')))
        QCOMPARE(QString::fromUtf8(data->data(QStringLiteral("text/markdown"))), expected);
}

// Un salto de línea al principio o al final de lo copiado no se pierde.
void TestDocClipboard::lineBreaksAtTheEnds()
{
    Editor from(QStringLiteral("uno\n\ndos\n\ntres"));
    const auto paste = [&from](int start, int end) {
        QTextCursor c(from.document());
        c.setPosition(start);
        c.setPosition(end, QTextCursor::KeepAnchor);
        from.setTextCursor(c);
        const Mime data(from.createMimeDataFromSelection());
        Editor to(QStringLiteral("xy"));
        to.placeAfter(QStringLiteral("x"));
        to.insertFromMimeData(data.get());
        return to.markdown();
    };
    QCOMPARE(paste(3, 7), QStringLiteral("x\n\ndosy"));
    QCOMPARE(paste(4, 8), QStringLiteral("xdos\n\ny"));
    QCOMPARE(paste(3, 8), QStringLiteral("x\n\ndos\n\ny"));
    QCOMPARE(paste(3, 4), QStringLiteral("x\n\ny"));
}

void TestDocClipboard::previewsAreNotCopied()
{
    Editor from(QStringLiteral("uno\n\n```plantuml\nA -> B\n```\n\nfin"));
    QTextCursor c = from.document()->find(QStringLiteral("B"));
    c.movePosition(QTextCursor::EndOfBlock);
    QTextBlockFormat preview;
    preview.setProperty(mddiagram::PreviewBlockProperty, true);
    c.insertBlock(preview, QTextCharFormat());
    QTextImageFormat image;
    image.setName(QLatin1String(mddiagram::kPreviewImageScheme) + QStringLiteral("x"));
    c.insertImage(image);
    from.selectAll();
    const Mime data(from.createMimeDataFromSelection());
    QCOMPARE(data->text(), QStringLiteral("uno\nA -> B\nfin"));
    QVERIFY(!data->html().contains(QLatin1String(mddiagram::kPreviewImageScheme)));
    Editor to;
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), from.markdown());
    QVERIFY(!to.markdown().contains(QLatin1String(mddiagram::kPreviewImageScheme)));

    from.setTextCursor(c);  // solo la imagen
    c.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
    from.setTextCursor(c);
    const Mime alone(from.createMimeDataFromSelection());
    Editor empty(QStringLiteral("a"));
    empty.insertFromMimeData(alone.get());
    QCOMPARE(empty.markdown(), QStringLiteral("a"));
    QCOMPARE(mdclip::markdownOf(c), QString());
}

void TestDocClipboard::otherProgramsCanReadIt()
{
    const QString md = QStringLiteral("a ![alt](a.png) **b** <a id=\"q\"></a>[c](http://d)");
    const Mime data = copy(md);
    QCOMPARE(data->text(), QStringLiteral("a ![alt](a.png) b <a id=\"q\"></a>c"));
    QCOMPARE(QString::fromUtf8(data->data(QStringLiteral("text/markdown"))), md);
    Editor source;
    source.setAcceptRichText(false);
    source.insertFromMimeData(data.get());
    QVERIFY(!source.toPlainText().contains(QChar::ObjectReplacementCharacter));
    QCOMPARE(copy(QStringLiteral("|a|b|\n|---|---|\n|1|2|"))->text(), QStringLiteral("a\nb\n1\n2"));
}

void TestDocClipboard::textOfAWebPage_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("expected");
    QTest::newRow("super y subíndice")
        << "<p>El 10<sup>6</sup> y a<sub>1</sub></p>" << "El 10^6^ y a~1~";
    QTest::newRow("con espacios") << "<p>a<sup>b c</sup></p>" << "a^b^ ^c^";
    QTest::newRow("tachado") << "<del>z</del> <strike class='x'>y</strike> <s>w</s>" << "~~z~~ ~~y~~ ~~w~~";
    QTest::newRow("encabezado") << "<h2>Uno</h2><p>a</p>" << "## Uno\n\na";
}

void TestDocClipboard::textOfAWebPage()
{
    QFETCH(QString, html);
    QFETCH(QString, expected);
    QMimeData data;
    data.setHtml(html);
    Editor to;
    to.insertFromMimeData(&data);
    QCOMPARE(to.markdown(), expected);
    QCOMPARE(mdrichpaste::htmlToMarkdown(html), expected);
    QCOMPARE(Editor(expected).markdown(), expected);
}

// Detrás del título queda un párrafo: otro título, vacío, se llevaba lo que hubiera debajo.
void TestDocClipboard::lineAfterAHeading()
{
    Editor from(QStringLiteral("aa\n\nbb"));
    QTextCursor line(from.document());
    line.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
    from.setTextCursor(line);
    const Mime data(from.createMimeDataFromSelection());
    for (const char *below : {"párrafo", "> cita", "- a\n- b", "> [!NOTE]\n> c", "```\nx\n```"}) {
        const QString rest = QStringLiteral("\n\n") + QString::fromUtf8(below);
        Editor to(QStringLiteral("# Otro") + rest);
        to.placeAfter(QStringLiteral("Otro"));
        to.insertFromMimeData(data.get());
        QCOMPARE(Editor(to.markdown()).markdown(), Editor(QStringLiteral("# Otroaa") + rest).markdown());
    }
}

void TestDocClipboard::codeBeforeAnItem()
{
    Editor to(QStringLiteral("- uno\n- dos"));
    to.setTextCursor(QTextCursor(to.document()->begin().next()));
    to.insertFromMimeData(copy(QStringLiteral("```js\nx\ny\n```")).get());
    QCOMPARE(to.markdown(), Editor(QStringLiteral("- uno\n-\n  ```js\n  x\n  y\n  ```\n- dos")).markdown());
}

// Con el cursor en una regla, lo pegado va detrás y la regla se queda.
void TestDocClipboard::onARule()
{
    for (const char *copied : {"aa", "aa\n\nbb", "- a\n- b", "> c", "|a|\n|---|\n|1|"}) {
        const QString md = QString::fromUtf8(copied);
        Editor to(QStringLiteral("uno\n\n---\n\nfin"));
        to.setTextCursor(QTextCursor(to.document()->begin().next()));
        to.insertFromMimeData(copy(md).get());
        QCOMPARE(to.markdown(), Editor(QStringLiteral("uno\n\n---\n\n%1\n\nfin").arg(md)).markdown());
    }
}

// Lo que se acaba de crear en un documento vacío no es lo que queda tras cortarlo entero.
void TestDocClipboard::newBlockInAnEmptyDocument()
{
    const Mime data = copy(QStringLiteral("- a **b**\n- c"));
    Editor code;
    CodeBlock().toggle(&code);
    code.insertFromMimeData(data.get());
    QCOMPARE(code.markdown(), QStringLiteral("```\na b\nc\n```"));

    Editor again(QStringLiteral("```\nx\ny\n```"));
    again.selectAll();
    again.cut();
    CodeBlock().toggle(&again);  // lo quita
    CodeBlock().toggle(&again);
    again.insertFromMimeData(data.get());
    QCOMPARE(again.markdown(), QStringLiteral("```\na b\nc\n```"));

    Editor typed;
    CodeBlock().toggle(&typed);
    QTest::keyClicks(&typed, QStringLiteral("x"));
    QTest::keyClick(&typed, Qt::Key_Backspace);
    typed.insertFromMimeData(data.get());
    QCOMPARE(typed.markdown(), QStringLiteral("```\na b\nc\n```"));

    Editor opened(QStringLiteral("uno\n\ndos"));
    mdrender::setMarkdownWithExtensions(&opened, QStringLiteral("```\n\n```"));
    opened.insertFromMimeData(data.get());
    QCOMPARE(opened.markdown(), QStringLiteral("```\na b\nc\n```"));

    Editor quote;
    Blockquote().toggle(&quote);
    quote.insertFromMimeData(data.get());
    QCOMPARE(quote.markdown(), Editor(QStringLiteral("> - a **b**\n> - c")).markdown());
}

// Un snippet no es un trozo de un párrafo: lo que es una lista lo sigue siendo.
void TestDocClipboard::snippets()
{
    MainWindow w;
    EditorStack *stack = w.m_stack;
    const auto insertAfter = [stack](const char *md, const QString &text, const char *snippet) {
        stack->setBodyMarkdown(QString::fromUtf8(md));
        QTextCursor c = stack->editor()->document()->find(text);
        c.setPosition(c.selectionEnd());
        stack->editor()->setTextCursor(c);
        stack->insertMarkdown(QString::fromUtf8(snippet));
        return mdtable::documentMarkdown(stack->editor()->document()).trimmed();
    };
    QCOMPARE(insertAfter("uno dos", QStringLiteral("uno"), "- a"), QStringLiteral("uno\n\n- a\n\ndos"));
    QCOMPARE(insertAfter("uno dos", QStringLiteral("uno"), " **a**"), QStringLiteral("uno**a** dos"));
    QCOMPARE(insertAfter("```\nuno\ndos\n```", QStringLiteral("uno"), "**a**\n\n- b"),
             QStringLiteral("```\nuno**a**\n\n- b\ndos\n```"));
    QCOMPARE(insertAfter("uno", QStringLiteral("uno"), "```\na\nb\n```"),
             QStringLiteral("uno\n\n```\na\nb\n```"));
}

void TestDocClipboard::stylesOfAWebPageAreNotKept()
{
    QMimeData data;
    data.setHtml(QStringLiteral("<p style='color:#fff;background:#1e1e1e;font-size:32px;font-family:Arial'>"
                                "blanco <b>y</b></p>"));
    Editor to(QStringLiteral("uno"));
    to.placeAfter(QStringLiteral("uno"));
    to.insertFromMimeData(&data);
    for (auto it = to.document()->begin().begin(); !it.atEnd(); ++it) {
        const QTextCharFormat format = it.fragment().charFormat();
        for (const int property :
             {int(QTextFormat::ForegroundBrush), int(QTextFormat::BackgroundBrush),
              int(QTextFormat::FontPixelSize), int(QTextFormat::FontPointSize),
              int(QTextFormat::FontFamilies)})
            QVERIFY2(!format.hasProperty(property), qPrintable(it.fragment().text()));
    }
    QCOMPARE(to.markdown(), QStringLiteral("unoblanco **y**"));
}

void TestDocClipboard::nestedTablesAreFast()
{
    constexpr int kLevels = 30;  // sin aplanarlas no terminaría
    const QString html = QStringLiteral("<table><tr><td>").repeated(kLevels) + QStringLiteral("x")
                         + QStringLiteral("</td></tr></table>").repeated(kLevels);
    QMimeData data;
    data.setHtml(html);
    QElapsedTimer timer;
    timer.start();
    Editor to;
    to.insertFromMimeData(&data);
    QVERIFY(timer.elapsed() < 5000);
    QVERIFY(to.toPlainText().contains(QLatin1Char('x')));
}

void TestDocClipboard::oneUndoStep()
{
    for (const char *copied : {"- a\n- b\n\n> c", "```\na\nb\n```", "|a|\n|---|\n|1|"}) {
        Editor to(QStringLiteral("- uno dos tres\n- z"));
        const QString before = to.markdown();
        to.document()->clearUndoRedoStacks();
        to.select(QStringLiteral("dos"));
        to.insertFromMimeData(copy(QString::fromUtf8(copied)).get());
        const QString after = to.markdown();
        QVERIFY(after != before);
        to.undo();
        QCOMPARE(to.markdown(), before);
        to.redo();
        QCOMPARE(to.markdown(), after);
    }
}

void TestDocClipboard::pasteImage(FocusEditor *editor)
{
    QImage image(4, 4, QImage::Format_RGB32);
    image.fill(Qt::red);
    QApplication::clipboard()->setImage(image);
    QTimer::singleShot(0, editor, [] {
        auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->setTextValue(QStringLiteral("foto"));
        dialog->accept();
    });
    editor->paste();
}

void TestDocClipboard::imageInLiteralText_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("image");
    QTest::newRow("código") << "```\nuno%1\ndos\n```" << "![foto](%1)";
    QTest::newRow("HTML") << "<pre>\nuno%1\ndos\n</pre>" << "<img src=\"%1\" alt=\"foto\">";
}

// Ahí una imagen es su Markdown, o su etiqueta, como texto.
void TestDocClipboard::imageInLiteralText()
{
    QFETCH(QString, md);
    QFETCH(QString, image);
    QTemporaryDir dir;
    QFile file(dir.filePath(QStringLiteral("a.md")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(md.arg(QString()).toUtf8());
    file.close();
    MainWindow w;
    w.show();
    w.openPathInTab(file.fileName());
    FocusEditor *editor = w.m_stack->editor();
    QTextCursor c = editor->document()->find(QStringLiteral("uno"));
    c.setPosition(c.selectionEnd());
    editor->setTextCursor(c);
    pasteImage(editor);
    const QStringList images = QDir(dir.path()).entryList({QStringLiteral("*.png")});
    QCOMPARE(images.size(), 1);
    QCOMPARE(mdtable::documentMarkdown(editor->document()).trimmed(),
             md.arg(image.arg(images.constFirst())));
}

void TestDocClipboard::imageInTheSourceView()
{
    QTemporaryDir dir;
    QFile file(dir.filePath(QStringLiteral("a.md")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("uno\n");
    file.close();
    MainWindow w;
    w.show();
    w.openPathInTab(file.fileName());
    w.m_stack->split()->toggleSourceMode(true);
    FocusEditor *source = w.m_stack->split()->sourceEditor();
    source->moveCursor(QTextCursor::End);
    pasteImage(source);
    const QStringList images = QDir(dir.path()).entryList({QStringLiteral("*.png")});
    QCOMPARE(images.size(), 1);
    QVERIFY2(source->toPlainText().contains(QStringLiteral("![foto](%1)").arg(images.constFirst())),
             qPrintable(source->toPlainText()));
}

void TestDocClipboard::quoteBarIsLeftOfTheBullet()
{
    Editor editor(QStringLiteral("> texto\n>\n> - elemento\n>   - otro\n>\n> > dentro"));
    editor.resize(400, 300);
    editor.show();
    const QImage shot = editor.viewport()->grab().toImage();
    const QColor base = editor.viewport()->palette().color(QPalette::Base);
    // La columna de la barra: la primera pintada, de izquierda a derecha, en la altura de cada párrafo.
    const auto barAt = [&](int number) {
        const QTextBlock block = editor.document()->findBlockByNumber(number);
        const int y = editor.cursorRect(QTextCursor(block)).center().y();
        for (int x = 0; x < shot.width(); ++x)
            if (shot.pixelColor(x, y) != base)
                return x;
        return -1;
    };
    QVERIFY(barAt(0) > 0);
    QCOMPARE(barAt(1), barAt(0));
    QCOMPARE(barAt(2), barAt(0));
    QVERIFY(barAt(3) > barAt(0));
}

QTEST_MAIN(TestDocClipboard)
#include "tst_docclipboard.moc"
