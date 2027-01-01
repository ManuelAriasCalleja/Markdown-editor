#include <QtTest>
#include <QTextEdit>
#include <QKeyEvent>
#include <QImage>
#include <QApplication>

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "markdownrender.h"
#include "diagramcontroller.h"
#include "diagram.h"
#include "diagramdoc.h"
#include "exporters.h"
#include "tableedit.h"

// Pruebas de la clasificación pura de lenguajes de diagrama.
class TestDiagram : public QObject
{
    Q_OBJECT

private slots:
    void recognizesMermaid();
    void recognizesPlantUml();
    void ignoresOtherLanguages();
    void previewBlocksAreStrippedFromSerialization();
    void whatFollowsAPreviewIsSaved_data();
    void whatFollowsAPreviewIsSaved();
    void textNextToAPreviewIsSaved();
    void keysNextToAPreview();
    void cursorStaysInTheCode();
    void opensOtherFiles_data();
    void opensOtherFiles();
    void usesPreprocessor();
    void failureReason();
    void twoQuotesAreTwoDiagrams();
    void failureOfACorrectedDiagram();
    void oldImagesAreReleased();
    void undoWithPreviewsOff();
    void nothingArrivesWithPreviewsOff();
    void alteredNoticeIsNotSaved_data();
    void alteredNoticeIsNotSaved();
    void joinedParagraphKeepsItsFormat();
    void imageWrittenAsTextIsNotSaved();
    void selectionsWithAPreview();
    void backspaceAfterAPreview();
    void insertionsLeaveThePreview();
    void textStaysInTheListOrQuote_data();
    void textStaysInTheListOrQuote();
    void undoLeavesTheCursorInTheCode();
    void linesPutInTheNoticeAreSaved_data();
    void linesPutInTheNoticeAreSaved();
    void selectingAWholeDiagramRemovesIt();
    void undoingARewriteRestoresThePreview();
};

void TestDiagram::recognizesMermaid()
{
    QCOMPARE(mddiagram::kindForLanguage(QStringLiteral("mermaid")), mddiagram::Kind::Mermaid);
    QCOMPARE(mddiagram::kindForLanguage(QStringLiteral("  Mermaid ")), mddiagram::Kind::Mermaid);
    QVERIFY(mddiagram::isDiagramLanguage(QStringLiteral("MERMAID")));
}

void TestDiagram::recognizesPlantUml()
{
    QCOMPARE(mddiagram::kindForLanguage(QStringLiteral("plantuml")), mddiagram::Kind::PlantUml);
    QCOMPARE(mddiagram::kindForLanguage(QStringLiteral("puml")), mddiagram::Kind::PlantUml);
    QCOMPARE(mddiagram::kindForLanguage(QStringLiteral("uml")), mddiagram::Kind::PlantUml);
}

void TestDiagram::ignoresOtherLanguages()
{
    QCOMPARE(mddiagram::kindForLanguage(QStringLiteral("cpp")), mddiagram::Kind::None);
    QCOMPARE(mddiagram::kindForLanguage(QStringLiteral("python")), mddiagram::Kind::None);
    QCOMPARE(mddiagram::kindForLanguage(QString()), mddiagram::Kind::None);
    QVERIFY(!mddiagram::isDiagramLanguage(QStringLiteral("json")));
}

// Un bloque de previsualización (marcado) es presentación: no debe aparecer en
// la serialización canónica (documentMarkdown), que es por donde pasan guardado,
// vista de fuente e isModified.
void TestDiagram::previewBlocksAreStrippedFromSerialization()
{
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("Antes\nDespués"));

    // Inserta un bloque de preview entre las dos líneas.
    QTextCursor c(&doc);
    c.movePosition(QTextCursor::Start);
    c.movePosition(QTextCursor::EndOfBlock);
    c.insertBlock();
    QTextBlockFormat bf;
    bf.setProperty(mddiagram::PreviewBlockProperty, true);
    bf.setProperty(mddiagram::PreviewTextProperty, QStringLiteral("[imagen de diagrama]"));
    c.setBlockFormat(bf);
    c.insertText(QStringLiteral("[imagen de diagrama]"));

    // El texto del preview está en el documento...
    QVERIFY(doc.toPlainText().contains(QStringLiteral("[imagen de diagrama]")));
    // ...pero NO en la serialización canónica.
    const QString md = mdtable::documentMarkdown(&doc);
    QVERIFY(!md.contains(QStringLiteral("[imagen de diagrama]")));
    QVERIFY(md.contains(QStringLiteral("Antes")));
    QVERIFY(md.contains(QStringLiteral("Después")));
}

namespace {
const QString kSource = QStringLiteral("graph TD\nA-->B");
const QString kDiagram = QStringLiteral("```mermaid\ngraph TD\nA-->B\n```");

QTextBlock previewIn(const QTextEdit &editor)
{
    QTextBlock b = editor.document()->begin();
    while (b.isValid() && !mddiagram::isPreview(b))
        b = b.next();
    return b;
}

void press(QTextEdit &editor, DiagramController &diagrams, int key, const QString &text = QString())
{
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
    if (!diagrams.handleKeyPress(&event))
        QApplication::sendEvent(&editor, &event);
}
}  // namespace

// Al quitar la preview para guardar se quitaba también la tabla de detrás.
void TestDiagram::whatFollowsAPreviewIsSaved_data()
{
    QTest::addColumn<QString>("next");
    QTest::newRow("tabla") << "|a|b|\n|---|---|\n|1|2|";
    QTest::newRow("párrafo") << "fin";
    QTest::newRow("lista") << "- a\n- b";
    QTest::newRow("cita") << "> a";
    QTest::newRow("código") << "```c\nx\n```";
    QTest::newRow("título") << "# a";
    QTest::newRow("otro diagrama") << kDiagram;
    QTest::newRow("nada") << "";
}

void TestDiagram::whatFollowsAPreviewIsSaved()
{
    QFETCH(QString, next);
    for (const bool placeholder : {false, true}) {
        QTextEdit editor;
        DiagramController diagrams(&editor);
        mdrender::setMarkdownWithExtensions(&editor, QStringLiteral("a\n\n") + kDiagram + QStringLiteral("\n\n") + next);
        const QString before = mdtable::documentMarkdown(editor.document());
        diagrams.setPreviews(kSource, placeholder, QImage(4, 4, QImage::Format_RGB32), QStringLiteral("falta"));
        QVERIFY(previewIn(editor).isValid());
        QCOMPARE(mdtable::documentMarkdown(editor.document()), before);
        diagrams.removeOrphanPreviews({});
        QVERIFY(!previewIn(editor).isValid());
        QCOMPARE(mdtable::documentMarkdown(editor.document()), before);
    }
}

// Pegado, por ejemplo: no pasa por las teclas.
void TestDiagram::textNextToAPreviewIsSaved()
{
    for (const bool placeholder : {false, true}) {
        QTextEdit editor;
        DiagramController diagrams(&editor);
        mdrender::setMarkdownWithExtensions(&editor, kDiagram + QStringLiteral("\n\nfin\n"));
        diagrams.setPreviews(kSource, placeholder, QImage(4, 4, QImage::Format_RGB32), QStringLiteral("falta"));
        QTextCursor c(previewIn(editor));
        c.movePosition(QTextCursor::EndOfBlock);
        c.insertText(QStringLiteral("nota"));
        const QString expected = kDiagram + QStringLiteral("\nnota\n\nfin");
        QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(), expected);
        // Cambia el diagrama: la preview se va, y la nota no.
        diagrams.removeOrphanPreviews({});
        QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(), expected);
        QVERIFY(editor.toPlainText().contains(QStringLiteral("\nnota\nfin")));
    }
}

void TestDiagram::keysNextToAPreview()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    mdrender::setMarkdownWithExtensions(&editor, kDiagram + QStringLiteral("\n\nfin\n"));
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    const QString before = editor.toPlainText();
    // Borrar no une su bloque con los de al lado.
    editor.setTextCursor(QTextCursor(previewIn(editor).next()));
    press(editor, diagrams, Qt::Key_Backspace);
    QTextCursor c(previewIn(editor).previous());
    c.movePosition(QTextCursor::EndOfBlock);
    editor.setTextCursor(c);
    press(editor, diagrams, Qt::Key_Delete);
    QCOMPARE(editor.toPlainText(), before);
    // Lo que se escribe en ella va detrás.
    editor.setTextCursor(QTextCursor(previewIn(editor)));
    press(editor, diagrams, Qt::Key_N, QStringLiteral("n"));
    press(editor, diagrams, Qt::Key_O, QStringLiteral("o"));
    press(editor, diagrams, Qt::Key_Return, QStringLiteral("\r"));
    press(editor, diagrams, Qt::Key_X, QStringLiteral("x"));
    QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(),
             kDiagram + QStringLiteral("\nno\n\nx\n\nfin"));
}

// Al llegar el dibujo, el cursor pasaba del código a la imagen.
void TestDiagram::cursorStaysInTheCode()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    mdrender::setMarkdownWithExtensions(&editor, kDiagram + QStringLiteral("\n\nfin\n"));
    QTextCursor c = editor.document()->find(QStringLiteral("A-->B"));
    c.clearSelection();
    editor.setTextCursor(c);
    diagrams.setPreviews(kSource, true, QImage(), QStringLiteral("falta"));
    QCOMPARE(editor.textCursor().block().text(), QStringLiteral("A-->B"));
    QVERIFY(!editor.textCursor().hasSelection());
    // Y al cambiar el marcador por la imagen.
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    QCOMPARE(editor.textCursor().block().text(), QStringLiteral("A-->B"));
    editor.insertPlainText(QStringLiteral("-->C"));
    QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(),
             QString(kDiagram).replace(QStringLiteral("A-->B"), QStringLiteral("A-->B-->C")) + QStringLiteral("\nfin"));
    // Con un tramo seleccionado, sigue seleccionado.
    editor.selectAll();
    const int end = editor.textCursor().selectionEnd();
    diagrams.removeOrphanPreviews({});
    QVERIFY(editor.textCursor().hasSelection() && editor.textCursor().selectionEnd() < end);
}

void TestDiagram::opensOtherFiles_data()
{
    QTest::addColumn<bool>("mermaid");
    QTest::addColumn<QString>("source");
    QTest::addColumn<bool>("opens");
    const auto row = [](bool mermaid, const char *source, bool opens) {
        QTest::newRow(source) << mermaid << QString::fromUtf8(source) << opens;
    };
    row(false, "A -> B : incluye !importante", false);
    row(false, "!include <C4/C4_Context>", false);
    row(false, "!include  <C4/C4_Context>", false);
    row(false, "sprite $x [16x16/16] {\nFF\n}", false);
    row(false, "!theme sketchy", false);
    row(false, "!include http://a.b/x", true);
    row(false, "  !INCLUDE /etc/passwd", true);
    row(false, "!include_many x.txt", true);
    row(false, "!includeurl http://a.b/x", true);
    row(false, "!inc\\\nlude x.txt", true);
    row(false, "!import x.jar", true);
    row(false, "!theme x from http://a.b", true);
    row(false, "A -> B : <img:/x.png>", true);
    row(false, "!$x = %load_json(\"/x\")", true);
    row(false, "sprite foo /x.svg", true);
    row(false, "A -> B : <img src=/x.png>", true);
    row(false, "/' x '/ !include x.txt", true);
    row(false, "A -> B : <latex>\\includegraphics{/x.png}</latex>", true);
    QTest::newRow("tras una línea que agota la búsqueda")
        << false << "sprite " + QString(60000, 'a') + " b\n!include x.txt" << true;
    row(false, "A -> B : ¡Atención! Import terminado", false);
    row(false, "' ojo! include esto\nA -> B", false);
    row(false, "title Uso de <Img>", false);
    row(false, "sprite $bProcess jar:archimate/business-process", false);
    row(false, "sprite -> B : a/b", false);
    row(true, "graph TD\nA[src = 5] --> B", false);
    row(true, "graph TD\nA[\"List<Image>\"] --> B[src = 5]", false);
    row(true, "classDiagram\nclass Foto {\n <<Image>>\n}", false);
    row(true, "sequenceDiagram\nA->>B: si x < 3 y src = 5", false);
    row(true, "graph TD\nA[\"<a href='/x'>y</a><br/>img: foto #35; &amp; C:\\\\x\"]", false);
    row(true, "graph TD\nA[\"<b style='background:url(&quot;https://a.b/x&quot;)'>\"]", false);
    row(true, "graph TD\nA@{ icon: \"fa:user\", label: \"x\" }\nstyle A fill:#fff;", false);
    row(true, "graph TD\nA[\"<img src='http://a.b/a.png' srcset='http://a.b/a.png 0.5x, /x.png 1x'>\"]",
        true);
    row(true, "graph TD\nA[\"<b style='background-image:image-set(&quot;/x.png&quot; 1x)'>\"]", true);
    row(true, "graph TD\nA[\"<b style='background:&#117;rl(/x.png)'>\"]", true);
    row(true, "graph TD\nA[\"<b style='background:u\\72 l(/x.png)'>\"]", true);
    row(true, "%%{init: {\"themeCSS\": \"*{background:\\u0075rl(/x.png)}\"}}%%\ngraph TD\nA", true);
    row(true, "graph TD\nA[\"<img alt='>' src='/x.png'>\"]", true);
    row(true, "graph TD\nA[\"<b title='\"] --> B[\"<img src='/x.png'>\"]", true);
    row(true, "graph TD\nA[\"<im%%{init: {}}%%g sr%%{init: {}}%%c='/x.png'>\"]", true);
    row(true, "graph TD\nA[\"<svg><image href='/x.png'/></svg>\"]", true);
    row(true, "graph TD\nA[\"<table background='/x.png'>\"]", true);
    row(true, "graph TD\nA@{ \"img\": \"/x.png\" }", true);
    row(true, "sequenceDiagram\nproperties A: {\"icon\": \"/x.png\"}", true);
    row(true, "graph TD\nA[\"<img src='https://a.b/x.png'>\"]", false);  // se dibuja sin ella
    row(true, "graph TD\nA[\"<img src='data:image/png;base64,AA'>\"]", false);
    row(true, "graph TD\nA[\"<b>src</b>\"]\nstyle A fill:url(#x)", false);
    row(true, "graph TD\nA[\"<img src='/home/x.png'>\"]", true);
    row(true, "graph TD\nA[\"<img width=1 SRC = file:///x.png>\"]", true);
    row(true, "graph TD\nA@{ img: \"/x.png\", w: 1 }", true);
    row(true, "graph TD\nA[\"<b style='background:url( /x.png)'>\"]", true);
}

void TestDiagram::opensOtherFiles()
{
    QFETCH(bool, mermaid);
    QFETCH(QString, source);
    QTEST(mddiagram::opensOtherFiles(mermaid ? mddiagram::Kind::Mermaid
                                             : mddiagram::Kind::PlantUml, source), "opens");
}

void TestDiagram::usesPreprocessor()
{
    for (const char *source : {"!define X y\nA -> B", "  !$x = 1", "/' a '/ !define X", "A -> B : %date()"})
        QVERIFY2(mddiagram::usesPreprocessor(QString::fromUtf8(source)), source);
    for (const char *source : {"A -> B : ¡Atención! Import", "!pragma layout smetana\nA -> B", "A -> B : 5% (x)"})
        QVERIFY2(!mddiagram::usesPreprocessor(QString::fromUtf8(source)), source);
}

void TestDiagram::failureReason()
{
    using mddiagram::Kind;
    const mddiagram::Failure failure = mddiagram::failureIn(
        Kind::PlantUml, "Picked up JAVA_TOOL_OPTIONS: -Dx=1\nERROR\n2\nSyntax Error?\nSome text\n");
    QCOMPARE(failure.reason, QStringLiteral("Syntax Error?"));
    QCOMPARE(failure.line, 2);
    QCOMPARE(mddiagram::failureIn(Kind::PlantUml, "\njava: no\n").reason, QStringLiteral("java: no"));
    QCOMPARE(mddiagram::failureIn(Kind::Mermaid, "\nParse error\n  at x\n").reason,
             QStringLiteral("Parse error"));
    QVERIFY(mddiagram::failureIn(Kind::Mermaid, QString()).reason.isEmpty());
}

// Se tomaban por un solo diagrama, con las dos fuentes pegadas.
void TestDiagram::twoQuotesAreTwoDiagrams()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    const QString text = QStringLiteral("> ```mermaid\n> graph TD\n> A-->B\n> ```\n\n"
                                        "> ```mermaid\n> graph TD\n> C-->D\n> ```\n");
    mdrender::setMarkdownWithExtensions(&editor, text);
    const auto regions = diagrams.scanRegions();
    QCOMPARE(regions.size(), 2);
    QCOMPARE(regions.at(0).source, kSource);
    QCOMPARE(regions.at(1).source, QStringLiteral("graph TD\nC-->D"));
    QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(), text.trimmed());
}

void TestDiagram::failureOfACorrectedDiagram()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    mdrender::setMarkdownWithExtensions(&editor, kDiagram);
    QSignalSpy message(&diagrams, &DiagramController::statusMessage);
    diagrams.onFailed(mddiagram::Kind::Mermaid, QStringLiteral("graph T"), QStringLiteral("mal"));
    diagrams.notifyPendingFailure();
    QCOMPARE(message.count(), 0);  // la que hay ahora es otra
    diagrams.onFailed(mddiagram::Kind::Mermaid, kSource, QStringLiteral("mal"));
    diagrams.notifyPendingFailure();
    QCOMPARE(message.count(), 1);
    QVERIFY(message.first().at(0).toString().contains(QStringLiteral("mal")));
}

void TestDiagram::oldImagesAreReleased()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    mdrender::setMarkdownWithExtensions(&editor, kDiagram);
    const QImage image(2000, 1000, QImage::Format_RGB32);  // 8 MB
    diagrams.setPreviews(kSource, false, image, QString());
    for (int i = 0; i < 20; ++i)
        diagrams.storeImage(QString::number(i), image);
    qsizetype bytes = 0;
    for (const auto &stored : diagrams.m_stored)
        bytes += stored.bytes;
    QVERIFY(bytes <= 64 * 1024 * 1024);
    const auto stored = [&editor](const QString &name) {
        return !editor.document()->resource(QTextDocument::ImageResource,
                                            QUrl(QStringLiteral("diagram://") + name)).isNull();
    };
    QVERIFY(!stored(QStringLiteral("0")));
    QVERIFY(stored(QStringLiteral("19")));
    QVERIFY(diagrams.hasImage(diagrams.scanRegions().first()));  // la que se ve no se suelta

    // Si una preview se queda sin la suya, se repone al volver a dibujarla.
    const QString name = previewIn(editor).begin().fragment().charFormat().toImageFormat().name();
    editor.document()->addResource(QTextDocument::ImageResource, QUrl(name), QVariant());
    QVERIFY(!diagrams.hasImage(diagrams.scanRegions().first()));
    diagrams.onRendered(mddiagram::Kind::Mermaid, kSource, image);
    QVERIFY(diagrams.hasImage(diagrams.scanRegions().first()));
}

void TestDiagram::undoWithPreviewsOff()
{
    QTextEdit editor;
    editor.resize(400, 400);
    editor.show();
    DiagramController diagrams(&editor);
    connect(editor.document(), &QTextDocument::contentsChanged, &diagrams,
            &DiagramController::scheduleRefresh);
    mdrender::setMarkdownWithExtensions(&editor, kDiagram + QStringLiteral("\n\nfin\n"));
    editor.document()->clearUndoRedoStacks();
    diagrams.setPreviews(kSource, false, QImage(4, 200, QImage::Format_RGB32), QString());
    const QString first = editor.toPlainText();
    const qreal tall = editor.document()->size().height();
    editor.moveCursor(QTextCursor::End);
    for (const char c : {'a', 'b', 'c'})
        press(editor, diagrams, Qt::Key_A, QString(QLatin1Char(c)));
    diagrams.setEnabled(false);
    QVERIFY(!previewIn(editor).isValid());
    editor.undo();
    QCoreApplication::processEvents();
    // Un solo Ctrl+Z deshace lo escrito, y la imagen que vuelve con ello no se ve.
    QCOMPARE(editor.toPlainText(), first);
    QVERIFY(previewIn(editor).isValid() && !previewIn(editor).isVisible());
    // Ni sale en lo que se exporte.
    const auto inHtml = [&editor] {
        const std::unique_ptr<QTextDocument> clone(mdexport::cloneForExport(editor.document()));
        return clone->toHtml().contains(QLatin1String("diagram://"));
    };
    const auto inLatex = [&editor] {
        return mdexport::toLatex(editor.document(), mdexport::languages().constFirst(), QString())
            .contains(QLatin1String("[imagen:"));
    };
    QVERIFY(!inHtml());
    QVERIFY(!inLatex());
    QVERIFY(editor.document()->size().height() < tall - 20);
    editor.redo();
    QCoreApplication::processEvents();
    QVERIFY(editor.toPlainText().endsWith(QStringLiteral("finabc")));
    QVERIFY(!previewIn(editor).isValid());
    QVERIFY(!editor.document()->isRedoAvailable());
    // Al seguir escribiendo ya se puede quitar de verdad.
    editor.undo();
    QCoreApplication::processEvents();
    editor.moveCursor(QTextCursor::End);
    press(editor, diagrams, Qt::Key_A, QStringLiteral("x"));
    QTRY_VERIFY_WITH_TIMEOUT(!previewIn(editor).isValid(), 3000);
    editor.undo();
    QCoreApplication::processEvents();
    QVERIFY(!editor.toPlainText().endsWith(QLatin1Char('x')));
    diagrams.m_enabled = true;
    diagrams.setPreviewsVisible(true);
    QVERIFY(previewIn(editor).isValid() && previewIn(editor).isVisible());
    QVERIFY(inHtml());
    QVERIFY(inLatex());
    diagrams.setEnabled(false);
    diagrams.setEnabled(true);  // deja el ajuste como estaba
}

void TestDiagram::nothingArrivesWithPreviewsOff()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    mdrender::setMarkdownWithExtensions(&editor, kDiagram);
    diagrams.m_enabled = false;
    diagrams.onRendered(mddiagram::Kind::Mermaid, kSource, QImage(4, 4, QImage::Format_RGB32));
    QVERIFY(!previewIn(editor).isValid());
    diagrams.onFailed(mddiagram::Kind::Mermaid, kSource, QStringLiteral("mal"));
    QVERIFY(!diagrams.m_failNotify->isActive());
}

namespace {
const QString kNotice = QStringLiteral("⚠ PlantUML no está instalado, así que no se puede previsualizar.");

void load(QTextEdit &editor, const QString &markdown)
{
    mdrender::setMarkdownWithExtensions(&editor, markdown);
}

QString saved(const QTextEdit &editor)
{
    return mdtable::documentMarkdown(editor.document()).trimmed();
}

void select(QTextEdit &editor, int from, int to)
{
    QTextCursor c(editor.document());
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    editor.setTextCursor(c);
}
}  // namespace

// Bastaba que le faltara una letra al aviso para que pasara a ser texto del archivo.
void TestDiagram::alteredNoticeIsNotSaved_data()
{
    QTest::addColumn<QString>("removed");
    QTest::addColumn<QString>("written");
    QTest::newRow("una palabra") << "instalado" << "";
    QTest::newRow("el principio") << "⚠ Plant" << "";
    QTest::newRow("el final") << "previsualizar." << "";
    QTest::newRow("escrito en su lugar") << "instalado" << "nota";
    QTest::newRow("escrito dentro") << "" << "xyz";
}

void TestDiagram::alteredNoticeIsNotSaved()
{
    QFETCH(QString, removed);
    QFETCH(QString, written);
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, kDiagram + QStringLiteral("\n\nfin\n"));
    diagrams.setPreviews(kSource, true, QImage(), kNotice);
    // Sin pasar por las teclas, como el menú contextual.
    QTextCursor c(previewIn(editor));
    c.setPosition(c.position() + int(removed.isEmpty() ? 9 : kNotice.indexOf(removed)));
    c.setPosition(c.position() + int(removed.size()), QTextCursor::KeepAnchor);
    c.insertText(written);
    QCOMPARE(saved(editor),
             kDiagram + (written.isEmpty() ? QString() : QStringLiteral("\n") + written + QStringLiteral("\n"))
                 + QStringLiteral("\nfin"));
    if (!written.isEmpty())
        return;
    // Y otra más.
    c.setPosition(previewIn(editor).position() + 20);
    c.deleteChar();
    QCOMPARE(saved(editor), kDiagram + QStringLiteral("\nfin"));
}

// Un párrafo que se une al aviso perdía los enlaces y la negrita.
void TestDiagram::joinedParagraphKeepsItsFormat()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, kDiagram + QStringLiteral("\n\nmira [web](http://e.com) y **negrita**\n"));
    diagrams.setPreviews(kSource, true, QImage(), kNotice);
    const QTextBlock preview = previewIn(editor);
    select(editor, preview.position() + 3, preview.next().position() + 2);
    editor.textCursor().removeSelectedText();
    QCOMPARE(saved(editor), kDiagram + QStringLiteral("\nra [web](http://e.com) y **negrita**"));
}

void TestDiagram::imageWrittenAsTextIsNotSaved()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, kDiagram + QStringLiteral("\n\nfin\n"));
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    const QString before = saved(editor);
    editor.setTextCursor(QTextCursor(previewIn(editor)));
    QVERIFY(!diagrams.prepareRewrite());  // no hay nada que pasar a mayúsculas
    QTextCursor c(previewIn(editor));
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    c.insertText(c.selectedText());
    QCOMPARE(saved(editor), before);
    // Con todo seleccionado, antes se quitan.
    diagrams.removeOrphanPreviews({});
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    editor.selectAll();
    QVERIFY(diagrams.prepareRewrite());
    QVERIFY(!previewIn(editor).isValid());
    QVERIFY(!editor.textCursor().selectedText().contains(QChar(QChar::ObjectReplacementCharacter)));
    QCOMPARE(saved(editor), before);
}

void TestDiagram::selectionsWithAPreview()
{
    const auto check = [](bool toNext, int key, const QString &text, const QString &expected) {
        for (const bool placeholder : {false, true}) {
            QTextEdit editor;
            DiagramController diagrams(&editor);
            load(editor, kDiagram + QStringLiteral("\n\n**fin**\n"));
            diagrams.setPreviews(kSource, placeholder, QImage(4, 4, QImage::Format_RGB32), kNotice);
            const QTextBlock preview = previewIn(editor);
            select(editor, preview.position(),
                   toNext ? preview.next().position() + 1 : preview.position() + preview.length() - 1);
            press(editor, diagrams, key, text);
            for (const QChar c : text)
                press(editor, diagrams, 0, c);
            QVERIFY(previewIn(editor).isValid());
            QCOMPARE(saved(editor), kDiagram + QStringLiteral("\n") + expected);
        }
    };
    check(false, Qt::Key_Delete, QString(), QStringLiteral("**fin**"));
    check(false, Qt::Key_Backspace, QString(), QStringLiteral("**fin**"));
    check(false, Qt::Key_N, QStringLiteral("n"), QStringLiteral("nn\n\n**fin**"));
    check(true, Qt::Key_Delete, QString(), QStringLiteral("**in**"));
    check(true, Qt::Key_N, QStringLiteral("n"), QStringLiteral("**nnin**"));
}

// Retroceso no hacía nada en el bloque de detrás.
void TestDiagram::backspaceAfterAPreview()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, kDiagram + QStringLiteral("\n\n- fin\n"));
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    editor.setTextCursor(QTextCursor(previewIn(editor).next()));
    QVERIFY(editor.textCursor().currentList());
    press(editor, diagrams, Qt::Key_Backspace);
    QVERIFY(!editor.textCursor().currentList());
    for (int i = 0; i < 5 && editor.textCursor().blockFormat().indent() > 0; ++i)
        press(editor, diagrams, Qt::Key_Backspace);
    QCOMPARE(editor.textCursor().blockFormat().indent(), 0);
    press(editor, diagrams, Qt::Key_Backspace);  // y no se une a la preview
    QCOMPARE(previewIn(editor).next().text(), QStringLiteral("fin"));

    const int blocks = editor.document()->blockCount();
    editor.setTextCursor(QTextCursor(previewIn(editor)));
    press(editor, diagrams, Qt::Key_Return, QStringLiteral("\r"));
    QCOMPARE(editor.document()->blockCount(), blocks + 1);
    press(editor, diagrams, Qt::Key_Backspace);
    QCOMPARE(editor.document()->blockCount(), blocks);
    QVERIFY(mddiagram::isPreview(editor.textCursor().block()));
    press(editor, diagrams, Qt::Key_Tab, QStringLiteral("\t"));
    QCOMPARE(saved(editor), kDiagram + QStringLiteral("\nfin"));
}

void TestDiagram::insertionsLeaveThePreview()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, kDiagram + QStringLiteral("\n\nfin\n"));
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    editor.setTextCursor(QTextCursor(previewIn(editor)));
    // Una tecla muerta, y pegar o soltar: lo llaman MainWindow y FocusEditor.
    diagrams.prepareInsertion();
    editor.textCursor().insertText(QStringLiteral("Á"));
    press(editor, diagrams, Qt::Key_R, QStringLiteral("r"));
    QCOMPARE(saved(editor), kDiagram + QStringLiteral("\nÁr\n\nfin"));
    // AltGr en Windows.
    QTextCursor c(previewIn(editor));
    editor.setTextCursor(c);
    QKeyEvent at(QEvent::KeyPress, Qt::Key_At, Qt::ControlModifier | Qt::AltModifier, QStringLiteral("@"));
    QVERIFY(diagrams.handleKeyPress(&at));
    press(editor, diagrams, Qt::Key_X, QStringLiteral("x"));
    QCOMPARE(saved(editor), kDiagram + QStringLiteral("\n@x\n\nÁr\n\nfin"));
    // Lo que haya puesto en ella otra orden se sigue escribiendo, y se puede borrar.
    c.movePosition(QTextCursor::EndOfBlock);
    c.insertText(QStringLiteral("α"));
    editor.setTextCursor(c);
    press(editor, diagrams, Qt::Key_B, QStringLiteral("b"));
    QCOMPARE(saved(editor), kDiagram + QStringLiteral("\nαb\n\n@x\n\nÁr\n\nfin"));
    for (int i = 0; i < 4; ++i)
        press(editor, diagrams, Qt::Key_Backspace);
    QVERIFY(previewIn(editor).text() == QString(QChar(QChar::ObjectReplacementCharacter)));
}

void TestDiagram::textStaysInTheListOrQuote_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("after");
    QTest::newRow("cita") << "> a\n> \n> ```mermaid\n> graph TD\n> A-->B\n> ```\n> b"
                          << "> a\n> \n> ```mermaid\n> graph TD\n> A-->B\n> ```\n> tx\n> \n> b";
    QTest::newRow("lista") << "- a\n\n  ```mermaid\n  graph TD\n  A-->B\n  ```\n- b"
                           << "- a\n\n  ```mermaid\n  graph TD\n  A-->B\n  ```\n  tx\n\n- b";
    QTest::newRow("es la viñeta") << "- ```mermaid\n  graph TD\n  A-->B\n  ```\n- b"
                                  << "- ```mermaid\n  graph TD\n  A-->B\n  ```\n  tx\n\n- b";
}

void TestDiagram::textStaysInTheListOrQuote()
{
    QFETCH(QString, before);
    QFETCH(QString, after);
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, before);
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    editor.setTextCursor(QTextCursor(previewIn(editor)));
    press(editor, diagrams, Qt::Key_T, QStringLiteral("t"));
    press(editor, diagrams, Qt::Key_X, QStringLiteral("x"));
    QCOMPARE(saved(editor), after);
}

// Deshacer dejaba el cursor en la imagen, y lo siguiente que se tecleaba no era del diagrama.
void TestDiagram::undoLeavesTheCursorInTheCode()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, kDiagram + QStringLiteral("\n\nfin\n"));
    const auto draw = [&](const QString &source) {
        diagrams.removeOrphanPreviews(diagrams.scanRegions());
        diagrams.setPreviews(source, false, QImage(4, 4, QImage::Format_RGB32), QString());
    };
    draw(kSource);
    QTextCursor c(previewIn(editor).previous());
    c.movePosition(QTextCursor::EndOfBlock);
    editor.setTextCursor(c);
    press(editor, diagrams, Qt::Key_C, QStringLiteral("C"));
    draw(kSource + QStringLiteral("C"));
    const QTextBlock code = previewIn(editor).previous();
    for (const bool redo : {false, false, true, true}) {
        diagrams.stepHistory(redo);
        QCOMPARE(editor.textCursor().block().text(), previewIn(editor).previous().text());
    }
    editor.moveCursor(QTextCursor::EndOfBlock);
    press(editor, diagrams, Qt::Key_D, QStringLiteral("D"));
    QCOMPARE(code.text(), QStringLiteral("A-->BCD"));
}

// Una línea cuyas letras salen, en ese orden, en el aviso se tomaba por un resto suyo.
void TestDiagram::linesPutInTheNoticeAreSaved_data()
{
    QTest::addColumn<QString>("text");
    for (const char *text : {"uno\nno se", "una\nsi\nla", "uno\nha.", "Kiwi\nZumo"})
        QTest::newRow(QByteArray(text).replace('\n', '/').constData()) << QString::fromLatin1(text);
}

void TestDiagram::linesPutInTheNoticeAreSaved()
{
    QFETCH(QString, text);
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, QStringLiteral("- a\n\n  ```mermaid\n  graph TD\n  A-->B\n  ```\n- b\n"));
    diagrams.setPreviews(kSource, true, QImage(), kNotice);
    QTextCursor c(previewIn(editor));
    c.movePosition(QTextCursor::EndOfBlock);
    c.insertText(text);  // sin prepareInsertion
    // Tampoco parte la lista.
    QCOMPARE(saved(editor), QStringLiteral("- a\n\n  ```mermaid\n  graph TD\n  A-->B\n  ```\n  ")
                                + QString(text).replace(QLatin1Char('\n'), QStringLiteral("\n\n  "))
                                + QStringLiteral("\n\n- b"));
}

// Quedaba el bloque de código, vacío, y lo que se tecleaba iba dentro de él.
void TestDiagram::selectingAWholeDiagramRemovesIt()
{
    const auto check = [](const QString &before, bool all, int key, const QString &text,
                          const QString &expected) {
        for (const bool placeholder : {false, true}) {
            QTextEdit editor;
            DiagramController diagrams(&editor);
            load(editor, before);
            diagrams.setPreviews(kSource, placeholder, QImage(4, 4, QImage::Format_RGB32), kNotice);
            const QString original = saved(editor);
            const QTextBlock preview = previewIn(editor);
            if (all)
                editor.selectAll();
            else
                select(editor, preview.previous().previous().position(), preview.position());
            press(editor, diagrams, key, text);
            QVERIFY(!previewIn(editor).isValid());
            QCOMPARE(saved(editor), expected);
            QCOMPARE(editor.textCursor().block().text(), text);
            diagrams.stepHistory(false);  // un solo paso
            QCOMPARE(saved(editor), original);
            QVERIFY(previewIn(editor).isValid());
        }
    };
    const QString h = QStringLiteral("h");
    check(QStringLiteral("antes\n\n") + kDiagram, true, Qt::Key_Delete, QString(), QString());
    check(QStringLiteral("antes\n\n") + kDiagram, true, Qt::Key_H, h, h);
    check(kDiagram, true, Qt::Key_H, h, h);
    check(QStringLiteral("```js\nx\n```\n\n") + kDiagram, true, Qt::Key_H, h, h);
    check(kDiagram + QStringLiteral("\n\nfin\n"), false, Qt::Key_Backspace, QString(), QStringLiteral("fin"));
    check(QStringLiteral("- a\n\n  ```mermaid\n  graph TD\n  A-->B\n  ```\n- b\n"), false, Qt::Key_H, h,
          QStringLiteral("- a\n\n  h\n\n- b"));

    // Cortar, y pegar encima.
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, QStringLiteral("antes\n\n") + kDiagram);
    diagrams.setPreviews(kSource, true, QImage(), kNotice);
    editor.selectAll();
    QVERIFY(diagrams.handleCut());
    QCOMPARE(saved(editor), QString());
    diagrams.stepHistory(false);
    editor.selectAll();
    diagrams.prepareInsertion();
    editor.insertPlainText(QStringLiteral("nuevo"));
    QCOMPARE(saved(editor), QStringLiteral("nuevo"));
}

// Al deshacer MAYÚSCULAS u Ordenar líneas, el diagrama se quedaba sin su imagen.
void TestDiagram::undoingARewriteRestoresThePreview()
{
    QTextEdit editor;
    DiagramController diagrams(&editor);
    load(editor, QStringLiteral("antes\n\n") + kDiagram + QStringLiteral("\n\nfin\n"));
    diagrams.setPreviews(kSource, false, QImage(4, 4, QImage::Format_RGB32), QString());
    const QString before = saved(editor);
    editor.selectAll();
    QTextCursor step(editor.document());
    step.beginEditBlock();
    QVERIFY(diagrams.prepareRewrite());
    QTextCursor c = editor.textCursor();
    c.insertText(c.selectedText().toUpper());
    step.endEditBlock();
    QVERIFY(saved(editor).contains(QStringLiteral("ANTES")));
    diagrams.stepHistory(false);
    QCOMPARE(saved(editor), before);
    QVERIFY(previewIn(editor).isValid());
    QVERIFY(previewIn(editor).begin().fragment().charFormat().isImageFormat());
}

QTEST_MAIN(TestDiagram)
#include "tst_diagram.moc"
