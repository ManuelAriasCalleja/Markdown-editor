#include <QtTest>

#include <algorithm>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QInputMethodEvent>
#include <QMessageBox>
#include <QSettings>
#include <QTabBar>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPointer>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextEdit>
#include <QTextTable>
#include <QTimer>

#include "appsettings.h"
#include "diagramcontroller.h"
#include "diagramdoc.h"
#include "documentio.h"
#include "editorstack.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "recoverymanager.h"
#include "splitviewcontroller.h"
#include "tablecontroller.h"
#include "tableedit.h"

// Pruebas de caracterización del ciclo de vida de las pestañas de MainWindow
// (addTab / setActiveStack / openPathInTab / closeTab / reopenClosedTab /
// cycleTab). Fijan el comportamiento OBSERVABLE —número de pestañas, cuál es el
// documento activo (m_stack), qué archivo tiene cada pestaña y la política de
// reutilización/cierre— para que futuros cambios en esa zona (históricamente
// propensa a errores de ciclo de vida) no la alteren sin querer.
//
// Es friend de MainWindow para tocar los métodos privados de pestañas. Todas las
// asertaciones son sobre estado observable, no sobre miembros concretos. Se evita
// con cuidado abrir diálogos modales (colgarían el test headless): los documentos
// se mantienen SIN modificar (así maybeSave no pregunta) y no se cargan rutas
// inexistentes (evita el QMessageBox de error de carga).
class TestTabLifecycle : public QObject
{
    Q_OBJECT

private slots:
    void undoingCellsThatAreSelected();
    void initTestCase();
    void cleanup();

    void typingDoesNotSaveEachTime();
    void hiddenTabLeavesTheActionsAlone();
    void spacingIsNotAnEdit();
    void formatActionsStayOffInTheSplitSource();

    void freshWindowHasOneUntitledTab();
    void addTabAppendsAndActivates();
    void openFileReusesEmptyUntitledTab();
    void openSecondFileOpensNewTabAndActivatesIt();
    void openAlreadyOpenFileSwitchesInsteadOfDuplicating();
    void switchingTabRepointsActiveStack();
    void closeTabRemovesItAndActivatesAnother();
    void closingLastTabResetsToUntitled();
    void closedFileTabCanBeReopened();
    void cycleTabWrapsAround();
    void tabBarHasCustomContextMenu();
    void everyTabIsAutosaved();
    void changingLanguageDiscardsTheDrafts();
    void whatIsWrittenInAPreviewDoesNotSplit();
    void languageChangeKeepsTheActiveTab();
    void emptiedWindowAsksOnlyWithSomethingWritten();
    void sessionSurvivesAnEmptyWindow();
    void sessionSurvivesALanguageChangeInAnEmptyWindow();
    void deletedFileCountsAsModified_data();
    void deletedFileCountsAsModified();
    void handoverAsksOnce();
    void sourceChangesMarkTheTab();
    void sourceUndoneUnmarksTheTab_data();
    void sourceUndoneUnmarksTheTab();
    void openingKeepsWhatIsInTheSource();
    void closingAnotherTabStaysInPlace();
    void tabClosedUnderItsMenu();
    void languageChangeWithoutDistractions();
    void closingATabRemembersTheCursor();
    void newDocumentsHaveTheLineSpacing();
    void lineAndColumnShownAtStart();
    void symlinkIsTheSameFile();
    void newTabFollowsTheWindow();
    void dialogKeepsWhatAnotherWindowSaved();
    void revertIsInThePalette();
    void ampersandsAreShown();
    void transformAndSortFromTheMenu();

private:
    QTemporaryDir m_dir;
    // Crea un .md con `body` en el directorio temporal y devuelve su ruta absoluta.
    QString writeDoc(const QString &name, const QString &body);
    static QString fileOf(EditorStack *s);
    // Pulsa `button` en cada aviso que se abra; `count`, cuántos han sido.
    static QTimer *answerAll(QObject *parent, QMessageBox::StandardButton button, int *count);
    static QAction *action(const MainWindow &w, const QString &text);
};

void TestTabLifecycle::initTestCase()
{
    // QSettings aislado (no toca la config real del usuario); se limpia en cleanup.
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QVERIFY(m_dir.isValid());
}

void TestTabLifecycle::cleanup()
{
    QSettings().clear();
}

QString TestTabLifecycle::writeDoc(const QString &name, const QString &body)
{
    const QString path = m_dir.filePath(name);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return {};
    f.write(body.toUtf8());
    f.close();
    return path;
}

QString TestTabLifecycle::fileOf(EditorStack *s)
{
    return s ? s->documentIo()->currentFile() : QString();
}

void TestTabLifecycle::freshWindowHasOneUntitledTab()
{
    MainWindow w;
    w.show();
    QCOMPARE(w.m_tabs->count(), 1);
    QVERIFY(w.m_stack != nullptr);
    QVERIFY(fileOf(w.m_stack).isEmpty());
    QVERIFY(!w.m_stack->documentIo()->isModified());
}

void TestTabLifecycle::addTabAppendsAndActivates()
{
    MainWindow w;
    w.show();
    EditorStack *first = w.m_stack;

    EditorStack *added = w.addTab();
    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(w.m_stack, added);          // la nueva pestaña queda activa
    QVERIFY(added != first);
    QVERIFY(fileOf(added).isEmpty());    // documento nuevo vacío
}

void TestTabLifecycle::openFileReusesEmptyUntitledTab()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("# A\n\nUno\n"));

    w.openPathInTab(a);
    // La pestaña inicial estaba vacía y sin cambios: se reutiliza, no se abre otra.
    QCOMPARE(w.m_tabs->count(), 1);
    QCOMPARE(fileOf(w.m_stack), a);
    QVERIFY(!w.m_stack->documentIo()->isModified());
}

void TestTabLifecycle::openSecondFileOpensNewTabAndActivatesIt()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("# A\n"));
    const QString b = writeDoc(QStringLiteral("b.md"), QStringLiteral("# B\n"));

    w.openPathInTab(a);   // reutiliza la pestaña vacía
    w.openPathInTab(b);   // la actual ya tiene archivo: pestaña nueva

    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(fileOf(w.stackAt(0)), a);
    QCOMPARE(fileOf(w.stackAt(1)), b);
    QCOMPARE(w.m_stack, w.stackAt(1));  // la recién abierta queda activa
}

void TestTabLifecycle::openAlreadyOpenFileSwitchesInsteadOfDuplicating()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("# A\n"));
    const QString b = writeDoc(QStringLiteral("b.md"), QStringLiteral("# B\n"));

    w.openPathInTab(a);
    w.openPathInTab(b);   // activa = b
    w.openPathInTab(a);   // ya abierto: debe SALTAR a su pestaña, no duplicar

    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(fileOf(w.m_stack), a);
}

void TestTabLifecycle::switchingTabRepointsActiveStack()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("# A\n"));
    const QString b = writeDoc(QStringLiteral("b.md"), QStringLiteral("# B\n"));

    w.openPathInTab(a);
    w.openPathInTab(b);
    QCOMPARE(fileOf(w.m_stack), b);

    w.m_tabs->setCurrentIndex(0);        // cambiar de pestaña dispara setActiveStack
    QCOMPARE(w.m_stack, w.stackAt(0));
    QCOMPARE(fileOf(w.m_stack), a);
    // El título de la ventana sigue al documento activo.
    QVERIFY(w.windowTitle().contains(QStringLiteral("a.md")));
}

void TestTabLifecycle::closeTabRemovesItAndActivatesAnother()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("# A\n"));
    const QString b = writeDoc(QStringLiteral("b.md"), QStringLiteral("# B\n"));

    w.openPathInTab(a);
    w.openPathInTab(b);
    QCOMPARE(w.m_tabs->count(), 2);

    w.closeTab(1);                       // cierra b (sin cambios: sin diálogo)
    QCOMPARE(w.m_tabs->count(), 1);
    QCOMPARE(fileOf(w.stackAt(0)), a);
    QCOMPARE(w.m_stack, w.stackAt(0));   // queda activa la que sobrevive
}

void TestTabLifecycle::closingLastTabResetsToUntitled()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("# A\n"));

    w.openPathInTab(a);
    QCOMPARE(w.m_tabs->count(), 1);

    w.closeTab(0);                       // última pestaña: no se elimina, se reinicia
    QCOMPARE(w.m_tabs->count(), 1);
    QVERIFY(fileOf(w.m_stack).isEmpty());
    QVERIFY(!w.m_stack->documentIo()->isModified());
}

void TestTabLifecycle::closedFileTabCanBeReopened()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("# A\n"));
    const QString b = writeDoc(QStringLiteral("b.md"), QStringLiteral("# B\n"));

    w.openPathInTab(a);
    w.openPathInTab(b);
    w.closeTab(1);                       // cierra b; su ruta se recuerda
    QCOMPARE(w.m_tabs->count(), 1);

    w.reopenClosedTab();                 // debe reabrir b
    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(fileOf(w.m_stack), b);
}

void TestTabLifecycle::cycleTabWrapsAround()
{
    MainWindow w;
    w.show();
    w.addTab();
    w.addTab();
    QCOMPARE(w.m_tabs->count(), 3);      // pestañas 0, 1, 2

    w.m_tabs->setCurrentIndex(0);
    w.cycleTab(-1);                      // hacia atrás desde la 0 -> envuelve a la 2
    QCOMPARE(w.m_tabs->currentIndex(), 2);
    w.cycleTab(1);                       // hacia delante desde la 2 -> envuelve a la 0
    QCOMPARE(w.m_tabs->currentIndex(), 0);
}

void TestTabLifecycle::tabBarHasCustomContextMenu()
{
    // El menú contextual de pestaña (abrir carpeta / copiar nombre / copiar ruta)
    // se sirve desde la propia QTabBar con política CustomContextMenu. Guarda la
    // integración: si se quitara el cableado, el clic derecho dejaría de ofrecerlo.
    MainWindow w;
    w.show();
    QCOMPARE(w.m_tabs->tabBar()->contextMenuPolicy(), Qt::CustomContextMenu);
}

// Solo guardaban su borrador las pestañas que había al arrancar.
void TestTabLifecycle::everyTabIsAutosaved()
{
    const auto autosaving = [](EditorStack *s) {
        const auto timers = s->file()->findChildren<QTimer *>(Qt::FindDirectChildrenOnly);
        return std::any_of(timers.begin(), timers.end(), [](const QTimer *t) {
            return t->isActive() && t->interval() == 5000;
        });
    };
    MainWindow w;
    w.show();
    QVERIFY(!autosaving(w.m_stack));  // aún no se ha decidido la sesión
    w.relaunchSession(QString());
    QVERIFY(autosaving(w.m_stack));
    QVERIFY(autosaving(w.addTab()));
    w.openPathInTab(writeDoc(QStringLiteral("auto.md"), QStringLiteral("# A\n")));
    QVERIFY(autosaving(w.m_stack));
}

// Lo descartado al cambiar de idioma se ofrecía recuperar en el arranque siguiente.
void TestTabLifecycle::changingLanguageDiscardsTheDrafts()
{
    AppSettings::setLanguage(QStringLiteral("es"));
    const qsizetype before = RecoveryManager::leftoverDrafts().size();
    MainWindow w;
    w.show();
    for (int i = 0; i < 2; ++i) {
        if (i > 0)
            w.addTab();
        w.m_stack->editor()->insertPlainText(QStringLiteral("trabajo"));
        w.m_stack->recovery()->saveDraft(QString(), QStringLiteral("trabajo"));
    }
    QCOMPARE(RecoveryManager::leftoverDrafts().size(), before + 2);
    QTimer discard;
    connect(&discard, &QTimer::timeout, this, [] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
            if (QAbstractButton *button = box->button(QMessageBox::Discard))
                button->click();
    });
    discard.start(20);
    w.setLanguage(QStringLiteral("fr"));
    QCOMPARE(RecoveryManager::leftoverDrafts().size(), before);
}

// Una tecla muerta, pegar por el menú y MAYÚSCULAS no pasan por las teclas del editor.
void TestTabLifecycle::whatIsWrittenInAPreviewDoesNotSplit()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = w.m_stack->editor();
    editor->setPlainText(QStringLiteral("fin"));
    const auto intoPreview = [editor] {
        editor->clear();
        QTextCursor c(editor->document());
        QTextBlockFormat format;
        format.setProperty(mddiagram::PreviewBlockProperty, true);
        c.setBlockFormat(format);
        QTextImageFormat image;
        image.setName(QLatin1String(mddiagram::kPreviewImageScheme) + QStringLiteral("x"));
        c.insertImage(image);
        editor->setTextCursor(c);
    };
    const auto saved = [editor] { return mdtable::documentMarkdown(editor->document()).trimmed(); };

    intoPreview();
    QInputMethodEvent composed;
    composed.setCommitString(QStringLiteral("Á"));
    QApplication::sendEvent(editor, &composed);
    QTest::keyClicks(editor, QStringLiteral("rbol"));
    QCOMPARE(saved(), QStringLiteral("Árbol"));

    intoPreview();
    QApplication::clipboard()->setText(QStringLiteral("pegado"));
    editor->paste();
    QTest::keyClicks(editor, QStringLiteral("zz"));
    QCOMPARE(saved(), QStringLiteral("pegadozz"));

    const auto trigger = [&w](const QString &text) {
        const QList<QAction *> actions = w.findChildren<QAction *>();
        for (QAction *action : actions)
            if (action->text() == text)
                action->trigger();
    };
    for (const char *action : {"Pegar como texto plano", "Pegar como Markdown"}) {
        intoPreview();
        QApplication::clipboard()->setText(QStringLiteral("uno\ndos"));
        trigger(QString::fromLatin1(action));
        QCOMPARE(editor->document()->begin().text(), QString(QChar(QChar::ObjectReplacementCharacter)));
        QCOMPARE(saved(), QStringLiteral("uno\n\ndos"));
    }
    intoPreview();
    w.m_stack->insertMarkdown(QStringLiteral("un *trozo*"));
    QCOMPARE(editor->document()->begin().text(), QString(QChar(QChar::ObjectReplacementCharacter)));
    QCOMPARE(saved(), QStringLiteral("un *trozo*"));

    intoPreview();
    trigger(QStringLiteral("MAYÚSCULAS"));
    QCOMPARE(saved(), QString());
    QVERIFY(mddiagram::isPreview(editor->document()->begin()));
    QVERIFY(editor->document()->begin().begin().fragment().charFormat().isImageFormat());
}

void TestTabLifecycle::languageChangeKeepsTheActiveTab()
{
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n"));
    MainWindow w;
    w.openPathInTab(a);
    w.openPathInTab(writeDoc(QStringLiteral("b.md"), QStringLiteral("b\n")));
    w.openPathInTab(writeDoc(QStringLiteral("c.md"), QStringLiteral("c\n")));
    w.openPathInTab(a);
    QSignalSpy spy(&w, &MainWindow::languageChangeRequested);
    w.setLanguage(QStringLiteral("de"));
    QCOMPARE(spy.count(), 1);
    MainWindow again;
    const QVariantList args = spy.first();
    again.relaunchSession(args.at(0).toString(), args.at(1).toStringList(), args.at(2).toBool());
    QCOMPARE(again.m_tabs->count(), 3);
    QCOMPARE(fileOf(again.m_stack), a);
}

// Con un documento sin título escrito en la vista de código, al irse el otro no se cierra.
void TestTabLifecycle::emptiedWindowAsksOnlyWithSomethingWritten()
{
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n"));
    for (const bool written : {true, false}) {
        MainWindow w;
        w.show();
        w.openPathInTab(a);
        EditorStack *other = w.addTab();
        if (written) {
            other->split()->toggleSourceMode(true);
            other->split()->sourceEditor()->insertPlainText(QStringLiteral("escrito"));
        }
        w.closeTabForPath(a);
        QTest::qWait(30);
        QCOMPARE(w.isVisible(), written);
    }
}

void TestTabLifecycle::sessionSurvivesAnEmptyWindow()
{
    const QStringList saved{QStringLiteral("/a.md"), QStringLiteral("/b.md")};
    AppSettings::setOpenFiles(saved);
    {
        MainWindow w;
        w.m_keepSessionIfEmpty = true;  // arrancó en blanco por haber otra
        w.show();
        QVERIFY(w.close());
    }
    QCOMPARE(AppSettings::openFiles(), saved);
    const QString path = writeDoc(QStringLiteral("c.md"), QStringLiteral("c\n"));
    MainWindow w;
    w.m_keepSessionIfEmpty = true;
    w.show();
    w.openPathInTab(path);
    QVERIFY(w.close());
    QCOMPARE(AppSettings::openFiles(), QStringList{path});
}

void TestTabLifecycle::sessionSurvivesALanguageChangeInAnEmptyWindow()
{
    const QStringList saved{writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n"))};
    AppSettings::setOpenFiles(saved);
    MainWindow w;
    w.m_keepSessionIfEmpty = true;
    QSignalSpy spy(&w, &MainWindow::languageChangeRequested);
    w.setLanguage(QStringLiteral("de"));
    QCOMPARE(AppSettings::openFiles(), saved);
    const QVariantList args = spy.first();
    MainWindow again;
    again.relaunchSession(args.at(0).toString(), args.at(1).toStringList(), args.at(2).toBool());
    again.show();
    QVERIFY(!again.hasOpenFile(saved.first()));  // esa sesión es de la otra ventana
    QVERIFY(again.close());
    QCOMPARE(AppSettings::openFiles(), saved);
}

QTimer *TestTabLifecycle::answerAll(QObject *parent, QMessageBox::StandardButton button, int *count)
{
    auto *timer = new QTimer(parent);
    connect(timer, &QTimer::timeout, parent, [button, count] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            ++*count;
            if (QAbstractButton *wanted = box->button(button))
                wanted->click();
            else
                box->reject();  // un aviso de error
        }
    });
    timer->start(10);
    return timer;
}

QAction *TestTabLifecycle::action(const MainWindow &w, const QString &text)
{
    for (QAction *a : w.findChildren<QAction *>())
        if (a->text().remove(QLatin1Char('&')) == text)
            return a;
    return nullptr;
}

void TestTabLifecycle::deletedFileCountsAsModified_data()
{
    QTest::addColumn<bool>("active");
    QTest::newRow("activa") << true;
    QTest::newRow("de fondo") << false;
}

// Otro programa borra un archivo abierto: lo que hay en la pestaña es la única copia.
void TestTabLifecycle::deletedFileCountsAsModified()
{
    QFETCH(bool, active);
    const QString a = writeDoc(QStringLiteral("gone.md"), QStringLiteral("único\n"));
    MainWindow w;
    w.show();
    w.openPathInTab(a);
    EditorStack *stack = w.m_stack;
    if (!active)
        w.addTab();
    QTest::qWait(30);
    w.statusBar()->clearMessage();
    QVERIFY(QFile::remove(a));
    QTRY_VERIFY_WITH_TIMEOUT(stack->documentIo()->isModified(), 5000);
    QCOMPARE(w.m_tabs->tabText(0), QStringLiteral("• gone.md"));
    const QString gone = QStringLiteral("El archivo se eliminó o movió en disco.");
    QCOMPARE(w.statusBar()->currentMessage() == gone, active);
    w.m_tabs->setCurrentIndex(0);
    QCOMPARE(w.statusBar()->currentMessage(), gone);
    QVERIFY(w.isWindowModified());

    // Si vuelve como estaba, no ha pasado nada; si trae otra cosa, se recarga sin preguntar.
    writeDoc(QStringLiteral("gone.md"), QStringLiteral("único\n"));
    QTRY_VERIFY_WITH_TIMEOUT(!stack->documentIo()->isModified(), 5000);
    QCOMPARE(w.m_tabs->tabText(0), QStringLiteral("gone.md"));
    QVERIFY(!w.isWindowModified());
    QVERIFY(QFile::remove(a));
    QTRY_VERIFY_WITH_TIMEOUT(stack->documentIo()->isModified(), 5000);
    writeDoc(QStringLiteral("gone.md"), QStringLiteral("otro\n"));
    QTRY_COMPARE_WITH_TIMEOUT(stack->editor()->toPlainText(), QStringLiteral("otro"), 5000);
    QVERIFY(!stack->documentIo()->isModified());

    // Y al cerrar se ofrece guardarlo.
    QVERIFY(QFile::remove(a));
    QTRY_VERIFY_WITH_TIMEOUT(stack->documentIo()->isModified(), 5000);
    int asked = 0;
    QObject guard;
    answerAll(&guard, QMessageBox::Save, &asked);
    w.closeTab(0);
    QCOMPARE(asked, 1);
    QVERIFY(QFile::exists(a));
}

// «Descartar» al pasar la pestaña a otra ventana, y otra vez la misma pregunta cuando la tenía.
void TestTabLifecycle::handoverAsksOnce()
{
    for (const bool editedAfter : {false, true}) {
        const QString a = writeDoc(QStringLiteral("hand.md"), QStringLiteral("texto\n"));
        MainWindow w;
        w.show();
        w.openPathInTab(a);
        EditorStack *stack = w.m_stack;
        w.addTab();
        stack->editor()->insertPlainText(QStringLiteral("XX"));
        int asked = 0;
        QObject guard;
        QTimer *answering = answerAll(&guard, QMessageBox::Discard, &asked);
        QVERIFY(stack->file()->maybeHandOver());
        QCOMPARE(asked, 1);
        if (editedAfter)
            stack->editor()->insertPlainText(QStringLiteral("YY"));
        delete answering;
        answerAll(&guard, QMessageBox::Cancel, &asked);
        w.closeTabForPath(a);
        QCOMPARE(asked, editedAfter ? 2 : 1);
        QCOMPARE(w.hasOpenFile(a), editedAfter);
        QFile file(a);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll().replace("\r\n", "\n"), QByteArray("texto\n"));
    }
}

void TestTabLifecycle::sourceChangesMarkTheTab()
{
    MainWindow w;
    w.show();
    w.openPathInTab(writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n")));
    w.openPathInTab(writeDoc(QStringLiteral("b.md"), QStringLiteral("b\n")));
    w.m_stack->split()->toggleSourceMode(true);
    QCOMPARE(w.m_tabs->tabText(1), QStringLiteral("b.md"));
    w.m_stack->split()->sourceEditor()->insertPlainText(QStringLiteral("x"));
    QCOMPARE(w.m_tabs->tabText(1), QStringLiteral("• b.md"));
    w.m_tabs->setCurrentIndex(0);
    QVERIFY(!w.isWindowModified());
    w.m_tabs->setCurrentIndex(1);
    QVERIFY(w.isWindowModified());
}

void TestTabLifecycle::sourceUndoneUnmarksTheTab_data()
{
    QTest::addColumn<bool>("split");
    QTest::newRow("código") << false;
    QTest::newRow("dividida") << true;
}

void TestTabLifecycle::sourceUndoneUnmarksTheTab()
{
    QFETCH(bool, split);
    MainWindow w;
    w.show();
    w.openPathInTab(writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n")));
    SplitViewController *view = w.m_stack->split();
    if (split)
        view->toggleSplitView(true);
    else
        view->toggleSourceMode(true);
    QTextEdit *source = view->sourceEditor();
    source->setFocus();
    const auto commit = [&] {
        if (split) {
            QTRY_VERIFY(!view->isSourceDirty());
        } else {
            view->toggleSourceMode(false);
        }
    };
    source->insertPlainText(QStringLiteral("x"));
    commit();
    QCOMPARE(w.m_tabs->tabText(0), QStringLiteral("• a.md"));
    QVERIFY(w.isWindowModified());
    if (!split)
        view->toggleSourceMode(true);
    source->moveCursor(QTextCursor::Start);
    source->textCursor().deleteChar();
    QCOMPARE(w.m_tabs->tabText(0), QStringLiteral("• a.md"));
    commit();
    QCOMPARE(w.m_tabs->tabText(0), QStringLiteral("a.md"));
    QVERIFY(!w.isWindowModified());

    // Recargar del disco con algo escrito y sin volcar.
    if (!split)
        view->toggleSourceMode(true);
    source->insertPlainText(QStringLiteral("x"));
    QVERIFY(w.isWindowModified());
    w.reloadFromDisk();
    QCOMPARE(source->toPlainText().trimmed(), QStringLiteral("a"));
    QCOMPARE(w.m_tabs->tabText(0), QStringLiteral("a.md"));
    QVERIFY(!w.isWindowModified());
}

void TestTabLifecycle::openingKeepsWhatIsInTheSource()
{
    MainWindow w;
    w.show();
    w.m_stack->split()->toggleSourceMode(true);
    w.m_stack->split()->sourceEditor()->insertPlainText(QStringLiteral("notas"));
    int asked = 0;
    QObject guard;
    answerAll(&guard, QMessageBox::Cancel, &asked);
    const QString b = writeDoc(QStringLiteral("b.md"), QStringLiteral("b\n"));
    w.openPathInTab(b);
    QCOMPARE(asked, 0);
    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(fileOf(w.m_stack), b);
    QCOMPARE(w.stackAt(0)->split()->sourceEditor()->toPlainText(), QStringLiteral("notas"));
}

void TestTabLifecycle::closingAnotherTabStaysInPlace()
{
    QStringList paths;
    MainWindow w;
    w.show();
    for (const char *name : {"a.md", "b.md", "c.md", "d.md"}) {
        paths << writeDoc(QString::fromLatin1(name), QStringLiteral("x\n"));
        w.openPathInTab(paths.last());
    }
    w.closeTabForPath(paths.at(0));
    QCOMPARE(fileOf(w.m_stack), paths.at(3));
    emit w.m_tabs->tabCloseRequested(0);
    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(fileOf(w.m_stack), paths.at(3));
    // Con cambios se enseña mientras se pregunta, y luego se vuelve.
    w.stackAt(0)->editor()->insertPlainText(QStringLiteral("y"));
    int asked = 0;
    QObject guard;
    answerAll(&guard, QMessageBox::Discard, &asked);
    w.closeTab(0);
    QCOMPARE(asked, 1);
    QCOMPARE(fileOf(w.m_stack), paths.at(3));
    // Lo mismo si lo que se abre falla.
    w.openPathInTab(paths.at(0));
    w.openPathInTab(paths.at(1));
    w.m_tabs->setCurrentIndex(0);
    w.openPathInTab(m_dir.filePath(QStringLiteral("no-existe.md")));
    QCOMPARE(w.m_tabs->count(), 3);
    QCOMPARE(w.m_tabs->currentIndex(), 0);
}

// El menú de una pestaña que pasa a otra ventana mientras está abierto.
void TestTabLifecycle::tabClosedUnderItsMenu()
{
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n"));
    MainWindow w;
    w.show();
    w.openPathInTab(a);
    w.openPathInTab(writeDoc(QStringLiteral("b.md"), QStringLiteral("b\n")));
    bool chosen = false;
    QTimer::singleShot(50, &w, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        QVERIFY(menu);
        const QPointer<EditorStack> stack = w.stackAt(0);
        w.closeTabForPath(a);
        delete stack;  // lo que hace su deleteLater en cuanto puede
        QAction *last = menu->actions().constLast();
        QCOMPARE(last->text(), QStringLiteral("Abrir en una nueva ventana"));
        connect(last, &QAction::triggered, &w, [&chosen] { chosen = true; });
        menu->setActiveAction(last);
        QTest::keyClick(menu, Qt::Key_Return);
    });
    emit w.m_tabs->tabBar()->customContextMenuRequested(
        w.m_tabs->tabBar()->tabRect(0).center());
    QVERIFY(chosen);
    QCOMPARE(w.m_tabs->count(), 1);
}

void TestTabLifecycle::languageChangeWithoutDistractions()
{
    {
        MainWindow w;
        w.show();
        QVERIFY(!w.m_formatToolBar->isHidden());
        w.m_distractionAction->setChecked(true);
        QVERIFY(w.m_formatToolBar->isHidden());
        w.setLanguage(QStringLiteral("de"));
    }
    MainWindow again;
    again.show();
    QVERIFY(!again.m_formatToolBar->isHidden());
}

void TestTabLifecycle::closingATabRemembersTheCursor()
{
    const QString a = writeDoc(QStringLiteral("a.md"), QStringLiteral("uno dos tres\n"));
    MainWindow w;
    w.show();
    w.openPathInTab(writeDoc(QStringLiteral("b.md"), QStringLiteral("b\n")));
    w.openPathInTab(a);
    QCOMPARE(w.m_stack->editor()->textCursor().position(), 0);
    for (const int position : {7, 0}) {
        QTextCursor c = w.m_stack->editor()->textCursor();
        c.setPosition(position);
        w.m_stack->editor()->setTextCursor(c);
        w.closeTab(1);
        w.reopenClosedTab();
        QCOMPARE(fileOf(w.m_stack), a);
        QCOMPARE(w.m_stack->editor()->textCursor().position(), position);
    }
}

void TestTabLifecycle::newDocumentsHaveTheLineSpacing()
{
    AppSettings::setLineSpacing(200);
    MainWindow w;
    w.show();
    const auto spacing = [&w] {
        w.m_stack->editor()->insertPlainText(QStringLiteral("hola"));
        return w.m_stack->editor()->document()->firstBlock().blockFormat().lineHeight();
    };
    QVERIFY(!w.m_stack->editor()->document()->isUndoAvailable());
    QCOMPARE(spacing(), 200.0);
    w.openPathInTab(writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n")));
    w.m_tabs->setCurrentIndex(0);
    int asked = 0;
    QObject guard;
    answerAll(&guard, QMessageBox::Discard, &asked);
    w.closeTab(0);
    w.closeTab(0);  // la última: queda un documento nuevo
    QCOMPARE(w.m_tabs->count(), 1);
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QCOMPARE(spacing(), 200.0);
}

void TestTabLifecycle::lineAndColumnShownAtStart()
{
    AppSettings::setShowLineColumn(true);
    AppSettings::setWelcomeShown(true);  // ya no es el primer arranque: documento vacío
    MainWindow w;
    w.show();
    w.startSession(QString());
    QVERIFY(w.m_lineColLabel->isVisible());
    QCOMPARE(w.m_lineColLabel->text(), QStringLiteral("Ln 1, Col 1"));
}

void TestTabLifecycle::symlinkIsTheSameFile()
{
    const QString a = writeDoc(QStringLiteral("real.md"), QStringLiteral("a\n"));
    const QString link = m_dir.filePath(QStringLiteral("enlace.md"));
    if (!QFile::link(a, link) || !QFileInfo(link).isSymLink()
        || QFileInfo(link).canonicalFilePath() != QFileInfo(a).canonicalFilePath())
        QSKIP("Aquí no se pueden crear enlaces simbólicos");
    MainWindow w;
    w.show();
    w.openPathInTab(a);
    w.addTab();
    w.openPathInTab(link);
    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(fileOf(w.m_stack), a);
    QVERIFY(w.hasOpenFile(link));
    w.closeTabForPath(link);
    QVERIFY(!w.hasOpenFile(a));
}

// Otra ventana cambia los ajustes: las pestañas de esta siguen siendo iguales entre sí.
void TestTabLifecycle::newTabFollowsTheWindow()
{
    MainWindow w;
    w.show();
    AppSettings::setCurrentLineHighlight(!w.m_currentLineAction->isChecked());
    AppSettings::setLineSpacing(200);
    AppSettings::setDiagramPreview(!w.m_diagramAction->isChecked());
    EditorStack *first = w.stackAt(0);
    EditorStack *added = w.addTab();
    QCOMPARE(added->m_currentLineHighlight, first->m_currentLineHighlight);
    QCOMPARE(added->m_lineSpacing, first->m_lineSpacing);
    QCOMPARE(added->diagrams()->isEnabled(), first->diagrams()->isEnabled());
    // Y abrirla no le quita a la otra lo que ha elegido.
    QCOMPARE(AppSettings::lineSpacing(), 200);
    QCOMPARE(AppSettings::diagramPreview(), !w.m_diagramAction->isChecked());
}

void TestTabLifecycle::dialogKeepsWhatAnotherWindowSaved()
{
    MainWindow w;
    w.show();
    const auto accept = [](const std::function<void()> &meanwhile) {
        QTimer::singleShot(30, qApp, [meanwhile] {
            meanwhile();
            if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
                dialog->accept();
        });
    };
    AppSettings::setSnippets({{QStringLiteral("uno"), QStringLiteral("1")}});
    emit w.m_snippetsMenu->aboutToShow();
    QCOMPARE(w.m_snippetsMenu->actions().constFirst()->text(), QStringLiteral("uno"));
    accept([] { AppSettings::setSnippets({{QStringLiteral("uno"), QStringLiteral("1")},
                                          {QStringLiteral("dos"), QStringLiteral("2")}}); });
    w.m_snippetsMenu->actions().constLast()->trigger();
    QCOMPARE(AppSettings::snippets().size(), 2);

    const mdusertemplate::UserTemplate mine{QStringLiteral("mía"), QStringLiteral("m"),
                                            mdtemplate::Category::Personal};
    accept([mine] { AppSettings::setUserTemplates({mine}); });
    w.manageTemplates();
    QCOMPARE(AppSettings::userTemplates().size(), 1);
}

void TestTabLifecycle::revertIsInThePalette()
{
    MainWindow w;
    w.show();
    w.openPathInTab(writeDoc(QStringLiteral("a.md"), QStringLiteral("a\n")));
    const auto offered = [&w] {
        bool found = false;
        QTimer::singleShot(30, &w, [&found] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            auto *list = dialog->findChild<QListWidget *>();
            found = !list->findItems(QStringLiteral("Revertir a lo guardado"), Qt::MatchContains)
                         .isEmpty();
            dialog->reject();
        });
        w.commandPalette();
        return found;
    };
    QVERIFY(!offered());
    w.m_stack->editor()->insertPlainText(QStringLiteral("x"));
    QVERIFY(offered());
}

void TestTabLifecycle::ampersandsAreShown()
{
    AppSettings::setSnippets({{QStringLiteral("R&D"), QStringLiteral("x")}});
    AppSettings::setUserTemplates({{QStringLiteral("P&L"), QStringLiteral("x"),
                                    mdtemplate::Category::Personal}});
    MainWindow w;
    w.show();
    w.openPathInTab(writeDoc(QStringLiteral("I&D.md"), QStringLiteral("a\n")));
    QCOMPARE(w.m_tabs->tabText(0), QStringLiteral("I&&D.md"));
    QStringList texts;
    for (const QAction *a : w.findChildren<QAction *>())
        texts << a->text();
    for (const char *text : {"R&&D", "P&&L", "I&&D.md"})
        QVERIFY2(texts.contains(QString::fromLatin1(text)), text);
}

void TestTabLifecycle::transformAndSortFromTheMenu()
{
    MainWindow w;
    w.show();
    const QString a = writeDoc(QStringLiteral("t.md"),
                               QStringLiteral("- [x] c **n**\n- [ ] [a](http://x.y)\n- [ ] b $x^2$\n"));
    w.openPathInTab(a);
    QTextEdit *editor = w.m_stack->editor();
    const auto saved = [editor] { return mdtable::documentMarkdown(editor->document()).trimmed(); };
    const QString before = saved();
    editor->selectAll();
    action(w, QStringLiteral("Ordenar líneas"))->trigger();
    QCOMPARE(saved(), QStringLiteral("- [ ] [a](http://x.y)\n- [ ] b $x^2$\n- [x] c **n**"));
    action(w, QStringLiteral("MAYÚSCULAS"))->trigger();  // sigue seleccionado
    QCOMPARE(saved(), QStringLiteral("- [ ] [A](http://x.y)\n- [ ] B $x^2$\n- [x] C **N**"));
    w.stepHistory(false);
    w.stepHistory(false);
    QCOMPARE(saved(), before);

    // Sin selección, la palabra del cursor, que se queda donde estaba.
    QTextCursor c = editor->textCursor();
    c.setPosition(0);
    editor->setTextCursor(c);
    action(w, QStringLiteral("MAYÚSCULAS"))->trigger();
    QCOMPARE(saved(), QStringLiteral("- [x] C **n**\n- [ ] [a](http://x.y)\n- [ ] b $x^2$"));
    QCOMPARE(editor->textCursor().position(), 0);
    QVERIFY(!editor->textCursor().hasSelection());
}

// Comparar con lo guardado es escribir el documento entero: en uno grande no puede ser a cada tecla.
void TestTabLifecycle::typingDoesNotSaveEachTime()
{
    QString text;
    for (int i = 0; i < 500; ++i)
        text += QStringLiteral("una linea cualquiera %1\n\n").arg(i);
    MainWindow w;
    w.show();
    w.openPathInTab(writeDoc(QStringLiteral("grande.md"), text));
    QVERIFY(!w.isWindowModified());
    QTest::qWait(300);
    QSignalSpy compared(w.m_stack, &EditorStack::windowModifiedChanged);
    QTest::keyClicks(w.m_stack->editor(), QStringLiteral("hola hola"));
    QCOMPARE(compared.size(), 0);
    QTRY_VERIFY(w.isWindowModified());
    QVERIFY(w.m_tabs->tabText(w.m_tabs->currentIndex()).startsWith(QStringLiteral("• ")));
    QCOMPARE(compared.size(), 1);
    // Y deshacer hasta lo guardado vuelve a dejarlo limpio.
    while (w.m_stack->editor()->document()->isUndoAvailable())
        w.m_stack->editor()->undo();
    QTRY_VERIFY(!w.isWindowModified());
    QVERIFY(!w.m_tabs->tabText(w.m_tabs->currentIndex()).startsWith(QStringLiteral("• ")));
    // Aunque no se haya dicho aún, cerrar sí lo sabe.
    QTest::keyClicks(w.m_stack->editor(), QStringLiteral("x"));
    QVERIFY(w.m_stack->hasChanges());
}

void TestTabLifecycle::hiddenTabLeavesTheActionsAlone()
{
    MainWindow w;
    w.show();
    EditorStack *hidden = w.m_stack;
    hidden->setBodyMarkdown(QStringLiteral("# uno\n\ndos\n"));
    w.addTab();
    w.m_stack->setBodyMarkdown(QStringLiteral("|a|b|\n|---|---|\n|1|2|\n"));
    w.m_stack->editor()->setTextCursor(
        w.m_stack->editor()->document()->find(QStringLiteral("1")));
    const auto states = [&w] {
        QList<bool> out;
        for (const QAction *action : w.findChildren<QAction *>())
            if (action != w.m_backAction)
                out << action->isEnabled() << action->isChecked();
        return out;
    };
    const QList<bool> before = states();
    QVERIFY(std::any_of(w.m_tableActions.cbegin(), w.m_tableActions.cend(),
                        [](const QAction *action) { return action->isEnabled(); }));
    hidden->editor()->moveCursor(QTextCursor::End);
    hidden->editor()->moveCursor(QTextCursor::Start);
    QCOMPARE(states(), before);
    // Al volver a ella, son las suyas.
    w.m_tabs->setCurrentWidget(hidden);
    QVERIFY(std::none_of(w.m_tableActions.cbegin(), w.m_tableActions.cend(),
                         [](const QAction *action) { return action->isEnabled(); }));
}

void TestTabLifecycle::spacingIsNotAnEdit()
{
    MainWindow w;
    w.show();
    FocusEditor *ed = w.m_stack->editor();
    QTextDocument *doc = ed->document();
    w.m_stack->setBodyMarkdown(QStringLiteral("uno\n\ndos\n"));
    const auto allSpaced = [doc](qreal spacing) {
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
            if (b.blockFormat().lineHeight() != spacing)
                return false;
        return true;
    };
    const qreal height = doc->size().height();
    QTest::keyClicks(ed, QStringLiteral("q"));
    w.m_stack->setLineSpacing(200);
    QVERIFY(doc->size().height() > height * 1.3);
    ed->undo();
    QCOMPARE(doc->toPlainText(), QStringLiteral("uno\ndos"));
    QVERIFY(allSpaced(200));
    // Con algo que rehacer, tampoco lo impide.
    w.m_stack->setLineSpacing(150);
    QVERIFY(doc->isRedoAvailable());
    ed->redo();
    QCOMPARE(doc->toPlainText(), QStringLiteral("uno\ndosq"));
    QVERIFY(allSpaced(150));
    // Y lo que entra después, por donde sea, es como el resto.
    ed->moveCursor(QTextCursor::End);
    ed->insertHtml(QStringLiteral("<p>a</p><ul><li>b</li></ul><table><tr><td>c</td></tr></table>"));
    QVERIFY(allSpaced(150));
}

void TestTabLifecycle::formatActionsStayOffInTheSplitSource()
{
    MainWindow w;
    w.show();
    w.activateWindow();
    w.openPathInTab(writeDoc(QStringLiteral("d.md"), QStringLiteral("uno\n\ndos\n\ntres\n")));
    w.m_stack->split()->toggleSplitView(true);
    QTextEdit *source = w.m_stack->split()->sourceEditor();
    source->setFocus();
    QTRY_VERIFY(source->hasFocus());
    QAction *bold = nullptr;
    for (QAction *action : w.findChildren<QAction *>())
        if (action->shortcuts().contains(QKeySequence(Qt::CTRL | Qt::Key_B)))
            bold = action;
    QVERIFY(bold);
    QVERIFY(!bold->isEnabled());
    QTest::keyClicks(source, QStringLiteral("X"));
    QTest::qWait(400);  // lo que tarda en pasar al otro panel
    QVERIFY(w.m_stack->editor()->toPlainText().startsWith(QLatin1Char('X')));
    QVERIFY(!bold->isEnabled());
}

// A mitad de deshacer, el recuento de palabras pedía el texto de unas celdas que ya no estaban.
void TestTabLifecycle::undoingCellsThatAreSelected()
{
    for (const bool column : {true, false})
        for (const bool backwards : {true, false}) {
            MainWindow w;
            w.show();
            auto *stack = w.findChild<EditorStack *>();
            FocusEditor *ed = stack->editor();
            stack->setBodyMarkdown(QStringLiteral("| a | b |\n|---|---|\n| x | y |\n| z | t |"));
            ed->setTextCursor(ed->document()->find(QStringLiteral("x")));
            column ? stack->table()->insertColumn(false) : stack->table()->insertRow(false);
            const QTextTable *table = ed->textCursor().currentTable();
            QVERIFY(table);
            const QTextTableCell from = column ? table->cellAt(0, 0) : table->cellAt(1, 0);
            const QTextTableCell to = column ? table->cellAt(0, 1) : table->cellAt(2, 1);
            QTextCursor c = (backwards ? to : from).firstCursorPosition();
            c.setPosition((backwards ? from : to).lastCursorPosition().position(), QTextCursor::KeepAnchor);
            ed->setTextCursor(c);
            QTest::keyClick(ed, Qt::Key_Z, Qt::ControlModifier);
            QCOMPARE(mdtable::documentMarkdown(ed->document()).count(QLatin1Char('|')), 12);
            QCoreApplication::processEvents();  // y el recuento se pone al día después
        }
}

QTEST_MAIN(TestTabLifecycle)
#include "tst_tablifecycle.moc"
