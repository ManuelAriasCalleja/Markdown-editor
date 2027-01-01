#include <QtTest>

#include <QTextFrame>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>

#include "diagramdoc.h"
#include "find.h"
#include "findreplacebar.h"

// Pruebas de la búsqueda pura (mdfind): recuento/localización de coincidencias,
// ordinal «N de M» y —como camino único que usa «Reemplazar todo»— la aplicación
// de reemplazos de atrás hacia adelante sobre un QTextDocument real.
class TestFind : public QObject
{
    Q_OBJECT
private slots:
    void regexCountsAccentedLettersAsLetters();
    void wholeWordWithSigns();
    void matchesNeverCrossCells_data();
    void matchesNeverCrossCells();
    void selectionWithHardSpaceIsFound();
    void regexGroups_data();
    void regexGroups();
    void groupsWithObjectsAreLeftAlone();
    void shiftFollowsEdits();
    void literalFindsAll();
    void caseInsensitiveByDefault();
    void caseSensitiveRespected();
    void wholeWordOnly();
    void regexMode();
    void emptyNeedleNoMatches();
    void invalidRegexNoMatches();
    void skipsEmptyMatches();
    void regexAnchorsMatchEveryLine();
    void regexStaysInItsLineUnlessAsked();
    void ordinalByStart();
    void firstFromWrapsAround();
    void lastBeforeWrapsAround();
    void replaceAllBackToFrontMatchesDocument();

    // Integración de la barra: contador «N de M», señal de resaltado y Reemplazar todo.
    void barCountLabelShowsOrdinal();
    void barEmitsHighlightMatches();
    void barReplaceAllReplacesAndRecounts();
    void diagramPreviewsAreNotSearched();

    // Buscar al teclear: siempre hay una coincidencia actual, al principio la primera.
    void typingSelectsFirstMatch();
    void typingSearchesFromTheCursor();
    void correctingTheTermStartsOver();
    void termWithoutMatchesRestoresTheCursor();
    void enterGoesOnFromTheFirstMatch();
    void replaceReplacesTheSelectedMatch();
    void changingEditorDoesNotMoveItsCursor();
    void editingRecountsMatches();
    void editingWithTheBarClosedClearsHighlight();
    void showingTheBarAgainKeepsTheRegex();
    void closingForgetsWhereTheSearchStarted();
    void typingOverTheMatchCountsAsMoving();
    void openingAndClosingLeavesTheCursorAlone();
    void openingWithoutTermDoesNotScroll();
    void highlightComesBackWithTheBar();
    void navigationCountsAndReplacesTheSame_data();
    void navigationCountsAndReplacesTheSame();
    void replaceAllIsNotQuadratic();
};

void TestFind::literalFindsAll()
{
    const auto m = mdfind::findAll(QStringLiteral("a.b.a.b"), QStringLiteral("a"),
                                   false, false, false);
    QCOMPARE(m.size(), 2);
    QCOMPARE(m.at(0).start, 0);
    QCOMPARE(m.at(0).length, 1);
    QCOMPARE(m.at(1).start, 4);
    // El punto es literal (no metacarácter) en modo no-regex.
    QCOMPARE(mdfind::findAll(QStringLiteral("axb"), QStringLiteral("a.b"), false, false, false)
                 .size(),
             0);
}

void TestFind::caseInsensitiveByDefault()
{
    QCOMPARE(mdfind::findAll(QStringLiteral("Hola HOLA hola"), QStringLiteral("hola"),
                             false, false, false)
                 .size(),
             3);
}

void TestFind::caseSensitiveRespected()
{
    QCOMPARE(mdfind::findAll(QStringLiteral("Hola HOLA hola"), QStringLiteral("hola"),
                             false, true, false)
                 .size(),
             1);
}

void TestFind::wholeWordOnly()
{
    // "sol" como palabra: casa "sol" pero no "solo" ni "girasol".
    const auto m = mdfind::findAll(QStringLiteral("sol solo girasol sol"),
                                   QStringLiteral("sol"), false, false, true);
    QCOMPARE(m.size(), 2);
    QCOMPARE(m.at(0).start, 0);
    QCOMPARE(m.at(1).start, 17);
}

void TestFind::regexMode()
{
    const auto m = mdfind::findAll(QStringLiteral("a1 b22 c333"), QStringLiteral("[a-z][0-9]+"),
                                   true, false, false);
    QCOMPARE(m.size(), 3);
    QCOMPARE(m.at(1).length, 3);  // "b22"
}

void TestFind::emptyNeedleNoMatches()
{
    QVERIFY(mdfind::findAll(QStringLiteral("texto"), QString(), false, false, false).isEmpty());
}

void TestFind::invalidRegexNoMatches()
{
    QVERIFY(mdfind::findAll(QStringLiteral("texto"), QStringLiteral("[unclosed"),
                            true, false, false)
                .isEmpty());
}

void TestFind::skipsEmptyMatches()
{
    // "a*" casa cadenas vacías por todas partes; solo cuentan las no vacías.
    const auto m = mdfind::findAll(QStringLiteral("baab"), QStringLiteral("a*"),
                                   true, false, false);
    QCOMPARE(m.size(), 1);
    QCOMPARE(m.at(0).start, 1);
    QCOMPARE(m.at(0).length, 2);
}

void TestFind::regexAnchorsMatchEveryLine()
{
    const auto m = mdfind::findAll(QStringLiteral("uno\ndos\nuno"), QStringLiteral("^uno$"),
                                   true, false, false);
    QCOMPARE(m.size(), 2);
    QCOMPARE(m.at(1).start, 8);
}

void TestFind::firstFromWrapsAround()
{
    const QList<mdfind::Match> m{{2, 1}, {5, 1}, {9, 1}};
    QCOMPARE(mdfind::firstFrom(m, 0).start, 2);
    QCOMPARE(mdfind::firstFrom(m, 5).start, 5);
    QCOMPARE(mdfind::firstFrom(m, 6).start, 9);
    QCOMPARE(mdfind::firstFrom(m, 10).start, 2);
}

void TestFind::regexStaysInItsLineUnlessAsked()
{
    const QString text = QStringLiteral("uno. \n\ndos  \ntres");
    const auto trailing = mdfind::findAll(text, QStringLiteral("\\s+$"), true, false, false);
    QCOMPARE(trailing.size(), 2);  // sin llevarse los saltos, que unirían los párrafos
    QCOMPARE(trailing.at(0).start, 4);
    QCOMPARE(trailing.at(0).length, 1);
    QCOMPARE(trailing.at(1).start, 10);
    QCOMPARE(trailing.at(1).length, 2);
    // Quien nombra el salto sí quiere pasar de línea.
    QCOMPARE(mdfind::findAll(text, QStringLiteral("\\n\\n"), true, false, false).size(), 1);
    QCOMPARE(mdfind::findAll(QStringLiteral("a\\nb"), QStringLiteral("a\\\\n"), true, false, false).size(), 1);
}

void TestFind::ordinalByStart()
{
    const auto m = mdfind::findAll(QStringLiteral("a.a.a"), QStringLiteral("a"),
                                   false, false, false);
    QCOMPARE(mdfind::matchOrdinal(m, 0), 1);
    QCOMPARE(mdfind::matchOrdinal(m, 2), 2);
    QCOMPARE(mdfind::matchOrdinal(m, 4), 3);
    QCOMPARE(mdfind::matchOrdinal(m, 1), 0);  // el cursor no está sobre una coincidencia
    QCOMPARE(mdfind::matchOrdinal({}, 0), 0);
}

void TestFind::lastBeforeWrapsAround()
{
    const QList<mdfind::Match> m{{2, 1}, {5, 1}, {9, 1}};
    QCOMPARE(mdfind::lastBefore(m, 20).start, 9);
    QCOMPARE(mdfind::lastBefore(m, 9).start, 5);
    QCOMPARE(mdfind::lastBefore(m, 6).start, 5);
    QCOMPARE(mdfind::lastBefore(m, 2).start, 9);
}

void TestFind::replaceAllBackToFrontMatchesDocument()
{
    // Verifica el mapeo offset-de-texto-plano → posición-de-documento y el
    // reemplazo de atrás hacia adelante (lo que hará FindReplaceBar::replaceAll).
    QTextDocument doc;
    doc.setPlainText(QStringLiteral("aXaXa"));
    const auto matches = mdfind::findAll(doc.toPlainText(), QStringLiteral("a"),
                                         false, false, false);
    QCOMPARE(matches.size(), 3);
    QTextCursor group(&doc);
    group.beginEditBlock();
    for (int i = matches.size() - 1; i >= 0; --i) {
        QTextCursor c(&doc);
        c.setPosition(matches.at(i).start);
        c.setPosition(matches.at(i).start + matches.at(i).length, QTextCursor::KeepAnchor);
        c.insertText(QStringLiteral("bb"));
    }
    group.endEditBlock();
    QCOMPARE(doc.toPlainText(), QStringLiteral("bbXbbXbb"));
}

void TestFind::barCountLabelShowsOrdinal()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("a a a"));  // 3 coincidencias de "a", cursor en 0
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("a"));  // dispara updateMatches
    // El cursor está en la posición 0, que es el inicio de la 1.ª coincidencia.
    QCOMPARE(bar.m_countLabel->text(), QStringLiteral("1 de 3"));
    // Sin término: el contador se limpia.
    bar.m_findEdit->clear();
    QVERIFY(bar.m_countLabel->text().isEmpty());
}

void TestFind::barEmitsHighlightMatches()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno dos uno"));
    FindReplaceBar bar(&ed);
    QList<mdfind::Match> captured;
    bool emitted = false;
    QObject::connect(&bar, &FindReplaceBar::highlightMatches, &bar,
                     [&](const QList<mdfind::Match> &m) { captured = m; emitted = true; });
    bar.m_findEdit->setText(QStringLiteral("uno"));
    QVERIFY(emitted);
    QCOMPARE(captured.size(), 2);
}

void TestFind::barReplaceAllReplacesAndRecounts()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("a a a"));
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("a"));
    bar.m_replaceEdit->setText(QStringLiteral("bb"));
    bar.replaceAll();
    QCOMPARE(ed.toPlainText(), QStringLiteral("bb bb bb"));
    // Ya no queda "a": el contador lo refleja.
    QCOMPARE(bar.m_countLabel->text(), QStringLiteral("Sin coincidencias"));
}

// Reemplazar en el aviso de un diagrama lo cambiaba, y pasaba a ser texto del archivo.
void TestFind::diagramPreviewsAreNotSearched()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("no\naviso: no está, no\nno"));
    QTextBlockFormat format;
    format.setProperty(mddiagram::PreviewBlockProperty, true);
    QTextCursor(ed.document()->findBlockByNumber(1)).setBlockFormat(format);
    FindReplaceBar bar(&ed);
    bar.findChild<QLineEdit *>(QStringLiteral("findEdit"))->setText(QStringLiteral("no"));
    bar.findChild<QLineEdit *>(QStringLiteral("replaceEdit"))->setText(QStringLiteral("sí"));
    bar.replaceAll();
    QCOMPARE(ed.toPlainText(), QStringLiteral("sí\naviso: no está, no\nsí"));

    // Con una regex, cada sitio lleva lo suyo aunque se haya saltado el aviso.
    ed.setPlainText(QStringLiteral("x1\naviso x2\nx3"));
    QTextCursor(ed.document()->findBlockByNumber(1)).setBlockFormat(format);
    bar.m_regexCheck->setChecked(true);
    bar.m_findEdit->setText(QStringLiteral("x(\\d)"));
    bar.m_replaceEdit->setText(QStringLiteral("y$1"));
    bar.replaceAll();
    QCOMPARE(ed.toPlainText(), QStringLiteral("y1\naviso x2\ny3"));
}

static QPair<int, int> selectionOf(const QTextEdit &ed)
{
    return {ed.textCursor().selectionStart(), ed.textCursor().selectionEnd()};
}

static void putCursor(QTextEdit &ed, int position)
{
    QTextCursor c = ed.textCursor();
    c.setPosition(position);
    ed.setTextCursor(c);
}

void TestFind::typingSelectsFirstMatch()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("xx uno dos uno"));
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("uno"));
    QCOMPARE(selectionOf(ed), qMakePair(3, 6));
    QCOMPARE(bar.m_countLabel->text(), QStringLiteral("1 de 2"));
}

void TestFind::typingSearchesFromTheCursor()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno dos uno"));
    putCursor(ed, 5);
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("uno"));
    QCOMPARE(selectionOf(ed), qMakePair(8, 11));
    bar.m_findEdit->setText(QStringLiteral("dos"));  // no hay más adelante: da la vuelta
    putCursor(ed, 9);
    bar.m_findEdit->setText(QStringLiteral("do"));
    QCOMPARE(selectionOf(ed), qMakePair(4, 6));
}

void TestFind::correctingTheTermStartsOver()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("ca ce ca cex"));
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("cex"));
    QCOMPARE(selectionOf(ed), qMakePair(9, 12));
    bar.m_findEdit->setText(QStringLiteral("c"));  // no desde donde se quedó
    QCOMPARE(selectionOf(ed), qMakePair(0, 1));
}

void TestFind::termWithoutMatchesRestoresTheCursor()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno dos tres"));
    putCursor(ed, 2);
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("tres"));
    QCOMPARE(selectionOf(ed), qMakePair(8, 12));
    bar.m_findEdit->setText(QStringLiteral("tresx"));
    QCOMPARE(selectionOf(ed), qMakePair(2, 2));
    bar.m_findEdit->clear();
    QCOMPARE(selectionOf(ed), qMakePair(2, 2));
}

void TestFind::enterGoesOnFromTheFirstMatch()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno uno uno"));
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("un"));
    QTest::keyClick(bar.m_findEdit, Qt::Key_Return);
    QCOMPARE(bar.m_countLabel->text(), QStringLiteral("2 de 3"));
    // Y al seguir tecleando se parte de ahí, no del principio.
    bar.m_findEdit->setText(QStringLiteral("uno"));
    QCOMPARE(selectionOf(ed), qMakePair(4, 7));
}

void TestFind::replaceReplacesTheSelectedMatch()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno uno"));
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("uno"));
    bar.m_replaceEdit->setText(QStringLiteral("dos"));
    bar.replaceOne();
    QCOMPARE(ed.toPlainText(), QStringLiteral("dos uno"));
    QCOMPARE(selectionOf(ed), qMakePair(4, 7));
}

void TestFind::changingEditorDoesNotMoveItsCursor()
{
    QTextEdit first, second;
    first.setPlainText(QStringLiteral("uno"));
    second.setPlainText(QStringLiteral("dos uno"));
    putCursor(second, 1);
    FindReplaceBar bar(&first);
    bar.show();
    bar.m_findEdit->setText(QStringLiteral("uno"));
    bar.setEditor(&second);
    QCOMPARE(selectionOf(second), qMakePair(1, 1));
    bar.m_findEdit->setText(QStringLiteral("un"));
    QCOMPARE(selectionOf(second), qMakePair(4, 6));
}

void TestFind::editingRecountsMatches()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno uno"));
    FindReplaceBar bar(&ed);
    bar.show();
    bar.m_findEdit->setText(QStringLiteral("uno"));
    putCursor(ed, 7);
    ed.insertPlainText(QStringLiteral(" uno"));
    QTRY_COMPARE(bar.m_countLabel->text(), QStringLiteral("3 coincidencia(s)"));
    QCOMPARE(selectionOf(ed), qMakePair(11, 11));  // sin mover el cursor de quien escribe
}

void TestFind::editingWithTheBarClosedClearsHighlight()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno uno"));
    FindReplaceBar bar(&ed);
    bar.m_findEdit->setText(QStringLiteral("uno"));
    bar.closeBar();
    qsizetype shown = -1;
    QObject::connect(&bar, &FindReplaceBar::highlightMatches, &bar,
                     [&](const QList<mdfind::Match> &m) { shown = m.size(); });
    bar.findAgain();
    QCOMPARE(shown, 2);
    ed.insertPlainText(QStringLiteral("x"));
    QTRY_COMPARE(shown, 0);
}

void TestFind::showingTheBarAgainKeepsTheRegex()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("a 123 b 45"));
    FindReplaceBar bar(&ed);
    bar.showFind();
    bar.m_regexCheck->setChecked(true);
    bar.m_findEdit->setText(QStringLiteral("\\d+(?= b)"));
    QCOMPARE(selectionOf(ed), qMakePair(2, 5));
    bar.showReplace();  // lo seleccionado es la coincidencia, no un término nuevo
    QCOMPARE(bar.m_findEdit->text(), QStringLiteral("\\d+(?= b)"));
    bar.closeBar();
    bar.showFind();
    QCOMPARE(bar.m_findEdit->text(), QStringLiteral("\\d+(?= b)"));
}

void TestFind::closingForgetsWhereTheSearchStarted()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("foo capitulo foo"));
    FindReplaceBar bar(&ed);
    bar.showFind();
    bar.m_findEdit->setText(QStringLiteral("capitulo"));
    bar.closeBar();
    bar.showFind();
    bar.m_findEdit->setText(QStringLiteral("foo"));
    QCOMPARE(selectionOf(ed), qMakePair(13, 16));  // desde donde está, no desde el principio
}

void TestFind::typingOverTheMatchCountsAsMoving()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("inicio uno fin"));
    FindReplaceBar bar(&ed);
    bar.showFind();
    bar.m_findEdit->setText(QStringLiteral("uno"));
    ed.insertPlainText(QStringLiteral("dos y tres"));  // con la barra abierta
    bar.m_findEdit->clear();
    QCOMPARE(selectionOf(ed), qMakePair(17, 17));
}

void TestFind::openingAndClosingLeavesTheCursorAlone()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno\ndos\ntres"));
    FindReplaceBar bar(&ed);
    bar.showFind();
    bar.m_findEdit->setText(QStringLiteral("dos"));
    bar.closeBar();
    putCursor(ed, 3);

    bar.showFind();  // con el término de antes, también hay una coincidencia actual
    QCOMPARE(selectionOf(ed), qMakePair(4, 7));
    bar.closeBar();  // pero nadie ha buscado nada: de vuelta a donde se estaba escribiendo
    QCOMPARE(selectionOf(ed), qMakePair(3, 3));

    ed.selectAll();
    bar.showReplace();
    bar.closeBar();
    QCOMPARE(selectionOf(ed), qMakePair(0, 12));

    // Si se ha buscado, el cursor se queda en lo encontrado.
    putCursor(ed, 0);
    bar.showFind();
    bar.findNext();
    bar.closeBar();
    QCOMPARE(selectionOf(ed), qMakePair(4, 7));
}

void TestFind::openingWithoutTermDoesNotScroll()
{
    QTextEdit ed;
    ed.resize(300, 100);
    ed.setPlainText(QStringLiteral("línea\n").repeated(200));
    ed.show();
    FindReplaceBar bar(&ed);
    ed.verticalScrollBar()->setValue(ed.verticalScrollBar()->maximum());
    const int before = ed.verticalScrollBar()->value();
    QVERIFY(before > 0);
    bar.showFind();
    bar.m_regexCheck->setChecked(true);
    QCOMPARE(ed.verticalScrollBar()->value(), before);
}

void TestFind::highlightComesBackWithTheBar()
{
    // El modo sin distracciones la esconde sin cerrarla y luego la vuelve a mostrar.
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno uno"));
    FindReplaceBar bar(&ed);
    bar.showFind();
    bar.m_findEdit->setText(QStringLiteral("uno"));
    qsizetype shown = -1;
    QObject::connect(&bar, &FindReplaceBar::highlightMatches, &bar,
                     [&](const QList<mdfind::Match> &m) { shown = m.size(); });
    bar.hide();
    putCursor(ed, 0);
    ed.insertPlainText(QStringLiteral("x "));
    QTRY_COMPARE(shown, 0);
    bar.show();
    QTRY_COMPARE(shown, 2);
}

void TestFind::navigationCountsAndReplacesTheSame_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("term");
    QTest::addColumn<bool>("regex");
    QTest::addColumn<bool>("whole");
    QTest::addColumn<QString>("replaced");
    QTest::newRow("palabra completa") << "uno_dos uno" << "uno" << false << true << "uno_dos X";
    QTest::newRow("mira adelante") << "uno, uno" << "uno(?=,)" << true << false << "X, uno";
    QTest::newRow("mira atrás") << "uno xuno" << "(?<=x)uno" << true << false << "uno xX";
    QTest::newRow("principio de línea") << "a uno\nuno" << "^uno" << true << false << "a uno\nX";
    QTest::newRow("salto") << "a\nb" << "\\n" << true << false << "aXb";
}

void TestFind::navigationCountsAndReplacesTheSame()
{
    QFETCH(QString, text);
    QFETCH(QString, term);
    QFETCH(bool, regex);
    QFETCH(bool, whole);
    QFETCH(QString, replaced);
    QTextEdit ed;
    ed.setPlainText(text);
    FindReplaceBar bar(&ed);
    bar.m_regexCheck->setChecked(regex);
    bar.m_wholeWordCheck->setChecked(whole);
    bar.m_findEdit->setText(term);
    bar.m_replaceEdit->setText(QStringLiteral("X"));
    const auto only = selectionOf(ed);
    QCOMPARE(bar.m_countLabel->text(), QStringLiteral("1 de 1"));
    bar.findNext();  // solo hay una: da la vuelta y se queda
    QCOMPARE(selectionOf(ed), only);
    bar.findPrev();
    QCOMPARE(selectionOf(ed), only);
    bar.replaceOne();
    QCOMPARE(ed.toPlainText(), replaced);
}

void TestFind::replaceAllIsNotQuadratic()
{
    // Cada marca es un cursor que Qt recoloca en cada sustitución.
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("uno dos\n").repeated(4000));
    FindReplaceBar bar(&ed);
    bool cleared = false;
    qsizetype shown = -1;
    QObject::connect(&bar, &FindReplaceBar::highlightMatches, &bar,
                     [&](const QList<mdfind::Match> &m) { shown = m.size(); });
    QObject::connect(ed.document(), &QTextDocument::contentsChanged, &bar,
                     [&] { cleared = shown == 0; });
    bar.m_findEdit->setText(QStringLiteral("uno"));
    QCOMPARE(shown, 4000);
    bar.replaceAll();
    QVERIFY(cleared);
    QCOMPARE(ed.toPlainText().count(QStringLiteral("uno")), 0);
}

void TestFind::regexCountsAccentedLettersAsLetters()
{
    const QString text = QStringLiteral("El año pasado");
    QCOMPARE(mdfind::findAll(text, QStringLiteral("\\w+"), true, false, false).size(), 3);
    QVERIFY(mdfind::findAll(text, QStringLiteral("\\bo\\b"), true, false, false).isEmpty());
}

void TestFind::wholeWordWithSigns()
{
    const auto count = [](const char *text, const char *needle, bool regex = false) {
        return mdfind::findAll(QString::fromUtf8(text), QString::fromUtf8(needle), regex, false,
                               true).size();
    };
    QCOMPARE(count("C++ y C y C#", "C++"), 1);
    QCOMPARE(count("C++ y C y C#", "C#"), 1);
    QCOMPARE(count("ABC++ y C++", "C++"), 1);  // por el lado de la letra sí hay borde
    QCOMPARE(count("(año) años", "(año)"), 1);
    QCOMPARE(count("a-b", "-b"), 1);
    QCOMPARE(count("sol solo", "sol?", true), 1);
}

void TestFind::matchesNeverCrossCells_data()
{
    QTest::addColumn<QString>("term");
    QTest::addColumn<QString>("result");
    // Los párrafos sueltos sí se unen; la tabla se queda entera.
    QTest::newRow("salto") << "\\n" << "Lista:\na\nb\nc\nd\n_fin uno_fin dos";
    QTest::newRow("de fuera adentro") << ":\\na" << "Lista:\na\nb\nc\nd\n\nfin uno\nfin dos";
    QTest::newRow("dos celdas") << "b\\nc" << "Lista:\na\nb\nc\nd\n\nfin uno\nfin dos";
    QTest::newRow("todo") << "[^x]+" << "_\n_\n_\n_\n_\n\n_\n_";
}

void TestFind::matchesNeverCrossCells()
{
    QFETCH(QString, term);
    QFETCH(QString, result);
    const QString md =
        QStringLiteral("Lista:\n\n| a | b |\n|---|---|\n| c | d |\n\nfin uno\n\nfin dos\n");
    for (const bool all : {true, false}) {
        QTextEdit ed;
        ed.setMarkdown(md);
        FindReplaceBar bar(&ed);
        bar.m_regexCheck->setChecked(true);
        bar.m_findEdit->setText(term);
        bar.m_replaceEdit->setText(QStringLiteral("_"));
        if (all)
            bar.replaceAll();
        for (int i = 0; !all && i < 10; ++i)
            bar.replaceOne();
        if (all || !term.startsWith(QLatin1Char('[')))  // `_` también casa: de uno en uno, sigue
            QCOMPARE(ed.toPlainText(), result);
        QVERIFY(ed.document()->rootFrame()->childFrames().size() == 1);
    }
}

void TestFind::selectionWithHardSpaceIsFound()
{
    QTextEdit ed;
    ed.setPlainText(QStringLiteral("un 10\u00A0% y un 10 %"));
    QTextCursor c = ed.textCursor();
    c.setPosition(3);
    c.setPosition(7, QTextCursor::KeepAnchor);
    ed.setTextCursor(c);
    FindReplaceBar bar(&ed);
    bar.showFind();
    QCOMPARE(bar.m_countLabel->text(), QStringLiteral("1 de 2"));

    // Lo que ocupa más de una línea no es un término.
    ed.setPlainText(QStringLiteral("a\u2028b"));
    ed.selectAll();
    bar.closeBar();
    bar.showFind();
    QVERIFY(!bar.m_findEdit->text().contains(QLatin1Char('b')));
}

void TestFind::regexGroups_data()
{
    QTest::addColumn<QString>("term");
    QTest::addColumn<QString>("replacement");
    QTest::addColumn<bool>("regex");
    QTest::addColumn<QString>("result");
    const QString two = QStringLiteral("(\\w+) (\\w+)");
    QTest::newRow("grupos") << two << "$2, \\1" << true << "Pérez, Juan";
    QTest::newRow("todo") << two << "<$0>" << true << "<Juan Pérez>";
    QTest::newRow("con barra") << two << "\\$1 \\\\2" << true << "$1 \\2";
    QTest::newRow("sin ese grupo") << two << "$3 \\9 $x $" << true << "$3 \\9 $x $";
    QTest::newRow("grupo y cifra") << two << "$12" << true << "Juan2";
    QTest::newRow("sin capturar") << "(x)?Juan" << "[$1]" << true << "[] Pérez";
    QTest::newRow("mira atrás") << "(?<=Juan )(P)" << "$1$1" << true << "Juan PPérez";
    QTest::newRow("literal") << "Juan" << "$0" << false << "$0 Pérez";
}

void TestFind::regexGroups()
{
    QFETCH(QString, term);
    QFETCH(QString, replacement);
    QFETCH(bool, regex);
    QFETCH(QString, result);
    for (const bool all : {true, false}) {
        QTextEdit ed;
        ed.setPlainText(QStringLiteral("Juan Pérez"));
        FindReplaceBar bar(&ed);
        bar.m_regexCheck->setChecked(regex);
        bar.m_findEdit->setText(term);
        bar.m_replaceEdit->setText(replacement);
        if (all)
            bar.replaceAll();
        else
            bar.replaceOne();
        QCOMPARE(ed.toPlainText(), result);
    }
    // El espacio duro capturado sigue siéndolo.
    QCOMPARE(mdfind::replacements(QStringLiteral("10\u00A0%"), QStringLiteral("(.+)"), true, false,
                                  false, QStringLiteral("$1.")),
             QStringList{QStringLiteral("10\u00A0%.")});
}

void TestFind::groupsWithObjectsAreLeftAlone()
{
    // Una imagen es un solo carácter: puesta como texto, se perdería.
    QTextEdit ed;
    ed.setMarkdown(QStringLiteral("a ![logo](x.png) b"));
    FindReplaceBar bar(&ed);
    bar.m_regexCheck->setChecked(true);
    bar.m_findEdit->setText(QStringLiteral("a (.) b"));
    bar.m_replaceEdit->setText(QStringLiteral("$1"));
    bar.replaceOne();
    bar.replaceAll();
    QVERIFY(ed.toMarkdown().contains(QStringLiteral("a ![logo](x.png) b")));
}

void TestFind::shiftFollowsEdits()
{
    const auto shifted = [](int position, int removed, int added) {
        QList<mdfind::Match> m{{2, 3}, {10, 3}};
        mdfind::shift(m, position, removed, added);
        QList<int> out;
        for (const mdfind::Match &one : m)
            out << one.start << one.length;
        return out;
    };
    QCOMPARE(shifted(0, 0, 4), (QList<int>{6, 3, 14, 3}));
    QCOMPARE(shifted(2, 0, 1), (QList<int>{3, 3, 11, 3}));   // justo delante
    QCOMPARE(shifted(5, 0, 1), (QList<int>{2, 3, 11, 3}));   // justo detrás
    QCOMPARE(shifted(3, 0, 1), (QList<int>{2, 4, 11, 3}));   // dentro
    QCOMPARE(shifted(6, 2, 0), (QList<int>{2, 3, 8, 3}));
    QCOMPARE(shifted(1, 5, 0), (QList<int>{1, 0, 5, 3}));    // se ha borrado
    QCOMPARE(shifted(0, 20, 20), (QList<int>{2, 3, 10, 3})); // solo el formato
}

QTEST_MAIN(TestFind)
#include "tst_find.moc"
