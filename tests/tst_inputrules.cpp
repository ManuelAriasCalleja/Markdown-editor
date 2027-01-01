#include <QtTest>

#include <QCoreApplication>
#include <QSettings>
#include <QTextBlock>
#include <QTextCursor>

#include "editorstack.h"
#include "focuseditor.h"
#include "inputrules.h"
#include "mainwindow.h"
#include "tableedit.h"

// Pruebas de las reglas de entrada: el reconocimiento puro del marcador y la
// transformación real del bloque al teclear espacio (integración vía MainWindow).
class TestInputRules : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanup();

    // Puro.
    void recognizesHeadings();
    void recognizesQuoteAndLists();
    void recognizesTasks();
    void rejectsNonMarkers();

    // Integración.
    void spaceTurnsHashIntoHeading();
    void spaceTurnsDashIntoBulletList();
    void doesNotTriggerMidLine();
    void typed_data();
    void typed();

private:
    // Coloca el cursor del editor WYSIWYG al final del texto del bloque 0.
    static void typeInEmptyDoc(MainWindow &w, const QString &text);
};

void TestInputRules::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

void TestInputRules::cleanup()
{
    QSettings().clear();
}

void TestInputRules::typeInEmptyDoc(MainWindow &w, const QString &text)
{
    QTextCursor c = w.m_stack->editor()->textCursor();
    c.movePosition(QTextCursor::Start);
    c.insertText(text);
    w.m_stack->editor()->setTextCursor(c);
}

void TestInputRules::recognizesHeadings()
{
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("#")).kind, mdinputrules::Kind::Heading);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("#")).level, 1);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("###")).level, 3);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("######")).level, 6);
    // 7 almohadillas ya no es encabezado válido.
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("#######")).kind, mdinputrules::Kind::None);
}

void TestInputRules::recognizesQuoteAndLists()
{
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral(">")).kind, mdinputrules::Kind::Quote);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("-")).kind, mdinputrules::Kind::BulletList);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("*")).kind, mdinputrules::Kind::BulletList);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("1.")).kind, mdinputrules::Kind::NumberedList);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("42)")).kind, mdinputrules::Kind::NumberedList);
}

void TestInputRules::recognizesTasks()
{
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("[ ]")).kind, mdinputrules::Kind::Task);
    QVERIFY(!mdinputrules::ruleForPrefix(QStringLiteral("[ ]")).done);
    QVERIFY(mdinputrules::ruleForPrefix(QStringLiteral("[x]")).done);
    QVERIFY(mdinputrules::ruleForPrefix(QStringLiteral("[X]")).done);
    for (const char *text : {"[]", "[y]", "a [ ]", "[ ] ", "[x](u)"})
        QCOMPARE(mdinputrules::ruleForPrefix(QLatin1String(text)).kind, mdinputrules::Kind::None);
}

void TestInputRules::rejectsNonMarkers()
{
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("texto")).kind, mdinputrules::Kind::None);
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("a #")).kind, mdinputrules::Kind::None);  // no al inicio
    QCOMPARE(mdinputrules::ruleForPrefix(QStringLiteral("--")).kind, mdinputrules::Kind::None);
    QCOMPARE(mdinputrules::ruleForPrefix(QString()).kind, mdinputrules::Kind::None);
}

void TestInputRules::spaceTurnsHashIntoHeading()
{
    MainWindow w;
    w.show();
    typeInEmptyDoc(w, QStringLiteral("##"));  // cursor tras las dos almohadillas
    QVERIFY(w.applyInputRule());              // simula el espacio
    const QTextBlock b = w.m_stack->editor()->document()->firstBlock();
    QCOMPARE(b.blockFormat().headingLevel(), 2);
    QVERIFY(b.text().isEmpty());              // el marcador `##` desaparece
}

void TestInputRules::spaceTurnsDashIntoBulletList()
{
    MainWindow w;
    w.show();
    typeInEmptyDoc(w, QStringLiteral("-"));
    QVERIFY(w.applyInputRule());
    QVERIFY(w.m_stack->editor()->textCursor().currentList() != nullptr);
}

void TestInputRules::doesNotTriggerMidLine()
{
    MainWindow w;
    w.show();
    typeInEmptyDoc(w, QStringLiteral("hola #"));  // `#` no está al inicio del bloque
    QVERIFY(!w.applyInputRule());
    QCOMPARE(w.m_stack->editor()->document()->firstBlock().blockFormat().headingLevel(), 0);
}

void TestInputRules::typed_data()
{
    // En `md`, `|` es el cursor, y dos, la selección. En `keys`: ⏎ Intro, ⌫ Retroceso, ⌦ Supr, ↑ Subir,
    // ⇥ tabulador, ✂ cortar y ↤ borrar la palabra de antes.
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("keys");
    QTest::addColumn<QString>("saved");
    const auto row = [](const char *md, const char *keys, const char *saved) {
        QTest::addRow("%s  %s", QByteArray(md).replace('\n', ' ').constData(), keys)
            << QString::fromUtf8(md) << QString::fromUtf8(keys) << QString::fromUtf8(saved);
    };
    // En el código y en el HTML, lo tecleado es texto.
    row("```sh\n|cd\n```", "> ", "```sh\n> cd\n```");
    row("```yaml\nlista:|\n```", "⏎- uno⏎- dos", "```yaml\nlista:\n- uno\n- dos\n```");
    row("```py\n|x\n```", "# nota⏎", "```py\n# nota\nx\n```");
    row("```py\n|x\n```", "a[1:pi:2] ", "```py\na[1:pi:2] x\n```");
    row("`cod| x`", "a:pi:b", "`coda:pi:b x`");
    row("<div>\n|hola\n</div>", ":pi:", "<div>\n:pi:hola\n</div>");
    row("|hola", ":pi:", "πhola");
    // En una cita, `>` no la quita.
    row("|", "> uno⏎> dos", "> uno\n> \n> \\> dos");
    row("> uno\n>\n> |dos", "> ", "> uno\n> \n> \\> dos");
    // La lista empieza en el número que se ha escrito.
    row("|", "5. uno⏎dos", "5.  uno\n6.  dos");
    row("|", "3) uno", "3)  uno");
    row("|", "0. uno", "0.  uno");
    row("|", "2024. fue", "2024. fue");
    row("|", "1234567890. uno", "1234567890\\. uno");
    // Lo que sale de un encabezado, o entra en él, no arrastra su negrita.
    row("# |Tit", "⏎", "# Tit");
    row("uno\n\n## |Dos\n\npar", "⏎↑nuevo", "uno\n\nnuevo\n\n## Dos\n\npar");
    row("# Tit |ulo **neg**", "⏎", "# Tit \n\nulo **neg**");
    row("par\n\n# |Tit", "⌫", "parTit");
    row("par\n\n# |Tit", "↤", "parTit");
    row("par|\n\n# Tit **n**", "⌦", "parTit **n**");
    row("# Tit|\n\npar **n**", "⌦", "# Titpar **n**");
    row("par|a\n\n# Ti|tulo", "⌫", "partulo");
    row("par|a\n\n# Ti|tulo", "x", "parxtulo");
    row("par|a\n\n# Ti|tulo", "⏎", "par\n\ntulo");
    row("par|a\n\n# Ti|tulo", "✂", "partulo");
    row("par|a\n\n# Ti|tulo", "(", "par(a\n\n# Ti)tulo");
    row("|para\n\n# Ti|tulo", "⌫", "# tulo");
    row("> # |Tit", "⏎", "> # Tit");
    row("- # |Tit", "⏎", "-\n- # Tit");
    row("- uno\n- # |Tit", "⌫", "- uno\n\n  # Tit");
    row("# uno|", "⏎x", "# uno\n\nx");
    // Una tabla de por medio no se borra.
    row("# A|\n\n|a|b|\n|---|---|\n|c|d|\n\npar", "⌦", "# A\n\n\n|a|b|\n|---|---|\n|c|d|\n\npar");
    row("par\n\n|a|b|\n|---|---|\n|c|d|\n\n# |A", "⌫", "par\n\n\n|a|b|\n|---|---|\n|c|d|\n\n# A");
    // Con fórmulas en los extremos.
    row("uno $x|^2$\n\n# A $a|_1b$ c", "q", "uno q c");
    row("uno $x|^2$\n\n# A $a|_1b$ c", "⇥", "uno \t c");
    row("uno|a\n\n# A| c", "⇥", "uno\t c");
    // La marca de una tarea hecha se queda con su texto.
    row("- [x] |dos\n- [ ] tres", "⏎↑nuevo", "- [ ] nuevo\n- [x] dos\n- [ ] tres");
    row("- [x] do|s", "⏎", "- [x] do\n- [ ] s");
    // La casilla, al principio de un elemento; fuera de una lista es texto. Donde ya hay una, vale la tecleada.
    row("|", "- [ ] uno⏎dos", "- [ ] uno\n- [ ] dos");
    row("|", "- [x] uno", "- [x] uno");
    row("|", "1. [ ] uno⏎[X] dos", "1.  [ ] uno\n2.  [x] dos");
    row("|", "- [ ] a⏎[ ] b⏎[x] c", "- [ ] a\n- [ ] b\n- [x] c");
    row("|", "- [x] a⏎[x] b⏎c", "- [x] a\n- [x] b\n- [ ] c");
    row("|", "- [x] a⏎⇥[ ] b⏎[x] c", "- [x] a\n  - [ ] b\n  - [x] c");
    row("|", "> - [ ] a⏎[x] b", "> - [ ] a\n> - [x] b\n>");
    row("- uno\n  - |dos", "[ ] ", "- uno\n  - [ ] dos");
    row("> - |uno", "[x] ", "> - [x] uno\n>");
    row("|", "[ ] uno", "[ ] uno");
    row("- [x] |uno", "[ ] ", "- [ ] uno");
    row("- uno |dos", "[ ] ", "- uno [ ] dos");
    row("- `[ ]|`", " a", "- `[ ] a`");
}

void TestInputRules::typed()
{
    QFETCH(QString, md);
    QFETCH(QString, keys);
    MainWindow w;
    w.show();
    w.m_stack->setBodyMarkdown(md);
    QTextEdit *editor = w.m_stack->editor();
    QTextDocument *doc = editor->document();
    QTextCursor cursor(doc);
    if (md != QLatin1String("|")) {
        cursor = doc->find(QStringLiteral("|"));
        cursor.removeSelectedText();
    } else {
        doc->clear();
    }
    if (QTextCursor end = doc->find(QStringLiteral("|")); !end.isNull()) {
        end.removeSelectedText();
        const int start = cursor.position();
        cursor.setPosition(start);
        cursor.setPosition(end.position(), QTextCursor::KeepAnchor);
    }
    doc->clearUndoRedoStacks();
    const QString before = mdtable::documentMarkdown(doc);
    editor->setTextCursor(cursor);
    for (const QChar key : std::as_const(keys)) {
        switch (key.unicode()) {
        case u'⏎': QTest::keyClick(editor, Qt::Key_Return); break;
        case u'⌫': QTest::keyClick(editor, Qt::Key_Backspace); break;
        case u'⌦': QTest::keyClick(editor, Qt::Key_Delete); break;
        case u'⇥': QTest::keyClick(editor, Qt::Key_Tab); break;
        case u'↑': QTest::keyClick(editor, Qt::Key_Up); break;
        case u'↤': QTest::keyClick(editor, Qt::Key_Backspace, Qt::ControlModifier); break;
        case u'✂': QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier); break;
        default: QTest::keyClick(editor, key.toLatin1()); break;
        }
    }
    QTEST(mdtable::documentMarkdown(doc).trimmed(), "saved");
    while (doc->isUndoAvailable())
        editor->undo();
    QCOMPARE(mdtable::documentMarkdown(doc), before);
}

QTEST_MAIN(TestInputRules)
#include "tst_inputrules.moc"
