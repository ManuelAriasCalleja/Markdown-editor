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
    void dense_data();
    void dense();
    void decimalSize_data();
    void decimalSize();
    void sizeUnits_data();
    void sizeUnits();
    void tailIsIgnored();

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
    QCOMPARE(center(QStringLiteral("<?xml version='1.1'?>\n") + blue), QColor(Qt::blue));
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

void TestSvgImage::dense_data()
{
    // Lo que tarda un trazo no lo dice el número de elementos: con estos se paraba la ventana.
    QTest::addColumn<QString>("body");
    QTest::addColumn<bool>("drawn");
    const auto points = [](int count, double height) {
        QString text;
        quint32 x = 7;
        for (int i = 0; i < count; ++i) {
            x = x * 1664525 + 1013904223;
            const double y = 5 + height * (double(x >> 16) / 65536 - 0.5);
            text += QStringLiteral("%1,%2 ").arg(10.0 * i / count).arg(y);
        }
        return text;
    };
    const QString line = QStringLiteral("<polyline fill='none' stroke='red' stroke-width='%1' "
                                        "%2 points='%3'/>");
    const QString round = QStringLiteral("stroke-dasharray='.01 .01' stroke-linecap='round'");
    QTest::newRow("gráfica") << line.arg(QStringLiteral(".05"), QString(), points(5000, .3)) << true;
    QTest::newRow("gráfica a trazos")
        << line.arg(QStringLiteral(".05"), QStringLiteral("stroke-dasharray='.04 .02'"),
                    points(1000, .3)) << true;
    QTest::newRow("cruzada") << line.arg(QStringLiteral(".05"), QString(), points(5000, 10)) << false;
    QTest::newRow("puntos") << line.arg(QStringLiteral("1"), round, points(300, 10)) << false;
    QTest::newRow("puntos por estilo")
        << QStringLiteral("<style>g .p{stroke-dasharray:.01 .01;stroke-linecap:round}</style>")
               + line.arg(QStringLiteral("1"), QStringLiteral("class='p'"), points(300, 10)) << false;
    QTest::newRow("puntos del grupo")
        << QStringLiteral("<g %1>").arg(round)
               + line.arg(QStringLiteral("1"), QString(), points(300, 10)) + QStringLiteral("</g>")
        << false;
    QTest::newRow("puntos de quien lo repite")
        << QStringLiteral("<defs><path id='a' d='M%1'/></defs><use xlink:href='#a' stroke='red' %2/>")
               .arg(points(300, 10), round) << false;
    QTest::newRow("agrandado al repetirlo")
        << QStringLiteral("<defs><g id='a' transform='scale(.001)'>")
               + line.arg(QStringLiteral(".05"), QString(), points(5000, 10))
               + QStringLiteral("</g></defs><use xlink:href='#a' transform='scale(1000)'/>") << false;
    const QString rect = QStringLiteral("<rect width='.01' height='.01'/>");
    QString rules;
    for (int i = 0; i < 10000; ++i)
        rules += QStringLiteral(".c%1{fill:red}").arg(i);
    QTest::newRow("reglas de CSS")
        << QStringLiteral("<style>%1</style>").arg(rules) + rect.repeated(10000) << false;
    const QString text = QStringLiteral("<text y='4' font-size='4' fill='none' stroke='red' "
                                        "stroke-width='%1' %2>MWMWgggg</text>");
    QTest::newRow("texto a puntos")
        << text.arg(QStringLiteral("5"), QStringLiteral("stroke-dasharray='.05' stroke-linecap='round'"))
        << false;
    QTest::newRow("texto a puntos de quien lo repite")
        << QStringLiteral("<defs><text id='a' y='4'>MWMWgggg</text></defs><use xlink:href='#a' "
                          "font-size='4' stroke='red' stroke-width='5' stroke-dasharray='.05' "
                          "stroke-linecap='round'/>") << false;
    QTest::newRow("textos a puntos del grupo")
        << QStringLiteral("<g stroke='red' stroke-width='5' stroke-dasharray='.05'>")
               + QStringLiteral("<text y='4'><tspan font-size='4'>MWMWgggg</tspan></text>").repeated(30)
               + QStringLiteral("</g>") << false;
    QTest::newRow("título con contorno") << text.arg(QStringLiteral("2"), QString()) << true;
    QTest::newRow("rótulos con contorno")
        << QStringLiteral("<text y='4' font-size='.15' stroke='white' stroke-width='3'>Madrid Norte"
                          "</text>").repeated(2000) << true;
    // Un `marker:none` con un filtro al lado no dibuja marcas.
    QTest::newRow("sin marcas")
        << QStringLiteral("<filter id='f'>%1</filter><path style='marker:none;filter:url(#f)' d='M%2'/>")
               .arg(QStringLiteral("<feOffset/>").repeated(40), points(3000, .3)) << true;
    // Qt no aplica los recortes: matplotlib pone uno, del tamaño de la gráfica, en cada figura.
    const QString clip = QStringLiteral("<clipPath id='p'>%1</clipPath>");
    const QString area = QStringLiteral("<defs>%1</defs>").arg(clip.arg(QStringLiteral("<rect width='10' height='10'/>")));
    const QString bar = QStringLiteral("<path d='M1 1h.1v.1z' %1/>");
    for (const char *cut : {"clip-path='url(#p)'", "style='fill:red;clip-path:url(#p)'"})
        QTest::addRow("figuras con %s", cut) << area + bar.arg(QLatin1String(cut)).repeated(2000) << true;
    QTest::newRow("figuras recortadas por una hoja de estilo")
        << QStringLiteral("<style>.a{clip-path:url(#p)}</style>") + area
               + bar.arg(QStringLiteral("class='a'")).repeated(2000) << true;
    // Y el contenido de un recorte que no está en unas `defs` lo dibuja donde está.
    QTest::newRow("contenido de un recorte")
        << clip.arg(line.arg(QStringLiteral("1"), round, points(300, 10))) << false;
    // Con cada declaración se volvían a leer todas las de delante.
    for (const char *start : {"", "a:\""})
        QTest::addRow("miles de estilos tras «%s»", start)
            << QStringLiteral("<rect width='9' height='9' style='%1'/>")
                   .arg(QLatin1String(start) + QStringLiteral("a:1;").repeated(80000)) << true;
    QFile red(m_red);
    QVERIFY(red.open(QIODevice::ReadOnly));
    const QByteArray png = red.readAll();
    QTest::newRow("filtros")
        << QStringLiteral("<filter id='f'><feGaussianBlur stdDeviation='1'/></filter>")
               + QStringLiteral("<rect width='10' height='10' filter='url(#f)'/>").repeated(1000)
        << false;
    // Lo que cuesta un filtro es la zona que rehace, no el dibujo entero.
    const QString blur = QStringLiteral("<filter id='f' %1><feGaussianBlur stdDeviation='.1'/></filter>");
    const QString dot = QStringLiteral("<rect width='.1' height='.1' %1/>");
    const QString use = QStringLiteral("filter='url(#f)'");
    const auto many = [&blur](const QString &body, const char *zone = "") {
        return blur.arg(QLatin1String(zone)) + body.repeated(500);
    };
    QTest::newRow("filtros pequeños") << many(dot.arg(use)) << true;
    QTest::newRow("filtro de un grupo pequeño")  // los degradados de matplotlib
        << many(QStringLiteral("<g %1><g transform='translate(5 5)'>%2</g></g>").arg(use, dot.arg(QString())))
        << true;
    QTest::newRow("filtro de un <use>")
        << QStringLiteral("<defs><path id='a' d='M1 1h.1v.1z'/></defs>")
               + many(QStringLiteral("<use xlink:href='#a' %1/>").arg(use)) << true;
    QTest::newRow("filtro de lo que no se dibuja")
        << many(QStringLiteral("<g style='display:none'><rect width='10' height='10' %1/></g>").arg(use))
        << true;
    QTest::newRow("filtro de un grupo disperso")
        << many(QStringLiteral("<g %1>%2<g transform='translate(9 9)'>%2</g></g>").arg(use, dot.arg(QString())))
        << false;
    QTest::newRow("filtro de un texto") << many(QStringLiteral("<text y='4' %1>a</text>").arg(use)) << false;
    // Una caja con sombra y su rótulo, como las de los diagramas.
    const QString image = QStringLiteral("<image width='.1' height='.1' xlink:href='data:image/png;base64,%1'/>")
                              .arg(QString::fromLatin1(png.toBase64()));
    const QString label = QStringLiteral("<g %1>%2<text x='%3' y='.1' font-size='.1'><tspan>Caja</tspan></text></g>");
    QTest::newRow("filtro de un grupo con un rótulo") << many(label.arg(use, image, QStringLiteral("0"))) << true;
    QTest::newRow("filtro de un grupo con un rótulo lejos")
        << many(QStringLiteral("<g %1>%2<text x='9' y='9' font-size='.1'>Caja</text></g>").arg(use, image)) << false;
    QTest::newRow("filtro de un grupo con un texto vacío lejos")
        << many(QStringLiteral("<g %1>%2<text x='9' y='9' font-size='.1'></text></g>").arg(use, image)) << false;
    // Por encima de 256 MB, Qt no aplica la máscara.
    for (const int side : {95, 110})
        QTest::addRow("máscaras de imágenes de %d", side)
            << QStringLiteral("<mask id='m'><rect width='1' height='1'/></mask>")
                   + QString(image).replace(QLatin1String("'.1'"), QStringLiteral("'%1'").arg(side))
                         .replace(QLatin1String("<image"), QLatin1String("<image mask='url(#m)'")).repeated(4)
            << (side == 110);
    QTest::newRow("filtro de un rótulo que no se sabe dónde está")
        << many(label.arg(use, image, QStringLiteral("9em"))) << false;
    // A partir de cierto tamaño Qt no aplica el filtro; hasta ahí, lo hace entero aunque no se vea.
    for (const int side : {95, 200})
        QTest::addRow("filtro de una imagen de %d", side)
            << blur.arg(QStringLiteral("width='100%' height='100%'"))
                   + QString(image).replace(QLatin1String("'.1'"), QStringLiteral("'%1'").arg(side))
                         .replace(QLatin1String("<image"), QLatin1String("<image ") + use)
            << (side == 200);
    QTest::newRow("filtro de una imagen grande")
        << many(QString(image).replace(QLatin1String("'.1'"), QLatin1String("'10'"))
                    .replace(QLatin1String("<image"), QLatin1String("<image ") + use)) << false;
    // Un relleno fuera del dibujo no cuesta nada, si es seguro que está fuera.
    const QString dense = QStringLiteral("<g %1><path d='M%2'/></g>").arg(QStringLiteral("%1"), points(5000, 10));
    const QString away = QStringLiteral("transform='translate(20 -30) rotate(5)'");
    QTest::newRow("relleno a la vista") << dense.arg(QString()) << false;
    QTest::newRow("relleno fuera") << dense.arg(away + QStringLiteral(" style='text-transform:none'")) << true;
    QTest::newRow("relleno que trae un estilo")
        << dense.arg(away + QStringLiteral(" style='transform:translate(0,0)'")) << false;
    QTest::newRow("relleno con un giro mal escrito") << dense.arg(QStringLiteral("transform='translate(20 x)'")) << false;
    QTest::newRow("relleno que trae una animación")
        << dense.arg(away) + QStringLiteral("<rect width='1' height='1'><animate/></rect>") << false;
    QTest::newRow("relleno fuera, con filtro")
        << blur.arg(QString()) + dense.arg(away + QLatin1Char(' ') + use) << false;
    QTest::newRow("relleno fuera, con máscara")
        << QStringLiteral("<mask id='m'><rect width='1' height='1'/></mask>")
               + dense.arg(away + QStringLiteral(" mask='url(#m)'")) << false;
    // Con una máscara, Qt rehace entero lo que ocupa el elemento, aunque ella sea más pequeña.
    const QString mask = QStringLiteral("<mask id='m'><rect width='1' height='1' fill='white'/></mask>");
    const QString masked = QStringLiteral("mask='url(#m)'");
    const QString square = QStringLiteral("<rect width='10' height='10' %1/>");
    QTest::newRow("máscaras") << mask + square.arg(masked).repeated(300) << false;
    QTest::newRow("máscaras en un style")
        << mask + square.arg(QStringLiteral("style='mask:url(#m)'")).repeated(300) << false;
    QTest::newRow("máscaras de una hoja de estilo")
        << QStringLiteral("<style>.a{mask:url(#m)}</style>") + mask
               + square.arg(QStringLiteral("class='a'")).repeated(300) << false;
    QTest::newRow("máscaras de letras enormes")
        << mask + QStringLiteral("<text y='9' font-size='70' %1>a</text>").arg(masked).repeated(300) << false;
    // Girado, lo que rehace es el rectángulo que lo contiene.
    const QString thin = QStringLiteral("<rect width='.02' height='20' %1 %2/>");
    const QString turn = QStringLiteral("transform='rotate(45)'");
    const QString shift = QStringLiteral("<filter id='f'><feOffset/></filter>");
    QTest::newRow("máscaras de líneas") << mask + thin.arg(masked, QString()).repeated(300) << true;
    QTest::newRow("máscaras de líneas giradas") << mask + thin.arg(masked, turn).repeated(300) << false;
    QTest::newRow("filtros de líneas") << shift + thin.arg(use, QString()).repeated(300) << true;
    QTest::newRow("filtros de líneas giradas") << shift + thin.arg(use, turn).repeated(300) << false;
    QTest::newRow("máscaras pequeñas") << mask + dot.arg(masked).repeated(300) << true;
    QTest::newRow("máscaras que no existen") << square.arg(masked).repeated(300) << true;
    QTest::newRow("filtro con su zona")
        << many(dot.arg(use), "width='10000%' height='10000%'") << false;
    QTest::newRow("filtro con su zona en unidades")
        << many(dot.arg(use), "filterUnits='userSpaceOnUse' width='10' height='10'") << false;
    QTest::newRow("filtro de un trazo grueso")
        << many(dot.arg(use + QStringLiteral(" stroke='red' stroke-width='9'"))) << false;
    QTest::newRow("filtro de una clase")
        << QStringLiteral("<style>.a{filter:url(#f)}</style>")
               + many(QStringLiteral("<rect width='10' height='10' class='a'/>")) << false;

    // Una regla que Qt no aplica a ese elemento no lo abarata.
    for (const char *css : {"@media print{.y{%1}}", ".no .y{%1}", ".y{x:'%1'}"})
        for (const char *cheap : {"display:none", "filter:none", "filter:url(#g)"})
            QTest::addRow("filtro con %s, %s", css, cheap)
                << QStringLiteral("<style>%1</style><filter id='g'><feOffset/></filter>")
                           .arg(QString::fromLatin1(css).arg(QLatin1String(cheap)))
                       + many(QStringLiteral("<rect width='10' height='10' class='y' %1/>").arg(use))
                << false;
    QTest::newRow("trazo con una regla de otro")
        << QStringLiteral("<style>.no .y{display:none}</style><path class='y' stroke='red' "
                          "stroke-dasharray='.0005' stroke-linecap='round' d='M0 0L10 10L0 10L10 0L0 9'/>")
        << false;
    QTest::newRow("trazo que no quita una regla de otro")
        << QStringLiteral("<style>.no .y{stroke:none}</style><path class='y' stroke='red' "
                          "stroke-dasharray='.0005' stroke-linecap='round' d='M0 0L10 10L0 10L10 0L0 9'/>")
        << false;
    // Solo abarata la hoja que Qt aplica: delante del elemento, de CSS y bien escrita. Y los atributos del
    // propio elemento mandan sobre ella.
    const QString slow = QStringLiteral("<g stroke='red' stroke-dasharray='.0005' stroke-linecap='round'>"
                                        "<path class='y' %1 d='M0 0L10 10L0 10L10 0L0 9'/></g>");
    const QString plain = slow.arg(QString());
    const QString none = QStringLiteral("<style%1>%2.y{stroke:none}</style>");
    QTest::newRow("trazo que quita una regla")
        << none.arg(QStringLiteral(" type='text/css'"), QStringLiteral("g > .b, .d{fill:#fff} .c{}")) + plain
        << true;
    QTest::newRow("trazo que quita una hoja de detrás") << plain + none.arg(QString(), QString()) << false;
    QTest::newRow("trazo que quita una hoja de otro tipo")
        << none.arg(QStringLiteral(" type='text/x'"), QString()) + plain << false;
    QTest::newRow("trazo con una regla sin cerrar") << QStringLiteral("<style>.y{stroke:none</style>") + plain << false;
    for (const char *broken : {"$%{}", ".1b{fill:red}", ".b,{fill:red}", ".b{x;fill:red}"})
        QTest::addRow("trazo con una regla detrás de %s", broken)
            << none.arg(QString(), QLatin1String(broken)) + plain << false;
    QTest::newRow("trazo de un atributo que no quita una regla")
        << none.arg(QString(), QString()) + slow.arg(QStringLiteral("stroke='red'")) << false;
    QTest::newRow("filtro detrás de algo mal escrito")
        << many(QStringLiteral("<rect width='10' height='10' %1 style='!;display:none'/>").arg(use)) << false;
    QTest::newRow("filtro de lo que no se dibuja, con más estilos")
        << many(QStringLiteral("<rect width='10' height='10' %1 style=\"fill:rgb(1,2,3);stroke:#123;"
                               "font-family:'A B';display:none\"/>").arg(use)) << true;
    QTest::newRow("filtro de un grupo con algo que no se dibuja")
        << many(QStringLiteral("<g %1>%2<rect width='10' height='10' display='none'/></g>")
                    .arg(use, dot.arg(QString()))) << false;
    QTest::newRow("filtro con su zona en pulgadas")
        << many(dot.arg(use), "filterUnits='userSpaceOnUse' width='.1in' height='.1in'") << false;
    QTest::newRow("filtro con la zona de todo el dibujo")
        << many(dot.arg(use), "filterUnits='userSpaceOnUse'") << false;
    QTest::newRow("filtro con un comentario")
        << many(QStringLiteral("<rect width='10' height='10' %1 style='/*;display:none;filter:none;*/'/>").arg(use))
        << false;
    const QString small = QStringLiteral("<defs><path id='a' d='M0 0h.1v.1z'/></defs>");
    QTest::newRow("filtro de varios <use> separados")
        << small + many(QStringLiteral("<g %1><use xlink:href='#a'/><use xlink:href='#a' x='9.8' y='9.8'/></g>")
                            .arg(use)) << false;
    QTest::newRow("filtro de un <use> con trazo")
        << small + many(QStringLiteral("<use %1 xlink:href='#a' stroke='red' stroke-width='9'/>").arg(use))
        << false;
    QTest::newRow("filtro de un <use> grande")
        << QStringLiteral("<defs><path id='a' d='M0 0h10v10z'/></defs>")
               + many(QStringLiteral("<use %1 xlink:href='#a'/>").arg(use)) << false;
    for (const char *d : {"M5 5A4.9 4.9 0 1 1 5.01 5z", "M9.9 5A4.9 4.9 0 1 0 9.9 5.01z",
                          "M5 5C5 5 -10 -10 5 5S5 5 5.01 5z", "M5 5Q-5 -5 5 5T5.01 5z"})
        QTest::addRow("filtro de %s", d)
            << many(QStringLiteral("<path d='%1' %2/>").arg(QLatin1String(d), use)) << false;
    QTest::newRow("filtro de arcos pequeños")
        << many(QStringLiteral("<path d='M5 5a.1 .1 0 1 1 .01 0z' %1/>").arg(use)) << true;
    QTest::newRow("filtro de un <rect> en centímetros")
        << many(QStringLiteral("<rect width='.28cm' height='2.8mm' %1/>").arg(use)) << false;
}

void TestSvgImage::dense()
{
    QFETCH(QString, body);
    QFETCH(bool, drawn);
    QElapsedTimer t;
    t.start();
    QCOMPARE(!mdsvg::render(svg(body), QSize(800, 800)).isNull(), drawn);
    QVERIFY(t.elapsed() < 5000);
}

void TestSvgImage::decimalSize_data()
{
    QTest::addColumn<QString>("attributes");
    QTest::addColumn<QSize>("size");
    QTest::newRow("menos de una unidad") << QStringLiteral("viewBox='0 0 .4 .2'") << QSize(400, 200);
    QTest::newRow("sin viewBox") << QStringLiteral("width='.4' height='.2'") << QSize(400, 200);
    QTest::newRow("en porcentaje")
        << QStringLiteral("width='100%' height='100%' viewBox='0 0 .4 .2'") << QSize(400, 200);
    QTest::newRow("unas pocas") << QStringLiteral("viewBox='0 0 1.4 .7'") << QSize(400, 200);
    QTest::newRow("sin nada") << QString() << QSize(400, 400);  // lo que ocupa el rectángulo
}

void TestSvgImage::decimalSize()
{
    QFETCH(QString, attributes);
    QFETCH(QSize, size);
    const QString text = QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' %1>"
                                        "<rect width='100' height='100' fill='red'/></svg>")
                             .arg(attributes);
    const QImage image = mdsvg::render(text, QSize(400, 400));
    QCOMPARE(image.size(), size);
    QCOMPARE(image.pixelColor(size.width() / 2, size.height() / 2), QColor(Qt::red));
}

void TestSvgImage::sizeUnits_data()
{
    QTest::addColumn<QString>("attributes");
    for (const char *size : {"48pt", "48px", "48", "4cm", "1em", "40ex", "50%"})
        for (const char *box : {"", "viewBox='0 0 24 24'", "viewBox='0 0 80 40'"})
            QTest::addRow("%s %s", size, box)
                << QStringLiteral("width='%1' height='%1' %2").arg(QLatin1String(size),
                                                                   QLatin1String(box));
}

void TestSvgImage::sizeUnits()
{
    // Del mismo tamaño y con el contenido en el mismo sitio que si lo dibuja Qt directamente.
    QFETCH(QString, attributes);
    const QString text = QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' %1>"
                                        "<rect x='2' y='2' width='18' height='12' fill='red'/></svg>")
                             .arg(attributes);
    const auto drawn = [](const QImage &image) {
        QRect rect;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(image.pixel(x, y)) > 127)
                    rect |= QRect(x, y, 1, 1);
        return rect;
    };
    const QImage expected = QImage::fromData(text.toUtf8(), "svg");
    const QImage image = mdsvg::image(text);
    QVERIFY(!drawn(expected).isEmpty());
    const auto near = [](const QPoint &a, const QPoint &b) { return (a - b).manhattanLength() <= 2; };
    QVERIFY(near(QPoint(image.width(), image.height()), QPoint(expected.width(), expected.height())));
    QVERIFY(near(drawn(image).topLeft(), drawn(expected).topLeft()));
    QVERIFY(near(drawn(image).bottomRight(), drawn(expected).bottomRight()));
}

void TestSvgImage::tailIsIgnored()
{
    const QString rect = svg(QStringLiteral("<rect width='10' height='10' fill='blue'/>"));
    QCOMPARE(center(rect + QStringLiteral("\n<?xml version='1.0'?>\n")), QColor(Qt::blue));
}

QTEST_MAIN(TestSvgImage)
#include "tst_svgimage.moc"
