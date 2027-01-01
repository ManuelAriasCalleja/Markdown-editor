#include <QtTest>

#include <QAbstractTextDocumentLayout>
#include <QImage>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextImageFormat>
#include <QTextLayout>
#include <QTextTable>
#include <QUrl>
#include <QVariant>

#include "imageobject.h"

// Pruebas del handler de imágenes (ImageObject), que dimensiona las imágenes del
// documento = nativo · zoom en el trazado (sin editarlas, de ahí que escalar con el
// zoom no toque el historial de deshacer). Se comprueba la lógica de medición
// (intrinsicSize): escala, acotado al ancho de la vista, y el marcador cuando el
// recurso no existe. El registro que sustituye al handler interno de Qt y el dibujo
// se validan a nivel de aplicación (no aquí, que sería medir el pintor de Qt).
class TestImageObject : public QObject
{
    Q_OBJECT

private slots:
    void nativeSizeAtScaleOne();
    void scalesWithZoomFactor();
    void clampsToDocumentWidth();
    void clampsToItsPlace();
    void leavesRoomForTheRealText_data();
    void leavesRoomForTheRealText();
    void tableIsMeasuredOncePerLayout();
    void missingResourceGetsPlaceholder();

private:
    // Documento con un recurso de imagen `name` de `w`×`h` px y un ancho de vista
    // holgado (sin acotar) salvo que el test lo cambie.
    static QTextImageFormat imageFmt(const QString &name);
    static void addImage(QTextDocument &doc, const QString &name, int w, int h);
};

QTextImageFormat TestImageObject::imageFmt(const QString &name)
{
    QTextImageFormat f;
    f.setName(name);
    return f;
}

void TestImageObject::addImage(QTextDocument &doc, const QString &name, int w, int h)
{
    QImage im(w, h, QImage::Format_ARGB32);
    im.fill(Qt::blue);
    doc.addResource(QTextDocument::ImageResource, QUrl(name), QVariant(im));
}

void TestImageObject::nativeSizeAtScaleOne()
{
    QTextDocument doc;
    doc.setTextWidth(2000);  // ancho holgado: sin acotar
    addImage(doc, QStringLiteral("mem://a"), 100, 80);

    ImageObject obj;  // escala por defecto = 1.0
    QCOMPARE(obj.intrinsicSize(&doc, 0, imageFmt(QStringLiteral("mem://a"))),
             QSizeF(100, 80));
}

void TestImageObject::scalesWithZoomFactor()
{
    QTextDocument doc;
    doc.setTextWidth(2000);
    addImage(doc, QStringLiteral("mem://a"), 100, 80);

    ImageObject obj;
    obj.setScale(2.0);
    QCOMPARE(obj.intrinsicSize(&doc, 0, imageFmt(QStringLiteral("mem://a"))),
             QSizeF(200, 160));

    obj.setScale(0.5);
    QCOMPARE(obj.intrinsicSize(&doc, 0, imageFmt(QStringLiteral("mem://a"))),
             QSizeF(50, 40));
}

void TestImageObject::clampsToDocumentWidth()
{
    QTextDocument doc;
    addImage(doc, QStringLiteral("mem://a"), 100, 80);
    doc.setTextWidth(150);  // estrecho: a escala 2.0 (w=200) hay que acotar

    ImageObject obj;
    obj.setScale(2.0);
    const QSizeF s = obj.intrinsicSize(&doc, 0, imageFmt(QStringLiteral("mem://a")));
    // Nunca más ancha que la vista (con un pequeño margen); se preserva la proporción.
    QVERIFY(s.width() <= 150);
    QVERIFY(s.width() > 100);  // sigue siendo mayor que el nativo (crecía a 200)
    QCOMPARE(s.width() / s.height(), 100.0 / 80.0);
}

void TestImageObject::clampsToItsPlace()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("- ![x](a.png)\n\n| ![x](a.png) | texto |\n|---|---|\n| c | d |\n"));
    addImage(doc, QStringLiteral("a.png"), 1600, 200);  // después: setMarkdown se lleva los recursos
    doc.setTextWidth(600);
    ImageObject obj;
    const auto widthIn = [&](const QTextBlock &block) {
        return obj.intrinsicSize(&doc, block.position(),
                                 block.begin().fragment().charFormat()).width();
    };
    QVERIFY(widthIn(doc.firstBlock()) <= 600 - doc.indentWidth());
    QTextBlock cell = doc.firstBlock().next();
    while (!cell.begin().fragment().charFormat().isImageFormat())
        cell = cell.next();
    QVERIFY(widthIn(cell) < 580);  // le deja sitio a la columna de al lado
    QVERIFY(widthIn(cell) > 300);
}

void TestImageObject::leavesRoomForTheRealText_data()
{
    QTest::addColumn<QString>("text");
    QTest::newRow("latino") << "Pulsar el botón Guardar";
    QTest::newRow("chino") << "点击保存按钮即可保存文件";
    QTest::newRow("mayusculas") << "RESPONSABILIDAD MMMMMMMMMMMM";
    QTest::newRow("negrita y codigo") << "**RESPONSABILIDAD MMMM** `mmmmm iii`";
}

// La imagen no se mete en la columna de al lado, medida sobre la maqueta de Qt.
void TestImageObject::leavesRoomForTheRealText()
{
    QFETCH(QString, text);
    QTextDocument doc;
    ImageObject obj;
    ImageObject::registerOn(&doc, &obj);
    doc.setMarkdown(QStringLiteral("| C | T |\n|---|---|\n| ![x](a.png) | %1 |\n").arg(text));
    addImage(doc, QStringLiteral("a.png"), 1600, 200);
    doc.setTextWidth(700);
    doc.markContentsDirty(0, doc.characterCount());
    const auto *table = qobject_cast<QTextTable *>(doc.rootFrame()->childFrames().value(0));
    QVERIFY(table);
    const auto blockAt = [table](int column) {
        return table->cellAt(1, column).firstCursorPosition().block();
    };
    const auto leftOf = [&](int column) {
        return doc.documentLayout()->blockBoundingRect(blockAt(column)).left();
    };
    const qreal width = blockAt(0).layout()->lineAt(0).naturalTextWidth();
    QVERIFY(width > 100);
    QVERIFY2(leftOf(0) + width <= leftOf(1),
             qPrintable(QStringLiteral("%1 > %2").arg(leftOf(0) + width).arg(leftOf(1))));
}

// Medir la tabla entera por cada imagen hacía cuadrático abrir una larga.
void TestImageObject::tableIsMeasuredOncePerLayout()
{
    struct CountingDocument : QTextDocument {
        int loads = 0;
        QVariant loadResource(int type, const QUrl &) override
        {
            // Qt solo guarda lo que carga él: así se cuentan todas las veces.
            if (type != QTextDocument::ImageResource)
                return {};
            ++loads;
            QImage image(300, 20, QImage::Format_RGB32);
            image.fill(Qt::red);
            return image;
        }
    } doc;
    const int rows = 60;
    doc.setMarkdown(QStringLiteral("| a | b |\n|---|---|\n")
                    + QStringLiteral("| ![x](a.png) | ![y](b.png) |\n").repeated(rows));
    doc.setTextWidth(400);  // ninguna cabe en su columna
    ImageObject obj;
    ImageObject::registerOn(&doc, &obj);
    doc.loads = 0;
    doc.markContentsDirty(0, doc.characterCount());
    QVERIFY(doc.documentLayout()->documentSize().height() > 0);
    QVERIFY2(doc.loads < rows * 40, qPrintable(QString::number(doc.loads)));
}

void TestImageObject::missingResourceGetsPlaceholder()
{
    QTextDocument doc;
    doc.setTextWidth(2000);
    // No se añade el recurso: el nombre no resuelve.
    ImageObject obj;
    const QSizeF s = obj.intrinsicSize(&doc, 0, imageFmt(QStringLiteral("mem://ausente")));
    // Marcador visible (no colapsa a 0×0), para que se note que falta la imagen.
    QVERIFY(!s.isEmpty());
}

QTEST_MAIN(TestImageObject)
#include "tst_imageobject.moc"
