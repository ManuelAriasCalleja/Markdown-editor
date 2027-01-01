#include <QtTest>

#include <QElapsedTimer>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include <QFont>
#include <memory>

#include "mathblocks.h"
#include "mathlayout.h"
#include "sentinels.h"
#include "tableedit.h"

// Pruebas del módulo mdmath: localización de fórmulas en el Markdown fuente,
// envoltura/desenvoltura para que sobrevivan a setMarkdown() y traducción a
// Unicode para los formatos que no entienden TeX.
class TestMathBlocks : public QObject
{
    Q_OBJECT

private slots:
    void findFindsInlineAndBlock();
    void charactersOutsideTheBasicPlane();
    void findIgnoresInsideInlineCode();
    void findIgnoresInsideFencedCode();
    void findIgnoresEscapedDollars();
    void findIgnoresPricesWithLeadingSpace();
    void findFormulas_data();
    void findFormulas();
    void findIsFastWithManyDollars();
    void emptyFormulasAreVisible();
    void typedFormulasAreNormalized();
    void argumentsWithoutBraces();
    void protectWrapsAllMath();
    void unprotectIsInverseOfProtect();
    void unprotectLeavesPlainInlineCodeAlone();
    void roundTripThroughQTextDocument();
    void texToUnicodeGreekAndOps();
    void texToUnicodeScripts();
    void texToUnicodeFrac();
    void texToUnicodeFunctionsAndSpacing();
    void texToUnicodeAccentsBinomText();
    void texToUnicodeNewSymbolsDelimsLeftRight();
    void texToUnicodeNotAndStyledAlphabets();
    void replaceMathReplacesDollars();
    void renderConvertsInlineCodeToFormattedFragments();
    void renderIsIdempotent();
    void unrenderRestoresInlineCode();
    void fullRoundTripPreservesTex();
    void findFindsMultilineBlockMath();
    void findFindsMultilineWithContentOnDelimiterLines();
    void findIgnoresMultilineOpenInsideFence();
    void findDiscardsUnclosedMultilineBlock();
    void findDoesNotOpenMultilineOnEmptyDollarBlock();
    void roundTripPreservesMultilineMath();
    void deeplyNestedTexDoesNotOverflowStack();
    void renderFormulaRunsPicksObjectFor2D();
    void unicodeToLatexMapsTechnicalChars();
};

void TestMathBlocks::charactersOutsideTheBasicPlane()
{
    for (const QString &tex : {QStringLiteral("x^😀"), QStringLiteral("x_𝒞 + 1"),
                               QStringLiteral("\\left😀 a \\not𝒞"), QStringLiteral("x^\\😀")}) {
        const QList<mdmath::MathRun> runs = mdmath::renderTexAsRuns(tex, QTextCharFormat());
        QVERIFY(!runs.isEmpty());
        for (const mdmath::MathRun &run : runs)
            QVERIFY2(run.text.isValidUtf16(), qPrintable(tex));
    }
    QCOMPARE(mdmath::renderTexAsRuns(QStringLiteral("x^😀"), QTextCharFormat()).last().text,
             QStringLiteral("😀"));
}

void TestMathBlocks::findFindsInlineAndBlock()
{
    const QString s = QStringLiteral("a $x^2$ b $$E=mc^2$$ c");
    const QList<mdmath::Span> spans = mdmath::findMath(s);
    QCOMPARE(spans.size(), 2);
    QCOMPARE(spans[0].block, false);
    QCOMPARE(spans[0].content, QStringLiteral("x^2"));
    QCOMPARE(spans[1].block, true);
    QCOMPARE(spans[1].content, QStringLiteral("E=mc^2"));
}

void TestMathBlocks::findIgnoresInsideInlineCode()
{
    const QString s = QStringLiteral("texto `$x$` más $y$");
    const QList<mdmath::Span> spans = mdmath::findMath(s);
    QCOMPARE(spans.size(), 1);
    QCOMPARE(spans[0].content, QStringLiteral("y"));
}

void TestMathBlocks::findIgnoresInsideFencedCode()
{
    const QString s = QStringLiteral("```\n$x$ no es fórmula\n```\n$y$ sí\n");
    const QList<mdmath::Span> spans = mdmath::findMath(s);
    QCOMPARE(spans.size(), 1);
    QCOMPARE(spans[0].content, QStringLiteral("y"));
}

void TestMathBlocks::findIgnoresEscapedDollars()
{
    const QString s = QStringLiteral("\\$5 y \\$10 no son fórmulas");
    QCOMPARE(mdmath::findMath(s).size(), 0);
}

void TestMathBlocks::findIgnoresPricesWithLeadingSpace()
{
    // `$ 5 y $10` no debe verse como un span $...$ porque el primer carácter
    // tras el `$` es un espacio.
    const QString s = QStringLiteral("Cuesta $ 5 y $ 10.");
    QCOMPARE(mdmath::findMath(s).size(), 0);
}

void TestMathBlocks::findFormulas_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QStringList>("formulas");
    const auto row = [](const char *name, const char *md, const QStringList &formulas) {
        QTest::newRow(name) << QString::fromUtf8(md) << formulas;
    };
    row("precio y bloque", "Precio $5 y $$x$$\n$$y$$", {"x", "y"});
    row("precio y fórmula", "Cuesta $5 y sea $x$ la variable", {"x"});
    row("precios y fórmulas", "Entre $5 y $10, con $a_1$ y $b_1$.", {"a_1", "b_1"});
    row("precios pegados", "De $5-$10, US$5 y US$10, $5/$10 y $x$2", {"x"});
    row("partida en varias líneas", "$a +\n  b$ y $x$\n$c\n= d$", {"a + b", "x", "c = d"});
    row("partida en una cita", "> $a <\n> b$ y > $c", {"a < b"});
    row("partida sin signos", "$f(x,\ny)$", {"f(x, y)"});
    row("intervalo partido", "$x = (0,\n1]$ y $[0,\n1)$ y $a \\left[ b,\nc \\right)$ y $]0,\n1[$",
        {"x = (0, 1]", "[0, 1)", "a \\left[ b, c \\right)", "]0, 1["});
    row("partida y pegada a una letra", "the $(n -\n1)$th y $k\n+1$ésimo", {"(n - 1)", "k +1"});
    row("partida con paréntesis de fuera", "(vale $a\nb) y c$ y (x $5 a\nb] o$ y $uno\n= b$c", {});
    row("no pasa de un párrafo", "$a +\n\nb$ y\n\n- $c +\n- d$", {});
    row("no pasa de un título ni de una tabla", "# $a +\nb$\n\n|$c|\n|-|\n|d$|", {});
    row("no pasa de un salto forzado", "$a +  \nb$ y\n\n$c +\\\nd$", {});
    row("precios en varias líneas", "Cuesta $5 y b\n10$ fin\n\nUS$5 y\nUS$10\n\n$5 más IVA,\no 20$", {});
    row("precio y fórmula en la línea siguiente", "US$5 = a\n($x$) y $5 o\n$y$", {"x", "y"});
    row("variables en varias líneas", "$HOME y\n$PATH, $HOME o\notro$", {});
    row("órdenes de shell en varias líneas", "echo \"${A}\" =\n\"${B}\"\n\n[$a])\\s*(\n[$b]", {});
    row("orden y espacio", "$\\alpha $ y $\\beta$", {"\\alpha $ y $\\beta"});
    row("comilla escapada", "\\` $x$ `c`", {"x"});
    row("código de dos líneas", "`b\n$c` y `$d` $x$", {"x"});
    row("tras el cierre", "$$\na\n$$ y $x$ y $$\nb\n$$", {"\na\n", "x", "\nb\n"});
    row("en una cita", "> $$\n> x\n>\n> + 1\n> $$", {"\nx\n\n+ 1\n"});
    row("dos párrafos", "uno $$ a\n\ndos $$ b", {});
    row("dos citas", "> uno $$ a\n\n> dos $$ b", {});
    row("hasta una valla", "$$ a\n```\n$$\n```", {});
    row("dos elementos", "- $$ a\n- $$ b", {});
    row("bloque vacío", "$$\n\n$$", {"\n\n"});
    row("línea en blanco tras un texto", "Sea $$\na\n\nb\n$$ fin", {"\na\n\nb\n"});
    row("línea en blanco y órdenes", "Sea $$ \\sum\n\nx $$ fin", {" \\sum\n\nx "});
    row("texto dentro de una con línea en blanco",
        "$$\na = \\text{si \\textbf{todo el mundo} va}\n\nb\n$$",
        {"\na = \\text{si \\textbf{todo el mundo} va}\n\nb\n"});
    row("suelto al empezar el párrafo", "$$ es el PID.\n\nOtro.\n\n$$\n\\frac{a}{b}\n$$", {"\n\\frac{a}{b}\n"});
    row("suelto al acabar el párrafo", "El PID es $$\n\n$$\n\\frac{a}{b}\n$$", {"\n\\frac{a}{b}\n"});
    row("suelto delante de una lista", "$$ es el PID.\n\n- uno\n- dos\n\nUsa kill $$", {});
    row("suelto con precios", "$$ y\n\n$x$ y $z$ $$", {"x", "z"});
    row("signo al empezar línea en una lista", "- a\n- $$F = m a\n+ \\alpha v$$\n- b", {"F = m a\n+ \\alpha v"});
    row("resta en una lista", "- $$x\n- y\n= z$$", {"x\n- y\n= z"});
    // Dos `$$` en una misma frase. Con signos de fórmula, pegados o solos en la línea, sí lo son.
    row("dos en una frase", "Usa kill $$ para el proceso y echo $$ para verlo", {});
    row("dos en una frase y una fórmula", "Usa kill $$ para el proceso y $$x^2$$ fin", {"x^2"});
    row("dos en las líneas de una cita", "> Usa $$ para\n> el proceso y $$ otro", {});
    row("una palabra suelta", "Precio $$ luego $$ fin", {});
    row("palabras con signos", "v es $$ velocidad = espacio / tiempo $$ aquí", {" velocidad = espacio / tiempo "});
    row("resta en una frase", "es $$ ingresos - gastos $$ cada mes", {" ingresos - gastos "});
    row("función en una frase", "es $$ sin(alfa) $$ siempre", {" sin(alfa) "});
    row("función de dos variables", "Se usa $$ beta(x, y) $$ aquí", {" beta(x, y) "});
    row("prima y cifra", "y $$ alfa' $$ o $$ 2 alfa $$ así", {" alfa' ", " 2 alfa "});
    row("una frase con paréntesis", "Usa $$ para el proceso - el padre (o el hijo) - y $$ fin", {});
    row("palabras pegadas", "la $$velocidad media$$ aquí", {"velocidad media"});
    row("palabras solas en su línea", "$$ area total $$", {" area total "});
    row("palabras solas en su celda", "|$$ area total $$|\n|---|", {" area total "});
    row("párrafos sin signos", "Un $$ a\n\nb $$ cosa", {});
    row("línea en blanco y palabras", "$$\na + b\n\nsi no hay nada que ver\n$$", {"\na + b\n\nsi no hay nada que ver\n"});
    row("suelto solo en su línea", "El PID:\n\n$$\n\ntexto largo de verdad\n\n$$\n\\frac{a}{b}\n$$", {"\n\\frac{a}{b}\n"});
    row("elemento numerado", "1. cd $$\n2. $x$\n\n   $$\n   a\n   $$", {"x", "\n   a\n   "});
}

void TestMathBlocks::findFormulas()
{
    QFETCH(QString, md);
    QFETCH(QStringList, formulas);
    QStringList found;
    const QList<mdmath::Span> spans = mdmath::findMath(md);
    for (const mdmath::Span &span : spans)
        found << span.content;
    QCOMPARE(found, formulas);
}

// Era cúbico: 14 000 caracteres en una línea, diez segundos.
void TestMathBlocks::findIsFastWithManyDollars()
{
    QElapsedTimer timer;
    timer.start();
    QCOMPARE(mdmath::findMath(QStringLiteral("`b` $a ").repeated(4000)).size(), 0);
    QVERIFY2(timer.elapsed() < 3000, qPrintable(QString::number(timer.elapsed())));
}

void TestMathBlocks::emptyFormulasAreVisible()
{
    for (const char *tex : {"{}", "\\!", "\\text{}", "\n\n", " "}) {
        const QList<mdmath::MathRun> runs = mdmath::renderFormulaRuns(QString::fromLatin1(tex), true);
        QCOMPARE(runs.size(), 1);
        QVERIFY2(!runs.first().text.trimmed().isEmpty(), tex);
        QVERIFY(runs.first().fmt.boolProperty(mdmath::IsMathProperty));
    }
}

void TestMathBlocks::typedFormulasAreNormalized()
{
    const auto check = [](const char *typed, bool block, const char *tex, bool isBlock, bool ok) {
        QString text = QString::fromUtf8(typed);
        const bool readable = mdmath::normalizeInput(text, block);
        QVERIFY2(readable == ok, typed);
        if (!ok)
            return;
        QCOMPARE(text, QString::fromUtf8(tex));
        QCOMPARE(block, isBlock);
    };
    check(" x^2 ", false, "x^2", false, true);
    check("\\frac{a}{b} +\nb", false, "\\frac{a}{b} + b", false, true);
    check("a +\nb", true, "a +\nb", true, true);
    check("$x^2$", true, "x^2", true, true);
    check("$$x^2$$", true, "x^2", true, true);
    check("$$x^2$$", false, "x^2", true, true);
    check("x\\", false, "", false, false);
    check("a $ b", false, "", false, false);
    check("a \\$ b", false, "a \\$ b", false, true);
    check("", false, "", false, false);
}

void TestMathBlocks::argumentsWithoutBraces()
{
    const QList<QPair<const char *, const char *>> cases = {
        {"\\hat x", "x\u0302"}, {"\\mathcal L", "ℒ"}, {"\\mathbf x", "x"}, {"\\mathbb R", "ℝ"},
        {"\\mathbb{E}[X]", "𝔼[X]"}, {"\\mathbb{F}_2", "𝔽₂"}, {"\\frac12", "1⁄2"},
        {"\\frac 1 2", "1⁄2"}, {"x_\\text{max}", "xₘₐₓ"}, {"x^ 2", "x²"}, {"\\binom nk", "C(n, k)"},
        {"\\sqrt2", "√2"}, {"\\hat\\alpha b", "α\u0302 b"}, {"\\hat", "\\hat"},
        {"\\|x\\|", "‖x‖"}, {"\\left\\|x\\right\\|", "‖x‖"}, {"a \\\\[4pt] b", "a   b"},
        {"|x| = \\begin{cases}x & y\\\\[2pt] -x & z \\\\ \\end{cases}!", "|x| = {x, y; -x, z!"},
        {"\\begin{Vmatrix}a_1&\\begin{matrix}1&2\\end{matrix}\\end{Vmatrix}", "‖a₁, 1, 2‖"},
        {"\\begin{array}{c|c}1&2\\end{array}", "1, 2"},
        {"\\begin{aligned}a&=b\\\\c&=d\\end{aligned}", "a =b; c =d"},
    };
    for (const auto &[tex, text] : cases)
        QCOMPARE(mdmath::texToUnicode(QString::fromUtf8(tex)), QString::fromUtf8(text));
    // Sin límite de órdenes seguidas.
    QVERIFY(!mdmath::texToUnicode(QStringLiteral("\\hat").repeated(20000)).isEmpty());
}

void TestMathBlocks::protectWrapsAllMath()
{
    const QString out = mdmath::protectMath(QStringLiteral("a $x_1$ b"));
    QCOMPARE(out, QStringLiteral("a ``") + mdsentinel::kMathSpan + QStringLiteral("$x_1$`` b"));
}

void TestMathBlocks::unprotectIsInverseOfProtect()
{
    const QString original = QStringLiteral("a $x_1$ b $$y^2$$ c");
    const QString protectedMd = mdmath::protectMath(original);
    QCOMPARE(mdmath::unprotectMath(protectedMd), original);
}

void TestMathBlocks::unprotectLeavesPlainInlineCodeAlone()
{
    // Código en línea normal (sin `$` envolventes) no debe tocarse.
    const QString s = QStringLiteral("usa `printf` para imprimir");
    QCOMPARE(mdmath::unprotectMath(s), s);
}

void TestMathBlocks::roundTripThroughQTextDocument()
{
    // El problema raíz: sin protección, Qt convierte `_` en cursiva.
    const QString original = QStringLiteral("masa: $m_0 = 9.1$ kg\n");
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(original));
    const QString roundTripped = mdmath::unprotectMath(mdtable::documentMarkdown(&doc));
    // El TeX debe sobrevivir sin que `_` se convierta en cursiva.
    QVERIFY(roundTripped.contains(QStringLiteral("$m_0 = 9.1$")));
}

void TestMathBlocks::texToUnicodeGreekAndOps()
{
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\alpha + \\beta")),
             QStringLiteral("α + β"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\sum_{i=1}^n a_i")),
             QStringLiteral("∑ᵢ₌₁ⁿ aᵢ"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("x \\leq y \\neq z")),
             QStringLiteral("x ≤ y ≠ z"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\mathbb{R}")),
             QStringLiteral("ℝ"));
}

void TestMathBlocks::texToUnicodeScripts()
{
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("x^2")), QStringLiteral("x²"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("H_2O")), QStringLiteral("H₂O"));
    // Carácter sin equivalente Unicode → fallback `^arg` (sin llaves), más
    // legible que la forma TeX `^{Q}` en la previsualización.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("x^{Q}")), QStringLiteral("x^Q"));
    // `^\infty`: lee el comando entero, lo traduce y aplica el script.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\int_0^\\infty")),
             QStringLiteral("∫₀^∞"));
    // Argumentos compuestos con un comando dentro: -x → ⁻ˣ.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("e^{-x}")),
             QStringLiteral("e⁻ˣ"));
}

void TestMathBlocks::texToUnicodeFunctionsAndSpacing()
{
    // Nombres de función: se componen como texto, sin la barra invertida.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\sin x + \\cos y")),
             QStringLiteral("sin x + cos y"));
    QVERIFY(mdmath::texToUnicode(QStringLiteral("\\lim")).startsWith(QStringLiteral("lim")));
    // Comandos de espaciado: `\,` → espacio fino (U+2009); `\!` → nada.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("a\\,b")),
             QStringLiteral("a") + QChar(0x2009) + QStringLiteral("b"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("a\\!b")), QStringLiteral("ab"));
}

void TestMathBlocks::texToUnicodeAccentsBinomText()
{
    // Acento: base + carácter combinante (x̂ = x + U+0302).
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\hat{x}")),
             QStringLiteral("x") + QChar(0x0302));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\bar{y}")),
             QStringLiteral("y") + QChar(0x0304));
    // \binom inline → C(n, k); \text → literal.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\binom{n}{k}")),
             QStringLiteral("C(n, k)"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\text{si } x")),
             QStringLiteral("si  x"));
}

void TestMathBlocks::texToUnicodeNewSymbolsDelimsLeftRight()
{
    // Símbolos y delimitadores recién añadidos a la tabla.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\langle x \\rangle")),
             QStringLiteral("⟨ x ⟩"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("a \\perp b")),
             QStringLiteral("a ⊥ b"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\bigcup_i A_i")),
             QStringLiteral("⋃ᵢ Aᵢ"));
    // \quad / \qquad → espacios em (el espacio que sigue al nombre del comando
    // se conserva literal, igual que en «\sin x»).
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("a\\quad b")),
             QStringLiteral("a") + QChar(0x2003) + QStringLiteral(" b"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("a\\qquad b")),
             QStringLiteral("a") + QString(2, QChar(0x2003)) + QStringLiteral(" b"));
    // \left( … \right): el delimitador se emite, la palabra clave no; `.` es nulo.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\left( x \\right)")),
             QStringLiteral("( x )"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\left\\langle x \\right\\rangle")),
             QStringLiteral("⟨ x ⟩"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\left. x \\right|")),
             QStringLiteral(" x |"));
    // \underline → combinante de línea inferior (U+0332), como \overline.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\underline{x}")),
             QStringLiteral("x") + QChar(0x0332));
}

void TestMathBlocks::texToUnicodeNotAndStyledAlphabets()
{
    // \not X → operando + combinante de negación (U+0338).
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("a \\not= b")),
             QStringLiteral("a =") + QChar(0x0338) + QStringLiteral(" b"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("x \\not\\in S")),
             QStringLiteral("x ∈") + QChar(0x0338) + QStringLiteral(" S"));
    // \mathcal: letras script (con sustituciones de «Letterlike Symbols»).
    // L tiene excepción BMP (U+2112); A no (bloque astral U+1D49C).
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\mathcal{L}")),
             QString::fromUcs4(U"ℒ"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\mathcal{A}")),
             QString::fromUcs4(U"\U0001D49C"));
    // \mathfrak: fraktur (R tiene excepción BMP U+211C).
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\mathfrak{R}")),
             QString::fromUcs4(U"ℜ"));
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\mathfrak{a}")),
             QString::fromUcs4(U"\U0001D51E"));
}

void TestMathBlocks::texToUnicodeFrac()
{
    // Fracción de un solo char por lado → fraction slash (U+2044), que las
    // fuentes con soporte renderizan como fracción tipográfica.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\frac{a}{b}")),
             QStringLiteral("a⁄b"));
    // Numeradores/denominadores más largos: paréntesis + barra.
    QCOMPARE(mdmath::texToUnicode(QStringLiteral("\\frac{x+1}{2x}")),
             QStringLiteral("(x+1)/(2x)"));
}

void TestMathBlocks::replaceMathReplacesDollars()
{
    const QString s = QStringLiteral("E = $mc^2$ y \\alpha está en $\\alpha$.");
    const QString out = mdmath::replaceMathWithUnicode(s);
    QCOMPARE(out, QStringLiteral("E = mc² y \\alpha está en α."));
}

// Helper: cuenta cuántos fragmentos con IsMathProperty contiene el documento.
static int countMathFragments(QTextDocument *doc, QString *firstTex = nullptr,
                              bool *firstBlock = nullptr)
{
    int n = 0;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid()) continue;
            const QTextCharFormat cf = frag.charFormat();
            if (!cf.boolProperty(mdmath::IsMathProperty)) continue;
            if (n == 0) {
                if (firstTex)
                    *firstTex = cf.property(mdmath::MathTexProperty).toString();
                if (firstBlock)
                    *firstBlock = cf.boolProperty(mdmath::MathBlockProperty);
            }
            ++n;
        }
    }
    return n;
}

void TestMathBlocks::renderConvertsInlineCodeToFormattedFragments()
{
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(QStringLiteral("La masa $m_0$ es positiva.\n")));
    mdmath::renderMathInDocument(&doc);

    QString tex;
    bool block = false;
    // `m_0` se rinde como dos runs (base "m" + subíndice "0"): cuenta 2
    // fragmentos, ambos con el mismo MathTex y MathBlock.
    QCOMPARE(countMathFragments(&doc, &tex, &block), 2);
    QCOMPARE(tex, QStringLiteral("m_0"));
    QCOMPARE(block, false);
    // El texto visible del documento ya no contiene `$`.
    QVERIFY(!doc.toPlainText().contains(QLatin1Char('$')));
    // …y aparece la letra base seguida del 0 (con o sin forma de subíndice
    // Unicode: el subíndice real lo aporta Qt con vertical-align).
    QVERIFY(doc.toPlainText().contains(QLatin1Char('m')));
    QVERIFY(doc.toPlainText().contains(QLatin1Char('0')));
}

void TestMathBlocks::renderIsIdempotent()
{
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(QStringLiteral("$\\alpha + \\beta$\n")));
    mdmath::renderMathInDocument(&doc);
    const QString afterOne = doc.toPlainText();
    mdmath::renderMathInDocument(&doc);  // segundo pase no debería tocar nada
    QCOMPARE(doc.toPlainText(), afterOne);
    QCOMPARE(countMathFragments(&doc), 1);
}

void TestMathBlocks::unrenderRestoresInlineCode()
{
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(QStringLiteral("a $x^2$ b\n")));
    mdmath::renderMathInDocument(&doc);
    mdmath::unrenderMathInDocument(&doc);
    QCOMPARE(countMathFragments(&doc), 0);
    QVERIFY(doc.toPlainText().contains(QStringLiteral("$x^2$")));
}

void TestMathBlocks::fullRoundTripPreservesTex()
{
    // Ciclo completo: fuente → protectMath → setMarkdown → renderMath →
    // [usuario edita o no] → documentMarkdown (clon + unrenderMath + toMarkdown
    // + unprotectMath) → debe contener el TeX original intacto.
    const QString original = QStringLiteral("E = $m c^2$ y $$\\sum_{i=1}^n a_i$$\n");
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(original));
    mdmath::renderMathInDocument(&doc);

    // Simula la serialización canónica (igual que mdtable::documentMarkdown).
    // Camino canónico: clone + centinelas + toMarkdown + restore.
    std::unique_ptr<QTextDocument> clone(doc.clone());
    const mdmath::MathSentinelTable table = mdmath::replaceMathWithSentinels(clone.get());
    const QString saved = mdmath::restoreMathFromSentinels(clone->toMarkdown(), table);
    QVERIFY(saved.contains(QStringLiteral("$m c^2$")));
    QVERIFY(saved.contains(QStringLiteral("$$\\sum_{i=1}^n a_i$$")));
}

void TestMathBlocks::findFindsMultilineBlockMath()
{
    const QString s = QStringLiteral("texto\n$$\n\\sum x_i\n$$\nmás\n");
    const QList<mdmath::Span> spans = mdmath::findMath(s);
    QCOMPARE(spans.size(), 1);
    QCOMPARE(spans[0].block, true);
    QCOMPARE(spans[0].content, QStringLiteral("\n\\sum x_i\n"));
}

void TestMathBlocks::roundTripPreservesMultilineMath()
{
    // Una fórmula $$...$$ multilínea, tipo Obsidian/Pandoc: tras cargar y
    // serializar, el TeX (incluidos sus saltos) sobrevive.
    const QString original = QStringLiteral("texto\n\n$$\n\\sum_{i=1}^n a_i\n$$\n\nmás\n");
    QTextDocument doc;
    doc.setMarkdown(mdmath::protectMath(original));
    mdmath::renderMathInDocument(&doc);

    std::unique_ptr<QTextDocument> clone(doc.clone());
    const mdmath::MathSentinelTable table = mdmath::replaceMathWithSentinels(clone.get());
    const QString saved = mdmath::restoreMathFromSentinels(clone->toMarkdown(), table);
    // El TeX completo (con saltos internos) debe estar presente entre $$.
    QVERIFY(saved.contains(QStringLiteral("$$\n\\sum_{i=1}^n a_i\n$$")));
}

// El `$$` de apertura/cierre puede llevar TeX en la misma línea (estilo Pandoc),
// no solo `$$` aislado en su propia línea: el contenido capturado debe abarcar
// ambas líneas con su salto interno.
void TestMathBlocks::findFindsMultilineWithContentOnDelimiterLines()
{
    const QString s = QStringLiteral("a\n$$ \\sum_{i=1}^n\nx_i $$\nb\n");
    const QList<mdmath::Span> spans = mdmath::findMath(s);
    QCOMPARE(spans.size(), 1);
    QCOMPARE(spans[0].block, true);
    QCOMPARE(spans[0].content, QStringLiteral(" \\sum_{i=1}^n\nx_i "));
}

// Un `$$` que abre dentro de una valla de código no debe iniciar un bloque
// multilínea (la apertura cae en zona de código y se ignora por completo).
void TestMathBlocks::findIgnoresMultilineOpenInsideFence()
{
    const QString s = QStringLiteral("```\n$$\nx\n$$\n```\n");
    QCOMPARE(mdmath::findMath(s).size(), 0);
}

// Un `$$` de apertura que nunca encuentra cierre se descarta (no produce span),
// para no «tragarse» el resto del documento.
void TestMathBlocks::findDiscardsUnclosedMultilineBlock()
{
    const QString s = QStringLiteral("texto\n$$\n\\sum x\nsin cierre\n");
    QCOMPARE(mdmath::findMath(s).size(), 0);
}

void TestMathBlocks::findDoesNotOpenMultilineOnEmptyDollarBlock()
{
    // Regresión: `$$$$` (bloque vacío) NO debe abrir un bloque multilínea que
    // engulla los párrafos siguientes; la fórmula real posterior sí se detecta.
    const QString s = QStringLiteral("$$$$\nhola mundo\n$$x$$\n");
    const QList<mdmath::Span> spans = mdmath::findMath(s);
    QCOMPARE(spans.size(), 1);
    QCOMPARE(spans.first().content, QStringLiteral("x"));
    QVERIFY(spans.first().block);
}

// renderFormulaRuns es el despachador: una fórmula con \frac (o gran operador
// con límites) se inserta como UN carácter objeto 2D; el resto, como runs de
// texto inline. Así la serialización y el export las distinguen.
void TestMathBlocks::renderFormulaRunsPicksObjectFor2D()
{
    const QList<mdmath::MathRun> twoD =
        mdmath::renderFormulaRuns(QStringLiteral("\\frac{a}{b}"), false);
    QCOMPARE(twoD.size(), 1);
    QCOMPARE(twoD[0].text, QString(QChar(QChar::ObjectReplacementCharacter)));
    QCOMPARE(twoD[0].fmt.objectType(), mdmath::MathObjectType);
    QVERIFY(twoD[0].fmt.boolProperty(mdmath::IsMathProperty));
    QCOMPARE(twoD[0].fmt.property(mdmath::MathTexProperty).toString(),
             QStringLiteral("\\frac{a}{b}"));

    const QList<mdmath::MathRun> inl =
        mdmath::renderFormulaRuns(QStringLiteral("x^2 + 1"), false);
    QVERIFY(!inl.isEmpty());
    for (const mdmath::MathRun &r : inl) {
        QVERIFY(r.fmt.objectType() != mdmath::MathObjectType);
        QVERIFY(!r.text.contains(QChar(QChar::ObjectReplacementCharacter)));
    }
}

// El TeX lo escribe/pega el usuario, así que puede anidar grupos sin límite
// (`\frac{\frac{...}}`, `x^{y^{z^{...}}}`, `\sqrt{\sqrt{...}}`). Como el parser
// inline (renderTexAsRuns/texToUnicode) y el maquetador 2D (buildHList, vía
// measureFormula) son recursivos por nivel, sin un tope de profundidad reventaban
// la pila (SIGSEGV). Estas entradas patológicas deben procesarse sin caer; el
// resultado puede ser una aproximación pobre (texto en crudo), pero nunca un crash.
void TestMathBlocks::deeplyNestedTexDoesNotOverflowStack()
{
    const int depth = 6000;  // muy por encima del tope (256) y del antiguo umbral de crash

    const QString fracs = QStringLiteral("\\frac{").repeated(depth)
        + QStringLiteral("x") + QStringLiteral("}").repeated(depth);
    const QString sups = QStringLiteral("x")
        + QStringLiteral("^{").repeated(depth) + QStringLiteral("1")
        + QStringLiteral("}").repeated(depth);
    const QString sqrts = QStringLiteral("\\sqrt{").repeated(depth)
        + QStringLiteral("x") + QStringLiteral("}").repeated(depth);

    // Ruta inline (texparser): si desbordara, el proceso moriría antes del COMPARE.
    QTextCharFormat fmt;
    QVERIFY(!mdmath::renderTexAsRuns(sups, fmt).isEmpty());
    QVERIFY(!mdmath::texToUnicode(fracs).isNull());

    // Ruta 2D (mathlayout vía measureFormula): debe medir sin desbordar.
    const QFont f;
    QVERIFY(mdmath::measureFormula(fracs, f).width() >= 0.0);
    QVERIFY(mdmath::measureFormula(sqrts, f).width() >= 0.0);

    // Despachador completo (el que usa la carga real del documento).
    QVERIFY(!mdmath::renderFormulaRuns(fracs, true).isEmpty());

    // Llegar aquí ya prueba que no hubo SIGSEGV.
    QVERIFY(true);
}

void TestMathBlocks::unicodeToLatexMapsTechnicalChars()
{
    // Super/subíndices → modo matemático.
    QCOMPARE(mdmath::unicodeToLatex(0x2081), QStringLiteral("$_{1}$"));   // ₁
    QCOMPARE(mdmath::unicodeToLatex(0x2099), QStringLiteral("$_{n}$"));   // ₙ
    QCOMPARE(mdmath::unicodeToLatex(0x1D62), QStringLiteral("$_{i}$"));   // ᵢ
    QCOMPARE(mdmath::unicodeToLatex(0x207F), QStringLiteral("$^{n}$"));   // ⁿ
    QCOMPARE(mdmath::unicodeToLatex(0x00B2), QStringLiteral("$^{2}$"));   // ²
    // Ellipsis → \ldots (no \dots), como pide el caso de uso.
    QCOMPARE(mdmath::unicodeToLatex(0x2026), QStringLiteral("$\\ldots$"));
    // Griego: φ es la «rizada» (\varphi en LaTeX), no \phi.
    QCOMPARE(mdmath::unicodeToLatex(0x03C6), QStringLiteral("$\\varphi$"));
    QCOMPARE(mdmath::unicodeToLatex(0x03A3), QStringLiteral("$\\Sigma$"));
    QCOMPARE(mdmath::unicodeToLatex(0x03A0), QStringLiteral("$\\Pi$"));
    // Operadores/relaciones que antes se descartaban.
    QCOMPARE(mdmath::unicodeToLatex(0x2295), QStringLiteral("$\\oplus$"));   // ⊕
    QCOMPARE(mdmath::unicodeToLatex(0x2208), QStringLiteral("$\\in$"));      // ∈
    QCOMPARE(mdmath::unicodeToLatex(0x2297), QStringLiteral("$\\otimes$"));  // ⊗
    QCOMPARE(mdmath::unicodeToLatex(0x22C3), QStringLiteral("$\\bigcup$"));  // ⋃
    QCOMPARE(mdmath::unicodeToLatex(0x2261), QStringLiteral("$\\equiv$"));   // ≡
    QCOMPARE(mdmath::unicodeToLatex(0x2265), QStringLiteral("$\\geq$"));     // ≥
    QCOMPARE(mdmath::unicodeToLatex(0x27C2), QStringLiteral("$\\perp$"));    // ⟂
    // Conjuntos «blackboard» y alfabetos matemáticos (astral y BMP).
    QCOMPARE(mdmath::unicodeToLatex(0x211D), QStringLiteral("$\\mathbb{R}$"));   // ℝ
    QCOMPARE(mdmath::unicodeToLatex(0x1D49E), QStringLiteral("$\\mathcal{C}$")); // 𝒞
    QCOMPARE(mdmath::unicodeToLatex(0x1D7D9), QStringLiteral("$\\mathbf{1}$"));  // 𝟙 (aprox.)
    // El latín-1 y la puntuación corriente NO se matematizan (los compone T1).
    QVERIFY(mdmath::unicodeToLatex(0x00D7).isEmpty());  // ×
    QVERIFY(mdmath::unicodeToLatex(0x00B7).isEmpty());  // · (punto medio)
    QVERIFY(mdmath::unicodeToLatex(0x2014).isEmpty());  // — (raya)
    QVERIFY(mdmath::unicodeToLatex(u'a').isEmpty());
    QVERIFY(mdmath::unicodeToLatex(0x00F1).isEmpty());  // ñ
}

QTEST_MAIN(TestMathBlocks)
#include "tst_mathblocks.moc"
