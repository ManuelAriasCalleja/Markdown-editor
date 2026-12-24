#include <QtTest>

#include <QAction>
#include <QClipboard>
#include <QComboBox>
#include <QDesktopServices>
#include <QPlainTextEdit>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextLayout>

#include "appsettings.h"
#include "documentio.h"
#include "editorstack.h"
#include "exportcontroller.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "htmlpreview.h"
#include "legacyencodingdialog.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

// Páginas HTML y conversión de archivos en codificaciones antiguas, en la ventana real.
class TestPlainText : public QObject  // friend de MainWindow
{
    Q_OBJECT

public slots:
    void catchUrl(const QUrl &url) { m_opened << url; }

private slots:
    void initTestCase();
    void cleanup();

    void opensAsCodeWithPreviewAndSavesUntouched();
    void previewFollowsTyping();
    void previewToggleAndTabs();
    void previewNeverLeavesTheDisk();
    void previewLinks();
    void highlightsOnlyHtml();
    void exportsThePage();
    void opensInBrowser();
    void legacyIsConverted_data();
    void legacyIsConverted();
    void legacyDeclinedLeavesEverything();

private:
    QTemporaryDir m_dir;
    QList<QUrl> m_opened;
    QString write(const QString &name, const QByteArray &bytes) const;
    static QByteArray read(const QString &path);
    static QTextBrowser *view(const MainWindow &w);
};

void TestPlainText::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QCoreApplication::setApplicationName(QStringLiteral("md-editor-test-html"));
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());
    for (const char *scheme : {"file", "https"})
        QDesktopServices::setUrlHandler(QString::fromLatin1(scheme), this, "catchUrl");
}

void TestPlainText::cleanup()
{
    QSettings().clear();
    m_opened.clear();
}

QString TestPlainText::write(const QString &name, const QByteArray &bytes) const
{
    const QString path = m_dir.filePath(name);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size())
        return {};
    return path;
}

QByteArray TestPlainText::read(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<ilegible>");
}

QTextBrowser *TestPlainText::view(const MainWindow &w)
{
    return w.m_stack->findChild<HtmlPreview *>()->findChild<QTextBrowser *>();
}

void TestPlainText::opensAsCodeWithPreviewAndSavesUntouched()
{
    const QByteArray body = "<!DOCTYPE html>\r\n<h1>Hola</h1>\r\n<p>a  &amp;\xC2\xA0<b>b</b>\r\n";
    const QString path = write(QStringLiteral("a.html"), body);
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(view(w)->isVisible());
    QVERIFY(view(w)->isReadOnly());
    QVERIFY(view(w)->toPlainText().startsWith(QStringLiteral("Hola")));
    QVERIFY(w.m_splitAction->isChecked() && w.m_splitAction->isEnabled());
    QVERIFY(!w.m_sourceModeAction->isEnabled());
    for (const QAction *format : w.m_wysiwygActions)
        QVERIFY2(!format->isEnabled(), qPrintable(format->text()));
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), body);
}

void TestPlainText::previewFollowsTyping()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("b.html"), "<p>uno</p>"));
    QTest::keyClicks(w.m_stack->activeEditor(), QStringLiteral("dos "));
    QTRY_VERIFY(view(w)->toPlainText().contains(QStringLiteral("dos")));
    QVERIFY(w.m_stack->documentIo()->isModified());
}

void TestPlainText::previewToggleAndTabs()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("c.html"), "<p>c</p>"));
    w.openPathInTab(write(QStringLiteral("c.md"), "c\n"));
    QVERIFY(!w.m_splitAction->isChecked());
    QVERIFY(!w.m_browserAction->isEnabled());
    QVERIFY(w.m_exportHtmlAction->isEnabled());
    QVERIFY(!view(w)->isVisible());
    w.m_tabs->setCurrentIndex(0);
    QVERIFY(w.m_splitAction->isChecked());
    QVERIFY(w.m_browserAction->isEnabled());
    QVERIFY(!w.m_exportHtmlAction->isEnabled());
    w.m_splitAction->setChecked(false);
    QVERIFY(!view(w)->isVisible());
    QVERIFY(w.m_stack->split()->isLiteral());
    w.m_splitAction->setChecked(true);
    QVERIFY(view(w)->isVisible());
    QCOMPARE(view(w)->toPlainText(), QStringLiteral("c"));
    // En la misma pestaña, un Markdown y luego un texto: sin rastro de la vista previa.
    QVERIFY(w.m_stack->file()->openFile(m_dir.filePath(QStringLiteral("c.md"))));
    QVERIFY(!view(w)->isVisible());
    QVERIFY(!w.m_splitAction->isChecked());
    QVERIFY(w.m_stack->file()->openFile(write(QStringLiteral("c.txt"), "c")));
    QVERIFY(!view(w)->isVisible());
    QVERIFY(!w.m_splitAction->isEnabled());
}

void TestPlainText::previewNeverLeavesTheDisk()
{
    QImage red(3, 3, QImage::Format_RGB32);
    red.fill(Qt::red);
    QVERIFY(red.save(m_dir.filePath(QStringLiteral("r.png"))));
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("d.html"), "<img src='r.png'>"));
    QTextDocument *doc = view(w)->document();
    const auto image = [doc](const QString &src) {
        return qvariant_cast<QImage>(doc->resource(QTextDocument::ImageResource, QUrl(src)));
    };
    const QVariant local =
        doc->resource(QTextDocument::ImageResource, QUrl(QStringLiteral("r.png")));
    QVERIFY(!local.toByteArray().isEmpty() || !qvariant_cast<QImage>(local).isNull());
    for (const char *src : {"//servidor/r.png", "http://ejemplo.invalid/r.png"}) {
        QVERIFY(image(QString::fromLatin1(src)).isNull());
        QVERIFY(doc->resource(QTextDocument::ImageResource, QUrl(QString::fromLatin1(src)))
                    .toByteArray().isEmpty());
    }
}

void TestPlainText::previewLinks()
{
    write(QStringLiteral("e2.html"), "<p>dos</p>");
    write(QStringLiteral("e.sh"), "x");
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("e.html"), "<p>e</p>"));
    QTextBrowser *v = view(w);
    emit v->anchorClicked(QUrl(QStringLiteral("e.sh")));
    emit v->anchorClicked(QUrl(QStringLiteral("#x")));
    QVERIFY(m_opened.isEmpty());
    QCOMPARE(w.m_tabs->count(), 1);
    emit v->anchorClicked(QUrl(QStringLiteral("https://ejemplo.invalid/")));
    QCOMPARE(m_opened.size(), 1);
    emit v->anchorClicked(QUrl(QStringLiteral("e2.html#s")));
    QCOMPARE(w.m_tabs->count(), 2);
}

void TestPlainText::highlightsOnlyHtml()
{
    const auto colored = [](const MainWindow &w) {
        QCoreApplication::processEvents();
        return !w.m_stack->split()->sourceEditor()->document()->firstBlock()
                    .layout()->formats().isEmpty();
    };
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("f.html"), "<p>f</p>"));
    QVERIFY(colored(w));
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(w.m_stack->file()->openFile(write(QStringLiteral("f.java"), "<p>f</p>")));
    QVERIFY(!colored(w));
}

void TestPlainText::exportsThePage()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("g.html"),
                          "<title>T</title><style>p{color:red}</style><p>uno <b>dos</b></p>"));
    w.m_stack->exporter()->copyHtmlToClipboard();
    const QString text = QApplication::clipboard()->text();
    QVERIFY(text.contains(QStringLiteral("uno dos")));
    QVERIFY(!text.contains(QLatin1Char('<')));
}

void TestPlainText::opensInBrowser()
{
    const QString path = write(QStringLiteral("h.html"), "<p>h</p>");
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    w.m_browserAction->trigger();
    QCOMPARE(m_opened, QList<QUrl>{QUrl::fromLocalFile(path)});
}

void TestPlainText::legacyIsConverted_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("after");
    QTest::newRow("txt") << "l.txt" << QByteArray("espa\xF1" "a\r\n* b\r\n")
                         << QByteArray("espa\xC3\xB1" "a\r\n* b\r\n");
    QTest::newRow("md") << "l.md" << QByteArray("espa\xF1" "a\n") << QByteArray();
    QTest::newRow("html") << "l.html" << QByteArray("<meta charset=latin1><p>\xF1")
                          << QByteArray("<meta charset=utf-8><p>\xC3\xB1");
}

void TestPlainText::legacyIsConverted()
{
    QFETCH(QString, name);
    QFETCH(QByteArray, before);
    QFETCH(QByteArray, after);
    AppSettings::setLanguage(QStringLiteral("es"));
    const QString path = write(name, before);
    MainWindow w;
    w.show();
    QString sample;
    QTimer::singleShot(0, &w, [&sample] {
        if (auto *d = qobject_cast<LegacyEncodingDialog *>(QApplication::activeModalWidget())) {
            sample = d->findChild<QPlainTextEdit *>()->toPlainText();
            d->accept();
        }
    });
    w.openPathInTab(path);
    QVERIFY(sample.contains(QStringLiteral("ñ")));
    QCOMPARE(w.m_stack->documentIo()->currentFile(), path);
    QVERIFY(w.m_stack->documentIo()->isModified());
    QVERIFY(w.isWindowModified());
    QCOMPARE(read(path), before);  // nada cambia hasta guardar
    QVERIFY(w.m_stack->file()->save());
    QVERIFY(!w.m_stack->documentIo()->isModified());
    if (after.isEmpty())  // Markdown: el final de línea es el del sistema
        QVERIFY(read(path).startsWith("espa\xC3\xB1" "a"));
    else
        QCOMPARE(read(path), after);
}

void TestPlainText::legacyDeclinedLeavesEverything()
{
    const QByteArray latin1 = "espa\xF1" "a\n";
    const QString path = write(QStringLiteral("no.txt"), latin1);
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("previo.md"), "previo\n"));
    bool asked = false;
    QTimer::singleShot(0, &w, [&asked] {
        if (auto *d = qobject_cast<LegacyEncodingDialog *>(QApplication::activeModalWidget())) {
            asked = true;
            d->reject();
        }
    });
    w.openPathInTab(path);
    QVERIFY(asked);
    QCOMPARE(w.m_tabs->count(), 1);
    QCOMPARE(read(path), latin1);
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("previo"));
}

QTEST_MAIN(TestPlainText)
#include "tst_htmldocument.moc"
