#include <QtTest>

#include <QBuffer>
#include <QByteArray>
#include <QDir>
#include <QTemporaryDir>

#include <private/qzipwriter_p.h>

#include "epubimport.h"
#include "markdownrender.h"

// Pruebas de la importación de EPUB (mdimport): parseo puro de container.xml y del
// OPF (lomo), y la conversión completa de un .epub construido en memoria.
class TestEpubImport : public QObject
{
    Q_OBJECT
private slots:
    void opfPathFromContainer();
    void spineHrefsInOrderXhtmlOnly();
    void convertsEpubToMarkdownInSpineOrder();
    void extractsImages();
    void linksBetweenChaptersJump();
    void everyLinkedPlaceGetsItsAnchor();
    void codeStaysClean();
    void imagesInsideSvgAreExtracted();
    void readsZipsOfAnySystem();
    void hugeTextIsRejected();
    void declaredSizeIsNotTrusted();
    void brokenZipsAreHarmless();

private:
    static QByteArray container()
    {
        return "<?xml version=\"1.0\"?>\n"
               "<container version=\"1.0\" "
               "xmlns=\"urn:oasis:names:tc:opendocument:xmlns:container\">\n"
               "  <rootfiles>\n"
               "    <rootfile full-path=\"OEBPS/content.opf\" "
               "media-type=\"application/oebps-package+xml\"/>\n"
               "  </rootfiles>\n</container>\n";
    }
    static QByteArray opf()
    {
        return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
               "<package xmlns=\"http://www.idpf.org/2007/opf\" version=\"3.0\" "
               "unique-identifier=\"id\">\n"
               "  <manifest>\n"
               "    <item id=\"c1\" href=\"ch1.xhtml\" media-type=\"application/xhtml+xml\"/>\n"
               "    <item id=\"css\" href=\"style.css\" media-type=\"text/css\"/>\n"
               "    <item id=\"c2\" href=\"ch2.xhtml\" media-type=\"application/xhtml+xml\"/>\n"
               "  </manifest>\n"
               "  <spine>\n"
               "    <itemref idref=\"c1\"/>\n"
               "    <itemref idref=\"c2\"/>\n"
               "  </spine>\n</package>\n";
    }
    static QByteArray zipOf(const QList<std::pair<QString, QByteArray>> &files)
    {
        QByteArray out;
        QBuffer buf(&out);
        buf.open(QIODevice::WriteOnly);
        QZipWriter zip(&buf);
        zip.addFile(QStringLiteral("META-INF/container.xml"), container());
        zip.addFile(QStringLiteral("OEBPS/content.opf"), opf());
        for (const auto &[name, data] : files)
            zip.addFile(name, data);
        zip.close();
        return out;
    }
    static QByteArray chapter(const QString &heading, const QString &strong)
    {
        const QString xhtml =
            QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                           "<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>x"
                           "</title></head><body><h1>%1</h1><p>Texto <strong>%2</strong>."
                           "</p></body></html>")
                .arg(heading, strong);
        return xhtml.toUtf8();
    }
    // Construye un .epub mínimo en memoria.
    static QByteArray buildEpub()
    {
        QByteArray out;
        QBuffer buf(&out);
        buf.open(QIODevice::WriteOnly);
        QZipWriter zip(&buf);
        zip.setCompressionPolicy(QZipWriter::NeverCompress);
        zip.addFile(QStringLiteral("mimetype"), QByteArray("application/epub+zip"));
        zip.setCompressionPolicy(QZipWriter::AutoCompress);
        zip.addFile(QStringLiteral("META-INF/container.xml"), container());
        zip.addFile(QStringLiteral("OEBPS/content.opf"), opf());
        zip.addFile(QStringLiteral("OEBPS/ch1.xhtml"),
                    chapter(QStringLiteral("Capítulo uno"), QStringLiteral("uno")));
        zip.addFile(QStringLiteral("OEBPS/ch2.xhtml"),
                    chapter(QStringLiteral("Capítulo dos"), QStringLiteral("dos")));
        zip.addFile(QStringLiteral("OEBPS/style.css"), QByteArray("body{}"));
        zip.close();
        buf.close();
        return out;
    }
};

void TestEpubImport::opfPathFromContainer()
{
    QCOMPARE(mdimport::epubOpfPath(container()), QStringLiteral("OEBPS/content.opf"));
    QVERIFY(mdimport::epubOpfPath("<container/>").isEmpty());
}

void TestEpubImport::spineHrefsInOrderXhtmlOnly()
{
    // En orden de lomo (c1, c2), y el CSS del manifiesto queda fuera.
    const QStringList hrefs = mdimport::epubSpineHrefs(opf());
    QCOMPARE(hrefs, QStringList({QStringLiteral("ch1.xhtml"), QStringLiteral("ch2.xhtml")}));
}

void TestEpubImport::convertsEpubToMarkdownInSpineOrder()
{
    const QString md = mdimport::epubToMarkdown(buildEpub());
    QVERIFY2(md.contains(QStringLiteral("# Capítulo uno")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("# Capítulo dos")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("**uno**")), qPrintable(md));
    // Orden de lectura respetado.
    QVERIFY(md.indexOf(QStringLiteral("uno")) < md.indexOf(QStringLiteral("dos")));
    // Un .epub inválido (bytes basura) no revienta: devuelve vacío.
    QVERIFY(mdimport::epubToMarkdown(QByteArray("no soy un zip")).isEmpty());
}

void TestEpubImport::extractsImages()
{
    QTemporaryDir tmp;
    const QString dir = tmp.filePath(QStringLiteral("Mi libro-media"));
    const QByteArray epub = zipOf({
        {QStringLiteral("OEBPS/ch1.xhtml"),
         "<html><body><p><img src=\"img/mi%20foto.png\" alt=\"uno\"/></p>"
         "<p><img src=\"../img/mi%20foto.png\" alt=\"dos\"/></p>"
         "<p><img src=\"../../../orden.sh\" alt=\"tres\"/></p><p><img src=\"no.png\" alt=\"x\"/></p></body></html>"},
        {QStringLiteral("OEBPS/img/mi foto.png"), "UNO"},
        {QStringLiteral("img/mi foto.png"), "DOS"},
        {QStringLiteral("../../orden.sh"), "MALO"}});
    mdimport::EpubReport report;
    const QString md = mdimport::epubToMarkdown(epub, dir, &report);
    QVERIFY2(md.contains(QStringLiteral("![uno](<%1/mi foto.png>)").arg(mdrender::encodedPath(dir))), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("![dos](<%1/mi foto-2.png>)").arg(mdrender::encodedPath(dir))), qPrintable(md));
    QFile second(dir + QStringLiteral("/mi foto-2.png"));
    QVERIFY(second.open(QIODevice::ReadOnly));
    QCOMPARE(second.readAll(), QByteArray("DOS"));
    QCOMPARE(QDir(dir).entryList(QDir::Files).size(), 2);  // nada que no sea una imagen
    QCOMPARE(QDir(tmp.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size(), 1);
    QCOMPARE(report.images, 2);
    QCOMPARE(report.lostImages, 2);
}

void TestEpubImport::linksBetweenChaptersJump()
{
    const QByteArray epub = zipOf({
        {QStringLiteral("OEBPS/ch1.xhtml"),
         "<html><body><h1 id=\"s1\">Uno</h1><p><a href=\"ch2.xhtml#s1\">ir</a> <a href=\"ch2.xhtml\">cap</a> "
         "<a href=\"http://x.es/#s1\">web</a></p></body></html>"},
        {QStringLiteral("OEBPS/ch2.xhtml"),
         "<html><body><p>Antes</p><h2 id=\"s1\">Dos</h2><p><a href=\"#s1\">aquí</a></p></body></html>"}});
    const QString md = mdimport::epubToMarkdown(epub);
    QVERIFY2(md.contains(QStringLiteral("# Uno\n")), qPrintable(md));  // nadie enlaza a ese
    QVERIFY2(md.contains(QStringLiteral("[ir](#c2-s1) [cap](#c2) [web](http://x.es/#s1)")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("<a id=\"c2\"></a>Antes")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("## <a id=\"c2-s1\"></a>Dos")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("[aquí](#c2-s1)")), qPrintable(md));
}

// Qt olvida el `id` de algunas etiquetas, o lo deja al final del párrafo de antes.
void TestEpubImport::everyLinkedPlaceGetsItsAnchor()
{
    const QByteArray epub = zipOf({{QStringLiteral("OEBPS/ch1.xhtml"),
         "<html><body><p><a href=\"#n1\">1</a><a href=\"#n2\">2</a><a href=\"#t\">t</a><a href=\"#l\">l</a>"
         "<a href=\"#h\">h</a><a href=\"#i\">i</a><a href=\"#f\">f</a><a href=\"#no\">no</a></p><hr/>\n"
         "<aside id=\"n1\">\n<p><a href=\"#no\">x</a> Nota uno.</p>\n</aside>\n<aside id=\"n2\">\n<p>Nota dos.</p>\n</aside>\n"
         "<table id=\"t\"><tr><td>Celda</td><td id=\"i\"><img src=\"a.png\" alt=\"v\"/></td></tr></table>"
         "<ul id=\"l\"><li>Punto</li></ul><a id=\"h\"></a><h2>Tema</h2><p>Fin</p><div id=\"f\"></div></body></html>"}});
    const QString md = mdimport::epubToMarkdown(epub);
    for (const char *expected : {"<a id=\"c1-n1\"></a>[x](#c1-no) Nota uno", "<a id=\"c1-n2\"></a>Nota dos",
                                 "|<a id=\"c1-t\"></a>Celda|<a id=\"c1-i\"></a>![v]",
                                 "- <a id=\"c1-l\"></a>Punto", "## <a id=\"c1-h\"></a>Tema",
                                 "<a id=\"c1-f\"></a>Fin"})
        QVERIFY2(md.contains(QLatin1String(expected)), qPrintable(md));
    QVERIFY2(md.count(QStringLiteral("<a id=")) == 7, qPrintable(md));
}

void TestEpubImport::codeStaysClean()
{
    // Pandoc pone en cada línea un enlace vacío a sí misma, y colorea con negrita.
    const QByteArray epub = zipOf({
        {QStringLiteral("OEBPS/ch1.xhtml"),
         "<html><body><p>Antes <a href=\"#lst\">código</a> <a href=\"#k\">k</a> <a href=\"ch2.xhtml\">dos</a></p><div id=\"lst\"><pre><code>"
         "<span id=\"cb1-1\"><a href=\"#cb1-1\" tabindex=\"-1\"></a><span style=\"font-weight:bold\">def</span> f():</span>\n"
         "<span id=\"cb1-2\"><a href=\"#cb1-2\"></a>    <i id=\"k\">return</i> 1</span>\n\nf()</code></pre></div>"
         "<p>Tras <a href=\"#m\">m</a> <code>uno<b id=\"m\">dos</b></code></p></body></html>"},
        {QStringLiteral("OEBPS/ch2.xhtml"), "<html><body><pre>uno\ndos</pre><p>x</p></body></html>"}});
    const QString md = mdimport::epubToMarkdown(epub);
    QVERIFY2(md.contains(QStringLiteral("<a id=\"c1-lst\"></a><a id=\"c1-k\"></a>\n\n```\ndef f():\n    return 1\n\nf()\n```\n")),
             qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("<a id=\"c1-m\"></a>`uno")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("<a id=\"c2\"></a>\n\n```\nuno\ndos\n```\n")), qPrintable(md));
}

void TestEpubImport::imagesInsideSvgAreExtracted()
{
    QTemporaryDir tmp;
    const QByteArray epub = zipOf({
        {QStringLiteral("OEBPS/ch1.xhtml"),
         "<html xmlns:xlink=\"http://www.w3.org/1999/xlink\"><body><svg viewBox=\"0 0 8 8\">"
         "<image width=\"8\" height=\"8\" xlink:href=\"cover.jpg\"/></svg>"
         "<svg><image href=\"falta.jpg\"></image></svg><p>Texto</p></body></html>"},
        {QStringLiteral("OEBPS/cover.jpg"), "JPG"}});
    mdimport::EpubReport report;
    const QString md = mdimport::epubToMarkdown(epub, tmp.filePath(QStringLiteral("m")), &report);
    QCOMPARE(report.images, 1);
    QCOMPARE(report.lostImages, 1);
    QVERIFY2(md.contains(QStringLiteral("m/cover.jpg)")), qPrintable(md));
}

// De un ZIP hecho en un sistema que no conoce, Qt no da ni los nombres.
void TestEpubImport::readsZipsOfAnySystem()
{
    QByteArray epub = buildEpub();
    const QString expected = mdimport::epubToMarkdown(epub);
    for (qsizetype at = epub.indexOf("PK\x01\x02"); at >= 0; at = epub.indexOf("PK\x01\x02", at + 1))
        epub[at + 5] = 19;  // macOS
    QCOMPARE(mdimport::epubToMarkdown(epub), expected);
}

void TestEpubImport::hugeTextIsRejected()
{
    mdimport::EpubReport report;
    const QByteArray epub = zipOf({{QStringLiteral("OEBPS/ch1.xhtml"), QByteArray(40 * 1024 * 1024, ' ')}});
    QVERIFY(epub.size() < 1024 * 1024);
    QVERIFY(mdimport::epubToMarkdown(epub, QString(), &report).isEmpty());
    QVERIFY(report.tooBig);
}

// El tamaño que declara el ZIP lo escribe quien lo hace.
void TestEpubImport::declaredSizeIsNotTrusted()
{
    const auto declare = [](QByteArray zip, const char *name, char size) {
        const auto set = [&zip, size](qsizetype at) {
            zip[at] = size;
            zip[at + 1] = zip[at + 2] = zip[at + 3] = 0;
        };
        const qsizetype local = zip.indexOf(name);
        set(local - 30 + 22);
        set(zip.lastIndexOf(name) - 46 + 24);
        return zip;
    };
    mdimport::EpubReport report;
    const QByteArray bomb = declare(
        zipOf({{QStringLiteral("OEBPS/ch1.xhtml"), QByteArray(200 * 1024 * 1024, ' ')}}),
        "OEBPS/ch1.xhtml", 100);
    QVERIFY(mdimport::epubToMarkdown(bomb, QString(), &report).isEmpty());
    QVERIFY(report.tooBig);

    // Una imagen de más no impide leer el libro.
    const QByteArray image = declare(
        zipOf({{QStringLiteral("OEBPS/ch1.xhtml"), "<body><p>hola <img src=\"g.png\"/></p></body>"},
               {QStringLiteral("OEBPS/g.png"), QByteArray(80 * 1024 * 1024, ' ')}}),
        "OEBPS/g.png", 100);
    QTemporaryDir dir;
    QVERIFY(mdimport::epubToMarkdown(image, dir.path(), &report).contains(QStringLiteral("hola")));
    QCOMPARE(report.lostImages, 1);
    QVERIFY(!report.tooBig);

    // Ni el que declara de más: lo que cuenta es lo que hay.
    const QByteArray good = buildEpub();
    QCOMPARE(mdimport::epubToMarkdown(declare(good, "OEBPS/ch1.xhtml", 1)),
             mdimport::epubToMarkdown(good));
}

void TestEpubImport::brokenZipsAreHarmless()
{
    const QByteArray good = buildEpub();
    for (qsizetype size = 0; size < good.size(); size += 7)
        QVERIFY(mdimport::epubToMarkdown(good.first(size)).isEmpty());
    // Con cada byte cambiado, lo que sea menos salirse de los datos.
    for (qsizetype at = 0; at < good.size(); ++at) {
        QByteArray bad = good;
        bad[at] = char(0xff);
        mdimport::epubToMarkdown(bad);
    }
}

QTEST_MAIN(TestEpubImport)
#include "tst_epubimport.moc"
