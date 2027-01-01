#include <QtTest>

#include <QApplication>
#include <QCheckBox>
#include <QContextMenuEvent>
#include <QMenu>
#include <QMessageBox>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextLayout>
#include <QTimer>

#include "appsettings.h"
#include "editorstack.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "mainwindow.h"
#include "spellchecker.h"
#include "spellcontroller.h"

// El corrector dentro de la ventana: qué se subraya, qué ofrece el menú y lo que comparten las
// pestañas. Con un diccionario propio, para no depender de los instalados.
class TestSpellController : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanupTestCase();
    void whatIsUnderlined_data();
    void whatIsUnderlined();
    void menuOnAWordInPieces();
    void personalWordsAreShared();
    void missingDictionaryIsToldOnce();
    void rehighlightingIsLinear();
    void heightAfterRehighlighting();

private:
    QString write(const QString &name, const QString &text);
    static QStringList underlined(QTextEdit *editor);
    static QTextEdit *open(MainWindow &w, const QString &path);
    // Abre el menú contextual sobre `word`, devuelve sus entradas y pulsa la que empiece por `press`.
    static QStringList menuOn(EditorStack *stack, const QString &word,
                              const QString &press = QString());
    QTemporaryDir m_dir;
};

void TestSpellController::initTestCase()
{
    if (!SpellChecker::isEngineAvailable())
        QSKIP("sin Hunspell");
    QStandardPaths::setTestModeEnabled(true);
    const QString dir = SpellChecker::userDictionaryDir();
    QVERIFY(QDir().mkpath(dir));
    QFile aff(dir + QStringLiteral("/qq.aff"));
    QFile dic(dir + QStringLiteral("/qq.dic"));
    QVERIFY(aff.open(QIODevice::WriteOnly) && dic.open(QIODevice::WriteOnly));
    aff.write("SET UTF-8\nTRY aeo\n");
    const QStringList words{"una", "canción", "subrayado", "raya", "rojo", "aviso", "es", "de"};
    dic.write(QByteArray::number(words.size()) + '\n' + words.join('\n').toUtf8() + '\n');
}

void TestSpellController::init()
{
    AppSettings::setPersonalDictionary({});
    AppSettings::setSpellMissingWarning(true);
    AppSettings::setSpellCheck(true);
    AppSettings::setSpellLanguage(QString());
    AppSettings::setOpenFiles({});
}

void TestSpellController::cleanupTestCase()
{
    const QString base = SpellChecker::userDictionaryDir() + QStringLiteral("/qq");
    QFile::remove(base + QStringLiteral(".aff"));
    QFile::remove(base + QStringLiteral(".dic"));
}

QString TestSpellController::write(const QString &name, const QString &text)
{
    QFile file(m_dir.filePath(name));
    return file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) >= 0 ? file.fileName()
                                                                             : QString();
}

QTextEdit *TestSpellController::open(MainWindow &w, const QString &path)
{
    w.openPathInTab(path);
    return w.m_stack->editor();
}

QStringList TestSpellController::underlined(QTextEdit *editor)
{
    QStringList out;
    for (QTextBlock b = editor->document()->begin(); b.isValid(); b = b.next())
        for (const QTextLayout::FormatRange &r : b.layout()->formats())
            if (r.format.underlineStyle() == QTextCharFormat::SpellCheckUnderline)
                out << b.text().mid(r.start, r.length);
    return out;
}

QStringList TestSpellController::menuOn(EditorStack *stack, const QString &word,
                                        const QString &press)
{
    QTextEdit *const editor = stack->editor();
    QTextCursor c = editor->document()->find(word);
    if (c.isNull())
        return {QStringLiteral("no está")};
    c.setPosition(c.selectionStart() + 1);
    const QPoint pos = editor->cursorRect(c).center();
    QStringList entries;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        if (!menu)
            return;
        timer.stop();
        QAction *chosen = nullptr;
        for (QAction *a : menu->actions()) {
            entries << a->text();
            if (!press.isEmpty() && a->text().startsWith(press))
                chosen = a;
        }
        if (chosen)
            chosen->trigger();
        menu->close();
    });
    timer.start(10);
    QContextMenuEvent event(QContextMenuEvent::Mouse, pos,
                            editor->viewport()->mapToGlobal(pos));
    stack->spell()->showContextMenu(&event);
    return entries;
}

void TestSpellController::whatIsUnderlined_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QStringList>("expected");
    const auto row = [](const char *name, const QString &text, const QStringList &expected = {}) {
        QTest::newRow(name) << text << expected;
    };
    row("falta", "una cancoin", {"cancoin"});
    row("tildes sueltas", QStringLiteral("una canción").normalized(QString::NormalizationForm_D));
    row("guion opcional", QStringLiteral("una can\u00ADción"));
    row("negrita a medias", "sub**raya**do");
    row("falta en trozos", "sub**ra**do", {"subrado"});
    row("fórmula pegada", "una $n$ésimo de $\\frac{1}{2}$ésimo");
    row("superíndice", "H~2~O es x^2^");
    row("código pegado", "una `QString`s");
    row("ordinales", "1.º, 2.ª, nº 5, n.º 5, M.ª, Mª");
    row("etiquetas", "una <span class=\"rojo\">cancoin</span><br>", {"cancoin"});
    row("bloque de HTML", "<div align=\"center\"\n  id=\"xx\">\nrojo cancoin\n</div>", {"cancoin"});
    row("guion de HTML", "<script>\nvar xx = 1;\n</script>");
    row("aviso", "> [!WARNING]\n> una cancoin", {"cancoin"});
    row("nota", "una[^nota-xx]\n\n[^nota-xx]: una cancoin", {"cancoin"});
    row("atajo de símbolo", "una :smile: rojo");
    row("dos puntos", "una: cancoin: rojo", {"cancoin"});
    row("código", "```\ncancoin\n```\n\n    cancoin");
}

void TestSpellController::whatIsUnderlined()
{
    QFETCH(QString, text);
    QFETCH(QStringList, expected);
    MainWindow w;
    QTextEdit *editor = open(w, write("a.md", "---\nlang: qq\n---\n\n" + text + '\n'));
    QCOMPARE(underlined(editor), expected);
}

void TestSpellController::menuOnAWordInPieces()
{
    MainWindow w;
    w.show();
    open(w, write("a.md", "---\nlang: qq\n---\n\nsub**raya**do y sub**ray**ado y `cancoin`\n"
                          "\n```\ncancoin\n```\n"));
    const int plain = menuOn(w.m_stack, "subrayado").size();
    QCOMPARE(menuOn(w.m_stack, "`").value(0), QStringLiteral("no está"));
    QCOMPARE(menuOn(w.m_stack, "cancoin").size(), plain);  // código
    open(w, write("b.md", "---\nlang: qq\n---\n\nsub**raia**do\n"));
    const QStringList entries = menuOn(w.m_stack, "subraiado", "subrayado");
    QVERIFY2(entries.contains("subrayado"), qPrintable(entries.join('|')));
    QCOMPARE(w.m_stack->editor()->toPlainText(), QStringLiteral("subrayado"));
}

void TestSpellController::personalWordsAreShared()
{
    MainWindow w;
    w.show();
    const QString text = "---\nlang: qq\n---\n\nfoobar quxqux zutano\n";
    QTextEdit *first = open(w, write("a.md", text));
    EditorStack *const firstStack = w.m_stack;
    QTextEdit *second = open(w, write("b.md", text));
    QVERIFY(first != second);
    QCOMPARE(underlined(first).size(), 3);
    AppSettings::setPersonalDictionary({"deotraventana"});
    w.m_tabs->setCurrentWidget(firstStack);
    menuOn(firstStack, "foobar", "Añadir");
    QCOMPARE(underlined(second), QStringList({"quxqux", "zutano"}));
    w.m_tabs->setCurrentIndex(1);
    menuOn(w.m_stack, "quxqux", "Añadir");
    menuOn(w.m_stack, "zutano", "Ignorar");
    QCOMPARE(underlined(first), QStringList());
    QCOMPARE(underlined(second), QStringList());
    QStringList saved = AppSettings::personalDictionary();
    saved.sort();
    QCOMPARE(saved, QStringList({"deotraventana", "foobar", "quxqux"}));
    // Y una pestaña nueva sabe lo que se ha ignorado.
    QCOMPARE(underlined(open(w, write("c.md", text))), QStringList());
}

void TestSpellController::missingDictionaryIsToldOnce()
{
    const QByteArray quiet = qgetenv("MD_EDITOR_NO_POPUPS");
    qunsetenv("MD_EDITOR_NO_POPUPS");
    const auto boxes = [] {
        QList<QMessageBox *> found;
        for (QWidget *widget : QApplication::topLevelWidgets())
            if (auto *box = qobject_cast<QMessageBox *>(widget); box && box->isVisible())
                found << box;
        return found;
    };
    {
        MainWindow w;
        for (const char *name : {"a.md", "b.md", "c.md"})
            open(w, write(name, "---\nlang: xx\n---\n\nuna\n"));
        QTest::qWait(50);
        QCOMPARE(boxes().size(), 1);
        // Sirve aunque se cierre la pestaña que lo ha sacado.
        w.closeTab(0);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(boxes().size(), 1);
        boxes().first()->checkBox()->setChecked(true);
        boxes().first()->close();
        QTRY_VERIFY(boxes().isEmpty());
        QVERIFY(!AppSettings::spellMissingWarning());
    }
    qputenv("MD_EDITOR_NO_POPUPS", quiet);
}

// Con el doble de párrafos tardaba el cuádruple: un registro de 670 KB congelaba la ventana 20 s.
// Se compara consigo mismo, que un tiempo fijo depende del equipo.
void TestSpellController::rehighlightingIsLinear()
{
    MainWindow w;
    w.show();
    AppSettings::setSpellLanguage("qq");
    const auto time = [&](int lines) {
        w.openPathInTab(write(QString::number(lines) + ".txt",
                              QString("cancoin rojo cancoin aviso\n").repeated(lines)));
        QElapsedTimer timer;
        timer.start();
        w.m_stack->spell()->applyLanguage();
        return timer.elapsed();
    };
    const qint64 few = qMax(qint64(20), time(1000));
    const qint64 many = time(8000);
    QVERIFY2(many < few * 24, qPrintable(QStringLiteral("%1 y %2 ms").arg(few).arg(many)));
}

void TestSpellController::heightAfterRehighlighting()
{
    MainWindow w;
    w.show();
    QTextEdit *editor = open(w, write("a.md", "---\nlang: qq\n---\n\n"
        + QString("cancoin **rojo** [aviso](a.md) una\n\n```cpp\nint a;\n```\n\n").repeated(60)));
    const auto height = [editor] { return editor->document()->size().height(); };
    const qreal before = height();
    w.m_stack->spell()->applyLanguage();
    QCOMPARE(height(), before);
    QVERIFY(editor->document()->isLayoutEnabled());
    editor->document()->markContentsDirty(0, editor->document()->characterCount());
    QCOMPARE(height(), before);
}

// El orden alfabético y el diccionario dependen del idioma del sistema, y en un servidor suele ser «C».
int main(int argc, char *argv[])
{
    qputenv("LC_ALL", "en_US.UTF-8");
    QApplication app(argc, argv);
    TestSpellController test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_spellcontroller.moc"
