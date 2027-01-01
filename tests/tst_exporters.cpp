#include <QtTest>

#include <algorithm>
#include <memory>

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPalette>
#include <QPdfWriter>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextEdit>
#include <QTextImageFormat>
#include <QUrl>
#include <QXmlStreamReader>

#include <private/qzipreader_p.h>

#if __has_include(<sys/resource.h>)
#include <csignal>
#include <sys/resource.h>
#endif

#include "codehighlighter.h"
#include "diagramdoc.h"
#include "epubimport.h"
#include "exporters.h"
#include "markdownrender.h"
#include "typography.h"
#include "mathblocks.h"
#include "richpaste.h"
#include "tableedit.h"
#include "themespec.h"

// Pruebas de la exportación: el serializador LaTeX puro, la lectura del front
// matter y los XML de idioma del ODF. El empaquetado real del ODT (QZip) se
// comprueba con un smoke test aparte.
class TestExporters : public QObject
{
    Q_OBJECT

private slots:
    void webPageStructures();
    void truncatedPdfIsNoticed();
    void linksAreReadableOnPaper();
    void linkWithFormatsIsOneLink();
    void languageLookupNormalizesCode();
    void frontMatterValueReadsKeys();
    void frontMatterValueReadsYaml_data();
    void frontMatterValueReadsYaml();
    void pdfInfoReadsTitleAndAuthor();
    void latexHasBabelAndTitle();
    void latexEscapesSpecialChars();
    void latexConstructs();
    void latexKeepsSuperAndSubscript();
    void textNextToAFormulaIsExported();
    void latexFormulasHaveNoBlankLines();
    void latexSurvivesHostileContent();
    void latexKeepsQuoteStructure();
    void latexKeepsOrderedListStart();
    void latexHeadingNotDoublyBold();
    void latexSanitizesHighUnicode();
    void latexKeepsCjkAndAsksForUnicodeEngine();
    void latexPreambleFollowsTheTextNotTheLanguage();
    void cjkScriptsAreDetectedOnePerWritingSystem();
    void latexCompanionCharsDoNotForceTheCjkPreamble();
    void latexSerializesEachBlockOnce();
    void latexReportsDroppedSymbols();
    void latexKeepsTheSignsOfTheText();
    void latexCodeLinesKeepTheirSymbols();
    void latexListsKeepWhatIsInside();
    void latexNestedListsOpenOneAtATime();
    void latexTablesFitThePage();
    void latexLongWordsCanBreak();
    void latexLinks();
    void latexOtherScriptsAskForUnicodeEngine();
    void latexScriptsAreThoseOfWhatIsWritten();
    void latexStyledGreekIsAFormula();
    void latexConvertsMathUnicodeToCommands();
    void latexFormulasUseCommands_data();
    void latexFormulasUseCommands();
    void latexFormulaOfAnUnknownSign();
    void latexDisplayFormulas_data();
    void latexDisplayFormulas();
    void latexStyledAlphabetsNeverReachTheFile();
    void latexTextThatStoppedTheCompilation();
    void latexRightToLeftText();
    void latexColumnsHoldTheirWords();
    void latexImagesInTablesTakeTheirRoom();
    void latexNeverOverwritesUserImages();
    void latexReplacesOnlyItsOwnImages();
    void latexFailedExportLeavesThePreviousOne();
    void latexReportsMissingImages();
    void diagramNoticesAreNotExported();
    void latexBundlesImagesSelfContained();
    void odfStylesCarryLanguage();
    void odfMetaCarriesLanguageAndTitle();
    void odfManifestListsExtraFiles();
    void docxDocumentConstructs();
    void docxTitleParagraph();
    void docxStylesCarryLanguage();
    void docxNumberingHasBulletAndDecimal();
    void docxWriteProducesZipPackage();
    void htmlBodyToXhtmlExtractsAndSanitizes();
    void htmlDocumentCarriesLanguageAndTitle();
    void htmlEmbedsImagesSelfContained();
    void epubBuildersAreWellFormedXml();
    void epubLanguageTagsAreBcp47();
    void epubTocIsBuiltFromHeadings();
    void epubNavNestingIsWellFormed();
    void epubStyleCoversTaskCheckboxes();
    void epubContentXhtmlWrapsBody();
    void epubWriteProducesZipPackage();
    void twoDFormulaExpandsForHtmlAndLatex();
    void plainTextFlattensTwoDFormula();
    void codeHighlightingBakedIntoExport();
    void codeColorsAreThoseOfTheLightTheme();
    void marksKeepTheirBackground();
    void nameOfAnElementIsNotALink();
    void selectionKeepsWhatItWas();
    void selectionInsideATable();
    void selectionEndingInAnEmptyItem();
    void firstEmptyBlockKeepsItsFormat_data();
    void firstEmptyBlockKeepsItsFormat();
    void ownFilesAreReadBack_data();
    void ownFilesAreReadBack();
    void itemStartingWithATable();
    void lonelyAnchorsAreDestinations();
    void matricesAreReadable();
    void latexRunInHeadingsStartTheirParagraph();
    void plainTextKeepsListsImagesAndTables();
    void printClampsOversizedImages();
    void printClampsImagesToTheirPlace();
    void printBakesRelativeImageResources();
    void cloneNormalizesFontSizeAwayFromZoom();
    void printedPageUsesBlackInkNotThemeColor();
    void cloneCodeInheritsBodyFontSize();
    void fullDiskKeepsThePreviousFile_data();
    void fullDiskKeepsThePreviousFile();
    void epubIsValidXml_data();
    void epubIsValidXml();
    void epubImagesAreNotSwapped();
    void epubIndexPointsToItsHeadings();
    void imageNameWithAmpersandIsEmbedded();
    void webPageHasASingleTitle();
    void internalLinksHaveADestination();
    void anchorAndHeadingAreBothDestinations_data();
    void anchorAndHeadingAreBothDestinations();
    void ruleInAListIsWellFormed();
    void odfStructure_data();
    void odfStructure();
    void odfColorsAreTheOnesSeen();
    void odfImages();
    void odfEqualImagesKeepTheirLinks();
    void odfImagesKeepTheirAnchors();
    void imageWithNothingToSayLeavesNoText();
    void odfOfWebPageKeepsItsTable();
    void onlyImagesAreEmbedded();
    void imageIsNotTakenFromTheWorkingDirectory();
};

// ¿`xml` es XML bien formado? (para validar las piezas del EPUB).
static bool isWellFormedXml(const QByteArray &xml)
{
    QXmlStreamReader r(xml);
    while (!r.atEnd())
        r.readNext();
    return !r.hasError();
}

void TestExporters::linkWithFormatsIsOneLink()
{
    QTextEdit editor;
    mdrender::setMarkdownWithExtensions(
        &editor, QStringLiteral("[1\\. uno **dos** tres](http://u.es) y [otro](http://v.es)\n"));
    const QString tex = mdexport::toLatex(editor.document(),
                                          mdexport::languageForCode(QStringLiteral("es")),
                                          QString(), QString(), nullptr);
    QVERIFY2(tex.contains(QStringLiteral(
                 "\\href{http://u.es}{1. uno \\textbf{dos} tres} y \\href{http://v.es}{otro}")),
             qPrintable(tex));
    // En los demás formatos lo parte Qt donde cambia el formato, pero no por un signo escapado.
    const std::unique_ptr<QTextDocument> clone(mdexport::cloneForExport(editor.document()));
    QCOMPARE(clone->toHtml().count(QStringLiteral("<a href=\"http://u.es\"")), 3);
    // Dos al mismo sitio y pegados son dos.
    mdrender::setMarkdownWithExtensions(&editor, QStringLiteral("[a](u.html)[b](u.html)\n"));
    const QString two = mdexport::toLatex(editor.document(), mdexport::languageForCode(QStringLiteral("es")),
                                          QString(), QString(), nullptr);
    QVERIFY2(two.contains(QStringLiteral("\\href{u.html}{a}\\href{u.html}{b}")), qPrintable(two));
}

void TestExporters::languageLookupNormalizesCode()
{
    QCOMPARE(mdexport::languageForCode(QStringLiteral("es-ES")).babel,
             QStringLiteral("spanish"));
    QCOMPARE(mdexport::languageForCode(QStringLiteral("de_DE")).babel,
             QStringLiteral("ngerman"));
    // Desconocido → inglés de recurso.
    QCOMPARE(mdexport::languageForCode(QStringLiteral("xx")).code, QStringLiteral("en"));

    // El chino no se puede pedir con `[chinese]{babel}`: no existe `chinese.ldf` y
    // babel aborta con «Unknown option». La vía es `provide=*`, que es lo que el
    // propio error indica. Comprobado compilando con xelatex, no leyendo la
    // documentación: es la única manera de saber si un .tex sirve.
    const mdexport::Language zh = mdexport::languageForCode(QStringLiteral("zh_CN"));
    QCOMPARE(zh.code, QStringLiteral("zh_CN"));
    QCOMPARE(zh.babel, QStringLiteral("provide=*,chinese"));
    QCOMPARE(zh.odfLang, QStringLiteral("zh"));
    QCOMPARE(zh.odfCountry, QStringLiteral("CN"));
    // Cualquier forma de escribirlo lleva a la misma fila (mdlang::canonicalTag).
    QCOMPARE(mdexport::languageForCode(QStringLiteral("zh-Hans")).code, zh.code);
    QCOMPARE(mdexport::languageForCode(QStringLiteral("zh_SG")).code, zh.code);
    // El tradicional todavía no tiene fila: cae al inglés, como cualquier idioma que
    // no esté en la tabla. Es una fila de una línea el día que se quiera.
    QCOMPARE(mdexport::languageForCode(QStringLiteral("zh_TW")).code, QStringLiteral("en"));
}

void TestExporters::frontMatterValueReadsKeys()
{
    const QString fm = QStringLiteral("---\nlang: fr\ntitle: \"Mi Título\"\n---\n");
    QCOMPARE(mdexport::frontMatterValue(fm, QStringLiteral("lang")), QStringLiteral("fr"));
    QCOMPARE(mdexport::frontMatterValue(fm, QStringLiteral("title")),
             QStringLiteral("Mi Título"));
    QVERIFY(mdexport::frontMatterValue(fm, QStringLiteral("author")).isEmpty());
}

void TestExporters::frontMatterValueReadsYaml_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("title");
    QTest::newRow("de otra clave") << "author:\n  name: X\n  title: Doctor\ntitle: Bueno" << "Bueno";
    QTest::newRow("plegado") << "title: >-\n  Una\n  dos\nlang: es" << "Una dos";
    QTest::newRow("literal") << "title: | # nota\n  Una\n\n  dos" << "Una dos";
    QTest::newRow("dentro de un texto") << "abstract: |\n  Title: algo\ntitle: T" << "T";
    QTest::newRow("comentario") << "title: Mi doc # comentario" << "Mi doc";
    QTest::newRow("almohadilla") << "title: Curso de C#1 y F#" << "Curso de C#1 y F#";
    QTest::newRow("solo comentario") << "title: # nada" << "";
    QTest::newRow("simples") << "title: 'It''s'" << "It's";
    QTest::newRow("dobles") << R"(title: "Un \"q\" \u00e1")" << QStringLiteral("Un \"q\" á");
    QTest::newRow("comillas y comentario") << "title: \"A: b # c\" # d" << "A: b # c";
    QTest::newRow("sigue debajo") << "title: Una\n  dos # c\nlang: es" << "Una dos";
    QTest::newRow("empieza debajo") << "title:\n  # nota\n  Mi doc # c\n  largo\nlang: es" << "Mi doc largo";
    QTest::newRow("comillas debajo") << "title:\n  \"Mi: doc\"" << "Mi: doc";
    QTest::newRow("lista") << "title:\n  - uno" << "";
    QTest::newRow("claves con comillas") << "title:\n  \"a b\": x" << "";
    QTest::newRow("dos puntos") << "title: Curso: uno" << "Curso: uno";
    QTest::newRow("mapa") << "title:\n  corto: x" << "";
    QTest::newRow("apostrofo") << "title: L'eau 'x'" << "L'eau 'x'";
}

void TestExporters::frontMatterValueReadsYaml()
{
    QFETCH(QString, text);
    QFETCH(QString, title);
    for (const QString &eol : {QStringLiteral("\n"), QStringLiteral("\r\n")}) {
        const QString fm = QStringLiteral("---\n%1\n---\n").arg(text).replace(QLatin1Char('\n'), eol);
        QCOMPARE(mdexport::frontMatterValue(fm, QStringLiteral("title")), title);
    }
    // En TOML, lo que sigue a una sección es suyo.
    QCOMPARE(mdexport::frontMatterValue(QStringLiteral("+++\n[params]\ntitle = \"x\"\n+++\n"),
                                        QStringLiteral("title")), QString());
    // Y sus cadenas pueden ir entre tres comillas.
    const auto toml = [](const QString &value) {
        return mdexport::frontMatterValue(QStringLiteral("+++\ntitle = %1\nlang = \"es\"\n+++\n").arg(value),
                                          QStringLiteral("title"));
    };
    QCOMPARE(toml(QStringLiteral("\"\"\"Largo\"\"\"")), QStringLiteral("Largo"));
    QCOMPARE(toml(QStringLiteral("\"\"\"\nUno \\\n   \"dos\"\"\"\" # c")), QStringLiteral("Uno \"dos\""));
    QCOMPARE(toml(QStringLiteral("'''C:\\x it's'''")), QStringLiteral("C:\\x it's"));
    QCOMPARE(toml(QStringLiteral("\"\"")), QString());
}

void TestExporters::pdfInfoReadsTitleAndAuthor()
{
    const mdexport::PdfInfo info = mdexport::pdfDocumentInfo(
        QStringLiteral("---\ntitle: \"Mi Doc\"\nauthor: Ada Lovelace\n---\n"));
    QCOMPARE(info.title, QStringLiteral("Mi Doc"));
    QCOMPARE(info.creator, QStringLiteral("Ada Lovelace"));

    // Sin `author`, cae a `creator`.
    const mdexport::PdfInfo alt = mdexport::pdfDocumentInfo(
        QStringLiteral("+++\ntitle = T\ncreator = Babbage\n+++\n"));
    QCOMPARE(alt.creator, QStringLiteral("Babbage"));

    // Sin front matter, ambos vacíos.
    const mdexport::PdfInfo none = mdexport::pdfDocumentInfo(QString());
    QVERIFY(none.title.isEmpty() && none.creator.isEmpty());
}

void TestExporters::latexHasBabelAndTitle()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Hola\n\nmundo\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QStringLiteral("T"));
    QVERIFY(tex.contains(QStringLiteral("\\usepackage[spanish]{babel}")));
    QVERIFY(tex.contains(QStringLiteral("\\begin{document}")));
    QVERIFY(tex.contains(QStringLiteral("\\end{document}")));
    QVERIFY(tex.contains(QStringLiteral("\\title{T}")));
    QVERIFY(tex.contains(QStringLiteral("\\maketitle")));
}

void TestExporters::latexEscapesSpecialChars()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("100% de a & b, costo $5 #1\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("en")), QString());
    QVERIFY(tex.contains(QStringLiteral("100\\% de a \\& b")));
    QVERIFY(tex.contains(QStringLiteral("\\$5")));
    QVERIFY(tex.contains(QStringLiteral("\\#1")));
    // Sin título: no hay \maketitle.
    QVERIFY(!tex.contains(QStringLiteral("\\maketitle")));
}

void TestExporters::latexConstructs()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral(
        "- uno\n- dos\n\n1. a\n2. b\n\n> cita\n\n`x` y **negrita**\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY(tex.contains(QStringLiteral("\\begin{itemize}")));
    QVERIFY(tex.contains(QStringLiteral("\\begin{enumerate}")));
    QVERIFY(tex.contains(QStringLiteral("\\begin{quote}")));
    QVERIFY(tex.contains(QStringLiteral("\\texttt{x}")));
    QVERIFY(tex.contains(QStringLiteral("\\textbf{negrita}")));
}

// Cuatro maneras de producir un .tex que NO COMPILA o que enlaza a ninguna parte.
// Las cuatro salieron de exportar y compilar con pdflatex, no de leer el código.
void TestExporters::latexSurvivesHostileContent()
{
    const auto body = [](const QString &markdown) {
        QTextDocument doc;
        doc.setMarkdown(markdown);
        return mdexport::toLatex(&doc, mdexport::languageForCode(QStringLiteral("es")),
                                 QString());
    };

    // 1) Un bloque de código con `\end{verbatim}` dentro cerraba el entorno ahí y
    //    el documento entero dejaba de compilar («\begin{document} ended by
    //    \end{verbatim}»). Con Verbatim el terminador va escapado y es texto.
    const QString code = body(QStringLiteral("```\nantes\n\\end{verbatim}\ndespués\n```\n"));
    QVERIFY2(code.contains(QStringLiteral("\\begin{Verbatim}")), qPrintable(code));
    QVERIFY2(!code.contains(QStringLiteral("\\end{verbatim}")), qPrintable(code));
    QVERIFY(code.contains(QStringLiteral("\\textbackslash{}end\\{verbatim\\}")));
    QVERIFY(code.contains(QStringLiteral("antes")) && code.contains(QStringLiteral("después")));

    // 2) Más de cuatro listas anidadas: LaTeX aborta con «Too deeply nested». Se
    //    limita la profundidad; el contenido de los niveles de más se conserva.
    QString deep;
    for (int i = 0; i < 7; ++i)
        deep += QString(qsizetype(i) * 2, QLatin1Char(' '))
                + QStringLiteral("- nivel %1\n").arg(i);
    const QString lists = body(deep);
    QCOMPARE(lists.count(QStringLiteral("\\begin{itemize}")), 4);
    QCOMPARE(lists.count(QStringLiteral("\\end{itemize}")), 4);
    QVERIFY2(lists.contains(QStringLiteral("nivel 6")), qPrintable(lists));

    // 3) Un elemento de lista que empieza por `[` (una bibliografía: `- [1] Knuth`)
    //    lo tomaba LaTeX como argumento opcional de \item: salía «1» de viñeta y
    //    sin corchetes. Un grupo vacío delante lo impide.
    const QString refs = body(QStringLiteral("- [1] Knuth\n- normal\n"));
    QVERIFY2(refs.contains(QStringLiteral("\\item {}[1] Knuth")), qPrintable(refs));
    QVERIFY2(refs.contains(QStringLiteral("\\item normal")), qPrintable(refs));

    // 4) Una `~` en la URL salía como `\textasciitilde{}`, y hyperref enlazaba a
    //    «http://e.com/~{}u»: las llaves acababan DENTRO del enlace del PDF.
    const QString link = body(QStringLiteral("[web](http://e.com/~u/a_b?x=1&y=2#z)\n"));
    QVERIFY2(link.contains(QStringLiteral("\\href{http://e.com/~u/a\\_b?x=1\\&y=2\\#z}")),
             qPrintable(link));
    QVERIFY(!link.contains(QStringLiteral("textasciitilde")));

    // Lo que ni siquiera es válido en una URL (espacios, llaves, no-ASCII) sí se
    // codifica en porcentaje, con el `%` escapado para que no comente la línea.
    QTextDocument raw;
    QTextCursor c(&raw);
    QTextCharFormat anchor;
    anchor.setAnchor(true);
    anchor.setAnchorHref(QStringLiteral("http://e.com/a b/{x}/ñ"));
    c.insertText(QStringLiteral("destino"), anchor);
    const QString odd = mdexport::toLatex(
        &raw, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY2(odd.contains(QStringLiteral(
                 "\\href{http://e.com/a\\%20b/\\%7Bx\\%7D/\\%C3\\%B1}")),
             qPrintable(odd));
}

// Una lista dentro de una cita seguía siendo parte de la cita en el editor, pero
// el .tex la sacaba fuera (cerraba `quote`, ponía la lista y abría otra `quote`),
// y dos párrafos citados se fundían en uno por falta de línea en blanco.
void TestExporters::latexKeepsQuoteStructure()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral(
        "> Primero.\n>\n> - uno\n> - dos\n>\n> Segundo.\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString());

    QCOMPARE(tex.count(QStringLiteral("\\begin{quote}")), 1);
    QCOMPARE(tex.count(QStringLiteral("\\end{quote}")), 1);
    // La lista queda DENTRO de la cita.
    const int quoteStart = tex.indexOf(QStringLiteral("\\begin{quote}"));
    const int quoteEnd = tex.indexOf(QStringLiteral("\\end{quote}"));
    const int listStart = tex.indexOf(QStringLiteral("\\begin{itemize}"));
    QVERIFY2(listStart > quoteStart && listStart < quoteEnd, qPrintable(tex));
    // Y los dos párrafos citados siguen siendo dos.
    QVERIFY2(tex.contains(QStringLiteral("Primero.\n\n")), qPrintable(tex));

    // Un bloque de código citado también pertenece a la cita.
    QTextDocument withCode;
    withCode.setMarkdown(QStringLiteral("> Mira:\n>\n> ```\n> int x;\n> ```\n>\n> Ya.\n"));
    const QString code = mdexport::toLatex(
        &withCode, mdexport::languageForCode(QStringLiteral("es")), QString());
    QCOMPARE(code.count(QStringLiteral("\\begin{quote}")), 1);
    QVERIFY2(code.indexOf(QStringLiteral("\\begin{Verbatim}"))
                 < code.indexOf(QStringLiteral("\\end{quote}")),
             qPrintable(code));

    // Y `>>` es una cita dentro de otra, no la misma aplanada.
    QTextDocument nested;
    nested.setMarkdown(QStringLiteral("> uno\n>\n> > dos\n>\n> tres\n"));
    const QString deep = mdexport::toLatex(
        &nested, mdexport::languageForCode(QStringLiteral("es")), QString());
    QCOMPARE(deep.count(QStringLiteral("\\begin{quote}")), 2);
    QCOMPARE(deep.count(QStringLiteral("\\end{quote}")), 2);
}

// Una lista numerada que no empieza en 1 (`5. cinco`) salía renumerada desde 1:
// Qt sí conserva el arranque, pero enumerate cuenta desde 1 si no se le mueve el
// contador del nivel.
void TestExporters::latexKeepsOrderedListStart()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("5. cinco\n6. seis\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY2(tex.contains(QStringLiteral("\\begin{enumerate}\n\\setcounter{enumi}{4}")),
             qPrintable(tex));

    // Empezando en 1 no se toca el contador (el caso normal, sin ruido).
    QTextDocument plain;
    plain.setMarkdown(QStringLiteral("1. uno\n2. dos\n"));
    QVERIFY(!mdexport::toLatex(&plain, mdexport::languageForCode(QStringLiteral("es")),
                               QString())
                 .contains(QStringLiteral("setcounter")));
}

// Los super/subíndices que NO son fórmula (`x^2^`, `H~2~O` de mdsupsub, y las
// referencias de nota al pie) viven en el documento como `verticalAlignment`, sin
// propiedades de math. inlineLatex solo miraba las propiedades de math, así que
// salían a ras de línea: «H2O» en vez de H₂O. En el editor, y en DOCX/HTML/ODF, sí
// se veían elevados; el LaTeX era el único que los perdía.
void TestExporters::latexKeepsSuperAndSubscript()
{
    QTextEdit edit;  // pipeline real: mdsupsub necesita su pasada de render
    mdrender::setMarkdownWithExtensions(
        &edit, QStringLiteral("Agua H~2~O y potencia x^2^ junto a $y_1$.\n"));
    const QString tex = mdexport::toLatex(
        edit.document(), mdexport::languageForCode(QStringLiteral("es")), QString());

    QVERIFY2(tex.contains(QStringLiteral("H\\textsubscript{2}O")), qPrintable(tex));
    QVERIFY2(tex.contains(QStringLiteral("x\\textsuperscript{2}")), qPrintable(tex));
    // Y la fórmula de verdad sigue emitiéndose como matemática, no como texto
    // elevado (sus runs también llevan verticalAlignment: no deben confundirse).
    QVERIFY2(tex.contains(QStringLiteral("$y_1$")), qPrintable(tex));
    QVERIFY(!tex.contains(QStringLiteral("\\textsubscript{1}")));
}

// Lo escrito con el formato de una fórmula no es de ella, y se perdía.
void TestExporters::textNextToAFormulaIsExported()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("a $x^2$ b y $\\frac{a}{b}$ c\n"));
    const auto groups = mdmath::mathGroupBounds(edit.document());
    for (qsizetype i = groups.size() - 1; i >= 0; --i) {
        QTextCursor c(edit.document());
        c.setPosition(groups.at(i).second);
        c.insertText(QStringLiteral("SOL"), c.charFormat());
    }
    const QString tex = mdexport::toLatex(
        edit.document(), mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY2(tex.contains(QStringLiteral("a $x^2$SOL b y $\\frac{a}{b}$SOL c")), qPrintable(tex));
    const std::unique_ptr<QTextDocument> clone(mdexport::cloneForExport(edit.document()));
    QVERIFY(clone->toPlainText().contains(QStringLiteral("x2SOL b")));
    QCOMPARE(clone->toPlainText().count(QStringLiteral("SOL")), 2);
}

void TestExporters::latexFormulasHaveNoBlankLines()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("$$\na\n\nb\n$$\n"));
    const QString tex = mdexport::toLatex(
        edit.document(), mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY2(tex.contains(QStringLiteral("$$a\nb$$")), qPrintable(tex));
}

void TestExporters::latexHeadingNotDoublyBold()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Encabezado\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY(tex.contains(QStringLiteral("\\section{Encabezado}")));
    QVERIFY(!tex.contains(QStringLiteral("\\section{\\textbf{")));
}

void TestExporters::latexSanitizesHighUnicode()
{
    QTextDocument doc;
    // ✅ (U+2705) rompía pdflatex; un emoji arbitrario (🚀) debe omitirse; la raya
    // — y los acentos deben conservarse.
    doc.setMarkdown(QStringLiteral("✅ hecho — cañón 🚀\n\n```\ncode ✅ x\n```\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY(!tex.contains(QChar(0x2705)));        // ✅ ya no aparece crudo
    QVERIFY(!tex.contains(QStringLiteral("🚀")));  // 🚀 omitido (es astral: QChar no lo
                                                  // representa, hay que comparar el QString)
    QVERIFY(tex.contains(QStringLiteral("\\checkmark")));  // ✅ → símbolo LaTeX
    QVERIFY(tex.contains(QString::fromUtf8("cañón")));     // acentos intactos
    QVERIFY(tex.contains(QString::fromUtf8("—")));         // raya intacta
    // También en el código, donde `$` es un signo más.
    QVERIFY(tex.contains(QStringLiteral("code \\ensuremath{\\checkmark} x")));
    // Preámbulo portable entre motores.
    QVERIFY(tex.contains(QStringLiteral("\\usepackage{iftex}")));
    QVERIFY(tex.contains(QStringLiteral("\\usepackage{fontspec}")));
}

// Los ideogramas NO son un símbolo suelto que se pueda descartar: descartarlos era
// exportar un .tex sin el texto del documento, y en silencio. Se conservan, el
// preámbulo se prepara para ellos y toLatex lo cuenta para que se pueda avisar.
void TestExporters::latexKeepsCjkAndAsksForUnicodeEngine()
{
    QTextDocument doc;
    doc.setMarkdown(QString::fromUtf8(u8"# 标题\n\n中文文本 y texto español.\n\n```\n// 注释\n```\n"));
    mdexport::LatexIssues issues;
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString::fromUtf8(u8"文档"),
        QString(), &issues);

    QVERIFY(issues.needsUnicodeEngine);
    QCOMPARE(issues.droppedSymbols, 0);
    // El texto está: en el cuerpo, en el encabezado, en el título y en el código.
    QVERIFY(tex.contains(QString::fromUtf8(u8"中文文本")));
    QVERIFY(tex.contains(QString::fromUtf8(u8"\\section{标题}")));
    QVERIFY(tex.contains(QString::fromUtf8(u8"\\title{文档}")));
    QVERIFY(tex.contains(QString::fromUtf8(u8"注释")));
    QVERIFY(tex.contains(QString::fromUtf8(u8"texto español")));  // lo latino, intacto
    // Preámbulo: ctex en la rama Unicode y un error legible en la de pdflatex (que
    // no puede componer ideogramas de ninguna manera).
    QVERIFY(tex.contains(QStringLiteral("\\usepackage[UTF8]{ctex}")));
    QVERIFY(tex.contains(QStringLiteral("\\errmessage{")));
    QVERIFY(tex.contains(QStringLiteral("xelatex")));
    // El mensaje de TeX va sin acentos a propósito (lo compone el propio TeX).
    const int err = tex.indexOf(QStringLiteral("\\errmessage{"));
    const QString msg = tex.mid(err, tex.indexOf(QLatin1Char('}'), err) - err);
    for (const QChar c : msg)
        QVERIFY2(c.unicode() < 128, qPrintable(msg));
    // Un documento sin ideogramas no arrastra nada de esto.
    QTextDocument plain;
    plain.setMarkdown(QStringLiteral("Solo texto.\n"));
    mdexport::LatexIssues none;
    const QString latin = mdexport::toLatex(
        &plain, mdexport::languageForCode(QStringLiteral("es")), QString(), QString(), &none);
    QVERIFY(!none.needsUnicodeEngine);
    QVERIFY(!latin.contains(QStringLiteral("ctex")));
    QVERIFY(latin.contains(QStringLiteral("\\usepackage[utf8]{inputenc}")));  // portable
}

// Quién decide el preámbulo: lo que el documento TRAE, no el idioma con el que se
// exporta. Parece que debería ser el idioma —sus rótulos son ideogramas—, y por ahí
// se empezó; pero este serializador no emite ni \tableofcontents ni \caption, así que
// esos rótulos no llegan a aparecer, y forzar el motor Unicode por el idioma le
// quitaba pdflatex a un documento que compila perfectamente con él. Comprobado con
// los dos motores sobre el .tex que sale de aquí.
void TestExporters::latexPreambleFollowsTheTextNotTheLanguage()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Zhongwen\n\nDocumento en chino escrito en pinyin.\n"));
    mdexport::LatexIssues issues;
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("zh_CN")), QString(), QString(), &issues);

    // El idioma sí llega: babel lo lleva con la sintaxis que el chino necesita.
    QVERIFY(tex.contains(QStringLiteral("\\usepackage[provide=*,chinese]{babel}")));
    // Pero el documento sigue siendo portable: sin ideogramas, no hay nada que pedirle
    // a xelatex.
    QVERIFY(!issues.needsUnicodeEngine);
    QVERIFY(!tex.contains(QStringLiteral("ctex")));
    QVERIFY(tex.contains(QStringLiteral("\\usepackage[utf8]{inputenc}")));

    // Con un solo ideograma en el cuerpo, el mismo idioma sí arrastra ctex, y va
    // ANTES que babel para que los rótulos los siga fijando el idioma del documento.
    QTextDocument han;
    han.setMarkdown(QString::fromUtf8("# 中文\n"));
    mdexport::LatexIssues hanIssues;
    const QString hanTex = mdexport::toLatex(
        &han, mdexport::languageForCode(QStringLiteral("zh_CN")), QString(), QString(), &hanIssues);
    QVERIFY(hanIssues.needsUnicodeEngine);
    QVERIFY(hanTex.indexOf(QStringLiteral("{ctex}"))
            < hanTex.indexOf(QStringLiteral("{babel}")));
}

// Qué escrituras CJK trae el documento, que es lo que hay que preguntarle luego a
// las fuentes del sistema. Se distinguen las tres porque no se cubren entre sí:
// tener una fuente china instalada no dibuja el hangul de un documento coreano.
void TestExporters::cjkScriptsAreDetectedOnePerWritingSystem()
{
    const auto scriptsOf = [](const QString &markdown) {
        QTextDocument doc;
        doc.setMarkdown(markdown);
        return mdexport::cjkScriptsIn(&doc);
    };

    // El caso de casi todos los documentos: nada que comprobar.
    const mdexport::CjkScripts none = scriptsOf(QStringLiteral("Texto **normal** en español.\n"));
    QVERIFY(!none.any());

    const mdexport::CjkScripts han = scriptsOf(QString::fromUtf8("# 中文\n\nmezclado con español\n"));
    QVERIFY(han.han);
    QVERIFY(!han.kana);
    QVERIFY(!han.hangul);

    // El japonés lleva kana Y kanji: los kanji son ideogramas, así que marca las dos.
    const mdexport::CjkScripts ja = scriptsOf(QString::fromUtf8("日本語のテキスト\n"));
    QVERIFY(ja.kana);
    QVERIFY(ja.han);

    const mdexport::CjkScripts ko = scriptsOf(QString::fromUtf8("한국어 텍스트\n"));
    QVERIFY(ko.hangul);
    QVERIFY(!ko.han);
    QVERIFY(!ko.kana);

    // La puntuación de ancho completo acompaña a las tres y no dice a cuál: no marca
    // escritura por su cuenta. Si lo hiciera, un «，» suelto en un documento en
    // español sacaría un aviso sobre fuentes chinas que no viene a cuento.
    QVERIFY(!scriptsOf(QString::fromUtf8("Texto con una coma ancha， y ya\n")).any());
    // Pero acompañando a un ideograma, lo que manda es el ideograma.
    QVERIFY(scriptsOf(QString::fromUtf8("中文，好\n")).han);
    // El documento nulo no revienta (rutas de exportación sin documento).
    QVERIFY(!mdexport::cjkScriptsIn(nullptr).any());
}

// La misma regla que `cjkScriptsIn` aplica al aviso de fuentes tiene que valer para
// el preámbulo: la puntuación CJK y las formas de ancho completo acompañan a las tres
// escrituras y no son ninguna. Un «，» pegado en un documento en español le cambiaba
// el preámbulo entero —ctex, `\errmessage` en la rama de pdfTeX y un aviso de que hay
// que compilar con xelatex— a un documento sin una sola letra china.
void TestExporters::latexCompanionCharsDoNotForceTheCjkPreamble()
{
    QTextDocument doc;
    doc.setMarkdown(QString::fromUtf8(u8"Una coma pegada de otro sitio， y ya está.\n"));
    mdexport::LatexIssues issues;
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString(), QString(), &issues);

    QVERIFY(!issues.needsUnicodeEngine);
    QVERIFY(!tex.contains(QStringLiteral("ctex")));
    QVERIFY(tex.contains(QStringLiteral("\\usepackage[utf8]{inputenc}")));  // sigue portable
    // Y el signo no se pierde: se pliega a la forma estrecha, que es la misma coma y
    // esta sí la compone pdflatex.
    QVERIFY(tex.contains(QStringLiteral("otro sitio, y ya")));
    QVERIFY(!tex.contains(QString::fromUtf8(u8"，")));

    // Al plegarse puede caer en un carácter especial de LaTeX: hay que escaparlo, no
    // soltarlo crudo (un `&` suelto es un error de compilación).
    QTextDocument amp;
    amp.setMarkdown(QString::fromUtf8(u8"Uno ＆ dos\n"));
    const QString ampTex =
        mdexport::toLatex(&amp, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY(ampTex.contains(QStringLiteral("Uno \\& dos")));

    // En un documento que SÍ trae la escritura, esa misma puntuación es texto y se
    // conserva tal cual (ctex la compone).
    QTextDocument zh;
    zh.setMarkdown(QString::fromUtf8(u8"中文，好。\n"));
    mdexport::LatexIssues zhIssues;
    const QString zhTex = mdexport::toLatex(
        &zh, mdexport::languageForCode(QStringLiteral("zh_CN")), QString(), QString(), &zhIssues);
    QVERIFY(zhIssues.needsUnicodeEngine);
    QVERIFY(zhTex.contains(QString::fromUtf8(u8"中文，好。")));

    // La regla no puede depender del ORDEN: la coma va ANTES del primer ideograma y
    // tiene que conservarse igual (por eso la escritura se decide antes de serializar).
    QTextDocument before;
    before.setMarkdown(QString::fromUtf8(u8"，中文\n"));
    const QString beforeTex =
        mdexport::toLatex(&before, mdexport::languageForCode(QStringLiteral("zh_CN")), QString());
    QVERIFY(beforeTex.contains(QString::fromUtf8(u8"，中文")));

    // Y un título en chino con el cuerpo en español también cuenta como escritura.
    QTextDocument es;
    es.setMarkdown(QStringLiteral("Cuerpo en español.\n"));
    mdexport::LatexIssues titleIssues;
    mdexport::toLatex(&es, mdexport::languageForCode(QStringLiteral("es")),
                      QString::fromUtf8(u8"文档"), QString(), &titleIssues);
    QVERIFY(titleIssues.needsUnicodeEngine);
}

// Cada bloque se serializa UNA vez. Los encabezados pasaban dos veces por
// inlineLatex (una para el texto y otra para quitarle la negrita), y eso no es
// gratis: contaba dos veces los símbolos descartados y escribía DOS copias de cada
// imagen traída junto al .tex, la segunda huérfana y sin que nadie la referenciara.
void TestExporters::latexSerializesEachBlockOnce()
{
    QTextDocument doc;
    doc.setMarkdown(QString::fromUtf8(u8"# Titulo 🚀\n"));
    mdexport::LatexIssues issues;
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString(), QString(), &issues);
    QCOMPARE(issues.droppedSymbols, 1);  // un cohete, contado una vez
    QVERIFY(tex.contains(QStringLiteral("\\section{Titulo")));

    // Una imagen dentro de un encabezado se trae una sola vez.
    QTemporaryDir srcDir;
    QVERIFY(srcDir.isValid());
    QImage red(10, 10, QImage::Format_RGB32);
    red.fill(Qt::red);
    QVERIFY(red.save(srcDir.filePath(QStringLiteral("pic.png")), "PNG"));

    QTextDocument withImage;
    withImage.setBaseUrl(QUrl::fromLocalFile(srcDir.path() + QLatin1Char('/')));
    withImage.setMarkdown(QStringLiteral("# Titulo ![a](pic.png)\n"));
    QTemporaryDir outDir;
    QVERIFY(outDir.isValid());
    const QString texPath = outDir.filePath(QStringLiteral("salida.tex"));
    mdexport::toLatex(&withImage, mdexport::languageForCode(QStringLiteral("es")),
                      QString(), texPath);
    QVERIFY(QFile::exists(outDir.filePath(QStringLiteral("salida-img1.png"))));
    QVERIFY(!QFile::exists(outDir.filePath(QStringLiteral("salida-img2.png"))));
}

// Lo que sí se descarta (símbolos y emoji) se sigue descartando —rompería
// pdflatex—, pero ahora se cuenta: antes desaparecía sin que nadie se enterara.
void TestExporters::latexReportsDroppedSymbols()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("Cohete 🚀 y otro 🛰\n\n```\ncode 🚀\n```\n"));
    mdexport::LatexIssues issues;
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString(), QString(), &issues);
    QCOMPARE(issues.droppedSymbols, 3);  // dos en la prosa y uno en el bloque de código
    QVERIFY(!issues.needsUnicodeEngine);
    QVERIFY(!tex.contains(QStringLiteral("🚀")));
    // El ✅ tiene equivalente: se convierte, no se descarta (no cuenta como omitido).
    QTextDocument ok;
    ok.setMarkdown(QStringLiteral("✅ hecho\n"));
    mdexport::LatexIssues none;
    mdexport::toLatex(&ok, mdexport::languageForCode(QStringLiteral("es")), QString(),
                      QString(), &none);
    QCOMPARE(none.droppedSymbols, 0);
}

namespace {
// El .tex de un Markdown cargado como en el editor, solo el cuerpo.
QString latexBody(const QString &markdown, mdexport::LatexIssues *issues = nullptr)
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, markdown);
    return mdexport::toLatex(edit.document(), mdexport::languageForCode(QStringLiteral("es")),
                             QString(), QString(), issues)
        .section(QStringLiteral("\\begin{document}\n"), 1);
}
}  // namespace

// Las que siguen salieron de exportar 102 documentos públicos, compilarlos y comparar el texto del
// PDF con el del editor.

// Con la fuente T1 dos guiones seguidos son una raya, y `<<` unas comillas; y babel se comía las
// comillas del español y le cambiaba el punto a los decimales.
void TestExporters::latexKeepsTheSignsOfTheText()
{
    QCOMPARE(latexBody(QStringLiteral("Usa `--op 'x'` y `a << b` -- ya.\n")),
             QStringLiteral("Usa \\texttt{-{}-op \\textquotesingle{}x\\textquotesingle{}} y "
                            "\\texttt{a <{}< b} -{}- ya.\n\n\\end{document}\n"));
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("a\n"));
    const QString es =
        mdexport::toLatex(&doc, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY(es.contains(QStringLiteral("\\PassOptionsToPackage{shorthands=:;!?}{babel}")));
    QVERIFY(es.contains(QStringLiteral("\\spanishdecimal{.}")));
    const QString en =
        mdexport::toLatex(&doc, mdexport::languageForCode(QStringLiteral("en")), QString());
    QVERIFY(!en.contains(QStringLiteral("spanishdecimal")));
}

// Un árbol de directorios se quedaba sin ramas, y un `a → b` sin flecha.
void TestExporters::latexCodeLinesKeepTheirSymbols()
{
    mdexport::LatexIssues issues;
    const QString tex =
        latexBody(QString::fromUtf8("```\n├─ a → b\n╰ x² α\n```\n"), &issues);
    QCOMPARE(issues.droppedSymbols, 0);
    QVERIFY2(tex.contains(QStringLiteral(
                 "\\pmboxdrawuni{251C}\\pmboxdrawuni{2500} a \\ensuremath{\\rightarrow} b\n")),
             qPrintable(tex));
    QVERIFY2(tex.contains(QStringLiteral("\\pmboxdrawuni{2514} x")), qPrintable(tex));
    QVERIFY2(tex.contains(QStringLiteral("\\ensuremath{\\alpha}")), qPrintable(tex));
}

// Un bloque de código o un segundo párrafo cerraban la lista, y la numeración volvía a empezar.
void TestExporters::latexListsKeepWhatIsInside()
{
    const QString tex = latexBody(QStringLiteral(
        "1. uno\n\n   ```\n   x\n   ```\n2. dos\n\n   Más del dos.\n3. tres\n\n   > cita\n"));
    QCOMPARE(tex, QStringLiteral("\\begin{enumerate}\n"
                                 "\\item uno\n\n\\begin{Verbatim}\nx\n\\end{Verbatim}\n"
                                 "\\item dos\n\nMás del dos.\n\n"
                                 "\\item tres\n\\begin{quote}\ncita\n\n\\end{quote}\n"
                                 "\\end{enumerate}\n\\end{document}\n"));

    // Dos listas seguidas son dos.
    const QString two = latexBody(QStringLiteral("- a\n- b\n\n* c\n"));
    QCOMPARE(two.count(QStringLiteral("\\begin{itemize}")), 2);

    // Una tabla en una cita no se sale de ella.
    const QString quoted = latexBody(QStringLiteral("> x\n>\n> | a |\n> |---|\n> | 1 |\n>\n> y\n"));
    QCOMPARE(quoted.count(QStringLiteral("\\begin{quote}")), 1);
}

// Una lista dentro de otra sin ningún `\item` de por medio es un error de LaTeX.
void TestExporters::latexNestedListsOpenOneAtATime()
{
    for (const char *markdown : {"- a\n\n  texto\n\n  - b\n", "1. a\n\n   ```\n   x\n   ```\n\n   - b\n",
                                 "- - a\n", "> - a\n>   - b\n"}) {
        const QString tex = latexBody(QString::fromUtf8(markdown));
        static const QRegularExpression emptyRe(
            QStringLiteral("\\\\begin\\{(?:itemize|enumerate)\\}\n\\\\begin"));
        QVERIFY2(!tex.contains(emptyRe), qPrintable(tex));
        QCOMPARE(tex.count(QStringLiteral("\\begin{")), tex.count(QStringLiteral("\\end{")) - 1);
    }
}

// Una `tabular` no se parte entre páginas ni dentro de una celda: lo que no cabía se perdía.
void TestExporters::latexTablesFitThePage()
{
    const QString narrow = latexBody(QStringLiteral("| a | b |\n|---|--:|\n| 1 | 2 |\n"));
    QVERIFY2(narrow.contains(QStringLiteral("\\begin{longtable}{lr}\n\\hline\n\\textbf{a} & "
                                            "\\textbf{b} \\\\\n\\hline\n\\endhead\n1 & 2 \\\\\n")),
             qPrintable(narrow));

    const QString wide = latexBody(QStringLiteral("| a | b |\n|---|--:|\n| 1 | %1 |\n")
                                       .arg(QStringLiteral("palabra ").repeated(40)));
    static const QRegularExpression partRe(QStringLiteral("dimexpr ([0-9.]+)\\\\linewidth"));
    double sum = 0;
    int columns = 0;
    for (auto it = partRe.globalMatch(wide); it.hasNext(); ++columns)
        sum += it.next().captured(1).toDouble();
    QCOMPARE(columns, 2);
    QVERIFY2(sum > 0.99 && sum < 1.01, qPrintable(wide.left(300)));
    QVERIFY2(wide.contains(QStringLiteral(">{\\raggedleft\\arraybackslash}p{")), qPrintable(wide));

    // Solo la cabecera: no hay nada detrás de lo que repetirla.
    QVERIFY(!latexBody(QStringLiteral("| a |\n|---|\n")).contains(QStringLiteral("\\endhead")));
}

void TestExporters::latexLongWordsCanBreak()
{
    const QString path = QStringLiteral("/usr/share/una/ruta/bastante/larga/de/verdad");
    QVERIFY(latexBody(QLatin1Char('`') + path + QStringLiteral("`\n"))
                .contains(QStringLiteral("/\\allowbreak{}ruta")));
    // Es una sola palabra aunque cambie el formato.
    QVERIFY(latexBody(QStringLiteral("`una/ruta/con`**/dos/formatos/dentro**\n"))
                .contains(QStringLiteral("\\allowbreak{}")));
    // Lo que cabe se queda limpio, y el chino ya se parte solo.
    QVERIFY(!latexBody(QStringLiteral("Una frase normal, con palabras y `una/ruta.txt`.\n"))
                 .contains(QStringLiteral("allowbreak")));
    QVERIFY(!latexBody(QString::fromUtf8("中文").repeated(30) + QLatin1Char('\n'))
                 .contains(QStringLiteral("allowbreak")));
}

void TestExporters::latexLinks()
{
    // Una imagen con enlace lo perdía.
    const QString image = latexBody(QStringLiteral("[![logo](a.png)](http://e.com)\n"));
    QVERIFY2(image.contains(QStringLiteral("\\href{http://e.com}{\\includegraphics")),
             qPrintable(image));

    // Los que van a otro sitio del documento.
    const QString inside = latexBody(QString::fromUtf8(
        "# Qué es\n\n<a id=\"z\"></a>Ver [a](#qué-es), [b](#z) y [c](#nada).\n"));
    QVERIFY2(inside.contains(QString::fromUtf8("\\section{Qué es}\\label{que-es}\n")),
             qPrintable(inside));
    QVERIFY2(inside.contains(QStringLiteral("\\phantomsection\\label{z}Ver \\hyperref[que-es]{a}, "
                                            "\\hyperref[z]{b} y c.")),
             qPrintable(inside));
}

// El cirílico o el hebreo no los compone pdflatex, y un documento con una sola palabra no compilaba.
void TestExporters::latexOtherScriptsAskForUnicodeEngine()
{
    for (const char *text : {"Привет", "שלום", "Ελλάς", "tiếng ử"}) {
        QTextDocument doc;
        doc.setMarkdown(QString::fromUtf8(text));
        mdexport::LatexIssues issues;
        const QString tex = mdexport::toLatex(
            &doc, mdexport::languageForCode(QStringLiteral("es")), QString(), QString(), &issues);
        QVERIFY2(issues.needsUnicodeEngine, text);
        QVERIFY2(tex.contains(QString::fromUtf8(text)), qPrintable(tex));
        QVERIFY(tex.contains(QStringLiteral("\\setmainfont{")));
        QVERIFY(!tex.contains(QStringLiteral("ctex")));
    }
    // Un símbolo suelto no: sigue siendo una fórmula.
    mdexport::LatexIssues issues;
    QVERIFY(latexBody(QString::fromUtf8("El ángulo α.\n"), &issues)
                .contains(QStringLiteral("$\\alpha$")));
    QVERIFY(!issues.needsUnicodeEngine);
    // Una tilde suelta, detrás de su letra, es la letra con tilde.
    QVERIFY(latexBody(QString::fromUtf8("cafe\u0301\n"), &issues).contains(QString::fromUtf8("café")));
    QVERIFY(!issues.needsUnicodeEngine);
}

// Cuenta lo que se escribe, no lo que se ve: el acento de una fórmula es en pantalla una tilde
// suelta, y se tomaba por otra escritura; y de una imagen que falta se escribe su descripción.
void TestExporters::latexScriptsAreThoseOfWhatIsWritten()
{
    for (const char *md : {"$\\hat{x}$, $\\vec{v}$ y $\\underline{a}$\n", "$\\frac{\\hat{x}}{2}$\n"}) {
        mdexport::LatexIssues issues;
        latexBody(QString::fromUtf8(md), &issues);
        QVERIFY2(!issues.needsUnicodeEngine, md);
    }
    for (const char *md : {"![Привет](no.svg)\n", "![图片](no.svg)\n", "$\\frac{\\text{скорость}}{t}$\n"}) {
        mdexport::LatexIssues issues;
        latexBody(QString::fromUtf8(md), &issues);
        QVERIFY2(issues.needsUnicodeEngine, md);
    }
    // De la que sí está no se escribe nada.
    mdexport::LatexIssues issues;
    latexBody(QString::fromUtf8("![Привет](foto.png)\n"), &issues);
    QVERIFY(!issues.needsUnicodeEngine);
}

// 𝛼 es una α con estilo: la α suelta no la compone pdflatex.
void TestExporters::latexStyledGreekIsAFormula()
{
    mdexport::LatexIssues issues;
    const QString body = latexBody(QString::fromUtf8("Con 𝛼, 𝛁 y 𝐀.\n"), &issues);
    QVERIFY2(body.contains(QStringLiteral("$\\alpha$")), qPrintable(body));
    QVERIFY2(body.contains(QStringLiteral("$\\nabla$")), qPrintable(body));
    QVERIFY(!body.contains(QString::fromUtf8("α")));
    QVERIFY(!issues.needsUnicodeEngine);
    QCOMPARE(issues.droppedSymbols, 0);
}

void TestExporters::latexConvertsMathUnicodeToCommands()
{
    QTextDocument doc;
    // Prosa con matemática en Unicode (subíndices, ellipsis, griego, operadores,
    // conjuntos): cruda rompía la compilación pdflatex. Debe salir en modo
    // matemático.
    doc.setMarkdown(QString::fromUtf8(
        u8"La probabilidad P(X₁,…,Xₙ) sobre φ ∈ 𝒞 con ⊕ y Σ⋃ℝ y 𝟙.\n"));
    const QString tex = mdexport::toLatex(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString());
    // El caso concreto del informe: P(X₁,…,Xₙ) → P(X$_{1}$,$\ldots$,X$_{n}$).
    QVERIFY(tex.contains(QStringLiteral("$_{1}$")));
    QVERIFY(tex.contains(QStringLiteral("$_{n}$")));
    QVERIFY(tex.contains(QStringLiteral("$\\ldots$")));
    QVERIFY(tex.contains(QStringLiteral("$\\varphi$")));
    QVERIFY(tex.contains(QStringLiteral("$\\in$")));
    QVERIFY(tex.contains(QStringLiteral("$\\mathcal{C}$")));
    QVERIFY(tex.contains(QStringLiteral("$\\oplus$")));
    QVERIFY(tex.contains(QStringLiteral("$\\Sigma$")));
    QVERIFY(tex.contains(QStringLiteral("$\\bigcup$")));
    QVERIFY(tex.contains(QStringLiteral("$\\mathbb{R}$")));
    QVERIFY(tex.contains(QStringLiteral("$\\mathbf{1}$")));
    // Ya no quedan los caracteres crudos que abortaban pdflatex.
    QVERIFY(!tex.contains(QChar(0x2081)));  // ₁
    QVERIFY(!tex.contains(QChar(0x2099)));  // ₙ
    QVERIFY(!tex.contains(QChar(0x2026)));  // …
    QVERIFY(!tex.contains(QChar(0x03C6)));  // φ
    QVERIFY(!tex.contains(QChar(0x2208)));  // ∈
    QVERIFY(!tex.contains(QChar(0x2295)));  // ⊕
    QVERIFY(!tex.contains(QChar(0x211D)));  // ℝ
    QVERIFY(!tex.contains(QString::fromUtf8(u8"𝒞")));  // astral
    QVERIFY(!tex.contains(QString::fromUtf8(u8"𝟙")));  // astral
}

void TestExporters::latexFormulasUseCommands_data()
{
    QTest::addColumn<QString>("tex");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char *tex, const char *expected) {
        QTest::newRow(tex) << QString::fromUtf8(tex) << QString::fromUtf8(expected);
    };
    row("x_1^2 + \\frac{a}{b}", "x_1^2 + \\frac{a}{b}");
    row("α ≤ β", "\\alpha \\leq \\beta");
    row("αx × y", "\\alpha x \\times y");
    row("\\hat{α}", "\\hat{\\alpha}");
    row("x²³ + y₁²", "x^{23} + y_{1}^{2}");  // dos exponentes seguidos son un error
    row("3° − 1", "3^{\\circ} - 1");
    row("f′(x)", "f'(x)");
    row("x^ℝ", "x^{\\mathbb{R}}");
    row("Α + ο", "{\\mathrm{A}} + {o}");
    row("x\u0302 α\u0304", "{\\hat{x}} {\\bar{\\alpha}}");
    row("v_{máx}", "v_{m\\textit{á}x}");
    row("v_{ср}", "v_{\\textit{ср}}");
    row("\\mathrm{ср}", "\\mathrm{\\text{ср}}");
    row("\\text{si α, sí} = ά", "\\text{si $\\alpha$, sí} = {\\acute{\\alpha}}");
    row("50% # \\%", "50\\% \\# \\%");
    // Dos exponentes de la misma base, los haya escrito quien los haya escrito.
    row("f²'(x)", "f^{2}{}'(x)");
    row("x²′", "x^{2}{}'");
    row("χ²^*", "\\chi^{2}{}^*");
    row("x^2²", "x^2{}^{2}");
    row("x^n²", "x^n{}^{2}");
    row("x^{2}°", "x^{2}{}^{\\circ}");
    row("x^\\mathbb{R}²", "x^\\mathbb{R}{}^{2}");
    row("x_i^2 + x_1² + f''^2 + f'²", "x_i^2 + x_1^{2} + f''^2 + f'^{2}");
    row("f' ^2 + x^\\frac{a}{b}²", "f' {}^2 + x^\\frac{a}{b}{}^{2}");
    row("x^²y²", "x^{^{2}}y^{2}");
    row("{x²}^2 + \\frac{a²}{b²}²", "{x^{2}}^2 + \\frac{a^{2}}{b^{2}}^{2}");
}

// Sin el signo, `$$` abría una fórmula de bloque y a `x_` le faltaba el subíndice.
void TestExporters::latexFormulaOfAnUnknownSign()
{
    mdexport::LatexIssues issues;
    const QString body =
        latexBody(QString::fromUtf8("a $♥$ b $x_😀$ c $\\hat{😀}y$ d\n"), &issues);
    QVERIFY2(body.startsWith(QStringLiteral("a ${}$ b $x_{}$ c $\\hat{{}}y$ d\n")), qPrintable(body));
    QCOMPARE(issues.droppedSymbols, 3);
}

// Las fuentes de las fórmulas no tienen `α` ni `≤`: pdflatex se detenía y xelatex los perdía.
void TestExporters::latexFormulasUseCommands()
{
    QFETCH(QString, tex);
    QFETCH(QString, expected);
    mdexport::LatexIssues issues;
    const QString body = latexBody(QLatin1Char('$') + tex + QStringLiteral("$\n"), &issues);
    QCOMPARE(body.section(QStringLiteral("\n\n"), 0, 0),
             QLatin1Char('$') + expected + QLatin1Char('$'));
    QCOMPARE(issues.needsUnicodeEngine, tex.contains(QString::fromUtf8("ср")));
    QCOMPARE(issues.droppedSymbols, 0);
}

void TestExporters::latexDisplayFormulas_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QString>("expected");
    const auto row = [](const char *name, const char *markdown, const char *expected) {
        QTest::newRow(name) << QString::fromUtf8(markdown) << QString::fromUtf8(expected);
    };
    row("align", "$$\n\\begin{align}\na &= b \\\\\nc &= d\n\\end{align}\n$$\n",
        "\\begin{document}\n\\begin{align}\na &= b \\\\\nc &= d\n\\end{align}\n\n");
    row("align y algo más", "$$\\begin{align*} a &= b \\end{align*} \\quad x$$\n",
        "$$\\begin{aligned} a &= b \\end{aligned} \\quad x$$");
    row("split", "$$\\begin{split} a &= b \\end{split}$$\n",
        "$$\\begin{aligned} a &= b \\end{aligned}$$");
    row("línea en blanco", "$$\n\\frac{a}{b}\n\n+c\n$$\n", "$$\\frac{a}{b}\n+c$$");
    row("número", "$$x \\tag{1}$$\n", "\\begin{equation*}x \\tag{1}\\end{equation*}");
    // En una celda no cabe una fórmula en su propia línea.
    row("comentario al final", "$$\na = b\n+ c % nota\n$$\n", "$$a = b\n+ c % nota\n$$");
    row("align dentro de equation",
        "$$\\begin{equation}\\begin{align}a&=b\\\\c&=d\\end{align}\\end{equation}$$\n",
        "\\begin{document}\n\\begin{align}a&=b\\\\c&=d\\end{align}\n\n");
    row("align y algo más dentro de equation",
        "$$\\begin{equation}x \\begin{align}a&=b\\end{align}\\tag{2}\\end{equation}$$\n",
        "\n\\begin{equation}x \\begin{aligned}a&=b\\end{aligned}\\tag{2}\\end{equation}\n");
    row("número con llaves", "$$x\\tag{\\text{a}}$$\n",
        "\\begin{equation*}x\\tag{\\text{a}}\\end{equation*}");
    row("número dentro de otra cosa", "$$\\begin{align}a \\tag{1}\\end{align} + b$$\n",
        "$$\\begin{aligned}a \\qquad\\text{(1)}\\end{aligned} + b$$");
    row("celda", "| a |\n|---|\n| $$x^2$$ |\n", "\n$\\displaystyle x^2$ \\\\");
    row("align en una celda", "| a |\n|---|\n| $$\\begin{align} a &= b\\end{align}$$ |\n",
        "\n$\\displaystyle \\begin{aligned} a &= b\\end{aligned}$ \\\\");
}

void TestExporters::latexDisplayFormulas()
{
    QFETCH(QString, markdown);
    QFETCH(QString, expected);
    const QString tex = QStringLiteral("\\begin{document}\n") + latexBody(markdown);
    QVERIFY2(tex.contains(expected), qPrintable(tex));
}

// Las mayúsculas griegas iguales a una latina no tienen orden, y salían tal cual sin avisar.
void TestExporters::latexStyledAlphabetsNeverReachTheFile()
{
    for (char32_t cp = 0x1D400; cp <= 0x1D7FF; ++cp) {
        if (QChar::category(cp) == QChar::Other_NotAssigned)
            continue;
        mdexport::LatexIssues issues;
        const QString body = latexBody(QString::fromUcs4(&cp, 1) + QLatin1Char('\n'), &issues);
        const bool ascii = std::all_of(body.begin(), body.end(),
                                       [](QChar c) { return c.unicode() < 0x80; });
        QVERIFY2(ascii && !issues.needsUnicodeEngine && issues.droppedSymbols == 0,
                 qPrintable(QString::number(cp, 16) + body));
    }
    // Las dos formas de una letra son signos distintos.
    QVERIFY(latexBody(QString::fromUtf8("𝜋 𝜛 𝜑 𝜙 𝜀 𝜖 𝜅 𝜘\n"))
                .startsWith(QStringLiteral("$\\pi$ $\\varpi$ $\\varphi$ $\\phi$ $\\varepsilon$ "
                                           "$\\epsilon$ $\\kappa$ $\\varkappa$")));
}

void TestExporters::latexTextThatStoppedTheCompilation()
{
    // Un salto sin línea que terminar.
    QVERIFY(latexBody(QStringLiteral("\\\nfoo\n")).startsWith(QStringLiteral("\\leavevmode \\newline")));
    QVERIFY(latexBody(QStringLiteral("- \\\n  foo\n"))
                .contains(QStringLiteral("\\item \\leavevmode \\newline")));
    QVERIFY(!latexBody(QStringLiteral("a\\\nfoo\n")).contains(QStringLiteral("\\leavevmode")));

    // Los colores de una terminal.
    const QString terminal = latexBody(QStringLiteral("```\n\x1b[31mrojo\x7f\n```\n\nx\x07y\x0cz\n"));
    QVERIFY2(terminal.contains(QStringLiteral("\n[31mrojo\n")), qPrintable(terminal));
    QVERIFY2(terminal.contains(QStringLiteral("xyz")), qPrintable(terminal));

    // Un emoji que para Unicode es una letra o una marca no pide otro motor.
    mdexport::LatexIssues issues;
    const QString emoji = latexBody(QString::fromUtf8("ℹ\uFE0F Nota y 1\uFE0F\u20E3\n"), &issues);
    QVERIFY2(emoji.startsWith(QStringLiteral("(i) Nota y 1\n")), qPrintable(emoji));
    QVERIFY(!issues.needsUnicodeEngine);
    QCOMPARE(issues.droppedSymbols, 1);

    // En español, `\%` cambia los espacios que tiene alrededor.
    QVERIFY(latexBody(QStringLiteral("`%n %d` y 5 %\n"))
                .startsWith(QStringLiteral("\\texttt{\\symbol{37}n \\symbol{37}d} y 5 \\%")));
}

// Las palabras del hebreo y del árabe salían en orden inverso.
void TestExporters::latexRightToLeftText()
{
    QTextDocument doc;
    doc.setMarkdown(QString::fromUtf8("שלום Hello world 12 עולם\n\nCon שלום עולם, y fin.\n"));
    const QString tex =
        mdexport::toLatex(&doc, mdexport::languageForCode(QStringLiteral("es")), QString());
    QVERIFY2(tex.contains(QString::fromUtf8(
                 "{\\raggedleft \\textRL{שלום \\textLR{Hello world 12} עולם}\\par}\n")),
             qPrintable(tex));
    QVERIFY2(tex.contains(QString::fromUtf8("Con \\textRL{שלום עולם}, y fin.")), qPrintable(tex));
    QVERIFY(tex.contains(QStringLiteral("\\TeXXeTstate=1")));

    // XeTeX y LuaTeX solo giran lo que se les dice: los números, al derecho; los paréntesis, uno a
    // uno y por el otro lado.
    const auto line = [](const char *markdown) {
        QString body = latexBody(QString::fromUtf8(markdown) + QLatin1Char('\n'));
        body = body.section(QStringLiteral("\n\n"), 0, 0);
        return body.remove(QStringLiteral("{\\raggedleft ")).remove(QStringLiteral("\\par}"));
    };
    const auto is = [&line](const char *markdown, const char *expected) {
        QCOMPARE(line(markdown), QString::fromUtf8(expected));
    };
    is("פרק 2024: שלום", "\\textRL{פרק \\textLR{2024}: שלום}");
    is("טלפון 03-1234567", "\\textRL{טלפון \\textLR{03-1234567}}");
    is("بسعر 15 - 20 و 2024/01/02",
       "\\textRL{بسعر \\textLR{15} - \\textLR{20} و \\textLR{2024/01/02}}");
    is("ממשק (API) חדש", "\\textRL{ממשק \\textLR{)}\\textLR{API}\\textLR{(} חדש}");
    is("Ver (שלום 12), y 5 (a).", "Ver (\\textRL{שלום \\textLR{12}}), y 5 (a).");
    is("אב Foo (x) גד", "\\textRL{אב \\textLR{Foo (x)} גד}");
    // El tramo va por fuera de la negrita y del enlace: por trozos, las palabras salían al revés.
    is("אב one **two** three גד", "\\textRL{אב \\textLR{one \\textbf{two} three} גד}");
    is("אב [one גד](http://e.com) two",
       "\\textRL{אב \\textLR{\\href{http://e.com}{one}}\\href{http://e.com}{ גד} \\textLR{two}}");
    is("קוד `f(x)` סוף $a+b$", "\\textRL{קוד \\textLR{\\texttt{f(x)}} סוף \\textLR{$a+b$}}");
    QVERIFY(!latexBody(QString::fromUtf8("Привет\n")).contains(QStringLiteral("\\textRL")));
}

// La columna estrecha partía «ESTADO» en dos con sitio de sobra en la de al lado.
void TestExporters::latexColumnsHoldTheirWords()
{
    const QString lines = QStringLiteral("palabra ").repeated(30);
    const QString tex = latexBody(
        QStringLiteral("| ID | NOMBRE | ESTADO | Texto |\n|---|---|---|---|\n"
                       "| 1 | MARGARITA | **ACTIVO** | %1 |\n").arg(lines));
    QVERIFY2(!tex.contains(QStringLiteral("allowbreak")), qPrintable(tex));

    // Con muchas columnas, letra más pequeña y menos separación: se montaban unas en otras.
    QString header = QStringLiteral("| Turno |");
    QString rule = QStringLiteral("|---|");
    QString row = QStringLiteral("| Ana |");
    for (int day = 1; day <= 31; ++day) {
        header += QStringLiteral(" %1 |").arg(day);
        rule += QStringLiteral("---|");
        row += QStringLiteral(" T |");
    }
    const QString month = latexBody(header + QLatin1Char('\n') + rule + QLatin1Char('\n') + row);
    QVERIFY2(month.contains(QStringLiteral("{\\tiny\\setlength{\\tabcolsep}")), qPrintable(month));
    QVERIFY2(!month.contains(QStringLiteral("allowbreak")), qPrintable(month));

    QVERIFY(!month.contains(QStringLiteral("landscape")));

    // Si de pie hay que partir palabras, en una página apaisada; también dentro de una cita.
    const QString months = latexBody(QString::fromUtf8(
        "| Año | Enero | Febrero | Marzo | Abril | Mayo | Junio | Julio | Agosto | Septiembre "
        "| Octubre | Noviembre | Diciembre |\n|---|---|---|---|---|---|---|---|---|---|---|---|---|\n"
        "| 2024 | 1234 | 1234 | 1234 | 1234 | 1234 | 1234 | 1234 | 1234 | 1234 | 1234 | 1234 | 1234 |\n"));
    for (const char *whole : {"Año", "Enero", "Marzo", "Abril", "Mayo", "Junio", "Julio", "Agosto",
                              "Febrero", "Octubre", "2024", "1234", "Septiembre", "Diciembre"})
        QVERIFY2(months.contains(QString::fromUtf8(whole)), qPrintable(months));
    QVERIFY2(!months.contains(QStringLiteral("allowbreak")), qPrintable(months));
    QVERIFY(months.contains(QStringLiteral("\\begin{landscape}")));
    QVERIFY(months.contains(QStringLiteral("\\end{landscape}")));

    // Y si ni así, repartidas en varias tablas con la primera columna en todas.
    const auto wide = [](int columns, const QString &word) {
        QString head = QStringLiteral("| Fila");
        QString rule = QStringLiteral("|---");
        QString cells = QStringLiteral("| [Ana](#x)");
        for (int c = 1; c <= columns; ++c) {
            head += QStringLiteral(" | %1%2").arg(word).arg(c);
            rule += QStringLiteral(" | ---");
            cells += QStringLiteral(" | v%1").arg(c);
        }
        return head + QStringLiteral(" |\n") + rule + QStringLiteral(" |\n") + cells + QStringLiteral(" |");
    };
    for (const auto &[columns, word] : {std::pair(30, QStringLiteral("col")),
                                        std::pair(12, QStringLiteral("responsabilidade"))}) {
        const QString parts = latexBody(wide(columns, word));
        QVERIFY2(!parts.contains(QStringLiteral("allowbreak")), qPrintable(parts));
        QVERIFY(!parts.contains(QStringLiteral("landscape")));
        const qsizetype tables = parts.count(QStringLiteral("\\begin{longtable}"));
        QVERIFY2(tables > 1, qPrintable(parts));
        QCOMPARE(parts.count(QStringLiteral("Ana")), tables);
        QCOMPARE(parts.count(QStringLiteral("\\endhead")), tables);
        for (int c = 1; c <= columns; ++c) {
            static const QString kCell = QStringLiteral("\\bv%1\\b");
            QCOMPARE(parts.count(QRegularExpression(kCell.arg(c))), 1);
        }
    }
    // El destino de un enlace, en una sola: dos etiquetas iguales son un aviso al compilar.
    const QString labelled = latexBody(wide(30, QStringLiteral("col")).replace(QStringLiteral("[Ana](#x)"),
                                                                         QStringLiteral("<a id=\"x\"></a>Ana"))
                                       + QStringLiteral("\n\n[ver](#x)"));
    QCOMPARE(labelled.count(QStringLiteral("\\label{")), 1);
    // El margen de una tabla citada no pasa a las de después.
    QVERIFY(latexBody(QStringLiteral("> |a|\n> |---|\n> |1|"))
                .contains(QRegularExpression(QStringLiteral("\\{\\\\setlength\\{\\\\LTleft\\}[^}]*\\}[\\s\\S]*longtable\\}\\n\\}"))));
}

// «Mermaid no está instalado» es para quien edita; la imagen de un diagrama sí se exporta.
void TestExporters::diagramNoticesAreNotExported()
{
    QTextDocument doc;
    QTextCursor c(&doc);
    c.insertText(QStringLiteral("antes"));
    const auto preview = [&c](bool notice) {
        QTextBlockFormat format;
        format.setProperty(mddiagram::PreviewBlockProperty, true);
        format.setProperty(mddiagram::PreviewPlaceholderProperty, notice);
        if (notice)
            format.setProperty(mddiagram::PreviewTextProperty, QStringLiteral("AVISO"));
        c.insertBlock(format);
    };
    preview(true);
    c.insertText(QStringLiteral("AVISO"));
    preview(false);
    c.insertText(QStringLiteral("imagen"));
    c.insertBlock(QTextBlockFormat());
    c.insertText(QStringLiteral("después"));

    const std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(&doc));
    QCOMPARE(flat->toPlainText(), QStringLiteral("antes\nimagen\ndespués"));
    const QString tex = mdexport::toLatex(&doc, mdexport::Language{}, QString());
    QVERIFY2(tex.contains(QStringLiteral("antes\n\nimagen\n\ndespués")), qPrintable(tex));
    QVERIFY(doc.toPlainText().contains(QStringLiteral("AVISO")));  // el del editor no se toca
}

void TestExporters::latexBundlesImagesSelfContained()
{
    // Carpeta del «.md»: un JPG real en disco + una baseUrl que lo resuelva.
    QTemporaryDir srcDir;
    QVERIFY(srcDir.isValid());
    QImage red(40, 20, QImage::Format_RGB32);
    red.fill(Qt::red);
    const QString jpgSrc = srcDir.filePath(QStringLiteral("foto.jpg"));
    QVERIFY(red.save(jpgSrc, "JPG"));
    QByteArray jpgBytes;
    {
        QFile f(jpgSrc);
        QVERIFY(f.open(QIODevice::ReadOnly));
        jpgBytes = f.readAll();
    }

    QTextDocument doc;
    doc.setBaseUrl(QUrl::fromLocalFile(srcDir.path() + QLatin1Char('/')));
    // SVG inyectado como recurso (no incluible → se rasteriza; sin depender de qsvg).
    // resource() resuelve el nombre contra baseUrl, así que se registra bajo la URL
    // resuelta (en la app real el SVG se carga del disco por esa misma ruta).
    doc.addResource(QTextDocument::ImageResource,
                    doc.baseUrl().resolved(QUrl(QStringLiteral("diagrama.svg"))), red);
    QTextCursor cur(&doc);
    QTextImageFormat svg;
    svg.setName(QStringLiteral("diagrama.svg"));
    cur.insertImage(svg);
    cur.insertText(QStringLiteral("\n"));
    QTextImageFormat jpg;
    jpg.setName(QStringLiteral("foto.jpg"));
    cur.insertImage(jpg);

    // Exporta el .tex a OTRA carpeta, distinta de la del .md/imágenes.
    QTemporaryDir outDir;
    QVERIFY(outDir.isValid());
    const QString texPath = outDir.filePath(QStringLiteral("salida.tex"));
    const QString tex = mdexport::toLatex(&doc, mdexport::Language{}, QString(), texPath);

    // SVG → PNG rasterizado junto al .tex.
    QVERIFY(tex.contains(QStringLiteral("max height=0.9\\textheight]{salida-img1.png}")));
    QVERIFY(QFile::exists(outDir.filePath(QStringLiteral("salida-img1.png"))));
    // JPG incluible → COPIA byte a byte junto al .tex, conservando la extensión.
    QVERIFY(tex.contains(QStringLiteral("max height=0.9\\textheight]{salida-img2.jpg}")));
    const QString copied = outDir.filePath(QStringLiteral("salida-img2.jpg"));
    QVERIFY(QFile::exists(copied));
    QByteArray copiedBytes;
    {
        QFile f(copied);
        QVERIFY(f.open(QIODevice::ReadOnly));
        copiedBytes = f.readAll();
    }
    QCOMPARE(copiedBytes, jpgBytes);  // copia exacta, sin re-encode
    // Ya no quedan referencias a las rutas originales.
    QVERIFY(!tex.contains(QStringLiteral("diagrama.svg")));
    QVERIFY(!tex.contains(QStringLiteral("{foto.jpg}")));

    // Sin ruta de salida (p.ej. otros tests): conducta previa — referencia directa
    // las incluibles y deja un marcador inocuo para las que no.
    const QString noOut = mdexport::toLatex(&doc, mdexport::Language{}, QString());
    QVERIFY(noOut.contains(QStringLiteral("\\texttt{[imagen: diagrama.svg]}")));
    QVERIFY(noOut.contains(QStringLiteral("{foto.jpg}")));
}

void TestExporters::odfStylesCarryLanguage()
{
    const QByteArray xml =
        mdexport::odfStylesXml(mdexport::languageForCode(QStringLiteral("fr")));
    QVERIFY(xml.contains("fo:language=\"fr\""));
    QVERIFY(xml.contains("fo:country=\"FR\""));
    QVERIFY(xml.contains("style:default-style"));
}

void TestExporters::odfMetaCarriesLanguageAndTitle()
{
    const QByteArray xml = mdexport::odfMetaXml(
        mdexport::languageForCode(QStringLiteral("it")), QStringLiteral("Mi Doc"));
    QVERIFY(xml.contains("<dc:language>it-IT</dc:language>"));
    QVERIFY(xml.contains("<dc:title>Mi Doc</dc:title>"));
}

void TestExporters::odfManifestListsExtraFiles()
{
    const QByteArray manifest =
        "<?xml version=\"1.0\"?>\n<manifest:manifest>\n"
        " <manifest:file-entry manifest:full-path=\"content.xml\"/>\n"
        "</manifest:manifest>\n";
    const QByteArray out = mdexport::odfManifestWithLanguageFiles(manifest);
    QVERIFY(out.contains("full-path=\"styles.xml\""));
    QVERIFY(out.contains("full-path=\"meta.xml\""));
    QVERIFY(out.contains("</manifest:manifest>"));
}

void TestExporters::docxDocumentConstructs()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral(
        "# Título\n\n**negrita** *cursiva* `codigo`\n\n"
        "[enlace](https://example.com)\n\n"
        "- uno\n- dos\n\n> cita\n\n| a | b |\n|---|---|\n| 1 | 2 |\n"));
    QList<mdexport::DocxHyperlink> links;
    const QString xml = mdexport::toDocxDocumentXml(&doc, QString(), nullptr, &links);

    QVERIFY(xml.contains(QStringLiteral("<w:document")));
    QVERIFY(xml.contains(QStringLiteral("<w:pStyle w:val=\"Heading1\"/>")));
    QVERIFY(xml.contains(QStringLiteral("<w:b/>")));
    QVERIFY(xml.contains(QStringLiteral("<w:i/>")));
    QVERIFY(xml.contains(QStringLiteral("Courier New")));            // código monoespaciado
    QVERIFY(xml.contains(QStringLiteral("<w:hyperlink r:id=")));     // enlace por relación
    QCOMPARE(links.size(), 1);
    QCOMPARE(links.first().target, QStringLiteral("https://example.com"));
    QVERIFY(xml.contains(QStringLiteral("<w:numPr>")));             // lista con numeración real
    QVERIFY(xml.contains(QStringLiteral("<w:tbl>")));               // tabla
    QVERIFY(xml.contains(QStringLiteral("<w:sectPr>")));           // propiedades de sección
}

void TestExporters::docxTitleParagraph()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("cuerpo\n"));
    const QString xml = mdexport::toDocxDocumentXml(&doc, QStringLiteral("Mi Doc"), nullptr);
    QVERIFY(xml.contains(QStringLiteral("<w:pStyle w:val=\"Title\"/>")));
    QVERIFY(xml.contains(QStringLiteral("Mi Doc")));
}

void TestExporters::docxStylesCarryLanguage()
{
    const QByteArray xml =
        mdexport::docxStylesXml(mdexport::languageForCode(QStringLiteral("de")));
    QVERIFY(xml.contains("<w:lang w:val=\"de-DE\"/>"));
    QVERIFY(xml.contains("w:styleId=\"Heading1\""));
    QVERIFY(xml.contains("w:styleId=\"Title\""));
}

void TestExporters::docxNumberingHasBulletAndDecimal()
{
    const QByteArray xml = mdexport::docxNumberingXml();
    QVERIFY(xml.contains("w:numFmt w:val=\"bullet\""));
    QVERIFY(xml.contains("w:numFmt w:val=\"decimal\""));
    QVERIFY(xml.contains("w:numId=\"1\""));
    QVERIFY(xml.contains("w:numId=\"2\""));
}

void TestExporters::docxWriteProducesZipPackage()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("salida.docx"));

    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Hola\n\nmundo con **negrita**\n"));
    QString error;
    QVERIFY2(mdexport::writeDocx(&doc, path,
                                 mdexport::languageForCode(QStringLiteral("es")),
                                 QStringLiteral("T"), &error),
             qPrintable(error));

    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray head = f.read(2);
    QCOMPARE(head, QByteArray("PK"));  // firma de un paquete ZIP (OOXML)
    QVERIFY(f.size() > 0);
}

void TestExporters::htmlBodyToXhtmlExtractsAndSanitizes()
{
    const QString html = QStringLiteral(
        "<!DOCTYPE HTML><html><head><style>p{}</style></head>"
        "<body style=\"x\"><p>Hola&nbsp;mundo</p><hr></body></html>");
    const QString body = mdexport::htmlBodyToXhtml(html);
    QVERIFY(body.contains(QStringLiteral("<p>Hola")));
    QVERIFY(!body.contains(QStringLiteral("&nbsp;")));   // entidad XML inválida saneada
    QVERIFY(body.contains(QStringLiteral("&#160;")));
    QVERIFY(!body.contains(QStringLiteral("<body")));    // solo el interior
    QVERIFY(body.contains(QStringLiteral("<hr/>")));     // elemento vacío cerrado
}

// El `toHtml()` de Qt no pone nada de esto, y el documento sí lo sabe: sin `lang`
// el lector de pantalla no sabe en qué idioma está el texto, y sin `<title>` el
// navegador rotula la pestaña con el nombre del fichero.
void TestExporters::htmlDocumentCarriesLanguageAndTitle()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Hola\n\nmundo\n"));
    const QString html = mdexport::toHtmlDocument(
        &doc, mdexport::languageForCode(QStringLiteral("fr")), QStringLiteral("Mi & Doc"));

    QVERIFY2(html.contains(QStringLiteral("<html lang=\"fr\">")), qPrintable(html.left(200)));
    // El título se escapa: un `&` crudo dejaría el HTML mal formado.
    QVERIFY2(html.contains(QStringLiteral("<title>Mi &amp; Doc</title>")),
             qPrintable(html.left(300)));
    QVERIFY(html.contains(QStringLiteral("charset=\"utf-8\"")));

    // Sin idioma ni título no se inventa nada (y no se rompe el HTML).
    const QString bare = mdexport::toHtmlDocument(&doc, mdexport::Language{}, QString());
    QVERIFY(bare.contains(QStringLiteral("<html>")));
    QVERIFY(!bare.contains(QStringLiteral("<title>")));
}

// Qt referencia las imágenes por su ruta relativa, así que el .html se veía bien
// donde se exportó y se quedaba SIN NINGUNA imagen en cuanto se movía de carpeta o
// se enviaba por correo. Ahora van embebidas, conservando los bytes originales
// cuando el navegador entiende el formato (reencodearlo todo a PNG infla una foto
// JPEG y convierte un SVG vectorial en un mapa de bits).
void TestExporters::htmlEmbedsImagesSelfContained()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString svgPath = dir.filePath(QStringLiteral("vector.svg"));
    const QByteArray svg =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"8\" height=\"8\">"
        "<rect width=\"8\" height=\"8\" fill=\"red\"/></svg>";
    QFile svgFile(svgPath);
    QVERIFY(svgFile.open(QIODevice::WriteOnly));
    svgFile.write(svg);
    svgFile.close();

    const QString pngPath = dir.filePath(QStringLiteral("mapa.png"));
    QImage bitmap(4, 4, QImage::Format_RGB32);
    bitmap.fill(qRgb(10, 20, 30));
    QVERIFY(bitmap.save(pngPath, "PNG"));

    QTextDocument doc;
    doc.setBaseUrl(QUrl::fromLocalFile(dir.path() + QLatin1Char('/')));
    doc.setMarkdown(QStringLiteral(
        "![a](mapa.png)\n\n![b](vector.svg)\n\n![c](https://example.com/no-existe.png)\n"));

    const QString html = mdexport::toHtmlDocument(
        &doc, mdexport::languageForCode(QStringLiteral("es")), QString());

    // El mapa de bits y el vectorial, embebidos con SU tipo (el SVG sigue siendo SVG).
    QVERIFY2(html.contains(QStringLiteral("src=\"data:image/png;base64,")), qPrintable(html));
    QVERIFY2(html.contains(QStringLiteral("src=\"data:image/svg+xml;base64,")),
             qPrintable(html));
    QVERIFY2(html.contains(QString::fromLatin1(svg.toBase64())),
             "el SVG debe viajar tal cual, no rasterizado");
    // Ninguna ruta local suelta: el fichero ya no depende de su carpeta.
    QVERIFY(!html.contains(QStringLiteral("src=\"mapa.png\"")));
    QVERIFY(!html.contains(QStringLiteral("src=\"vector.svg\"")));
    // Lo que no se puede cargar (remoto) se deja como estaba, no se pierde.
    QVERIFY(html.contains(QStringLiteral("src=\"https://example.com/no-existe.png\"")));
}

void TestExporters::epubBuildersAreWellFormedXml()
{
    const mdexport::Language es = mdexport::languageForCode(QStringLiteral("es"));
    QVERIFY(isWellFormedXml(mdexport::epubContainerXml()));
    const QByteArray opf = mdexport::epubContentOpf(
        es, QStringLiteral("Mi <libro>"), {QStringLiteral("images/image1.png")},
        QStringLiteral("abc-123"), QStringLiteral("2026-01-01T00:00:00Z"));
    QVERIFY(isWellFormedXml(opf));
    QVERIFY(opf.contains("<dc:language>es</dc:language>"));
    QVERIFY(opf.contains("urn:uuid:abc-123"));
    QVERIFY(opf.contains("image1.png"));
    QVERIFY(opf.contains("dcterms:modified"));
    QVERIFY(isWellFormedXml(mdexport::epubNavXhtml(es, QStringLiteral("T"))));
    QVERIFY(isWellFormedXml(mdexport::epubTocNcx(QStringLiteral("T"), QStringLiteral("abc-123"))));
}

// El código de idioma del programa es la etiqueta CANÓNICA («zh_CN»), que separa con
// guion bajo porque así se llaman sus recursos. XML no admite esa forma: `_` no es un
// separador válido de subetiqueta BCP 47, así que `xml:lang="zh_CN"` invalida el libro
// para epubcheck y deja al lector sin idioma (separación silábica y lectura en voz
// alta incluidas). El EPUB es el único formato que emite `code` tal cual —ODF y DOCX
// van por odfLang/odfCountry—, así que la traducción es suya.
void TestExporters::epubLanguageTagsAreBcp47()
{
    const mdexport::Language zh = mdexport::languageForCode(QStringLiteral("zh_CN"));
    QCOMPARE(zh.code, QStringLiteral("zh_CN"));  // la canónica no cambia
    QCOMPARE(zh.bcp47(), QStringLiteral("zh-CN"));

    const QByteArray opf = mdexport::epubContentOpf(
        zh, QStringLiteral("书"), {}, QStringLiteral("abc-123"),
        QStringLiteral("2026-01-01T00:00:00Z"));
    QVERIFY(opf.contains("<dc:language>zh-CN</dc:language>"));
    QVERIFY(!opf.contains("zh_CN"));
    QVERIFY(isWellFormedXml(opf));

    const QString xhtml =
        mdexport::epubContentXhtml(QStringLiteral("<p>x</p>"), QStringLiteral("书"), zh);
    QVERIFY(xhtml.contains(QStringLiteral("xml:lang=\"zh-CN\"")));
    QVERIFY(xhtml.contains(QStringLiteral("lang=\"zh-CN\"")));
    QVERIFY(!xhtml.contains(QStringLiteral("zh_CN")));

    const QByteArray nav = mdexport::epubNavXhtml(zh, QStringLiteral("书"));
    QVERIFY(nav.contains("xml:lang=\"zh-CN\""));
    QVERIFY(!nav.contains("zh_CN"));

    // Los nueve idiomas cuyo código no lleva región salen exactamente igual que antes.
    QCOMPARE(mdexport::languageForCode(QStringLiteral("es")).bcp47(), QStringLiteral("es"));
}

// El libro llegaba al lector con UNA entrada de índice («el documento»), sin
// manera de saltar a un capítulo por muchos encabezados que tuviera. El índice se
// arma ahora con ellos, y las anclas las pone epubAnchorHeadings.
void TestExporters::epubTocIsBuiltFromHeadings()
{
    // `<hr>` empieza por «h» pero no es un encabezado: no debe llevarse un id.
    const QString body = mdexport::epubAnchorHeadings(QStringLiteral(
        "<h1 style=\"x\">Uno</h1>\n<hr />\n<p>t</p>\n<h2>Dos</h2>\n<h6>Seis</h6>"));
    QVERIFY2(body.contains(QStringLiteral("<h1 id=\"sec1\" style=\"x\">")), qPrintable(body));
    QVERIFY2(body.contains(QStringLiteral("<h2 id=\"sec2\">")), qPrintable(body));
    QVERIFY2(body.contains(QStringLiteral("<h6 id=\"sec3\">")), qPrintable(body));
    QVERIFY2(body.contains(QStringLiteral("<hr />")), qPrintable(body));

    const QList<mdexport::EpubTocEntry> toc = {
        {1, QStringLiteral("Uno"), QStringLiteral("sec1")},
        {2, QStringLiteral("Dos"), QStringLiteral("sec2")},
    };
    const QByteArray nav = mdexport::epubNavXhtml(
        mdexport::languageForCode(QStringLiteral("es")), QStringLiteral("T"), toc);
    QVERIFY(isWellFormedXml(nav));
    QVERIFY2(nav.contains("content.xhtml#sec1"), nav.constData());
    QVERIFY2(nav.contains("content.xhtml#sec2"), nav.constData());

    const QByteArray ncx = mdexport::epubTocNcx(QStringLiteral("T"),
                                                QStringLiteral("u"), toc);
    QVERIFY(isWellFormedXml(ncx));
    QVERIFY(ncx.contains("content.xhtml#sec2"));
}

// El anidamiento del índice es donde el XHTML se queda mal formado, y un nav mal
// formado invalida el libro ENTERO. Los casos que lo rompían: saltarse un nivel y
// empezar por debajo del primero.
void TestExporters::epubNavNestingIsWellFormed()
{
    const auto nav = [](const QList<mdexport::EpubTocEntry> &toc) {
        return mdexport::epubNavXhtml(mdexport::languageForCode(QStringLiteral("es")),
                                      QStringLiteral("T"), toc);
    };
    const auto entry = [](int level, int n) {
        return mdexport::EpubTocEntry{level, QStringLiteral("h%1").arg(n),
                                      QStringLiteral("sec%1").arg(n)};
    };

    // h1 → h3 → h2: el salto abre UN nivel (un <ol> sin <li> no es válido).
    const QByteArray jump = nav({entry(1, 1), entry(3, 2), entry(2, 3)});
    QVERIFY2(isWellFormedXml(jump), jump.constData());
    QVERIFY(!jump.contains("<ol>\n<ol>"));

    // Empezando por h3, un h1 posterior no puede subir por encima de la raíz.
    QVERIFY(isWellFormedXml(nav({entry(3, 1), entry(1, 2)})));
    // Bajada de varios niveles de golpe, y subida al final.
    QVERIFY(isWellFormedXml(nav({entry(1, 1), entry(2, 2), entry(3, 3), entry(4, 4),
                                 entry(1, 5)})));
    // Sin encabezados: una entrada al documento, mejor que un índice vacío.
    const QByteArray none = nav({});
    QVERIFY(isWellFormedXml(none));
    QVERIFY(none.contains("content.xhtml"));
}

// Qt marca las tareas con `li.unchecked`/`li.checked` y deja la regla que las pinta
// en el <style> de su <head>… que es justo lo que htmlBodyToXhtml descarta. Sin
// esas reglas en el CSS del libro, una tarea hecha y una pendiente son dos viñetas
// idénticas en el lector.
void TestExporters::epubStyleCoversTaskCheckboxes()
{
    const QByteArray css = mdexport::epubStyleCss();
    QVERIFY2(css.contains("li.unchecked::before"), css.constData());
    QVERIFY2(css.contains("li.checked::before"), css.constData());
    QVERIFY(css.contains("2610") && css.contains("2612"));  // ☐ y ☒
}

void TestExporters::epubContentXhtmlWrapsBody()
{
    const mdexport::Language es = mdexport::languageForCode(QStringLiteral("es"));
    const QString xhtml = mdexport::epubContentXhtml(
        QStringLiteral("<p>cuerpo</p>"), QStringLiteral("Título"), es);
    QVERIFY(isWellFormedXml(xhtml.toUtf8()));
    QVERIFY(xhtml.contains(QStringLiteral("xml:lang=\"es\"")));
    QVERIFY(xhtml.contains(QStringLiteral("<p>cuerpo</p>")));
}

void TestExporters::epubWriteProducesZipPackage()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("salida.epub"));

    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Hola\n\nmundo con **negrita**\n"));
    QString error;
    QVERIFY2(mdexport::writeEpub(&doc, path,
                                 mdexport::languageForCode(QStringLiteral("es")),
                                 QStringLiteral("T"), &error),
             qPrintable(error));

    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray all = f.readAll();
    QCOMPARE(all.left(2), QByteArray("PK"));             // firma ZIP
    QVERIFY(all.contains("application/epub+zip"));       // mimetype
    QVERIFY(all.contains("mimetype"));
}

// Una fórmula 2D vive en el documento como un carácter objeto que ningún writer
// sabe pintar. cloneForExport debe expandirla a runs inline para HTML/ODF/PDF/
// DOCX; LaTeX, que usa el documento original, la emite como `$$tex$$` desde la
// propiedad. Verificamos que no se cuela un U+FFFC (objeto sin pintar).
void TestExporters::twoDFormulaExpandsForHtmlAndLatex()
{
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(
        QStringLiteral("Sea $$\\sum_{i=1}^n \\frac{x_i}{2}$$ fin\n")));
    mdmath::renderMathInDocument(&doc);

    std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(&doc));
    const QString html = flat->toHtml();
    QVERIFY2(!html.contains(QChar(0xFFFC)),
             "el carácter objeto no debe llegar al HTML sin expandir");
    QVERIFY(html.contains(QChar(0x2211)));  // Σ del sumatorio expandido

    const QString latex = mdexport::toLatex(&doc, mdexport::Language{}, QString());
    QVERIFY(latex.contains(QStringLiteral("\\sum_{i=1}^n")));
    QVERIFY(latex.contains(QStringLiteral("\\frac{x_i}{2}")));
}

// exportPlainText() escribe doc->toPlainText() sobre el clon plano. cloneForExport
// debe expandir la fórmula 2D a runs para que su texto aparezca en el .txt, no el
// U+FFFC del carácter objeto sin pintar.
void TestExporters::plainTextFlattensTwoDFormula()
{
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(
        QStringLiteral("Sea $$\\sum_{i=1}^n \\frac{x_i}{2}$$ fin\n")));
    mdmath::renderMathInDocument(&doc);

    std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(&doc));
    const QString text = flat->toPlainText();
    QVERIFY2(!text.contains(QChar(0xFFFC)),
             "el carácter objeto no debe llegar al texto plano sin expandir");
    QVERIFY(text.contains(QChar(0x2211)));  // Σ del sumatorio expandido a runs
    QVERIFY(text.contains(QStringLiteral("Sea")) && text.contains(QStringLiteral("fin")));
}

// El resaltado de sintaxis (overlay del QSyntaxHighlighter) se hornea en el clon
// de exportación como color de carácter real, para que el código exporte con color
// (HTML/ODF/DOCX/EPUB/PDF). El clon directo no lo lleva.
void TestExporters::codeHighlightingBakedIntoExport()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("```cpp\nint main() { return 42; }\n```\n"));
    CodeBlockHighlighter hl(&doc);
    hl.setSyntaxColors(mdtheme::specFor(mdtheme::ThemeId::Light).syntax);
    hl.rehighlight();

    std::unique_ptr<QTextDocument> plain(doc.clone());
    QVERIFY2(!plain->toHtml().contains(QStringLiteral("color:#")),
             "el clon directo no lleva el color del resaltado (es overlay)");

    std::unique_ptr<QTextDocument> baked(mdexport::cloneForExport(&doc));
    // El azul de keyword del tema claro (#0000ff) del «int»/«return».
    QVERIFY2(baked->toHtml().contains(QStringLiteral("color:#0000ff"), Qt::CaseInsensitive),
             "el resaltado de código debe conservarse en la exportación");
}

void TestExporters::codeColorsAreThoseOfTheLightTheme()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("```cpp\nint a = 1; // nota\nauto s = \"cadena\";\n```\n"));
    CodeBlockHighlighter highlighter(&doc);
    highlighter.setSyntaxColors(
        mdtheme::highlighterColors(mdtheme::specFor(mdtheme::ThemeId::Monokai)));
    const std::unique_ptr<QTextDocument> out(mdexport::cloneForExport(&doc));
    int colored = 0;
    for (QTextBlock b = out->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QBrush ink = it.fragment().charFormat().foreground();
            if (ink.style() == Qt::NoBrush)
                continue;
            ++colored;
            QVERIFY2(mdtheme::contrastRatio(ink.color(), Qt::white) >= 4.5,
                     qPrintable(it.fragment().text()));
        }
    QVERIFY(colored >= 4);
}

void TestExporters::marksKeepTheirBackground()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("a ==marca **dos**== b\n"));
    const auto marked = [&doc] {
        const std::unique_ptr<QTextDocument> out(mdexport::cloneForExport(&doc));
        QString text;
        for (auto it = out->firstBlock().begin(); !it.atEnd(); ++it)
            if (it.fragment().charFormat().background().style() != Qt::NoBrush)
                text += it.fragment().text();
        return text;
    };
    QCOMPARE(marked(), QString());  // en un documento que no se resalta no es una marca
    CodeBlockHighlighter highlighter(&doc);
    QCOMPARE(marked(), QStringLiteral("marca dos"));
}

void TestExporters::nameOfAnElementIsNotALink()
{
    QTextDocument doc;
    doc.setHtml(QStringLiteral("<h2 id='s'>Cabecera</h2><p><a name='n'>nombre</a></p>"));
    const std::unique_ptr<QTextDocument> out(mdexport::cloneForExport(&doc, true));
    for (QTextBlock b = out->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it)
            QCOMPARE(it.fragment().charFormat().foreground().style(), Qt::NoBrush);
}

void TestExporters::selectionKeepsWhatItWas()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("antes\n\n```cpp\nint a;\nint b;\n```\n\n"
                                   "5. quinto\n   - hijo\n6. sexto\n7. septimo\n\n"
                                   "> alfa de texto\n\nfin\n"));
    CodeBlockHighlighter highlighter(&doc);
    const auto cut = [&doc](const QString &from, const QString &to) {
        QTextCursor c(&doc);
        c.setPosition(doc.find(from).selectionStart());
        c.setPosition(doc.find(to).selectionEnd(), QTextCursor::KeepAnchor);
        return std::unique_ptr<QTextDocument>(mdexport::cloneForExport(&doc, false, c));
    };
    auto out = cut(QStringLiteral("sexto"), QStringLiteral("septimo"));
    QCOMPARE(mdexport::toPlainText(out.get()), QStringLiteral("6. sexto\n7. septimo"));
    // Lo primero que queda de la lista de fuera va detrás de lo de la de dentro.
    out = cut(QStringLiteral("hijo"), QStringLiteral("sexto"));
    QCOMPARE(mdexport::toPlainText(out.get()), QStringLiteral("    - hijo\n6. sexto"));
    out = cut(QStringLiteral("de texto"), QStringLiteral("fin"));
    QCOMPARE(out->firstBlock().blockFormat().intProperty(QTextFormat::BlockQuoteLevel), 1);
    QCOMPARE(out->lastBlock().blockFormat().intProperty(QTextFormat::BlockQuoteLevel), 0);
    out = cut(QStringLiteral("int b"), QStringLiteral("int b"));
    QCOMPARE(out->toPlainText(), QStringLiteral("int b"));
    // Un trozo de una línea es solo texto, con su color.
    QVERIFY(!out->firstBlock().blockFormat().hasProperty(QTextFormat::BlockCodeFence));
    QCOMPARE(out->firstBlock().begin().fragment().charFormat().foreground().color(),
             mdtheme::specFor(mdtheme::ThemeId::Light).syntax.keyword);
    out = cut(QStringLiteral("int a"), QStringLiteral("int b"));
    QVERIFY(out->firstBlock().blockFormat().hasProperty(QTextFormat::BlockCodeFence));
    out = cut(QStringLiteral("hijo"), QStringLiteral("hijo"));
    QCOMPARE(mdexport::toPlainText(out.get()), QStringLiteral("hijo"));
    QVERIFY(!out->toHtml().contains(QStringLiteral("<li")));
    // Una línea entera, con el cursor ya en la siguiente: no se lleva un elemento vacío.
    QTextCursor line(&doc);
    line.setPosition(doc.find(QStringLiteral("sexto")).block().position());
    line.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
    out.reset(mdexport::cloneForExport(&doc, false, line));
    QCOMPARE(mdexport::toPlainText(out.get()), QStringLiteral("6. sexto"));
}

void TestExporters::selectionInsideATable()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("antes\n\n| a | b |\n|---|---|\n| uno | dos |\n\nfin\n"));
    const std::unique_ptr<QTextDocument> out(
        mdexport::cloneForExport(&doc, false, doc.find(QStringLiteral("un"))));
    QCOMPARE(out->toPlainText().trimmed(), QStringLiteral("un"));
}

void TestExporters::plainTextKeepsListsImagesAndTables()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral(
        "AAA ![dos](x.png)\n\n3. tres\n4. cuatro\n   - dentro\n\n- [ ] pendiente\n- [x] hecha\n\n"
        "| A | B |\n|---|---|\n| c1 | c2 |\n\nfin\n"));
    const std::unique_ptr<QTextDocument> out(mdexport::cloneForExport(&doc));
    const QString text = mdexport::toPlainText(out.get());
    QVERIFY2(text.startsWith(QStringLiteral(
                 "AAA [dos]\n3. tres\n4. cuatro\n    - dentro\n- [ ] pendiente\n- [x] hecha\n")),
             qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("\nA\tB\nc1\tc2\n")), qPrintable(text));
    QVERIFY(text.endsWith(QStringLiteral("\nfin")));

    QTextDocument literal;  // sin nada de eso, igual que toPlainText()
    literal.setPlainText(QStringLiteral("uno\n\n  dos\ttres\n"));
    QCOMPARE(mdexport::toPlainText(&literal), literal.toPlainText());
}

void TestExporters::printClampsImagesToTheirPlace()
{
    QTextDocument doc;
    QImage wide(1600, 200, QImage::Format_RGB32);
    wide.fill(Qt::red);
    QImage tall(400, 2400, QImage::Format_RGB32);
    tall.fill(Qt::red);
    QImage badge(200, 20, QImage::Format_RGB32);
    badge.fill(Qt::red);
    doc.setMarkdown(QStringLiteral("- texto\n\n  ![x](w.png)\n\n> ![x](w.png)\n\n![x](t.png)\n\n"
                                   "| ![x](w.png) | texto |\n|---|---|\n| c | d |\n\n"
                                   "| ![x](b.png) | b | c | d |\n|---|---|---|---|\n| c | d | e | f |\n"));
    // Después: setMarkdown se lleva los recursos.
    doc.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("w.png")), wide);
    doc.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("t.png")), tall);
    doc.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("b.png")), badge);
    mdexport::clampImagesToWidth(&doc, 600.0, 1.0, 800.0);
    QList<qreal> widths;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it)
            if (it.fragment().charFormat().isImageFormat())
                widths << it.fragment().charFormat().toImageFormat().width();
    QCOMPARE(widths.size(), 5);
    QCOMPARE(widths.at(0), 600.0 - doc.indentWidth());
    QVERIFY(widths.at(1) <= 520.0);                 // los dos márgenes de la cita
    QCOMPARE(widths.at(2), 400.0 / 3);              // 800 de alto
    QVERIFY(widths.at(3) < 580 && widths.at(3) > 300);  // deja sitio a la otra columna
    QVERIFY(widths.at(4) <= 0);  // cabe, aunque pase de la cuarta parte: intocable
}

// Una imagen más ancha que la página (un gantt apaisado) salía TRUNCADA en el PDF
// y la impresión: la maqueta recorta en el borde en vez de escalar. clampImages-
// ToWidth la encoge al ancho imprimible ANTES de maquetar. Ojo con las unidades:
// la maqueta multiplica por el factor de dpi TODOS los tamaños (también los
// explícitos), así que el tope se fija en unidades de formato — fijarlo en píxeles
// de dispositivo salía re-escalado otra vez y la imagen quedaba GIGANTE (partida
// en dos páginas), que fue el primer intento de arreglo.
void TestExporters::printClampsOversizedImages()
{
    const auto imageFormats = [](QTextDocument *doc) {
        QList<QTextImageFormat> fmts;
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
            for (auto it = b.begin(); it != b.end(); ++it)
                if (it.fragment().charFormat().isImageFormat())
                    fmts << it.fragment().charFormat().toImageFormat();
        return fmts;
    };

    // Sin tamaño explícito: se compara la anchura intrínseca del recurso y solo se
    // fija la anchura (la altura sigue en automático y conserva la proporción sola).
    QTextDocument doc;
    QImage wide(3000, 400, QImage::Format_RGB32);
    wide.fill(qRgb(1, 2, 3));
    doc.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("ancha.png")),
                    QVariant(wide));
    QTextCursor(&doc).insertImage(QStringLiteral("ancha.png"));

    mdexport::clampImagesToWidth(&doc, 600.0, 1.0);
    QList<QTextImageFormat> fmts = imageFormats(&doc);
    QCOMPARE(fmts.size(), 1);
    QCOMPARE(fmts.first().width(), 600.0);
    QVERIFY2(fmts.first().height() <= 0, "la altura debe seguir en automático");

    // Con el factor de dpi de una impresora (1200/96 = 12.5): el tope en unidades
    // de formato es maxWidth/dpiScale, no maxWidth.
    QTextDocument hi;
    hi.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("ancha.png")),
                   QVariant(wide));
    QTextCursor(&hi).insertImage(QStringLiteral("ancha.png"));
    mdexport::clampImagesToWidth(&hi, 7500.0, 12.5);
    QCOMPARE(imageFormats(&hi).first().width(), 600.0);

    // Tamaño explícito que ya cabe: intocable. Y uno que no cabe se reescala
    // conservando la proporción también en la altura fijada.
    QTextDocument sized;
    QTextImageFormat small;
    small.setName(QStringLiteral("s.png"));
    small.setWidth(500);
    QTextImageFormat big;
    big.setName(QStringLiteral("b.png"));
    big.setWidth(1000);
    big.setHeight(200);
    QTextCursor c(&sized);
    c.insertImage(small);
    c.insertImage(big);
    mdexport::clampImagesToWidth(&sized, 600.0, 1.0);
    fmts = imageFormats(&sized);
    QCOMPARE(fmts.at(0).width(), 500.0);   // cabía: no se toca
    QCOMPARE(fmts.at(1).width(), 600.0);   // 1000x200 -> 600x120
    QCOMPARE(fmts.at(1).height(), 120.0);
}

// `QTextDocument::print()` clona el documento por dentro, y ese clon copia los
// recursos explícitos pero NO la baseUrl ni la caché: una imagen de ruta relativa
// desaparecía de la impresión y del PDF con los números de página desactivados
// (salía el icono de imagen rota). bakeImageResources fija lo resuelto como
// recurso explícito, que el clon sí conserva.
void TestExporters::printBakesRelativeImageResources()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QImage img(20, 10, QImage::Format_RGB32);
    img.fill(qRgb(9, 8, 7));
    QVERIFY(img.save(dir.filePath(QStringLiteral("rel.png")), "PNG"));

    QTextDocument doc;
    doc.setBaseUrl(QUrl::fromLocalFile(dir.path() + QLatin1Char('/')));
    doc.setMarkdown(QStringLiteral("![x](rel.png)\n"));
    QVERIFY(doc.resource(QTextDocument::ImageResource, QUrl(QStringLiteral("rel.png")))
                .isValid());

    // La premisa del fallo: el clon (lo que print() usa por dentro) la pierde.
    std::unique_ptr<QTextDocument> before(doc.clone());
    QVERIFY2(!before->resource(QTextDocument::ImageResource,
                               QUrl(QStringLiteral("rel.png"))).isValid(),
             "si esto falla, Qt ya copia baseUrl/caché al clonar y el bake sobra");

    mdexport::bakeImageResources(&doc);
    std::unique_ptr<QTextDocument> after(doc.clone());
    QVERIFY(after->resource(QTextDocument::ImageResource,
                            QUrl(QStringLiteral("rel.png"))).isValid());
}

// El zoom de interfaz agranda la fuente del editor (y con ella el defaultFont del
// documento). La exportación NO debe heredar ese tamaño de pantalla: cloneForExport
// normaliza el cuerpo a un tamaño estándar, aunque el origen venga inflado.
void TestExporters::cloneNormalizesFontSizeAwayFromZoom()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Título\n\nCuerpo del documento.\n"));
    QFont zoomed = doc.defaultFont();
    zoomed.setPointSizeF(30.0);  // simula un zoom fuerte
    doc.setDefaultFont(zoomed);

    std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(&doc));
    // Independiente del tamaño de pantalla: normalizado a 11 pt, no 30.
    QCOMPARE(flat->defaultFont().pointSizeF(), 11.0);
    // La familia y demás atributos se conservan.
    QCOMPARE(flat->defaultFont().family(), doc.defaultFont().family());
    // Y el HTML resultante no lleva el tamaño inflado.
    QVERIFY(!flat->toHtml().contains(QStringLiteral("font-size:30")));
}

// Qt hornea un tamaño ABSOLUTO en los runs de código (inline y bloque); si no se
// neutraliza, sale con distinto tamaño que el cuerpo tras normalizar el defaultFont.
// cloneForExport quita ese tamaño absoluto para que el código herede el cuerpo.
void TestExporters::cloneCodeInheritsBodyFontSize()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral(
        "Texto con `codigo` en linea.\n\n```\nbloque\n```\n"));
    QFont zoomed = doc.defaultFont();
    zoomed.setPointSizeF(30.0);
    doc.setDefaultFont(zoomed);

    std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(&doc));
    // Ningún fragmento conserva un tamaño de fuente absoluto: todos heredan el cuerpo.
    for (QTextBlock b = flat->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); it != b.end(); ++it)
            if (it.fragment().isValid())
                QVERIFY2(!it.fragment().charFormat().hasProperty(QTextFormat::FontPointSize),
                         qPrintable(QStringLiteral("fragmento con tamaño absoluto: '%1'")
                                        .arg(it.fragment().text())));
    // El HTML no emite el tamaño de pantalla en el código.
    QVERIFY(!flat->toHtml().contains(QStringLiteral("font-size:30")));

    // Dos trozos que solo se distinguen en el tamaño se unen al quitárselo: recorrerlos a la vez cerraba
    // el programa.
    for (const char *md : {"```\nbloque\notro\n```", "a `bloque` b `c`"}) {
        QTextDocument mixed;
        mdrender::load(&mixed, QString::fromUtf8(md));
        for (const char *word : {"blo", "que"}) {
            QTextCharFormat size;
            size.setFontPointSize(word[0] == 'b' ? 9 : 12);
            mixed.find(QString::fromUtf8(word)).mergeCharFormat(size);
        }
        flat.reset(mdexport::cloneForExport(&mixed));
        QVERIFY(flat->toPlainText().contains(QStringLiteral("bloque")));
        for (QTextBlock b = flat->begin(); b.isValid(); b = b.next())
            for (auto it = b.begin(); !it.atEnd(); ++it)
                QVERIFY(!it.fragment().charFormat().hasProperty(QTextFormat::FontPointSize));
    }
}

// El texto SIN color propio se imprime en negro, venga de donde venga el tema de
// pantalla. Regresión real: al paginar a mano (los números de página) se usaba
// `QTextDocument::drawContents`, que pinta con la paleta de la APLICACIÓN; con un
// tema oscuro el PDF salía con el cuerpo en el color de texto del tema (un crema
// casi blanco) sobre el blanco del papel, ilegible de punta a punta.
void TestExporters::printedPageUsesBlackInkNotThemeColor()
{
    const QPalette saved = QGuiApplication::palette();
    QPalette dark = saved;
    dark.setColor(QPalette::Text, QColor(0xee, 0xe8, 0xd5));  // Solarized Dark
    dark.setColor(QPalette::WindowText, QColor(0xee, 0xe8, 0xd5));
    QGuiApplication::setPalette(dark);

    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("Texto del cuerpo sin color propio.\n"));
    doc.setPageSize(QSizeF(400, 400));
    QTextDocument rule;
    rule.setMarkdown(QStringLiteral("---\n"));
    rule.setPageSize(QSizeF(400, 400));

    QImage paper(400, 200, QImage::Format_RGB32);
    paper.fill(Qt::white);
    QImage ruled = paper;
    {
        QPainter painter(&paper);
        mdexport::paintDocumentPage(&painter, &doc, QRectF(0, 0, 400, 200));
        QPainter rulePainter(&ruled);
        mdexport::paintDocumentPage(&rulePainter, &rule, QRectF(0, 0, 400, 200));
    }
    QGuiApplication::setPalette(saved);
    int line = 255;
    for (int y = 0; y < ruled.height(); ++y)
        line = qMin(line, qGray(ruled.pixel(200, y)));
    QVERIFY2(line < 64, "la raya sale con el color del tema");

    // Tiene que haber tinta oscura sobre el papel: con el fallo, el píxel más
    // oscuro de la página era el propio crema del tema (238, 232, 213).
    int darkest = 255;
    for (int y = 0; y < paper.height(); ++y)
        for (int x = 0; x < paper.width(); ++x)
            darkest = qMin(darkest, qGray(paper.pixel(x, y)));
    QVERIFY2(darkest < 64, qPrintable(QStringLiteral("píxel más oscuro: %1 (el texto "
                                                     "sale con el color del tema)")
                                          .arg(darkest)));
}

// Lo que traen las páginas web y no existe en Markdown: celdas combinadas, varios
// párrafos por celda, `<pre>` y listas con letras.
void TestExporters::webPageStructures()
{
    QTextDocument doc;
    doc.setHtml(QStringLiteral(
        "<table><tr><td colspan=2>Titulo</td></tr>"
        "<tr><td rowspan=2>lado</td><td><p>uno</p><p>dos</p></td></tr>"
        "<tr><td>tres</td></tr></table>"
        "<pre>if x:\n    y</pre><p style='white-space:nowrap'>prosa</p>"
        "<ol type=a><li>letra</li></ol>"));

    const QString tex = mdexport::toLatex(&doc, mdexport::Language{}, QString());
    QCOMPARE(tex.count(QStringLiteral("Titulo")), 1);
    QVERIFY(tex.contains(QStringLiteral("\\multicolumn{2}{l}{Titulo} \\\\")));
    QCOMPARE(tex.count(QStringLiteral("lado")), 1);
    QVERIFY(tex.contains(QStringLiteral("lado & uno dos \\\\")));
    QVERIFY(tex.contains(QStringLiteral(" & tres \\\\")));
    QVERIFY2(tex.contains(QStringLiteral("\\begin{Verbatim}\nif x:\n    y\n\\end{Verbatim}\n")),
             qPrintable(tex));
    QVERIFY(tex.contains(QStringLiteral("\\begin{enumerate}\n\\item letra")));

    const QString xml = mdexport::toDocxDocumentXml(&doc, QString());
    QCOMPARE(xml.count(QStringLiteral("Titulo")), 1);
    QCOMPARE(xml.count(QStringLiteral("lado")), 1);
    QCOMPARE(xml.count(QStringLiteral("<w:gridSpan w:val=\"2\"/>")), 1);
    QCOMPARE(xml.count(QStringLiteral("<w:vMerge w:val=\"restart\"/>")), 1);
    QCOMPARE(xml.count(QStringLiteral("<w:vMerge/>")), 1);
    QVERIFY(!xml.contains(QStringLiteral("unodos")));
    QCOMPARE(xml.count(QStringLiteral("F2F2F2")), 2);  // las dos líneas del <pre>
    QVERIFY(xml.contains(QStringLiteral("<w:numId w:val=\"2\"/>")));
    QXmlStreamReader reader(xml);
    while (!reader.atEnd())
        reader.readNext();
    QVERIFY2(!reader.hasError(), qPrintable(reader.errorString()));
}

void TestExporters::truncatedPdfIsNoticed()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.pdf"));
    QVERIFY(!mdexport::isCompletePdf(path));
    {
        QPdfWriter writer(path);
        QPainter painter(&writer);
        painter.drawText(100, 100, QStringLiteral("hola"));
    }
    QVERIFY(mdexport::isCompletePdf(path));
    QFile file(path);
    QVERIFY(file.resize(file.size() / 2));  // como lo deja un disco lleno
    QVERIFY(!mdexport::isCompletePdf(path));
}

void TestExporters::linksAreReadableOnPaper()
{
    // El documento guarda el color que tenía el tema al cargarlo, que puede ser uno oscuro.
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("un [enlace](http://a.b)"));
    QTextCursor c(&doc);
    c.movePosition(QTextCursor::End);
    QTextCharFormat fmt = c.charFormat();
    c.movePosition(QTextCursor::PreviousWord, QTextCursor::KeepAnchor);
    fmt.setForeground(QColor(0xff, 0xff, 0x00));
    c.mergeCharFormat(fmt);
    const std::unique_ptr<QTextDocument> out(mdexport::cloneForExport(&doc));
    bool found = false;
    for (auto it = out->firstBlock().begin(); !it.atEnd(); ++it)
        if (it.fragment().charFormat().isAnchor()) {
            found = true;
            QVERIFY(it.fragment().charFormat().foreground().color().lightness() < 150);
        }
    QVERIFY(found);
}

namespace {

const mdexport::Language &spanish()
{
    static const mdexport::Language es = mdexport::languageForCode(QStringLiteral("es"));
    return es;
}

using Writer = bool (*)(const QTextDocument *, const QString &, const mdexport::Language &,
                        const QString &, QString *);

// Lo que se exporta de un Markdown, por la misma vía que en el programa.
std::unique_ptr<QTextDocument> flatDocument(const QString &markdown, const QString &folder = {})
{
    QTextEdit editor;
    if (!folder.isEmpty())
        editor.document()->setBaseUrl(QUrl::fromLocalFile(folder + QLatin1Char('/')));
    mdrender::setMarkdownWithExtensions(&editor, markdown);
    return std::unique_ptr<QTextDocument>(mdexport::cloneForExport(editor.document()));
}

QHash<QString, QByteArray> packageOf(const QTextDocument *doc, Writer write)
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("salida"));
    QHash<QString, QByteArray> parts;
    if (!write(doc, path, spanish(), QStringLiteral("T"), nullptr))
        return parts;
    QZipReader zip(path);
    const QList<QZipReader::FileInfo> files = zip.fileInfoList();
    for (const QZipReader::FileInfo &file : files)
        parts.insert(file.filePath, zip.fileData(file.filePath));
    return parts;
}

// Las etiquetas del cuerpo, sin estilos, en una línea.
QString odfBody(const QTextDocument *doc)
{
    static const QRegularExpression styleRe(
        QStringLiteral(" (text|table|style):style-name=\"[^\"]*\""));
    static const QRegularExpression spanRe(QStringLiteral("</?text:span>"));
    static const QRegularExpression gapRe(QStringLiteral("\\n\\s*"));
    const QByteArray xml =
        packageOf(doc, &mdexport::writeOdf).value(QStringLiteral("content.xml"));
    if (!isWellFormedXml(xml))
        return QStringLiteral("mal formado");
    const QString text = QString::fromUtf8(xml);
    const qsizetype from = text.indexOf(QStringLiteral("<office:text>")) + 13;
    return text.mid(from, text.indexOf(QStringLiteral("</office:text>")) - from)
        .remove(styleRe).remove(spanRe).remove(gapRe);
}

QString writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() ? path : QString();
}

QByteArray pngBytes(QRgb color, int width = 4, int height = 4)
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(color);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return bytes;
}

}  // namespace

void TestExporters::fullDiskKeepsThePreviousFile_data()
{
    QTest::addColumn<int>("format");
    QTest::newRow("docx") << 0;
    QTest::newRow("epub") << 1;
    QTest::newRow("odt") << 2;
}

// Se anunciaba el éxito, el archivo quedaba a medias y el que había se perdía.
void TestExporters::fullDiskKeepsThePreviousFile()
{
#if __has_include(<sys/resource.h>)
    QFETCH(int, format);
    const Writer writers[] = {&mdexport::writeDocx, &mdexport::writeEpub, &mdexport::writeOdf};
    QTemporaryDir dir;
    const QString path = writeFile(dir.filePath(QStringLiteral("a")), "el de antes");
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("texto"));

    rlimit before;
    QCOMPARE(getrlimit(RLIMIT_FSIZE, &before), 0);
    rlimit small = before;
    small.rlim_cur = 512;  // ningún archivo puede pasar de aquí
    const auto handler = signal(SIGXFSZ, SIG_IGN);
    QCOMPARE(setrlimit(RLIMIT_FSIZE, &small), 0);
    QString error;
    const bool written = writers[format](&doc, path, spanish(), QString(), &error);
    setrlimit(RLIMIT_FSIZE, &before);
    signal(SIGXFSZ, handler);

    QVERIFY(!written);
    QVERIFY(!error.isEmpty());
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("el de antes"));
    QVERIFY(writers[format](&doc, path, spanish(), QString(), &error));  // con sitio, se sustituye
    QVERIFY(QFileInfo(path).size() > 512);
#else
    QSKIP("Aquí no se puede limitar el tamaño de los archivos");
#endif
}

void TestExporters::epubIsValidXml_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<bool>("enter");  // ¿se teclea Intro y «dos» al final?
    QTest::newRow("intro tras negrita") << "- **hola**" << true;
    QTest::newRow("intro tras codigo") << "1. `hola`" << true;
    QTest::newRow("intro tras enlace") << "- [ ] [hola](http://a.b)" << true;
    QTest::newRow("controles") << QStringLiteral("# a\x1b[1mhola\n\nx\x0cy\n") << false;
    QTest::newRow("parrafo entre sublistas")
        << "- a\n  - b\n    - c\n\n    parrafo\n\n    - d\n  - e\n" << false;
    QTest::newRow("codigo entre sublistas")
        << "- a\n  - b\n    - c\n\n    ```\n    x\n    ```\n\n    - d\n  - e\n" << false;
    QTest::newRow("parrafo entre elementos") << "1. uno\n\n   parr\n2. dos\n" << false;
    QTest::newRow("tabla en una lista")
        << "- a\n\n  | b | c |\n  |---|---|\n  | d | e |\n\n- f\n" << false;
    QTest::newRow("ancla y titulo")
        << "[a](#dos) [b](#x)\n\n<a id=\"x\"></a>\n## Dos <a id=\"y\"></a>\n" << false;
    QTest::newRow("ancla repetida")
        << "<a id=\"x\"></a> uno\n\n<a id=\"x\"></a> dos\n" << false;
    QTest::newRow("tabla al empezar un elemento")
        << "1. | A | B |\n   |---|---|\n   | 1 | 2 |\n2. dos\n3. tres\n" << false;
    QTest::newRow("tabla en un elemento de dentro")
        << "- x\n- | A |\n  |---|\n  | 1 |\n- y\n  - | A |\n    |---|\n    | 1 |\n  - w\n" << false;
    QTest::newRow("lo que sigue al ultimo elemento")
        << "- a\n\n  p\n\n  1. x\n  2. y\n\n     q\n\n  z\n\nfin\n" << false;
}

void TestExporters::epubIsValidXml()
{
    QFETCH(QString, markdown);
    QFETCH(bool, enter);
    QTextEdit editor;
    mdrender::setMarkdownWithExtensions(&editor, markdown);
    if (enter) {
        editor.moveCursor(QTextCursor::End);
        QTest::keyClick(&editor, Qt::Key_Return);
        QTest::keyClicks(&editor, QStringLiteral("dos"));
    }
    const std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(editor.document()));
    const QHash<QString, QByteArray> parts = packageOf(flat.get(), &mdexport::writeEpub);
    for (const char *name : {"content.xhtml", "nav.xhtml", "toc.ncx", "content.opf"})
        QVERIFY2(isWellFormedXml(parts.value(QStringLiteral("OEBPS/") + QLatin1String(name))), name);

    // De una lista solo cuelgan sus elementos, y no hay dos `id` iguales.
    QXmlStreamReader xml(parts.value(QStringLiteral("OEBPS/content.xhtml")));
    QStringList open;
    QStringList ids;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isEndElement())
            open.removeLast();
        if (!xml.isStartElement())
            continue;
        const QString tag = xml.name().toString();
        if (!open.isEmpty() && (open.last() == QLatin1String("ul") || open.last() == QLatin1String("ol")))
            QCOMPARE(tag, QStringLiteral("li"));
        else
            QVERIFY(tag != QLatin1String("li"));
        open << tag;
        if (const QString id = xml.attributes().value(QLatin1String("id")).toString(); !id.isEmpty()) {
            QVERIFY2(!ids.contains(id), qPrintable(id));
            ids << id;
        }
    }
}

// Las rutas del paquete son también nombres corrientes, y se sustituían unas por otras.
void TestExporters::epubImagesAreNotSwapped()
{
    QTemporaryDir dir;
    QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("images")));
    const QByteArray one = pngBytes(qRgb(1, 1, 1));
    const QByteArray two = pngBytes(qRgb(2, 2, 2));
    writeFile(dir.filePath(QStringLiteral("images/image1.png")), one);
    writeFile(dir.filePath(QStringLiteral("images/image2.png")), two);
    const auto flat = flatDocument(
        QStringLiteral("![dos](images/image2.png)\n\n![uno](images/image1.png)\n"), dir.path());
    const auto parts = packageOf(flat.get(), &mdexport::writeEpub);
    const QString body = QString::fromUtf8(parts.value(QStringLiteral("OEBPS/content.xhtml")));
    static const QRegularExpression srcRe(QStringLiteral("<img src=\"([^\"]+)\" alt=\"(\\w+)\""));
    auto it = srcRe.globalMatch(body);
    int count = 0;
    for (; it.hasNext(); ++count) {
        const auto m = it.next();
        QCOMPARE(parts.value(QStringLiteral("OEBPS/") + m.captured(1)),
                 m.captured(2) == QLatin1String("uno") ? one : two);
    }
    QCOMPARE(count, 2);
}

// Con un ancla del documento que se llame igual, y con encabezados que Qt no escribe como tales.
void TestExporters::epubIndexPointsToItsHeadings()
{
    const auto flat = flatDocument(QStringLiteral(
        "Texto <a id=\"sec1\"></a> uno\n\n- # En lista\n\n# Capitulo\n\n## Dos\n"));
    const auto parts = packageOf(flat.get(), &mdexport::writeEpub);
    const QString body = QString::fromUtf8(parts.value(QStringLiteral("OEBPS/content.xhtml")));
    const QString nav = QString::fromUtf8(parts.value(QStringLiteral("OEBPS/nav.xhtml")));
    for (const char *title : {"Capitulo", "Dos"}) {
        const auto entry = QRegularExpression(QStringLiteral("content.xhtml#([^\"]+)\">%1<")
                                                  .arg(QLatin1String(title))).match(nav);
        QVERIFY2(entry.hasMatch(), qPrintable(nav));
        const QString id = QStringLiteral(" id=\"%1\"").arg(entry.captured(1));
        QCOMPARE(body.count(id), 1);
        QVERIFY2(body.contains(QRegularExpression(QStringLiteral("<h[12]%1[^>]*><span[^>]*>%2<")
                                                      .arg(id, QLatin1String(title)))),
                 qPrintable(body));
    }
}

void TestExporters::imageNameWithAmpersandIsEmbedded()
{
    QTemporaryDir dir;
    const QByteArray png = pngBytes(qRgb(9, 9, 9));
    QVERIFY(!writeFile(dir.filePath(QStringLiteral("a&b.png")), png).isEmpty());
    const auto flat = flatDocument(QStringLiteral("![amp](a&b.png)\n"), dir.path());
    const QString html = mdexport::toHtmlDocument(flat.get(), spanish(), QString());
    QVERIFY2(html.contains(QString::fromLatin1(png.toBase64())), qPrintable(html));
    QCOMPARE(packageOf(flat.get(), &mdexport::writeEpub)
                 .value(QStringLiteral("OEBPS/images/image1.png")), png);
}

void TestExporters::webPageHasASingleTitle()
{
    QTextDocument page;
    page.setHtml(QStringLiteral("<html><head><title>P &amp; Q</title></head><body>x</body></html>"));
    const QString html = mdexport::toHtmlDocument(&page, spanish(), QStringLiteral("P & Q"));
    QCOMPARE(html.count(QStringLiteral("<title>")), 1);
    QVERIFY(html.contains(QStringLiteral("<title>P &amp; Q</title>")));
}

// Un encabezado no es un destino si no se le pone un ancla; en el editor se busca por su texto.
void TestExporters::internalLinksHaveADestination()
{
    const auto flat = flatDocument(QStringLiteral(
        "[a](#sección-dos) [b](#seccion-dos) [c](#secci%C3%B3n-dos) [d](#marca) [e](#nada)\n\n"
        "## Sección dos\n\nx <a id=\"marca\"></a> y\n"));
    const QString html = mdexport::toHtmlDocument(flat.get(), spanish(), QString());
    QCOMPARE(html.count(QStringLiteral("href=\"#sección-dos\"")), 3);
    QCOMPARE(html.count(QStringLiteral("name=\"sección-dos\"")), 1);
    QCOMPARE(html.count(QStringLiteral("name=\"marca\"")), 1);
    QCOMPARE(html.count(QStringLiteral("href=\"#nada\"")), 1);
    const QString body = odfBody(flat.get());
    QVERIFY2(body.contains(QStringLiteral("<text:bookmark text:name=\"sección-dos\"/>Sección dos")),
             qPrintable(body));
    QVERIFY(body.contains(QStringLiteral("<text:bookmark text:name=\"marca\"/>")));
}

// Al recortar lo de detrás, el último elemento salía de su lista; si era el único, Qt la borraba, y
// el programa se cerraba al ponerle el número.
void TestExporters::selectionEndingInAnEmptyItem()
{
    const auto lines = [](const QString &markdown, int first, int last) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, markdown);
        QTextCursor c(edit.document());
        c.setPosition(edit.document()->findBlockByNumber(first).position());
        c.setPosition(edit.document()->findBlockByNumber(last + 1).position(), QTextCursor::KeepAnchor);
        const std::unique_ptr<QTextDocument> out(mdexport::cloneForExport(edit.document(), false, c));
        return mdexport::toPlainText(out.get());
    };
    QCOMPARE(lines(QStringLiteral("# Compra\n\n- \n\nfin\n"), 0, 1), QStringLiteral("Compra\n- "));
    QCOMPARE(lines(QStringLiteral("# T\n\n1. - x\n2. b\n\nfin\n"), 0, 1), QStringLiteral("T\n1. "));
    QCOMPARE(lines(QStringLiteral("a\n\n4. x\n5. \n6. z\n\nfin\n"), 1, 2), QStringLiteral("4. x\n5. "));
}

// QTextDocument::clone() no copia el formato del primer bloque si está vacío.
void TestExporters::firstEmptyBlockKeepsItsFormat_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QString>("html");  // sin atributos
    QTest::newRow("otra lista") << "1. - a\n   - b\n\n   c\n2. d\n"
        << "<ol><li><br><ul><li>a</li><li>b</li></ul><p>c</p></li><li>d</li></ol>";
    QTest::newRow("tareas") << "5. - [ ] t\n6. d\n"
        << "<ol><li><br><ul><li>t</li></ul></li><li>d</li></ol>";
    QTest::newRow("raya en una lista") << "- ***\n- b\n" << "<ul><li><hr></li><li>b</li></ul>";
    QTest::newRow("raya en una cita") << "> ***\n> b\n" << "<hr><p>b</p>";
}

void TestExporters::firstEmptyBlockKeepsItsFormat()
{
    QFETCH(QString, markdown);
    QFETCH(QString, html);
    static const QRegularExpression attributesRe(QStringLiteral("<(\\w+) [^>]*>"));
    const auto bodyOf = [](QString out) {
        out = out.section(QStringLiteral("<body"), 1).section(QLatin1Char('>'), 1)
                  .section(QStringLiteral("</body>"), 0, 0);
        return out.replace(attributesRe, QStringLiteral("<\\1>")).remove(QLatin1Char('\n'));
    };
    const auto flat = flatDocument(markdown);
    QCOMPARE(bodyOf(mdexport::toHtmlDocument(flat.get(), spanish(), QString())), html);
    QCOMPARE(bodyOf(QString::fromUtf8(packageOf(flat.get(), &mdexport::writeEpub)
                                          .value(QStringLiteral("OEBPS/content.xhtml")))), html);
    const QString odf = odfBody(flat.get());
    QCOMPARE(odf.count(QStringLiteral("<text:list-item")), html.count(QStringLiteral("<li>")));
}

// Lo que exporta el programa lo tiene que leer el propio programa.
void TestExporters::ownFilesAreReadBack_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::newRow("listas que empiezan por otra")
        << "x\n\n- a\n- - [ ] pan\n  - [x] leche\n\n  nota\n\n  otra\n- c\n";
    QTest::newRow("numerada con viñetas")
        << "x\n\n1. uno\n2. - manzanas\n   - peras\n\n   Comprar hoy.\n3. tres\n";
    QTest::newRow("código") << "a\n\n```\nx = 1\n\ny = *2*\n```\n\nb\n";
    QTest::newRow("código en una lista") << "- a\n\n  p\n\n  ```\n  x\n    y\n  ```\n- b\n";
    QTest::newRow("párrafos tras la última lista") << "- a\n\n  p\n\n  1. x\n  2. y\n\n  z\n";
}

void TestExporters::ownFilesAreReadBack()
{
    QFETCH(QString, markdown);
    const auto saved = [](const QString &source) {
        QTextEdit edit;
        mdrender::setMarkdownWithExtensions(&edit, source);
        CodeBlockHighlighter highlighter(edit.document());
        // Las líneas en blanco entre bloques no dicen nada.
        static const QRegularExpression blankRe(QStringLiteral("\n\\s*\n"));
        return mdtable::documentMarkdown(edit.document()).replace(blankRe, QStringLiteral("\n")).trimmed();
    };
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, markdown);
    CodeBlockHighlighter highlighter(edit.document());
    const std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(edit.document()));
    QCOMPARE(saved(mdrichpaste::htmlToMarkdown(
                 mdexport::toHtmlDocument(flat.get(), spanish(), QString()))), saved(markdown));
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.epub"));
    QVERIFY(mdexport::writeEpub(flat.get(), path, spanish(), QString(), nullptr));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(saved(mdimport::epubToMarkdown(file.readAll())), saved(markdown));
}

// Qt pone el número en la primera celda: los demás `<li>` se quedaban sin lista.
void TestExporters::itemStartingWithATable()
{
    const auto flat = flatDocument(
        QStringLiteral("x\n\n1. uno\n2. | A |\n   |---|\n   | 1 |\n3. tres\n"));
    const QString html = mdexport::toHtmlDocument(flat.get(), spanish(), QString());
    static const QRegularExpression itemRe(QStringLiteral("<li[^>]*><table"));
    QCOMPARE(html.count(QStringLiteral("<li")), 3);
    QVERIFY2(html.contains(itemRe), qPrintable(html));
}

// Un párrafo vacío no puede llevar el nombre de un ancla, y el enlace no llevaba a ningún sitio.
void TestExporters::lonelyAnchorsAreDestinations()
{
    const auto flat = flatDocument(QStringLiteral(
        "[a](#y) [b](#z) [c](#f) [d](#g)\n\n- a\n- <a id=\"y\"></a>\n\n  def\n\n"
        "| <a id=\"z\"></a> | b |\n|---|---|\n| c | d |\n\nx\n\n<a id=\"f\"></a><a id=\"g\"></a>\n"));
    const QString html = mdexport::toHtmlDocument(flat.get(), spanish(), QString());
    const QString odf = odfBody(flat.get());
    for (const char *name : {"y", "z", "f", "g"}) {
        QCOMPARE(html.count(QStringLiteral("<a name=\"%1\">").arg(QLatin1String(name))), 1);
        QCOMPARE(odf.count(QStringLiteral("<text:bookmark text:name=\"%1\"").arg(QLatin1String(name))), 1);
    }
    QVERIFY(html.contains(QStringLiteral("<a name=\"y\"></a>def")));
}

void TestExporters::matricesAreReadable()
{
    const auto flat = flatDocument(QStringLiteral(
        "$$\n\\begin{pmatrix}1&2\\\\3&4\\end{pmatrix}\n$$\n"));
    QCOMPARE(mdexport::toPlainText(flat.get()).trimmed(), QStringLiteral("(1, 2; 3, 4)"));
}

// Con el párrafo empezado dentro de un `\href`, el `%` del título comentaba el resto del .aux.
void TestExporters::latexRunInHeadingsStartTheirParagraph()
{
    const QString tex = latexBody(QStringLiteral("#### Al 80%\n\n[I](http://b.b) de hoy.\n\n### Otro\n"));
    QVERIFY2(tex.startsWith(QStringLiteral("\\paragraph{Al 80\\%}\\leavevmode\n\\href{")), qPrintable(tex));
    QVERIFY(tex.contains(QStringLiteral("\\subsubsection{Otro}\n")));
}

// Qt solo escribe el primer nombre de un ancla, y aquí el encabezado lleva el suyo y el del autor.
void TestExporters::anchorAndHeadingAreBothDestinations_data()
{
    QTest::addColumn<QString>("target");
    QTest::newRow("en su linea") << "<a id=\"cap2\"></a>\n\n## Capítulo dos\n";
    QTest::newRow("pegada encima") << "<a id=\"cap2\"></a>\n## Capítulo dos\n";
    QTest::newRow("al final") << "## Capítulo dos <a id=\"cap2\"></a>\n";
    QTest::newRow("dos anclas") << "<a id=\"capítulo-dos\"></a><a id=\"cap2\"></a>texto\n";
}

void TestExporters::anchorAndHeadingAreBothDestinations()
{
    QFETCH(QString, target);
    const auto flat = flatDocument(
        QStringLiteral("[ir](#capítulo-dos) [ir](#cap2)\n\n") + target);
    const QString html = mdexport::toHtmlDocument(flat.get(), spanish(), QString());
    const QString epub = QString::fromUtf8(
        packageOf(flat.get(), &mdexport::writeEpub).value(QStringLiteral("OEBPS/content.xhtml")));
    for (const char *name : {"capítulo-dos", "cap2"}) {
        const QString quoted = QStringLiteral("=\"%1\"></a>").arg(QString::fromUtf8(name));
        QCOMPARE(html.count(QStringLiteral("name") + quoted), 1);
        QCOMPARE(epub.count(QStringLiteral("id") + quoted), 1);
    }
}

// En una lista, Qt dejaba el `<li` de una regla a medias y la lista sin cerrar.
void TestExporters::ruleInAListIsWellFormed()
{
    QTextDocument doc;
    QTextCursor c(&doc);
    c.insertText(QStringLiteral("uno"));
    c.insertHtml(QStringLiteral("<hr>"));
    c.movePosition(QTextCursor::End);
    c.insertText(QStringLiteral("dos"));
    c.select(QTextCursor::Document);
    c.createList(QTextListFormat::ListDisc);
    const int rules = [&doc] {
        int count = 0;
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next())
            count += b.textList()
                     && b.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        return count;
    }();
    QCOMPARE(rules, 1);
    static const QRegularExpression itemRe(QStringLiteral("<li[^<>]*><hr />"));
    const QString html = mdexport::toHtmlDocument(&doc, spanish(), QString());
    QVERIFY2(html.contains(itemRe), qPrintable(html));
    QCOMPARE(html.count(QStringLiteral("</li>")), html.count(QStringLiteral("<li")));
    QCOMPARE(html.count(QStringLiteral("</ul>")), 1);
    const QByteArray epub =
        packageOf(&doc, &mdexport::writeEpub).value(QStringLiteral("OEBPS/content.xhtml"));
    QVERIFY2(isWellFormedXml(epub), epub.constData());
    QVERIFY(QString::fromUtf8(epub).contains(itemRe));
}

void TestExporters::odfStructure_data()
{
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QString>("expected");
    const QString table = QStringLiteral(
        "<table:table><table:table-column table:number-columns-repeated=\"2\"/>"
        "<table:table-row><table:table-cell><text:p>A</text:p></table:table-cell>"
        "<table:table-cell><text:p>B</text:p></table:table-cell></table:table-row>"
        "<table:table-row><table:table-cell><text:p>c</text:p></table:table-cell>"
        "<table:table-cell><text:p>d</text:p></table:table-cell></table:table-row></table:table>"
        "<text:p></text:p>");
    const auto item = [](const QString &text, int start = 0) {
        return QStringLiteral("<text:list-item%2>%1</text:list-item>")
            .arg(text.startsWith(QLatin1Char('<')) ? text
                                                   : QStringLiteral("<text:p>%1</text:p>").arg(text),
                 start > 0 ? QStringLiteral(" text:start-value=\"%1\"").arg(start) : QString());
    };
    const auto list = [](const QString &items) {
        return QStringLiteral("<text:list>%1</text:list>").arg(items);
    };
    QTest::newRow("tabla tras una lista")
        << "- uno\n- dos\n\n| A | B |\n|---|---|\n| c | d |\n"
        << list(item("uno") + item("dos")) + table;
    QTest::newRow("tabla dentro de una lista")
        << "1. uno\n\n   | A | B |\n   |---|---|\n   | c | d |\n\n2. dos\n"
        << list(item("uno", 1)) + table + list(item("dos", 2));
    QTest::newRow("numero inicial")
        << "5. cinco\n6. seis\n\nx\n\n1. a\n"
        << list(item("cinco", 5) + item("seis")) + "<text:p>x</text:p>" + list(item("a", 1));
    QTest::newRow("tareas") << "- [ ] a\n- [x] b\n" << list(item("☐ a") + item("☒ b"));
    QTest::newRow("encabezados")
        << "# Uno\n\n### Tres\n"
        << "<text:h text:outline-level=\"1\">Uno</text:h><text:h text:outline-level=\"3\">Tres</text:h>";
    QTest::newRow("parrafo de un elemento")
        << "- a\n  - b\n\n    c\n\n  d\n- e\n"
        << list(item("<text:p>a</text:p>" + list(item("<text:p>b</text:p><text:p>c</text:p>"))
                     + "<text:p>d</text:p>")
                + item("e"));
}

// La estructura la pone el programa: Qt no cerraba una lista antes de una tabla, que desaparecía, ni
// escribía los encabezados, las casillas o el número en el que empieza una lista.
void TestExporters::odfStructure()
{
    QFETCH(QString, markdown);
    QFETCH(QString, expected);
    QCOMPARE(odfBody(flatDocument(markdown).get()), expected);
}

// Qt escribe los colores sin su transparencia: los avisos salían sobre azul o rojo macizos.
void TestExporters::odfColorsAreTheOnesSeen()
{
    QTextDocument doc;
    mdrender::load(&doc, QStringLiteral("> [!NOTE]\n> ==marca== `x`\n\n> cita\n>\n> | a |\n> |---|\n> | b |\n\n"
                                        "```\ncódigo\n```\n"));
    mdtypography::apply(&doc);
    CodeBlockHighlighter highlighter(&doc);
    const std::unique_ptr<QTextDocument> flat(mdexport::cloneForExport(&doc));
    const QString xml = QString::fromUtf8(
        packageOf(flat.get(), &mdexport::writeOdf).value(QStringLiteral("content.xml")));
    static const QRegularExpression colorRe(QStringLiteral("fo:background-color=\"([^\"]*)\""));
    QSet<QString> colors;
    for (const QRegularExpressionMatch &m : colorRe.globalMatch(xml))
        colors << m.captured(1);
    QVERIFY2(colors.size() >= 4, qPrintable(colors.values().join(QLatin1Char(' '))));
    for (const QString &color : std::as_const(colors))
        QVERIFY2(qGray(QColor(color).rgb()) > 200, qPrintable(color));
    // Gris 128 con alfa 30 sobre blanco.
    QVERIFY(colors.contains(QStringLiteral("#f1f1f1")) || colors.contains(QStringLiteral("#f0f0f0")));
}

void TestExporters::odfImages()
{
    QTemporaryDir dir;
    writeFile(dir.filePath(QStringLiteral("ancha.png")), pngBytes(qRgb(1, 1, 1), 1500, 500));
    writeFile(dir.filePath(QStringLiteral("alta.png")), pngBytes(qRgb(1, 1, 1), 600, 2600));
    const auto flat = flatDocument(
        QStringLiteral("[![enlazada](ancha.png)](https://x.com/a)\n\ndespués\n\n"
                       "![alta](alta.png)![alta](alta.png)\n\n![falta](no.png)\n"), dir.path());
    const QString body = odfBody(flat.get());
    // El enlace de una imagen dejaba el párrafo abierto, y lo de detrás no se veía.
    QVERIFY2(body.contains(QStringLiteral("</text:p><text:p>después</text:p><text:p>")),
             qPrintable(body));
    QCOMPARE(body.count(QStringLiteral("<draw:a xlink:type=\"simple\" xlink:href=\"https://x.com/a\">")),
             1);
    QVERIFY(body.contains(QStringLiteral("<svg:desc>enlazada</svg:desc>")));
    QVERIFY(body.contains(QStringLiteral("<text:p>[falta]</text:p>")));

    static const QRegularExpression frameRe(QStringLiteral(
        "draw:name=\"([^\"]*)\" svg:width=\"([\\d.]+)pt\" svg:height=\"([\\d.]+)pt\""));
    auto it = frameRe.globalMatch(body);
    QStringList names;
    while (it.hasNext()) {
        const auto m = it.next();
        names << m.captured(1);
        const double width = m.captured(2).toDouble();
        const double height = m.captured(3).toDouble();
        QVERIFY(width <= 482 && height <= 678);  // 17 × 23,9 cm
        const double ratio = names.size() == 1 ? 3.0 : 600.0 / 2600.0;
        QVERIFY(qAbs(width / height - ratio) < 0.01);
    }
    QCOMPARE(names.size(), 3);
    names.removeDuplicates();  // LibreOffice solo enseña una de las que se llaman igual
    QCOMPARE(names.size(), 3);
}

// Al quitarles el enlace, para que lo escriba el programa, quedaban iguales y no salía ninguna.
void TestExporters::odfEqualImagesKeepTheirLinks()
{
    QTemporaryDir dir;
    writeFile(dir.filePath(QStringLiteral("i.png")), pngBytes(qRgb(1, 1, 1)));
    const auto flat = flatDocument(
        QStringLiteral("[![r](i.png)](http://u1.com)[![r](i.png)](http://u2.com)![r](i.png)"
                       "![r](i.png)[![r](i.png)](http://u3.com)\n"), dir.path());
    const QString body = odfBody(flat.get());
    QCOMPARE(body.count(QStringLiteral("<draw:frame")), 5);
    for (int i = 1; i <= 3; ++i)
        QCOMPARE(body.count(QStringLiteral("xlink:href=\"http://u%1.com\"").arg(i)), 1);
    QVERIFY(!body.contains(QChar::ObjectReplacementCharacter));
}

void TestExporters::odfImagesKeepTheirAnchors()
{
    QTemporaryDir dir;
    writeFile(dir.filePath(QStringLiteral("i.png")), pngBytes(qRgb(1, 1, 1)));
    const auto flat = flatDocument(
        QStringLiteral("[a](#título) [b](#fig1) [c](#fig2)\n\n## ![icono](i.png) Título\n\n"
                       "<a id=\"fig1\"></a>![q](i.png)\n\n<a id=\"fig2\"></a>![q](no.png) pie\n"),
        dir.path());
    const QString body = odfBody(flat.get());
    static const QRegularExpression linkRe(QStringLiteral("xlink:href=\"#([^\"]+)\""));
    auto it = linkRe.globalMatch(body);
    int links = 0;
    for (; it.hasNext(); ++links) {
        const QString name = it.next().captured(1);
        QVERIFY2(body.contains(QStringLiteral("<text:bookmark text:name=\"%1\"/>").arg(name)),
                 qPrintable(body));
    }
    QCOMPARE(links, 3);
}

// Las que el programa bloquea en una página web se quedan sin ruta.
void TestExporters::imageWithNothingToSayLeavesNoText()
{
    QTextDocument page;
    page.setHtml(QStringLiteral("<p>antes <img src=\"\"><img src=\"http://e.invalid/\">"
                                "<img src=\"data:image/png;base64,AA/AA\"> despues</p>"));
    const QString odt = odfBody(&page);
    QVERIFY2(odt.contains(QStringLiteral("antes")) && !odt.contains(QLatin1Char('[')), qPrintable(odt));
    const QString docx = QString::fromUtf8(
        packageOf(&page, &mdexport::writeDocx).value(QStringLiteral("word/document.xml")));
    QVERIFY2(docx.contains(QStringLiteral("antes")) && !docx.contains(QLatin1Char('[')),
             qPrintable(docx));
}

void TestExporters::odfOfWebPageKeepsItsTable()
{
    QTextDocument page;
    page.setHtml(QStringLiteral("<table><tr><td colspan=2><p>1</p><p>2</p></td><td><ul><li>u</ul>"
                                "</td></tr><tr><td>a<td>b<td>c</table>"));
    const QString body = odfBody(&page);
    QVERIFY2(body.contains(QStringLiteral(
                 "<table:table-row><table:table-cell table:number-columns-spanned=\"2\">"
                 "<text:p>1</text:p><text:p>2</text:p></table:table-cell>"
                 "<table:covered-table-cell/><table:table-cell><text:list><text:list-item>"
                 "<text:p>u</text:p></text:list-item></text:list></table:table-cell>"
                 "</table:table-row><table:table-row><table:table-cell><text:p>a</text:p>")),
             qPrintable(body));
}

// El nombre lo escribe el autor del documento: `../clave?.png` parece una imagen y es otro archivo.
void TestExporters::onlyImagesAreEmbedded()
{
    QTemporaryDir dir;
    const QByteArray secret = "MI CLAVE SECRETA";
    writeFile(dir.filePath(QStringLiteral("clave")), secret);
    writeFile(dir.filePath(QStringLiteral("clave.png")), secret);
    const QByteArray png = pngBytes(qRgb(7, 7, 7));
    writeFile(dir.filePath(QStringLiteral("foto.jpg")), png);  // con la extensión cambiada
    const auto flat = flatDocument(
        QStringLiteral("![x](clave?.png) ![x](clave#x.png) ![x](clave.png) ![f](foto.jpg)\n"),
        dir.path());
    const QString html = mdexport::toHtmlDocument(flat.get(), spanish(), QString());
    QVERIFY(!html.contains(QString::fromLatin1(secret.toBase64())));
    QCOMPARE(html.count(QStringLiteral("data:")), 1);
    QVERIFY(html.contains(QStringLiteral("data:image/png;base64,")
                          + QString::fromLatin1(png.toBase64())));
    const auto parts = packageOf(flat.get(), &mdexport::writeEpub);
    for (const QByteArray &part : parts)
        QVERIFY(!part.contains(secret));

    QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("tex")));
    mdexport::toLatex(flat.get(), spanish(), QString(), dir.filePath(QStringLiteral("tex/a.tex")));
    QCOMPARE(QDir(dir.filePath(QStringLiteral("tex"))).entryList(QDir::Files),
             QStringList{QStringLiteral("a-img1.png")});
}

void TestExporters::latexImagesInTablesTakeTheirRoom()
{
    QTemporaryDir dir;
    writeFile(dir.filePath(QStringLiteral("ancha.png")), pngBytes(qRgb(1, 2, 3), 2000, 40));
    writeFile(dir.filePath(QStringLiteral("icono.png")), pngBytes(qRgb(1, 2, 3), 16, 16));
    const auto exported = [&dir](const QString &image) {
        QTextEdit edit;
        edit.document()->setBaseUrl(QUrl::fromLocalFile(dir.path() + QLatin1Char('/')));
        mdrender::setMarkdownWithExtensions(
            &edit, QStringLiteral("| a | b |\n|---|---|\n| ![](%1) | Descripción |\n").arg(image));
        return mdexport::toLatex(edit.document(), mdexport::Language{}, QString());
    };
    QVERIFY(exported(QStringLiteral("ancha.png")).contains(QStringLiteral("p{\\dimexpr")));
    QVERIFY(exported(QStringLiteral("icono.png")).contains(QStringLiteral("\\begin{longtable}{ll}")));
}

namespace {
QByteArray fileBytes(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

// `informe-img1.png` puede ser una imagen del usuario.
void TestExporters::latexNeverOverwritesUserImages()
{
    QTemporaryDir dir;
    const auto path = [&dir](const char *name) { return dir.filePath(QString::fromLatin1(name)); };
    const QByteArray red = pngBytes(qRgb(255, 0, 0));
    const QByteArray blue = pngBytes(qRgb(0, 0, 255));
    const QByteArray green = pngBytes(qRgb(0, 255, 0));
    writeFile(path("a-img1.png"), red);
    writeFile(path("a-img2.png"), blue);
    writeFile(path("otra.png"), green);
    const auto exported = [&](const QString &markdown) {
        const auto doc = flatDocument(markdown, dir.path());
        mdexport::LatexIssues issues;
        return mdexport::writeLatex(doc.get(), path("a.tex"), spanish(), QString(), nullptr, &issues)
               && issues.missingImages == 0;
    };
    const QString both = QStringLiteral("![x](a-img2.png) ![x](a-img1.png)\n");
    for (int i = 0; i < 2; ++i) {  // tampoco la segunda vez, con su nombre ya en el .tex
        QVERIFY(exported(both));
        QCOMPARE(fileBytes(path("a-img1.png")), red);
        QCOMPARE(fileBytes(path("a-img2.png")), blue);
    }
    // Las que puso la exportación sí se sustituyen: no se acumulan copias.
    QVERIFY(exported(QStringLiteral("![x](otra.png)\n")));
    const QStringList files = QDir(dir.path()).entryList(QDir::Files);
    writeFile(path("otra.png"), pngBytes(qRgb(9, 9, 9)));
    QVERIFY(exported(QStringLiteral("![x](otra.png)\n")));
    QCOMPARE(QDir(dir.path()).entryList(QDir::Files), files);
    QCOMPARE(fileBytes(path("a-img1.png")), red);
    QCOMPARE(fileBytes(path("a-img2.png")), blue);
}

// El .tex cita igual las imágenes que escribe y las que ya estaban en su sitio.
void TestExporters::latexReplacesOnlyItsOwnImages()
{
    QTemporaryDir dir;
    const auto path = [&dir](const char *name) { return dir.filePath(QString::fromLatin1(name)); };
    const QByteArray red = pngBytes(qRgb(255, 0, 0));
    const QByteArray blue = pngBytes(qRgb(0, 0, 255));
    const QByteArray green = pngBytes(qRgb(0, 255, 0));
    writeFile(path("foto.png"), blue);
    const auto exported = [&](const char *markdown, const char *tex) {
        const auto doc = flatDocument(QString::fromLatin1(markdown), dir.path());
        QVERIFY(mdexport::writeLatex(doc.get(), path(tex), spanish(), QString(), nullptr));
    };
    // La del usuario, que el documento deja de usar.
    writeFile(path("inf-img1.png"), red);
    exported("![a](inf-img1.png)\n", "inf.tex");
    QCOMPARE(fileBytes(path("inf-img1.png")), red);
    exported("![a](foto.png)\n", "inf.tex");
    QCOMPARE(fileBytes(path("inf-img1.png")), red);
    QVERIFY(fileBytes(path("inf.tex")).contains("{inf-img2.png}"));

    // Dos documentos con el mismo principio de nombre no comparten archivo.
    exported("![a](foto.png)\n", "b.v1.tex");
    exported("![a](foto.png)\n", "b.v2.tex");
    writeFile(path("foto.png"), green);
    exported("![a](foto.png)\n", "b.v1.tex");
    QCOMPARE(fileBytes(path("b-img1.png")), green);
    QCOMPARE(fileBytes(path("b-img2.png")), blue);
    QVERIFY(fileBytes(path("b.v2.tex")).contains("{b-img2.png}"));

    // Una que escribió la exportación y el usuario ha retocado.
    writeFile(path("b-img1.png"), red);
    exported("![a](foto.png)\n", "b.v1.tex");
    QCOMPARE(fileBytes(path("b-img1.png")), red);

    // No se acumulan copias, tampoco con un nombre que en el .tex va escapado.
    for (int i = 0; i < 3; ++i) {
        writeFile(path("foto.png"), pngBytes(qRgb(i, i, i)));
        exported("![a](foto.png)\n", "mi_doc.tex");
        exported("![a](foto.png)\n", "c--d.tex");
    }
    QCOMPARE(QDir(dir.path()).entryList({QStringLiteral("mi_doc*"), QStringLiteral("c--d*")}),
             (QStringList{QStringLiteral("c--d-img1.png"), QStringLiteral("c--d.tex"),
                          QStringLiteral("mi_doc-img1.png"), QStringLiteral("mi_doc.tex")}));
}

void TestExporters::latexFailedExportLeavesThePreviousOne()
{
    QTemporaryDir dir;
    writeFile(dir.filePath(QStringLiteral("foto.png")), pngBytes(qRgb(1, 1, 1)));
    QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("out/a.tex")));  // ahí no se puede escribir
    const auto doc = flatDocument(QStringLiteral("![x](foto.png)\n"), dir.path());
    QString error;
    QVERIFY(!mdexport::writeLatex(doc.get(), dir.filePath(QStringLiteral("out/a.tex")), spanish(),
                                  QString(), &error));
    QCOMPARE(QDir(dir.filePath(QStringLiteral("out")))
                 .entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot),
             QStringList{QStringLiteral("a.tex")});
}

void TestExporters::latexReportsMissingImages()
{
    QTemporaryDir dir;
    const auto doc = flatDocument(QStringLiteral("![x](no-esta.png)\n"), dir.path());
    mdexport::LatexIssues issues;
    QVERIFY(mdexport::writeLatex(doc.get(), dir.filePath(QStringLiteral("a.tex")), spanish(),
                                 QString(), nullptr, &issues));
    QCOMPARE(issues.missingImages, 1);
    QVERIFY(fileBytes(dir.filePath(QStringLiteral("a.tex"))).contains("\\texttt{[x]}"));
}

void TestExporters::imageIsNotTakenFromTheWorkingDirectory()
{
    QTemporaryDir dir;
    QTemporaryDir other;
    writeFile(other.filePath(QStringLiteral("foto.png")), pngBytes(qRgb(255, 0, 0), 60, 60));
    const QString before = QDir::currentPath();
    QVERIFY(QDir::setCurrent(other.path()));
    const auto flat = flatDocument(QStringLiteral("![x](foto.png)\n"), dir.path());
    const QString html = mdexport::toHtmlDocument(flat.get(), spanish(), QString());
    const QString odf = odfBody(flat.get());
    mdexport::bakeImageResources(flat.get());  // el PDF
    QImage page(200, 200, QImage::Format_RGB32);
    page.fill(Qt::white);
    QPainter painter(&page);
    mdexport::paintDocumentPage(&painter, flat.get(), QRectF(0, 0, 200, 200));
    painter.end();
    QDir::setCurrent(before);

    QVERIFY(!html.contains(QStringLiteral("data:")));
    QCOMPARE(odf, QStringLiteral("<text:p>[x]</text:p>"));
    for (int y = 0; y < page.height(); ++y)
        for (int x = 0; x < page.width(); ++x)
            QVERIFY(page.pixel(x, y) != qRgb(255, 0, 0));
}

QTEST_MAIN(TestExporters)
#include "tst_exporters.moc"
