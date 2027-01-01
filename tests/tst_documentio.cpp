#include <QtTest>

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>

#include "documentio.h"

// Pruebas de DocumentIo: ida y vuelta de carga/guardado, errores y señales.
class TestDocumentIo : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void writeThenLoadRoundTrips();
    void loadMissingFileFails();
    void writeUpdatesCurrentFileAndClearsModified();
    void isModifiedTracksContentAgainstBaseline();
    void resetClearsAndSignals();
    void loadFromStringIsUntitledModifiedAndKeepsFrontMatter();
    void loadFromStringNotModifiedWhenAsModifiedFalse();
    void loadEmitsDocumentLoaded();
    void frontMatterIsPreserved();
    void frontMatterClosedByDots();
    void noFrontMatterWhenNotAtStart();
    void frontMatterOrRule_data();
    void frontMatterOrRule();
    void savedBytes_data();
    void savedBytes();
    void readsOtherLineEndings_data();
    void readsOtherLineEndings();
    void rejectsWhatIsNotUtf8_data();
    void rejectsWhatIsNotUtf8();
    void convertsUtf16();
    void brokenReadIsNotADocument();
    void imagesFollowTheFolder();

private:
    QTemporaryDir m_dir;  // directorio temporal por prueba
    QString pathFor(const QString &name) const
    {
        return m_dir.path() + QLatin1Char('/') + name;
    }
    // Escribe `text` (UTF-8) en un archivo del directorio temporal.
    QString writeRaw(const QString &name, const QString &text) const
    {
        const QString path = pathFor(name);
        QFile f(path);
        f.open(QIODevice::WriteOnly | QIODevice::Text);
        f.write(text.toUtf8());
        f.close();
        return path;
    }
    static QByteArray bytesOf(const QString &path)
    {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    QString writeBytes(const QString &name, const QByteArray &bytes) const
    {
        const QString path = pathFor(name);
        QFile f(path);
        return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() ? path : QString();
    }
    static QString readRaw(const QString &path)
    {
        QFile f(path);
        f.open(QIODevice::ReadOnly | QIODevice::Text);
        const QString s = QString::fromUtf8(f.readAll());
        f.close();
        return s;
    }
};

void TestDocumentIo::init()
{
    QVERIFY(m_dir.isValid());
}

void TestDocumentIo::writeThenLoadRoundTrips()
{
    QTextEdit edit;
    DocumentIo io(&edit);
    edit.setMarkdown(QStringLiteral("# Hola\n\ntexto **negrita**"));

    const QString path = pathFor(QStringLiteral("doc.md"));
    QString error;
    QVERIFY2(io.write(path, &error), qPrintable(error));
    QCOMPARE(io.currentFile(), path);

    // Cargar en otro editor reproduce el contenido.
    QTextEdit edit2;
    DocumentIo io2(&edit2);
    QVERIFY2(io2.load(path, &error), qPrintable(error));
    const QString plain = edit2.toPlainText();
    QVERIFY(plain.contains(QStringLiteral("Hola")));
    QVERIFY(plain.contains(QStringLiteral("negrita")));
}

void TestDocumentIo::loadMissingFileFails()
{
    QTextEdit edit;
    DocumentIo io(&edit);
    QString error;
    QVERIFY(!io.load(pathFor(QStringLiteral("no-existe.md")), &error));
    QVERIFY(!error.isEmpty());
}

void TestDocumentIo::writeUpdatesCurrentFileAndClearsModified()
{
    QTextEdit edit;
    DocumentIo io(&edit);
    // Insertar con el cursor simula una edición real (marca el documento como
    // modificado; setPlainText() no lo haría).
    edit.textCursor().insertText(QStringLiteral("contenido"));
    QVERIFY(edit.document()->isModified());

    const QString path = pathFor(QStringLiteral("guardado.md"));
    QString error;
    QVERIFY2(io.write(path, &error), qPrintable(error));
    QCOMPARE(io.currentFile(), path);
    QVERIFY(!io.isModified());  // guardar limpia el estado modificado
}

void TestDocumentIo::isModifiedTracksContentAgainstBaseline()
{
    // Prepara un archivo y cárgalo: fija la línea base.
    const QString path = pathFor(QStringLiteral("base.md"));
    QString error;
    {
        QTextEdit writer;
        DocumentIo writerIo(&writer);
        writer.setMarkdown(QStringLiteral("# Hola"));
        QVERIFY2(writerIo.write(path, &error), qPrintable(error));
    }

    QTextEdit edit;
    DocumentIo io(&edit);
    QVERIFY2(io.load(path, &error), qPrintable(error));
    QVERIFY(!io.isModified());  // recién cargado: limpio

    edit.textCursor().insertText(QStringLiteral("texto nuevo"));
    QVERIFY(io.isModified());   // hay un cambio real de contenido

    edit.undo();
    QVERIFY(!io.isModified());  // de vuelta al contenido base => limpio
}

void TestDocumentIo::loadFromStringIsUntitledModifiedAndKeepsFrontMatter()
{
    QTextEdit edit;
    DocumentIo io(&edit);

    QSignalSpy fileSpy(&io, &DocumentIo::currentFileChanged);
    QSignalSpy loadSpy(&io, &DocumentIo::documentLoaded);
    io.loadFromString(QStringLiteral("---\n"
                                     "title: Plantilla\n"
                                     "---\n"
                                     "\n"
                                     "# CERTIFICO:\n"
                                     "\n"
                                     "Cuerpo de la plantilla.\n"));

    // Sin archivo asociado: «Guardar» pedirá nombre.
    QCOMPARE(io.currentFile(), QString());
    // Cuenta como modificado para no perder la plantilla sin avisar.
    QVERIFY(io.isModified());
    // Front matter conservado y no renderizado.
    QVERIFY(io.hasFrontMatter());
    const QString plain = edit.toPlainText();
    QVERIFY(plain.contains(QStringLiteral("CERTIFICO")));
    QVERIFY(!plain.contains(QStringLiteral("title:")));
    // Emite las mismas señales que una carga (para refrescar vista e índice).
    QCOMPARE(fileSpy.count(), 1);
    QCOMPARE(loadSpy.count(), 1);
}

void TestDocumentIo::loadFromStringNotModifiedWhenAsModifiedFalse()
{
    // El documento de bienvenida se carga con asModified=false: NO debe contar como
    // modificado (la línea base es su propio contenido), así cerrar no da la lata.
    QTextEdit edit;
    DocumentIo io(&edit);
    io.loadFromString(QStringLiteral("# Bienvenido\n\nTexto de bienvenida.\n"), false);
    QCOMPARE(io.currentFile(), QString());
    QVERIFY(!io.isModified());
    QVERIFY(edit.toPlainText().contains(QStringLiteral("Bienvenido")));
}

void TestDocumentIo::frontMatterIsPreserved()
{
    const QString input =
        QStringLiteral("---\n"
                       "title: Mi nota\n"
                       "tags: [a, b]\n"
                       "---\n"
                       "\n"
                       "# Encabezado\n"
                       "\n"
                       "Cuerpo del documento.\n");
    const QString path = writeRaw(QStringLiteral("confm.md"), input);

    QTextEdit edit;
    DocumentIo io(&edit);
    QString error;
    QVERIFY2(io.load(path, &error), qPrintable(error));

    QVERIFY(io.hasFrontMatter());
    // El front matter no se renderiza: no aparece en el documento.
    const QString plain = edit.toPlainText();
    QVERIFY(plain.contains(QStringLiteral("Encabezado")));
    QVERIFY(plain.contains(QStringLiteral("Cuerpo del documento")));
    QVERIFY(!plain.contains(QStringLiteral("title:")));
    QVERIFY(!plain.contains(QStringLiteral("tags:")));

    // Al guardar, el front matter se reescribe verbatim al principio.
    const QString outPath = pathFor(QStringLiteral("salida.md"));
    QVERIFY2(io.write(outPath, &error), qPrintable(error));
    const QString written = readRaw(outPath);
    QVERIFY(written.startsWith(
        QStringLiteral("---\ntitle: Mi nota\ntags: [a, b]\n---\n")));
    QVERIFY(written.contains(QStringLiteral("Cuerpo del documento")));
}

void TestDocumentIo::frontMatterClosedByDots()
{
    QTextEdit editor;
    DocumentIo io(&editor);
    io.loadFromString(QStringLiteral("---\ntitle: a\n...\n\nb\n\n---\n\nc\n"));
    QCOMPARE(io.frontMatter(), QStringLiteral("---\ntitle: a\n...\n"));
    QVERIFY(editor.toPlainText().contains(QLatin1Char('b')));
}

void TestDocumentIo::noFrontMatterWhenNotAtStart()
{
    // Un '---' que no está al principio es una regla horizontal, no front matter.
    const QString input =
        QStringLiteral("# Título\n\nTexto\n\n---\n\nMás texto\n");
    const QString path = writeRaw(QStringLiteral("sinfm.md"), input);

    QTextEdit edit;
    DocumentIo io(&edit);
    QString error;
    QVERIFY2(io.load(path, &error), qPrintable(error));
    QVERIFY(!io.hasFrontMatter());
    QVERIFY(edit.toPlainText().contains(QStringLiteral("Título")));
}

void TestDocumentIo::frontMatterOrRule_data()
{
    QTest::addColumn<QString>("content");
    QTest::addColumn<QString>("frontMatter");
    QTest::newRow("raya al principio")
        << "---\n\n# Titulo\n\nTexto importante\n\n---\n\nResto\n" << "";
    QTest::newRow("raya, y un párrafo que parece una clave")
        << "---\n\nNota: texto\n\n---\n\nResto\n" << "";
    QTest::newRow("metadatos tras una línea en blanco")
        << "---\n\ntitle: a\nlang: es\n---\n\nResto\n" << "---\n\ntitle: a\nlang: es\n---\n";
    QTest::newRow("con una línea en blanco dentro")
        << "---\ntitle: a\n\nlang: es\n\n---\nResto\n" << "---\ntitle: a\n\nlang: es\n\n---\n";
    QTest::newRow("vacío") << "---\n---\n\n# Titulo\n\n---\n\nResto\n" << "---\n---\n";
    QTest::newRow("TOML") << "+++\n\ntitle = 1\n\n+++\nResto\n" << "+++\n\ntitle = 1\n\n+++\n";
    QTest::newRow("sin cerrar") << "---\ntitle: a\n" << "";
    QTest::newRow("sin nada detrás") << "---\ntitle: a\n---" << "---\ntitle: a\n---";
}

void TestDocumentIo::frontMatterOrRule()
{
    QFETCH(QString, content);
    QFETCH(QString, frontMatter);
    QTextEdit edit;
    DocumentIo io(&edit);
    io.loadFromString(content);
    QCOMPARE(io.frontMatter(), frontMatter);
}

void TestDocumentIo::savedBytes_data()
{
    // Lo que se guarda sin haber tocado nada: igual que estaba.
    QTest::addColumn<QByteArray>("bytes");
    QTest::newRow("párrafo") << QByteArray("uno\n");
    QTest::newRow("cita") << QByteArray("> uno\n");
    QTest::newRow("lista") << QByteArray("- uno\n- dos\n");
    QTest::newRow("código") << QByteArray("```\nuno\n\n```\n");
    QTest::newRow("tabla al principio") << QByteArray("|a|b|\n|---|---|\n|1|2|\n\nfin\n");
    QTest::newRow("CRLF") << QByteArray("uno\r\n\r\ndos\r\n");
    QTest::newRow("CR") << QByteArray("# uno\r\rdos\r");
    QTest::newRow("BOM") << QByteArray("\xEF\xBB\xBF" "uno\n");
    QTest::newRow("front matter con BOM y CRLF")
        << QByteArray("\xEF\xBB\xBF---\r\ntitle: a\r\n---\r\n\r\nuno\r\n");
    QTest::newRow("solo front matter") << QByteArray("---\ntitle: a\n---\n");
    QTest::newRow("vacío") << QByteArray();
}

void TestDocumentIo::savedBytes()
{
    QFETCH(QByteArray, bytes);
    QTextEdit edit;
    DocumentIo io(&edit);
    const QString path = writeBytes(QStringLiteral("bytes.md"), bytes);
    QString error;
    QVERIFY(io.load(path, &error));
    QVERIFY(!io.isModified());
    QVERIFY(!io.hadMixedEol());
    QVERIFY(io.write(path, &error));
    QCOMPARE(bytesOf(path), bytes);
}

void TestDocumentIo::readsOtherLineEndings_data()
{
    QTest::addColumn<QByteArray>("eol");
    QTest::newRow("LF") << QByteArray("\n");
    QTest::newRow("CRLF") << QByteArray("\r\n");
    QTest::newRow("CR") << QByteArray("\r");
}

void TestDocumentIo::readsOtherLineEndings()
{
    QFETCH(QByteArray, eol);
    QTextEdit edit;
    DocumentIo io(&edit);
    QByteArray bytes("# Titulo\n\nparrafo uno\n\nparrafo dos\n");
    bytes.replace("\n", eol);
    QVERIFY(io.load(writeBytes(QStringLiteral("eol.md"), bytes), nullptr));
    QCOMPARE(edit.toPlainText(), QStringLiteral("Titulo\nparrafo uno\nparrafo dos"));
}

void TestDocumentIo::rejectsWhatIsNotUtf8_data()
{
    QTest::addColumn<QByteArray>("bytes");
    QTest::newRow("latin-1") << QByteArray("espa\xF1" "a\n");
    QTest::newRow("UTF-16 sin marca") << QByteArray("#\0 \0T\0", 6);
    QTest::newRow("binario") << QByteArray("abc\0def\n", 8);
}

void TestDocumentIo::rejectsWhatIsNotUtf8()
{
    QFETCH(QByteArray, bytes);
    QTextEdit edit;
    DocumentIo io(&edit);
    for (const char *name : {"no.md", "no", "no.txt"}) {
        QVERIFY(!io.load(writeBytes(QString::fromLatin1(name), bytes), nullptr));
        QVERIFY(io.decodeFailed());
    }
}

void TestDocumentIo::convertsUtf16()
{
    // «č» lleva dentro el byte de un retorno de carro.
    const QString text = QStringLiteral("Praha čeština / řeč\r\n\r\nfin\r\n");
    QStringEncoder encoder(QStringConverter::Utf16LE, QStringConverter::Flag::WriteBom);
    const QByteArray encoded = encoder.encode(text);
    const QString path = writeBytes(QStringLiteral("cz.md"), encoded);
    QTextEdit edit;
    DocumentIo io(&edit);
    QVERIFY(!io.load(path, nullptr));  // como un .txt: se pregunta antes de convertirlo
    QVERIFY(io.decodeFailed());
    QVERIFY(io.load(path, nullptr, QStringLiteral("UTF-16LE")));
    QCOMPARE(edit.toPlainText(), QStringLiteral("Praha čeština / řeč\nfin"));
    QVERIFY(io.isModified());
    QVERIFY(io.write(path, nullptr));
    QCOMPARE(bytesOf(path), text.toUtf8());
}

void TestDocumentIo::brokenReadIsNotADocument()
{
    const QString broken = QStringLiteral("/proc/self/mem");  // se abre bien y falla al leer
    if (!QFile::exists(broken))
        QSKIP("Solo en Linux");
    QTextEdit edit;
    DocumentIo io(&edit);
    QString error;
    QVERIFY(!io.load(broken, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!io.decodeFailed());
}

void TestDocumentIo::imagesFollowTheFolder()
{
    for (const char *folder : {"uno", "dos"})
        QVERIFY(QDir(m_dir.path()).mkpath(QString::fromLatin1(folder)));
    QImage image(40, 30, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(pathFor(QStringLiteral("uno/i.png"))));
    QImage big(90, 70, QImage::Format_RGB32);
    big.fill(Qt::blue);
    QVERIFY(big.save(pathFor(QStringLiteral("dos/i.png"))));

    QTextEdit edit;
    edit.resize(400, 300);
    edit.show();
    DocumentIo io(&edit);
    const auto pixels = [&edit](const QColor &color) {
        const QImage shot = edit.viewport()->grab().toImage();
        int count = 0;
        for (int y = 0; y < shot.height(); ++y)
            for (int x = 0; x < shot.width(); ++x)
                count += shot.pixelColor(x, y) == color;
        return count;
    };
    io.loadFromString(QStringLiteral("texto ![i](i.png)\n"));
    QCOMPARE(pixels(Qt::red), 0);
    QSignalSpy moved(&io, &DocumentIo::folderChanged);
    QVERIFY(io.write(pathFor(QStringLiteral("uno/a.md")), nullptr));
    QCOMPARE(pixels(Qt::red), 40 * 30);
    QVERIFY(io.write(pathFor(QStringLiteral("dos/a.md")), nullptr));
    QCOMPARE(pixels(Qt::red), 0);
    QCOMPARE(pixels(Qt::blue), 90 * 70);
    QVERIFY(io.write(pathFor(QStringLiteral("dos/b.md")), nullptr));
    QCOMPARE(moved.count(), 2);
    QVERIFY(!io.isModified());
    QCOMPARE(edit.document()->baseUrl().resolved(QUrl(QStringLiteral("z.md"))).toLocalFile(),
             pathFor(QStringLiteral("dos/z.md")));
    io.reset();
    QVERIFY(edit.document()->baseUrl().isEmpty());
}

void TestDocumentIo::resetClearsAndSignals()
{
    QTextEdit edit;
    DocumentIo io(&edit);
    edit.setMarkdown(QStringLiteral("algo"));

    QSignalSpy spy(&io, &DocumentIo::currentFileChanged);
    io.reset();

    QVERIFY(edit.toPlainText().isEmpty());
    QCOMPARE(io.currentFile(), QString());
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().toString(), QString());
}

void TestDocumentIo::loadEmitsDocumentLoaded()
{
    QTextEdit writer;
    DocumentIo writerIo(&writer);
    writer.setMarkdown(QStringLiteral("[enlace](https://example.com)"));
    const QString path = pathFor(QStringLiteral("conlink.md"));
    QString error;
    QVERIFY2(writerIo.write(path, &error), qPrintable(error));

    QTextEdit edit;
    DocumentIo io(&edit);
    QSignalSpy loadedSpy(&io, &DocumentIo::documentLoaded);
    QSignalSpy fileSpy(&io, &DocumentIo::currentFileChanged);
    QVERIFY2(io.load(path, &error), qPrintable(error));
    QCOMPARE(loadedSpy.count(), 1);
    QCOMPARE(fileSpy.count(), 1);
}

QTEST_MAIN(TestDocumentIo)
#include "tst_documentio.moc"
