#include <QtTest>

#include <QTemporaryDir>

#include "svgimage.h"

// El dibujo de un SVG ajeno: ni lee otros archivos ni se queda colgado.
class TestSvgImage : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void draws();
    void neverReadsOtherFiles_data();
    void neverReadsOtherFiles();
    void embeddedBitmaps();
    void explosive_data();
    void explosive();

private:
    static QString svg(const QString &body, const QString &before = QString());
    static QColor center(const QString &svg);
    QTemporaryDir m_dir;
    QString m_red;
    QString m_css;
};

QString TestSvgImage::svg(const QString &body, const QString &before)
{
    return before
           + QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' "
                            "xmlns:xlink='http://www.w3.org/1999/xlink' viewBox='0 0 10 10'>")
           + body + QStringLiteral("</svg>");
}

QColor TestSvgImage::center(const QString &svg)
{
    const QImage image = mdsvg::render(svg, QSize(100, 60));
    return image.isNull() ? QColor() : image.pixelColor(image.width() / 2, image.height() / 2);
}

void TestSvgImage::initTestCase()
{
    QImage red(9, 9, QImage::Format_RGB32);
    red.fill(Qt::red);
    m_red = m_dir.filePath(QStringLiteral("r.png"));
    QVERIFY(red.save(m_red));
    m_css = m_dir.filePath(QStringLiteral("r.css"));
    QFile css(m_css);
    QVERIFY(css.open(QIODevice::WriteOnly) && css.write("rect{fill:red}") > 0);
}

void TestSvgImage::draws()
{
    const QString blue = svg(QStringLiteral(
        "<defs><g id='g'><rect width='10' height='10'/></g></defs><style>.a{fill:blue}</style>"
        "<use xlink:href='#g' class='a'/><!-- x -->"), QStringLiteral("<!DOCTYPE svg>\n"));
    QCOMPARE(mdsvg::render(blue, QSize(100, 60)).size(), QSize(60, 60));
    QCOMPARE(center(blue), QColor(Qt::blue));
    QVERIFY(mdsvg::render(QStringLiteral("<svg><rect"), QSize(9, 9)).isNull());
    QVERIFY(mdsvg::render(QString(), QSize(9, 9)).isNull());
    QVERIFY(mdsvg::render(blue, QSize()).isNull());
}

void TestSvgImage::neverReadsOtherFiles_data()
{
    QTest::addColumn<QString>("text");
    const QString image = QStringLiteral("<image width='10' height='10' %1='%2'/>");
    const QString rect = QStringLiteral("<rect width='10' height='10' fill='blue'/>");
    QTest::newRow("href") << svg(image.arg(QStringLiteral("href"), m_red));
    QTest::newRow("xlink") << svg(image.arg(QStringLiteral("xlink:href"), m_red));
    QTest::newRow("file") << svg(image.arg(QStringLiteral("href"), QStringLiteral("file://") + m_red));
    QTest::newRow("entidad en el valor")
        << svg(image.arg(QStringLiteral("href"), QStringLiteral("&e;")),
               QStringLiteral("<!DOCTYPE svg [<!ENTITY e '%1'>]>").arg(m_red));
    QTest::newRow("entidad con la etiqueta disfrazada")
        << svg(QStringLiteral("&e;"),
               QStringLiteral("<!DOCTYPE svg [<!ENTITY e \"<image width='10' height='10' "
                              "&#104;ref='%1'/>\">]>").arg(m_red));
    QTest::newRow("hoja de estilo")
        << svg(rect, QStringLiteral("<?xml-stylesheet type='text/css' href='%1'?>").arg(m_css));
    QTest::newRow("import")
        << svg(QStringLiteral("<style>@import url('%1');</style>").arg(m_css) + rect);
    const QString inner = svg(image.arg(QStringLiteral("href"), m_red));
    QTest::newRow("svg incrustado")
        << svg(image.arg(QStringLiteral("href"),
                         QStringLiteral("data:image/png;base64,")
                             + QString::fromLatin1(inner.toUtf8().toBase64())));
}

void TestSvgImage::neverReadsOtherFiles()
{
    QFETCH(QString, text);
    QVERIFY(center(text) != QColor(Qt::red));
}

void TestSvgImage::embeddedBitmaps()
{
    QFile png(m_red);
    QVERIFY(png.open(QIODevice::ReadOnly));
    QCOMPARE(center(svg(QStringLiteral("<image width='10' height='10' href='data:image/png;base64,%1'/>")
                            .arg(QString::fromLatin1(png.readAll().toBase64())))),
             QColor(Qt::red));
}

void TestSvgImage::explosive_data()
{
    QTest::addColumn<QString>("text");
    QString uses = QStringLiteral("<defs><g id='a0'><rect width='5' height='5'/></g>");
    for (int i = 1; i <= 9; ++i) {
        uses += QStringLiteral("<g id='a%1'>").arg(i);
        for (int k = 0; k < 10; ++k)
            uses += QStringLiteral("<use xlink:href='#a%1'/>").arg(i - 1);
        uses += QStringLiteral("</g>");
    }
    QTest::newRow("use") << svg(uses + QStringLiteral("</defs><use xlink:href='#a9'/>"));
    QTest::newRow("circular") << svg(QStringLiteral("<g id='a'><use xlink:href='#a'/></g>"));
    QTest::newRow("anidado") << svg(QStringLiteral("<g>").repeated(100000)
                                    + QStringLiteral("</g>").repeated(100000));
    const QString line = QStringLiteral("<polyline class='l' points='%1'%2/>")
                             .arg(QStringLiteral("1 1 ").repeated(20000));
    const QString marker = QStringLiteral("<marker id='m'>")
                           + QStringLiteral("<rect width='1' height='1'/>").repeated(500)
                           + QStringLiteral("</marker>");
    QTest::newRow("marcas") << svg(marker + line.arg(QStringLiteral(" marker-mid='url(#m)'")));
    QTest::newRow("marcas por estilo")
        << svg(marker + QStringLiteral("<style>.l{marker-mid:url(#m)}</style>") + line.arg(QString()));
}

void TestSvgImage::explosive()
{
    QFETCH(QString, text);
    QElapsedTimer t;
    t.start();
    QVERIFY(mdsvg::render(text, QSize(100, 100)).isNull());
    QVERIFY(t.elapsed() < 5000);
}

QTEST_MAIN(TestSvgImage)
#include "tst_svgimage.moc"
