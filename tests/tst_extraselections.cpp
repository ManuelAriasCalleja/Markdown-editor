#include <QtTest>

#include <QElapsedTimer>
#include <QApplication>
#include <QCoreApplication>
#include <QImage>
#include <QLineEdit>
#include <QScrollBar>
#include <QSettings>
#include <QTextCursor>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextTable>
#include <QToolButton>

#include "editorstack.h"
#include "find.h"
#include "findreplacebar.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "splitviewcontroller.h"
#include "tabletoolbar.h"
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
    void manyMatchesDoNotSlowEditsDown();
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

    // Modo foco: centrado y atenuado.
    void clickInFocusModeSelectsNothing();
    void focusModeCentersTheLastLine();
    void focusModeStaysCentered();
    void focusModeKeepsTheCellClear();

    // Las tablas y su barra, con el tema.
    void tablesHaveAGridOfTheTheme();
    void tableIconsFollowTheTheme();

private:
    // Píxeles de `ed` de ese color exacto (los del texto, suavizado, no lo son).
    static int pixels(QTextEdit *ed, const QColor &color);
    // Abre la barra y teclea el término, como el usuario.
    static void search(MainWindow &w, const QString &term);
    static const mdtheme::SearchColors &searchColors(const MainWindow &w);
    // Un documento de `count` párrafos, con el modo foco puesto.
    static FocusEditor *longDocument(MainWindow &w, int count);
    static int distanceToCenter(const QTextEdit *ed)
    {
        return qAbs(ed->cursorRect().center().y() - ed->viewport()->height() / 2);
    }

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

void TestExtraSelections::manyMatchesDoNotSlowEditsDown()
{
    // El documento recoloca en cada edición todos los cursores que ha llegado a tener: con uno
    // por coincidencia, las mismas sustituciones tardaban decenas de veces más.
    const auto edits = [](bool searched) {
        MainWindow w;
        QTextEdit *ed = w.m_stack->editor();
        ed->setPlainText(QStringLiteral("a b\n").repeated(10000));
        if (searched) {
            w.m_stack->setSearchMatches(mdfind::findAll(ed->document()->toRawText(),
                                                        QStringLiteral("a"), false, false, false));
            w.m_stack->setSearchMatches({});
        }
        QElapsedTimer timer;
        timer.start();
        QTextCursor group(ed->document());
        group.beginEditBlock();
        for (int i = 9999; i >= 0; --i) {
            QTextCursor c(ed->document());
            c.setPosition(i * 4);
            c.setPosition(i * 4 + 1, QTextCursor::KeepAnchor);
            c.insertText(QStringLiteral("e"));
        }
        const qint64 spent = timer.nsecsElapsed();
        group.endEditBlock();
        return spent;
    };
    const qint64 plain = edits(false);
    const qint64 searched = edits(true);
    QVERIFY2(searched < 5 * plain,
             qPrintable(QStringLiteral("%1 %2").arg(plain).arg(searched)));
}

FocusEditor *TestExtraSelections::longDocument(MainWindow &w, int count)
{
    w.resize(800, 600);
    w.show();
    FocusEditor *ed = w.m_stack->editor();
    QString md;
    for (int i = 0; i < count; ++i)
        md += QStringLiteral("linea %1\n\n").arg(i);
    ed->setMarkdown(md);
    w.m_stack->setTypewriterMode(true);
    QCoreApplication::processEvents();
    return ed;
}

void TestExtraSelections::clickInFocusModeSelectsNothing()
{
    MainWindow w;
    FocusEditor *ed = longDocument(w, 80);
    placeCursorInBlock(ed, 30);
    const QPoint at(20, ed->viewport()->height() - 40);
    const int block = ed->cursorForPosition(at).blockNumber();
    QVERIFY(block > 30);
    // Un clic de verdad, con el ratón moviéndose un píxel antes de soltar.
    QTest::mousePress(ed->viewport(), Qt::LeftButton, {}, at);
    QMouseEvent move(QEvent::MouseMove, at + QPoint(0, 1), ed->viewport()->mapToGlobal(at + QPoint(0, 1)),
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(ed->viewport(), &move);
    QTest::mouseRelease(ed->viewport(), Qt::LeftButton, {}, at + QPoint(0, 1));
    QVERIFY(!ed->textCursor().hasSelection());
    QCOMPARE(ed->textCursor().blockNumber(), block);
    // Se centra, pero cuando ya no puede ser un doble clic.
    QVERIFY(distanceToCenter(ed) > 50);
    QTRY_VERIFY(distanceToCenter(ed) < 20);

    const int other = ed->cursorForPosition(at).blockNumber();
    QTest::mouseClick(ed->viewport(), Qt::LeftButton, {}, at);
    QTest::mouseDClick(ed->viewport(), Qt::LeftButton, {}, at);
    QCOMPARE(ed->textCursor().blockNumber(), other);
    QCOMPARE(ed->textCursor().selectedText(), QStringLiteral("linea"));
}

void TestExtraSelections::focusModeCentersTheLastLine()
{
    MainWindow w;
    FocusEditor *ed = longDocument(w, 80);
    ed->moveCursor(QTextCursor::End);
    for (int i = 0; i < 3; ++i) {
        QTest::keyClick(ed, Qt::Key_Return);
        QTest::keyClicks(ed, QStringLiteral("x"));
        QVERIFY2(distanceToCenter(ed) < 20, qPrintable(QString::number(distanceToCenter(ed))));
    }
    // También en uno que cabe entero pero pasa de la mitad.
    FocusEditor *code = w.m_stack->split()->sourceEditor();
    w.m_stack->split()->toggleSourceMode(true);
    code->clear();
    while (code->document()->size().height() < code->viewport()->height() * 0.8)
        QTest::keyClick(code, Qt::Key_Return);
    QVERIFY(distanceToCenter(code) < 20);
    w.m_stack->split()->toggleSourceMode(false);

    // Al quitarlo, el recorrido vuelve a acabar con el texto.
    ed->moveCursor(QTextCursor::End);
    w.m_stack->setTypewriterMode(false);
    QCOMPARE(ed->verticalScrollBar()->maximum(),
             qMax(0, qRound(ed->document()->size().height()) - ed->viewport()->height()));
}

void TestExtraSelections::focusModeStaysCentered()
{
    MainWindow w;
    FocusEditor *ed = longDocument(w, 200);
    placeCursorInBlock(ed, 100);
    QVERIFY(distanceToCenter(ed) < 20);
    w.resize(800, 900);
    QCoreApplication::processEvents();
    QVERIFY(distanceToCenter(ed) < 20);
    for (int i = 0; i < 8; ++i)
        w.zoomInText();
    QCoreApplication::processEvents();
    QVERIFY(distanceToCenter(ed) < 30);
}

void TestExtraSelections::focusModeKeepsTheCellClear()
{
    MainWindow w;
    w.resize(800, 600);
    w.show();
    w.m_theme->applyTheme(mdtheme::ThemeId::HighContrast);
    QCoreApplication::processEvents();
    FocusEditor *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("HHH\n\n|a|b|c|\n|---|---|---|\n|d|HHHH|f|\n|g|h|i|\n\nHHH\n"));
    QFont font = ed->font();
    font.setStyleStrategy(QFont::NoAntialias);  // para que haya píxeles de blanco puro
    ed->setFont(font);
    QTextCursor cell = ed->document()->find(QStringLiteral("HHHH"));
    cell.setPosition(cell.selectionStart());
    ed->setTextCursor(cell);
    w.m_stack->setTypewriterMode(true);
    ed->setCursorWidth(0);

    const QTextTable *table = cell.currentTable();
    QRect rect = ed->cursorRect(table->cellAt(1, 1).firstCursorPosition());
    rect.setRight(ed->cursorRect(table->cellAt(1, 1).lastCursorPosition()).right());
    const QImage image = ed->viewport()->grab().toImage();
    // Nítida la celda del cursor, y nada más: el borde de este tema también es blanco, así que se
    // mira cada texto por dentro.
    const auto white = [&](const QRect &area) {
        int count = 0;
        for (int y = area.top(); y <= area.bottom(); ++y)
            for (int x = area.left(); x <= area.right(); ++x)
                count += image.pixelColor(x, y) == QColor(Qt::white);
        return count;
    };
    QVERIFY(white(rect) > 0);
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column) {
            if (row == 1 && column == 1)
                continue;
            QRect other = ed->cursorRect(table->cellAt(row, column).firstCursorPosition());
            other.setRight(ed->cursorRect(table->cellAt(row, column).lastCursorPosition()).right());
            QCOMPARE(white(other), 0);
        }
    for (const QTextBlock &block : {ed->document()->begin(), ed->document()->lastBlock()}) {
        QRect outside = ed->cursorRect(QTextCursor(block));
        outside.setWidth(60);
        QCOMPARE(white(outside), 0);
    }
}

void TestExtraSelections::tablesHaveAGridOfTheTheme()
{
    MainWindow w;
    w.show();
    w.m_theme->applyTheme(mdtheme::ThemeId::Light);
    FocusEditor *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("|a|b|\n|---|---|\n|1|2|\n"));
    for (const mdtheme::ThemeId id : {mdtheme::ThemeId::Light, mdtheme::ThemeId::HighContrast,
                                      mdtheme::ThemeId::SolarizedDark}) {
        w.m_theme->applyTheme(id);
        QCoreApplication::processEvents();
        const QColor border = QApplication::palette().color(QPalette::Mid);
        const QImage image = ed->viewport()->grab().toImage();
        const QTextTable *table = qobject_cast<QTextTable *>(
            ed->document()->rootFrame()->childFrames().constFirst());
        QVERIFY(table);
        // Un trazo de un píxel a cada lado de cada celda, y no dos.
        const QRect first = ed->cursorRect(table->cellAt(0, 0).firstCursorPosition());
        QList<int> columns;
        for (int x = 0; x < image.width(); ++x)
            if (image.pixelColor(x, first.top()) == border)
                columns << x;
        QCOMPARE(columns.size(), 3);
        QVERIFY(columns.at(1) - columns.at(0) > 5);
        QVERIFY(columns.at(2) - columns.at(1) > 5);
    }
}

void TestExtraSelections::tableIconsFollowTheTheme()
{
    MainWindow w;
    w.show();
    w.m_theme->applyTheme(mdtheme::ThemeId::Light);
    FocusEditor *ed = w.m_stack->editor();
    ed->setMarkdown(QStringLiteral("|a|b|\n|---|---|\n|1|2|\n"));
    ed->setTextCursor(ed->document()->find(QStringLiteral("1")));
    const auto *button = w.m_stack->findChild<TableToolbar *>()->findChild<QToolButton *>();
    QVERIFY(button->isVisible());
    const auto darkest = [button] {
        const QImage image = button->icon().pixmap(32).toImage();
        int lightness = 255;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (image.pixelColor(x, y).alpha() > 150)
                    lightness = qMin(lightness, image.pixelColor(x, y).lightness());
        return lightness;
    };
    QVERIFY(darkest() < 100);
    w.m_theme->applyTheme(mdtheme::ThemeId::Dark);
    QVERIFY(darkest() > 150);
}

QTEST_MAIN(TestExtraSelections)
#include "tst_extraselections.moc"
