#include <QtTest>
#include <QClipboard>
#include <QMimeData>

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QMessageBox>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextLayout>
#include <QTimer>

#include "appsettings.h"
#include "documentio.h"
#include "editorstack.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "literaltext.h"
#include "mainwindow.h"
#include "recoverymanager.h"
#include "spellchecker.h"
#include "splitviewcontroller.h"

// Documentos de texto plano en la ventana real: que no pasen por Markdown en ninguna
// ruta (guardar, borrador, recarga, órdenes de línea) y que convivan con pestañas
// Markdown sin dejarles el estado cambiado.
class TestPlainText : public QObject
{
    Q_OBJECT

private slots:
    void pastedLinesStayApart();
    void initTestCase();
    void cleanup();

    void openEditSaveTouchesOnlyTheEdit();
    void opensInTextViewWithMarkdownDisabled();
    void undoBackToSavedIsNotModified();
    void switchingTabsRestoresEachMode();
    void comingFromSplitOrSourceMode();
    void openingMarkdownInTheSameTabLeavesTextMode();
    void typingIsLiteral();
    void lineCommandsKeepHardSpaces();
    void savingWithTheOtherExtensionConverts();
    void draftIsRecoveredAsText();
    void draftWithoutItsFileIsStillText();
    void reloadsExternalChange();
    void cursorIsRemembered();
    void closingLastTabReturnsToMarkdown();
    void binaryIsRefusedAndLeftAlone_data();
    void binaryIsRefusedAndLeftAlone();
    void unknownExtensionIsLiteral();
    void newPlainTextDocument();
    void untitledTextDraftKeepsItsFormat();
    void spellChecksProseOnly();
    void linkToTextOpensInTab();

private:
    QTemporaryDir m_dir;
    QString write(const QString &name, const QByteArray &bytes) const;
    static QByteArray read(const QString &path);
    static QAction *action(const MainWindow &w, const QString &text);
};

void TestPlainText::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
    QStandardPaths::setTestModeEnabled(true);  // los borradores, fuera de los reales
    QVERIFY(m_dir.isValid());
}

void TestPlainText::cleanup()
{
    QSettings().clear();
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

QAction *TestPlainText::action(const MainWindow &w, const QString &text)
{
    const auto actions = w.findChildren<QAction *>();
    for (QAction *a : actions)
        if (a->text() == text)
            return a;
    return nullptr;
}

void TestPlainText::openEditSaveTouchesOnlyTheEdit()
{
    const QByteArray body = "\xEF\xBB\xBF# no es título\r\n* ni  lista\r\n\r\n\r\n"
                            "10\xC2\xA0km _x_ \\ <b>\r\n---\r\nfin  ";
    const QString path = write(QStringLiteral("a.txt"), body);
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(!w.isWindowModified());
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), body);  // sin editar: idéntico

    QTextEdit *ed = w.m_stack->activeEditor();
    ed->moveCursor(QTextCursor::End);
    ed->insertPlainText(QStringLiteral("\nmás"));
    QVERIFY(w.m_stack->documentIo()->isModified());
    QVERIFY(w.isWindowModified());
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), body + "\r\nm\xC3\xA1s");
    QVERIFY(!w.isWindowModified());
}

void TestPlainText::opensInTextViewWithMarkdownDisabled()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("b.txt"), "hola\n"));
    SplitViewController *split = w.m_stack->split();
    QVERIFY(split->isLiteral());
    QVERIFY(split->sourceEditor()->isVisible());
    QVERIFY(!w.m_stack->editor()->isVisible());
    QVERIFY(!w.m_boldAction->isEnabled());
    QVERIFY(!w.m_sourceModeAction->isEnabled());
    QVERIFY(!w.m_sourceModeAction->isChecked());
    QVERIFY(!w.m_splitAction->isEnabled());
    for (const char *text : {"Limpiar Markdown", "Pegar como Markdown", "Ir a encabezado...",
                             "Copiar como Markdown", "A texto plano (TXT)..."}) {
        QAction *a = action(w, QString::fromUtf8(text));
        QVERIFY2(a, text);
        QVERIFY2(!a->isEnabled(), text);
    }
    // Los conmutadores no sacan del modo aunque alguien los llame.
    split->toggleSourceMode(false);
    split->toggleSplitView(true);
    QVERIFY(split->isLiteral() && split->sourceMode() && !split->splitMode());
}

void TestPlainText::undoBackToSavedIsNotModified()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("u.txt"), "hola\n"));
    QTextEdit *ed = w.m_stack->activeEditor();
    ed->insertPlainText(QStringLiteral("x"));
    QVERIFY(w.isWindowModified());
    ed->undo();
    QVERIFY(!w.isWindowModified());
}

void TestPlainText::switchingTabsRestoresEachMode()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("c.md"), "# T\n\nuno\n"));
    EditorStack *md = w.m_stack;
    md->editor()->moveCursor(QTextCursor::End);
    w.openPathInTab(write(QStringLiteral("c.txt"), "dos\n"));
    EditorStack *txt = w.m_stack;
    QVERIFY(md != txt);
    QVERIFY(!w.m_boldAction->isEnabled());

    w.m_tabs->setCurrentWidget(md);
    QVERIFY(w.m_boldAction->isEnabled());
    QVERIFY(w.m_splitAction->isEnabled());
    QVERIFY(action(w, QStringLiteral("Limpiar Markdown"))->isEnabled());
    QVERIFY(md->editor()->isVisible());

    w.m_tabs->setCurrentWidget(txt);
    QVERIFY(!w.m_boldAction->isEnabled());
    QVERIFY(!w.m_splitAction->isEnabled());

    // Y con el Markdown en modo fuente: cambiar de pestaña no lo saca de él.
    w.m_tabs->setCurrentWidget(md);
    w.m_sourceModeAction->setChecked(true);
    w.m_tabs->setCurrentWidget(txt);
    w.m_tabs->setCurrentWidget(md);
    QVERIFY(md->split()->sourceMode());
    QVERIFY(w.m_sourceModeAction->isChecked());
    QVERIFY(!md->documentIo()->isModified());
    QVERIFY(!txt->documentIo()->isModified());
}

void TestPlainText::comingFromSplitOrSourceMode()
{
    const QByteArray body = "* a\n\n\n* b\n";
    const QString path = write(QStringLiteral("d.txt"), body);
    for (const bool splitView : {true, false}) {
        MainWindow w;
        w.show();
        (splitView ? w.m_splitAction : w.m_sourceModeAction)->setChecked(true);
        QVERIFY(w.m_stack->file()->openFile(path));
        QVERIFY(w.m_stack->split()->isLiteral());
        QVERIFY(!w.m_splitAction->isChecked());
        QVERIFY(!w.m_sourceModeAction->isChecked());
        QVERIFY(!w.m_stack->editor()->isVisible());
        QVERIFY(!w.m_stack->documentIo()->isModified());
        QCOMPARE(w.m_stack->file()->currentBody().toUtf8(), body);
    }
}

void TestPlainText::openingMarkdownInTheSameTabLeavesTextMode()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("e.txt"), "texto\n"));
    const QString md = write(QStringLiteral("e.md"), "**hola**\n");
    QVERIFY(w.m_stack->file()->openFile(md));
    QVERIFY(!w.m_stack->split()->isLiteral());
    QVERIFY(w.m_stack->editor()->isVisible());
    QVERIFY(!w.m_stack->split()->sourceEditor()->isVisible());
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("hola"));
    QVERIFY(w.m_boldAction->isEnabled());
    QVERIFY(!w.m_stack->documentIo()->isModified());
}

void TestPlainText::typingIsLiteral()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("f.txt"), ""));
    QTextEdit *ed = w.m_stack->activeEditor();
    QTest::keyClicks(ed, QStringLiteral("- (a"));
    QTest::keyClick(ed, Qt::Key_Return);
    QTest::keyClicks(ed, QStringLiteral("b"));
    QTest::keyClick(ed, Qt::Key_Return, Qt::ShiftModifier);
    QTest::keyClicks(ed, QStringLiteral(":alpha:"));
    QCOMPARE(w.m_stack->documentIo()->literalText(), QStringLiteral("- (a\nb\n:alpha:"));
}

void TestPlainText::lineCommandsKeepHardSpaces()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("g.txt"), "uno\n10\xC2\xA0km\n"));
    w.m_stack->moveLineDown();
    QCOMPARE(w.m_stack->documentIo()->literalText().toUtf8(), QByteArray("10\xC2\xA0km\nuno\n"));
}

void TestPlainText::savingWithTheOtherExtensionConverts()
{
    const QByteArray body = "# hola\n\n* x\n";
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("h.txt"), body));
    const QString md = m_dir.filePath(QStringLiteral("h2.md"));
    QVERIFY(w.m_stack->file()->writeToFile(md));
    QCOMPARE(read(md), body);
    QVERIFY(!w.m_stack->split()->isLiteral());
    QCOMPARE(w.m_stack->documentIo()->currentFile(), md);
    QVERIFY(w.m_stack->editor()->toPlainText().startsWith(QStringLiteral("hola")));
    QVERIFY(!w.m_stack->documentIo()->isModified());

    const QString txt = m_dir.filePath(QStringLiteral("h3.txt"));
    QVERIFY(w.m_stack->file()->writeToFile(txt));
    QVERIFY(w.m_stack->split()->isLiteral());
    // Un Markdown se escribe con el final de línea del sistema (CRLF en Windows).
    QCOMPARE(w.m_stack->documentIo()->literalText(), mdliteral::decode(read(txt)).text);
    QVERIFY(read(txt).startsWith("# hola"));
}

void TestPlainText::draftIsRecoveredAsText()
{
    const QString path = write(QStringLiteral("i.txt"), "a\r\n");
    MainWindow w;
    w.show();
    QVERIFY(w.m_stack->file()->loadRecoveredDraft(path, QStringLiteral("a\n* b\n\n\nc\n")));
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(w.m_stack->documentIo()->isModified());
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), QByteArray("a\r\n* b\r\n\r\n\r\nc\r\n"));
}

void TestPlainText::draftWithoutItsFileIsStillText()
{
    MainWindow w;
    w.show();
    const QString body = QStringLiteral("a\nb\n\n\n* c");
    QVERIFY(w.m_stack->file()->loadRecoveredDraft(m_dir.filePath(QStringLiteral("no.txt")), body));
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(w.m_stack->documentIo()->currentFile().isEmpty());
    QVERIFY(w.m_stack->documentIo()->isModified());
    QCOMPARE(w.m_stack->file()->currentBody(), body);
}

void TestPlainText::reloadsExternalChange()
{
    const QString path = write(QStringLiteral("j.txt"), "a\n");
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    write(QStringLiteral("j.txt"), "a\nb  c\n");
    w.reloadFromDisk();
    QCOMPARE(w.m_stack->documentIo()->literalText(), QStringLiteral("a\nb  c\n"));
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(!w.isWindowModified());
}

void TestPlainText::cursorIsRemembered()
{
    const QString path = write(QStringLiteral("k.txt"), "uno\ndos\ntres\n");
    {
        MainWindow w;
        w.show();
        w.openPathInTab(path);
        w.setCursorPosition(6);
        QCOMPARE(MainWindow::handoffCursor(w.m_stack), 6);
        w.m_stack->file()->rememberCursorPosition();
    }
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QCOMPARE(w.m_stack->activeEditor()->textCursor().position(), 6);
}

void TestPlainText::closingLastTabReturnsToMarkdown()
{
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("l.txt"), "x\n"));
    w.closeTab(0);
    QCOMPARE(w.m_tabs->count(), 1);
    QVERIFY(!w.m_stack->split()->isLiteral());
    QVERIFY(w.m_stack->editor()->isVisible());
    QVERIFY(!w.m_stack->documentIo()->isModified());
    w.m_sourceModeAction->setChecked(true);  // no resucita el texto cerrado
    QVERIFY(w.m_stack->activeEditor()->toPlainText().trimmed().isEmpty());
}

void TestPlainText::binaryIsRefusedAndLeftAlone_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("txt") << "m.txt";
    QTest::newRow("md") << "m.md";
}

void TestPlainText::binaryIsRefusedAndLeftAlone()
{
    QFETCH(QString, name);
    const QByteArray binary("\xF1\0\x01z\n", 5);
    const QString path = write(name, binary);
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("previo.md"), "previo\n"));
    QString message;
    QTimer::singleShot(0, &w, [&message] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            message = box->informativeText();
            box->reject();
        }
    });
    QVERIFY(!w.m_stack->file()->openFile(path));
    QVERIFY(message.contains(QStringLiteral("codificación")));
    QCOMPARE(read(path), binary);
    // El documento que estaba abierto sigue ahí.
    QVERIFY(!w.m_stack->split()->isLiteral());
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("previo"));
}

void TestPlainText::unknownExtensionIsLiteral()
{
    const QByteArray body = "class A {\n\n\n    int *x;  // a_b_c\n}\n";
    const QString path = write(QStringLiteral("A.java"), body);
    MainWindow w;
    w.show();
    w.openPathInTab(path);
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(w.m_stack->file()->save());
    QCOMPARE(read(path), body);
}

void TestPlainText::newPlainTextDocument()
{
    MainWindow w;
    w.show();
    action(w, QStringLiteral("Nuevo texto plano"))->trigger();
    QCOMPARE(w.m_tabs->count(), 2);
    QVERIFY(w.m_stack->split()->isLiteral());
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QTest::keyClicks(w.m_stack->activeEditor(), QStringLiteral("* a_b_c"));
    QVERIFY(w.m_stack->documentIo()->isModified());
    const QString path = m_dir.filePath(QStringLiteral("nuevo.txt"));
    QVERIFY(w.m_stack->file()->writeToFile(path));
    QCOMPARE(read(path), QByteArray("* a_b_c"));
}

void TestPlainText::untitledTextDraftKeepsItsFormat()
{
    // Los que hayan dejado las pruebas anteriores: lo recuperado se vuelve a guardar al momento.
    for (const auto &draft : RecoveryManager::leftoverDrafts())
        RecoveryManager::removeDraft(draft);
    RecoveryManager r;
    r.saveDraft(QString(), QStringLiteral("a\nb\n\n\n"), true);
    const auto drafts = RecoveryManager::leftoverDrafts();
    QCOMPARE(drafts.size(), 1);
    r.clearDraft();
    QVERIFY(drafts.at(0).originalPath.isEmpty());
    QVERIFY(drafts.at(0).untitledText);
    MainWindow w;
    w.show();
    QVERIFY(w.m_stack->file()->loadRecoveredDraft(QString(), drafts.at(0).body, true));
    QVERIFY(w.m_stack->split()->isLiteral());
    QCOMPARE(w.m_stack->file()->currentBody(), QStringLiteral("a\nb\n\n\n"));
}

void TestPlainText::spellChecksProseOnly()
{
    const QStringList langs = SpellChecker::availableLanguages();
    if (!SpellChecker::isEngineAvailable() || langs.isEmpty())
        QSKIP("sin motor o sin diccionarios");
    AppSettings::setSpellLanguage(langs.constFirst());
    const auto underlined = [](const QTextEdit *ed) {
        QCoreApplication::processEvents();
        const auto formats = ed->document()->firstBlock().layout()->formats();
        for (const auto &f : formats)
            if (f.format.underlineStyle() == QTextCharFormat::SpellCheckUnderline)
                return true;
        return false;
    };
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("s.txt"), "xqzwvkj\n"));
    QVERIFY(underlined(w.m_stack->activeEditor()));
    QVERIFY(!w.m_stack->documentIo()->isModified());
    QVERIFY(!w.isWindowModified());
    w.openPathInTab(write(QStringLiteral("s.java"), "xqzwvkj\n"));
    QVERIFY(!underlined(w.m_stack->activeEditor()));
    // La vista de fuente de un Markdown tampoco, aunque la pestaña fuera de texto.
    QVERIFY(w.m_stack->file()->openFile(m_dir.filePath(QStringLiteral("s.txt"))));
    QVERIFY(underlined(w.m_stack->activeEditor()));
    QVERIFY(w.m_stack->file()->openFile(write(QStringLiteral("s.md"), "xqzwvkj\n")));
    QVERIFY(underlined(w.m_stack->editor()));
    w.m_sourceModeAction->setChecked(true);
    QVERIFY(!underlined(w.m_stack->activeEditor()));
    // Un documento nuevo también se corrige, sin esperar a guardarlo y abrirlo.
    w.newTab();
    w.m_stack->editor()->insertPlainText(QStringLiteral("xqzwvkj "));
    QVERIFY(underlined(w.m_stack->editor()));
}

void TestPlainText::linkToTextOpensInTab()
{
    const QString txt = write(QStringLiteral("n.txt"), "x\n");
    MainWindow w;
    w.show();
    w.openPathInTab(write(QStringLiteral("n.md"), "[x](n.txt)\n"));
    w.openLink(QStringLiteral("n.txt"));
    QCOMPARE(w.m_tabs->count(), 2);
    QCOMPARE(w.m_stack->documentIo()->currentFile(), txt);
}

// Un texto copiado del navegador llega también como HTML sin marcas: pegaba todo seguido.
void TestPlainText::pastedLinesStayApart()
{
    MainWindow w;
    w.show();
    for (const char *paste : {"Pegar", "Pegar como Markdown"}) {
        auto *mime = new QMimeData;
        mime->setText(QStringLiteral("uno\ndos\n\ntres"));
        mime->setHtml(QStringLiteral("<html><body>uno\ndos\n\ntres</body></html>"));
        QApplication::clipboard()->setMimeData(mime);
        w.m_stack->editor()->clear();
        if (qstrcmp(paste, "Pegar") == 0) {
            w.m_stack->editor()->paste();
        } else {
            const auto actions = w.findChildren<QAction *>();
            for (QAction *a : actions)
                if (a->text() == QString::fromUtf8(paste))
                    a->trigger();
        }
        QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("uno\ndos\n\ntres"));
    }
}

QTEST_MAIN(TestPlainText)
#include "tst_plaintext.moc"
