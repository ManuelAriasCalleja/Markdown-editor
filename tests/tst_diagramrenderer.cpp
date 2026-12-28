#include <QtTest>

#include <QFile>
#include <QImage>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "diagram.h"
#include "diagramrenderer.h"

// Pruebas del motor de render. Dependen de las herramientas externas
// (plantuml/mmdc); si no están, se saltan (QSKIP). El render es asíncrono, así
// que se espera la señal con QSignalSpy.
class TestDiagramRenderer : public QObject
{
    Q_OBJECT

private slots:
    void unavailableToolEmitsFailed();
    void rendersPlantUmlToImage();
    void cachesSecondRender();
    void hungToolIsStopped();
};

void TestDiagramRenderer::unavailableToolEmitsFailed()
{
    // None nunca renderiza; lo usamos para no depender de herramientas. Para un
    // motor real ausente, isAvailable() es false y render() emite failed.
    if (DiagramRenderer::isAvailable(mddiagram::Kind::Mermaid))
        QSKIP("mmdc presente; no se puede probar el caso 'ausente'");
    DiagramRenderer r;
    QSignalSpy failed(&r, &DiagramRenderer::failed);
    r.render(mddiagram::Kind::Mermaid, QStringLiteral("graph TD; A-->B;"));
    QCOMPARE(failed.count(), 1);
}

void TestDiagramRenderer::rendersPlantUmlToImage()
{
    if (!DiagramRenderer::isAvailable(mddiagram::Kind::PlantUml))
        QSKIP("plantuml no instalado");
    DiagramRenderer r;
    QSignalSpy rendered(&r, &DiagramRenderer::rendered);
    QSignalSpy failed(&r, &DiagramRenderer::failed);
    r.render(mddiagram::Kind::PlantUml, QStringLiteral("Alice -> Bob: Hola"));
    QVERIFY(rendered.wait(15000));  // Java tarda en arrancar
    QCOMPARE(failed.count(), 0);
    QCOMPARE(rendered.count(), 1);
    const QImage img = rendered.takeFirst().at(2).value<QImage>();
    QVERIFY(!img.isNull());
    QVERIFY(img.width() > 0 && img.height() > 0);
}

void TestDiagramRenderer::cachesSecondRender()
{
    if (!DiagramRenderer::isAvailable(mddiagram::Kind::PlantUml))
        QSKIP("plantuml no instalado");
    DiagramRenderer r;
    const QString src = QStringLiteral("Bob -> Alice: Adiós");
    QSignalSpy rendered(&r, &DiagramRenderer::rendered);
    r.render(mddiagram::Kind::PlantUml, src);
    QVERIFY(rendered.wait(15000));
    // Segunda vez: debe salir de la caché de forma síncrona (sin proceso).
    rendered.clear();
    r.render(mddiagram::Kind::PlantUml, src);
    QCOMPARE(rendered.count(), 1);  // emitido ya, sin esperar
}

void TestDiagramRenderer::hungToolIsStopped()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    QTemporaryDir dir;
    QFile tool(dir.filePath(QStringLiteral("plantuml")));
    QVERIFY(tool.open(QIODevice::WriteOnly));
    tool.write("#!/bin/sh\nexec sleep 30\n");
    tool.close();
    QVERIFY(tool.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    const QByteArray path = qgetenv("PATH");
    qputenv("PATH", dir.path().toLocal8Bit() + ':' + path);

    DiagramRenderer r;
    r.setTimeout(300);
    QSignalSpy failed(&r, &DiagramRenderer::failed);
    r.render(mddiagram::Kind::PlantUml, QStringLiteral("A -> B"));
    QVERIFY(failed.wait(5000));
    QTRY_VERIFY_WITH_TIMEOUT(r.findChildren<QProcess *>().isEmpty(), 5000);
    QCOMPARE(failed.count(), 1);  // al matarlo no se avisa otra vez
    // Y se puede volver a intentar.
    r.render(mddiagram::Kind::PlantUml, QStringLiteral("A -> B"));
    QVERIFY(failed.wait(5000));
    qputenv("PATH", path);
}

QTEST_MAIN(TestDiagramRenderer)
#include "tst_diagramrenderer.moc"
