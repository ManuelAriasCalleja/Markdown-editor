#include <QtTest>

#include <QTextList>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextEdit>

#include "insertcontroller.h"
#include "markdownrender.h"
#include "outline.h"
#include "tableedit.h"

// Pruebas de la extracción pura de encabezados (mdoutline::headingsOf) que
// alimenta el panel de esquema. Se construye el documento con setMarkdown, que
// es la misma ruta que usa el editor para fijar headingLevel() en los bloques.
class TestOutline : public QObject
{
    Q_OBJECT

private slots:
    void headingsThatAreOnlyAnObject();
    void tocKeepsTheTitlesAsText_data();
    void tocKeepsTheTitlesAsText();
    void filterIgnoresAccents();
    void nullDocReturnsEmpty();
    void headingLinesAfterAnEmptyFirstItem();
    void emptyDocHasNoHeadings();
    void plainTextHasNoHeadings();
    void extractsHeadingsWithLevels();
    void ignoresNonHeadingParagraphs();
    void blockNumberPointsToTheHeading();

    void tocEmptyForNoHeadings();
    void tocNestsByLevel();
    void tocCompactsLevelJumps();
    void tocRoundTripsThroughMarkdown();

    void moveSectionAfterSibling();
    void moveSectionBeforeSibling();
    void moveSectionCarriesSubsections();
    void moveSectionToEnd();
    void moveSectionIgnoresCodeFenceHashes();
    void moveSectionInvalidIsNoOp();
    void moveSectionIntoItselfIsNoOp();
    void headingsInsideOtherBlocksDoNotMove();

    void shiftedLevelClampsAndIgnoresNonHeadings();

    void visibleOrdinalsEmptyFilterShowsAll();
    void visibleOrdinalsMatchKeepsAncestors();
    void visibleOrdinalsNoMatchIsEmpty();
};

// La copia en la que se buscan perdía la lista del primer bloque, y todas las líneas se corrían.
void TestOutline::headingLinesAfterAnEmptyFirstItem()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("1. - a\n   - b\n\n   c\n\n# A\n\n# B\n"));
    const QStringList lines = mdtable::documentMarkdown(edit.document()).split(QLatin1Char('\n'));
    QCOMPARE(mdoutline::headingLines(edit.document()),
             QList<int>({int(lines.indexOf(QStringLiteral("# A"))), int(lines.indexOf(QStringLiteral("# B")))}));
}

void TestOutline::nullDocReturnsEmpty()
{
    QVERIFY(mdoutline::headingsOf(nullptr).isEmpty());
}

void TestOutline::emptyDocHasNoHeadings()
{
    QTextDocument doc;
    QVERIFY(mdoutline::headingsOf(&doc).isEmpty());
}

void TestOutline::plainTextHasNoHeadings()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("solo texto\n\notro párrafo"));
    QVERIFY(mdoutline::headingsOf(&doc).isEmpty());
}

void TestOutline::extractsHeadingsWithLevels()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Uno\n\n## Dos\n\n### Tres"));

    const QList<OutlineHeading> h = mdoutline::headingsOf(&doc);
    QCOMPARE(h.size(), 3);
    QCOMPARE(h[0].level, 1);
    QCOMPARE(h[0].text, QStringLiteral("Uno"));
    QCOMPARE(h[1].level, 2);
    QCOMPARE(h[1].text, QStringLiteral("Dos"));
    QCOMPARE(h[2].level, 3);
    QCOMPARE(h[2].text, QStringLiteral("Tres"));
}

void TestOutline::ignoresNonHeadingParagraphs()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Título\n\npárrafo normal\n\n## Sección"));

    const QList<OutlineHeading> h = mdoutline::headingsOf(&doc);
    QCOMPARE(h.size(), 2);
    QCOMPARE(h[0].text, QStringLiteral("Título"));
    QCOMPARE(h[1].text, QStringLiteral("Sección"));
}

void TestOutline::blockNumberPointsToTheHeading()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Alfa\n\npárrafo\n\n## Beta"));

    // El blockNumber guardado debe resolver al bloque correcto (es lo que usa la
    // navegación: findBlockByNumber para llevar el cursor allí).
    for (const OutlineHeading &heading : mdoutline::headingsOf(&doc)) {
        const QTextBlock block = doc.findBlockByNumber(heading.blockNumber);
        QVERIFY(block.isValid());
        QCOMPARE(block.text(), heading.text);
    }
}

void TestOutline::tocEmptyForNoHeadings()
{
    QVERIFY(mdoutline::tableOfContentsMarkdown({}).isEmpty());
}

void TestOutline::tocNestsByLevel()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Uno\n\n## Dos\n\n### Tres\n\n## Cuatro"));

    const QString toc = mdoutline::tableOfContentsMarkdown(mdoutline::headingsOf(&doc));
    QCOMPARE(toc, QStringLiteral("- Uno\n  - Dos\n    - Tres\n  - Cuatro\n"));
}

void TestOutline::tocCompactsLevelJumps()
{
    // Un salto de nivel (H1 → H3) no debe dejar una sangría de dos niveles: la
    // profundidad la marca la pila de ancestros, no el número de nivel.
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("# Uno\n\n### Tres"));

    const QString toc = mdoutline::tableOfContentsMarkdown(mdoutline::headingsOf(&doc));
    QCOMPARE(toc, QStringLiteral("- Uno\n  - Tres\n"));
}

void TestOutline::tocRoundTripsThroughMarkdown()
{
    // El Markdown generado debe releerse como una lista anidada con los mismos
    // textos (es lo que se inserta en el documento con fromMarkdown).
    QTextDocument src;
    src.setMarkdown(QStringLiteral("# Alfa\n\n## Beta\n\n## Gamma"));
    const QString toc = mdoutline::tableOfContentsMarkdown(mdoutline::headingsOf(&src));

    QTextDocument rendered;
    rendered.setMarkdown(toc);
    const QString plain = rendered.toPlainText();
    QVERIFY(plain.contains(QStringLiteral("Alfa")));
    QVERIFY(plain.contains(QStringLiteral("Beta")));
    QVERIFY(plain.contains(QStringLiteral("Gamma")));
    // Y no debe haber dejado ningún encabezado (es una lista, no títulos).
    QVERIFY(mdoutline::headingsOf(&rendered).isEmpty());
}

// Como lo hace la ventana: la línea de cada encabezado sale del documento.
static QString moveIn(const QString &md, int from, int to, bool placeAfter)
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, md);
    return mdoutline::moveSection(mdtable::documentMarkdown(edit.document()),
                                  mdoutline::headingLines(edit.document()), from, to, placeAfter);
}

// --- moveSection (reordenación de secciones) -------------------------------

void TestOutline::moveSectionAfterSibling()
{
    // Tres secciones de nivel 1; mover la 0 (Alfa) tras la 1 (Beta).
    const QString md = QStringLiteral(
        "# Alfa\n\na\n\n# Beta\n\nb\n\n# Gamma\n\ng\n");
    const QString out = moveIn(md, 0, 1, /*placeAfter=*/true);
    const int alfa = out.indexOf(QStringLiteral("# Alfa"));
    const int beta = out.indexOf(QStringLiteral("# Beta"));
    const int gamma = out.indexOf(QStringLiteral("# Gamma"));
    QVERIFY(beta >= 0 && alfa >= 0 && gamma >= 0);
    QVERIFY(beta < alfa);          // Beta ahora antes que Alfa
    QVERIFY(alfa < gamma);         // Alfa antes que Gamma
    QVERIFY(out.contains(QStringLiteral("a\n")));  // el contenido viaja con su sección
}

void TestOutline::moveSectionBeforeSibling()
{
    const QString md = QStringLiteral("# Alfa\n\na\n\n# Beta\n\nb\n");
    const QString out = moveIn(md, 1, 0, /*placeAfter=*/false);
    QVERIFY(out.indexOf(QStringLiteral("# Beta")) < out.indexOf(QStringLiteral("# Alfa")));
}

void TestOutline::moveSectionCarriesSubsections()
{
    // La sección Alfa incluye su subsección Alfa.1; al mover Alfa tras Beta debe
    // arrastrar la subsección.
    const QString md = QStringLiteral(
        "# Alfa\n\na\n\n## Alfa.1\n\na1\n\n# Beta\n\nb\n");
    const QString out = moveIn(md, 0, 2, /*placeAfter=*/true);
    const int beta = out.indexOf(QStringLiteral("# Beta"));
    const int alfa = out.indexOf(QStringLiteral("# Alfa"));
    const int sub = out.indexOf(QStringLiteral("## Alfa.1"));
    QVERIFY(beta < alfa);          // Beta antes que Alfa
    QVERIFY(alfa < sub);           // la subsección sigue tras su sección
}

void TestOutline::moveSectionToEnd()
{
    const QString md = QStringLiteral("# Alfa\n\na\n\n# Beta\n\nb\n# Gamma\n\ng\n");
    // Mover Alfa tras la última sección (Gamma).
    const QString out = moveIn(md, 0, 2, /*placeAfter=*/true);
    QVERIFY(out.indexOf(QStringLiteral("# Alfa")) > out.indexOf(QStringLiteral("# Gamma")));
}

void TestOutline::moveSectionIgnoresCodeFenceHashes()
{
    // El `# no es título` dentro del bloque de código no cuenta como encabezado:
    // solo hay 2 secciones (ordinales 0 y 1).
    const QString md = QStringLiteral(
        "# Uno\n\n```\n# no es título\n```\n\n# Dos\n\nd\n");
    const QString out = moveIn(md, 0, 1, /*placeAfter=*/true);
    QVERIFY(out.indexOf(QStringLiteral("# Dos")) < out.indexOf(QStringLiteral("# Uno")));
    // El comentario del bloque de código viaja con la sección Uno, intacto.
    QVERIFY(out.contains(QStringLiteral("# no es título")));
}

void TestOutline::moveSectionInvalidIsNoOp()
{
    const QString md = QStringLiteral("# Alfa\n\n# Beta\n");
    QCOMPARE(moveIn(md, 5, 0, true).trimmed(), md.trimmed());   // origen fuera de rango
    QCOMPARE(moveIn(md, 0, 9, false).trimmed(), md.trimmed());  // destino fuera de rango
}

void TestOutline::moveSectionIntoItselfIsNoOp()
{
    // Mover una sección dentro de su propia subsección no debe hacer nada.
    const QString md = QStringLiteral("# Alfa\n\n## Alfa.1\n\n# Beta\n");
    QCOMPARE(moveIn(md, 0, 1, true).trimmed(), md.trimmed());   // destino = subsección de origen
}

void TestOutline::headingsInsideOtherBlocksDoNotMove()
{
    // Los de una lista o una cita salen en el índice, pero son contenido de su sección.
    const QString md = QStringLiteral(
        "# Uno\n\n- # lista\n\n> ## cita\n\n## Sub\n\n# Dos\n\nd\n\n# Tres\n");
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, md);
    QCOMPARE(mdoutline::headingsOf(edit.document()).size(), 6);
    const QList<int> lines = mdoutline::headingLines(edit.document());
    QCOMPARE(lines.size(), 6);
    QCOMPARE(lines.at(1), -1);
    QCOMPARE(lines.at(2), -1);
    QCOMPARE(moveIn(md, 1, 4, true), mdtable::documentMarkdown(edit.document()));

    const QString out = moveIn(md, 4, 0, false);  // «Dos» delante de «Uno»
    QVERIFY(out.startsWith(QStringLiteral("# Dos\n\nd\n\n# Uno\n")));
    QVERIFY(out.contains(QStringLiteral("- # lista")));
    QVERIFY(out.trimmed().endsWith(QStringLiteral("# Tres")));
}

void TestOutline::shiftedLevelClampsAndIgnoresNonHeadings()
{
    // Promover (−1) hacia H1, degradar (+1) hacia H6.
    QCOMPARE(mdoutline::shiftedLevel(3, -1), 2);
    QCOMPARE(mdoutline::shiftedLevel(2, 1), 3);
    // Límites: H1 no sube más, H6 no baja más.
    QCOMPARE(mdoutline::shiftedLevel(1, -1), 1);
    QCOMPARE(mdoutline::shiftedLevel(6, 1), 6);
    // No es encabezado (0 = párrafo): sin cambio.
    QCOMPARE(mdoutline::shiftedLevel(0, -1), 0);
    QCOMPARE(mdoutline::shiftedLevel(0, 1), 0);
}

void TestOutline::visibleOrdinalsEmptyFilterShowsAll()
{
    const QList<OutlineHeading> hs{{1, "A", 0}, {2, "A1", 1}, {1, "B", 2}};
    QCOMPARE(mdoutline::visibleOrdinals(hs, QString()), (QSet<int>{0, 1, 2}));
    QCOMPARE(mdoutline::visibleOrdinals(hs, QStringLiteral("   ")), (QSet<int>{0, 1, 2}));
}

void TestOutline::visibleOrdinalsMatchKeepsAncestors()
{
    // A(1) > A1(2) > A1a(3), B(1). Filtro "a1a": coincide el 2 y arrastra sus
    // ancestros (0 y 1); el 3 (B) no.
    const QList<OutlineHeading> hs{
        {1, "Alpha", 0}, {2, "Beta", 1}, {3, "A1a target", 2}, {1, "Gamma", 3}};
    QCOMPARE(mdoutline::visibleOrdinals(hs, QStringLiteral("target")),
             (QSet<int>{0, 1, 2}));
    // Coincidencia sin distinguir mayúsculas y por subcadena.
    QCOMPARE(mdoutline::visibleOrdinals(hs, QStringLiteral("gamm")), (QSet<int>{3}));
}

void TestOutline::visibleOrdinalsNoMatchIsEmpty()
{
    const QList<OutlineHeading> hs{{1, "A", 0}, {2, "B", 1}};
    QVERIFY(mdoutline::visibleOrdinals(hs, QStringLiteral("zzz")).isEmpty());
}

void TestOutline::headingsThatAreOnlyAnObject()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral(
        "# $\\frac{a}{b}$\n\n# ![logo](x.png)\n\n# Con $\\frac{a}{b}$ dentro\n\n# <a id=\"x\"></a>Uno\n\n"
        "# [![Build](a.svg)](https://x.es)\n"));
    QStringList titles;
    for (const OutlineHeading &h : mdoutline::headingsOf(edit.document()))
        titles << h.text;
    QCOMPARE(titles, (QStringList{QStringLiteral("a⁄b"), QStringLiteral("logo"),
                                  QStringLiteral("Con a⁄b dentro"), QStringLiteral("Uno"),
                                  QStringLiteral("Build")}));
}

void TestOutline::tocKeepsTheTitlesAsText_data()
{
    QTest::addColumn<QString>("title");
    for (const char *title : {"1. Introducción", "2) Desarrollo", "vector<T> rápido", "[x] y", "- guion",
                              "# almohadilla", "`código` y *a* _b_", "$5 y $6", "C:\\dir", "&lt; a &amp; b",
                              "www.ejemplo.es y https://x.es", "a | b", "---", "~~no~~", "[a](b)", "![a](b)",
                              "<div>", "<b>", "</b>", "<!-- a", "<br> y <i>x</i>", "$a$", "de $x^2$ a $$y$$", "\\$a$", "\\^2^"})
        QTest::newRow(title) << QString::fromUtf8(title);
}

void TestOutline::tocKeepsTheTitlesAsText()
{
    QFETCH(QString, title);
    QTextEdit edit;
    edit.setPlainText(title + QStringLiteral("\nOtro\n"));
    QTextCursor c(edit.document());
    for (int level = 1; level <= 2; ++level) {
        QTextBlockFormat format;
        format.setHeadingLevel(level);
        c.setBlockFormat(format);
        c.movePosition(QTextCursor::NextBlock);
    }
    edit.moveCursor(QTextCursor::End);
    InsertController insert(&edit, nullptr, nullptr);
    insert.insertTableOfContents();
    const auto listed = [](const QTextDocument *doc) {
        QStringList out;
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
            if (b.textList())
                out << QString::number(b.textList()->format().indent()) + b.text();
        return out;
    };
    const QStringList expected{QLatin1Char('1') + title, QStringLiteral("2Otro")};
    QCOMPARE(listed(edit.document()), expected);
    for (QTextBlock b = edit.document()->begin(); b.isValid(); b = b.next())
        QVERIFY(b.blockFormat().marker() == QTextBlockFormat::MarkerType::NoMarker);

    // Y al guardar y reabrir.
    QTextEdit again;
    mdrender::setMarkdownWithExtensions(&again, mdtable::documentMarkdown(edit.document()));
    QCOMPARE(listed(again.document()), expected);
}

void TestOutline::filterIgnoresAccents()
{
    const QList<OutlineHeading> headings{{1, QStringLiteral("Introducción"), 0},
                                         {1, QStringLiteral("Otro"), 1}};
    QCOMPARE(mdoutline::visibleOrdinals(headings, QStringLiteral("INTRODUCCION")), QSet<int>{0});
    QCOMPARE(mdoutline::visibleOrdinals(headings, QStringLiteral("introducción")), QSet<int>{0});
}

QTEST_MAIN(TestOutline)
#include "tst_outline.moc"
