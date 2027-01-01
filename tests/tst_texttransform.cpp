#include <QtTest>

#include "texttransform.h"

// Pruebas de las transformaciones de texto puras (mdtext) que aplica el menú
// Editar sobre la selección.
class TestTextTransform : public QObject
{
    Q_OBJECT

private slots:
    void upperAndLower();
    void capitalizeWords();
    void capitalizeLowersRestOfWord();
    void capitalizeHandlesAccents();
    void capitalizeKeepsWordsWhole();
    void sortLinesAscending();
    void sortLinesDescending();
    void sortLinesIsStable();
    void sortSingleLineUnchanged();
    void smartTypographyDashesAndEllipsis();
    void smartTypographyQuotes();
    void smartTypographyOpeningQuotes();
};

void TestTextTransform::upperAndLower()
{
    QCOMPARE(mdtext::toUpper(QStringLiteral("Hola Mundo")), QStringLiteral("HOLA MUNDO"));
    QCOMPARE(mdtext::toLower(QStringLiteral("Hola Mundo")), QStringLiteral("hola mundo"));
}

void TestTextTransform::capitalizeWords()
{
    QCOMPARE(mdtext::capitalize(QStringLiteral("hola mundo feliz")),
             QStringLiteral("Hola Mundo Feliz"));
    // Los signos y espacios cuentan como frontera de palabra.
    QCOMPARE(mdtext::capitalize(QStringLiteral("uno-dos (tres)")),
             QStringLiteral("Uno-Dos (Tres)"));
}

void TestTextTransform::capitalizeLowersRestOfWord()
{
    QCOMPARE(mdtext::capitalize(QStringLiteral("hOLA MuNDo")),
             QStringLiteral("Hola Mundo"));
}

void TestTextTransform::capitalizeHandlesAccents()
{
    QCOMPARE(mdtext::capitalize(QStringLiteral("árbol ñandú")),
             QStringLiteral("Árbol Ñandú"));
}

void TestTextTransform::capitalizeKeepsWordsWhole()
{
    const auto capitalize = [](const char *s) { return mdtext::capitalize(QString::fromUtf8(s)); };
    QCOMPARE(capitalize("I DON'T know john’s, we'll 'try'"),
             QString::fromUtf8("I Don't Know John’s, We'll 'Try'"));
    QCOMPARE(capitalize("o'brien l'état"), QString::fromUtf8("O'Brien L'État"));
    QCOMPARE(capitalize("aujourd'hui AUJOURD’HUI quelqu'un rock'n'roll п'ять"),
             QString::fromUtf8("Aujourd'hui Aujourd’hui Quelqu'un Rock'n'roll П'ять"));
    QCOMPARE(capitalize("dell'arte qu'il d’or jusqu'à"),
             QString::fromUtf8("Dell'Arte Qu'Il D’Or Jusqu'À"));
    QCOMPARE(capitalize("3rd 3D h2o"), QStringLiteral("3rd 3D H2o"));
    QCOMPARE(capitalize("the 1990's and 90’s, MP3'S '2 uno'"),
             QString::fromUtf8("The 1990's And 90’s, Mp3's '2 Uno'"));
    // La tilde, aparte de su letra.
    QCOMPARE(capitalize("n\u0303u a\u0301rbol"), QString::fromUtf8("N\u0303u A\u0301rbol"));
}

void TestTextTransform::sortLinesAscending()
{
    QCOMPARE(mdtext::sortLines(QStringLiteral("banana\nmanzana\ncereza")),
             QStringLiteral("banana\ncereza\nmanzana"));
}

void TestTextTransform::sortLinesDescending()
{
    QCOMPARE(mdtext::sortLines(QStringLiteral("banana\nmanzana\ncereza"), false),
             QStringLiteral("manzana\ncereza\nbanana"));
}

void TestTextTransform::sortLinesIsStable()
{
    // Líneas iguales conservan su orden relativo (sufijo distinto tras el sort).
    const QString in = QStringLiteral("b\na\nb");
    QCOMPARE(mdtext::sortLines(in), QStringLiteral("a\nb\nb"));
}

void TestTextTransform::sortSingleLineUnchanged()
{
    QCOMPARE(mdtext::sortLines(QStringLiteral("una sola")), QStringLiteral("una sola"));
}

void TestTextTransform::smartTypographyDashesAndEllipsis()
{
    QCOMPARE(mdtext::smartTypography(QStringLiteral("a -- b")),
             QString::fromUtf8("a – b"));            // –
    QCOMPARE(mdtext::smartTypography(QStringLiteral("a --- b")),
             QString::fromUtf8("a — b"));            // —
    QCOMPARE(mdtext::smartTypography(QStringLiteral("espera...")),
             QString::fromUtf8("espera…"));          // …
}

void TestTextTransform::smartTypographyQuotes()
{
    QCOMPARE(mdtext::smartTypography(QStringLiteral("\"hola\"")),
             QString::fromUtf8("“hola”"));      // “hola”
    QCOMPARE(mdtext::smartTypography(QStringLiteral("don't")),
             QString::fromUtf8("don’t"));            // don’t
    QCOMPARE(mdtext::smartTypography(QStringLiteral("'hi'")),
             QString::fromUtf8("‘hi’"));        // ‘hi’
}

void TestTextTransform::smartTypographyOpeningQuotes()
{
    const auto smart = [](const char *s) { return mdtext::smartTypography(QString::fromUtf8(s)); };
    QCOMPARE(smart("¡\"Hola\"! ¿\"Qué\"? —\"Dijo\""), QString::fromUtf8("¡“Hola”! ¿“Qué”? —“Dijo”"));
    QCOMPARE(smart("\"'a'\" «\"x\"»"), QString::fromUtf8("“‘a’” «“x”»"));
    QCOMPARE(smart("\"Pero—\" dijo --\"¿sí?\""), QString::fromUtf8("“Pero—” dijo –“¿sí?”"));
    QCOMPARE(smart("*\"hola\"* \"*hola*\""), QString::fromUtf8("*“hola”* “*hola*”"));
    QCOMPARE(smart("valor \"\" x (\"\") f('')"), QString::fromUtf8("valor “” x (“”) f(‘’)"));
    QCOMPARE(smart("1939–'45 --\"45 años\""), QString::fromUtf8("1939–’45 –“45 años”"));
    QCOMPARE(smart("\"**a**\"b **\"c\"** —*\"d\"*"), QString::fromUtf8("“**a**”b **“c”** —*“d”*"));
    QCOMPARE(smart("\"Pero—\"dijo\n—\"sí\""), QString::fromUtf8("“Pero—”dijo\n—“sí”"));
}

QTEST_MAIN(TestTextTransform)
#include "tst_texttransform.moc"
