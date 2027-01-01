#include <QtTest>

#include <functional>

#include <QAbstractTextDocumentLayout>
#include <QByteArray>
#include <QFile>
#include <QPainter>
#include <QPrintPreviewWidget>
#include <QPrinter>
#include <QTextBlock>
#include <QTextLayout>
#include <QTextList>
#include <QTemporaryDir>
#include <QTextDocument>

#include "exporters.h"
#include "markdownrender.h"
#include "printdecor.h"
#include "typography.h"

// Pruebas de la decoración de impresión: el texto puro del número de página y un
// smoke test de la paginación a mano (paintPaginated) sobre un PDF real.
class TestPrintDecor : public QObject
{
    Q_OBJECT
private slots:
    void pageNumberTextIsNeutral();
    void paintPaginatedProducesMultiPagePdf();
    void paintPaginatedWithoutFooterAlsoWorks();
    void onlyTheRequestedPages();
    void blocksFitThePaper();
    void paperIsTheSameWithAndWithoutNumbers();
    void everyLineIsInOnePage();
    void lineAtTheVeryEndIsNotInThePage();
    void noLineIsCutBetweenPages();
    void hugeDocumentKeepsItsEnd();

private:
    // Nº de páginas de un PDF, contando los objetos «/Type /Page» (no /Pages).
    static int pdfPageCount(const QString &path);
    // Cuántos trozos de texto pinta un PDF, se vean o no.
    static int pdfTextCount(const QString &path);
    // Documento largo (muchos párrafos) que ocupa varias páginas.
    static QString longMarkdown();
    // Código, párrafos de distinto largo, listas y tablas alternados.
    static QString mixedMarkdown();
};

QString TestPrintDecor::mixedMarkdown()
{
    const QString words = QStringLiteral("palabra ").repeated(70);
    QString mixed;
    for (int i = 0; i < 40; ++i)
        mixed += QStringLiteral("```\nuno\ndos\ntres\n```\n\n%1\n\n1. a\n2. b\n\n| a |\n|---|\n| b |\n\n")
                     .arg(words.left(50 + i * 53 % 500).trimmed());
    return mixed;
}

QString TestPrintDecor::longMarkdown()
{
    QString md;
    for (int i = 0; i < 400; ++i)
        md += QStringLiteral("Párrafo número %1 con texto suficiente para llenar la línea.\n\n").arg(i);
    return md;
}

int TestPrintDecor::pdfPageCount(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return -1;
    const QByteArray data = f.readAll();
    // Cuenta los objetos de página: "/Type /Page" seguido de un no-'s' (para no
    // contar "/Type /Pages"). El árbol de páginas de Qt no comprime esta parte.
    int count = 0;
    int idx = 0;
    const QByteArray needle = "/Type /Page";
    while ((idx = data.indexOf(needle, idx)) != -1) {
        const int after = idx + needle.size();
        if (after >= data.size() || data.at(after) != 's')
            ++count;
        idx = after;
    }
    return count;
}

void TestPrintDecor::pageNumberTextIsNeutral()
{
    QCOMPARE(mdprintdecor::pageNumberText(1, 3), QStringLiteral("1 / 3"));
    QCOMPARE(mdprintdecor::pageNumberText(12, 12), QStringLiteral("12 / 12"));
}

void TestPrintDecor::paintPaginatedProducesMultiPagePdf()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("out.pdf"));

    QTextDocument doc;
    doc.setMarkdown(longMarkdown());

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    mdexport::paintPaginated(&printer, &doc, /*footerPageNumbers=*/true);

    QVERIFY(QFile::exists(path));
    QVERIFY(QFileInfo(path).size() > 0);
    // Un documento tan largo ocupa claramente más de una página.
    QVERIFY2(pdfPageCount(path) > 1,
             qPrintable(QStringLiteral("páginas=%1").arg(pdfPageCount(path))));
}

void TestPrintDecor::paintPaginatedWithoutFooterAlsoWorks()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("nofooter.pdf"));

    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("Un documento corto.\n"));

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    mdexport::paintPaginated(&printer, &doc, /*footerPageNumbers=*/false);

    QVERIFY(QFile::exists(path));
    QCOMPARE(pdfPageCount(path), 1);
}

void TestPrintDecor::onlyTheRequestedPages()
{
    QTemporaryDir dir;
    const auto pagesFor = [&dir](const QPageRanges &ranges) {
        const QString path = dir.filePath(QStringLiteral("r.pdf"));
        QFile::remove(path);
        QTextDocument doc;
        doc.setMarkdown(longMarkdown());
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(path);
        printer.setPageRanges(ranges);
        mdexport::paintPaginated(&printer, &doc, true);
        return QFile::exists(path) ? pdfPageCount(path) : 0;
    };
    QVERIFY(pagesFor({}) > 5);
    QCOMPARE(pagesFor(QPageRanges::fromString(QStringLiteral("2-3"))), 2);
    QCOMPARE(pagesFor(QPageRanges::fromString(QStringLiteral("1,3-4"))), 3);
    QCOMPARE(pagesFor(QPageRanges::fromString(QStringLiteral("900"))), 0);
}

void TestPrintDecor::blocksFitThePaper()
{
    QTemporaryDir dir;
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(dir.filePath(QStringLiteral("f.pdf")));
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("```\n%1FIN\n```\n\n> cita\n")
                        .arg(QStringLiteral("palabra ").repeated(40)));
    mdexport::paintPaginated(&printer, &doc, false);
    // El código no se puede desplazar en el papel: se parte.
    QVERIFY(doc.firstBlock().layout()->lineCount() > 2);
    QVERIFY(doc.idealWidth() <= doc.pageSize().width() + 1);
    // La sangría de la cita, 40 px de pantalla, y no 40 puntos de la impresora.
    QVERIFY(doc.lastBlock().blockFormat().leftMargin() > printer.logicalDpiX() / 4.0);
}

// Como sale en la vista previa, con la tinta de un tema oscuro.
void TestPrintDecor::paperIsTheSameWithAndWithoutNumbers()
{
    const auto paper = [](bool numbers) {
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setPageSize(QPageSize(QPageSize::A4));
        QPrintPreviewWidget preview(&printer);
        QPalette dark;
        dark.setColor(QPalette::Text, Qt::yellow);
        dark.setColor(QPalette::WindowText, Qt::yellow);
        preview.setPalette(dark);
        connect(&preview, &QPrintPreviewWidget::paintRequested, &preview, [numbers](QPrinter *p) {
            QImage wide(3000, 300, QImage::Format_RGB32);
            wide.fill(Qt::blue);
            QPainter(&wide).fillRect(2700, 0, 300, 300, Qt::red);
            QTextDocument doc;
            doc.setMarkdown(QStringLiteral("# texto\n\n![x](w.png)\n"));
            doc.addResource(QTextDocument::ImageResource, QUrl(QStringLiteral("w.png")), wide);
            mdexport::paintPaginated(p, &doc, numbers);
        });
        preview.resize(700, 990);
        preview.show();
        if (!QTest::qWaitForWindowExposed(&preview))
            return QImage();
        QCoreApplication::processEvents();
        return preview.grab().toImage().convertToFormat(QImage::Format_RGB32);
    };
    // El rectángulo que ocupa lo que cumpla la condición.
    const auto boundsOf = [](const QImage &image, const std::function<bool(QColor)> &wanted) {
        QRect bounds;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (wanted(image.pixelColor(x, y)))
                    bounds |= QRect(x, y, 1, 1);
        return bounds;
    };
    const auto isWhite = [](const QColor &c) { return c == Qt::white; };
    const auto isBlue = [](const QColor &c) { return c.blue() > 200 && c.red() < 60; };
    const auto isRed = [](const QColor &c) { return c.red() > 200 && c.blue() < 60 && c.green() < 60; };
    // El amarillo no llega; por el color no se sabe, que en los bordes del negro puede haberlo.
    const auto isInk = [](const QColor &c) { return c.lightness() < 110; };

    const QImage with = paper(true);
    const QImage without = paper(false);
    QVERIFY(!with.isNull() && !without.isNull());
    for (const QImage &image : {with, without}) {
        const QRect page = boundsOf(image, isWhite);
        QVERIFY(page.width() > 300);
        const qreal margin = page.width() * 20.0 / 210.0;
        QVERIFY2(qAbs(boundsOf(image, isBlue).left() - page.left() - margin) < 4, "margen izquierdo");
        QVERIFY2(qAbs(page.right() - boundsOf(image, isRed).right() - margin) < 4, "imagen cortada");
        // Hasta la imagen, que es diez veces más ancha que alta y tiene nueve décimas azules.
        const QRect blue = boundsOf(image, isBlue);
        const QRect text(QPoint(page.left() + 4, page.top() + 4),
                         QPoint(page.right() - 4, blue.bottom() - blue.width() / 9 - 4));
        QVERIFY2(!boundsOf(image.copy(text), isInk).isEmpty(), "tinta del tema");
    }
    // Solo cambia el pie.
    const QRect page = boundsOf(with, isWhite);
    const QRect foot(page.left() + 4, page.bottom() - page.height() / 10, page.width() - 8,
                     page.height() / 10 - 6);
    const QRect above(page.left() + 4, page.top() + 4, page.width() - 8, page.height() * 8 / 10);
    QCOMPARE(with.copy(above), without.copy(above));
    // El número es tan pequeño que puede quedarse en un gris.
    const auto isMark = [](const QColor &c) { return c.lightness() < 220; };
    QVERIFY2(!boundsOf(with.copy(foot), isMark).isEmpty(), "sin número");
    QVERIFY2(boundsOf(without.copy(foot), isMark).isEmpty(), "con número");
}

// Cada línea es un trozo de texto (BT … ET) de alguna hoja; Qt parte los de más de 4096 letras.
int TestPrintDecor::pdfTextCount(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return -1;
    const QByteArray pdf = file.readAll();
    int count = 0;
    for (qsizetype i = pdf.indexOf("stream\n"); i >= 0; i = pdf.indexOf("stream\n", i + 7)) {
        // Solo los comprimidos: los otros son metadatos.
        if (!pdf.mid(i + 7).startsWith("\x78"))
            continue;
        const qsizetype end = pdf.indexOf("endstream", i);
        count += int(qUncompress(QByteArray(3, '\0') + '\1' + pdf.mid(i + 7, end - i - 7)).count("BT\n"));
    }
    return count;
}

// Al seguir un párrafo en otra hoja, Qt vuelve a pintar ahí, tapada, la última línea de la anterior: en el
// PDF estaba dos veces para quien lo copia o lo busca. Y el que empezaba casi al final de una salía con
// la primera línea cortada entre las dos: pasa o no según el tamaño de la letra.
void TestPrintDecor::everyLineIsInOnePage()
{
    const QString words = QStringLiteral("palabra ").repeated(450).trimmed();
    QStringList documents;
    for (const char *piece : {"%1\n\n", "- %1\n", "1. %1\n", "> %1\n\n", "| a |\n|---|\n| %1 |\n\n"})
        documents << QString::fromLatin1(piece).arg(words).repeated(6);
    const QString mixed = mixedMarkdown();
    QList<std::pair<QString, qreal>> cases;
    for (const QString &md : std::as_const(documents))
        cases.append({md, 11});
    for (int size = 80; size < 110; ++size)
        cases.append({mixed, size / 10.0});

    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("t.pdf"));
    for (const auto &[md, size] : std::as_const(cases)) {
        QTextDocument doc;
        QFont font = doc.defaultFont();
        font.setPointSizeF(size);
        doc.setDefaultFont(font);
        doc.setMarkdown(md);
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(path);
        mdexport::paintPaginated(&printer, &doc, false);
        int lines = 0;
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
            QVERIFY(b.isVisible());
            if (!b.text().isEmpty())
                lines += b.layout()->lineCount();
            if (b.textList() && b.textList()->format().style() == QTextListFormat::ListDecimal)
                ++lines;  // el número
        }
        QVERIFY(pdfPageCount(path) > 1);
        QVERIFY2(pdfTextCount(path) == lines,
                 qPrintable(QStringLiteral("%1 pt, %2 de %3: %4")
                                .arg(size).arg(pdfTextCount(path)).arg(lines).arg(md.left(20))));
    }
}

// La que empieza a un punto del final es de la hoja siguiente (ver pageAt): en esta no se vería, pero estaba.
void TestPrintDecor::lineAtTheVeryEndIsNotInThePage()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("t.pdf"));
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("uno\ndos"));
    doc.documentLayout()->setPaintDevice(&printer);
    const qreal top = doc.documentLayout()->blockBoundingRect(doc.lastBlock()).top();
    {
        QPainter painter(&printer);
        mdexport::paintDocumentPage(&painter, &doc, QRectF(0, 0, 5000, top + 1));
    }
    QCOMPARE(pdfTextCount(path), 1);
}

// Ninguna línea puede quedar a caballo entre dos hojas, tampoco las de las celdas. Una hoja que
// empieza antes de lo que le toca no puede partir la última fila de una tabla de la anterior.
void TestPrintDecor::noLineIsCutBetweenPages()
{
    QTemporaryDir dir;
    const auto cutLines = [&dir](QTextDocument &doc, qreal size) {
        QFont font(QStringLiteral("Liberation Serif"));
        font.setPointSizeF(size);
        doc.setDefaultFont(font);
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setOutputFileName(dir.filePath(QStringLiteral("c.pdf")));
        mdexport::paintPaginated(&printer, &doc, true);
        const QList<qreal> tops =
            mdexport::pageTops(&doc, doc.pageSize().height(), doc.pageCount());
        QStringList cut;
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
            const qreal y = doc.documentLayout()->blockBoundingRect(b).top();
            for (int i = 0; !b.text().isEmpty() && i < b.layout()->lineCount(); ++i) {
                const QTextLine line = b.layout()->lineAt(i);
                for (const qreal top : tops)
                    if (y + line.y() < top - 2 && y + line.y() + line.height() > top + 2)
                        cut << b.text().mid(line.textStart(), 20);
            }
        }
        return cut;
    };

    const QString table = QStringLiteral("> texto\n>\n> | A | B |\n> |---|---|\n> | uno | dos |\n"
                                         "> | pagar_y | grupo |\n>\n> detras\n\nfin\n");
    // Con estos tamaños de letra, la tabla acaba justo al final de una hoja.
    for (const auto &[count, size] : {std::pair(18, 11.8), std::pair(21, 8.7), std::pair(33, 13.8)}) {
        QString md;
        for (int i = 0; i < count; ++i)
            md += i % 4 == 3 ? QStringLiteral("# titulo\n\n") : QStringLiteral("parrafo\n\n");
        md += QStringLiteral("## t\n\n- a\n- b\n\n").repeated(1 + count / 20) + table;
        QTextDocument doc;
        doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
        mdrender::renderPasses(&doc);
        mdtypography::frameTables(&doc, Qt::gray);
        mdtypography::apply(&doc);
        mdtypography::styleFormats(&doc, 150, Qt::gray);
        mdtypography::frameCells(&doc);
        const QStringList cut = cutLines(doc, size);
        QVERIFY2(cut.isEmpty(), qPrintable(cut.join(QLatin1Char('|'))));
    }

    // Con estos, algún párrafo empieza a menos de 1/128 del final de una.
    for (const qreal size : {9.0, 11.3}) {
        QTextDocument doc;
        doc.setMarkdown(mixedMarkdown());
        const QStringList cut = cutLines(doc, size);
        QVERIFY2(cut.isEmpty(), qPrintable(cut.join(QLatin1Char('|'))));
    }

    // Qt baja lo de una celda centrada después de repartirlo entre las hojas.
    for (const char *align : {"middle", "bottom", "top"}) {
        QString html = QStringLiteral("<table border=1>");
        for (int row = 0; row < 30; ++row) {
            html += QStringLiteral("<tr>");
            for (const int words : {3, 30 + row * 7 % 20, 70})
                html += QStringLiteral("<td valign=\"%1\">%2</td>")
                            .arg(QLatin1String(align), QStringLiteral("palabra ").repeated(words));
            html += QStringLiteral("</tr>");
        }
        QTextDocument doc;
        doc.setHtml(html + QStringLiteral("</table>"));
        const QStringList cut = cutLines(doc, 11);
        QVERIFY2(cut.isEmpty(), qPrintable(QLatin1String(align) + cut.join(QLatin1Char('|'))));
    }
}

// A 1200 ppp, Qt deja de maquetar hacia la hoja 690 y lo demás no salía en el PDF.
void TestPrintDecor::hugeDocumentKeepsItsEnd()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("enorme.pdf"));
    QTextDocument doc;
    QFont font = doc.defaultFont();
    font.setPointSize(60);  // para pasar del tope con menos párrafos
    doc.setDefaultFont(font);
    QStringList lines;
    for (int i = 0; i < 9000; ++i)
        lines << QString::number(i);
    doc.setPlainText(lines.join(QLatin1Char('\n')));
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    printer.setPageRanges(QPageRanges::fromString(QStringLiteral("1-2")));  // basta con la maqueta
    mdexport::paintPaginated(&printer, &doc, true);
    QVERIFY2(doc.pageCount() > 720, qPrintable(QString::number(doc.pageCount())));
    QVERIFY(doc.lastBlock().layout()->lineCount() > 0);
}

QTEST_MAIN(TestPrintDecor)
#include "tst_printdecor.moc"
