#include <QtTest>

#include <QDir>
#include <QProcess>
#include <QTemporaryDir>

#include "pandocimport.h"

// Pruebas de la parte pura de la importación con Pandoc (mdimport): argumentos,
// patrón de ficheros y orden de instalación. La ejecución del proceso vive en
// MainWindow y no se prueba aquí (depende de que Pandoc esté instalado).
class TestPandocImport : public QObject
{
    Q_OBJECT
private slots:
    void argumentsConvertToGfmFromStdin();
    void argumentsExtractMediaWhenAsked();
    void mediaDirSitsNextToTheDocument();
    void repairsImgTagsIntoMarkdown();
    void repairsFillsEmptyAltText();
    void repairsAwkwardPathsWithAngleBrackets();
    void repairsLeaveOtherHtmlAlone();
    void htmlTableBecomesPipeTable();
    void htmlTableFlattensWhatMarkdownCannotHold();
    void htmlTableKeepsInlineFormatting();
    void htmlTableLeavesUnconvertibleTextAlone();
    void filePatternListsCommonFormats();
    void installCommandMentionsPandoc();
    void availabilityDoesNotCrash();
    void runsInASandbox();
    void includesAndRemoteFilesStayOut();
    void mediaDirIsNotShared();
    void repairsPathsPandocDoesNotWrap();
    void repairsUnpairedParentheses();
    void missingImagesAreReallyMissing();
    void findsImagesAsLatexDoes();
    void tellsWhichFileIsNeeded();
    void codeIsNotConverted();
    void inlineTagsBecomeMarkdown_data();
    void inlineTagsBecomeMarkdown();
    void htmlTableTextIsLiteral_data();
    void htmlTableTextIsLiteral();
    void htmlTableRowspanKeepsTheColumns();
};

void TestPandocImport::argumentsConvertToGfmFromStdin()
{
    const QStringList args = mdimport::pandocArguments(QStringLiteral("/ruta/doc.docx"));
    QVERIFY(args.contains(QStringLiteral("--to=gfm")));
    QVERIFY(args.contains(QStringLiteral("--wrap=none")));
    // Sin `--standalone`, Pandoc tira los metadatos del documento (el título).
    QVERIFY(args.contains(QStringLiteral("--standalone")));
    // Sin carpeta de medios no se pide extracción.
    QVERIFY(!args.filter(QStringLiteral("--extract-media")).size());
    // La ruta de entrada es el último argumento (Pandoc infiere el formato por ella).
    QCOMPARE(args.last(), QStringLiteral("/ruta/doc.docx"));
}

void TestPandocImport::argumentsExtractMediaWhenAsked()
{
    const QStringList args = mdimport::pandocArguments(QStringLiteral("/ruta/doc.docx"),
                                                       QStringLiteral("/ruta/doc-media"));
    // Un solo argumento con `=`: así la ruta con espacios viaja entera (QProcess no
    // pasa por el shell, pero separarlo en dos argumentos sí confundiría a Pandoc).
    QVERIFY(args.contains(QStringLiteral("--extract-media=/ruta/doc-media")));
    QCOMPARE(args.last(), QStringLiteral("/ruta/doc.docx"));
}

void TestPandocImport::mediaDirSitsNextToTheDocument()
{
    // La ruta se construye sobre QDir::rootPath() («/» en Unix, «C:/» en
    // Windows) porque mediaDirFor normaliza a absoluta: en Windows «/casa» no
    // lo es —le falta la unidad— y QFileInfo le antepone la unidad actual,
    // devolviendo «D:/casa/…» en el runner de CI.
    const QString root = QDir::rootPath();
    QCOMPARE(mdimport::mediaDirFor(root + QStringLiteral("casa/docs/Informe final.docx")),
             root + QStringLiteral("casa/docs/Informe final-media"));
    // Nombre compuesto: solo se quita la última extensión.
    QCOMPARE(mdimport::mediaDirFor(root + QStringLiteral("casa/v1.2.docx")),
             root + QStringLiteral("casa/v1.2-media"));
    QVERIFY(mdimport::mediaDirFor(QString()).isEmpty());
}

void TestPandocImport::repairsImgTagsIntoMarkdown()
{
    // Lo que emite Pandoc cuando la imagen lleva tamaño: GFM no lo sabe expresar y
    // cae a HTML crudo, que el editor (MarkdownNoHTML) mostraría como texto.
    const QString md = mdimport::repairImages(QStringLiteral(
        "Antes\n\n<img src=\"/tmp/doc-media/media/image1.png\" "
        "style=\"width:0.8in;height:0.8in\" />\n\nDespués\n"));
    QCOMPARE(md, QStringLiteral(
        "Antes\n\n![image1](/tmp/doc-media/media/image1.png)\n\nDespués\n"));

    // Con texto alternativo, y con entidades en los atributos.
    QCOMPARE(mdimport::repairImages(
                 QStringLiteral("<img src=\"a&amp;b.png\" alt=\"Uno &amp; otro\" />")),
             QStringLiteral("![Uno & otro](a&b.png)"));
    // Los corchetes del alt se escapan (romperían el propio enlace).
    QCOMPARE(mdimport::repairImages(
                 QStringLiteral("<img src='x.png' alt='ver [1]'>")),
             QStringLiteral("![ver \\[1\\]](x.png)"));
}

// `QTextDocument::setMarkdown` DESCARTA `![](ruta)`: con el texto alternativo
// vacío no inserta ni la imagen ni nada en su lugar, así que la imagen se pierde
// sin dejar rastro. Se rellena con el nombre del fichero.
void TestPandocImport::repairsFillsEmptyAltText()
{
    QCOMPARE(mdimport::repairImages(
                 QStringLiteral("Antes\n\n![](/tmp/doc-media/media/image1.png)\n\nFin\n")),
             QStringLiteral("Antes\n\n![image1](/tmp/doc-media/media/image1.png)\n\nFin\n"));
    // Con título, que se conserva; y con la ruta entre `<...>`.
    QCOMPARE(mdimport::repairImages(QStringLiteral("![](foto.jpg \"Pie\")")),
             QStringLiteral("![foto](foto.jpg \"Pie\")"));
    QCOMPARE(mdimport::repairImages(QStringLiteral("![](<mi foto.jpg>)")),
             QStringLiteral("![mi foto](<mi foto.jpg>)"));
    // Un alt que ya viene puesto no se toca; `![]()` sin destino, tampoco.
    QCOMPARE(mdimport::repairImages(QStringLiteral("![mío](x.png)")),
             QStringLiteral("![mío](x.png)"));
    QCOMPARE(mdimport::repairImages(QStringLiteral("![]()")), QStringLiteral("![]()"));
}

void TestPandocImport::repairsAwkwardPathsWithAngleBrackets()
{
    // Un espacio o un paréntesis cortan la sintaxis `![](...)`: van entre `<...>`.
    QCOMPARE(mdimport::repairImages(
                 QStringLiteral("<img src=\"/casa/Mis documentos/x.png\"/>")),
             QStringLiteral("![x](</casa/Mis documentos/x.png>)"));
    QCOMPARE(mdimport::repairImages(
                 QStringLiteral("<img src=\"/casa/copia (2)/x.png\"/>")),
             QStringLiteral("![x](</casa/copia (2)/x.png>)"));
    // Y un `<`/`>` en la propia ruta rompería ese envoltorio: se codifica.
    QCOMPARE(mdimport::repairImages(
                 QStringLiteral("<img src=\"/casa/a&lt;b/x.png\"/>")),
             QStringLiteral("![x](/casa/a%3Cb/x.png)"));
}

void TestPandocImport::repairsLeaveOtherHtmlAlone()
{
    // Solo se tocan las imágenes: el resto del HTML crudo que Pandoc pueda emitir
    // (tablas anidadas, por ejemplo) se deja como está.
    const QString tabla = QStringLiteral("<table>\n<tr><td>Celda</td></tr>\n</table>\n");
    QCOMPARE(mdimport::repairImages(tabla), tabla);
    // Un <img> sin src no es rescatable: se deja tal cual en vez de inventarse nada.
    const QString sinSrc = QStringLiteral("texto <img alt=\"roto\"/> más texto");
    QCOMPARE(mdimport::repairImages(sinSrc), sinSrc);
    // Sin ninguna imagen, la cadena vuelve idéntica (sin copias ni reescrituras).
    const QString limpio = QStringLiteral("# Título\n\nPárrafo normal.\n");
    QCOMPARE(mdimport::repairImages(limpio), limpio);
}

// Pandoc cae a HTML crudo cuando GFM no expresa la tabla (celdas combinadas,
// multipárrafo, anidadas). Con MarkdownNoHTML eso se vería como texto literal, así
// que la tabla se perdía entera.
void TestPandocImport::htmlTableBecomesPipeTable()
{
    const QString html = QStringLiteral(
        "Antes\n\n<table>\n<thead>\n<tr><th>Concepto</th><th>Importe</th></tr>\n</thead>\n"
        "<tbody>\n<tr><td>Licencias</td><td>1.200</td></tr>\n</tbody>\n</table>\n\nDespués\n");
    QCOMPARE(mdimport::htmlTablesToMarkdown(html), QStringLiteral(
        "Antes\n\n"
        "| Concepto | Importe |\n"
        "|---|---|\n"
        "| Licencias | 1.200 |\n"
        "\nDespués\n"));
}

void TestPandocImport::htmlTableFlattensWhatMarkdownCannotHold()
{
    // colspan → celdas vacías a la derecha, para que la fila no encoja; y una celda
    // con dos párrafos cabe en una sola línea. Sin <thead>, encabezado vacío (GFM lo
    // exige), igual que emite el propio Pandoc.
    QCOMPARE(mdimport::htmlTablesToMarkdown(QStringLiteral(
                 "<table>\n<tbody>\n"
                 "<tr><td colspan=\"2\">Cabecera combinada</td></tr>\n"
                 "<tr><td><p>Dos</p><p>párrafos</p></td><td>D</td></tr>\n"
                 "</tbody>\n</table>\n")),
             QStringLiteral("|  |  |\n|---|---|\n"
                            "| Cabecera combinada |  |\n| Dos párrafos | D |\n"));

    // Tabla ANIDADA: ningún Markdown la expresa, así que su contenido se aplana
    // dentro de la celda de fuera. Se pierde la anidación, no el texto.
    QCOMPARE(mdimport::htmlTablesToMarkdown(QStringLiteral(
                 "<table>\n<tbody>\n<tr><td><p>Celda externa</p>\n"
                 "<table>\n<tbody>\n<tr><td>Celda anidada</td></tr>\n</tbody>\n</table>"
                 "</td></tr>\n</tbody>\n</table>\n")),
             QStringLiteral("|  |\n|---|\n| Celda externa Celda anidada |\n"));
}

void TestPandocImport::htmlTableKeepsInlineFormatting()
{
    const QString md = mdimport::htmlTablesToMarkdown(QStringLiteral(
        "<table>\n<tbody>\n<tr>"
        "<td><strong>fuerte</strong> y <em>suave</em></td>"
        "<td><code>codigo()</code></td>"
        "<td><a href=\"https://ej.com\">sitio</a></td>"
        "<td>a | b</td>"
        "</tr>\n</tbody>\n</table>\n"));
    QVERIFY2(md.contains(QStringLiteral("**fuerte** y *suave*")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("`codigo()`")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("[sitio](https://ej.com)")), qPrintable(md));
    // Una tubería dentro de una celda cortaría la fila: se escapa.
    QVERIFY2(md.contains(QStringLiteral("a \\| b")), qPrintable(md));
}

void TestPandocImport::htmlTableLeavesUnconvertibleTextAlone()
{
    // Sin tablas, la cadena vuelve idéntica.
    const QString limpio = QStringLiteral("# Título\n\nUn párrafo.\n");
    QCOMPARE(mdimport::htmlTablesToMarkdown(limpio), limpio);
    // Un `<table>` dentro de un bloque de código es TEXTO del usuario: intocable.
    const QString codigo = QStringLiteral(
        "Ejemplo:\n\n```html\n<table>\n<tr><td>x</td></tr>\n</table>\n```\n");
    QCOMPARE(mdimport::htmlTablesToMarkdown(codigo), codigo);
    // HTML truncado (sin cierre): se deja, que es mejor que perderlo.
    const QString roto = QStringLiteral("<table>\n<tr><td>a</td></tr>\n");
    QCOMPARE(mdimport::htmlTablesToMarkdown(roto), roto);
    // Una tabla sin filas no produce nada convertible: tampoco se toca.
    const QString vacia = QStringLiteral("<table>\n</table>\n");
    QCOMPARE(mdimport::htmlTablesToMarkdown(vacia), vacia);
}

void TestPandocImport::filePatternListsCommonFormats()
{
    const QString pattern = mdimport::pandocFilePattern();
    for (const QString &ext : {"docx", "odt", "rtf", "tex", "rst"})
        QVERIFY2(pattern.contains(ext), qPrintable(ext));
}

void TestPandocImport::installCommandMentionsPandoc()
{
    const QString cmd = mdimport::pandocInstallCommand();
    QVERIFY(!cmd.isEmpty());
    // Sin distinguir mayúsculas: en Windows es el ID de winget, «JohnMacFarlane.Pandoc».
    QVERIFY2(cmd.contains(QStringLiteral("pandoc"), Qt::CaseInsensitive), qPrintable(cmd));
}

void TestPandocImport::availabilityDoesNotCrash()
{
    // No podemos saber si Pandoc está instalado en el entorno de pruebas; solo que
    // la consulta devuelve un booleano sin reventar.
    const bool available = mdimport::pandocAvailable();
    QVERIFY(available == true || available == false);
}

void TestPandocImport::runsInASandbox()
{
    QVERIFY(mdimport::pandocArguments(QStringLiteral("/a.tex")).contains(QStringLiteral("--sandbox")));
    QVERIFY(!mdimport::pandocArguments(QStringLiteral("/a.tex"), QString(), false)
                 .contains(QStringLiteral("--sandbox")));
    QVERIFY(mdimport::lacksSandbox(QStringLiteral("Unknown option --sandbox.\nTry pandoc --help")));
    QVERIFY(!mdimport::lacksSandbox(QStringLiteral("couldn't parse docx file")));
    QCOMPARE(mdimport::skippedIncludes(QStringLiteral(
                 "[WARNING] Could not load include file a/b c.txt at doc.tex line 2 column 23\n"
                 "[WARNING] The term Abstract has no translation defined.\n"
                 "[WARNING] Could not load include file d.tex\n")),
             (QStringList{QStringLiteral("a/b c.txt"), QStringLiteral("d.tex")}));
}

void TestPandocImport::includesAndRemoteFilesStayOut()
{
    if (!mdimport::pandocAvailable())
        QSKIP("Pandoc no está instalado");
    QTemporaryDir dir;
    const auto write = [&dir](const QString &name, const QByteArray &bytes) {
        QFile f(dir.filePath(name));
        return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
    };
    QVERIFY(write(QStringLiteral("clave.txt"), "SECRETO"));
    QVERIFY(write(QStringLiteral("doc.tex"), "Hola \\input{clave.txt} fin"));
    QProcess pandoc;
    pandoc.setWorkingDirectory(dir.path());
    pandoc.start(QStringLiteral("pandoc"), mdimport::pandocArguments(dir.filePath(QStringLiteral("doc.tex"))));
    QVERIFY(pandoc.waitForFinished());
    const QString errors = QString::fromUtf8(pandoc.readAllStandardError());
    if (mdimport::lacksSandbox(errors))
        QSKIP("Pandoc anterior a la 2.15");
    const QByteArray out = pandoc.readAllStandardOutput();
    QVERIFY2(out.contains("Hola") && !out.contains("SECRETO"), out.constData());
    QCOMPARE(mdimport::skippedIncludes(errors), QStringList{QStringLiteral("clave.txt")});
}

void TestPandocImport::mediaDirIsNotShared()
{
    QTemporaryDir tmp;
    const QString doc = tmp.filePath(QStringLiteral("informe.docx"));
    const QString first = mdimport::freeMediaDirFor(doc);
    QCOMPARE(first, mdimport::mediaDirFor(doc));
    QVERIFY(QDir().mkpath(first));
    QCOMPARE(mdimport::freeMediaDirFor(doc), first);  // vacía: se puede usar
    QFile image(first + QStringLiteral("/a.png"));
    QVERIFY(image.open(QIODevice::WriteOnly));
    QCOMPARE(mdimport::freeMediaDirFor(doc), first + QStringLiteral("-2"));
}

void TestPandocImport::repairsPathsPandocDoesNotWrap()
{
    const QString media = QStringLiteral("/casa/Mis documentos/100% a-media");
    QCOMPARE(mdimport::repairImages(
                 QStringLiteral("![gato](/casa/Mis documentos/100% a-media/im (1).png \"Pie\") y ![](%1/b.png)").arg(media), media),
             QStringLiteral("![gato](</casa/Mis documentos/100%25 a-media/im (1).png> \"Pie\") y "
                            "![b](</casa/Mis documentos/100%25 a-media/b.png>)"));
    // Un paréntesis sin pareja en la carpeta, que se conoce.
    const QString odd = QStringLiteral("/casa/1) Tema [a]/e-media");
    QCOMPARE(mdimport::repairImages(QStringLiteral("![g](%1/media/f.png) y (más)").arg(odd), odd),
             QStringLiteral("![g](<%1/media/f.png>) y (más)").arg(odd));
    // Las relativas son de la carpeta del original.
    QCOMPARE(mdimport::repairImages(QStringLiteral("![a](im%20x.png) ![b](http://x.es/b.png)"), QString(),
                                    QStringLiteral("/casa/a b")),
             QStringLiteral("![a](</casa/a b/im%20x.png>) ![b](http://x.es/b.png)"));
}

// Pandoc no los codifica ni envuelve el destino, y así no es una imagen ni un enlace.
void TestPandocImport::repairsUnpairedParentheses()
{
    QTemporaryDir dir;
    for (const char *name : {"im(1.png", "im)2.png", "a b(3.png"}) {
        QFile f(dir.filePath(QLatin1String(name)));
        QVERIFY(f.open(QIODevice::WriteOnly));
    }
    const QString base = QDir::cleanPath(dir.path());
    QStringList missing;
    const auto repaired = [&](const char *md) {
        return mdimport::repairImages(QString::fromUtf8(md), QString(), base, {}, &missing)
            .replace(base, QStringLiteral("B"));
    };
    QCOMPARE(repaired("![g](im(1.png) y (c), ![g](im)2.png) y (d)"),
             QStringLiteral("![g](<B/im(1.png>) y (c), ![g](<B/im)2.png>) y (d)"));
    QCOMPARE(repaired("![g](a%20b(3.png \"t (x\") y"), QStringLiteral("![g](<B/a%20b(3.png> \"t (x\") y"));
    QCOMPARE(missing, QStringList());
    QCOMPARE(repaired("[![g](im(1.png)](inf(1.pdf) y (d)"),
             QStringLiteral("[![g](<B/im(1.png>)](<inf(1.pdf>) y (d)"));
    QCOMPARE(repaired("[m](im)2.png)"), QStringLiteral("[m](<im)2.png>)"));
    // Lo que ya se lee bien se queda como está.
    for (const char *fine : {"[m](inf(1).pdf) y (d)", "[m](<inf(1.pdf>)", "[m](a.pdf \"(t\")",
                             "\\[m\\](a(b)", "`[m](a(b)`", "[m](b", "[m](https://e.es/a_(b)#c)(x)",
                             "$f[a](b + c)$", "$f[a](b + (c)$", "$f[a](b(c)$"})
        QCOMPARE(repaired(fine), QString::fromUtf8(fine));
    QCOMPARE(missing, QStringList());
    QCOMPARE(repaired("![g](no(1.png) y ![h](http://e.es/x.png) y <img src=\"falta.png\"> y ![](no(1.png)"),
             QStringLiteral("![g](<B/no(1.png>) y ![h](http://e.es/x.png) y ![falta](B/falta.png) y "
                            "![no(1](<B/no(1.png>)"));
    QCOMPARE(missing, QStringList({QStringLiteral("no(1.png"), QStringLiteral("falta.png")}));
}

// Solo falta la que no se vería en el editor, y se dice con el nombre de su archivo.
void TestPandocImport::missingImagesAreReallyMissing()
{
    QTemporaryDir dir;
    for (const char *name : {"im.png", "100%.png", "c#d.png"}) {
        QFile f(dir.filePath(QLatin1String(name)));
        QVERIFY(f.open(QIODevice::WriteOnly));
    }
    const QString base = QDir::cleanPath(dir.path());
    QStringList missing;
    const auto repaired = [&](const char *md) {
        return mdimport::repairImages(QString::fromUtf8(md), QString(), base, {}, &missing)
            .replace(base, QStringLiteral("B"));
    };
    QCOMPARE(repaired("![a](im.png?v=2) ![a](100%.png) ![a](100%25.png) <img src=\"im.png#x\">"),
             QStringLiteral("![a](B/im.png?v=2) ![a](B/100%.png) ![a](B/100%25.png) ![im](B/im.png#x)"));
    QCOMPARE(repaired("![a](c#d.png)"), QStringLiteral("![a](B/c%23d.png)"));
    QCOMPARE(missing, QStringList());
    repaired("![a](no.png?v=2) ![a](50%.png) ![a](no.png?v=3)");
    QCOMPARE(missing, QStringList({QStringLiteral("no.png"), QStringLiteral("50%.png")}));
}

void TestPandocImport::findsImagesAsLatexDoes()
{
    QCOMPARE(mdimport::graphicsFolders(QStringLiteral("% \\graphicspath{{no/}}\n\\graphicspath{{./img/} {fig}}")),
             (QStringList{QStringLiteral("./img/"), QStringLiteral("fig")}));
    QVERIFY(mdimport::graphicsFolders(QStringLiteral("nada")).isEmpty());

    QTemporaryDir dir;
    QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("fig")));
    for (const char *name : {"im.png", "a b.v2.jpg", "fig/otra.pdf"}) {
        QFile f(dir.filePath(QLatin1String(name)));
        QVERIFY(f.open(QIODevice::WriteOnly));
    }
    const QString base = QDir::cleanPath(dir.path());
    const auto repaired = [&base](const char *md) {
        return mdimport::repairImages(QLatin1String(md), QString(), base, {QStringLiteral("fig")});
    };
    QCOMPARE(repaired("![x](im)"), QStringLiteral("![x](%1/im.png)").arg(base));
    QCOMPARE(repaired("![x](a%20b.v2)"), QStringLiteral("![x](<%1/a b.v2.jpg>)").arg(base));
    QCOMPARE(repaired("![x](otra)"), QStringLiteral("![x](%1/fig/otra.pdf)").arg(base));
    QCOMPARE(repaired("![x](falta)"), QStringLiteral("![x](%1/falta)").arg(base));
    QCOMPARE(repaired("![x](http://x.es/im)"), QStringLiteral("![x](http://x.es/im)"));
}

void TestPandocImport::tellsWhichFileIsNeeded()
{
    QCOMPARE(mdimport::neededFile(QStringLiteral("[WARNING] algo\nFile mis datos.csv not found in resource path")),
             QStringLiteral("mis datos.csv"));
    QVERIFY(mdimport::neededFile(QStringLiteral("couldn't unpack docx container")).isEmpty());
}

void TestPandocImport::codeIsNotConverted()
{
    const QString code = QStringLiteral(
        "a\n\n    <img src=\"logo.png\" width=\"3\">\n    <table>\n    <tr><td>x</td></tr>\n    </table>\n\n"
        "`<img src=\"a.png\">` y \\<img src=\"b.png\">\n\n```\n![](b.png)\n<table>\n<tr><td>x</td></tr>\n</table>\n```\n");
    QCOMPARE(mdimport::repairImages(mdimport::htmlTablesToMarkdown(code)), code);
}

void TestPandocImport::inlineTagsBecomeMarkdown_data()
{
    QTest::addColumn<QString>("pandoc");
    QTest::addColumn<QString>("expected");
    QTest::newRow("sub y super") << "H<sub>2</sub>O, x<sup>2</sup>" << "H~2~O, x^2^";
    QTest::newRow("con formato") << "*a*<sub>*i*</sub><sup>*2*</sup>" << "*a*~*i*~^*2*^";
    QTest::newRow("varias palabras") << "a<sup>de la b</sup>" << "a^de^ ^la^ ^b^";
    QTest::newRow("lo que no cabe") << "a<sup>*b c*</sup> d<sub>x\\~y</sub>" << "a*b c* dx\\~y";
    QTest::newRow("uno dentro de otro") << "e<sup>x<sub>1</sub></sup>" << "e^x1^";
    QTest::newRow("subrayado") << "un <u>texto</u> sub<u>ray</u>ado" << "un _texto_ subrayado";
    QTest::newRow("nota al pie") << "nota<sup>\\[^1\\]</sup>.\n\n\\[^1\\]: La nota."
                                 << "nota[^1].\n\n[^1]: La nota.";
    QTest::newRow("sin su nota") << "nota<sup>\\[^1\\]</sup>." << "nota\\[^1\\].";
    QTest::newRow("ancla") << "[a](#x)\n\n## <span id=\"x\"></span>**A** <span id=\"y\"></span>B"
                           << "[a](#x)\n\n## <a id=\"x\"></a>**A** B";
    QTest::newRow("texto y código") << "`<sub>k</sub>` \\<sub\\>k\\</sub\\>\n\n```\n<sup>2</sup>\n```"
                                    << "`<sub>k</sub>` \\<sub\\>k\\</sub\\>\n\n```\n<sup>2</sup>\n```";
}

void TestPandocImport::inlineTagsBecomeMarkdown()
{
    QFETCH(QString, pandoc);
    QTEST(mdimport::inlineTagsToMarkdown(pandoc), "expected");
}

void TestPandocImport::htmlTableTextIsLiteral_data()
{
    QTest::addColumn<QString>("cell");
    QTest::addColumn<QString>("expected");
    QTest::newRow("signos") << "&lt;b&gt; [x](y) 2*x*3" << "\\<b> \\[x\\](y) 2\\*x\\*3";
    QTest::newRow("código") << "<code>p`q|*r*</code>" << "``p`q\\|*r*``";
    QTest::newRow("super, sub y tachado") << "10<sup>6</sup> H<sub>2</sub> <del>t</del>" << "10^6^ H~2~ ~~t~~";
    QTest::newRow("enlace con espacios") << "<a href=\"a b\">e]</a>" << "[e\\]](<a b>)";
    QTest::newRow("espacio dentro de la marca") << "<strong>uno </strong>dos" << "**uno** dos";
    QTest::newRow("imagen") << "<p>a</p><p><img src=\"/Mis cosas/i.png\" alt=\"a|b\" /></p>"
                            << "a ![a\\|b](</Mis cosas/i.png>)";
}

void TestPandocImport::htmlTableTextIsLiteral()
{
    QFETCH(QString, cell);
    QFETCH(QString, expected);
    QCOMPARE(mdimport::repairImages(mdimport::htmlTablesToMarkdown(
                 QStringLiteral("<table>\n<thead><tr><th>h</th></tr></thead>\n<tr><td>%1</td></tr>\n</table>\n").arg(cell))),
             QStringLiteral("| h |\n|---|\n| %1 |\n").arg(expected));
}

void TestPandocImport::htmlTableRowspanKeepsTheColumns()
{
    QCOMPARE(mdimport::htmlTablesToMarkdown(QStringLiteral(
                 "<table><thead><tr><th>d</th><th>h</th><th>n</th></tr></thead>"
                 "<tr><td rowspan=\"2\" colspan=\"2\">Lunes</td><td>8h</td></tr><tr><td>9h</td></tr>"
                 "<tr><td>Martes</td><td rowspan=\"2\">x</td><td>1</td></tr><tr><td>y</td><td>2</td></tr></table>\n")),
             QStringLiteral("| d | h | n |\n|---|---|---|\n| Lunes |  | 8h |\n|  |  | 9h |\n"
                            "| Martes | x | 1 |\n| y |  | 2 |\n"));
}

QTEST_MAIN(TestPandocImport)
#include "tst_pandocimport.moc"
