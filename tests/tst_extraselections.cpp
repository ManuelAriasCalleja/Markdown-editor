#include <QtTest>

#include <QApplication>
#include <QCoreApplication>
#include <QImage>
#include <QLineEdit>
#include <QScrollBar>
#include <QSettings>
#include <QTextCursor>
#include <QTextEdit>

#include "editorstack.h"
#include "find.h"
#include "findreplacebar.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"
#include "themecontroller.h"
#include "themespec.h"

// Caracterización del compositor de QTextEdit::extraSelections (R1) y de sus
// capas (#12 línea actual, #13 coincidencias). Fija la conducta OBSERVABLE
// —qué selecciones hay en el editor según el estado— para que la refactorización
// del único dueño de setExtraSelections no cambie el comportamiento y para que
// las capas coexistan. Es friend de MainWindow para tocar el stack activo.
class TestExtraSelections : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();

    // R1: el modo foco atenúa fuera del párrafo del cursor.
    void focusModeAddsSelections();
    void focusModeOffClearsSelections();

    // #12: resaltado de la línea actual (capa independiente que coexiste con el foco).
    void currentLineAddsFullWidthSelection();
    void currentLineCoexistsWithFocus();
    void currentLineOffClears();

    // #13: capa de coincidencias de búsqueda (coexiste con las demás).
    void searchMatchesAddSelections();
    void searchMatchesCoexistWithLineAndFocus();
    void searchMatchesClearOnEmpty();

    // Colores de la búsqueda, mirando lo que se pinta de verdad.
    void searchColorsAreVisible_data();
    void searchColorsAreVisible();
    void searchColorsFollowTheTheme();
    void lineAndDimmingFollowTheTheme();
    void matchesDoNotStopFocusDimming();
    void selectionColorsComeBackWhenTheSearchEnds();
    void currentMatchSurvivesTheReadingColumn();
    void matchesFollowEdits();
    void onlyVisibleMatchesArePainted();
    void splitViewHighlightsThePanelSearched();
    void sourceModeHighlightsTheSource();

private:
    // Píxeles de `ed` de ese color exacto (los del texto, suavizado, no lo son).
    static int pixels(QTextEdit *ed, const QColor &color);
    // Abre la barra y teclea el término, como el usuario.
    static void search(MainWindow &w, const QString &term);
    static const mdtheme::SearchColors &searchColors(const MainWindow &w);

    // ¿Hay alguna ExtraSelection con FullWidthSelection (la de la línea actual)?
    static bool hasFullWidth(const QList<QTextEdit::ExtraSelection> &sels);
    // Coloca el cursor del editor WYSIWYG en el bloque `n` (0-based).
    static void placeCursorInBlock(QTextEdit *ed, int n);
};

void TestExtraSelections::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

void TestExtraSelections::cleanup()
{
    QSettings().clear();
}

void TestExtraSelections::placeCursorInBlock(QTextEdit *ed, int n)
{
    QTextCursor c = ed->textCursor();
    c.movePosition(QTextCursor::Start);
    for (int i = 0; i < n; ++i)
        c.movePosition(QTextCursor::NextBlock);
    ed->setTextCursor(c);
}

void TestExtraSelections::focusModeAddsSelections()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos\n\ntres\n"));
    placeCursorInBlock(w.m_stack->editor(), 1);  // párrafo del medio

    w.m_stack->setTypewriterMode(true);
    // Con el cursor en el párrafo del medio hay texto que atenuar antes y después.
    QVERIFY(!w.m_stack->editor()->extraSelections().isEmpty());
}

void TestExtraSelections::focusModeOffClearsSelections()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos\n\ntres\n"));
    placeCursorInBlock(w.m_stack->editor(), 1);

    w.m_stack->setTypewriterMode(true);
    QVERIFY(!w.m_stack->editor()->extraSelections().isEmpty());
    w.m_stack->setTypewriterMode(false);
    QVERIFY(w.m_stack->editor()->extraSelections().isEmpty());
}

bool TestExtraSelections::hasFullWidth(const QList<QTextEdit::ExtraSelection> &sels)
{
    for (const QTextEdit::ExtraSelection &s : sels)
        if (s.format.boolProperty(QTextFormat::FullWidthSelection))
            return true;
    return false;
}

void TestExtraSelections::currentLineAddsFullWidthSelection()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos\n\ntres\n"));
    placeCursorInBlock(w.m_stack->editor(), 1);

    QVERIFY(!hasFullWidth(w.m_stack->editor()->extraSelections()));  // apagado por defecto
    w.m_stack->setCurrentLineHighlight(true);
    QVERIFY(hasFullWidth(w.m_stack->editor()->extraSelections()));
}

void TestExtraSelections::currentLineCoexistsWithFocus()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos\n\ntres\n"));
    placeCursorInBlock(w.m_stack->editor(), 1);

    // Las dos capas activas a la vez: debe haber la de línea (FullWidth) Y las de
    // atenuación del foco (varias), sin que una borre a la otra (esto es lo que R1
    // garantiza).
    w.m_stack->setCurrentLineHighlight(true);
    w.m_stack->setTypewriterMode(true);
    const QList<QTextEdit::ExtraSelection> sels = w.m_stack->editor()->extraSelections();
    QVERIFY(hasFullWidth(sels));       // capa de línea actual
    QVERIFY(sels.size() >= 2);         // + al menos un tramo de atenuación
}

void TestExtraSelections::currentLineOffClears()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos\n\ntres\n"));
    placeCursorInBlock(w.m_stack->editor(), 1);

    w.m_stack->setCurrentLineHighlight(true);
    QVERIFY(hasFullWidth(w.m_stack->editor()->extraSelections()));
    w.m_stack->setCurrentLineHighlight(false);
    QVERIFY(!hasFullWidth(w.m_stack->editor()->extraSelections()));
}

void TestExtraSelections::searchMatchesAddSelections()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno dos uno\n"));
    placeCursorInBlock(w.m_stack->editor(), 0);

    QCOMPARE(w.m_stack->editor()->extraSelections().size(), 0);
    w.m_stack->setSearchMatches({{0, 3}, {8, 3}});  // las dos apariciones de "uno"
    QCOMPARE(w.m_stack->editor()->extraSelections().size(), 2);
}

void TestExtraSelections::searchMatchesCoexistWithLineAndFocus()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos uno\n\ntres\n"));
    placeCursorInBlock(w.m_stack->editor(), 1);

    w.m_stack->setCurrentLineHighlight(true);
    w.m_stack->setTypewriterMode(true);
    w.m_stack->setSearchMatches({{0, 3}});
    const QList<QTextEdit::ExtraSelection> sels = w.m_stack->editor()->extraSelections();
    // Las tres capas a la vez: línea actual (FullWidth) + coincidencia + atenuación.
    QVERIFY(hasFullWidth(sels));
    QVERIFY(sels.size() >= 3);
}

void TestExtraSelections::searchMatchesClearOnEmpty()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno dos uno\n"));

    w.m_stack->setSearchMatches({{0, 3}});
    QVERIFY(!w.m_stack->editor()->extraSelections().isEmpty());
    w.m_stack->setSearchMatches({});
    QVERIFY(w.m_stack->editor()->extraSelections().isEmpty());
}

int TestExtraSelections::pixels(QTextEdit *ed, const QColor &color)
{
    const QImage image = ed->viewport()->grab().toImage().convertToFormat(QImage::Format_RGB32);
    int count = 0;
    const QRgb wanted = color.rgb();
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x)
            count += line[x] == wanted;
    }
    return count;
}

void TestExtraSelections::search(MainWindow &w, const QString &term)
{
    w.m_findBar->showFind();
    w.m_findBar->findChild<QLineEdit *>(QStringLiteral("findEdit"))->setText(term);
}

const mdtheme::SearchColors &TestExtraSelections::searchColors(const MainWindow &w)
{
    return mdtheme::specFor(w.m_theme->currentTheme()).search;
}

void TestExtraSelections::searchColorsAreVisible_data()
{
    QTest::addColumn<int>("theme");
    for (const mdtheme::ThemeSpec &t : mdtheme::allThemes())
        QTest::newRow(qPrintable(t.key)) << int(t.id);
}

void TestExtraSelections::searchColorsAreVisible()
{
    QFETCH(int, theme);
    MainWindow w;
    w.show();
    w.m_theme->applyTheme(mdtheme::ThemeId(theme));
    QCoreApplication::processEvents();  // la paleta llega al editor con los eventos
    QTextEdit *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("uno dos [uno](http://e.com) `uno`\n"));
    const mdtheme::SearchColors &colors = searchColors(w);
    // No tienen por qué ser cero: en Alto contraste el enlace es de ese mismo amarillo.
    const int matchBefore = pixels(ed, colors.match);
    const int currentBefore = pixels(ed, colors.current);

    search(w, QStringLiteral("uno"));
    QCOMPARE(ed->textCursor().selectionStart(), 0);  // la primera, sin pulsar nada más
    const int match = pixels(ed, colors.match) - matchBefore;
    const int current = pixels(ed, colors.current) - currentBefore;
    QVERIFY(match > 50);
    QVERIFY(current > 50);
    QVERIFY(match > current);  // dos frente a una
    // En el enlace también manda la tinta de la coincidencia, no la suya.
    for (const QTextEdit::ExtraSelection &s : ed->extraSelections())
        QCOMPARE(s.format.foreground().color(), colors.matchText);
}

void TestExtraSelections::searchColorsFollowTheTheme()
{
    MainWindow w;
    w.show();
    w.m_theme->applyTheme(mdtheme::ThemeId::Light);
    QTextEdit *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("uno dos uno\n"));
    search(w, QStringLiteral("uno"));
    const mdtheme::SearchColors before = searchColors(w);
    w.m_theme->applyTheme(mdtheme::ThemeId::Monokai);
    const mdtheme::SearchColors after = searchColors(w);
    QCOMPARE(pixels(ed, before.match) + pixels(ed, before.current), 0);
    QVERIFY(pixels(ed, after.match) > 0);
    QVERIFY(pixels(ed, after.current) > 0);
}

void TestExtraSelections::lineAndDimmingFollowTheTheme()
{
    MainWindow w;
    w.show();
    w.m_theme->applyTheme(mdtheme::ThemeId::Light);
    QCoreApplication::processEvents();
    QTextEdit *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("uno\n\ndos\n"));
    placeCursorInBlock(ed, 0);
    w.m_stack->setCurrentLineHighlight(true);
    w.m_stack->setTypewriterMode(true);
    w.m_theme->applyTheme(mdtheme::ThemeId::HighContrast);
    QCoreApplication::processEvents();
    const auto colors = [ed] {
        QList<QBrush> brushes;
        for (const QTextEdit::ExtraSelection &s : ed->extraSelections())
            brushes << s.format.background() << s.format.foreground();
        return brushes;
    };
    const QList<QBrush> afterTheme = colors();
    placeCursorInBlock(ed, 1);  // al mover el cursor se recalculan
    placeCursorInBlock(ed, 0);
    QCOMPARE(afterTheme, colors());
}

void TestExtraSelections::matchesDoNotStopFocusDimming()
{
    MainWindow w;
    w.show();
    w.m_theme->applyTheme(mdtheme::ThemeId::HighContrast);  // negro y blanco: atenuado, gris
    QCoreApplication::processEvents();  // la paleta llega al editor con los eventos
    QTextEdit *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("uno\n\nHHHH uno HHHH\n"));
    QFont font = ed->font();
    font.setStyleStrategy(QFont::NoAntialias);  // para que haya píxeles de blanco puro
    ed->setFont(font);
    placeCursorInBlock(ed, 0);
    w.m_stack->setTypewriterMode(true);
    QCOMPARE(pixels(ed, searchColors(w).match), 0);
    // La línea del cursor es blanca; el resto del blanco solo saldría sin atenuar.
    const int white = pixels(ed, Qt::white);
    QVERIFY(white > 0);
    w.m_stack->setSearchMatches({{9, 3}});
    QVERIFY(pixels(ed, searchColors(w).match) > 0);
    QCOMPARE(pixels(ed, Qt::white), white);
}

void TestExtraSelections::selectionColorsComeBackWhenTheSearchEnds()
{
    MainWindow w;
    w.show();
    QTextEdit *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("uno dos uno\n"));
    const QColor normal = ed->palette().color(QPalette::Highlight);
    search(w, QStringLiteral("uno"));
    QCOMPARE(ed->palette().color(QPalette::Highlight), searchColors(w).current);

    // Otra selección cualquiera no es una coincidencia, aunque la búsqueda siga ahí.
    ed->selectAll();
    QCOMPARE(ed->palette().color(QPalette::Highlight), normal);

    w.m_findBar->findAgain();
    QCOMPARE(ed->palette().color(QPalette::Highlight), searchColors(w).current);
    w.m_stack->setSearchMatches({});
    QCOMPARE(ed->palette().color(QPalette::Highlight), normal);
}

void TestExtraSelections::currentMatchSurvivesTheReadingColumn()
{
    // La columna del modo sin distracciones también pone una paleta propia al editor.
    MainWindow w;
    w.show();
    FocusEditor *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("uno dos uno\n"));
    search(w, QStringLiteral("uno"));
    ed->setReadingColumnWidth(300);
    QCOMPARE(ed->palette().color(QPalette::Highlight), searchColors(w).current);
    QCOMPARE(ed->palette().color(QPalette::Window), QColor(Qt::black));
    w.m_stack->setSearchMatches({});
    QCOMPARE(ed->palette().color(QPalette::Highlight),
             qApp->palette().color(QPalette::Highlight));
    QCOMPARE(ed->palette().color(QPalette::Window), QColor(Qt::black));
    ed->setReadingColumnWidth(0);
}

void TestExtraSelections::matchesFollowEdits()
{
    MainWindow w;
    w.show();
    QTextEdit *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("a uno\n"));
    w.m_stack->setSearchMatches({{2, 3}});
    placeCursorInBlock(ed, 0);
    QTest::keyClicks(ed, QStringLiteral("xyz"));
    QCOMPARE(ed->extraSelections().size(), 1);
    QCOMPARE(ed->extraSelections().constFirst().cursor.selectedText(), QStringLiteral("uno"));
}

void TestExtraSelections::onlyVisibleMatchesArePainted()
{
    // En una sola línea larguísima, como la de un JSON compactado: Qt recorre todas las
    // marcas en cada línea que pinta.
    MainWindow w;
    w.resize(600, 400);
    w.show();
    QTextEdit *ed = w.m_stack->editor();
    ed->setPlainText(QStringLiteral("uno dos ").repeated(2000));
    search(w, QStringLiteral("uno"));
    QCoreApplication::processEvents();
    const QColor match = searchColors(w).match;
    QVERIFY(ed->extraSelections().size() < 1000);

    // Y al desplazar aparecen las que asoman, a saltos o poco a poco.
    QScrollBar *bar = ed->verticalScrollBar();
    QVERIFY(bar->maximum() > 5 * bar->pageStep());
    for (const int at : {bar->maximum() / 2, bar->maximum(), 0}) {
        bar->setValue(at);
        const int there = pixels(ed, match);
        for (int i = 0; i < 6; ++i)
            bar->setValue(bar->value() + (at == bar->maximum() ? -1 : 1) * bar->pageStep() / 2);
        const int after = pixels(ed, match);
        // Pantallas llenas del mismo texto: casi los mismos píxeles en cualquier sitio.
        QVERIFY2(there > 1000, qPrintable(QString::number(there)));
        QVERIFY2(qAbs(after - there) < there / 5,
                 qPrintable(QStringLiteral("%1 %2").arg(there).arg(after)));
    }

    // Una ventana más alta deja ver más.
    const int before = pixels(ed, match);
    w.resize(600, 1500);
    QCoreApplication::processEvents();
    QVERIFY(pixels(ed, match) > 2 * before);
}

void TestExtraSelections::splitViewHighlightsThePanelSearched()
{
    MainWindow w;
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    w.m_stack->editor()->setMarkdown(QStringLiteral("# uno\n\ndos uno\n"));
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->setFocus();
    search(w, QStringLiteral("uno"));  // el foco pasa a la barra
    QVERIFY(w.m_stack->editor()->extraSelections().isEmpty());
    QCOMPARE(source->extraSelections().size(), 2);
    for (const QTextEdit::ExtraSelection &s : source->extraSelections())
        QCOMPARE(s.cursor.selectedText(), QStringLiteral("uno"));
}

void TestExtraSelections::sourceModeHighlightsTheSource()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("# uno\n\ndos uno\n"));
    search(w, QStringLiteral("uno"));
    w.m_stack->split()->toggleSourceMode(true);  // con la barra abierta
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    QVERIFY(w.m_stack->editor()->extraSelections().isEmpty());
    QCOMPARE(source->extraSelections().size(), 2);
    QCOMPARE(source->extraSelections().constFirst().cursor.selectedText(),
             QStringLiteral("uno"));
}

QTEST_MAIN(TestExtraSelections)
#include "tst_extraselections.moc"
