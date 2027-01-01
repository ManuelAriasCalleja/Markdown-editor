#include <QtTest>

#include <memory>

#include <QMimeData>
#include <QTextCursor>
#include <QTextBlock>
#include <QTextDocument>

#include "focuseditor.h"
#include "markdownrender.h"
#include "mathblocks.h"
#include "tableedit.h"

// Pruebas de copiar y pegar fórmulas dentro del editor (mdclip). Se pasa por el editor
// de verdad, que es quien reparte lo que se copia y lo que se pega.
class TestMathClipboard : public QObject
{
    Q_OBJECT

private slots:
    void formulasArePasted_data();
    void formulasArePasted();
    void pasteReplacesTheSelectionInOneStep();
    void otherProgramsGetTheTex();
    void textWithoutFormulasIsUntouched();
    void partOfTheDocumentIsCopied();
    void sourceViewGetsTheTex();
    void emphasisIsCopied();
    void textNextToAFormulaIsCopied();
    void cutTakesTheWholeFormula();
    void droppedTextIsNotPartOfAFormula();

private:
    // Da acceso a lo que Qt solo ofrece a las clases derivadas.
    class Editor : public FocusEditor
    {
    public:
        using FocusEditor::createMimeDataFromSelection;
        using FocusEditor::insertFromMimeData;
        explicit Editor(const QString &md = QString())
        {
            setAcceptRichText(true);
            if (!md.isEmpty())
                mdrender::setMarkdownWithExtensions(this, md);
        }
        QString markdown() const { return mdtable::documentMarkdown(document()).trimmed(); }
    };
    static std::unique_ptr<QMimeData> copyAll(Editor &editor)
    {
        editor.selectAll();
        return std::unique_ptr<QMimeData>(editor.createMimeDataFromSelection());
    }
};

void TestMathClipboard::formulasArePasted_data()
{
    QTest::addColumn<QString>("md");
    QTest::newRow("en línea") << "a $x^2$ b";
    QTest::newRow("en dos alturas") << "a $\\frac{1}{2}$ b";
    QTest::newRow("de bloque") << "$$\\sum_{i=1}^{n} i$$";
    QTest::newRow("varias") << "$a_1$, $a_1$ y $\\sqrt{x}$";
    QTest::newRow("en negrita") << "**uno $x$ dos**";
    QTest::newRow("en una lista") << "uno\n\n- a $x$\n- $\\frac{a}{b}$";
}

void TestMathClipboard::formulasArePasted()
{
    QFETCH(QString, md);
    Editor from(md);
    const auto data = copyAll(from);
    Editor to;
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), md);
    QCOMPARE(mdmath::mathGroupBounds(to.document()).size(),
             mdmath::mathGroupBounds(from.document()).size());
    QCOMPARE(from.markdown(), md);
}

void TestMathClipboard::pasteReplacesTheSelectionInOneStep()
{
    Editor from(QStringLiteral("$x^2$ y $\\frac{1}{2}$"));
    const auto data = copyAll(from);
    Editor to(QStringLiteral("uno dos tres"));
    to.document()->setUndoRedoEnabled(true);
    QTextCursor c = to.document()->find(QStringLiteral("dos"));
    to.setTextCursor(c);
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), QStringLiteral("uno $x^2$ y $\\frac{1}{2}$ tres"));
    QCOMPARE(to.textCursor().position(), to.document()->characterCount() - 1 - 5);
    to.undo();
    QCOMPARE(to.markdown(), QStringLiteral("uno dos tres"));
}

void TestMathClipboard::otherProgramsGetTheTex()
{
    Editor editor(QStringLiteral("a $x^2$ y $\\frac{1}{2}$"));
    const auto data = copyAll(editor);
    QCOMPARE(data->text(), QStringLiteral("a $x^2$ y $\\frac{1}{2}$"));
    QVERIFY(data->hasHtml());
    QVERIFY(!data->html().contains(QChar(0xFDD7)));
}

void TestMathClipboard::textWithoutFormulasIsUntouched()
{
    Editor editor(QStringLiteral("uno **dos** $x$"));
    QTextCursor c(editor.document());
    c.setPosition(7, QTextCursor::KeepAnchor);
    editor.setTextCursor(c);
    const std::unique_ptr<QMimeData> data(editor.createMimeDataFromSelection());
    QCOMPARE(data->text(), QStringLiteral("uno dos"));
    Editor to;
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), QStringLiteral("uno **dos**"));
}

// Seleccionar media fórmula es seleccionarla entera, y las que quedan fuera no se cuelan.
void TestMathClipboard::partOfTheDocumentIsCopied()
{
    Editor from(QStringLiteral("$a_1$ uno $x^2$ dos $c_3$ y $d_4$"));
    const auto groups = mdmath::mathGroupBounds(from.document());
    QCOMPARE(groups.size(), 4);
    QTextCursor c(from.document());
    c.setPosition(groups.at(1).first + 1);
    c.setPosition(groups.at(2).first + 1, QTextCursor::KeepAnchor);
    from.setTextCursor(c);
    const std::unique_ptr<QMimeData> data(from.createMimeDataFromSelection());
    QCOMPARE(data->text(), QStringLiteral("$x^2$ dos $c_3$"));
    Editor to;
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), QStringLiteral("$x^2$ dos $c_3$"));
}

void TestMathClipboard::sourceViewGetsTheTex()
{
    Editor from(QStringLiteral("a $x^2$ b"));
    const auto data = copyAll(from);
    Editor source;
    source.setAcceptRichText(false);
    source.insertFromMimeData(data.get());
    QCOMPARE(source.toPlainText(), QStringLiteral("a $x^2$ b"));
}

void TestMathClipboard::emphasisIsCopied()
{
    for (const char *text : {"**$x^2$** y", "**n $x^2$** y", "~~a $x$~~", "a *$\\frac{a}{b}$*"}) {
        const QString md = QString::fromUtf8(text);
        Editor from(md);
        const auto data = copyAll(from);
        Editor to;
        to.insertFromMimeData(data.get());
        QCOMPARE(to.markdown(), md);
    }
}

// Con texto que tiene el formato de una fórmula, lo copiado se cortaba por otro sitio.
void TestMathClipboard::textNextToAFormulaIsCopied()
{
    Editor from(QStringLiteral("$a_1$ y $a_1$\n\nSea $x^2$ el área y basta"));
    for (qsizetype i = 2; i >= 0; --i) {
        const auto group = mdmath::mathGroupBounds(from.document()).at(i);
        QTextCursor c(from.document());
        c.setPosition(group.second);
        c.insertText(QStringLiteral("=="), c.charFormat());
        c.setPosition(group.first + 1);
        const QTextCharFormat format = c.charFormat();
        c.setPosition(group.first);
        c.insertText(QStringLiteral("=="), format);
    }
    QTextCursor c(from.document()->lastBlock());
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    from.setTextCursor(c);
    const std::unique_ptr<QMimeData> data(from.createMimeDataFromSelection());
    Editor to;
    to.insertFromMimeData(data.get());
    QCOMPARE(to.markdown(), QStringLiteral("Sea ==$x^2$== el área y basta"));
}

void TestMathClipboard::cutTakesTheWholeFormula()
{
    Editor editor(QStringLiteral("ab $x^2+y$ cd"));
    QTextCursor c(editor.document());
    c.setPosition(4);
    c.setPosition(6, QTextCursor::KeepAnchor);
    editor.setTextCursor(c);
    editor.cut();
    QCOMPARE(editor.markdown(), QStringLiteral("ab  cd"));
}

void TestMathClipboard::droppedTextIsNotPartOfAFormula()
{
    QMimeData data;
    data.setText(QStringLiteral("SOL"));
    QStringList results;
    const auto dropped = [&](const char *md, int from, int to) {
        Editor editor(QString::fromUtf8(md));
        QTextCursor c(editor.document());
        c.setPosition(from);
        c.setPosition(to, QTextCursor::KeepAnchor);
        editor.setTextCursor(c);
        editor.insertFromMimeData(&data);
        results << editor.markdown();
    };
    dropped("a $x^2$ b", 4, 4);  // detrás
    dropped("a $x^2$ b", 3, 3);  // en medio
    dropped("a $x^2$ b", 3, 4);  // sobre una parte
    QCOMPARE(results, QStringList({QStringLiteral("a $x^2$SOL b"), QStringLiteral("a $x^2$SOL b"),
                                   QStringLiteral("a SOL b")}));
}

QTEST_MAIN(TestMathClipboard)
#include "tst_mathclipboard.moc"
