/// \file
/// \brief Motor de parseo TeX→runs/Unicode: tablas de glifos, super/subíndices, fracciones y alfabetos matemáticos.

#include "mathblocks.h"

#include <QChar>
#include <QHash>
#include <QSet>
#include <QString>

// Motor de parseo TeX -> runs/Unicode, extraido de mathblocks.cpp (era el bloque
// mas grande y autonomo del modulo). Es PURO: convierte una cadena TeX en una
// secuencia de MathRun (texto + QTextCharFormat con vertical-align) o en su
// aproximacion Unicode plana. No toca el QTextDocument ni el Markdown fuente: de
// eso se ocupa mathblocks.cpp. Comparte el namespace mdmath y las declaraciones
// publicas (renderTexAsRuns, texToUnicode, wrapTex) que viven en mathblocks.h.

namespace mdmath {

// Tope de profundidad de recursión del parser. TeX arbitrario (tecleado o pegado)
// puede anidar grupos sin límite (`\frac{\frac{...}}`, `x^{y^{z^{...}}}`), y como
// renderTexAsRuns/parseFrac/parseSqrt/parseScript/texToUnicode se llaman entre sí
// por cada nivel, sin tope reventaban la pila (SIGSEGV) con suficientes niveles.
// 256 es holgadísimo para cualquier fórmula real y corta de raíz el desbordamiento.
// Al excederlo, renderTexAsRuns devuelve el TeX restante como texto literal.
constexpr int kMaxTexDepth = 256;

// Contador de profundidad con RAII. thread_local por si en el futuro se parsea
// fuera del hilo de la GUI; hoy el parseo es monohilo.
namespace {
thread_local int g_texDepth = 0;

struct TexDepthGuard {
    TexDepthGuard() { ++g_texDepth; }
    ~TexDepthGuard() { --g_texDepth; }
    bool overflow() const { return g_texDepth > kMaxTexDepth; }
};
}  // namespace

// ---------------------------------------------------------------------------
// TeX → Unicode (aproximación)
// ---------------------------------------------------------------------------

namespace {

// Comando TeX → carácter Unicode (uno solo). Las letras griegas y los símbolos
// matemáticos más usados. La tabla está acotada a propósito: cuanto más cubre,
// más fácil es producir un Unicode confuso cuando hay matices (\Pi vs \prod).
const QHash<QString, QChar> &singleCharCommands()
{
    static const QHash<QString, QChar> m = {
        // Griego minúsculas
        {QStringLiteral("alpha"),      QChar(0x03B1)},
        {QStringLiteral("beta"),       QChar(0x03B2)},
        {QStringLiteral("gamma"),      QChar(0x03B3)},
        {QStringLiteral("delta"),      QChar(0x03B4)},
        {QStringLiteral("epsilon"),    QChar(0x03B5)},
        {QStringLiteral("varepsilon"), QChar(0x03B5)},
        {QStringLiteral("zeta"),       QChar(0x03B6)},
        {QStringLiteral("eta"),        QChar(0x03B7)},
        {QStringLiteral("theta"),      QChar(0x03B8)},
        {QStringLiteral("vartheta"),   QChar(0x03D1)},
        {QStringLiteral("iota"),       QChar(0x03B9)},
        {QStringLiteral("kappa"),      QChar(0x03BA)},
        {QStringLiteral("lambda"),     QChar(0x03BB)},
        {QStringLiteral("mu"),         QChar(0x03BC)},
        {QStringLiteral("nu"),         QChar(0x03BD)},
        {QStringLiteral("xi"),         QChar(0x03BE)},
        {QStringLiteral("pi"),         QChar(0x03C0)},
        {QStringLiteral("varpi"),      QChar(0x03D6)},
        {QStringLiteral("rho"),        QChar(0x03C1)},
        {QStringLiteral("varrho"),     QChar(0x03F1)},
        {QStringLiteral("sigma"),      QChar(0x03C3)},
        {QStringLiteral("varsigma"),   QChar(0x03C2)},
        {QStringLiteral("tau"),        QChar(0x03C4)},
        {QStringLiteral("upsilon"),    QChar(0x03C5)},
        {QStringLiteral("phi"),        QChar(0x03C6)},
        {QStringLiteral("varphi"),     QChar(0x03D5)},
        {QStringLiteral("chi"),        QChar(0x03C7)},
        {QStringLiteral("psi"),        QChar(0x03C8)},
        {QStringLiteral("omega"),      QChar(0x03C9)},
        // Griego mayúsculas
        {QStringLiteral("Gamma"),   QChar(0x0393)},
        {QStringLiteral("Delta"),   QChar(0x0394)},
        {QStringLiteral("Theta"),   QChar(0x0398)},
        {QStringLiteral("Lambda"),  QChar(0x039B)},
        {QStringLiteral("Xi"),      QChar(0x039E)},
        {QStringLiteral("Pi"),      QChar(0x03A0)},
        {QStringLiteral("Sigma"),   QChar(0x03A3)},
        {QStringLiteral("Upsilon"), QChar(0x03A5)},
        {QStringLiteral("Phi"),     QChar(0x03A6)},
        {QStringLiteral("Psi"),     QChar(0x03A8)},
        {QStringLiteral("Omega"),   QChar(0x03A9)},
        // Operadores y símbolos
        {QStringLiteral("pm"),     QChar(0x00B1)},
        {QStringLiteral("mp"),     QChar(0x2213)},
        {QStringLiteral("times"),  QChar(0x00D7)},
        {QStringLiteral("div"),    QChar(0x00F7)},
        {QStringLiteral("cdot"),   QChar(0x00B7)},
        {QStringLiteral("ast"),    QChar(0x2217)},
        {QStringLiteral("star"),   QChar(0x22C6)},
        {QStringLiteral("circ"),   QChar(0x2218)},
        {QStringLiteral("bullet"), QChar(0x2022)},
        {QStringLiteral("oplus"),  QChar(0x2295)},
        {QStringLiteral("ominus"), QChar(0x2296)},
        {QStringLiteral("otimes"), QChar(0x2297)},
        {QStringLiteral("oslash"), QChar(0x2298)},
        // Relaciones
        {QStringLiteral("leq"),     QChar(0x2264)},
        {QStringLiteral("le"),      QChar(0x2264)},
        {QStringLiteral("geq"),     QChar(0x2265)},
        {QStringLiteral("ge"),      QChar(0x2265)},
        {QStringLiteral("neq"),     QChar(0x2260)},
        {QStringLiteral("ne"),      QChar(0x2260)},
        {QStringLiteral("approx"),  QChar(0x2248)},
        {QStringLiteral("equiv"),   QChar(0x2261)},
        {QStringLiteral("sim"),     QChar(0x223C)},
        {QStringLiteral("simeq"),   QChar(0x2243)},
        {QStringLiteral("cong"),    QChar(0x2245)},
        {QStringLiteral("propto"),  QChar(0x221D)},
        {QStringLiteral("ll"),      QChar(0x226A)},
        {QStringLiteral("gg"),      QChar(0x226B)},
        // Grandes operadores
        {QStringLiteral("sum"),    QChar(0x2211)},
        {QStringLiteral("prod"),   QChar(0x220F)},
        {QStringLiteral("coprod"), QChar(0x2210)},
        {QStringLiteral("int"),    QChar(0x222B)},
        {QStringLiteral("iint"),   QChar(0x222C)},
        {QStringLiteral("iiint"),  QChar(0x222D)},
        {QStringLiteral("oint"),   QChar(0x222E)},
        // Conjuntos
        {QStringLiteral("in"),         QChar(0x2208)},
        {QStringLiteral("notin"),      QChar(0x2209)},
        {QStringLiteral("ni"),         QChar(0x220B)},
        {QStringLiteral("subset"),     QChar(0x2282)},
        {QStringLiteral("supset"),     QChar(0x2283)},
        {QStringLiteral("subseteq"),   QChar(0x2286)},
        {QStringLiteral("supseteq"),   QChar(0x2287)},
        {QStringLiteral("cup"),        QChar(0x222A)},
        {QStringLiteral("cap"),        QChar(0x2229)},
        {QStringLiteral("emptyset"),   QChar(0x2205)},
        {QStringLiteral("varnothing"), QChar(0x2205)},
        // Lógica y conjuntos numéricos
        {QStringLiteral("forall"),  QChar(0x2200)},
        {QStringLiteral("exists"),  QChar(0x2203)},
        {QStringLiteral("nexists"), QChar(0x2204)},
        {QStringLiteral("neg"),     QChar(0x00AC)},
        {QStringLiteral("lnot"),    QChar(0x00AC)},
        {QStringLiteral("land"),    QChar(0x2227)},
        {QStringLiteral("wedge"),   QChar(0x2227)},
        {QStringLiteral("lor"),     QChar(0x2228)},
        {QStringLiteral("vee"),     QChar(0x2228)},
        // Flechas
        {QStringLiteral("to"),                QChar(0x2192)},
        {QStringLiteral("rightarrow"),        QChar(0x2192)},
        {QStringLiteral("leftarrow"),         QChar(0x2190)},
        {QStringLiteral("gets"),              QChar(0x2190)},
        {QStringLiteral("leftrightarrow"),    QChar(0x2194)},
        {QStringLiteral("Rightarrow"),        QChar(0x21D2)},
        {QStringLiteral("Leftarrow"),         QChar(0x21D0)},
        {QStringLiteral("Leftrightarrow"),    QChar(0x21D4)},
        {QStringLiteral("iff"),               QChar(0x21D4)},
        {QStringLiteral("mapsto"),            QChar(0x21A6)},
        {QStringLiteral("uparrow"),           QChar(0x2191)},
        {QStringLiteral("downarrow"),         QChar(0x2193)},
        // Diversos
        {QStringLiteral("infty"),   QChar(0x221E)},
        {QStringLiteral("partial"), QChar(0x2202)},
        {QStringLiteral("nabla"),   QChar(0x2207)},
        {QStringLiteral("hbar"),    QChar(0x210F)},
        {QStringLiteral("ell"),     QChar(0x2113)},
        {QStringLiteral("Re"),      QChar(0x211C)},
        {QStringLiteral("Im"),      QChar(0x2111)},
        {QStringLiteral("aleph"),   QChar(0x2135)},
        {QStringLiteral("prime"),   QChar(0x2032)},
        {QStringLiteral("dots"),    QChar(0x2026)},
        {QStringLiteral("ldots"),   QChar(0x2026)},
        {QStringLiteral("cdots"),   QChar(0x22EF)},
        {QStringLiteral("vdots"),   QChar(0x22EE)},
        {QStringLiteral("ddots"),   QChar(0x22F1)},
        {QStringLiteral("dagger"),  QChar(0x2020)},
        {QStringLiteral("ddagger"), QChar(0x2021)},
        {QStringLiteral("wp"),      QChar(0x2118)},
        {QStringLiteral("therefore"), QChar(0x2234)},
        {QStringLiteral("because"),   QChar(0x2235)},
        // Delimitadores (los que no son un carácter ASCII directo). Los
        // autoescalables \left/\right se tratan aparte en el parser.
        {QStringLiteral("langle"),  QChar(0x27E8)},
        {QStringLiteral("rangle"),  QChar(0x27E9)},
        {QStringLiteral("lceil"),   QChar(0x2308)},
        {QStringLiteral("rceil"),   QChar(0x2309)},
        {QStringLiteral("lfloor"),  QChar(0x230A)},
        {QStringLiteral("rfloor"),  QChar(0x230B)},
        {QStringLiteral("Vert"),    QChar(0x2016)},
        {QStringLiteral("vert"),    QChar(0x007C)},
        {QStringLiteral("lVert"),   QChar(0x2016)},
        {QStringLiteral("rVert"),   QChar(0x2016)},
        {QStringLiteral("lvert"),   QChar(0x007C)},
        {QStringLiteral("rvert"),   QChar(0x007C)},
        {QStringLiteral("mid"),     QChar(0x2223)},
        {QStringLiteral("nmid"),    QChar(0x2224)},
        // Más relaciones y operadores de conjuntos/orden
        {QStringLiteral("perp"),       QChar(0x22A5)},
        {QStringLiteral("parallel"),   QChar(0x2225)},
        {QStringLiteral("angle"),      QChar(0x2220)},
        {QStringLiteral("setminus"),   QChar(0x2216)},
        {QStringLiteral("triangle"),   QChar(0x25B3)},
        {QStringLiteral("prec"),       QChar(0x227A)},
        {QStringLiteral("succ"),       QChar(0x227B)},
        {QStringLiteral("preceq"),     QChar(0x227C)},
        {QStringLiteral("succeq"),     QChar(0x227D)},
        {QStringLiteral("subsetneq"),  QChar(0x228A)},
        {QStringLiteral("supsetneq"),  QChar(0x228B)},
        {QStringLiteral("sqsubseteq"), QChar(0x2291)},
        {QStringLiteral("sqsupseteq"), QChar(0x2292)},
        {QStringLiteral("sqcup"),      QChar(0x2294)},
        {QStringLiteral("sqcap"),      QChar(0x2293)},
        {QStringLiteral("vdash"),      QChar(0x22A2)},
        {QStringLiteral("dashv"),      QChar(0x22A3)},
        {QStringLiteral("models"),     QChar(0x22A8)},
        {QStringLiteral("top"),        QChar(0x22A4)},
        {QStringLiteral("bot"),        QChar(0x22A5)},
        {QStringLiteral("asymp"),      QChar(0x224D)},
        {QStringLiteral("doteq"),      QChar(0x2250)},
        {QStringLiteral("odot"),       QChar(0x2299)},
        {QStringLiteral("nleq"),       QChar(0x2270)},
        {QStringLiteral("ngeq"),       QChar(0x2271)},
        {QStringLiteral("nless"),      QChar(0x226E)},
        {QStringLiteral("ngtr"),       QChar(0x226F)},
        {QStringLiteral("nsubseteq"),  QChar(0x2288)},
        {QStringLiteral("nsupseteq"),  QChar(0x2289)},
        // Grandes operadores adicionales (en \sum/\int conviven con isBigOp del
        // motor 2D; aquí dan su glifo inline).
        {QStringLiteral("bigcup"),     QChar(0x22C3)},
        {QStringLiteral("bigcap"),     QChar(0x22C2)},
        {QStringLiteral("bigvee"),     QChar(0x22C1)},
        {QStringLiteral("bigwedge"),   QChar(0x22C0)},
        {QStringLiteral("bigoplus"),   QChar(0x2A01)},
        {QStringLiteral("bigotimes"),  QChar(0x2A02)},
        {QStringLiteral("bigodot"),    QChar(0x2A00)},
        {QStringLiteral("bigsqcup"),   QChar(0x2A06)},
        // Más flechas
        {QStringLiteral("Uparrow"),            QChar(0x21D1)},
        {QStringLiteral("Downarrow"),          QChar(0x21D3)},
        {QStringLiteral("updownarrow"),        QChar(0x2195)},
        {QStringLiteral("Updownarrow"),        QChar(0x21D5)},
        {QStringLiteral("hookrightarrow"),     QChar(0x21AA)},
        {QStringLiteral("hookleftarrow"),      QChar(0x21A9)},
        {QStringLiteral("longrightarrow"),     QChar(0x27F6)},
        {QStringLiteral("longleftarrow"),      QChar(0x27F5)},
        {QStringLiteral("longleftrightarrow"), QChar(0x27F7)},
        {QStringLiteral("Longrightarrow"),     QChar(0x27F9)},
        {QStringLiteral("Longleftarrow"),      QChar(0x27F8)},
        {QStringLiteral("Longleftrightarrow"), QChar(0x27FA)},
        {QStringLiteral("rightharpoonup"),     QChar(0x21C0)},
        {QStringLiteral("leftharpoonup"),      QChar(0x21BC)},
        // Conjuntos numéricos (Blackboard bold). Están aquí para el camino inverso
        // (`unicodeToLatex`); al leer TeX los pone `styledMathAlphabet`.
        {QStringLiteral("mathbb{R}"), QChar(0x211D)},
        {QStringLiteral("mathbb{N}"), QChar(0x2115)},
        {QStringLiteral("mathbb{Z}"), QChar(0x2124)},
        {QStringLiteral("mathbb{Q}"), QChar(0x211A)},
        {QStringLiteral("mathbb{C}"), QChar(0x2102)},
        {QStringLiteral("mathbb{P}"), QChar(0x2119)},
    };
    return m;
}

// Comandos TeX que se traducen a más de un carácter Unicode (raros).
const QHash<QString, QString> &multiCharCommands()
{
    static const QHash<QString, QString> m = {
        {QStringLiteral("sqrt"), QString(QChar(0x221A))},   // se trata aparte si lleva arg
        {QStringLiteral("quad"),  QString(QChar(0x2003))},              // espacio em
        {QStringLiteral("qquad"), QString(2, QChar(0x2003))},          // doble em
    };
    return m;
}

// Caracteres que tienen forma superíndice en Unicode.
QChar toSuperscript(QChar c)
{
    static const QHash<QChar, QChar> m = {
        {QLatin1Char('0'), QChar(0x2070)}, {QLatin1Char('1'), QChar(0x00B9)},
        {QLatin1Char('2'), QChar(0x00B2)}, {QLatin1Char('3'), QChar(0x00B3)},
        {QLatin1Char('4'), QChar(0x2074)}, {QLatin1Char('5'), QChar(0x2075)},
        {QLatin1Char('6'), QChar(0x2076)}, {QLatin1Char('7'), QChar(0x2077)},
        {QLatin1Char('8'), QChar(0x2078)}, {QLatin1Char('9'), QChar(0x2079)},
        {QLatin1Char('+'), QChar(0x207A)}, {QLatin1Char('-'), QChar(0x207B)},
        {QLatin1Char('='), QChar(0x207C)}, {QLatin1Char('('), QChar(0x207D)},
        {QLatin1Char(')'), QChar(0x207E)}, {QLatin1Char('n'), QChar(0x207F)},
        {QLatin1Char('i'), QChar(0x2071)},
        {QLatin1Char('a'), QChar(0x1D43)}, {QLatin1Char('b'), QChar(0x1D47)},
        {QLatin1Char('c'), QChar(0x1D9C)}, {QLatin1Char('d'), QChar(0x1D48)},
        {QLatin1Char('e'), QChar(0x1D49)}, {QLatin1Char('f'), QChar(0x1DA0)},
        {QLatin1Char('g'), QChar(0x1D4D)}, {QLatin1Char('h'), QChar(0x02B0)},
        {QLatin1Char('j'), QChar(0x02B2)}, {QLatin1Char('k'), QChar(0x1D4F)},
        {QLatin1Char('l'), QChar(0x02E1)}, {QLatin1Char('m'), QChar(0x1D50)},
        {QLatin1Char('o'), QChar(0x1D52)}, {QLatin1Char('p'), QChar(0x1D56)},
        {QLatin1Char('r'), QChar(0x02B3)}, {QLatin1Char('s'), QChar(0x02E2)},
        {QLatin1Char('t'), QChar(0x1D57)}, {QLatin1Char('u'), QChar(0x1D58)},
        {QLatin1Char('v'), QChar(0x1D5B)}, {QLatin1Char('w'), QChar(0x02B7)},
        {QLatin1Char('x'), QChar(0x02E3)}, {QLatin1Char('y'), QChar(0x02B8)},
        {QLatin1Char('z'), QChar(0x1DBB)},
    };
    const auto it = m.constFind(c);
    return it != m.cend() ? it.value() : QChar();
}

// Caracteres con forma subíndice en Unicode (bastantes menos que los súper).
QChar toSubscript(QChar c)
{
    static const QHash<QChar, QChar> m = {
        {QLatin1Char('0'), QChar(0x2080)}, {QLatin1Char('1'), QChar(0x2081)},
        {QLatin1Char('2'), QChar(0x2082)}, {QLatin1Char('3'), QChar(0x2083)},
        {QLatin1Char('4'), QChar(0x2084)}, {QLatin1Char('5'), QChar(0x2085)},
        {QLatin1Char('6'), QChar(0x2086)}, {QLatin1Char('7'), QChar(0x2087)},
        {QLatin1Char('8'), QChar(0x2088)}, {QLatin1Char('9'), QChar(0x2089)},
        {QLatin1Char('+'), QChar(0x208A)}, {QLatin1Char('-'), QChar(0x208B)},
        {QLatin1Char('='), QChar(0x208C)}, {QLatin1Char('('), QChar(0x208D)},
        {QLatin1Char(')'), QChar(0x208E)},
        {QLatin1Char('a'), QChar(0x2090)}, {QLatin1Char('e'), QChar(0x2091)},
        {QLatin1Char('h'), QChar(0x2095)}, {QLatin1Char('i'), QChar(0x1D62)},
        {QLatin1Char('j'), QChar(0x2C7C)}, {QLatin1Char('k'), QChar(0x2096)},
        {QLatin1Char('l'), QChar(0x2097)}, {QLatin1Char('m'), QChar(0x2098)},
        {QLatin1Char('n'), QChar(0x2099)}, {QLatin1Char('o'), QChar(0x2092)},
        {QLatin1Char('p'), QChar(0x209A)}, {QLatin1Char('r'), QChar(0x1D63)},
        {QLatin1Char('s'), QChar(0x209B)}, {QLatin1Char('t'), QChar(0x209C)},
        {QLatin1Char('u'), QChar(0x1D64)}, {QLatin1Char('v'), QChar(0x1D65)},
        {QLatin1Char('x'), QChar(0x2093)},
    };
    const auto it = m.constFind(c);
    return it != m.cend() ? it.value() : QChar();
}

// Lee un identificador TeX a partir de `i` (que apunta justo después de `\`):
// letras consecutivas. Avanza `i`.
QString readCommand(const QString &s, int &i)
{
    const int start = i;
    while (i < s.size() && s.at(i).isLetter())
        ++i;
    return s.mid(start, i - start);
}

// Lee un grupo `{...}` desde `i` (que apunta a `{`), devolviendo el contenido
// sin las llaves y avanzando `i` justo tras la `}` de cierre. Si no hay
// cierre, devuelve el resto.
QString readGroup(const QString &s, int &i)
{
    if (i >= s.size() || s.at(i) != QLatin1Char('{'))
        return QString();
    ++i;  // consume '{'
    const int start = i;
    int depth = 1;
    while (i < s.size() && depth > 0) {
        const QChar c = s.at(i);
        if (c == QLatin1Char('{'))
            ++depth;
        else if (c == QLatin1Char('}'))
            --depth;
        if (depth > 0)
            ++i;
    }
    const QString content = s.mid(start, i - start);
    if (i < s.size() && s.at(i) == QLatin1Char('}'))
        ++i;
    return content;
}

// Aplana un texto en forma de script (super/sub) usando el repertorio Unicode
// (`x²`, `Hᵢ`). Si algún carácter no tiene forma → devuelve el arg precedido de
// `^`/`_`, que es lo más legible cuando no se dispone de formato rico.
QString flattenScriptToUnicode(const QString &arg, bool sup)
{
    QString out;
    out.reserve(arg.size());
    for (const QChar c : arg) {
        const QChar mapped = sup ? toSuperscript(c) : toSubscript(c);
        if (mapped.isNull())
            return QLatin1Char(sup ? '^' : '_') + arg;
        out += mapped;
    }
    return out;
}

} // namespace

// Convierte un comando TeX (sin barra invertida) a Unicode si está en la
// tabla; si no, devuelve `\nombre` para que el usuario vea el error. Público
// (declarado en mathblocks.h) para que el motor de maquetación 2D (mathlayout)
// reutilice la misma tabla de glifos sin duplicarla.
QString commandToUnicode(const QString &cmd)
{
    const auto it = singleCharCommands().constFind(cmd);
    if (it != singleCharCommands().cend())
        return QString(it.value());
    const auto itm = multiCharCommands().constFind(cmd);
    if (itm != multiCharCommands().cend())
        return itm.value();
    // Nombres de función / operadores que se componen como texto (sin `\`):
    // \lim, \sin, \log… En matemáticas van en redonda, pero aquí basta con el
    // propio nombre (el italic del run es aceptable).
    static const QSet<QString> functionNames = {
        QStringLiteral("lim"),    QStringLiteral("sin"),    QStringLiteral("cos"),
        QStringLiteral("tan"),    QStringLiteral("cot"),    QStringLiteral("sec"),
        QStringLiteral("csc"),    QStringLiteral("sinh"),   QStringLiteral("cosh"),
        QStringLiteral("tanh"),   QStringLiteral("arcsin"), QStringLiteral("arccos"),
        QStringLiteral("arctan"), QStringLiteral("log"),    QStringLiteral("ln"),
        QStringLiteral("exp"),    QStringLiteral("max"),    QStringLiteral("min"),
        QStringLiteral("sup"),    QStringLiteral("inf"),    QStringLiteral("det"),
        QStringLiteral("dim"),    QStringLiteral("gcd"),    QStringLiteral("arg"),
        QStringLiteral("deg"),    QStringLiteral("ker"),    QStringLiteral("mod"),
    };
    if (functionNames.contains(cmd))
        return cmd;
    return QLatin1Char('\\') + cmd;
}

QChar accentCombiningChar(const QString &cmd)
{
    static const QHash<QString, QChar> m = {
        {QStringLiteral("hat"),       QChar(0x0302)}, {QStringLiteral("widehat"),   QChar(0x0302)},
        {QStringLiteral("bar"),       QChar(0x0304)}, {QStringLiteral("overline"),  QChar(0x0304)},
        {QStringLiteral("underline"), QChar(0x0332)},
        {QStringLiteral("tilde"),     QChar(0x0303)}, {QStringLiteral("widetilde"), QChar(0x0303)},
        {QStringLiteral("vec"),       QChar(0x20D7)},
        {QStringLiteral("dot"),       QChar(0x0307)}, {QStringLiteral("ddot"),      QChar(0x0308)},
        {QStringLiteral("acute"),     QChar(0x0301)}, {QStringLiteral("grave"),     QChar(0x0300)},
        {QStringLiteral("check"),     QChar(0x030C)}, {QStringLiteral("breve"),     QChar(0x0306)},
    };
    return m.value(cmd, QChar());
}

QString takeCharacter(const QString &tex, int &i)
{
    const bool pair = tex.at(i).isHighSurrogate() && i + 1 < tex.size()
                      && tex.at(i + 1).isLowSurrogate();
    const QString character = tex.mid(i, pair ? 2 : 1);
    i += int(character.size());
    return character;
}

QString readTokenAsUnicode(const QString &tex, int &i)
{
    const int n = tex.size();
    if (i >= n)
        return QString();
    if (tex.at(i) == QLatin1Char('\\')) {
        ++i;
        if (i < n && tex.at(i).isLetter())
            return commandToUnicode(readCommand(tex, i));
        if (i < n && tex.at(i) == QLatin1Char('|')) {
            ++i;
            return QString(QChar(0x2016));  // `\|` es la doble barra, la de la norma
        }
        if (i < n)
            return takeCharacter(tex, i);  // \{ \} \/ y demás delimitadores con escape
        return QStringLiteral("\\");
    }
    return takeCharacter(tex, i);
}

bool isStyledAlphabetCommand(const QString &cmd)
{
    return cmd == QLatin1String("mathcal") || cmd == QLatin1String("mathscr")
           || cmd == QLatin1String("mathfrak") || cmd == QLatin1String("mathbb");
}

bool isFontCommand(const QString &cmd)
{
    static const QSet<QString> commands = {
        QStringLiteral("text"),   QStringLiteral("mathrm"), QStringLiteral("mathbf"),
        QStringLiteral("mathit"), QStringLiteral("mathsf"), QStringLiteral("mathtt"),
        QStringLiteral("operatorname"),
    };
    return commands.contains(cmd);
}

QString fontCommandText(const QString &cmd, const QString &arg)
{
    return cmd == QLatin1String("text") ? arg : texToUnicode(arg);
}

QString readArgument(const QString &tex, int &i)
{
    const int n = tex.size();
    const auto skipSpaces = [&](int from) {
        while (from < n && tex.at(from).isSpace())
            ++from;
        return from;
    };
    int k = skipSpaces(i);
    if (k >= n || tex.at(k) == QLatin1Char('}'))
        return QString();
    i = k;
    if (tex.at(i) == QLatin1Char('{'))
        return readGroup(tex, i);
    if (tex.at(i) != QLatin1Char('\\'))
        return takeCharacter(tex, i);
    // Una orden, con los argumentos que pida. Sin recursión: `\hat\hat\hat…` no tiene límite.
    const int start = i;
    for (int pending = 1; pending > 0; --pending) {
        k = skipSpaces(i);
        if (k >= n || tex.at(k) == QLatin1Char('}'))
            break;
        i = k;
        if (tex.at(i) == QLatin1Char('{')) {
            readGroup(tex, i);
            continue;
        }
        if (tex.at(i) != QLatin1Char('\\') || i + 1 >= n) {
            takeCharacter(tex, i);
            continue;
        }
        ++i;
        if (!tex.at(i).isLetter()) {
            takeCharacter(tex, i);
            continue;
        }
        const QString cmd = readCommand(tex, i);
        if (cmd == QLatin1String("frac") || cmd == QLatin1String("binom")) {
            pending += 2;
        } else if (cmd == QLatin1String("sqrt")) {
            ++pending;
            k = skipSpaces(i);
            if (k < n && tex.at(k) == QLatin1Char('['))
                if (const int close = tex.indexOf(QLatin1Char(']'), k); close >= 0)
                    i = close + 1;
        } else if (cmd == QLatin1String("not") || isStyledAlphabetCommand(cmd)
                   || isFontCommand(cmd) || !accentCombiningChar(cmd).isNull()) {
            ++pending;
        }
    }
    return tex.mid(start, i - start);
}

void skipRowOptions(const QString &tex, int &i)
{
    if (i < tex.size() && tex.at(i) == QLatin1Char('*'))
        ++i;
    if (i < tex.size() && tex.at(i) == QLatin1Char('['))
        if (const int close = tex.indexOf(QLatin1Char(']'), i); close >= 0)
            i = close + 1;
}

// Filas y celdas de un entorno. `i` entra tras el `\begin{env}` y sale tras su `\end{…}`.
// Lo que hay dentro de unas llaves o de otro entorno es de la celda, separadores incluidos.
static QList<QStringList> readMatrixCells(const QString &tex, int &i)
{
    const int n = tex.size();
    QList<QStringList> rows(1);
    int start = i;
    int braces = 0;
    int environments = 0;
    const auto closeCell = [&](int end) {
        rows.last().append(tex.mid(start, end - start).trimmed());
    };
    while (i < n) {
        const QChar c = tex.at(i);
        const bool top = braces == 0 && environments == 0;
        if (c == QLatin1Char('\\')) {
            const QStringView rest = QStringView(tex).sliced(i);
            if (rest.startsWith(QLatin1String("\\begin{"))) {
                ++environments;
                i += 6;
            } else if (rest.startsWith(QLatin1String("\\end{"))) {
                if (environments == 0) {
                    closeCell(i);
                    i += 4;
                    readGroup(tex, i);
                    return rows;
                }
                --environments;
                i += 4;
            } else {
                if (top && rest.startsWith(QLatin1String("\\\\"))) {
                    closeCell(i);
                    rows.append(QStringList());
                    i += 2;
                    skipRowOptions(tex, i);
                    start = i;
                    continue;
                }
                i += 2;
            }
            continue;
        }
        if (c == QLatin1Char('{')) {
            ++braces;
        } else if (c == QLatin1Char('}')) {
            braces = std::max(0, braces - 1);
        } else if (top && c == QLatin1Char('&')) {
            closeCell(i);
            start = i + 1;
        }
        ++i;
    }
    i = n;
    closeCell(n);  // sin cerrar: todo lo que queda
    return rows;
}

TexEnvironment readEnvironment(const QString &tex, int &i)
{
    TexEnvironment environment;
    environment.name = readGroup(tex, i);
    const bool array = environment.name == QLatin1String("array");
    if ((array || environment.name.startsWith(QLatin1String("aligned"))) && i < tex.size()
        && tex.at(i) == QLatin1Char('['))
        skipRowOptions(tex, i);  // `[t]`
    if (array || environment.name == QLatin1String("alignedat"))
        environment.columns = readArgument(tex, i);  // `{l|cc}`, o cuántas hay
    environment.rows = readMatrixCells(tex, i);
    return environment;
}

namespace {
// Letra latina A-Z/a-z en su variante matemática Unicode (script, fraktur o hueca). El
// bloque astral de letras matemáticas (U+1D49C…) tiene «huecos»: varias letras se
// reservaron antes en «Letterlike Symbols» (BMP), así que hay que sustituirlas o
// el glifo sale en blanco. Las no latinas se devuelven sin tocar.
QString styledLetter(QChar c, const QString &cmd)
{
    auto ucs4 = [](char32_t cp) { return QString::fromUcs4(&cp, 1); };
    const ushort u = c.unicode();
    if (cmd == QLatin1String("mathbb")) {
        static const QHash<ushort, char32_t> upperExc = {
            {'C', 0x2102}, {'H', 0x210D}, {'N', 0x2115}, {'P', 0x2119},
            {'Q', 0x211A}, {'R', 0x211D}, {'Z', 0x2124},
        };
        if (u >= 'A' && u <= 'Z')
            return ucs4(upperExc.value(u, 0x1D538 + (u - 'A')));
        if (u >= 'a' && u <= 'z')
            return ucs4(0x1D552 + (u - 'a'));
        if (u >= '0' && u <= '9')
            return ucs4(0x1D7D8 + (u - '0'));
        return QString(c);
    }
    if (cmd == QLatin1String("mathfrak")) {
        static const QHash<ushort, char32_t> upperExc = {
            {'C', 0x212D}, {'H', 0x210C}, {'I', 0x2111}, {'R', 0x211C}, {'Z', 0x2128},
        };
        if (u >= 'A' && u <= 'Z')
            return ucs4(upperExc.value(u, 0x1D504 + (u - 'A')));
        if (u >= 'a' && u <= 'z')
            return ucs4(0x1D51E + (u - 'a'));
        return QString(c);
    }
    // Script / caligráfica (mathcal, mathscr).
    static const QHash<ushort, char32_t> upperExc = {
        {'B', 0x212C}, {'E', 0x2130}, {'F', 0x2131}, {'H', 0x210B}, {'I', 0x2110},
        {'L', 0x2112}, {'M', 0x2133}, {'R', 0x211B},
    };
    static const QHash<ushort, char32_t> lowerExc = {
        {'e', 0x212F}, {'g', 0x210A}, {'o', 0x2134},
    };
    if (u >= 'A' && u <= 'Z')
        return ucs4(upperExc.value(u, 0x1D49C + (u - 'A')));
    if (u >= 'a' && u <= 'z')
        return ucs4(lowerExc.value(u, 0x1D4B6 + (u - 'a')));
    return QString(c);
}
} // namespace

QString styledMathAlphabet(const QString &cmd, const QString &arg)
{
    const QString text = texToUnicode(arg);
    QString out;
    out.reserve(text.size());
    for (const QChar c : text)
        out += styledLetter(c, cmd);
    return out;
}

namespace {

// ── Inversos de las tablas TeX→Unicode, para el exportador LaTeX ──────────────
// Convierten un carácter Unicode «técnico» de vuelta a su comando LaTeX. Se
// construyen una sola vez a partir de las tablas directas de arriba (toSuperscript
// /toSubscript/singleCharCommands), así no se duplica el catálogo: al ampliar la
// tabla directa, el inverso la sigue.

// Carácter Unicode de super/subíndice → su carácter base ASCII (`¹`→'1', `ₙ`→'n'),
// o QChar nulo si no lo es.
QChar superscriptInverse(char32_t cp)
{
    static const QHash<char32_t, QChar> m = [] {
        QHash<char32_t, QChar> inv;
        for (int c = 0x20; c < 0x7f; ++c)
            if (const QChar up = toSuperscript(QChar(char16_t(c))); !up.isNull())
                inv.insert(up.unicode(), QChar(char16_t(c)));
        return inv;
    }();
    return m.value(cp);
}
QChar subscriptInverse(char32_t cp)
{
    static const QHash<char32_t, QChar> m = [] {
        QHash<char32_t, QChar> inv;
        for (int c = 0x20; c < 0x7f; ++c)
            if (const QChar dn = toSubscript(QChar(char16_t(c))); !dn.isNull())
                inv.insert(dn.unicode(), QChar(char16_t(c)));
        return inv;
    }();
    return m.value(cp);
}

// Carácter Unicode de símbolo/griego → comando LaTeX (sin la `\`), o vacío. Se parte del inverso de
// singleCharCommands, con preferencias explícitas donde varios comandos comparten
// glifo o donde Unicode y LaTeX difieren en qué variante es la «recta».
QString symbolCommandInverse(char32_t cp)
{
    static const QHash<char32_t, QString> m = [] {
        // Preferencias explícitas (ganan al auto-inverso).
        QHash<char32_t, QString> inv = {
            {0x2026, QStringLiteral("ldots")},                                  // …
            {0x2264, QStringLiteral("leq")},     {0x2265, QStringLiteral("geq")},
            {0x2260, QStringLiteral("neq")},
            {0x2192, QStringLiteral("rightarrow")}, {0x2190, QStringLiteral("leftarrow")},
            {0x21D4, QStringLiteral("Leftrightarrow")},
            {0x2205, QStringLiteral("emptyset")},
            {0x2227, QStringLiteral("wedge")},   {0x2228, QStringLiteral("vee")},
            {0x22A5, QStringLiteral("perp")},
            // phi/epsilon: Unicode 03C6=φ(rizada)=\varphi, 03D5=ϕ(recta)=\phi;
            // 03B5=ε=\varepsilon, 03F5=ϵ=\epsilon. El catálogo del editor los asigna
            // al revés (para el render); al exportar seguimos la convención LaTeX.
            {0x03C6, QStringLiteral("varphi")},  {0x03D5, QStringLiteral("phi")},
            {0x03B5, QStringLiteral("varepsilon")}, {0x03F5, QStringLiteral("epsilon")},
            // No están en el catálogo directo.
            {0x27C2, QStringLiteral("perp")},    // ⟂
            {0x03F0, QStringLiteral("varkappa")}, {0x03F4, QStringLiteral("Theta")},
            {0x03DC, QStringLiteral("digamma")}, {0x03DD, QStringLiteral("digamma")},
            {0x2206, QStringLiteral("Delta")}, {0x221A, QStringLiteral("surd")},
            {0x22C5, QStringLiteral("cdot")}, {0x2226, QStringLiteral("nparallel")},
            {0x2240, QStringLiteral("wr")}, {0x2249, QStringLiteral("not\\approx")},
            {0x2262, QStringLiteral("not\\equiv")}, {0x2284, QStringLiteral("not\\subset")},
            {0x2285, QStringLiteral("not\\supset")}, {0x225C, QStringLiteral("triangleq")},
            {0x2272, QStringLiteral("lesssim")}, {0x2273, QStringLiteral("gtrsim")},
            {0x228E, QStringLiteral("uplus")}, {0x22A9, QStringLiteral("Vdash")},
            {0x22B2, QStringLiteral("vartriangleleft")},
            {0x22B3, QStringLiteral("vartriangleright")},
            {0x22B4, QStringLiteral("trianglelefteq")}, {0x22B5, QStringLiteral("trianglerighteq")},
            {0x22C4, QStringLiteral("diamond")}, {0x22C8, QStringLiteral("bowtie")},
            {0x2A7D, QStringLiteral("leqslant")}, {0x2A7E, QStringLiteral("geqslant")},
            {0x2AAF, QStringLiteral("preceq")}, {0x2AB0, QStringLiteral("succeq")},
            {0x2196, QStringLiteral("nwarrow")}, {0x2197, QStringLiteral("nearrow")},
            {0x2198, QStringLiteral("searrow")}, {0x2199, QStringLiteral("swarrow")},
            {0x21CC, QStringLiteral("rightleftharpoons")}, {0x27FC, QStringLiteral("longmapsto")},
            {0x25E6, QStringLiteral("circ")}, {0x25CB, QStringLiteral("bigcirc")},
        };
        // Auto-inverso del catálogo. Orden estable (claves ordenadas) para que el
        // resultado sea reproducible pese a que QHash no ordena; no pisa las
        // preferencias.
        QStringList cmds = singleCharCommands().keys();
        cmds.sort();
        for (const QString &cmd : cmds) {
            const char32_t v = singleCharCommands().value(cmd).unicode();
            if (!inv.contains(v))
                inv.insert(v, cmd);
        }
        return inv;
    }();
    return m.value(cp);
}

// Letra/dígito matemático estilizado (bloque astral U+1D400–U+1D7FF y las
// excepciones «letterlike» reubicadas en el BMP) → comando LaTeX con argumento,
// p.ej. `𝒞`→"mathcal{C}", `𝔄`→"mathfrak{A}". Los estilos sin comando propio en
// amsmath+amssymb (negrita cursiva, sans-serif, dígitos double-struck…) se
// aproximan al más cercano que compile. Vacío si `cp` no es de esa clase.
QString styledAlphabetInverse(char32_t cp)
{
    // Excepciones del BMP: letras script/fraktur/double-struck que Unicode reubicó
    // en «Letterlike Symbols» (huecos del bloque astral). Las double-struck ℝℕℤℚℂℙ y
    // ℑℜ (Im/Re) ya las cubre singleCharCommands; aquí solo lo que falta.
    static const QHash<char32_t, QString> letterlike = {
        {0x212C, QStringLiteral("mathcal{B}")},  {0x2130, QStringLiteral("mathcal{E}")},
        {0x2131, QStringLiteral("mathcal{F}")},  {0x210B, QStringLiteral("mathcal{H}")},
        {0x2110, QStringLiteral("mathcal{I}")},  {0x2112, QStringLiteral("mathcal{L}")},
        {0x2133, QStringLiteral("mathcal{M}")},  {0x211B, QStringLiteral("mathcal{R}")},
        {0x212F, QStringLiteral("mathcal{e}")},  {0x210A, QStringLiteral("mathcal{g}")},
        {0x2134, QStringLiteral("mathcal{o}")},
        {0x212D, QStringLiteral("mathfrak{C}")}, {0x210C, QStringLiteral("mathfrak{H}")},
        {0x2128, QStringLiteral("mathfrak{Z}")},
        {0x210D, QStringLiteral("mathbb{H}")},
    };
    if (const auto it = letterlike.constFind(cp); it != letterlike.cend())
        return it.value();

    // Rangos alfabéticos del bloque astral: 26 mayúsculas (A–Z) seguidas de 26
    // minúsculas (a–z), 52 posiciones consecutivas por estilo. Los huecos (letras
    // reubicadas al BMP, arriba) quedan sin asignar en Unicode, así que no llegan.
    struct AlphaRange { char32_t start; const char *cmd; };
    static const AlphaRange alpha[] = {
        {0x1D400, "mathbf"},   {0x1D434, "mathit"},   {0x1D468, "mathbf"},    // bold, italic, bold-italic≈bf
        {0x1D49C, "mathcal"},  {0x1D4D0, "mathcal"},                          // script, bold-script≈cal
        {0x1D504, "mathfrak"}, {0x1D56C, "mathfrak"},                         // fraktur, bold-fraktur≈frak
        {0x1D538, "mathbb"},                                                  // double-struck
        {0x1D5A0, "mathsf"},   {0x1D5D4, "mathsf"},   {0x1D608, "mathsf"}, {0x1D63C, "mathsf"},  // sans variants
        {0x1D670, "mathtt"},                                                  // monospace
    };
    for (const auto &r : alpha)
        if (cp >= r.start && cp < r.start + 52) {
            const int idx = int(cp - r.start);
            const QChar base = QChar(char16_t(idx < 26 ? 'A' + idx : 'a' + (idx - 26)));
            return QString::fromLatin1(r.cmd) + QLatin1Char('{') + base + QLatin1Char('}');
        }

    // Dígitos estilizados. amssymb no da \mathbb de dígitos → los double-struck se
    // aproximan con \mathbf (p.ej. 𝟙, la función indicadora, → \mathbf{1}).
    struct DigitRange { char32_t start; const char *cmd; };
    static const DigitRange digit[] = {
        {0x1D7CE, "mathbf"},  {0x1D7D8, "mathbf"},  {0x1D7E2, "mathsf"},
        {0x1D7EC, "mathsf"},  {0x1D7F6, "mathtt"},
    };
    for (const auto &d : digit)
        if (cp >= d.start && cp < d.start + 10) {
            const QChar base = QChar(char16_t('0' + int(cp - d.start)));
            return QString::fromLatin1(d.cmd) + QLatin1Char('{') + base + QLatin1Char('}');
        }
    return QString();
}

} // namespace

QString unicodeToLatexMath(char32_t cp)
{
    // Super/subíndices: Unicode los tiene como carácter, T1 no los compone.
    if (const QChar base = superscriptInverse(cp); !base.isNull())
        return QStringLiteral("^{%1}").arg(base);
    if (const QChar base = subscriptInverse(cp); !base.isNull())
        return QStringLiteral("_{%1}").arg(base);
    if (cp == 0x2032)  // la de una derivada: \prime es mucho más grande
        return QStringLiteral("'");
    // Letras/dígitos matemáticos estilizados (script, fraktur, double-struck…).
    if (const QString alpha = styledAlphabetInverse(cp); !alpha.isEmpty())
        return QLatin1Char('\\') + alpha;
    // Griego y símbolos matemáticos.
    if (const QString cmd = symbolCommandInverse(cp); !cmd.isEmpty())
        return QLatin1Char('\\') + cmd;
    // Lo que en LaTeX no es una orden, o en la prosa es texto corriente.
    static const QHash<char32_t, QString> others = {
        {0x2212, QStringLiteral("-")},         {0x2215, QStringLiteral("/")},
        {0x2236, QStringLiteral(":")},         {0x2254, QStringLiteral(":=")},
        {0x00B0, QStringLiteral("^{\\circ}")}, {0x00B5, QStringLiteral("\\mu")},
        {0x0131, QStringLiteral("\\imath")},   {0x0237, QStringLiteral("\\jmath")},
        {0x2033, QStringLiteral("''")},        {0x03BF, QStringLiteral("{o}")},
    };
    if (const auto it = others.constFind(cp); it != others.cend())
        return it.value();
    // Las mayúsculas griegas iguales a una latina no tienen orden: LaTeX usa la latina.
    static constexpr char16_t greek[] = u"ΑΒΕΖΗΙΚΜΝΟΡΤΧ";
    static constexpr char latin[] = "ABEZHIKMNOPTX";
    for (int i = 0; latin[i]; ++i)
        if (cp == greek[i])
            return QStringLiteral("\\mathrm{%1}").arg(QLatin1Char(latin[i]));
    return QString();
}

QString unicodeToLatex(char32_t cp)
{
    // El latín-1 (`×`, `·`, `±`…) se queda como está: T1 lo compone y en la prosa suele ser
    // puntuación, no matemática. Y una `Α` suelta es una letra griega.
    const bool script = !superscriptInverse(cp).isNull();
    if ((cp < 0x0370 && !script) || (cp >= 0x0391 && cp <= 0x03BF && symbolCommandInverse(cp).isEmpty()))
        return QString();
    const QString math = cp == 0x2032 ? QStringLiteral("\\prime") : unicodeToLatexMath(cp);
    if (math.isEmpty() || math.startsWith(QLatin1Char('\'')))
        return QString();
    return QLatin1Char('$') + math + QLatin1Char('$');
}

// Vuelca el texto acumulado en `buffer` (si lo hay) como un run con `baseFmt` y lo
// limpia. Sub-paso común de los parsers de renderTexAsRuns.
static void flushBuffer(QList<MathRun> &runs, QString &buffer, const QTextCharFormat &baseFmt)
{
    if (!buffer.isEmpty()) {
        runs.append({buffer, baseFmt});
        buffer.clear();
    }
}

// \frac{num}{den}. `i` entra tras la orden y sale tras el denominador. Numerador y denominador van como sub-runs aparte para que sus
// super/subíndices internos también se rendericen elevados/bajados. Caso simple
// (un solo carácter en cada uno): usa el FRACTION SLASH (U+2044), que en fuentes
// con soporte se pinta como fracción tipográfica.
static void parseFrac(const QString &tex, int &i, const QTextCharFormat &baseFmt,
                      QList<MathRun> &runs, QString &buffer)
{
    const QString num = readArgument(tex, i);
    const QString den = readArgument(tex, i);
    if (num.size() == 1 && den.size() == 1
        && !num.at(0).isSpace() && !den.at(0).isSpace()) {
        buffer += num + QChar(0x2044) + den;
    } else {
        buffer += QLatin1Char('(');
        flushBuffer(runs, buffer, baseFmt);
        runs.append(renderTexAsRuns(num, baseFmt));
        buffer += QStringLiteral(")/(");
        flushBuffer(runs, buffer, baseFmt);
        runs.append(renderTexAsRuns(den, baseFmt));
        buffer += QLatin1Char(')');
    }
}

// \sqrt: emite "√" y su argumento recursivo (para que `\sqrt{x^2}` muestre el 2 elevado), sin
// paréntesis si es un carácter sin llaves.
static void parseSqrt(const QString &tex, int &i, int after, const QTextCharFormat &baseFmt,
                      QList<MathRun> &runs, QString &buffer)
{
    buffer += QChar(0x221A);
    if (after < tex.size() && tex.at(after) == QLatin1Char('['))
        return;  // con índice, se queda como está escrito
    const bool group = after < tex.size() && tex.at(after) == QLatin1Char('{');
    const QString arg = readArgument(tex, i);
    if (const QString plain = texToUnicode(arg); !group && plain.size() < 2) {
        buffer += plain;
        return;
    }
    buffer += QLatin1Char('(');
    flushBuffer(runs, buffer, baseFmt);
    runs.append(renderTexAsRuns(arg, baseFmt));
    buffer += QLatin1Char(')');
}

// Un entorno, en una línea: una matriz, con las filas separadas por `;` y las celdas por comas
// (`(1, 2; 3, 4)`, `{x, si x ≥ 0; −x, si x < 0`); unas ecuaciones alineadas, una tras otra. `i` entra
// en el `{nombre}` y sale tras su `\end{…}`.
static void parseEnvironment(const QString &tex, int &i, const QTextCharFormat &baseFmt,
                             QList<MathRun> &runs, QString &buffer)
{
    static const QHash<QString, QString> delimiters = {
        {QStringLiteral("pmatrix"), QStringLiteral("()")},
        {QStringLiteral("bmatrix"), QStringLiteral("[]")},
        {QStringLiteral("Bmatrix"), QStringLiteral("{}")},
        {QStringLiteral("vmatrix"), QStringLiteral("||")},
        {QStringLiteral("Vmatrix"), QStringLiteral("‖‖")},
        {QStringLiteral("cases"), QStringLiteral("{")},
    };
    const TexEnvironment environment = readEnvironment(tex, i);
    const QString sides = delimiters.value(environment.name);
    const bool grid = !sides.isEmpty() || environment.name.endsWith(QLatin1String("matrix"))
                      || environment.name == QLatin1String("array");
    buffer += sides.left(1);
    bool firstRow = true;
    for (const QStringList &row : environment.rows) {
        if (row.size() == 1 && row.first().isEmpty())
            continue;  // tras el último `\\`
        if (!firstRow)
            buffer += QStringLiteral("; ");
        firstRow = false;
        for (qsizetype cell = 0; cell < row.size(); ++cell) {
            if (cell > 0)
                buffer += grid ? QStringLiteral(", ") : QStringLiteral(" ");
            flushBuffer(runs, buffer, baseFmt);
            runs.append(renderTexAsRuns(row.at(cell), baseFmt));
        }
    }
    buffer += sides.mid(1);
}

// Super/subíndice (`^`/`_`). `i` entra apuntando al argumento (tras el ^/_) y sale
// tras consumirlo. El argumento se aplana a Unicode (texToUnicode recursivo) para
// envolverlo en UN solo run con vertical-align: aplanar aquí es lo que mantiene los
// scripts anidados manejables (el nivel exterior es Qt vertical-align y los
// interiores usan la versión Unicode super/sub).
static void parseScript(const QString &tex, int &i, bool sup,
                        const QTextCharFormat &baseFmt, QList<MathRun> &runs, QString &buffer)
{
    const QString arg = texToUnicode(readArgument(tex, i));
    flushBuffer(runs, buffer, baseFmt);
    QTextCharFormat f = baseFmt;
    f.setVerticalAlignment(sup ? QTextCharFormat::AlignSuperScript
                               : QTextCharFormat::AlignSubScript);
    runs.append({arg, f});
}

QString wrapTex(const QString &tex, bool block)
{
    const QString delim = block ? QStringLiteral("$$") : QStringLiteral("$");
    return delim + tex + delim;
}

QList<MathRun> renderTexAsRuns(const QString &tex, const QTextCharFormat &baseFmt)
{
    const TexDepthGuard depth;

    QList<MathRun> runs;
    QString buffer;

    // Anidamiento patológico: en vez de seguir recurriendo (y desbordar la pila),
    // se deja el resto del TeX como texto literal. La fórmula se verá «en crudo»
    // pero la app no cae.
    if (depth.overflow()) {
        runs.append({tex, baseFmt});
        return runs;
    }

    int i = 0;
    const int n = tex.size();
    while (i < n) {
        const QChar c = tex.at(i);

        if (c == QLatin1Char('\\')) {
            ++i;
            if (i >= n) { buffer += QLatin1Char('\\'); break; }
            if (tex.at(i) == QLatin1Char('\\')) {
                buffer += QLatin1Char(' ');
                skipRowOptions(tex, ++i);
                continue;
            }
            if (!tex.at(i).isLetter()) {
                // Comandos de espaciado: `\,` `\;` `\:` `\ ` → espacio fino; `\!`
                // → nada. El resto (`\$`, `\{`, `\_`…) es el carácter literal.
                const QChar e = tex.at(i);
                ++i;
                if (e == QLatin1Char(',') || e == QLatin1Char(';') || e == QLatin1Char(':')
                    || e == QLatin1Char(' '))
                    buffer += QChar(0x2009);  // thin space
                else if (e == QLatin1Char('|'))
                    buffer += QChar(0x2016);  // la doble barra de la norma
                else if (e != QLatin1Char('!'))
                    buffer += e;
                continue;
            }
            const QString cmd = readCommand(tex, i);

            int after = i;
            while (after < n && tex.at(after) == QLatin1Char(' ')) ++after;
            const bool hasArgument = after < n && tex.at(after) != QLatin1Char('}');

            if (cmd == QLatin1String("frac") && hasArgument) {
                parseFrac(tex, i, baseFmt, runs, buffer);
                continue;
            }

            if (cmd == QLatin1String("sqrt")) {
                parseSqrt(tex, i, after, baseFmt, runs, buffer);
                continue;
            }

            if (cmd == QLatin1String("begin") && i < n && tex.at(i) == QLatin1Char('{')) {
                parseEnvironment(tex, i, baseFmt, runs, buffer);
                continue;
            }

            // Acento: base + carácter combinante (x̂). Aplana el argumento.
            const QChar accent = accentCombiningChar(cmd);
            if (!accent.isNull() && hasArgument) {
                buffer += texToUnicode(readArgument(tex, i)) + accent;
                continue;
            }

            // \binom{n}{k}: inline no se puede apilar, así que se aproxima como
            // C(n, k) (el 2D sí lo apila; LaTeX emite \binom nativo).
            if (cmd == QLatin1String("binom") && hasArgument) {
                const QString a = readArgument(tex, i);
                const QString b = readArgument(tex, i);
                buffer += QStringLiteral("C(") + texToUnicode(a) + QStringLiteral(", ")
                          + texToUnicode(b) + QLatin1Char(')');
                continue;
            }

            // \left( … \right): delimitadores autoescalables. Inline no se
            // escalan, así que basta con emitir el delimitador y descartar la
            // palabra clave (antes salía el literal «\left»). `.` = delim. nulo.
            if (cmd == QLatin1String("left") || cmd == QLatin1String("right")) {
                int j = after;
                if (j < n && tex.at(j) == QLatin1Char('.'))
                    ++j;                                  // delimitador nulo: nada
                else
                    buffer += readTokenAsUnicode(tex, j);
                i = j;
                continue;
            }

            // \not X: negación genérica (combinante U+0338 sobre el operando).
            if (cmd == QLatin1String("not")) {
                int j = after;
                buffer += readTokenAsUnicode(tex, j) + QChar(0x0338);
                i = j;
                continue;
            }

            // \mathcal/\mathscr/\mathfrak/\mathbb{...}: cada letra a su variante
            // matemática Unicode.
            if (isStyledAlphabetCommand(cmd) && hasArgument) {
                buffer += styledMathAlphabet(cmd, readArgument(tex, i));
                continue;
            }

            if (isFontCommand(cmd) && hasArgument) {
                buffer += fontCommandText(cmd, readArgument(tex, i));
                continue;
            }

            buffer += commandToUnicode(cmd);
            continue;
        }

        if (c == QLatin1Char('^') || c == QLatin1Char('_')) {
            const bool sup = (c == QLatin1Char('^'));
            ++i;
            if (i >= n) { buffer += c; break; }
            parseScript(tex, i, sup, baseFmt, runs, buffer);
            continue;
        }

        if (c == QLatin1Char('{') || c == QLatin1Char('}')) { ++i; continue; }

        buffer += c;
        ++i;
    }
    flushBuffer(runs, buffer, baseFmt);
    return runs;
}

QString texToUnicode(const QString &tex)
{
    // Aplanado a una sola cadena: usa renderTexAsRuns y traduce cada run con
    // vertical-align a su forma Unicode super/sub (o el fallback `^x`/`_x` si
    // algún carácter no tiene representación elevada).
    QTextCharFormat empty;
    const QList<MathRun> runs = renderTexAsRuns(tex, empty);
    QString out;
    out.reserve(tex.size());
    for (const MathRun &r : runs) {
        const auto va = r.fmt.verticalAlignment();
        if (va == QTextCharFormat::AlignSuperScript)
            out += flattenScriptToUnicode(r.text, true);
        else if (va == QTextCharFormat::AlignSubScript)
            out += flattenScriptToUnicode(r.text, false);
        else
            out += r.text;
    }
    return out;
}

} // namespace mdmath
