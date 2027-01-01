#include <QtTest>

#include <QAction>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextLayout>

#include "documentio.h"
#include "editorstack.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "htmlpreview.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

// JSON, XML, CSS, YAML… en la ventana real.
class TestPlainText : public QObject  // friend de MainWindow
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup() { QSettings().clear(); }

    void openedColouredAndSavedUntouched_data();
    void openedColouredAndSavedUntouched();
    void problemIsShownAndFixed();
    void problemFollowsTheTab();
    void switchingFormatInTheSameTab();
    void svgPreview();
    void savingAccentsUpdatesTheDeclaration_data();
    void savingAccentsUpdatesTheDeclaration();

private:
    QString write(const QString &name, const QByteArray &bytes) const;
    static QByteArray read(const QString &path);
    static bool coloured(const MainWindow &w);
    QTemporaryDir m_dir;
};

void TestPlainText::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());
}

QString TestPlainText::write(const QString &name, const QByteArray &bytes) const
{
    const QString path = m_dir.filePath(name);
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() ? path : QString();
}

QByteArray TestPlainText::read(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<ilegible>");
}

bool TestPlainText::coloured(const MainWindow &w)
{
    const QTextDocument *doc = w.m_stack->split()->sourceEditor()->document();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (!b.layout()->formats().isEmpty())
            return true;
    return false;
}

void TestPlainText::openedColouredAndSavedUntouched_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("body");
    QTest::newRow("json") << "a.json" << QByteArray("{\r\n\t\"b\":  12345678901234567890 }");
    QTest::newRow("xml") << "a.xml" << QByteArray("<a  b='1'>\n\xC2\xA0</a>\n\n");
    QTest::newRow("xsd") << "a.xsd" << QByteArray("<a/>");
    QTest::newRow("dtd") << "a.dtd" << QByteArray("<!ELEMENT a EMPTY>\n");
    QTest::newRow("css") << "a.css" << QByteArray("p { color : red }\n");
    QTest::newRow("yaml") << "a.yml" << QByteArray("- a: 1\n- b: |\n    x  \n");
    QTest::newRow("toml") << "a.toml" << QByteArray("[a]\nb = 1\n");
    QTest::newRow("ini") << "a.ini" << QByteArray("[a]\r\nb=1\r\n");
}

void TestPlainText::openedColouredAndSavedUntouched()
{
    QFETCH(QString, name);
    QFETCH(QByteArray, body);
    const QString path = write(name, body);
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(coloured(w));
    QVERIFY(w.m_stack->problemText().isEmpty());
    QVERIFY(w.m_problemButton->isHidden());
    QVERIFY(w.m_stack->findChild<HtmlPreview *>()->isHidden());
    QVERIFY(!w.m_splitAction->isEnabled() && !w.m_browserAction->isEnabled());
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), body);
}

void TestPlainText::problemIsShownAndFixed()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("p.json"), "{\n  \"a\": 1,\n}\n"));
    QVERIFY(w.m_problemButton->isVisible());
    QVERIFY2(w.m_problemButton->text().contains(QStringLiteral("Línea 2: sobra esta coma")),
             qPrintable(w.m_problemButton->text()));
    QTextEdit *editor = w.m_stack->activeEditor();
    QVERIFY(!editor->extraSelections().isEmpty());
    QVERIFY(!w.m_stack->documentIo()->isModified());

    w.m_problemButton->click();
    QCOMPARE(editor->textCursor().position(), 10);
    QTest::keyClick(editor, Qt::Key_Delete);
    QTRY_VERIFY(w.m_problemButton->isHidden());
    QCOMPARE(editor->toPlainText(), QStringLiteral("{\n  \"a\": 1\n}\n"));
}

void TestPlainText::problemFollowsTheTab()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("q.xml"), "<a>\n<b></a>"));
    EditorStack *bad = w.m_stack;
    QVERIFY(w.m_problemButton->isVisible());
    w.openPathInTab(write(QStringLiteral("q.md"), "hola"));
    QVERIFY(w.m_stack != bad);
    QVERIFY(w.m_problemButton->isHidden());
    w.m_tabs->setCurrentWidget(bad);
    QVERIFY(w.m_problemButton->isVisible());
}

void TestPlainText::switchingFormatInTheSameTab()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("r.svg"), "<svg"));
    EditorStack *stack = w.m_stack;
    QVERIFY(!stack->problemText().isEmpty());
    QVERIFY(stack->file()->openFile(write(QStringLiteral("r.json"), "[1]")));
    QVERIFY(stack->problemText().isEmpty());
    QVERIFY(stack->findChild<HtmlPreview *>()->isHidden());
    QVERIFY(coloured(w));
    QVERIFY(stack->file()->openFile(write(QStringLiteral("r.txt"), "[1] <a>")));
    QVERIFY(!coloured(w));
    QVERIFY(stack->file()->openFile(write(QStringLiteral("r.html"), "<p>x")));
    QVERIFY(stack->findChild<HtmlPreview *>()->isVisible());
    QVERIFY(stack->file()->openFile(write(QStringLiteral("r.md"), "# x")));
    QVERIFY(!stack->split()->isLiteral());
    QVERIFY(w.m_splitAction->isEnabled() && !w.m_splitAction->isChecked());
}

void TestPlainText::svgPreview()
{
    const auto isBlue = [](QWidget *panel) {
        const QImage shot = panel->grab().toImage();
        return shot.pixelColor(shot.width() / 2, shot.height() / 2) == QColor(Qt::blue);
    };
    MainWindow w;
    w.resize(1000, 700);
    w.show();
    w.openPathInTab(write(QStringLiteral("s.svg"),
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 9 9'>"
        "<rect width='9' height='9' fill='blue'/></svg>"));
    auto *preview = w.m_stack->findChild<HtmlPreview *>();
    QVERIFY(preview->isVisible());
    QVERIFY(w.m_splitAction->isChecked() && w.m_browserAction->isEnabled());
    QTRY_VERIFY(isBlue(preview));

    // A medio escribir se conserva el último dibujo bueno, y se dice.
    QTest::keyClicks(w.m_stack->activeEditor(), QStringLiteral("<"));
    QTRY_VERIFY(w.m_problemButton->isVisible());
    QTRY_VERIFY(preview->findChild<QLabel *>()->text().contains(QStringLiteral("versión anterior")));
    QVERIFY(isBlue(preview));

    // Si al tamaño del panel costaría demasiado, se estira uno más pequeño.
    w.openPathInTab(write(QStringLiteral("f.svg"),
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 9 9'>"
        "<filter id='f'><feGaussianBlur stdDeviation='.01'/></filter>"
            + QByteArray("<rect width='9' height='9' fill='blue' filter='url(#f)'/>").repeated(60) + "</svg>"));
    auto *costly = w.m_stack->findChild<HtmlPreview *>();
    QVERIFY(costly != preview);
    QTRY_VERIFY(isBlue(costly));

    // Y al encoger la ventana y volver a agrandarla se ve igual de nítido.
    w.openPathInTab(write(QStringLiteral("g.svg"),
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 9 9'>"
        "<filter id='f'><feGaussianBlur stdDeviation='.01'/></filter>"
            + QByteArray("<rect width='9' height='9' fill='white' filter='url(#f)'/>").repeated(120)
            + "<path d='M1 1L8 3L2 4L7 8' fill='none' stroke='red' stroke-width='.1'/></svg>"));
    auto *sharp = w.m_stack->findChild<HtmlPreview *>();
    QTRY_VERIFY(sharp->findChild<QLabel *>()->text() == QStringLiteral("Vista previa simplificada"));
    w.resize(1200, 700);
    QTest::qWait(300);  // lo que tarda en redibujarse tras cambiar de tamaño
    const QImage before = sharp->grab().toImage();
    w.resize(600, 300);
    QTest::qWait(300);
    w.resize(1200, 700);
    QTRY_COMPARE(sharp->grab().toImage(), before);
    w.openPathInTab(m_dir.filePath(QStringLiteral("s.svg")));

    w.m_splitAction->trigger();
    QVERIFY(preview->isHidden());
}

void TestPlainText::savingAccentsUpdatesTheDeclaration_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("after");
    QTest::newRow("xml") << "t.xml" << QByteArray("<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?><a/>")
                         << QByteArray("<?xml version=\"1.0\" encoding=\"utf-8\"?><a/>");
    QTest::newRow("css") << "t.css" << QByteArray("@charset \"iso-8859-1\";")
                         << QByteArray("@charset \"utf-8\";");
    const QByteArray xsl = "<x><meta charset=\"iso-8859-1\"/></x>";
    QTest::newRow("xsl: lo que genera no se toca") << "t.xsl" << xsl << xsl;
}

void TestPlainText::savingAccentsUpdatesTheDeclaration()
{
    QFETCH(QString, name);
    QFETCH(QByteArray, before);
    QFETCH(QByteArray, after);
    const QString path = write(name, before);
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), before);
    w.m_stack->activeEditor()->moveCursor(QTextCursor::End);
    w.m_stack->activeEditor()->insertPlainText(QStringLiteral("ñ"));
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), after + "\xC3\xB1");
}

QTEST_MAIN(TestPlainText)
#include "tst_dataformats.moc"
