#include <QtTest>

#include "markdowntidy.h"

class TestMarkdownTidy : public QObject
{
    Q_OBJECT

private slots:
    void stripsTrailingWhitespace();
    void preservesHardBreak();
    void collapsesBlankLines();
    void normalizesHeadingSpacing();
    void normalizesBullets();
    void preservesThematicBreaks();
    void leavesCodeFenceContentUntouched();
    void longFenceEmbeddingShorterFenceUntouched();
    void trimsEdgesAndEndsWithSingleNewline();
    void leavesLiteralBlocksUntouched_data();
    void leavesLiteralBlocksUntouched();
    void keepsListStructure_data();
    void keepsListStructure();
};

void TestMarkdownTidy::stripsTrailingWhitespace()
{
    // Un solo espacio o tabuladores finales se quitan (2+ espacios = salto duro,
    // ver preservesHardBreak).
    QCOMPARE(mdtidy::tidy(QStringLiteral("hola \nadiós\t\n")),
             QStringLiteral("hola\nadiós\n"));
}

void TestMarkdownTidy::preservesHardBreak()
{
    // Dos espacios finales = salto duro: se conservan (exactamente dos).
    QCOMPARE(mdtidy::tidy(QStringLiteral("línea  \nsiguiente\n")),
             QStringLiteral("línea  \nsiguiente\n"));
    // Tres o más también se normalizan a dos.
    QCOMPARE(mdtidy::tidy(QStringLiteral("línea    \nx\n")),
             QStringLiteral("línea  \nx\n"));
}

void TestMarkdownTidy::collapsesBlankLines()
{
    QCOMPARE(mdtidy::tidy(QStringLiteral("a\n\n\n\nb\n")),
             QStringLiteral("a\n\nb\n"));
}

void TestMarkdownTidy::normalizesHeadingSpacing()
{
    QCOMPARE(mdtidy::tidy(QStringLiteral("##   Título\n")), QStringLiteral("## Título\n"));
    // Sin espacio tras los # no es encabezado: se deja igual.
    QCOMPARE(mdtidy::tidy(QStringLiteral("##Texto\n")), QStringLiteral("##Texto\n"));
}

void TestMarkdownTidy::normalizesBullets()
{
    QCOMPARE(mdtidy::tidy(QStringLiteral("* uno\n* dos\n*   tres\n")),
             QStringLiteral("- uno\n- dos\n- tres\n"));
    // Conserva la sangría de las viñetas anidadas.
    QCOMPARE(mdtidy::tidy(QStringLiteral("- a\n  * b\n")),
             QStringLiteral("- a\n  - b\n"));
}

void TestMarkdownTidy::preservesThematicBreaks()
{
    QCOMPARE(mdtidy::tidy(QStringLiteral("a\n\n---\n\nb\n")),
             QStringLiteral("a\n\n---\n\nb\n"));
    QCOMPARE(mdtidy::tidy(QStringLiteral("* * *\n")), QStringLiteral("* * *\n"));
}

void TestMarkdownTidy::leavesCodeFenceContentUntouched()
{
    // Dentro del fence: espacios finales, viñetas y líneas en blanco intactas.
    const QString in = QStringLiteral("```\n* no es viñeta   \n\n\nx\n```\n");
    QCOMPARE(mdtidy::tidy(in), in);
}

void TestMarkdownTidy::longFenceEmbeddingShorterFenceUntouched()
{
    // Un fence de 4 backticks que contiene un ejemplo de 3 backticks: el ``` interno
    // NO cierra el fence (run < apertura), así que su contenido (viñetas, espacios
    // finales) se conserva intacto.
    const QString in = QStringLiteral("````\n```\n* item   \n```\n````\n");
    QCOMPARE(mdtidy::tidy(in), in);
}

void TestMarkdownTidy::trimsEdgesAndEndsWithSingleNewline()
{
    QCOMPARE(mdtidy::tidy(QStringLiteral("\n\n  \nhola\n\n\n")), QStringLiteral("hola\n"));
    QCOMPARE(mdtidy::tidy(QStringLiteral("sin salto final")), QStringLiteral("sin salto final\n"));
    QCOMPARE(mdtidy::tidy(QString()), QString());
}

void TestMarkdownTidy::leavesLiteralBlocksUntouched_data()
{
    QTest::addColumn<QString>("in");
    QTest::newRow("fórmula") << "$$\nx = a  \n+ b\n\n\n* c\n$$\n";
    QTest::newRow("código sangrado") << "a\n\n    *  x   \n\n\n    + y\n";
    QTest::newRow("valla en la viñeta") << "- ```\n  * x\n  ```\n\ntexto\n";
    QTest::newRow("pre") << "<pre>\n* a\n\n\n+ b  \n</pre>\n";
    QTest::newRow("comentario") << "<!--\n* a\n\n\n+ b\n-->\n";
    QTest::newRow("valla en una cita") << "> ```\n> x    \n> ```\n";
    QTest::newRow("HTML en la cita de un elemento") << "- > <div>\n  > > cod   \n";
    QTest::newRow("valla sin cerrar") << "```\n* a\n\n\n";
    QTest::newRow("cierre demasiado adentro") << "```\na\n    ```\n* b   \n```\n";
    QTest::newRow("código, texto y una viñeta") << "-     cod\n  a\n        * b\n";
    QTest::newRow("valla que acaba con su elemento") << "- ```\n  * x\n\ny\n\n    * z\n";
    QTest::newRow("texto muy sangrado") << "texto\n    * sigue\n";
}

void TestMarkdownTidy::leavesLiteralBlocksUntouched()
{
    QFETCH(QString, in);
    QCOMPARE(mdtidy::tidy(in), in);
}

void TestMarkdownTidy::keepsListStructure_data()
{
    QTest::addColumn<QString>("in");
    QTest::addColumn<QString>("expected");
    // Solo el signo dice que son dos listas.
    QTest::newRow("dos listas") << "- a\n- b\n\n* c\n* d\n" << "- a\n- b\n\n* c\n* d\n";
    QTest::newRow("dos dentro de otra") << "* a\n  * b\n  + c\n" << "- a\n  * b\n  + c\n";
    QTest::newRow("con un párrafo en medio") << "* a\n\nb\n\n+ c\n" << "- a\n\nb\n\n- c\n";
    QTest::newRow("la misma a dos alturas") << "- * a\n  * b\n" << "- - a\n  - b\n";
    QTest::newRow("código en la viñeta") << "*     codigo\n" << "-     codigo\n";
    QTest::newRow("código debajo") << "*   a\n\n        codigo\n" << "-   a\n\n        codigo\n";
    QTest::newRow("valla en la viñeta") << "* ```\n  x\n  ```\n* b\n" << "- ```\n  x\n  ```\n- b\n";
    QTest::newRow("sería una raya") << "* ---\n" << "* ---\n";
    QTest::newRow("sería una raya en un número") << "1. * ---\n   b\n" << "1. * ---\n   b\n";
    QTest::newRow("sería un título en un número") << "1)\n  foo\n*\n" << "1)\n  foo\n*\n";
    QTest::newRow("imágenes de HTML") << "* <img src=\"a.png\">\n* <img src=\"b.png\">\n* <img src=\"c.png\">\n"
                                      << "- <img src=\"a.png\">\n- <img src=\"b.png\">\n- <img src=\"c.png\">\n";
    QTest::newRow("HTML en cada elemento") << "* <div>a</div>\n* <div>b</div>\n* c\n"
                                           << "- <div>a</div>\n- <div>b</div>\n- c\n";
    QTest::newRow("etiquetas sueltas tras un texto") << "+ a\n+ <br>\n+ <br>\n" << "- a\n- <br>\n- <br>\n";
    QTest::newRow("sería un título tras una cita") << "> -\nbar\n*\n" << "> -\nbar\n*\n";
}

void TestMarkdownTidy::keepsListStructure()
{
    QFETCH(QString, in);
    QTEST(mdtidy::tidy(in), "expected");
}

QTEST_APPLESS_MAIN(TestMarkdownTidy)
#include "tst_markdowntidy.moc"
