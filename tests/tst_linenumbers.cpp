#include <QtTest>

#include <QAction>
#include <QImage>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextBlock>

#include "appsettings.h"
#include "editorstack.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"

// Números de línea del editor de código: el margen en sí y cuándo se muestra.
class TestPlainText : public QObject  // friend de MainWindow
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup() { QSettings().clear(); }

    void marginSitsBesideTheText();
    void marginGrowsWithLinesAndFont();
    void hiddenInReadingColumn();
    void wrappedLineIsNumberedOnce();
    void numbersFollowTheScroll();
    void wheelScrollsTheText();
    void onForCodeOffForProse();
    void eachKindRemembersItsChoice();
    void actionFollowsTheView();

private:
    static QWidget *margin(const QTextEdit &e)
    {
        return e.findChild<QWidget *>(QStringLiteral("lineNumbers"));
    }
    // Tramos verticales con tinta en el margen: uno por número pintado.
    static QList<QPair<int, int>> inkedRows(QTextEdit &e);
    QString write(const QString &name, const QByteArray &bytes) const;
    QTemporaryDir m_dir;
};

void TestPlainText::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QCoreApplication::setApplicationName(QStringLiteral("md-editor-test-linenumbers"));
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());
}

QString TestPlainText::write(const QString &name, const QByteArray &bytes) const
{
    const QString path = m_dir.filePath(name);
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() ? path : QString();
}

QList<QPair<int, int>> TestPlainText::inkedRows(QTextEdit &e)
{
    const QImage img = margin(e)->grab().toImage().convertToFormat(QImage::Format_RGB32);
    const QRgb background = img.pixel(0, 0);
    QList<QPair<int, int>> rows;
    bool inside = false;
    for (int y = 0; y < img.height(); ++y) {
        bool ink = false;
        for (int x = 0; x < img.width() && !ink; ++x)
            ink = img.pixel(x, y) != background;
        if (ink && !inside)
            rows.append({y, y});
        else if (ink)
            rows.last().second = y;
        inside = ink;
    }
    return rows;
}

void TestPlainText::marginSitsBesideTheText()
{
    FocusEditor e;
    e.resize(400, 300);
    e.setPlainText(QStringLiteral("uno\ndos\ntres"));
    e.show();
    const int before = e.viewport()->width();
    QVERIFY(!margin(e));

    e.setLineNumbersShown(true);
    QVERIFY(margin(e)->isVisible());
    QCOMPARE(margin(e)->geometry().right() + 1, e.viewport()->geometry().left());
    QCOMPARE(margin(e)->height(), e.viewport()->height());
    QCOMPARE(e.viewport()->width(), before - margin(e)->width());

    e.resize(500, 200);
    QCOMPARE(margin(e)->height(), e.viewport()->height());

    e.setLineNumbersShown(false);
    QVERIFY(!margin(e)->isVisible());
    QCOMPARE(e.viewport()->width(), before + 100);
}

void TestPlainText::marginGrowsWithLinesAndFont()
{
    FocusEditor e;
    e.resize(400, 300);
    e.show();
    e.setLineNumbersShown(true);
    const int two = margin(e)->width();
    e.setPlainText(QString(98, QLatin1Char('\n')));  // 99 líneas
    QCOMPARE(margin(e)->width(), two);
    e.append(QStringLiteral("cien"));
    QVERIFY(margin(e)->width() > two);

    const int small = margin(e)->width();
    QFont f = e.font();
    f.setPointSizeF(f.pointSizeF() * 2);
    e.setFont(f);
    QVERIFY(margin(e)->width() > small);
}

void TestPlainText::hiddenInReadingColumn()
{
    FocusEditor e;
    e.resize(800, 300);
    e.show();
    e.setLineNumbersShown(true);
    e.setReadingColumnWidth(400);
    QVERIFY(!margin(e)->isVisible());
    QCOMPARE(e.viewport()->width(), 400);
    e.setReadingColumnWidth(0);
    QVERIFY(margin(e)->isVisible());
    QCOMPARE(margin(e)->geometry().right() + 1, e.viewport()->geometry().left());
}

void TestPlainText::wrappedLineIsNumberedOnce()
{
    FocusEditor e;
    e.resize(300, 600);
    e.setPlainText(QStringLiteral("uno\n") + QStringLiteral("palabra ").repeated(40)
                   + QStringLiteral("\ntres"));
    e.setLineNumbersShown(true);
    e.show();
    const auto rows = inkedRows(e);
    QCOMPARE(rows.size(), 3);
    // Cada número, a la altura de su línea; el tercero, detrás de todos los tramos.
    for (int i = 0; i < 3; ++i) {
        const QRect line = e.cursorRect(QTextCursor(e.document()->findBlockByNumber(i)));
        QVERIFY(rows[i].first >= line.top() - 1);
        QVERIFY(rows[i].second <= line.bottom() + 1);
    }
    QVERIFY(rows[2].first - rows[1].first > 3 * (rows[1].first - rows[0].first));
}

void TestPlainText::numbersFollowTheScroll()
{
    FocusEditor e;
    e.resize(300, 300);
    e.setPlainText(QStringLiteral("x\n").repeated(500));
    e.setLineNumbersShown(true);
    e.show();
    e.verticalScrollBar()->setValue(e.verticalScrollBar()->maximum() / 2);
    const QTextBlock first = e.cursorForPosition(QPoint(0, 0)).block();
    QVERIFY(first.blockNumber() > 100);
    const auto rows = inkedRows(e);
    QVERIFY(rows.size() > 5);
    const QRect second = e.cursorRect(QTextCursor(first.next()));
    QVERIFY(std::any_of(rows.cbegin(), rows.cend(), [&](const QPair<int, int> &r) {
        return r.first >= second.top() - 1 && r.second <= second.bottom() + 1;
    }));
}

void TestPlainText::wheelScrollsTheText()
{
    FocusEditor e;
    e.resize(300, 300);
    e.setPlainText(QStringLiteral("x\n").repeated(500));
    e.setLineNumbersShown(true);
    e.show();
    QWheelEvent wheel(QPointF(5, 5), margin(e)->mapToGlobal(QPointF(5, 5)), QPoint(),
                      QPoint(0, -240), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(margin(e), &wheel);
    QVERIFY(e.verticalScrollBar()->value() > 0);
}

void TestPlainText::onForCodeOffForProse()
{
    MainWindow w;
    w.show();
    const auto shown = [&w] {
        const QWidget *m = margin(*w.m_stack->split()->sourceEditor());
        return m && m->isVisible();
    };
    w.openPathInTab(write(QStringLiteral("a.json"), "{\n}\n"));
    QVERIFY(shown());
    QVERIFY(w.m_lineNumbersAction->isEnabled());
    QVERIFY(w.m_lineNumbersAction->isChecked());

    w.openPathInTab(write(QStringLiteral("a.txt"), "uno\ndos\n"));
    QVERIFY(!shown());
    QVERIFY(w.m_lineNumbersAction->isEnabled());
    QVERIFY(!w.m_lineNumbersAction->isChecked());

    w.openPathInTab(write(QStringLiteral("a.java"), "class A {}\n"));  // desconocido: código
    QVERIFY(shown());
}

void TestPlainText::eachKindRemembersItsChoice()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("b.txt"), "uno\n"));
    EditorStack *text = w.m_stack;
    w.openPathInTab(write(QStringLiteral("b.css"), "a {}\n"));
    EditorStack *css = w.m_stack;
    w.openPathInTab(write(QStringLiteral("b.json"), "{}\n"));

    w.m_lineNumbersAction->trigger();  // fuera en código: en todas sus pestañas
    QVERIFY(!AppSettings::lineNumbers(false));
    QVERIFY(margin(*css->split()->sourceEditor())->isHidden());

    // Cambiar de pestaña mueve la marca, pero no toca los ajustes.
    w.m_tabs->setCurrentWidget(text);
    w.m_lineNumbersAction->trigger();
    QVERIFY(AppSettings::lineNumbers(true));
    QVERIFY(margin(*text->split()->sourceEditor())->isVisible());
    w.m_tabs->setCurrentWidget(css);
    QVERIFY(!w.m_lineNumbersAction->isChecked());
    QVERIFY(AppSettings::lineNumbers(true));
    QVERIFY(!AppSettings::lineNumbers(false));
}

void TestPlainText::actionFollowsTheView()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("c.md"), "# uno\n\ndos\n"));
    QVERIFY(!w.m_lineNumbersAction->isEnabled());  // renderizado: nada que numerar
    w.m_sourceModeAction->trigger();
    QVERIFY(w.m_lineNumbersAction->isEnabled());
    w.m_sourceModeAction->trigger();
    QVERIFY(!w.m_lineNumbersAction->isEnabled());
    w.m_splitAction->trigger();
    QVERIFY(w.m_lineNumbersAction->isEnabled());
}

QTEST_MAIN(TestPlainText)
#include "tst_linenumbers.moc"
