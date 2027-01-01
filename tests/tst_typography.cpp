#include <QtTest>
#include <QTextTable>
#include <QImage>
#include <QPainter>
#include <QAbstractTextDocumentLayout>

#include <QTextBlock>
#include <QTextDocument>

#include "admonitions.h"
#include "markdownrender.h"
#include "tableedit.h"
#include "typography.h"

// Pruebas de la pasada de tipografía del documento (mdtypography): que dé ritmo a los
// encabezados, panel al código y tinte a las citas, sin tocar el round-trip ni el
// estado «modificado», y sin doble-tintar las admoniciones ni las tablas.
class TestTypography : public QObject
{
    Q_OBJECT
private slots:
    void headingMarginsDecreaseWithLevel();
    void tintsAreTranslucent();
    void quoteBarColorPicksAccentOrNeutral();
    void codeBlocksGetBackground();
    void quotesGetBackground();
    void admonitionsNotDoubleTinted();
    void quotedRulesAreSeen();
    void headingsGetVerticalRhythm();
    void tablesLeftUntouched();
    void preservesModifiedFlag();
    void roundTripUnaffected();
    void documentStyleIsNotAnEdit();
    void tableBordersForOtherPrograms();
    void printedCellsHaveOneBorder();

private:
    // Carga `md` como al abrir (protect + setMarkdown + renderPasses) y aplica la
    // tipografía, como hace EditorStack tras cargar.
    static void load(QTextDocument &doc, const QString &md)
    {
        doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
        mdrender::renderPasses(&doc);
        mdtypography::apply(&doc);
    }

    // Primer bloque cuyo texto empieza por `prefix`.
    static QTextBlock blockStarting(QTextDocument &doc, const QString &prefix)
    {
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next())
            if (b.text().startsWith(prefix))
                return b;
        return {};
    }
};

void TestTypography::headingMarginsDecreaseWithLevel()
{
    // Más aire sobre un H1 que sobre un H3 (ritmo).
    QVERIFY(mdtypography::headingTopMargin(1) > mdtypography::headingTopMargin(3));
    QVERIFY(mdtypography::headingTopMargin(3) >= mdtypography::headingTopMargin(6));
    QVERIFY(mdtypography::headingTopMargin(6) > 0);
}

void TestTypography::tintsAreTranslucent()
{
    // El tinte debe ser translúcido para componer sobre claro y oscuro sin re-derivar.
    QVERIFY(mdtypography::codeBackground().alpha() > 0);
    QVERIFY(mdtypography::codeBackground().alpha() < 255);
    QVERIFY(mdtypography::quoteBackground().alpha() < mdtypography::codeBackground().alpha());
}

void TestTypography::quoteBarColorPicksAccentOrNeutral()
{
    const QColor textColor(20, 20, 20);
    // Fondo de acento (admonición NOTE, azulado con alpha): barra de acento OPACA.
    const QColor accentBar =
        mdtypography::quoteBarColor(QColor(47, 109, 222, 28), textColor);
    QCOMPARE(accentBar.red(), 47);
    QCOMPARE(accentBar.green(), 109);
    QCOMPARE(accentBar.blue(), 222);
    QCOMPARE(accentBar.alpha(), 255);
    // Fondo gris neutro (cita normal) o inválido: barra derivada del texto, translúcida.
    for (const QColor bg : {mdtypography::quoteBackground(), QColor()}) {
        const QColor neutral = mdtypography::quoteBarColor(bg, textColor);
        QCOMPARE(neutral.red(), textColor.red());
        QCOMPARE(neutral.green(), textColor.green());
        QCOMPARE(neutral.blue(), textColor.blue());
        QVERIFY(neutral.alpha() < 255);
    }
}

void TestTypography::codeBlocksGetBackground()
{
    QTextDocument doc;
    load(doc, QStringLiteral("Texto\n\n```\ncodigo\n```\n"));
    bool foundCode = false;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeFence)) {
            foundCode = true;
            QVERIFY2(b.blockFormat().background().style() != Qt::NoBrush,
                     "el bloque de código debería tener fondo");
        }
    }
    QVERIFY(foundCode);
}

void TestTypography::quotesGetBackground()
{
    QTextDocument doc;
    load(doc, QStringLiteral("> una cita normal\n"));
    const QTextBlock q = blockStarting(doc, QStringLiteral("una cita"));
    QVERIFY(q.isValid());
    QVERIFY(q.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) > 0);
    QVERIFY2(q.blockFormat().background().style() != Qt::NoBrush,
             "la cita normal debería tener fondo tintado");
}

void TestTypography::admonitionsNotDoubleTinted()
{
    // Una admonición ya lleva su tinte de acento (mdadmonition); la tipografía NO debe
    // volver a tintarla (se sumarían). Comprobamos que su fondo sigue siendo el del
    // acento y no el gris de la cita normal.
    QTextDocument doc;
    load(doc, QStringLiteral("> [!NOTE]\n>\n> contenido\n"));
    const QTextBlock marker = blockStarting(doc, QStringLiteral("[!NOTE]"));
    QVERIFY(marker.isValid());
    const QColor bg = marker.blockFormat().background().color();
    // El acento de NOTE es azulado (mdadmonition), no un gris neutro.
    QVERIFY2(bg != mdtypography::quoteBackground(),
             "la admonición no debe llevar el tinte gris de cita normal");
    QVERIFY(bg.blue() > bg.red());  // tinte azulado del acento NOTE
}

// Qt pinta una raya con el fondo de su bloque: con el tinte de la cita no se veía.
void TestTypography::quotedRulesAreSeen()
{
    for (const char *md : {"> uno\n>\n> ---\n>\n> dos\n", "> [!NOTE]\n> uno\n>\n> ---\n>\n> dos\n",
                           "> uno\n>\n> > ---\n>\n> dos\n", "> - uno\n>\n>   ---\n>\n> dos\n"}) {
        QTextDocument doc;
        load(doc, QString::fromUtf8(md));
        mdtypography::apply(&doc);
        QTextBlock rule = doc.begin();
        while (rule.isValid()
               && !rule.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
            rule = rule.next();
        QVERIFY2(rule.isValid(), md);
        QVERIFY2(!rule.blockFormat().hasProperty(QTextFormat::BackgroundBrush), md);
        // Pero se sabe cuál era, para la barra.
        const QBrush tint = blockStarting(doc, QStringLiteral("dos")).blockFormat().background();
        QVERIFY(tint.style() != Qt::NoBrush);
        QCOMPARE(mdtypography::tint(rule.blockFormat()), tint);

        doc.setTextWidth(300);
        QImage image(300, int(doc.size().height()), QImage::Format_RGB32);
        image.fill(Qt::white);
        QPainter painter(&image);
        QAbstractTextDocumentLayout::PaintContext ctx;
        ctx.palette.setColor(QPalette::WindowText, Qt::black);
        doc.documentLayout()->draw(&painter, ctx);
        painter.end();
        const QRectF box = doc.documentLayout()->blockBoundingRect(rule);
        int darkest = 255;
        for (int y = int(box.top()); y <= int(box.bottom()); ++y)
            darkest = qMin(darkest, qGray(image.pixel(int(box.center().x()), y)));
        QVERIFY2(darkest < 64, md);

        // El párrafo que sale de ella (Intro) lleva el de los demás, salvo fuera de la cita.
        QTextBlockFormat plain = rule.blockFormat();
        plain.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        QTextCursor(rule).setBlockFormat(plain);
        mdtypography::styleFormats(&doc, 100, Qt::gray);
        QCOMPARE(rule.blockFormat().background(), tint);
    }

    // Una raya a la que se le quita la cita ya no tiene tinte que devolver.
    QTextDocument doc;
    load(doc, QStringLiteral("> [!WARNING]\n> x\n>\n> ---\n"));
    const QTextBlock rule = doc.lastBlock();
    QVERIFY(rule.blockFormat().hasProperty(mdtypography::RuleTintProperty));
    QTextBlockFormat loose = rule.blockFormat();
    loose.clearProperty(QTextFormat::BlockQuoteLevel);
    QTextCursor(rule).setBlockFormat(loose);
    mdtypography::styleFormats(&doc, 100, Qt::gray);
    QVERIFY(!rule.blockFormat().hasProperty(mdtypography::RuleTintProperty));
}

void TestTypography::headingsGetVerticalRhythm()
{
    QTextDocument doc;
    load(doc, QStringLiteral("# Titulo\n\nParrafo\n"));
    const QTextBlock h = blockStarting(doc, QStringLiteral("Titulo"));
    QVERIFY(h.isValid());
    QCOMPARE(h.blockFormat().headingLevel(), 1);
    QVERIFY(h.blockFormat().topMargin() > 0);
    QVERIFY(h.blockFormat().bottomMargin() > 0);
}

void TestTypography::tablesLeftUntouched()
{
    // Los bloques dentro de una tabla no reciben márgenes de párrafo (hincharían la
    // celda): su margen inferior debe quedar en 0.
    QTextDocument doc;
    load(doc, QStringLiteral("| a | b |\n|---|---|\n| c | d |\n"));
    bool sawCell = false;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        QTextCursor c(b);
        if (c.currentTable()) {
            sawCell = true;
            QCOMPARE(b.blockFormat().bottomMargin(), qreal(0));
        }
    }
    QVERIFY(sawCell);
}

void TestTypography::preservesModifiedFlag()
{
    QTextDocument doc;
    doc.setMarkdown(mdrender::protect(QStringLiteral("# Hola\n\nAdios\n")),
                    mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&doc);
    doc.setModified(false);
    mdtypography::apply(&doc);
    QVERIFY2(!doc.isModified(), "la tipografía es presentación pura: no debe ensuciar");
}

void TestTypography::roundTripUnaffected()
{
    // Los márgenes y fondos no los serializa toMarkdown(): el Markdown debe salir igual
    // con y sin la pasada de tipografía.
    const QString md = QStringLiteral("# Titulo\n\nParrafo con texto\n\n> cita\n\n```\ncodigo\n```");
    QTextDocument a;
    a.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&a);
    const QString sinTipografia = mdtable::documentMarkdown(&a).trimmed();

    QTextDocument b;
    load(b, md);
    const QString conTipografia = mdtable::documentMarkdown(&b).trimmed();

    QCOMPARE(conTipografia, sinTipografia);
}

void TestTypography::documentStyleIsNotAnEdit()
{
    QTextDocument doc;
    load(doc, QStringLiteral("a\n\n|x|y|\n|---|---|\n|1|2|\n"));
    doc.clearUndoRedoStacks();
    QTextCursor c(&doc);
    c.insertText(QStringLiteral("z"));
    doc.undo();
    QVERIFY(mdtypography::styleFormats(&doc, 150, Qt::red));
    QVERIFY(!mdtypography::styleFormats(&doc, 150, Qt::red));  // ya está
    QVERIFY(doc.isRedoAvailable());
    QVERIFY(!doc.isUndoAvailable());
    const auto *table = qobject_cast<QTextTable *>(doc.rootFrame()->childFrames().constFirst());
    QCOMPARE(table->format().borderBrush().color(), QColor(Qt::red));
    QCOMPARE(doc.begin().blockFormat().lineHeight(), 150.0);
    doc.redo();
    QCOMPARE(doc.begin().text(), QStringLiteral("za"));
    QCOMPARE(doc.begin().blockFormat().lineHeight(), 150.0);
}

void TestTypography::tableBordersForOtherPrograms()
{
    QTextDocument doc;
    load(doc, QStringLiteral("cellspacing=\"-1\"\n\n|x|y|\n|---|---|\n|1|2|\n"));
    mdtypography::frameTables(&doc, Qt::red);
    QString html = doc.toHtml();
    mdtypography::fixTableBorders(html);
    QVERIFY(!html.contains(QLatin1String("cellspacing=\"-1\"")));
    QVERIFY(html.contains(QLatin1String("border-collapse:collapse;\" cellspacing=\"0\"")));
    QVERIFY(html.contains(QLatin1String("cellspacing=&quot;-1&quot;")));
}

void TestTypography::printedCellsHaveOneBorder()
{
    QTextDocument doc;
    load(doc, QStringLiteral("|x|y|\n|---|---|\n|1|2|\n"));
    mdtypography::frameTables(&doc, Qt::red);
    mdtypography::frameCells(&doc);
    // Como en una impresora: cuatro veces la resolución de la pantalla.
    QImage page(1600, 800, QImage::Format_RGB32);
    page.setDotsPerMeterX(4 * QImage(1, 1, QImage::Format_RGB32).dotsPerMeterX());
    page.setDotsPerMeterY(page.dotsPerMeterX());
    page.fill(Qt::white);
    doc.documentLayout()->setPaintDevice(&page);
    QPainter painter(&page);
    doc.drawContents(&painter);
    painter.end();
    const QTextTable *table = qobject_cast<QTextTable *>(doc.rootFrame()->childFrames().constFirst());
    const QRectF frame = doc.documentLayout()->frameBoundingRect(const_cast<QTextTable *>(table));
    int lines = 0;
    bool inside = false;
    for (int x = 0; x < page.width(); ++x) {
        const bool red = page.pixelColor(x, int(frame.top()) + 10).red() > 200
                         && page.pixelColor(x, int(frame.top()) + 10).green() < 100;
        lines += red && !inside;
        inside = red;
    }
    QCOMPARE(lines, 3);
}

QTEST_MAIN(TestTypography)
#include "tst_typography.moc"
