#include <QtTest>

#include <QAction>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QMimeData>
#include <QPainter>
#include <QStatusBar>
#include <QPlainTextEdit>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextLayout>

#include "appsettings.h"
#include "diskwatcher.h"
#include "distractionfreecontroller.h"
#include "documentio.h"
#include "editorstack.h"
#include "exportcontroller.h"
#include "exporters.h"
#include "exportutil.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "gunzip.h"
#include "htmlpage.h"
#include "htmlpreview.h"
#include "legacyencodingdialog.h"
#include "localresource.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

// Páginas HTML y conversión de archivos en codificaciones antiguas, en la ventana real.
class TestPlainText : public QObject  // friend de MainWindow
{
    Q_OBJECT

public slots:
    void catchUrl(const QUrl &url) { m_opened << url; }

private slots:
    void initTestCase();
    void cleanup();

    void opensAsCodeWithPreviewAndSavesUntouched();
    void previewFollowsTyping();
    void previewToggleAndTabs();
    void previewNeverLeavesTheDisk();
    void previewLinks();
    void hostilePageIsHarmless();
    void deepTablesAreFlattened();
    void deepTagsAreFlattened_data();
    void deepTagsAreFlattened();
    void hostileImages_data();
    void hostileImages();
    void hostileImagesWithoutFile_data() { hostileImages_data(); }
    void hostileImagesWithoutFile();
    void networkImagesAreNotRead();
    void drivePathsAreFiles();
    void missingImageAppearsLater();
    void compressedSvg();
    void unclosedTagsKeepTheRest_data();
    void unclosedTagsKeepTheRest();
    void quotedSignsInDeepTags();
    void highlightsOnlyHtml();
    void exportsThePage();
    void exportKeepsPointSizes();
    void opensInBrowser();
    void opensInBrowserWhenWeAreTheDefault();
    void savingAccentsUpdatesTheCharset();
    void distractionFreeStaysSingleColumn();
    void declinedReloadIsNotSilent();
    void legacyIsConverted_data();
    void legacyIsConverted();
    void legacyDeclinedLeavesEverything();

private:
    QTemporaryDir m_dir;
    QList<QUrl> m_opened;
    QString write(const QString &name, const QByteArray &bytes) const;
    static QByteArray read(const QString &path);
    static QTextBrowser *view(const MainWindow &w);
};

void TestPlainText::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());
    for (const char *scheme : {"file", "https"})
        QDesktopServices::setUrlHandler(QString::fromLatin1(scheme), this, "catchUrl");
}

void TestPlainText::cleanup()
{
    QSettings().clear();
    m_opened.clear();
}

QString TestPlainText::write(const QString &name, const QByteArray &bytes) const
{
    const QString path = m_dir.filePath(name);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size())
        return {};
    return path;
}

QByteArray TestPlainText::read(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<ilegible>");
}

QTextBrowser *TestPlainText::view(const MainWindow &w)
{
    return w.m_stack->findChild<HtmlPreview *>()->findChild<QTextBrowser *>();
}

void TestPlainText::opensAsCodeWithPreviewAndSavesUntouched()
{
    const QByteArray body = "<!DOCTYPE html>\r\n<h1>Hola</h1>\r\n<p>a  &amp;\xC2\xA0<b>b</b>\r\n";
    const QString path = write(QStringLiteral("a.html"), body);
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(view(w)->isVisible());
    QVERIFY(view(w)->isReadOnly());
    QVERIFY(view(w)->toPlainText().startsWith(QStringLiteral("Hola")));
    QVERIFY(w.m_splitAction->isChecked() && w.m_splitAction->isEnabled());
    QVERIFY(!w.m_sourceModeAction->isEnabled());
    for (const QAction *format : w.m_wysiwygActions)
        QVERIFY2(!format->isEnabled(), qPrintable(format->text()));
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), body);
}

void TestPlainText::previewFollowsTyping()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("b.html"), "<p>uno</p>"));
    QTest::keyClicks(w.m_stack->activeEditor(), QStringLiteral("dos "));
    QTRY_VERIFY(view(w)->toPlainText().contains(QStringLiteral("dos")));
    QVERIFY(w.m_stack->documentIo()->isModified());
}

void TestPlainText::previewToggleAndTabs()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("c.html"), "<p>c</p>"));
    w.openPathInTab(write(QStringLiteral("c.md"), "c\n"));
    QVERIFY(!w.m_splitAction->isChecked());
    QVERIFY(!w.m_browserAction->isEnabled());
    QVERIFY(w.m_exportHtmlAction->isEnabled());
    QVERIFY(!view(w)->isVisible());
    w.m_tabs->setCurrentIndex(0);
    QVERIFY(w.m_splitAction->isChecked());
    QVERIFY(w.m_browserAction->isEnabled());
    QVERIFY(!w.m_exportHtmlAction->isEnabled());
    w.m_splitAction->setChecked(false);
    QVERIFY(!view(w)->isVisible());
    QVERIFY(w.m_stack->split()->isLiteral());
    w.m_splitAction->setChecked(true);
    QVERIFY(view(w)->isVisible());
    QCOMPARE(view(w)->toPlainText(), QStringLiteral("c"));
    // En la misma pestaña, un Markdown y luego un texto: sin rastro de la vista previa.
    QVERIFY(w.m_stack->file()->openFile(m_dir.filePath(QStringLiteral("c.md"))));
    QVERIFY(!view(w)->isVisible());
    QVERIFY(!w.m_splitAction->isChecked());
    QVERIFY(w.m_stack->file()->openFile(write(QStringLiteral("c.txt"), "c")));
    QVERIFY(!view(w)->isVisible());
    QVERIFY(!w.m_splitAction->isEnabled());
}

void TestPlainText::previewNeverLeavesTheDisk()
{
    QImage red(3, 3, QImage::Format_RGB32);
    red.fill(Qt::red);
    QVERIFY(red.save(m_dir.filePath(QStringLiteral("r.png"))));
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("d.html"), "<img src='r.png'>"));
    QTextDocument *doc = view(w)->document();
    const auto image = [doc](const QString &src) {
        return qvariant_cast<QImage>(doc->resource(QTextDocument::ImageResource, QUrl(src)));
    };
    const QVariant local =
        doc->resource(QTextDocument::ImageResource, QUrl(QStringLiteral("r.png")));
    QVERIFY(!local.toByteArray().isEmpty() || !qvariant_cast<QImage>(local).isNull());
    for (const char *src : {"//servidor/r.png", "http://ejemplo.invalid/r.png"}) {
        // Una imagen propia, y no nada: sin ella Qt abre el archivo por su nombre.
        QCOMPARE(image(QString::fromLatin1(src)), mdhtmlpage::blockedImage());
    }
}

void TestPlainText::previewLinks()
{
    write(QStringLiteral("e2.html"), "<p>dos</p>");
    write(QStringLiteral("e.sh"), "x");
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("e.html"), "<p>e</p>"));
    QTextBrowser *v = view(w);
    emit v->anchorClicked(QUrl(QStringLiteral("e.sh")));
    emit v->anchorClicked(QUrl(QStringLiteral("#x")));
    QVERIFY(m_opened.isEmpty());
    QCOMPARE(w.m_tabs->count(), 1);
    emit v->anchorClicked(QUrl(QStringLiteral("https://ejemplo.invalid/")));
    QCOMPARE(m_opened.size(), 1);
    emit v->anchorClicked(QUrl(QStringLiteral("e2.html#s")));
    QCOMPARE(w.m_tabs->count(), 2);
}

void TestPlainText::hostilePageIsHarmless()
{
    const QString png = m_dir.filePath(QStringLiteral("s.png"));
    QImage red(3, 3, QImage::Format_RGB32);
    red.fill(Qt::red);
    QVERIFY(red.save(png));
    QVERIFY(mdhtmlpage::isRegularLocalFile(QUrl::fromLocalFile(png)));
    // Rutas de red disfrazadas: sin host, pero Windows las manda al servidor.
    for (const char *url : {"file://servidor/r.png", "file:///%2Fservidor/r.png",
                            "file:///%5C%5Cservidor/r.png", "file:/%5Cservidor/r.png",
                            "file:///%3F%3F/UNC/servidor/r.png", "file:///dev/zero",
                            "http://ejemplo.invalid/r.png"})
        QVERIFY2(!mdhtmlpage::isRegularLocalFile(QUrl(QString::fromLatin1(url))), url);

    // Un dispositivo que no se acaba agotaba la memoria al abrir la página y al exportarla.
    const QString path = write(QStringLiteral("z.html"),
                               "<head><link rel=stylesheet href='/dev/zero'></head><p>z<img src='/dev/zero'>"
                               "<img src='//servidor/r.png'><img src='s.png'></p>");
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(view(w)->toPlainText().startsWith(QLatin1Char('z')));
    w.m_stack->exporter()->copyHtmlToClipboard();
    const QString html = QApplication::clipboard()->mimeData()->html();
    QVERIFY(html.contains(QStringLiteral("data:image/png")));  // la suya sí
    if (QFileInfo::exists(QStringLiteral("/dev/zero")))  // en Windows es solo una imagen que falta
        QVERIFY(!html.contains(QStringLiteral("/dev/zero")));
    QVERIFY(!html.contains(QStringLiteral("servidor")));
}

void TestPlainText::deepTablesAreFlattened()
{
    const QString normal = QStringLiteral("<table><tr><td>a<table><tr><td>b</table></table>");
    QCOMPARE(mdhtmlpage::withoutDeepTables(normal), normal);
    QString deep;
    for (int i = 0; i < 60; ++i)
        deep += QStringLiteral("<TABLE border=1><tr><td>n%1 ").arg(i);
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("t.html"), deep.toUtf8()));  // no terminaba
    QVERIFY(view(w)->toPlainText().contains(QStringLiteral("n59")));
    w.m_stack->exporter()->copyHtmlToClipboard();
    QVERIFY(QApplication::clipboard()->text().contains(QStringLiteral("n59")));
}

void TestPlainText::deepTagsAreFlattened_data()
{
    QTest::addColumn<QString>("tags");
    for (const char *tags : {"<b>", "<div>", "<span>", "<div><p>", "<ul><li>", "<p>",
                             "<table><tr><td></table><b>", "<p><i>", "<blockquote>", "<b><!-- </b> -->"})
        QTest::newRow(tags) << QString::fromLatin1(tags);
}

void TestPlainText::deepTagsAreFlattened()
{
    // Sin cerrar, cada una queda dentro de la anterior, y la ventana se paraba 20 segundos.
    QFETCH(QString, tags);
    const QString page = QStringLiteral("<p>uno</p>") + tags.repeated(20000) + QStringLiteral("dos");
    QElapsedTimer t;
    t.start();
    const mdhtmlpage::Document doc(page, QUrl(), QFont());
    QVERIFY(doc.toPlainText().endsWith(QStringLiteral("dos")));
    QVERIFY2(t.elapsed() < 15000, qPrintable(QString::number(t.elapsed())));

    // Lo que no es profundo no se toca, aunque no se cierre.
    const QString flat = QStringLiteral("<ul>") + QStringLiteral("<li>a<br><p>b<img src=x>").repeated(2000)
                         + QStringLiteral("</ul><table>") + QStringLiteral("<tr><td>c").repeated(2000);
    QCOMPARE(mdhtmlpage::withoutDeepTags(flat), flat);
}

void TestPlainText::hostileImages_data()
{
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("image");
    QString bomb = QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' "
                                  "xmlns:xlink='http://www.w3.org/1999/xlink' viewBox='0 0 10 10'>"
                                  "<defs><g id='a0'><rect width='5' height='5'/></g>");
    for (int i = 1; i <= 12; ++i)
        bomb += QStringLiteral("<g id='a%1'>").arg(i)
                + QStringLiteral("<use xlink:href='#a%1'/>").arg(i - 1).repeated(10)
                + QStringLiteral("</g>");
    bomb += QStringLiteral("</defs><use xlink:href='#a12'/></svg>");
    write(QStringLiteral("bomba.svg"), bomb.toUtf8());
    write(QStringLiteral("disfrazada.png"), bomb.toUtf8());
    write(QStringLiteral("rara.svg"), "<!DOCTYPE x>" + bomb.toUtf8());
    const QString data = QStringLiteral("data:image/svg+xml;base64,")
                         + QString::fromLatin1(bomb.toUtf8().toBase64());
    for (const QString &image : {QStringLiteral("/dev/zero"), QStringLiteral("/proc/self/pagemap"),
                                 QStringLiteral("bomba.svg"), QStringLiteral("disfrazada.png"),
                                 QStringLiteral("rara.svg"), data}) {
        const QString name = image.left(20);
        QTest::newRow(qPrintable(QStringLiteral("md ") + name))
            << QStringLiteral("x.md") << QStringLiteral("z ![z](%1)").arg(image);
        QTest::newRow(qPrintable(QStringLiteral("html ") + name))
            << QStringLiteral("x.html") << QStringLiteral("<p>z<img src='%1'></p>").arg(image);
    }
    QTest::newRow("css") << QStringLiteral("x.html")
                         << QStringLiteral("<style>@import url(/proc/self/pagemap);</style>"
                                           "<p style='background-image:url(/proc/self/pagemap)'>z");
}

void TestPlainText::hostileImages()
{
    // Agotaban la memoria o no terminaban nunca, con solo abrir el archivo.
    QFETCH(QString, file);
    QFETCH(QString, image);
    const QString path = write(file, image.toUtf8());
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QCoreApplication::processEvents();
    w.grab();
    QCOMPARE(w.m_stack->documentIo()->currentFile(), path);
    w.m_stack->exporter()->copyHtmlToClipboard();
    QVERIFY(QApplication::clipboard()->mimeData()->html().contains(QLatin1Char('z')));
    // Los que dibuja Qt por su cuenta, sobre un clon.
    const auto clone = [&w] {
        if (!w.m_stack->documentIo()->isLiteral())
            return std::unique_ptr<QTextDocument>(
                mdexport::cloneForExport(w.m_stack->editor()->document()));
        const mdhtmlpage::Document page(w.m_stack->documentIo()->literalText(),
                                        w.m_stack->editor()->document()->baseUrl(), QFont());
        return std::unique_ptr<QTextDocument>(mdexport::cloneForExport(&page, true));
    };
    const QString out = m_dir.filePath(QStringLiteral("salida"));
    const mdexport::Language language;
    QString error;
    QVERIFY(mdexport::writeOdf(clone().get(), out, language, QString(), &error));
    QVERIFY(mdexport::writeDocx(clone().get(), out, language, QString(), &error));
    const auto printed = clone();
    mdexport::bakeImageResources(printed.get());
    QImage page(200, 200, QImage::Format_RGB32);
    QPainter painter(&page);
    printed->drawContents(&painter);
}

void TestPlainText::hostileImagesWithoutFile()
{
    // Sin archivo no hay dirección base, y las rutas llegan sin esquema.
    QFETCH(QString, file);
    QFETCH(QString, image);
    if (!file.endsWith(QLatin1String(".md")))
        return;
    const QString device = image.section(QLatin1Char('('), 1).chopped(1);
    if (device.startsWith(QLatin1Char('/')) && !QFileInfo::exists(device))  // no en Windows
        return;
    image.replace(QLatin1String("(bomba"), QLatin1Char('(') + m_dir.filePath(QStringLiteral("bomba")));
    image.replace(QLatin1String("(disfr"), QLatin1Char('(') + m_dir.filePath(QStringLiteral("disfr")));
    image.replace(QLatin1String("(rara"), QLatin1Char('(') + m_dir.filePath(QStringLiteral("rara")));
    image += QStringLiteral(" ![s](//servidor/x.png)");
    MainWindow w;
    w.show();
    w.m_stack->documentIo()->loadFromString(image);
    QCoreApplication::processEvents();
    w.grab();
    const QTextDocument *doc = w.m_stack->editor()->document();
    QVERIFY(doc->baseUrl().isEmpty());
    const std::unique_ptr<QTextDocument> clone(mdexport::cloneForExport(doc));
    int images = 0;
    for (const QTextDocument *d : {doc, static_cast<const QTextDocument *>(clone.get())})
        for (auto it = d->begin().begin(); !it.atEnd(); ++it) {
            const QTextCharFormat f = it.fragment().charFormat();
            if (!f.isImageFormat())
                continue;
            ++images;
            const QUrl name(f.toImageFormat().name());
            QCOMPARE(qvariant_cast<QImage>(d->resource(QTextDocument::ImageResource, name)),
                     mdhtmlpage::blockedImage());
        }
    QCOMPARE(images, 4);
    QImage page(200, 200, QImage::Format_RGB32);
    QPainter painter(&page);
    clone->drawContents(&painter);
}

// En una ruta de Windows, QUrl toma la unidad por el esquema.
void TestPlainText::drivePathsAreFiles()
{
    QCOMPARE(mdresource::located(QUrl(QStringLiteral("C:/a b/x%231 100%25.png"))),
             QUrl::fromLocalFile(QStringLiteral("c:/a b/x#1 100%.png")));
    QCOMPARE(mdresource::located(QUrl(QStringLiteral("a%23.png"))).toLocalFile(), QStringLiteral("a#.png"));
    for (const char *same : {"file:///a%23.png", "https://a.b/c", "data:,x", "mailto:a@b.c"})
        QCOMPARE(mdresource::located(QUrl(QLatin1String(same))), QUrl(QLatin1String(same)));
}

void TestPlainText::missingImageAppearsLater()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("falta.md"), "![x](luego.png)"));
    QCoreApplication::processEvents();
    w.grab();
    QImage image(44, 20, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(m_dir.filePath(QStringLiteral("luego.png"))));
    const QVariant shown = w.m_stack->editor()->document()->resource(
        QTextDocument::ImageResource, QUrl(QStringLiteral("luego.png")));
    QCOMPARE(qvariant_cast<QPixmap>(shown).size(), image.size());
}

void TestPlainText::compressedSvg()
{
    // Qt comprime igual, con otra cabecera (seis bytes) y otro final (cuatro).
    const auto gzip = [](const QByteArray &bytes, const QByteArray &name = QByteArray()) {
        const QByteArray packed = qCompress(bytes, 9);
        return QByteArray("\x1f\x8b\x08", 3) + (name.isEmpty() ? '\0' : '\x08') + QByteArray(6, '\0')
               + (name.isEmpty() ? name : name + '\0') + packed.sliced(6, packed.size() - 10)
               + QByteArray(8, '\0');
    };
    const QByteArray good = gzip("<svg xmlns='http://www.w3.org/2000/svg' width='40' height='20'>"
                                 "<rect width='40' height='20' fill='red'/></svg>", "z.svg");
    const auto load = [this](const QByteArray &bytes) {
        const QUrl url = QUrl::fromLocalFile(write(QStringLiteral("z.svgz"), bytes));
        return qvariant_cast<QImage>(mdresource::load(QTextDocument::ImageResource, url, QUrl()));
    };
    const QImage image = load(good);
    QCOMPARE(image.size(), QSize(40, 20));
    QCOMPARE(image.pixelColor(20, 10), QColor(Qt::red));
    for (qsizetype size = 3; size < good.size() - 8; ++size)  // cortado no se dibuja, ni se cuelga
        QVERIFY(mdgzip::unpacked(good.first(size), 1000).isEmpty());
    QCOMPARE(mdgzip::unpacked(good, 50), QByteArray());

    QByteArray numbers;  // copias a distancias largas y bloques con sus propios códigos
    for (int i = 0; i < 30000; ++i)
        numbers += QByteArray::number(i * 7919 % 10007) + ' ';
    QCOMPARE(mdgzip::unpacked(gzip(numbers), numbers.size()), numbers);
    // Unos pocos kilobytes que dan 200 MB.
    QVERIFY(load(gzip(QByteArray(200'000'000, ' '))) == mdhtmlpage::blockedImage());
}

void TestPlainText::unclosedTagsKeepTheRest_data()
{
    QTest::addColumn<QString>("tag");
    for (const char *tag : {"<a name='p'>\n<p>t</p>", "<font size=2>t<br>", "<center>t<br>"})
        QTest::newRow(tag) << QString::fromLatin1(tag);
}

void TestPlainText::unclosedTagsKeepTheRest()
{
    // Cada una deja lo que la sigue un nivel más dentro, pero el final está bien escrito.
    QFETCH(QString, tag);
    const mdhtmlpage::Document doc(
        QStringLiteral("<html><body>") + tag.repeated(3000)
            + QStringLiteral("<h2>Final</h2><p>con <b>negrita</b></p><ul><li>uno<li>dos</ul>"
                             "<table><tr><td>1<td>2</table></body></html>"), QUrl(), QFont());
    int titles = 0;
    int items = 0;
    int bold = 0;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        titles += b.blockFormat().headingLevel() == 2 ? 1 : 0;
        items += b.textList() ? 1 : 0;
        for (auto it = b.begin(); !it.atEnd(); ++it)
            bold += it.fragment().text() == QLatin1String("negrita")
                            && it.fragment().charFormat().fontWeight() > QFont::Normal ? 1 : 0;
    }
    QCOMPARE(titles, 1);
    QCOMPARE(items, 2);
    QCOMPARE(bold, 1);
    QCOMPARE(doc.rootFrame()->childFrames().size(), 1);
}

void TestPlainText::quotedSignsInDeepTags()
{
    const QString cell = QStringLiteral("<div title='a > b' x=\"c > d\" don't>x</div>");
    const QString deep = QStringLiteral("<div>").repeated(3000) + cell.repeated(3);
    QTextDocument doc;
    doc.setHtml(mdhtmlpage::withoutDeepTags(deep));
    QCOMPARE(doc.toPlainText().simplified(), QStringLiteral("x x x"));
    const QString table = QStringLiteral("<table><tr><td title='a > b'>x");
    doc.setHtml(mdhtmlpage::withoutDeepTables(table.repeated(15)));
    QVERIFY(!doc.toPlainText().contains(QLatin1Char('b')));
}

void TestPlainText::networkImagesAreNotRead()
{
    // En Windows, intentar leerlas manda al otro equipo las credenciales del usuario.
    MainWindow w;
    w.show();
    const QStringList images = {QStringLiteral("//servidor/r/x.png"),
                                QStringLiteral("file:///%2Fservidor/r/y.png"),
                                QStringLiteral("file://servidor/z.png"),
                                QStringLiteral("file:///%5C%5Cservidor/z.png")};
    w.openPathInTab(write(QStringLiteral("red.md"),
                          QStringLiteral("![](%1)").arg(images.join(QStringLiteral(") ![](")))
                              .toUtf8()));
    const QTextDocument *doc = w.m_stack->editor()->document();
    const std::unique_ptr<QTextDocument> clone(mdexport::cloneForExport(doc));
    for (const QString &image : images) {
        for (const QTextDocument *d : {doc, static_cast<const QTextDocument *>(clone.get())})
            QCOMPARE(qvariant_cast<QImage>(d->resource(QTextDocument::ImageResource, QUrl(image))),
                     mdhtmlpage::blockedImage());
        QVERIFY(mdexport::localFileFor(image, doc->baseUrl()).isEmpty());
    }
    // Si el propio documento está en ese servidor no hay nada que proteger: las suyas se leen.
    const QUrl base = QUrl::fromLocalFile(QStringLiteral("//servidor/docs/"));
    QVERIFY(!mdhtmlpage::isRegularLocalFile(base.resolved(QUrl(QStringLiteral("i.png")))));
    QVERIFY(mdresource::isForbidden(base.resolved(QUrl(QStringLiteral("//otro/i.png"))), base));
}

void TestPlainText::highlightsOnlyHtml()
{
    const auto colored = [](const MainWindow &w) {
        QCoreApplication::processEvents();
        return !w.m_stack->split()->sourceEditor()->document()->firstBlock()
                    .layout()->formats().isEmpty();
    };
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("f.html"), "<p>f</p>"));
    QVERIFY(colored(w));
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(w.m_stack->file()->openFile(write(QStringLiteral("f.java"), "<p>f</p>")));
    QVERIFY(!colored(w));
}

void TestPlainText::exportsThePage()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("g.html"),
                          "<title>T</title><style>p{color:red}</style><p>uno <b>dos</b></p>"));
    w.m_stack->exporter()->copyHtmlToClipboard();
    const QString text = QApplication::clipboard()->text();
    QVERIFY(text.contains(QStringLiteral("uno dos")));
    QVERIFY(!text.contains(QLatin1Char('<')));
}

void TestPlainText::opensInBrowser()
{
    const QString path = write(QStringLiteral("h.html"), "<p>h</p>");
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    w.m_browserAction->trigger();
    QCOMPARE(m_opened, QList<QUrl>{QUrl::fromLocalFile(path)});
}

void TestPlainText::exportKeepsPointSizes()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("p.html"), "<p style='font-size:24pt'>grande</p>"));
    w.m_stack->exporter()->copyHtmlToClipboard();
    QVERIFY(QApplication::clipboard()->mimeData()->html().contains(
        QStringLiteral("font-size:24pt")));
}

// Si este programa es el predeterminado para HTML, abrir «con el predeterminado» volvería
// a traer aquí la página: hay que lanzar el navegador.
void TestPlainText::opensInBrowserWhenWeAreTheDefault()
{
    if (QSysInfo::kernelType() != QLatin1String("linux"))
        QSKIP("Solo en Linux el programa se anuncia para HTML");
    QTemporaryDir bin;
    const auto script = [&bin](const char *name, const QByteArray &body) {
        QFile f(bin.filePath(QString::fromLatin1(name)));
        return f.open(QIODevice::WriteOnly) && f.write("#!/bin/sh\n" + body) > 0
               && f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    };
    const QString log = bin.filePath(QStringLiteral("log"));
    QVERIFY(script("xdg-mime", "echo md-editor.desktop\n"));
    QVERIFY(script("xdg-settings", "echo navegador.desktop\n"));
    QVERIFY(script("gtk-launch", "echo \"$1 $2\" > '" + log.toUtf8() + "'\n"));
    const QByteArray path = qgetenv("PATH");
    qputenv("PATH", bin.path().toUtf8() + ':' + path);
    const QString page = write(QStringLiteral("n.html"), "<p>n</p>");
    MainWindow w;
    w.show();
    w.openPathInTab(page);
    w.m_browserAction->trigger();
    qputenv("PATH", path);
    QTRY_COMPARE(read(log), "navegador.desktop " + QUrl::fromLocalFile(page).toEncoded() + '\n');
    QVERIFY(m_opened.isEmpty());
}

void TestPlainText::savingAccentsUpdatesTheCharset()
{
    const QByteArray ascii = "<meta charset=iso-8859-1><p>a&ntilde;o</p>";
    const QString path = write(QStringLiteral("q.html"), ascii);
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), ascii);  // solo ASCII: vale lo que declara
    w.m_stack->activeEditor()->moveCursor(QTextCursor::End);
    w.m_stack->activeEditor()->insertPlainText(QStringLiteral("ñ"));
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), QByteArray("<meta charset=utf-8><p>a&ntilde;o</p>\xC3\xB1"));
    QVERIFY(!w.m_stack->documentIo()->isModified());
}

void TestPlainText::distractionFreeStaysSingleColumn()
{
    MainWindow w;
    w.show();
    w.m_distraction->setActive(true);
    w.openPathInTab(write(QStringLiteral("s.html"), "<p>s</p>"));
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(!view(w)->isVisible());
    w.m_splitAction->setChecked(true);  // si se pide, sí
    QVERIFY(view(w)->isVisible());
    w.m_distraction->setActive(false);
}

void TestPlainText::declinedReloadIsNotSilent()
{
    const QString path = write(QStringLiteral("u.txt"), "uno\n");
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    write(QStringLiteral("u.txt"), "a\xF1o\n");
    int asked = 0;
    QTimer::singleShot(0, &w, [&] {
        if (auto *d = qobject_cast<LegacyEncodingDialog *>(QApplication::activeModalWidget())) {
            ++asked;
            // Otro cambio con el diálogo abierto no abre un segundo diálogo encima.
            write(QStringLiteral("u.txt"), "a\xF1o\n");
            w.m_stack->diskWatcher()->recheck();
            QCOMPARE(QApplication::activeModalWidget(), d);
            d->reject();
        }
    });
    w.m_stack->diskWatcher()->recheck();
    QCOMPARE(asked, 1);
    QVERIFY(w.m_stack->documentIo()->isModified());
    QVERIFY(w.isWindowModified());
    QVERIFY(!w.statusBar()->currentMessage().contains(QStringLiteral("recargado")));
    QCOMPARE(w.m_stack->activeEditor()->toPlainText(), QStringLiteral("uno\n"));
    w.m_stack->diskWatcher()->recheck();  // por ese mismo contenido ya se preguntó
    QCOMPARE(asked, 1);
}

void TestPlainText::legacyIsConverted_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("after");
    QTest::newRow("txt") << "l.txt" << QByteArray("espa\xF1" "a\r\n* b\r\n")
                         << QByteArray("espa\xC3\xB1" "a\r\n* b\r\n");
    QTest::newRow("md") << "l.md" << QByteArray("espa\xF1" "a\n") << QByteArray();
    QTest::newRow("html") << "l.html" << QByteArray("<meta charset=latin1><p>\xF1")
                          << QByteArray("<meta charset=utf-8><p>\xC3\xB1");
}

void TestPlainText::legacyIsConverted()
{
    QFETCH(QString, name);
    QFETCH(QByteArray, before);
    QFETCH(QByteArray, after);
    AppSettings::setLanguage(QStringLiteral("es"));
    const QString path = write(name, before);
    MainWindow w;
    w.show();
    QString sample;
    QTimer::singleShot(0, &w, [&sample] {
        if (auto *d = qobject_cast<LegacyEncodingDialog *>(QApplication::activeModalWidget())) {
            sample = d->findChild<QPlainTextEdit *>()->toPlainText();
            d->accept();
        }
    });
    w.openPathInTab(path);
    QVERIFY(sample.contains(QStringLiteral("ñ")));
    QCOMPARE(w.m_stack->documentIo()->currentFile(), path);
    QVERIFY(w.m_stack->documentIo()->isModified());
    QVERIFY(w.isWindowModified());
    QCOMPARE(read(path), before);  // nada cambia hasta guardar
    QVERIFY(w.m_stack->file()->save());
    QVERIFY(!w.m_stack->documentIo()->isModified());
    if (after.isEmpty())  // Markdown: el final de línea es el del sistema
        QVERIFY(read(path).startsWith("espa\xC3\xB1" "a"));
    else
        QCOMPARE(read(path), after);
}

void TestPlainText::legacyDeclinedLeavesEverything()
{
    const QByteArray latin1 = "espa\xF1" "a\n";
    const QString path = write(QStringLiteral("no.txt"), latin1);
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("previo.md"), "previo\n"));
    bool asked = false;
    QTimer::singleShot(0, &w, [&asked] {
        if (auto *d = qobject_cast<LegacyEncodingDialog *>(QApplication::activeModalWidget())) {
            asked = true;
            d->reject();
        }
    });
    w.openPathInTab(path);
    QVERIFY(asked);
    QCOMPARE(w.m_tabs->count(), 1);
    QCOMPARE(read(path), latin1);
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("previo"));
}

QTEST_MAIN(TestPlainText)
#include "tst_htmldocument.moc"
