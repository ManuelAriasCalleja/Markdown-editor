#include <QtTest>

#include <QFont>
#include <QImage>
#include <QPainter>

#include "mathlayout.h"

// Pruebas del motor de maquetación 2D (mdmath::mathlayout). Como la geometría
// exacta depende de la fuente del sistema, las aserciones son sobre relaciones
// invariantes (una fracción es más alta que su contenido en línea; los límites
// de un sumatorio aumentan la altura) y sobre que pintar no rompe.
class TestMathLayout : public QObject
{
    Q_OBJECT

private:
    QFont baseFont() const
    {
        QFont f;
        f.setPointSizeF(12.0);
        return f;
    }

private slots:
    void needsTwoDDetectsFracAndLimitedBigOps();
    void needsTwoDDetectsSqrtAndMatrix();
    void needsTwoDBinomYesAccentsNo();
    void needsTwoDIgnoresPlainAndBareBigOps();
    void fracIsTallerThanInline();
    void bigOpLimitsAddHeight();
    void sqrtIsTallerThanRadicand();
    void matrixGrowsWithRowsAndCols();
    void measurePositiveForVariety();
    void paintDoesNotCrash();
    void nestedMatrices();
    void charactersOutsideTheBasicPlane();
    void looksLikeTheSameFormula();
    void indexFitsInTheBox();
};

void TestMathLayout::needsTwoDDetectsFracAndLimitedBigOps()
{
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("\\frac{a}{b}")));
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("x + \\frac{1}{2}")));
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("\\sum_{i=1}^n a_i")));
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("\\int_0^1 f")));
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("\\prod _{k} k")));  // con espacio
}

void TestMathLayout::needsTwoDDetectsSqrtAndMatrix()
{
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("\\sqrt{2}")));
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("\\sqrt[3]{x}")));
    QVERIFY(mdmath::needsTwoDLayout(
        QStringLiteral("\\begin{pmatrix} a & b \\\\ c & d \\end{pmatrix}")));
}

void TestMathLayout::needsTwoDBinomYesAccentsNo()
{
    // \binom se apila → 2D; los acentos se resuelven con combinantes inline → no.
    QVERIFY(mdmath::needsTwoDLayout(QStringLiteral("\\binom{n}{k}")));
    QVERIFY(mdmath::needsTwoDLayout(
        QStringLiteral("\\begin{cases} a & x>0 \\\\ b & x<0 \\end{cases}")));
    QVERIFY(!mdmath::needsTwoDLayout(QStringLiteral("\\hat{x} + \\vec{v} + \\bar{y}")));
    // El binomio es más alto que su contenido en línea (se apila en 2D).
    const QFont f = baseFont();
    QVERIFY(mdmath::measureFormula(QStringLiteral("\\binom{n}{k}"), f).height()
            > mdmath::measureFormula(QStringLiteral("nk"), f).height());
}

void TestMathLayout::needsTwoDIgnoresPlainAndBareBigOps()
{
    QVERIFY(!mdmath::needsTwoDLayout(QStringLiteral("x^2 + y_1")));
    QVERIFY(!mdmath::needsTwoDLayout(QStringLiteral("\\alpha + \\beta")));
    // Un \sum sin límites no necesita apilado 2D.
    QVERIFY(!mdmath::needsTwoDLayout(QStringLiteral("\\sum a_i")));
}

void TestMathLayout::fracIsTallerThanInline()
{
    const QFont f = baseFont();
    const QSizeF frac = mdmath::measureFormula(QStringLiteral("\\frac{a}{b}"), f);
    const QSizeF flat = mdmath::measureFormula(QStringLiteral("ab"), f);
    QVERIFY2(frac.height() > flat.height() * 1.5,
             "una fracción apilada debe ser bastante más alta que su contenido en línea");
}

void TestMathLayout::bigOpLimitsAddHeight()
{
    const QFont f = baseFont();
    const QSizeF withLimits = mdmath::measureFormula(QStringLiteral("\\sum_{i=1}^n"), f);
    const QSizeF bare = mdmath::measureFormula(QStringLiteral("\\sum"), f);
    QVERIFY2(withLimits.height() > bare.height(),
             "los límites encima/debajo deben aumentar la altura del operador");
}

void TestMathLayout::sqrtIsTallerThanRadicand()
{
    const QFont f = baseFont();
    // El radical añade vínculo encima, así que `\sqrt{x}` es más alto que `x`.
    const QSizeF root = mdmath::measureFormula(QStringLiteral("\\sqrt{x}"), f);
    const QSizeF rad = mdmath::measureFormula(QStringLiteral("x"), f);
    QVERIFY(root.height() > rad.height());
    QVERIFY(root.width() > rad.width());  // el signo radical ocupa ancho
}

void TestMathLayout::matrixGrowsWithRowsAndCols()
{
    const QFont f = baseFont();
    const QSizeF m1 = mdmath::measureFormula(
        QStringLiteral("\\begin{pmatrix} a \\\\ b \\end{pmatrix}"), f);
    const QSizeF m2 = mdmath::measureFormula(
        QStringLiteral("\\begin{pmatrix} a & b \\\\ c & d \\end{pmatrix}"), f);
    QVERIFY(m2.width() > m1.width());    // más columnas → más ancho
    QVERIFY(m2.height() > 0 && m1.height() > 0);
}

void TestMathLayout::measurePositiveForVariety()
{
    const QFont f = baseFont();
    const QStringList cases = {
        QStringLiteral("\\frac{\\sum_{i=1}^n x_i}{n}"),
        QStringLiteral("\\int_a^b \\frac{1}{x} dx"),
        QStringLiteral("\\frac{a}{\\frac{b}{c}}"),  // anidada
        QStringLiteral("e^{i\\pi} + 1"),
        QStringLiteral("x = \\frac{-b \\pm \\sqrt{b^2-4ac}}{2a}"),  // raíz en fracción
        QStringLiteral("\\sqrt[3]{\\frac{a}{b}}"),                   // raíz con índice
        QStringLiteral("\\begin{bmatrix} 1 & 0 \\\\ 0 & 1 \\end{bmatrix}"),
        QStringLiteral("\\binom{n}{k}"),                             // binomio
        QStringLiteral("\\begin{cases} x^2 & x>0 \\\\ -x & x\\leq 0 \\end{cases}"),
        QStringLiteral("\\frac{\\hat{y}}{\\bar{x}}"),                // acentos en 2D
    };
    for (const QString &tex : cases) {
        const QSizeF s = mdmath::measureFormula(tex, f);
        QVERIFY2(s.width() > 0 && s.height() > 0, qPrintable(tex));
    }
}

void TestMathLayout::paintDoesNotCrash()
{
    const QFont f = baseFont();
    const QString tex = QStringLiteral("\\frac{\\sum_{i=1}^n x_i^2}{n}");
    const QSizeF s = mdmath::measureFormula(tex, f);
    QImage img(qCeil(s.width()) + 4, qCeil(s.height()) + 4, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter p(&img);
    mdmath::paintFormula(&p, QPointF(0, 0), tex, f, Qt::black);
    p.end();
    // Algo se pintó (hay píxeles no blancos).
    bool drewSomething = false;
    for (int y = 0; y < img.height() && !drewSomething; ++y)
        for (int x = 0; x < img.width(); ++x)
            if (img.pixelColor(x, y) != QColor(Qt::white)) { drewSomething = true; break; }
    QVERIFY(drewSomething);
}

void TestMathLayout::nestedMatrices()
{
    const auto size = [this](const char *tex) {
        return mdmath::measureFormula(QString::fromUtf8(tex), baseFont());
    };
    // Dos filas por fuera; la primera, con una matriz de tres. Si la de dentro cerrara la de
    // fuera, el resto quedaría suelto a su derecha, y la altura sería la de tres filas.
    const QSizeF inner = size("\\begin{pmatrix}a\\\\b\\\\c\\end{pmatrix}");
    const QSizeF nested = size("\\begin{pmatrix}\\begin{pmatrix}a\\\\b\\\\c\\end{pmatrix}"
                               "\\\\x\\\\y\\end{pmatrix}");
    const QSizeF flat = size("\\begin{pmatrix}a\\\\b\\\\c\\\\x\\\\y\\end{pmatrix}");
    QVERIFY(nested.height() > inner.height() * 1.3);
    QVERIFY(qAbs(nested.height() - flat.height()) < flat.height() * 0.2);

    // Un `&` entre llaves, o escapado, es texto de la celda.
    const QSizeF text = size("\\begin{matrix}\\text{a & b}\\\\c\\end{matrix}");
    const QFontMetricsF metrics(baseFont());
    QVERIFY(text.width() >= metrics.horizontalAdvance(QStringLiteral("a & b")));
    QVERIFY(text.width() < metrics.horizontalAdvance(QStringLiteral("a & b")) + metrics.height());
    // Sin cerrar no se pierde nada ni se bloquea.
    QVERIFY(size("\\begin{matrix}a & \\begin{matrix}b").width() > size("a").width());
}

// La fórmula pintada.
static QImage painted(const QString &tex)
{
    QFont font;
    font.setPixelSize(30);
    const QSizeF size = mdmath::measureFormula(tex, font);
    QImage image(size.toSize() + QSize(1, 1), QImage::Format_RGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    mdmath::paintFormula(&painter, QPointF(0, 0), tex, font, Qt::black);
    return image;
}

void TestMathLayout::looksLikeTheSameFormula()
{
    const auto same = [](const char *a, const char *b) {
        return painted(QString::fromUtf8(a)) == painted(QString::fromUtf8(b));
    };
    QVERIFY(same("\\begin{array}{cc} 1 & 2 \\\\ 3 & 4 \\end{array}",
                 "\\begin{matrix} 1 & 2 \\\\ 3 & 4 \\end{matrix}"));
    QVERIFY(!same("\\begin{array}{l} 1 \\\\ 345 \\end{array}",
                  "\\begin{array}{r} 1 \\\\ 345 \\end{array}"));
    QVERIFY(same("\\begin{cases} x \\\\[4pt] y \\end{cases}", "\\begin{cases} x \\\\ y \\end{cases}"));
    QVERIFY(!same("\\begin{Vmatrix}a\\end{Vmatrix}", "\\begin{vmatrix}a\\end{vmatrix}"));
    QVERIFY(!same("\\|\\frac{a}{b}\\|", "|\\frac{a}{b}|"));
    QVERIFY(same("a \\\\ \\frac{b}{c}", "a {\\text{ }} \\frac{b}{c}"));
    QVERIFY(same("\\sqrt 𝑥", "\\sqrt{𝑥}"));
    QVERIFY(same("\\frac12", "\\frac{1}{2}"));
    QVERIFY(same("\\frac{\\hat x}{x_\\text{max}}", "\\frac{\\hat{x}}{x_{\\text{max}}}"));
}

// Se pintaba por encima de lo que la fórmula pide, sobre la línea de antes.
void TestMathLayout::indexFitsInTheBox()
{
    QFont font;
    font.setPixelSize(30);
    const QString tex = QStringLiteral("\\sqrt[3]{x}");
    const int height = int(mdmath::measureFormula(tex, font).height());
    QImage image(200, height + 40, QImage::Format_RGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    mdmath::paintFormula(&painter, QPointF(0, 20), tex, font, Qt::black);
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < image.width(); ++x)
            QCOMPARE(image.pixelColor(x, y), QColor(Qt::white));
}

void TestMathLayout::charactersOutsideTheBasicPlane()
{
    // Partido en dos mitades, cada una ocuparía su propio hueco.
    const QSizeF one = mdmath::measureFormula(QStringLiteral("\\sqrt{😀}"), baseFont());
    const QFontMetricsF metrics(baseFont());
    QVERIFY(one.width() < metrics.horizontalAdvance(QStringLiteral("😀")) + 4 * metrics.height());
    QVERIFY(mdmath::measureFormula(QStringLiteral("\\frac{x^😀}{2}"), baseFont()).width() > 0);
}

QTEST_MAIN(TestMathLayout)
#include "tst_mathlayout.moc"
