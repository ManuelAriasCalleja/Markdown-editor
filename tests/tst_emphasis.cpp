#include <QtTest>

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include "emphasis.h"
#include "markdownrender.h"
#include "tableedit.h"

// `QTextDocument::toMarkdown()` LEE el énfasis de un encabezado al cargar pero no lo
// ESCRIBE al guardar: `## uno **negrita** y *cursiva* fin` volvía a disco como
// `## uno negrita y cursiva fin`. Pérdida real de contenido, y solo en encabezados
// (en párrafos, citas, listas y celdas de tabla Qt lo emite bien).
class TestEmphasis : public QObject
{
    Q_OBJECT

private slots:
    void boldSurvivesRoundTrip();
    void italicSurvivesRoundTrip();
    void strikeSurvivesRoundTrip();
    void boldAndItalicNestTogether();
    void emphasisAtStartOfHeadingSurvives();
    void everyHeadingLevelSurvives();
    void adjacentRunsShareOnePairOfMarks();
    void plainHeadingGainsNoMarks();
    void codeSpanAndLinkAreNotDoubleMarked();
    void formulaInHeadingIsNotItalicised();
    void emphasisInsideALinkKeepsItsMarks();
    void bodyEmphasisIsUnaffected();
    void roundTripIsStable();
    void noSentinelLeaksIntoTheMarkdown();
    void trailingSpaceStaysOutsideTheMarks();
    void crossedRunsNest();
    void gluedMarksNeverReachTheText();
    void tagsStayWhole_data();
    void tagsStayWhole();
    void codeKeepsItsEmphasis();
    void nullSafe();
};

namespace {

const auto kFeat = mdrender::kMarkdownFeatures;

// El camino real: pipeline de carga (protect + renderPasses) y serialización canónica.
QString roundTrip(const QString &md)
{
    QTextDocument doc;
    doc.setMarkdown(mdrender::protect(md), kFeat);
    mdrender::renderPasses(&doc);
    return mdtable::documentMarkdown(&doc).trimmed();
}

}  // namespace

// El caso que se reportó.
void TestEmphasis::boldSurvivesRoundTrip()
{
    QCOMPARE(roundTrip(QStringLiteral("## uno **negrita** fin\n")),
             QStringLiteral("## uno **negrita** fin"));
}

void TestEmphasis::italicSurvivesRoundTrip()
{
    QCOMPARE(roundTrip(QStringLiteral("## uno *cursiva* fin\n")),
             QStringLiteral("## uno *cursiva* fin"));
}

void TestEmphasis::strikeSurvivesRoundTrip()
{
    QCOMPARE(roundTrip(QStringLiteral("## uno ~~tachado~~ fin\n")),
             QStringLiteral("## uno ~~tachado~~ fin"));
}

// Negrita y cursiva sobre el mismo run: un solo par anidado, no dos sueltos.
void TestEmphasis::boldAndItalicNestTogether()
{
    QCOMPARE(roundTrip(QStringLiteral("## uno ***ambas*** fin\n")),
             QStringLiteral("## uno ***ambas*** fin"));
}

// Si el énfasis ABRE el encabezado, el run del `**` es el primero del bloque y no
// queda ningún fragmento con el formato estructural del que distinguirlo.
void TestEmphasis::emphasisAtStartOfHeadingSurvives()
{
    QCOMPARE(roundTrip(QStringLiteral("## **al principio** fin\n")),
             QStringLiteral("## **al principio** fin"));
}

void TestEmphasis::everyHeadingLevelSurvives()
{
    for (int level = 1; level <= 6; ++level) {
        const QString hashes(level, QLatin1Char('#'));
        const QString md = hashes + QStringLiteral(" a **b** c\n");
        QCOMPARE(roundTrip(md), md.trimmed());
    }
}

// Dos fragmentos contiguos con el mismo énfasis (aquí un enlace en negrita seguido de
// más negrita) tienen que compartir un par de marcas: `**x****y**` no es negrita para
// ningún lector de Markdown.
void TestEmphasis::adjacentRunsShareOnePairOfMarks()
{
    const QString out = roundTrip(
        QStringLiteral("## uno **[enlace](http://e.com) y mas** fin\n"));
    QVERIFY2(!out.contains(QStringLiteral("****")), qPrintable(out));
    QCOMPARE(out, QStringLiteral("## uno **[enlace](http://e.com) y mas** fin"));
}

// El encabezado va entero en negrita por ser encabezado: eso NO es un `**` del fuente
// y no debe aparecer al guardar. El h4 es el nivel delicado (su paso de tamaño es 0).
void TestEmphasis::plainHeadingGainsNoMarks()
{
    QCOMPARE(roundTrip(QStringLiteral("## solo texto\n")), QStringLiteral("## solo texto"));
    QCOMPARE(roundTrip(QStringLiteral("#### solo texto\n")), QStringLiteral("#### solo texto"));
}

// Código y enlaces sí los emite Qt: no hay que añadirles nada (y el código no puede
// acabar con las marcas DENTRO de los acentos graves).
void TestEmphasis::codeSpanAndLinkAreNotDoubleMarked()
{
    QCOMPARE(roundTrip(QStringLiteral("## uno `codigo` y [enlace](http://e.com)\n")),
             QStringLiteral("## uno `codigo` y [enlace](http://e.com)"));
}

// Los runs de una fórmula son cursiva: si el paso de los encabezados corriera antes
// que el de las fórmulas, saldrían envueltos en `*…*`.
void TestEmphasis::formulaInHeadingIsNotItalicised()
{
    const QString out = roundTrip(QStringLiteral("## uno $x^2$ fin\n"));
    QVERIFY2(!out.contains(QLatin1Char('*')), qPrintable(out));
    QCOMPARE(out, QStringLiteral("## uno $x^2$ fin"));
}

// Énfasis sobre PARTE de un enlace: Qt lo partía en dos.
void TestEmphasis::emphasisInsideALinkKeepsItsMarks()
{
    const QString md =
        QStringLiteral("Un [enlace **destacado**](https://ejemplo.com) dentro");
    QCOMPARE(roundTrip(md), md);
    QCOMPARE(roundTrip(QStringLiteral("## ") + md), QStringLiteral("## ") + md);
}

// Fuera de los encabezados no se toca nada: ahí Qt ya emitía las marcas.
void TestEmphasis::bodyEmphasisIsUnaffected()
{
    QCOMPARE(roundTrip(QStringLiteral("Parrafo **negrita** y *cursiva* fin\n")),
             QStringLiteral("Parrafo **negrita** y *cursiva* fin"));
    QCOMPARE(roundTrip(QStringLiteral("> cita **negrita**\n")),
             QStringLiteral("> cita **negrita**"));
}

// Guardar dos veces no duplica las marcas (la marca de carga se conserva y los
// centinelas no dejan rastro en el documento).
void TestEmphasis::roundTripIsStable()
{
    const QString once = roundTrip(QStringLiteral("## uno **negrita** y *cursiva* fin\n"));
    QCOMPARE(roundTrip(once + QLatin1Char('\n')), once);
}

void TestEmphasis::noSentinelLeaksIntoTheMarkdown()
{
    const QString out = roundTrip(
        QStringLiteral("## **a** y *b* y ~~c~~\n\ntexto\n\n### **d**\n"));
    for (const QChar &ch : out)
        QVERIFY2(ch.unicode() < 0xFDD0 || ch.unicode() > 0xFDEF, qPrintable(out));
}

// Un run que acaba en espacio (lo produce, por ejemplo, pegar HTML) no puede llevar la
// marca de cierre tras el espacio: `*a *` no es cursiva para un lector de Markdown.
void TestEmphasis::trailingSpaceStaysOutsideTheMarks()
{
    QTextDocument doc;
    QTextCursor c(&doc);
    QTextBlockFormat bf;
    bf.setHeadingLevel(2);
    c.setBlockFormat(bf);
    QTextCharFormat italic;
    italic.setFontItalic(true);
    c.insertText(QStringLiteral("cursiva "), italic);
    c.insertText(QStringLiteral("fin"), QTextCharFormat());

    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(),
             QStringLiteral("## *cursiva* fin"));
}

// En Markdown una marca no puede cerrarse dentro de otra: hay que partirla.
void TestEmphasis::crossedRunsNest()
{
    QTextDocument doc;
    QTextCursor c(&doc);
    QTextCharFormat bold;
    bold.setFontWeight(QFont::Bold);
    QTextCharFormat both = bold;
    both.setFontItalic(true);
    QTextCharFormat italic;
    italic.setFontItalic(true);
    c.insertText(QStringLiteral("uno "), bold);
    c.insertText(QStringLiteral("dos "), both);
    c.insertText(QStringLiteral("tres"), italic);
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(), QStringLiteral("**uno *dos*** *tres*"));
}

// Pegados, los asteriscos de uno y otro no se distinguen: se queda sin énfasis una letra, pero
// no aparecen asteriscos en el texto.
void TestEmphasis::gluedMarksNeverReachTheText()
{
    QTextDocument doc;
    QTextCursor c(&doc);
    QTextCharFormat bold;
    bold.setFontWeight(QFont::Bold);
    QTextCharFormat italic;
    italic.setFontItalic(true);
    c.insertText(QStringLiteral("Quijo"), bold);
    c.insertText(QStringLiteral("tesco"), italic);
    c.insertText(QStringLiteral(" * "), bold);
    c.insertText(QStringLiteral("**"), italic);
    const QString once = mdtable::documentMarkdown(&doc);
    QTextDocument again;
    again.setMarkdown(mdrender::protect(once), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&again);
    QCOMPARE(again.firstBlock().text(), doc.firstBlock().text());
    QCOMPARE(mdtable::documentMarkdown(&again), once);
}

// Si la marca no puede ir detrás de una etiqueta, tampoco queda entre las dos de su elemento: un ancla
// partida deja de serlo.
void TestEmphasis::tagsStayWhole_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("start");
    QTest::addColumn<int>("end");
    QTest::addColumn<QString>("out");
    QTest::newRow("ancla al final") << "hola <a id=\"x\"></a>adios" << 0 << 6 << "**hola** <a id=\"x\"></a>adios";
    QTest::newRow("solo el ancla") << "<a id=\"x\"></a>hola" << 0 << 1 << "<a id=\"x\"></a>hola";
    QTest::newRow("ancla con un espacio detrás")
        << "hola <a id=\"x\"></a> adios" << 0 << 6 << "**hola <a id=\"x\"></a>** adios";
    QTest::newRow("etiqueta al final") << "hola <b>adios</b>que" << 0 << 17 << "**hola** <b>**adios**</b>que";
    QTest::newRow("etiqueta al principio") << "que<b>adios</b> hola" << 3 << 20 << "que<b>**adios**</b> **hola**";
    QTest::newRow("dos etiquetas") << "<b><i>k</i></b>que" << 0 << 15 << "<b>**<i>k</i>**</b>que";
    // Lo que elige quien escribe no se toca.
    QTest::newRow("media etiqueta") << "hola <b>adios</b>" << 0 << 13 << "**hola <b>adios**</b>";
}

void TestEmphasis::tagsStayWhole()
{
    QFETCH(QString, md);
    QFETCH(int, start);
    QFETCH(int, end);
    QFETCH(QString, out);
    QTextDocument doc;
    doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&doc);
    QTextCursor c(&doc);
    c.setPosition(start);
    c.setPosition(end, QTextCursor::KeepAnchor);
    QTextCharFormat bold;
    bold.setFontWeight(QFont::Bold);
    c.mergeCharFormat(bold);
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(), out);
    QTextDocument again;
    again.setMarkdown(mdrender::protect(out), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&again);
    QCOMPARE(mdtable::documentMarkdown(&again).trimmed(), out);
    QCOMPARE(again.toPlainText(), doc.toPlainText());
}

// Qt no le pone al código el énfasis en el que está, y al guardar se perdía.
void TestEmphasis::codeKeepsItsEmphasis()
{
    const QString md = QStringLiteral("**`a`** *`b` c* ~~`d`~~ **e `f` *g***");
    QTextDocument doc;
    doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&doc);
    QVERIFY(doc.firstBlock().begin().fragment().charFormat().fontWeight() >= QFont::Bold);
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(), md);
}

void TestEmphasis::nullSafe()
{
    mdemphasis::markExplicitBold(nullptr);
    mdemphasis::replaceWithSentinels(nullptr);
    QCOMPARE(mdemphasis::restoreFromSentinels(QString()), QString());
}

QTEST_MAIN(TestEmphasis)
#include "tst_emphasis.moc"
