#include <QtTest>
#include <QShortcut>

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDropEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QSettings>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QScrollBar>
#include <QTextTable>
#include <QToolBar>
#include <QToolButton>

#include "appsettings.h"
#include "distractionfreecontroller.h"
#include "findreplacebar.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "editorstack.h"
#include "filecontroller.h"
#include "literaltext.h"
#include "tabletoolbar.h"
#include "themecontroller.h"
#include "documentio.h"
#include "outline.h"
#include "outlinepanel.h"
#include "splitviewcontroller.h"
#include "tableedit.h"

// Pruebas de caracterización de la vista dividida y el modo fuente de
// MainWindow. Fijan el comportamiento observable (visibilidad de paneles, editor
// activo, contenido del documento y del panel de fuente, exclusividad de modos y
// volcado del fuente) ANTES de extraer la lógica a un colaborador, para que la
// refactorización pueda demostrar que no cambia la conducta. Las asertaciones
// son sobre estado observable, no sobre miembros concretos, para sobrevivir a la
// extracción. Es friend de MainWindow para disparar los toggles privados.
class TestSplitView : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();

    void startsInWysiwyg();
    void sourceModeShowsOnlySource();
    void sourceModePopulatesFromDocument();
    void splitViewShowsBothPanels();
    void splitAndSourceAreExclusive();
    void commitSourceUpdatesDocument();
    void syncSourceFromDocumentRefreshesPanel();
    void replacingReachesTheOtherPanel_data();
    void replacingReachesTheOtherPanel();
    void distractionFreeFollowsActiveTab();
    void distractionFreeSurvivesTabSwitch();
    void keyboardCyclesTabs();
    void outlineFocusToggleShortcut();
    void focusModeHasShortcut();
    void noConflictingShortcuts();
    void lineSpacingAppliesToBlocks();
    void lineColumnIndicatorTracksCursor();
    void frontMatterTypedInSource_data();
    void frontMatterTypedInSource();
    void frontMatterStaysInThePanel();
    void hardSpacesSurviveTheSource_data();
    void hardSpacesSurviveTheSource();
    void dropLeavesTheFocusInItsPanel_data();
    void dropLeavesTheFocusInItsPanel();
    void visualKeepsItsPlace_data();
    void visualKeepsItsPlace();
    void tableBarWithTheFocusInTheSource();
    void presentationChangesKeepTheSource();
    void undoReachesTheOtherPanel();
    void undoOfADumpRestoresTheDocument();
    void emptyFirstItemKeepsTheHistory();
    void headingActionsAfterTheSource();
    void escapeClosesTheSearchFirst();
    void hiddenFormatBarStaysHidden();

private:
    void open(MainWindow &w, const QString &markdown);
    QString saved(MainWindow &w);
    QTemporaryDir m_dir;
    // Markdown actual del documento WYSIWYG (serialización canónica, igual que
    // la que usa la propia ventana para volcar al panel de fuente).
    static QString docMarkdown(MainWindow &w);
};

void TestSplitView::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

void TestSplitView::cleanup()
{
    QSettings().clear();
}

QString TestSplitView::docMarkdown(MainWindow &w)
{
    return mdtable::documentMarkdown(w.m_stack->editor()->document());
}

void TestSplitView::startsInWysiwyg()
{
    MainWindow w;
    w.show();
    QVERIFY(w.m_stack->editor()->isVisible());
    QVERIFY(!w.m_stack->split()->sourceEditor()->isVisible());
    QCOMPARE(w.m_stack->activeEditor(), static_cast<QTextEdit *>(w.m_stack->editor()));
}

void TestSplitView::sourceModeShowsOnlySource()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    QVERIFY(!w.m_stack->editor()->isVisible());
    QVERIFY(w.m_stack->split()->sourceEditor()->isVisible());
    QCOMPARE(w.m_stack->activeEditor(), static_cast<QTextEdit *>(w.m_stack->split()->sourceEditor()));

    w.m_stack->split()->toggleSourceMode(false);
    QVERIFY(w.m_stack->editor()->isVisible());
    QVERIFY(!w.m_stack->split()->sourceEditor()->isVisible());
    QCOMPARE(w.m_stack->activeEditor(), static_cast<QTextEdit *>(w.m_stack->editor()));
}

void TestSplitView::sourceModePopulatesFromDocument()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("# Hola\n\nMundo\n"));
    const QString expected = docMarkdown(w);

    w.m_stack->split()->toggleSourceMode(true);
    QCOMPARE(w.m_stack->split()->sourceEditor()->toPlainText(), expected);
}

void TestSplitView::splitViewShowsBothPanels()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("texto\n"));
    const QString expected = docMarkdown(w);

    w.m_stack->split()->toggleSplitView(true);
    QVERIFY(w.m_stack->editor()->isVisible());
    QVERIFY(w.m_stack->split()->sourceEditor()->isVisible());
    QCOMPARE(w.m_stack->split()->sourceEditor()->toPlainText(), expected);

    w.m_stack->split()->toggleSplitView(false);
    QVERIFY(w.m_stack->editor()->isVisible());
    QVERIFY(!w.m_stack->split()->sourceEditor()->isVisible());
}

void TestSplitView::splitAndSourceAreExclusive()
{
    MainWindow w;
    w.show();

    w.m_stack->split()->toggleSourceMode(true);
    w.m_stack->split()->toggleSplitView(true);          // entrar en dividido debe sacar de fuente
    QVERIFY(w.m_stack->split()->splitMode());
    QVERIFY(!w.m_stack->split()->sourceMode());

    w.m_stack->split()->toggleSourceMode(true);         // entrar en fuente debe sacar de dividido
    QVERIFY(w.m_stack->split()->sourceMode());
    QVERIFY(!w.m_stack->split()->splitMode());
}

void TestSplitView::commitSourceUpdatesDocument()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    w.m_stack->split()->sourceEditor()->setPlainText(QStringLiteral("# Nuevo título\n"));

    w.m_stack->split()->commitSourceToDocument();
    QVERIFY(docMarkdown(w).contains(QStringLiteral("Nuevo título")));
}

void TestSplitView::syncSourceFromDocumentRefreshesPanel()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSplitView(true);

    // Cambia el documento WYSIWYG y fuerza la sincronización hacia el fuente.
    w.m_stack->editor()->setMarkdown(QStringLiteral("# Cambiado\n"));
    w.m_stack->split()->syncSourceFromDocument();
    QCOMPARE(w.m_stack->split()->sourceEditor()->toPlainText(), docMarkdown(w));
}

// El modo sin distracciones es de la ventana, pero opera sobre el editor de la
// pestaña activa. Al cambiar o cerrar pestañas debe reapuntarse: si no, aplica la
// columna sobre el editor de la pestaña anterior (que queda a todo el ancho) y, si
// esa pestaña se cerró, deja un puntero colgante que crashea al entrar al modo.
void TestSplitView::replacingReachesTheOtherPanel_data()
{
    QTest::addColumn<bool>("inSource");
    QTest::addColumn<int>("pause");
    QTest::newRow("en la fuente, tras una pausa") << true << 400;
    QTest::newRow("en la fuente, sin pausa") << true << 0;
    QTest::newRow("en el documento, tras una pausa") << false << 400;
    QTest::newRow("en el documento, sin pausa") << false << 0;
}

void TestSplitView::replacingReachesTheOtherPanel()
{
    // Al reemplazar, el foco está en la barra y no en el panel que cambia. Si el cambio no
    // llega al otro, lo siguiente que se escriba allí lo borra.
    QFETCH(bool, inSource);
    QFETCH(int, pause);
    MainWindow w;
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno dos uno\n"));
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    QTextEdit *replaced = inSource ? source : w.m_stack->editor();
    QTextEdit *other = inSource ? w.m_stack->editor() : source;
    replaced->setFocus();
    w.m_findBar->showReplace();
    w.m_findBar->findChild<QLineEdit *>(QStringLiteral("findEdit"))
        ->setText(QStringLiteral("uno"));
    w.m_findBar->findChild<QLineEdit *>(QStringLiteral("replaceEdit"))
        ->setText(QStringLiteral("tres"));
    for (QAction *a : w.m_findBar->actions())
        if (a->text() == QStringLiteral("Todo"))
            a->trigger();
    QCOMPARE(replaced->toPlainText().trimmed(), QStringLiteral("tres dos tres"));
    if (pause > 0)
        QTest::qWait(pause);
    other->setFocus();
    QTest::keyClicks(other, QStringLiteral("x"));
    QTest::qWait(400);
    QCOMPARE(docMarkdown(w).count(QStringLiteral("tres")), 2);
    QCOMPARE(source->toPlainText().count(QStringLiteral("tres")), 2);
}

void TestSplitView::distractionFreeFollowsActiveTab()
{
    MainWindow w;
    w.show();
    w.addTab();         // segunda pestaña (queda activa)
    w.closeTab(0);      // cierra la primera (con la que se construyó el controlador)
    // Procesa el deleteLater para liberar de verdad el EditorStack cerrado: así, si
    // el controlador siguiera apuntándolo, entrar al modo accedería a memoria libre.
    qApp->processEvents();
    qApp->sendPostedEvents(nullptr, QEvent::DeferredDelete);

    w.m_distraction->setActive(true);     // F11: no debe crashear
    QVERIFY(w.m_distraction->isActive());
    // La columna se aplicó al editor de la pestaña ACTIVA (sin marco al activarse).
    QCOMPARE(w.m_stack->editor()->frameShape(), QFrame::NoFrame);
    w.m_distraction->setActive(false);
    QCOMPARE(w.m_stack->editor()->frameShape(), QFrame::StyledPanel);
}

// El modo sin distracciones no se sale al cambiar de pestaña: se traslada al
// editor de la pestaña entrante (columna fuera del saliente, dentro del nuevo).
void TestSplitView::distractionFreeSurvivesTabSwitch()
{
    MainWindow w;
    w.show();
    EditorStack *first = w.m_stack;
    EditorStack *second = w.addTab();   // segunda pestaña, queda activa
    QVERIFY(second && first != second);

    w.m_distraction->setActive(true);   // entra al modo en la segunda
    QVERIFY(w.m_distraction->isActive());
    QCOMPARE(second->editor()->frameShape(), QFrame::NoFrame);  // columna aplicada

    w.m_tabs->setCurrentWidget(first);  // cambia de pestaña (dispara retarget)
    QVERIFY(w.m_distraction->isActive());                          // sigue en el modo
    QCOMPARE(first->editor()->frameShape(), QFrame::NoFrame);      // columna en la nueva
    QCOMPARE(second->editor()->frameShape(), QFrame::StyledPanel); // y fuera de la anterior

    w.m_distraction->setActive(false);
    QCOMPARE(first->editor()->frameShape(), QFrame::StyledPanel);
}

// Ctrl+AvPág/RePág y Ctrl+Tab rotan entre pestañas (con envoltura). Probamos la
// lógica de cycleTab, a la que despachan los atajos.
void TestSplitView::keyboardCyclesTabs()
{
    MainWindow w;
    w.show();
    w.addTab();
    w.addTab();
    QCOMPARE(w.m_tabs->count(), 3);

    w.m_tabs->setCurrentIndex(0);
    w.cycleTab(1);
    QCOMPARE(w.m_tabs->currentIndex(), 1);
    w.cycleTab(1);
    QCOMPARE(w.m_tabs->currentIndex(), 2);
    w.cycleTab(1);                              // envuelve al principio
    QCOMPARE(w.m_tabs->currentIndex(), 0);
    w.cycleTab(-1);                             // envuelve al final
    QCOMPARE(w.m_tabs->currentIndex(), 2);
}

// F6 alterna el foco esquema↔editor, mostrando el esquema si está oculto. Se
// envía la TECLA real (no se llama a toggleOutlineFocus): así el evento pasa por
// el mapa de atajos de Qt y la prueba detecta colisiones (un atajo ambiguo emite
// activatedAmbiguously y NO dispara, que es justo el fallo que tuvo Ctrl+Shift+O).
void TestSplitView::outlineFocusToggleShortcut()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("# Uno\n\nTexto\n\n# Dos\n"));
    w.activateWindow();
    w.m_outline->setVisible(false);
    w.m_stack->editor()->setFocus();
    QApplication::processEvents();
    QVERIFY(!w.m_outline->treeHasFocus());

    QTest::keyClick(w.m_stack->editor(), Qt::Key_F6);   // muestra y enfoca el esquema
    QApplication::processEvents();
    QVERIFY(!w.m_outline->isHidden());          // se mostró (isHidden refleja el hide explícito)
    QTRY_VERIFY(w.m_outline->treeHasFocus());   // y recibió el foco (vía el atajo real)

    QTest::keyClick(&w, Qt::Key_F6);            // devuelve el foco al editor
    QApplication::processEvents();
    QTRY_VERIFY(!w.m_outline->treeHasFocus());
}

// El «Modo foco» tiene atajo F12 y alterna (persistido en AppSettings).
void TestSplitView::focusModeHasShortcut()
{
    MainWindow w;
    w.show();
    QVERIFY(w.m_typewriterAction);
    QCOMPARE(w.m_typewriterAction->shortcut(), QKeySequence(Qt::Key_F12));
    QVERIFY(w.m_typewriterAction->isCheckable());

    const bool before = AppSettings::typewriterMode();
    w.m_typewriterAction->trigger();
    QCOMPARE(AppSettings::typewriterMode(), !before);
    w.m_typewriterAction->trigger();
    QCOMPARE(AppSettings::typewriterMode(), before);
}

// Guardia sistemática: ningún atajo de teclado debe estar asignado a dos sitios.
// Todos los atajos de la app son de ventana (QAction o QShortcut hijos de
// MainWindow), así que un duplicado = colisión real (Qt lo volvería ambiguo y no
// dispararía). Esto caza el fallo de Ctrl+Shift+O sin tener que probar cada tecla.
void TestSplitView::noConflictingShortcuts()
{
    MainWindow w;  // construir la ventana crea todas las acciones y QShortcut
    QHash<QString, QStringList> byKey;  // clave portable: QKeySequence::toString()

    for (QAction *a : w.findChildren<QAction *>())
        for (const QKeySequence &k : a->shortcuts())
            if (!k.isEmpty())
                byKey[k.toString()] << (a->text().isEmpty() ? QStringLiteral("(acción)")
                                                            : a->text());
    for (QShortcut *s : w.findChildren<QShortcut *>())
        if (!s->key().isEmpty())
            byKey[s->key().toString()] << QStringLiteral("QShortcut");

    // Lista blanca: teclas duplicadas a propósito porque sus QShortcut están
    // separados por contexto (solo uno activo a la vez), no en conflicto real.
    // - Esc: la barra de búsqueda (activa solo cuando es visible) y el modo sin
    //   distracciones (habilitado solo en ese modo).
    const QStringList allowed = {QKeySequence(Qt::Key_Escape).toString()};

    QStringList conflicts;
    for (auto it = byKey.cbegin(); it != byKey.cend(); ++it)
        if (it.value().size() > 1 && !allowed.contains(it.key()))
            conflicts << QStringLiteral("%1 → %2").arg(it.key(), it.value().join(QStringLiteral(", ")));
    if (!conflicts.isEmpty())
        qWarning("Atajos en conflicto:\n%s", qPrintable(conflicts.join(QLatin1Char('\n'))));
    QVERIFY2(conflicts.isEmpty(), "Hay atajos de teclado duplicados (ver el aviso)");
}

// El interlineado se aplica como altura proporcional a todos los bloques del
// editor WYSIWYG (presentación pura, no afecta al Markdown).
void TestSplitView::lineSpacingAppliesToBlocks()
{
    MainWindow w;
    w.show();
    w.m_stack->editor()->setMarkdown(QStringLiteral("# Uno\n\nUn párrafo.\n\n# Dos\n"));

    w.m_stack->setLineSpacing(150);
    for (QTextBlock b = w.m_stack->editor()->document()->begin();
         b != w.m_stack->editor()->document()->end(); b = b.next()) {
        QCOMPARE(b.blockFormat().lineHeightType(),
                 int(QTextBlockFormat::ProportionalHeight));
        QCOMPARE(b.blockFormat().lineHeight(), 150.0);
    }

    w.m_stack->setLineSpacing(100);  // sencillo de nuevo
    QCOMPARE(w.m_stack->editor()->document()->firstBlock().blockFormat().lineHeight(),
             100.0);
}

// El indicador Ln/Col sigue al cursor del editor activo (vía la señal cursorMoved,
// refactor R4: el WYSIWYG no propagaba cursorPositionChanged a la ventana).
void TestSplitView::lineColumnIndicatorTracksCursor()
{
    MainWindow w;
    w.show();
    w.m_lineColLabel->setVisible(true);  // updateLineColumn no trabaja si está oculto
    w.m_stack->editor()->setMarkdown(QStringLiteral("uno\n\ndos cuatro\n"));
    QApplication::processEvents();

    QTextEdit *ed = w.m_stack->editor();
    QTextCursor c(ed->document());
    c.movePosition(QTextCursor::Start);
    ed->setTextCursor(c);  // dispara cursorPositionChanged → cursorMoved
    QApplication::processEvents();
    QVERIFY(w.m_lineColLabel->text().contains(QStringLiteral("Ln 1")));
    QVERIFY(w.m_lineColLabel->text().contains(QStringLiteral("Col 1")));

    c.movePosition(QTextCursor::End);  // último bloque, tras «dos cuatro»
    ed->setTextCursor(c);
    QApplication::processEvents();
    // Se compara contra el propio cursor para no depender del recuento exacto de bloques.
    QVERIFY(w.m_lineColLabel->text().contains(
        QStringLiteral("Ln %1").arg(c.blockNumber() + 1)));
    QVERIFY(w.m_lineColLabel->text().contains(
        QStringLiteral("Col %1").arg(c.positionInBlock() + 1)));
    QVERIFY(c.blockNumber() + 1 >= 2);  // de verdad bajó a la 2ª línea/bloque
}

void TestSplitView::open(MainWindow &w, const QString &markdown)
{
    const QString path = m_dir.filePath(QStringLiteral("a.md"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(markdown.toUtf8());
    file.close();
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    w.openPathInTab(path);
}

QString TestSplitView::saved(MainWindow &w)
{
    if (!w.m_stack->file()->save())
        return QStringLiteral("(no se ha guardado)");
    QFile file(m_dir.filePath(QStringLiteral("a.md")));
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

void TestSplitView::frontMatterTypedInSource_data()
{
    QTest::addColumn<bool>("split");
    QTest::addColumn<int>("pause");
    QTest::newRow("fuente") << false << 0;
    QTest::newRow("dividida") << true << 0;
    QTest::newRow("dividida, con pausas") << true << 300;
}

void TestSplitView::frontMatterTypedInSource()
{
    // Se convertía en una raya y un encabezado: «- - -» y «## title: Mi informe lang: es».
    QFETCH(bool, split);
    QFETCH(int, pause);
    MainWindow w;
    open(w, QStringLiteral("# Hola\n"));
    SplitViewController *view = w.m_stack->split();
    if (split)
        view->toggleSplitView(true);
    else
        view->toggleSourceMode(true);
    QTextEdit *source = view->sourceEditor();
    source->setFocus();
    source->moveCursor(QTextCursor::Start);
    for (const char *line : {"---", "title: Mi informe", "---", ""}) {
        QTest::keyClicks(source, QString::fromLatin1(line));
        QTest::keyClick(source, Qt::Key_Return);
        QTest::qWait(pause);
    }
    // Lo que se añade después de haberlo reconocido también cuenta.
    source->moveCursor(QTextCursor::Start);
    source->moveCursor(QTextCursor::Down);
    QTest::keyClicks(source, QStringLiteral("lang: es"));
    QTest::keyClick(source, Qt::Key_Return);
    QTest::qWait(pause);
    const QString expected =
        QStringLiteral("---\nlang: es\ntitle: Mi informe\n---\n\n# Hola\n");
    QCOMPARE(w.m_stack->file()->draftText().trimmed(), expected.trimmed());
    QCOMPARE(saved(w), expected);
    QCOMPARE(w.m_stack->documentIo()->frontMatter(),
             QStringLiteral("---\nlang: es\ntitle: Mi informe\n---\n"));
    QVERIFY(!w.m_stack->documentIo()->isModified());

    // Y si se borra, deja de haberlo.
    source->setPlainText(QStringLiteral("# Hola\n"));
    QCOMPARE(saved(w), QStringLiteral("# Hola\n"));
}

void TestSplitView::frontMatterStaysInThePanel()
{
    MainWindow w;
    open(w, QStringLiteral("# Hola\n"));
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->setFocus();
    source->setPlainText(QStringLiteral("---\ntitle: T\n---\n\n# Hola\n"));
    w.m_stack->editor()->setFocus();
    w.m_stack->editor()->moveCursor(QTextCursor::End);
    QTest::keyClicks(w.m_stack->editor(), QStringLiteral(" x"));
    QTest::qWait(400);
    QCOMPARE(source->toPlainText(), QStringLiteral("---\ntitle: T\n---\n\n# Hola x\n\n"));
    QCOMPARE(saved(w), QStringLiteral("---\ntitle: T\n---\n\n# Hola x\n"));
}

void TestSplitView::hardSpacesSurviveTheSource_data()
{
    QTest::addColumn<int>("way");
    QTest::newRow("fuente") << 0;
    QTest::newRow("dividida") << 1;
    QTest::newRow("limpiar en la fuente") << 2;
}

void TestSplitView::hardSpacesSurviveTheSource()
{
    QFETCH(int, way);
    const QString text = QStringLiteral("Son 10\u00A0km y \u00AB\u00A0oui\u00A0\u00BB.\n\n* fin");
    MainWindow w;
    open(w, text + QLatin1Char('\n'));
    SplitViewController *view = w.m_stack->split();
    if (way == 1)
        view->toggleSplitView(true);
    else
        view->toggleSourceMode(true);
    QTextEdit *source = view->sourceEditor();
    source->setFocus();
    source->moveCursor(QTextCursor::End);
    QTest::keyClicks(source, QStringLiteral("x"));
    QCOMPARE(w.m_stack->file()->currentBody().count(QChar(QChar::Nbsp)), 3);
    if (way == 2)
        w.m_stack->cleanMarkdown();
    QCOMPARE(saved(w).count(QChar(QChar::Nbsp)), 3);
}

void TestSplitView::dropLeavesTheFocusInItsPanel_data()
{
    QTest::addColumn<bool>("intoSource");
    QTest::newRow("al código") << true;
    QTest::newRow("al visual") << false;
}

void TestSplitView::dropLeavesTheFocusInItsPanel()
{
    // Lo soltado en un panel sin foco lo borraba el otro, o hacía perder lo escrito en él.
    QFETCH(bool, intoSource);
    MainWindow w;
    open(w, QStringLiteral("uno dos\n"));
    SplitViewController *view = w.m_stack->split();
    view->toggleSplitView(true);
    QTextEdit *target = intoSource ? view->sourceEditor() : w.m_stack->editor();
    QTextEdit *other = intoSource ? w.m_stack->editor() : view->sourceEditor();
    other->setFocus();
    other->moveCursor(QTextCursor::End);
    if (!intoSource)
        other->moveCursor(QTextCursor::Up);  // por encima de la línea en blanco final
    other->moveCursor(QTextCursor::EndOfLine);
    QTest::keyClicks(other, QStringLiteral(" ANTES"));
    QCOMPARE(QApplication::focusWidget(), other);

    QMimeData data;
    data.setText(QStringLiteral("SOLTADO "));
    const QPoint at = target->cursorRect(QTextCursor(target->document())).center();
    QDropEvent drop(at, Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
    QDragEnterEvent enter(at, Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(target->viewport(), &enter);
    QApplication::sendEvent(target->viewport(), &drop);
    QCOMPARE(QApplication::focusWidget(), target);
    QTest::keyClicks(target, QStringLiteral("DESPUES "));
    QTest::qWait(400);
    for (const char *word : {"ANTES", "SOLTADO", "DESPUES"}) {
        QVERIFY2(docMarkdown(w).contains(QString::fromLatin1(word)), word);
        QVERIFY2(view->sourceEditor()->toPlainText().contains(QString::fromLatin1(word)), word);
    }
}

void TestSplitView::visualKeepsItsPlace_data()
{
    QTest::addColumn<bool>("split");
    QTest::addColumn<bool>("pause");
    QTest::newRow("dividida, sincronizada") << true << true;
    QTest::newRow("dividida, al salir") << true << false;
    QTest::newRow("fuente") << false << false;
}

void TestSplitView::visualKeepsItsPlace()
{
    QFETCH(bool, split);
    QFETCH(bool, pause);
    QString text;
    for (int i = 0; i < 200; ++i)
        text += QStringLiteral("parrafo %1\n\n").arg(i);
    MainWindow w;
    open(w, text);
    QTextEdit *visual = w.m_stack->editor();
    SplitViewController *view = w.m_stack->split();
    visual->setTextCursor(QTextCursor(visual->document()->findBlockByNumber(150)));
    visual->moveCursor(QTextCursor::EndOfBlock);
    visual->ensureCursorVisible();
    QVERIFY(visual->verticalScrollBar()->value() > 0);
    const int top = visual->cursorRect().top();
    const auto toggle = [&](bool on) {
        if (split)
            view->toggleSplitView(on);
        else
            view->toggleSourceMode(on);
    };
    toggle(true);
    QTextEdit *source = view->sourceEditor();
    source->setFocus();
    source->moveCursor(QTextCursor::Start);
    QTest::keyClicks(source, QStringLiteral("nuevo"));
    QTest::keyClick(source, Qt::Key_Return);
    QTest::keyClick(source, Qt::Key_Return);
    source->moveCursor(QTextCursor::End);
    QTest::keyClicks(source, QStringLiteral("final"));
    if (pause)
        QTest::qWait(400);
    toggle(false);
    QCOMPARE(visual->textCursor().block().text(), QStringLiteral("parrafo 150"));
    QVERIFY(visual->textCursor().atBlockEnd());
    QVERIFY(visual->viewport()->rect().intersects(visual->cursorRect()));
    QVERIFY(qAbs(visual->cursorRect().top() - top) <= 2);
}

void TestSplitView::tableBarWithTheFocusInTheSource()
{
    MainWindow w;
    open(w, QStringLiteral("|a|b|\n|-|-|\n|1|2|\n|3|4|\n"));
    SplitViewController *view = w.m_stack->split();
    view->toggleSplitView(true);
    QTextEdit *visual = w.m_stack->editor();
    auto *table = visual->document()->rootFrame()->childFrames().constFirst();
    visual->setTextCursor(qobject_cast<QTextTable *>(table)->cellAt(1, 0).firstCursorPosition());
    QTextEdit *source = view->sourceEditor();
    source->setFocus();
    source->moveCursor(QTextCursor::End);
    QTest::keyClicks(source, QStringLiteral("x"));  // sin volcar
    auto *bar = w.m_stack->findChild<TableToolbar *>();
    emit bar->operationRequested(TableToolbar::Op::RowDelete);
    source->setFocus();
    source->moveCursor(QTextCursor::End);
    QTest::keyClicks(source, QStringLiteral("fin"));
    QTest::qWait(400);
    for (const QString &text : {docMarkdown(w), source->toPlainText()}) {
        QVERIFY2(!text.contains(QLatin1Char('1')), qPrintable(text));
        QVERIFY(text.contains(QLatin1Char('3')));
        QVERIFY(text.contains(QStringLiteral("fin")));
    }

    // Y si el documento cambia por otra vía con el foco en el código, le llega.
    QTextCursor(visual->document()).insertText(QStringLiteral("otro"));
    QTest::qWait(400);
    QVERIFY(source->toPlainText().contains(QStringLiteral("otro")));
}

void TestSplitView::presentationChangesKeepTheSource()
{
    MainWindow w;
    open(w, QStringLiteral("uno\n"));
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->setFocus();
    source->moveCursor(QTextCursor::End);
    const QString typed = QStringLiteral("* a\n* b\n\n[ref]: http://e.com");
    source->insertPlainText(typed);
    QTest::qWait(400);
    w.m_findBar->showFind();  // el foco, fuera de los dos paneles
    w.m_stack->setLineSpacing(150);
    w.m_theme->applyTheme(mdtheme::ThemeId::Monokai);
    QTest::qWait(400);
    QVERIFY(source->toPlainText().endsWith(typed));
    QVERIFY(source->document()->isUndoAvailable());
}

void TestSplitView::undoReachesTheOtherPanel()
{
    MainWindow w;
    open(w, QStringLiteral("# Uno\n\n- a\n- b\n"));
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *visual = w.m_stack->editor();
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    const QString original = docMarkdown(w);
    visual->setFocus();
    visual->selectAll();
    QTest::keyClick(visual, Qt::Key_Delete);
    QTest::qWait(400);
    source->setFocus();
    QTest::keyClicks(source, QStringLiteral("a"));
    QTest::qWait(400);
    QVERIFY(!docMarkdown(w).contains(QStringLiteral("Uno")));

    // En el panel donde se escribió por último y en el otro se llega a lo borrado.
    source->undo();
    source->undo();
    QCOMPARE(source->toPlainText(), original);
    QTest::qWait(400);
    QCOMPARE(docMarkdown(w), original);
    visual->setFocus();
    for (int i = 0; i < 3; ++i)
        visual->undo();
    QCOMPARE(docMarkdown(w), original);
}

void TestSplitView::undoOfADumpRestoresTheDocument()
{
    const QString text = QStringLiteral(
        "# T\n\n> cita\n> - a\n>   - b\n\n|a|b|\n|:-:|-|\n|1|$x^2$|\n\n```c\nint x;\n```\n\n"
        "1. uno\n2. dos\n\n> [!NOTE]\n> aviso\n\n$$\\frac{a}{b}$$\n\nfin **n** `c`\n");
    MainWindow w;
    open(w, text);
    w.m_stack->split()->toggleSplitView(true);
    const QString original = docMarkdown(w);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->setFocus();
    source->moveCursor(QTextCursor::End);
    for (int i = 0; i < 3; ++i) {
        QTest::keyClicks(source, QStringLiteral("x"));
        QTest::qWait(350);
    }
    QVERIFY(docMarkdown(w) != original);
    for (int i = 0; i < 3; ++i)
        w.m_stack->editor()->undo();
    QCOMPARE(docMarkdown(w), original);
}

// Con el primer elemento sin texto, el volcado del panel de código vaciaba el historial.
void TestSplitView::emptyFirstItemKeepsTheHistory()
{
    MainWindow w;
    open(w, QStringLiteral("- uno\n- dos\n"));
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *visual = w.m_stack->editor();
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    const QString original = docMarkdown(w);
    visual->setFocus();
    QTest::keyClicks(visual, QStringLiteral("z"));
    QTest::qWait(400);
    source->setFocus();
    QTextCursor c = source->document()->find(QStringLiteral("zuno"));
    QVERIFY(!c.isNull());
    source->setTextCursor(c);
    QTest::keyClick(source, Qt::Key_Delete);
    QTest::qWait(400);
    QCOMPARE(visual->document()->blockCount(), 2);
    QVERIFY(visual->document()->begin().text().isEmpty());
    QVERIFY(visual->document()->begin().textList());
    visual->setFocus();
    visual->undo();
    visual->undo();
    QCOMPARE(docMarkdown(w), original);
}

void TestSplitView::headingActionsAfterTheSource()
{
    MainWindow w;
    open(w, QStringLiteral("# Titulo\n\ntexto\n"));
    const auto states = [&w] {
        QList<std::pair<bool, bool>> list;
        for (const QAction *a : w.findChildren<QAction *>())
            if (!a->text().isEmpty())
                list.append({a->isEnabled(), a->isChecked()});
        return list;
    };
    w.m_stack->refreshFormatActions();
    const auto before = states();
    w.m_stack->split()->toggleSourceMode(true);
    QVERIFY(states() != before);
    w.m_stack->split()->toggleSourceMode(false);
    QCOMPARE(states(), before);
}

void TestSplitView::escapeClosesTheSearchFirst()
{
    MainWindow w;
    open(w, QStringLiteral("uno\n"));
    w.m_distraction->setActive(true);
    w.m_findBar->showFind();
    auto *field = w.m_findBar->findChild<QLineEdit *>(QStringLiteral("findEdit"));
    field->setFocus();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    QTest::keyClick(field, Qt::Key_Escape);
    QVERIFY(w.m_findBar->isHidden());
    QVERIFY(w.m_distraction->isActive());
    QTest::keyClick(w.m_stack->editor(), Qt::Key_Escape);
    QVERIFY(!w.m_distraction->isActive());
}

void TestSplitView::hiddenFormatBarStaysHidden()
{
    MainWindow w;
    open(w, QStringLiteral("uno\n"));
    QToolBar *bar = w.m_formatToolBar;
    for (const bool hidden : {true, false}) {
        bar->setVisible(!hidden);
        w.m_distraction->setActive(true);
        QVERIFY(bar->isHidden());
        w.m_distraction->setActive(false);
        QCOMPARE(bar->isHidden(), hidden);
    }
}

QTEST_MAIN(TestSplitView)
#include "tst_splitview.moc"
