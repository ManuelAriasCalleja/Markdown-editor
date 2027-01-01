#include <QtTest>

#include <QTextLayout>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextEdit>

#include "themespec.h"
#include "codehighlighter.h"
#include "admonitions.h"
#include "markdownrender.h"
#include "tableedit.h"

class TestAdmonitions : public QObject
{
    Q_OBJECT
private slots:
    void titleFollowsTheTheme();
    void detectsAllTypes();
    void rejectsNonMarkers();
    void caseInsensitiveAndSpaces();
    void detectsMarkerAsFirstLineOfBlock();
    void unescapeOnlyOnQuoteLines();
    void roundTripsThroughDocumentMarkdown();
    void skeletonHasMarkerAndBlankQuoteLine();
    void savedAsWritten_data();
    void savedAsWritten();
    void insertedNextToAnother();
};

void TestAdmonitions::detectsAllTypes()
{
    QCOMPARE(mdadmonition::markerKeyword(QStringLiteral("[!NOTE]")), QStringLiteral("NOTE"));
    QCOMPARE(mdadmonition::markerKeyword(QStringLiteral("[!TIP]")), QStringLiteral("TIP"));
    QCOMPARE(mdadmonition::markerKeyword(QStringLiteral("[!IMPORTANT]")), QStringLiteral("IMPORTANT"));
    QCOMPARE(mdadmonition::markerKeyword(QStringLiteral("[!WARNING]")), QStringLiteral("WARNING"));
    QCOMPARE(mdadmonition::markerKeyword(QStringLiteral("[!CAUTION]")), QStringLiteral("CAUTION"));
    QCOMPARE(mdadmonition::types().size(), 5);
}

void TestAdmonitions::rejectsNonMarkers()
{
    QVERIFY(mdadmonition::markerKeyword(QString()).isEmpty());
    QVERIFY(mdadmonition::markerKeyword(QStringLiteral("texto normal")).isEmpty());
    QVERIFY(mdadmonition::markerKeyword(QStringLiteral("[!UNKNOWN]")).isEmpty());
    QVERIFY(mdadmonition::markerKeyword(QStringLiteral("[NOTE]")).isEmpty());
    QVERIFY(mdadmonition::markerKeyword(QStringLiteral("[!NOTE] con texto detrás")).isEmpty());
}

void TestAdmonitions::caseInsensitiveAndSpaces()
{
    QCOMPARE(mdadmonition::markerKeyword(QStringLiteral("[!note]")), QStringLiteral("NOTE"));
    QCOMPARE(mdadmonition::markerKeyword(QStringLiteral("  [!Warning]  ")), QStringLiteral("WARNING"));
}

void TestAdmonitions::detectsMarkerAsFirstLineOfBlock()
{
    // Dentro de un QTextBlock, los saltos internos son U+2028/U+2029.
    const QString block = QStringLiteral("[!NOTE]") + QChar(QChar::LineSeparator)
                          + QStringLiteral("contenido");
    QCOMPARE(mdadmonition::markerKeyword(block), QStringLiteral("NOTE"));
}

void TestAdmonitions::unescapeOnlyOnQuoteLines()
{
    // En línea de cita: se quita la barra.
    QCOMPARE(mdadmonition::unescapeMarkers(QStringLiteral("> \\[!NOTE]")),
             QStringLiteral("> [!NOTE]"));
    QCOMPARE(mdadmonition::unescapeMarkers(QStringLiteral("> \\[!warning]\n> hola")),
             QStringLiteral("> [!warning]\n> hola"));
    // Fuera de una cita: no se toca (podría ser texto literal a propósito).
    QCOMPARE(mdadmonition::unescapeMarkers(QStringLiteral("texto \\[!NOTE] suelto")),
             QStringLiteral("texto \\[!NOTE] suelto"));
}

void TestAdmonitions::roundTripsThroughDocumentMarkdown()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("> [!NOTE]\n>\n> Cuerpo del aviso.\n"));
    mdadmonition::renderAdmonitionsInDocument(&doc);  // el estilo no debe romper nada
    const QString md = mdtable::documentMarkdown(&doc);
    // El marcador sobrevive SIN escape (apto para GitHub).
    QVERIFY(md.contains(QStringLiteral("> [!NOTE]")));
    QVERIFY(!md.contains(QStringLiteral("\\[!NOTE]")));
    QVERIFY(md.contains(QStringLiteral("Cuerpo del aviso.")));
}

void TestAdmonitions::skeletonHasMarkerAndBlankQuoteLine()
{
    const QString s = mdadmonition::skeleton(QStringLiteral("TIP"));
    QVERIFY(s.startsWith(QStringLiteral("> [!TIP]\n")));
    // Línea de cita en blanco para separar marcador y contenido en bloques.
    QVERIFY(s.contains(QStringLiteral("\n>\n")));
}

void TestAdmonitions::savedAsWritten_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("shown");  // cuántos avisos se ven como tales
    QTest::newRow("pegado") << "> [!NOTE]\n> texto" << 1;
    QTest::newRow("separado") << "> [!NOTE]\n>\n> texto" << 1;
    QTest::newRow("dos párrafos") << "> [!NOTE]\n> uno\n>\n> dos" << 1;
    QTest::newRow("minúsculas") << "> [!note]\n> texto" << 1;
    QTest::newRow("con formato") << "> [!TIP]\n> **a** `b` [c](d.md)" << 1;
    QTest::newRow("lista") << "> [!TIP]\n> - a\n> - b" << 1;
    QTest::newRow("lista desde uno") << "> [!TIP]\n> 1.  a\n> 2.  b" << 1;
    QTest::newRow("código") << "> [!TIP]\n> ```\n> c\n> ```" << 1;
    QTest::newRow("tabla") << "> [!TIP]\n> |a|b|\n> |---|---|\n> |1|2|" << 1;
    QTest::newRow("fórmula") << "> [!TIP]\n> $x^2$ y" << 1;
    QTest::newRow("seguidos") << "> [!NOTE]\n> a\n\n> [!TIP]\n> b\n\n> [!CAUTION]\n>\n> c" << 3;
    QTest::newRow("tras código") << "> ```\n> c\n> ```\n\n> [!TIP]\n> b" << 1;
    QTest::newRow("tras una cita") << "> a\n\n> [!TIP]\n> b" << 1;
    QTest::newRow("en la misma cita") << "> a\n>\n> [!TIP]\n> b" << 1;
    QTest::newRow("de segundo nivel") << "> > [!NOTE]\n> > a\n>\n> > [!TIP]\n> > b" << 2;
    QTest::newRow("en una lista") << "- a\n\n  > [!NOTE]\n  > b" << 1;
    QTest::newRow("a media frase") << "> a \\[!NOTE] b" << 0;
    QTest::newRow("escapado") << "> \\[!NOTE]\n>\n> a" << 0;
    QTest::newRow("en código, vallado") << "```\n> [!NOTE]\n> a\n```" << 0;
    QTest::newRow("en código, sangrado") << "a\n\n    > [!NOTE]\n    > b" << 0;
}

void TestAdmonitions::savedAsWritten()
{
    QFETCH(QString, md);
    QFETCH(int, shown);
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, md);
    int found = 0;
    for (QTextBlock b = edit.document()->begin(); b.isValid(); b = b.next())
        found += !mdadmonition::markerKeyword(b.text()).isEmpty()
                 && b.blockFormat().background().style() != Qt::NoBrush;
    QCOMPARE(found, shown);
    QString saved = mdtable::documentMarkdown(edit.document());
    static const QRegularExpression trailing(QStringLiteral(" +(?=\n|$)"));
    saved.remove(trailing);
    saved.replace(QLatin1String("\n\n\n"), QLatin1String("\n\n"));
    saved = saved.trimmed();
    if (saved.endsWith(QLatin1String("\n>")))  // la deja Qt detrás de una lista
        saved.chop(2);
    QCOMPARE(saved, md);
}

// El que se añade con el menú detrás de otro también tiene que ser un aviso aparte.
void TestAdmonitions::insertedNextToAnother()
{
    QTextEdit edit;
    mdrender::setMarkdownWithExtensions(&edit, QStringLiteral("> [!NOTE]\n> a"));
    QTextCursor c(edit.document());
    c.movePosition(QTextCursor::End);
    c.insertBlock();
    c.insertText(QStringLiteral("[!TIP]"));
    c.insertBlock();
    c.insertText(QStringLiteral("b"));
    const QString saved = mdtable::documentMarkdown(edit.document());
    QVERIFY2(saved.startsWith(QStringLiteral("> [!NOTE]\n> a\n\n> [!TIP]\n")), qPrintable(saved));
}

// En pantalla lo pinta el resaltador, para que siga al tema; en el documento está el del papel.
void TestAdmonitions::titleFollowsTheTheme()
{
    QTextDocument doc;
    doc.setMarkdown(QStringLiteral("> [!NOTE]\n>\n> Cuerpo.\n\n[!NOTE] suelto"));
    mdadmonition::renderAdmonitionsInDocument(&doc);
    CodeBlockHighlighter highlighter(&doc);
    const auto shown = [&doc] {
        const auto formats = doc.firstBlock().layout()->formats();
        return formats.isEmpty() ? QColor() : formats.constFirst().format.foreground().color();
    };
    for (const auto id : {mdtheme::ThemeId::Light, mdtheme::ThemeId::Dark}) {
        const mdtheme::ThemeSpec &spec = mdtheme::specFor(id);
        mdtheme::SyntaxColors colors = spec.syntax;
        colors.page = spec.base;
        highlighter.setSyntaxColors(colors);
        highlighter.rehighlight();
        QCOMPARE(shown(), mdadmonition::titleColor(QStringLiteral("NOTE"), spec.base));
        QVERIFY(doc.lastBlock().layout()->formats().isEmpty());
    }
    QTextCursor c(&doc);
    c.movePosition(QTextCursor::NextCharacter);
    QCOMPARE(c.charFormat().foreground().color(),
             mdadmonition::titleColor(QStringLiteral("NOTE"), Qt::white));
}

QTEST_MAIN(TestAdmonitions)
#include "tst_admonitions.moc"
