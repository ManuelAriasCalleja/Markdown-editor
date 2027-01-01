#include <QtTest>

#include <memory>

#include <QImage>
#include <QMimeData>
#include <QAction>
#include <QPainter>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextDocument>

#include "anchorobject.h"
#include "documentio.h"
#include "editorstack.h"
#include "exporters.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "htmlanchors.h"
#include "mainwindow.h"
#include "markdownrender.h"
#include "outline.h"
#include "splitviewcontroller.h"
#include "tableedit.h"

namespace {

const QChar kMark(QChar::ObjectReplacementCharacter);

class Editor : public FocusEditor
{
public:
    explicit Editor(const QString &md = QString()) { mdrender::setMarkdownWithExtensions(this, md); }
    using FocusEditor::createMimeDataFromSelection;
    using FocusEditor::insertFromMimeData;
    QString markdown() const { return mdtable::documentMarkdown(document()).trimmed(); }
};

}  // namespace

// Anclas de HTML (`<a id="x"></a>`): se ven como una marca, se guardan tal cual y los enlaces
// llevan a ellas. Friend de MainWindow.
class TestHtmlAnchors : public QObject
{
    Q_OBJECT

private slots:
    void imagesDoNotCountInFragments();
    void headingsOfTheSource();
    void backAfterEditingTheSource();
    void backAfterTidyingTheSource();
    void backAfterReplacingInTheSource();
    void backToATable();
    void initTestCase() { QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test")); }
    void cleanup() { QSettings().clear(); }

    void roundTrip_data();
    void roundTrip();
    void otherHtmlStaysText();
    void typingNextToTheMark();
    void copyAndPaste();
    void copyWithFormulas();
    void outlineHasNoMark();
    void exports();
    void slug();
    void targets();
    void sourceTargets();
    void sameTargetsInBothViews_data();
    void sameTargetsInBothViews();
    void isDrawn();
    void linksJump();
    void followAndGoBack();
};

void TestHtmlAnchors::roundTrip_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("marks");
    QTest::newRow("título") << "## <a id=\"codigos\"></a>Códigos y nombres" << 1;
    QTest::newRow("título con énfasis") << "## <a id=\"x\"></a>Uno *dos* tres" << 1;
    QTest::newRow("name") << "<a name='x'></a>texto" << 1;
    QTest::newRow("negrita detrás") << "a <a id=\"a1\"></a>**A1** b" << 1;
    QTest::newRow("dentro de negrita") << "**<a id=\"a1\"></a>A1**" << 1;
    QTest::newRow("enlace detrás") << "<a id=\"a\"></a>[x](#a) y" << 1;
    QTest::newRow("dos iguales") << "<a id=\"a\"></a><a id=\"a\"></a>x" << 2;
    QTest::newRow("dos") << "<a id=\"a\"></a><a id=\"b_c-d\"></a>x" << 2;
    QTest::newRow("sola") << "uno\n\n<a id=\"a\"></a>\n\n## Dos" << 1;
    QTest::newRow("lista") << "- <a id=\"a\"></a>uno\n- dos" << 1;
    QTest::newRow("cita") << "> <a id=\"a\"></a>uno" << 1;
    QTest::newRow("con fórmula") << "<a id=\"a\"></a>$x^2$ y $\\frac{1}{2}$" << 1;
    QTest::newRow("código") << "`<a id=\"a\"></a>`" << 0;
    QTest::newRow("bloque de código") << "```\n<a id=\"a\"></a>\n```" << 0;
    QTest::newRow("escapada") << "\\<a id=\"a\"></a>x" << 0;
    QTest::newRow("con texto") << "<a id=\"a\">x</a>" << 0;
    QTest::newRow("enlace de HTML") << "<a href=\"u\"></a>x" << 0;
    QTest::newRow("tabla") << "| Uno | Dos |\n|---|---|\n| <a id=\"a1\"></a>**A1** | x |" << 1;
}

void TestHtmlAnchors::roundTrip()
{
    QFETCH(QString, md);
    QFETCH(int, marks);
    Editor editor(md);
    QCOMPARE(int(editor.document()->toRawText().count(kMark)), marks - (md.contains("frac") ? -1 : 0));
    const QString saved = editor.markdown();
    if (!md.startsWith(QLatin1Char('|')))  // Qt rellena las celdas
        QCOMPARE(saved, md);
    else
        QVERIFY2(saved.contains(QLatin1String("|<a id=\"a1\"></a>**A1**|")), qPrintable(saved));
    QCOMPARE(Editor(saved).markdown(), saved);
}

// Guardar le ponía una barra a cada etiqueta, y dejaba de ser HTML para los demás.
void TestHtmlAnchors::otherHtmlStaysText()
{
    const QString md = QStringLiteral(
        "a <br> b <kbd>X</kbd> <!-- c --> d\n\n<details>\n\nx\n\n</details>\n\n\\<b> y");
    QCOMPARE(Editor(md).markdown(), md);
    // Ni el código ni las barras del propio texto cambian.
    const QString code = QStringLiteral("a \\\\<b> `\\<i>`\n\n```\n\\<b>\n```");
    QCOMPARE(Editor(code).markdown(), code);
    // Lo que sería un enlace sigue necesitando la barra.
    Editor typed;
    typed.textCursor().insertText(QStringLiteral("<https://a.es> y <yo@a.es>"));
    const QString text = typed.toPlainText();
    QCOMPARE(Editor(typed.markdown()).toPlainText(), text);
}

void TestHtmlAnchors::typingNextToTheMark()
{
    Editor editor(QStringLiteral("## <a id=\"x\"></a>Uno"));
    QTextCursor c(editor.document());
    c.setPosition(1);
    c.insertText(QStringLiteral("Y "));
    c.setPosition(0);
    c.insertText(QStringLiteral("Z "));
    QCOMPARE(editor.markdown(), QStringLiteral("## Z <a id=\"x\"></a>Y Uno"));
    c.setPosition(2);
    c.deleteChar();
    QCOMPARE(editor.markdown(), QStringLiteral("## Z Y Uno"));
}

void TestHtmlAnchors::copyAndPaste()
{
    Editor from(QStringLiteral("uno <a id=\"x\"></a>dos <a id=\"y\"></a>tres"));
    QTextCursor c(from.document());
    c.setPosition(4);
    c.setPosition(8, QTextCursor::KeepAnchor);  // la marca y «dos»
    from.setTextCursor(c);
    const std::unique_ptr<QMimeData> data(from.createMimeDataFromSelection());
    QCOMPARE(data->text(), QStringLiteral("<a id=\"x\"></a>dos"));
    Editor to(QStringLiteral("fin"));
    to.moveCursor(QTextCursor::Start);
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), QStringLiteral("<a id=\"x\"></a>dosfin"));
    QCOMPARE(mdanchor::nameAt(to.document(), 0), QStringLiteral("x"));
}

void TestHtmlAnchors::copyWithFormulas()
{
    const QString md = QStringLiteral("<a id=\"x\"></a>a $x^2$ <a id=\"y\"></a>b $\\frac{1}{2}$ c");
    Editor from(md);
    from.selectAll();
    const std::unique_ptr<QMimeData> data(from.createMimeDataFromSelection());
    QCOMPARE(data->text(), md);
    Editor to;
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), md);
}

void TestHtmlAnchors::outlineHasNoMark()
{
    Editor editor(QStringLiteral("# <a id=\"x\"></a>Uno\n\ntexto\n\n# Dos"));
    const auto headings = mdoutline::headingsOf(editor.document());
    QCOMPARE(headings.size(), 2);
    QCOMPARE(headings.at(0).text, QStringLiteral("Uno"));
    QCOMPARE(mdoutline::headingLines(editor.document()), (QList<int>{0, 4}));
}

void TestHtmlAnchors::exports()
{
    Editor editor(QStringLiteral("[ir](#x) y [ir](#y)\n\n## <a id=\"x\"></a>Uno\n\n<a id=\"y\"></a>\n\n"
                                 "## Dos\n\nfin <a id=\"z\"></a>"));
    const std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(editor.document()));
    QCOMPARE(flat->toPlainText(), QStringLiteral("ir y ir\nUno\nDos\nfin "));
    QCOMPARE(flat->findBlockByNumber(2).blockFormat().headingLevel(), 2);
    const QString html = flat->toHtml();
    QVERIFY(html.contains(QLatin1String("<a name=\"x\"></a>")));
    QVERIFY(html.contains(QLatin1String("<a name=\"y\"></a>")));
    QVERIFY(html.contains(QLatin1String("href=\"#x\"")));

    mdexport::LatexIssues issues;
    const QString tex = mdexport::toLatex(editor.document(), mdexport::languageForCode("es"),
                                          QString(), QString(), &issues);
    QVERIFY(!tex.contains(kMark));
    QCOMPARE(issues.droppedSymbols, 0);
}

void TestHtmlAnchors::slug()
{
    QCOMPARE(mdanchor::headingSlug(QStringLiteral("¿Qué es esto?")), QStringLiteral("qué-es-esto"));
    QCOMPARE(mdanchor::headingSlug(QStringLiteral("A & b_c")), QStringLiteral("a--b_c"));
}

void TestHtmlAnchors::targets()
{
    Editor editor(QStringLiteral("# Notas\n\n# Notas\n\n# Qué es\n\nx <a id=\"notas\"></a>y\n\n"
                                 "# <a id=\"k\"></a>Fin"));
    const auto block = [&editor](const char *fragment) {
        const int p = mdanchor::findTarget(editor.document(), QString::fromUtf8(fragment));
        return p < 0 ? -1 : editor.document()->findBlock(p).blockNumber();
    };
    QCOMPARE(block("notas"), 3);  // el ancla manda
    QCOMPARE(block("notas-1"), 1);
    QCOMPARE(block("qué-es"), 2);
    QCOMPARE(block("que-es"), 2);
    QCOMPARE(block("k"), 4);
    QCOMPARE(block("fin"), 4);
    QCOMPARE(block("nada"), -1);
    QCOMPARE(block(""), -1);
}

void TestHtmlAnchors::sourceTargets()
{
    const QString md = QStringLiteral(
        "```\n<a id=\"x\"></a>\n# Dos\n```\n\n## <a id=\"x\"></a>Uno `dos`\n\n# Dos #\n");
    QCOMPARE(mdanchor::findTargetInSource(md, QStringLiteral("x")),
             int(md.lastIndexOf(QLatin1String("<a id"))));
    QCOMPARE(mdanchor::findTargetInSource(md, QStringLiteral("uno-dos")),
             int(md.indexOf(QLatin1String("## <a"))));
    QCOMPARE(mdanchor::findTargetInSource(md, QStringLiteral("dos")),
             int(md.lastIndexOf(QLatin1String("# Dos"))));
}

void TestHtmlAnchors::sameTargetsInBothViews_data()
{
    QTest::addColumn<QString>("md");  // la línea a la que lleva, con ^ delante
    QTest::addColumn<QString>("fragment");
    QTest::newRow("título con un dibujo") << "fin\n\n^## 🚀 Inicio rápido"
        << "-inicio-rápido";
    QTest::newRow("dibujo al final") << "a\n\n^## Uso 📦"
        << "uso-";
    QTest::newRow("letra fuera del plano básico") << "a\n\n^## 𠮷 x"
        << "𠮷-x";
    QTest::newRow("título subrayado") << "a\n\n^Título uno\n==========\n\nb"
        << "título-uno";
    QTest::newRow("subrayado en dos líneas") << "a\n\n^Uno\ndos\n---"
        << "uno-dos";
    QTest::newRow("el segundo igual") << "T\n=\n\na\n\n^## T"
        << "t-1";
    QTest::newRow("enlace en el título") << "a\n\n^## [Foo](http://a.b) bar"
        << "foo-bar";
    QTest::newRow("enlace por referencia en el título") << "a\n\n^## [Foo][r] bar\n\n[r]: u"
        << "foo-bar";
    QTest::newRow("cursiva en el título") << "a\n\n^## _Uno_"
        << "uno";
    QTest::newRow("negrita en el título") << "a\n\n^## __Uno__"
        << "uno";
    QTest::newRow("imagen en el título") << "a\n\n^## ![x](i.png) Uno"
        << "uno";
    QTest::newRow("entidad en el título") << "a\n\n^## A &amp; B"
        << "a--b";
    QTest::newRow("etiqueta en un código del título") << "a\n\n^## Uno `<b>`"
        << "uno-b";
    QTest::newRow("título que es un código") << "a\n\n^## `foo()`"
        << "foo";
    QTest::newRow("título que empieza por código") << "a\n\n^## `foo` y bar"
        << "foo-y-bar";
    QTest::newRow("subrayado que empieza por código") << "a\n\n^`foo` x\n==="
        << "foo-x";
    QTest::newRow("código en un título de una lista") << "a\n\n^- ## `foo`"
        << "foo";
    QTest::newRow("título en una lista") << "a\n\n^- # En lista"
        << "en-lista";
    QTest::newRow("título en una cita") << "a\n\n^> ## En cita"
        << "en-cita";
    QTest::newRow("raya que no subraya") << "a\n\n---\n\n^## a"
        << "a";
    QTest::newRow("h2 con id") << "a\n\n^<h2 id=\"t\">Fin</h2>"
        << "t";
    QTest::newRow("h2 sin id") << "a\n\n^<h2>Fin <b>ya</b> &amp; x</h2>"
        << "fin-ya--x";
    QTest::newRow("div con id") << "a\n\n^<div id=\"t\"></div>"
        << "t";
    QTest::newRow("ancla cerrada en sí") << "a\n\n^<a name=\"t\"/>"
        << "t";
    QTest::newRow("ancla con más atributos") << "a\n\n^<a id=\"t\" class=\"k\"></a>"
        << "t";
    QTest::newRow("id sin comillas") << "a\n\n^<a id=t></a>"
        << "t";
    QTest::newRow("ancla con texto") << "a\n\n^<a id=\"t\">Fin</a>"
        << "t";
    QTest::newRow("span con id") << "a\n\n^b <span class=\"x\" id='t'></span>"
        << "t";
    QTest::newRow("id en un código") << "`<p id=\"t\">` ```x```\n\n    <p id=\"t\">"
        << "t";
    QTest::newRow("data-id no es un id") << "a <b data-id=\"t\">x</b>"
        << "t";
}

void TestHtmlAnchors::sameTargetsInBothViews()
{
    QFETCH(QString, md);
    QFETCH(QString, fragment);
    const auto at = md.indexOf(QLatin1Char('^'));
    md.remove(QLatin1Char('^'));
    const int source = mdanchor::findTargetInSource(md, fragment);
    QTextEdit editor;
    mdrender::setMarkdownWithExtensions(&editor, md);
    const int target = mdanchor::findTarget(editor.document(), fragment);
    if (at < 0) {
        QCOMPARE(source, -1);
        QCOMPARE(target, -1);
        return;
    }
    const auto line = [&md](qsizetype position) { return md.left(position).count(QLatin1Char('\n')); };
    QCOMPARE(source < 0 ? -1 : line(source), line(at));
    QVERIFY(target >= 0);
    // No hay nada más en el documento que empiece así.
    QTextCursor c(editor.document());
    c.setPosition(target);
    QVERIFY2(c.blockNumber() > 0, qPrintable(c.block().text()));
}

void TestHtmlAnchors::isDrawn()
{
    QTextDocument doc;
    AnchorObject object;
    const QSizeF size = object.intrinsicSize(&doc, 0, QTextFormat());
    QVERIFY(size.width() > 4 && size.height() > 4);
    QImage image(40, 40, QImage::Format_RGB32);
    image.fill(Qt::white);
    const QImage blank = image;
    QPainter painter(&image);
    object.drawObject(&painter, QRectF(0, 0, 40, 36), &doc, 0, QTextFormat());
    painter.end();
    QVERIFY(image != blank);
}

void TestHtmlAnchors::linksJump()
{
    QTemporaryDir dir;
    const auto write = [&dir](const char *name, const QByteArray &text) {
        QFile f(dir.filePath(QString::fromLatin1(name)));
        return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
    };
    const QByteArray filler = QByteArray("texto\n\n").repeated(200);
    QVERIFY(write("uno.md", "[a](#x) [b](dos.md#y)\n\n" + filler + "## <a id=\"x\"></a>Equis\n\n" + filler));
    QVERIFY(write("dos.md", filler + "## Y\n\n" + filler));
    MainWindow w;
    w.resize(800, 600);
    w.show();
    w.openPathInTab(dir.filePath(QStringLiteral("uno.md")));
    QTextEdit *ed = w.m_stack->editor();
    w.openLink(QStringLiteral("#x"));
    QVERIFY(ed->textCursor().block().text().contains(QLatin1String("Equis")));
    QVERIFY2(qAbs(ed->cursorRect().top()) < 40, "el destino queda arriba");
    const int before = ed->textCursor().position();
    w.openLink(QStringLiteral("#nada"));
    QCOMPARE(ed->textCursor().position(), before);

    // El ratón encima dice cómo se llama; al lado, no.
    const QRect mark = ed->cursorRect();
    QCOMPARE(w.anchorNameAt(mark.center() + QPoint(4, 0)), QStringLiteral("x"));
    QCOMPARE(w.anchorNameAt(mark.center() + QPoint(400, 0)), QString());

    w.openLink(QStringLiteral("dos.md#y"));
    QCOMPARE(w.m_stack->documentIo()->currentFile(), dir.filePath(QStringLiteral("dos.md")));
    QCOMPARE(w.m_stack->editor()->textCursor().block().text(), QStringLiteral("Y"));
    // Y de vuelta, con la otra pestaña en la vista de código.
    w.openLink(QStringLiteral("uno.md"));
    w.m_stack->split()->toggleSourceMode(true);
    w.openLink(QStringLiteral("#x"));
    QVERIFY(w.m_stack->split()->sourceEditor()->textCursor().block().text().startsWith(
        QLatin1String("## <a id")));
}

void TestHtmlAnchors::followAndGoBack()
{
    QTemporaryDir dir;
    const auto write = [&dir](const char *name, const QByteArray &text) {
        QFile f(dir.filePath(QString::fromLatin1(name)));
        return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
    };
    const QByteArray filler = QByteArray("texto\n\n").repeated(100);
    QVERIFY(write("uno.md", "nada\n\n[ir `x`](#x)\n\n[otro](dos.md#y)\n\n" + filler + "# X\n"));
    QVERIFY(write("dos.md", filler + "# Y\n"));
    MainWindow w;
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    const QString one = dir.filePath(QStringLiteral("uno.md"));
    const QString two = dir.filePath(QStringLiteral("dos.md"));
    w.openPathInTab(one);
    QTextEdit *ed = w.m_stack->editor();
    ed->setFocus();
    const auto put = [](QTextEdit *e, const QString &text) {
        QTextCursor c = e->document()->find(text);
        c.setPosition(c.selectionStart() + 1);
        e->setTextCursor(c);
        return c.position();
    };
    const auto current = [&w] { return w.m_stack->documentIo()->currentFile(); };
    QVERIFY(!w.m_backAction->isEnabled());

    // Sin enlace en el cursor no pasa nada, y no se escribe un salto de línea.
    const QString text = ed->toPlainText();
    QTest::keyClick(ed, Qt::Key_Return, Qt::ControlModifier);
    QCOMPARE(ed->toPlainText(), text);
    QVERIFY(!w.m_backAction->isEnabled());

    const int from = put(ed, QStringLiteral("ir x"));
    QTest::keyClick(ed, Qt::Key_Return, Qt::ControlModifier);
    QCOMPARE(ed->textCursor().block().text(), QStringLiteral("X"));
    // Lo que se escriba antes mueve el sitio al que se vuelve.
    QTextCursor(ed->document()).insertText(QStringLiteral("abc"));
    QTest::keyClick(ed, Qt::Key_Left, Qt::AltModifier);
    QCOMPARE(ed->textCursor().position(), from + 3);
    QVERIFY(!w.m_backAction->isEnabled());
    ed->undo();

    // A otro documento, y de vuelta.
    const int there = put(ed, QStringLiteral("otro"));
    w.followLink();
    QCOMPARE(current(), two);
    QCOMPARE(w.m_stack->editor()->textCursor().block().text(), QStringLiteral("Y"));
    w.goBack();
    QCOMPARE(current(), one);
    QCOMPARE(ed->textCursor().position(), there);

    // Con la pestaña de origen cerrada, se vuelve a abrir.
    w.m_stack->file()->save();
    w.followLink();
    w.closeTabForPath(one);
    w.goBack();
    QCOMPARE(current(), one);
    QCOMPARE(w.m_stack->editor()->textCursor().position(), there);

    // En la vista de código.
    w.m_stack->split()->toggleSourceMode(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    const int link = put(source, QStringLiteral("ir `x`"));
    w.followLink();
    QCOMPARE(source->textCursor().block().text(), QStringLiteral("# X"));
    w.goBack();
    QCOMPARE(source->textCursor().position(), link);
}

void TestHtmlAnchors::headingsOfTheSource()
{
    const QList<OutlineHeading> found = mdanchor::headingsInSource(QStringLiteral(
        "# **Uno** `a` $x$\n\n```\n# no\n```\n\nDos\n---\n\n> ### Tres\n\n- - -\nTit\n==="));
    QStringList lines;
    for (const OutlineHeading &h : found)
        lines << QStringLiteral("%1 %2 %3").arg(h.level).arg(h.blockNumber).arg(h.text);
    QCOMPARE(lines, (QStringList{QStringLiteral("1 0 Uno a x"), QStringLiteral("2 6 Dos"),
                                 QStringLiteral("3 9 Tres"), QStringLiteral("1 12 Tit")}));

    // Ni el HTML ni las fórmulas tienen encabezados, como en la vista visual.
    for (const char *md : {"<!--\n# no\n-->\n\n# si", "<div>\n# no\n</div>\n\n# si", "$$\n# no\n$$\n\n# si",
                           "par\n<div>\n---\n\n# si", "$$\na\n---\nb\n$$\n\n# si", "> <div>\n> # no\n\n# si",
                           "par\n$$\n# no\n$$\n\n# si"}) {
        const QList<OutlineHeading> only = mdanchor::headingsInSource(QString::fromUtf8(md));
        QCOMPARE(only.size(), 1);
        QCOMPARE(only.first().text, QStringLiteral("si"));
    }
}

// El texto se reescribe entero al volcar el código, y el cursor guardado se iba al final.
void TestHtmlAnchors::backAfterEditingTheSource()
{
    for (const bool split : {false, true}) {
        MainWindow w;
        w.show();
        w.m_stack->setBodyMarkdown(QStringLiteral("uno\n\npar dos\n\n# Fin\n\nzz"));
        QTextEdit *ed = w.m_stack->editor();
        ed->setTextCursor(ed->document()->find(QStringLiteral("dos")));
        const int from = ed->textCursor().position();
        w.openLink(QStringLiteral("#fin"));
        QCOMPARE(ed->textCursor().block().text(), QStringLiteral("Fin"));
        SplitViewController *view = w.m_stack->split();
        split ? view->toggleSplitView(true) : view->toggleSourceMode(true);
        view->sourceEditor()->moveCursor(QTextCursor::End);
        view->sourceEditor()->insertPlainText(QStringLiteral(" más"));
        // Y delante: el sitio se corre con lo que se añade.
        view->sourceEditor()->moveCursor(QTextCursor::Start);
        view->sourceEditor()->insertPlainText(QStringLiteral("antes\n\n"));
        split ? view->toggleSplitView(false) : view->toggleSourceMode(false);
        const MainWindow::Place place = w.m_places.constLast();
        w.goBack();
        QCOMPARE(ed->textCursor().position(), from + 6);
        if (!split)
            continue;
        // Deshacerlo también rehace el documento entero.
        w.openLink(QStringLiteral("#fin"));
        QCOMPARE(w.m_places.constLast().revision, place.revision + 1);
        ed->undo();
        QVERIFY(!ed->toPlainText().contains(QStringLiteral("antes")));
        w.goBack();
        QCOMPARE(ed->textCursor().position(), from);
    }
}

// Al limpiar el código se reescribe solo un trozo, y el cursor guardado se quedaba en su borde.
void TestHtmlAnchors::backAfterTidyingTheSource()
{
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(QStringLiteral(
        "# Cero\n\npar uno\n\n|a|b|\n|-|-|\n|c|d|\n\ncua dos\n\n[ir](#destino)\n\ntres\n\n# Destino\n\nfinal"));
    w.m_stack->split()->toggleSourceMode(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    QTextCursor c = source->document()->find(QStringLiteral("cua"));
    source->setTextCursor(c);
    w.openLink(QStringLiteral("#destino"));
    QCOMPARE(source->textCursor().block().text(), QStringLiteral("# Destino"));
    const QString before = source->toPlainText();
    w.m_stack->cleanMarkdown();
    QVERIFY(source->toPlainText() != before);
    w.goBack();
    QCOMPARE(source->textCursor().block().text(), QStringLiteral("cua dos"));
    QCOMPARE(source->textCursor().positionInBlock(), 3);

    // Editar la línea a la que se va a volver no lo mueve de su sitio.
    w.openLink(QStringLiteral("#destino"));
    QTextCursor edit = source->document()->find(QStringLiteral("cua dos"));
    edit.setPosition(edit.selectionStart());
    edit.insertText(QStringLiteral("la "));
    w.goBack();
    QCOMPARE(source->textCursor().positionInBlock(), 6);
}

// Un reemplazo en todo el documento cambia también la línea a la que se vuelve.
void TestHtmlAnchors::backAfterReplacingInTheSource()
{
    const QStringList verbs = {QStringLiteral("come"), QStringLiteral("duerme"), QStringLiteral("juega"),
                               QStringLiteral("oye")};
    for (const QString &verb : verbs) {
        MainWindow w;
        w.show();
        QString md;
        for (const QString &v : verbs)
            md += QStringLiteral("El perro %1 y luego come pan.\n\n").arg(v);
        w.m_stack->setBodyMarkdown(md + QStringLiteral("[ir](#fin)\n\n# Fin"));
        w.m_stack->split()->toggleSourceMode(true);
        QTextEdit *source = w.m_stack->split()->sourceEditor();
        QTextCursor c = source->document()->find(QStringLiteral("perro ") + verb);
        c.setPosition(c.selectionEnd());
        source->setTextCursor(c);
        const int column = c.positionInBlock();
        w.openLink(QStringLiteral("#fin"));
        QTextCursor edit(source->document());
        edit.beginEditBlock();
        for (QTextCursor found = source->document()->find(QStringLiteral("pan")); !found.isNull();
             found = source->document()->find(QStringLiteral("pan"), found))
            found.insertText(QStringLiteral("bizcocho"));
        edit.endEditBlock();
        w.goBack();
        QCOMPARE(source->textCursor().block().text(),
                 QStringLiteral("El perro %1 y luego come bizcocho.").arg(verb));
        QCOMPARE(source->textCursor().positionInBlock(), column);
    }
}

void TestHtmlAnchors::backToATable()
{
    for (const bool split : {false, true}) {
        MainWindow w;
        w.show();
        w.m_stack->setBodyMarkdown(QStringLiteral(
            "uno\n\n|a|b|\n|-|-|\n|c|[ir](#fin)|\n|d|[vamos](#fin)|\n\npar\n\n# Fin\n\nzz"));
        QTextEdit *ed = w.m_stack->editor();
        ed->setTextCursor(ed->document()->find(QStringLiteral("vam")));
        const int from = ed->textCursor().position();
        w.openLink(QStringLiteral("#fin"));
        QCOMPARE(ed->textCursor().block().text(), QStringLiteral("Fin"));
        SplitViewController *view = w.m_stack->split();
        split ? view->toggleSplitView(true) : view->toggleSourceMode(true);
        view->sourceEditor()->moveCursor(QTextCursor::End);
        view->sourceEditor()->insertPlainText(QStringLiteral(" nueva"));
        // En el párrafo que va justo encima de la tabla.
        view->sourceEditor()->moveCursor(QTextCursor::Start);
        view->sourceEditor()->insertPlainText(QStringLiteral("más "));
        split ? view->toggleSplitView(false) : view->toggleSourceMode(false);
        w.goBack();
        QCOMPARE(ed->textCursor().block().text(), QStringLiteral("vamos"));
        QCOMPARE(ed->textCursor().position(), from + 4);
    }
}

void TestHtmlAnchors::imagesDoNotCountInFragments()
{
    Editor editor(QStringLiteral("texto\n\n# ![logo](x.png) Mi proyecto"));
    QCOMPARE(mdoutline::headingsOf(editor.document()).constFirst().text,
             QStringLiteral("logo Mi proyecto"));
    QCOMPARE(mdanchor::findTarget(editor.document(), QStringLiteral("mi-proyecto")),
             editor.document()->lastBlock().position());
}

QTEST_MAIN(TestHtmlAnchors)
#include "tst_htmlanchors.moc"
