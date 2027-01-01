#include <QtTest>

#include <QFile>
#include <QImage>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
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
    void fewAtATime();
    void toolIsAskedToEnd();
    void doesNotOpenOtherFiles();
    void macrosAreExpandedFirst();
    void imageOfADigraph();

private:
    // Una herramienta de mentira en `dir`, delante en el PATH mientras viva `Path`.
    struct Path {
        QByteArray before = qgetenv("PATH");
        ~Path() { qputenv("PATH", before); }
    };
    static bool fakeTool(const QTemporaryDir &dir, const char *name, const QByteArray &script)
    {
        QFile tool(dir.filePath(QLatin1String(name)));
        return tool.open(QIODevice::WriteOnly)
            && tool.write("#!/bin/sh\ncd '" + dir.path().toUtf8() + "'\n" + script) > 0
            && tool.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)
            && qputenv("PATH", dir.path().toLocal8Bit() + ':' + qgetenv("PATH"));
    }
    static int linesIn(const QTemporaryDir &dir, const char *name)
    {
        QFile file(dir.filePath(QLatin1String(name)));
        return file.open(QIODevice::ReadOnly) ? int(file.readAll().count('\n')) : 0;
    }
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

// Abrir un documento con 40 diagramas lanzaba 40 navegadores.
void TestDiagramRenderer::fewAtATime()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    const Path path;
    QTemporaryDir dir;
    QVERIFY(QImage(4, 4, QImage::Format_RGB32).save(dir.filePath("out.png"), "PNG"));
    QVERIFY(fakeTool(dir, "plantuml",
                     "cat >/dev/null\necho x >>started\nsleep 0.4\necho x >>ended\ncat out.png\n"));
    DiagramRenderer r;
    QSignalSpy rendered(&r, &DiagramRenderer::rendered);
    QSignalSpy failed(&r, &DiagramRenderer::failed);
    for (int i = 0; i < 8; ++i)
        r.render(mddiagram::Kind::PlantUml, QString::number(i));
    int most = 0;
    while (rendered.count() < 4 && failed.isEmpty()) {
        most = qMax(most, int(r.findChildren<QProcess *>().size()));
        QTest::qWait(10);
    }
    QCOMPARE(failed.count(), 0);
    QVERIFY(most <= 3);  // uno puede estar acabando de irse
    // Las que ya no están en el documento no se dibujan.
    r.keepOnly({QStringLiteral("7")});
    QTRY_COMPARE_WITH_TIMEOUT(rendered.last().at(1).toString(), QStringLiteral("7"), 5000);
    QTest::qWait(600);
    QVERIFY(linesIn(dir, "started") < 8);
    QVERIFY(rendered.count() < 8);
    QCOMPARE(failed.count(), 0);
}

// Con un SIGKILL, mmdc deja abierto el navegador que ha lanzado.
void TestDiagramRenderer::toolIsAskedToEnd()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    const Path path;
    QTemporaryDir dir;
    QVERIFY(fakeTool(dir, "plantuml",
                     "trap 'echo x >>asked; kill $!; exit 1' TERM\necho x >>started\n"
                     "sleep 20 &\nwait\n"));
    {
        DiagramRenderer r;
        r.render(mddiagram::Kind::PlantUml, QStringLiteral("A -> B"));
        QTRY_COMPARE_WITH_TIMEOUT(linesIn(dir, "started"), 1, 5000);
    }
    QTRY_COMPARE_WITH_TIMEOUT(linesIn(dir, "asked"), 1, 2000);
    DiagramRenderer r;
    r.setTimeout(500);
    QSignalSpy failed(&r, &DiagramRenderer::failed);
    r.render(mddiagram::Kind::PlantUml, QStringLiteral("A -> C"));
    QVERIFY(failed.wait(5000));
    QTRY_COMPARE_WITH_TIMEOUT(linesIn(dir, "asked"), 2, 2000);
}

void TestDiagramRenderer::doesNotOpenOtherFiles()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    const Path path;
    QTemporaryDir dir;
    QVERIFY(fakeTool(dir, "plantuml",
                     "cat >/dev/null\necho \"$PLANTUML_SECURITY_PROFILE $SERVER_NAME $JAVA_TOOL_OPTIONS\" >env\nexit 1\n"));
    QVERIFY(fakeTool(dir, "mmdc", "cat \"$2\" >args\nexit 1\n"));
    DiagramRenderer r;
    QSignalSpy failed(&r, &DiagramRenderer::failed);
    r.render(mddiagram::Kind::PlantUml, QStringLiteral("!include http://127.0.0.1:1/x"));
    QCOMPARE(failed.count(), 1);
    QVERIFY(!QFile::exists(dir.filePath("env")));  // ni se lanza
    r.render(mddiagram::Kind::PlantUml, QStringLiteral("A -> B"));
    r.render(mddiagram::Kind::Mermaid, QStringLiteral("graph TD"));
    QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 3, 5000);
    const auto read = [&dir](const char *name) {
        QFile file(dir.filePath(QLatin1String(name)));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    QVERIFY(read("env").startsWith("SANDBOX md-editor "));
    QVERIFY(read("env").contains("-Dhttps.proxyHost="));
    QVERIFY(read("args").contains("--host-resolver-rules=MAP * ~NOTFOUND"));
}

// Una versión sin modo seguro abriría lo que se monta a trozos, que en la fuente no se ve.
void TestDiagramRenderer::macrosAreExpandedFirst()
{
#ifdef Q_OS_WIN
    QSKIP("la herramienta de mentira es un guion de sh");
#endif
    const Path path;
    QTemporaryDir dir;
    QVERIFY(QImage(4, 4, QImage::Format_RGB32).save(dir.filePath("out.png"), "PNG"));
    const auto tool = [&dir](const char *version) {
        return fakeTool(dir, "plantuml",
                        QByteArray("case \"$1\" in\n-version) echo 'PlantUML version ") + version
                            + " (x)';;\n-preproc) sed -e '/^!/d' -e s/IM/img/ -e s/ERR//"
                              " -e \"s/@startuml.*/@startuml/\" \"$4\" >\"${4%.puml}.preproc\";;\n"
                              "*) cat >>drawn; cat out.png;;\nesac\n");
    };
    QVERIFY(tool("1.2020.02"));
    const QString hidden = QStringLiteral("!define IM img\nA -> B : <IM:/x.png>");
    const QString good = QStringLiteral("@startuml ../x\n!define X y\nA -> B : hola\n@enduml");
    const auto drawn = [&dir] {
        QFile file(dir.filePath("drawn"));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    {
        DiagramRenderer r;
        QSignalSpy rendered(&r, &DiagramRenderer::rendered);
        QSignalSpy failed(&r, &DiagramRenderer::failed);
        r.render(mddiagram::Kind::PlantUml, hidden);
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 5000);
        QVERIFY(drawn().isEmpty());
        r.render(mddiagram::Kind::PlantUml, good);
        QTRY_COMPARE_WITH_TIMEOUT(rendered.count(), 1, 5000);
        QCOMPARE(rendered.first().at(1).toString(), good);
        QCOMPARE(drawn(), QByteArray("@startuml\nA -> B : hola\n@enduml"));
    }
    // Las que tienen modo seguro lo dibujan de una vez.
    QVERIFY(tool("1.2023.10") && QFile::remove(dir.filePath("drawn")));
    DiagramRenderer r;
    QSignalSpy rendered(&r, &DiagramRenderer::rendered);
    r.render(mddiagram::Kind::PlantUml, good);
    QTRY_COMPARE_WITH_TIMEOUT(rendered.count(), 1, 5000);
    QVERIFY(drawn().contains("!define"));
}

void TestDiagramRenderer::imageOfADigraph()
{
    if (!DiagramRenderer::isAvailable(mddiagram::Kind::PlantUml)
        || QStandardPaths::findExecutable(QStringLiteral("dot")).isEmpty())
        QSKIP("plantuml o graphviz no instalados");
    QTemporaryDir dir;
    QImage image(100, 100, QImage::Format_RGB32);
    image.fill(Qt::green);
    const QString file = dir.filePath(QStringLiteral("x.png"));
    QVERIFY(image.save(file));
    DiagramRenderer r;
    QSignalSpy rendered(&r, &DiagramRenderer::rendered);
    r.render(mddiagram::Kind::PlantUml,
             QStringLiteral("digraph g {\n a [image=\"%1\", label=\"\"]\n a -> b\n}").arg(file));
    QVERIFY(rendered.wait(15000));  // se dibuja, sin la imagen
    const QImage drawn = rendered.first().at(2).value<QImage>();
    for (int y = 0; y < drawn.height(); ++y)
        for (int x = 0; x < drawn.width(); ++x)
            QVERIFY(drawn.pixelColor(x, y) != QColor(Qt::green));
}

QTEST_MAIN(TestDiagramRenderer)
#include "tst_diagramrenderer.moc"
