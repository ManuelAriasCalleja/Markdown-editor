/// \file
/// \brief Implementación del texto para LaTeX: signos, símbolos, escrituras y palabras largas.

#include "latextext.h"

#include <QHash>
#include <QRegularExpression>
#include <QStringList>
#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

#include "exportutil.h"
#include "mathblocks.h"

namespace mdexport::latex {

namespace {

// Desde aquí están las flechas, los símbolos, los dingbats y los emoji.
constexpr uint kHighSymbolStart = 0x2190;

// Lo que pdflatex compone (inputenc utf8 + T1 + textcomp) entre U+00A0 y U+2190. La lista sale de
// compilar todos los caracteres de ese intervalo, uno a uno; cualquier otro es un error.
bool pdflatexComposes(uint cp)
{
    static constexpr std::pair<uint, uint> ranges[] = {
        {0x20, 0x7E},     {0xA0, 0x125},    {0x128, 0x137},   {0x139, 0x13E},   {0x141, 0x148},
        {0x14A, 0x165},   {0x168, 0x17E},   {0x192, 0x192},   {0x1C4, 0x1D4},   {0x1E2, 0x1E3},
        {0x1E6, 0x1EB},   {0x1F0, 0x1F0},   {0x1F4, 0x1F5},   {0x218, 0x21B},   {0x232, 0x233},
        {0x237, 0x237},   {0x2C6, 0x2C7},   {0x2D8, 0x2D9},   {0x2DB, 0x2DD},   {0xE3F, 0xE3F},
        {0x1E02, 0x1E03}, {0x1E0D, 0x1E0D}, {0x1E1E, 0x1E21}, {0x1E25, 0x1E25}, {0x1E30, 0x1E31},
        {0x1E37, 0x1E37}, {0x1E43, 0x1E43}, {0x1E45, 0x1E45}, {0x1E47, 0x1E47}, {0x1E5B, 0x1E5B},
        {0x1E63, 0x1E63}, {0x1E6D, 0x1E6D}, {0x1E8E, 0x1E91}, {0x1E9E, 0x1E9E}, {0x1EF2, 0x1EF3},
        {0x2010, 0x2016}, {0x2018, 0x201A}, {0x201C, 0x201E}, {0x2020, 0x2022}, {0x2026, 0x2026},
        {0x2030, 0x2031}, {0x2039, 0x203B}, {0x203D, 0x203D}, {0x2044, 0x2044}, {0x204E, 0x204E},
        {0x2052, 0x2052}, {0x20A1, 0x20A1}, {0x20A4, 0x20A4}, {0x20A6, 0x20A6}, {0x20A9, 0x20A9},
        {0x20AB, 0x20AC}, {0x20B1, 0x20B1}, {0x2103, 0x2103}, {0x2116, 0x2117}, {0x211E, 0x211E},
        {0x2120, 0x2120}, {0x2122, 0x2122}, {0x2126, 0x2127}, {0x212E, 0x212E},
    };
    return std::any_of(std::begin(ranges), std::end(ranges), [cp](const std::pair<uint, uint> &r) {
        return cp >= r.first && cp <= r.second;
    });
}

// Equivalentes de los símbolos frecuentes que no están en las tablas de las fórmulas.
const QHash<uint, QString> &symbolMap()
{
    static const QHash<uint, QString> m = {
        {0x2705, QStringLiteral("$\\checkmark$")},        // ✅
        {0x2714, QStringLiteral("$\\checkmark$")},        // ✔
        {0x2713, QStringLiteral("$\\checkmark$")},        // ✓
        {0x2611, QStringLiteral("$\\boxtimes$")},         // ☑
        {0x2612, QStringLiteral("$\\boxtimes$")},         // ☒
        {0x2610, QStringLiteral("$\\square$")},           // ☐
        {0x25A1, QStringLiteral("$\\square$")},           // □
        {0x25A0, QStringLiteral("$\\blacksquare$")},      // ■
        {0x25CF, QStringLiteral("$\\bullet$")},           // ●
        {0x2219, QStringLiteral("$\\bullet$")},           // ∙
        {0x25B6, QStringLiteral("$\\blacktriangleright$")},  // ▶
        {0x25C0, QStringLiteral("$\\blacktriangleleft$")},   // ◀
        {0x25B2, QStringLiteral("$\\blacktriangle$")},       // ▲
        {0x25BC, QStringLiteral("$\\blacktriangledown$")},   // ▼
        {0x274C, QStringLiteral("$\\times$")},            // ❌
        {0x2716, QStringLiteral("$\\times$")},            // ✖
        {0x2717, QStringLiteral("$\\times$")},            // ✗
        {0x2718, QStringLiteral("$\\times$")},            // ✘
        {0x2605, QStringLiteral("$\\bigstar$")},          // ★
        {0x2606, QStringLiteral("$\\star$")},             // ☆
        {0x2190, QStringLiteral("$\\leftarrow$")},        // ←
        {0x2192, QStringLiteral("$\\rightarrow$")},       // →
        {0x279C, QStringLiteral("$\\rightarrow$")},       // ➜
        {0x27A1, QStringLiteral("$\\rightarrow$")},       // ➡
        {0x2B05, QStringLiteral("$\\leftarrow$")},        // ⬅
        {0x2B06, QStringLiteral("$\\uparrow$")},          // ⬆
        {0x2B07, QStringLiteral("$\\downarrow$")},        // ⬇
        {0x2194, QStringLiteral("$\\leftrightarrow$")},   // ↔
        {0x21B5, QStringLiteral("$\\hookleftarrow$")},    // ↵
        {0x21D2, QStringLiteral("$\\Rightarrow$")},       // ⇒
        {0x21D0, QStringLiteral("$\\Leftarrow$")},        // ⇐
        {0x2266, QStringLiteral("$\\leqq$")},             // ≦
        {0x2267, QStringLiteral("$\\geqq$")},             // ≧
        {0x276F, QStringLiteral("$>$")},                  // ❯
        {0x26A0, QStringLiteral("(!)")},                  // ⚠
        {0x2423, QStringLiteral("\\textvisiblespace{}")},  // ␣
        {0x275D, QStringLiteral("``")},                   // ❝
        {0x275E, QStringLiteral("''")},                   // ❞
        {0x2122, QStringLiteral("\\texttrademark{}")},    // ™
        {0x2139, QStringLiteral("(i)")},                  // ℹ, que para Unicode es una letra
    };
    return m;
}

// Los marcos y bloques con los que se dibujan los árboles de directorios. pmboxdraw no tiene las
// líneas de puntos ni las esquinas redondas: van las que más se parecen.
QString boxDrawing(uint cp)
{
    if (cp < 0x2500 || cp > 0x259F)
        return QString();
    switch (cp) {
    case 0x2504: case 0x2508: case 0x254C: cp = 0x2500; break;
    case 0x2505: case 0x2509: case 0x254D: cp = 0x2501; break;
    case 0x2506: case 0x250A: case 0x254E: cp = 0x2502; break;
    case 0x2507: case 0x250B: case 0x254F: cp = 0x2503; break;
    case 0x256D: cp = 0x250C; break;
    case 0x256E: cp = 0x2510; break;
    case 0x256F: cp = 0x2518; break;
    case 0x2570: cp = 0x2514; break;
    case 0x2571: return QStringLiteral("/");
    case 0x2572: return QStringLiteral("\\textbackslash{}");
    case 0x2573: return QStringLiteral("$\\times$");
    default: break;
    }
    return QStringLiteral("\\pmboxdrawuni{%1}").arg(QString::number(cp, 16).toUpper());
}

// No se ven: uniones de emoji, marcas de orden y de dirección, selectores de variante. Y los de
// control (los colores de una terminal), que LaTeX no admite.
bool isInvisible(uint cp)
{
    return (cp < 0x20 && cp != u'\t' && cp != u'\n') || (cp >= 0x7F && cp < 0xA0) || cp == 0xAD
           || (cp >= 0x200B && cp <= 0x200F) || (cp >= 0x202A && cp <= 0x202E)
           || (cp >= 0x2060 && cp <= 0x2069) || cp == 0xFEFF || (cp >= 0xFE00 && cp <= 0xFE0F)
           || (cp >= 0xE0100 && cp <= 0xE01EF);
}

// Un acompañante CJK (`，`) que no es texto de esa escritura, en su forma estrecha, que es el mismo
// signo. Si no la tiene (`。`), se queda como está y sigue el camino de los demás símbolos.
uint foldFullWidth(uint cp)
{
    if (cp >= 0xFF01 && cp <= 0xFF5E)  // ＡＢＣ，！ → ABC,!
        return cp - 0xFEE0;
    if (cp == 0x3000)  // espacio ideográfico
        return u' ';
    return cp;
}

bool isLetter(uint cp)
{
    if (cp >= 0x20DD && cp <= 0x20E4)  // el recuadro de un emoji de tecla
        return false;
    return QChar::isLetter(cp) || QChar::isMark(cp) || QChar::isDigit(cp);
}

bool isRightToLeft(uint cp)
{
    const QChar::Direction direction = QChar::direction(cp);
    return direction == QChar::DirR || direction == QChar::DirAL;
}

bool isGreek(uint cp)
{
    return (cp >= 0x370 && cp <= 0x3FF) || (cp >= 0x1F00 && cp <= 0x1FFF);
}

// Letras que son otra con un adorno (`ﬁ`, `𝐀`): la que hay debajo. Vacío si no lo son.
QString plainForm(uint cp)
{
    if (!(cp >= 0xFB00 && cp <= 0xFB06) && !(cp >= 0x1D400 && cp <= 0x1D7FF))
        return QString();
    // Un solo paso: la normalización entera convierte también 𝜛 en π, y es otro signo.
    if (cp >= 0x1D400)
        return QChar::decomposition(cp);
    const char32_t c = cp;
    const QString text = QString::fromUcs4(&c, 1);
    const QString plain = text.normalized(QString::NormalizationForm_KC);
    return plain == text ? QString() : plain;
}

// ¿Una letra que solo sale con otro motor y otra fuente?
bool needsOtherFont(uint cp)
{
    return cp >= 0xA0 && !isCjkScriptChar(cp) && !isCjkCompanionChar(cp) && isLetter(cp)
           && !isInvisible(cp) && !pdflatexComposes(cp) && plainForm(cp).isEmpty()
           && !symbolMap().contains(cp) && mdmath::unicodeToLatex(cp).isEmpty();
}

// Dentro de Verbatim `$` y `^` son dos signos más: las fórmulas van con órdenes.
QString forCodeBlock(const QString &latex)
{
    if (latex.startsWith(QLatin1String("$^{")))
        return QStringLiteral("\\textsuperscript{%1}").arg(latex.mid(3, latex.size() - 5));
    if (latex.startsWith(QLatin1String("$_{")))
        return QStringLiteral("\\textsubscript{%1}").arg(latex.mid(3, latex.size() - 5));
    if (latex.size() > 2 && latex.startsWith(QLatin1Char('$')))
        return QStringLiteral("\\ensuremath{%1}").arg(latex.mid(1, latex.size() - 2));
    return latex;
}

// Los signos que LaTeX interpreta. Vacío si \p cp no es uno de ellos.
QString special(uint cp, Place place)
{
    const bool block = place == Place::CodeBlock;
    switch (cp) {
    case u'\\': return QStringLiteral("\\textbackslash{}");
    case u'{':  return QStringLiteral("\\{");
    case u'}':  return QStringLiteral("\\}");
    case 0x2028: return block ? QStringLiteral("\n") : QStringLiteral("\\newline\n");
    default: break;
    }
    if (block)
        return QString();
    switch (cp) {
    case u'&': return QStringLiteral("\\&");
    // En español, babel le quita a `\%` el espacio de delante y pone uno fino.
    case u'%': return place == Place::Code ? QStringLiteral("\\symbol{37}") : QStringLiteral("\\%");
    case u'$': return QStringLiteral("\\$");
    case u'#': return QStringLiteral("\\#");
    case u'_': return QStringLiteral("\\_");
    case u'~': return QStringLiteral("\\textasciitilde{}");
    case u'^': return QStringLiteral("\\textasciicircum{}");
    case u'`': return QStringLiteral("\\textasciigrave{}");
    case u'\'': return place == Place::Code ? QStringLiteral("\\textquotesingle{}") : QString();
    default: return QString();
    }
}

// Con la fuente T1, dos de estos seguidos se convierten en otro signo: `--opcion` salía con una
// raya, y `a << b`, con comillas.
bool joinsWithItself(uint cp)
{
    return cp == u'-' || cp == u'<' || cp == u'>' || cp == u',' || cp == u'\'';
}

// Detrás de estos es donde mejor queda partir una dirección o una ruta.
bool isBreakPoint(uint cp)
{
    static constexpr char16_t points[] = u"/._-&=?,:;+|@)]>";
    return std::find(std::begin(points), std::end(points) - 1, cp) != std::end(points) - 1;
}

// La orden de un acento suelto detrás de su letra (`x̂`); vacía si no lo es.
QString accentCommand(uint cp)
{
    for (const char *name : {"hat", "bar", "tilde", "vec", "dot", "ddot", "acute", "grave", "check",
                             "breve", "underline"}) {
        const QString command = QString::fromLatin1(name);
        if (mdmath::accentCombiningChar(command).unicode() == cp)
            return QLatin1Char('\\') + command;
    }
    return QString();
}

// Las órdenes cuyo argumento es texto, y no parte de la fórmula.
bool takesText(const QString &command)
{
    static const QStringList names = {
        QStringLiteral("text"),       QStringLiteral("textrm"),    QStringLiteral("textbf"),
        QStringLiteral("textit"),     QStringLiteral("textsf"),    QStringLiteral("texttt"),
        QStringLiteral("textnormal"), QStringLiteral("textup"),    QStringLiteral("mbox"),
        QStringLiteral("hbox"),       QStringLiteral("fbox"),      QStringLiteral("intertext"),
        QStringLiteral("tag"),        QStringLiteral("shortintertext")};
    return names.contains(command);
}

bool isAsciiLetter(uint cp)
{
    return cp < 0x80 && QChar::isLetter(cp);
}

// Escribe una fórmula signo a signo. Dentro de un `\text{…}` es texto, y fuera, matemáticas.
class FormulaWriter
{
public:
    FormulaWriter(const QString &tex, const Scripts &scripts, LatexIssues *issues)
        : m_chars(tex.normalized(QString::NormalizationForm_C).toUcs4())
        , m_scripts(scripts)
        , m_issues(issues)
    {
    }

    QString write()
    {
        while (m_i < m_chars.size()) {
            const uint cp = m_chars.at(m_i);
            if (isInvisible(cp))
                ++m_i;
            else if (cp == u'\\')
                command();
            else if (cp >= 0x80 && m_groups.last().text)
                m_out += text(m_chars.at(m_i++));
            else if (cp >= 0x80 || hasAccent())
                sign();
            else
                ascii(m_chars.at(m_i++));
        }
        flush();
        fillScript();
        return m_out;
    }

private:
    struct Group {
        bool text = false;
        bool upright = false;
        bool ofCommand = false;  // es el argumento de una orden
        int scriptsAfter = 0;  // los de m_scriptsOfBase, cuando se cierre
    };

    QString text(uint cp) const
    {
        const char32_t c = cp;
        return escape(QString::fromUcs4(&c, 1), Place::Prose, m_scripts, m_issues);
    }

    bool hasAccent() const
    {
        return !m_groups.last().text && m_i + 1 < m_chars.size()
               && QChar::isLetterOrNumber(m_chars.at(m_i))
               && !accentCommand(m_chars.at(m_i + 1)).isEmpty();
    }

    void command()
    {
        flush();
        qsizetype end = m_i + 1;
        while (end < m_chars.size() && isAsciiLetter(m_chars.at(end)))
            ++end;
        if (end == m_i + 1 && end < m_chars.size() && m_chars.at(end) < 0x80)
            ++end;  // `\{`, `\,`
        m_command = QString();
        for (qsizetype i = m_i + 1; i < end; ++i)
            m_command += QChar(char16_t(m_chars.at(i)));
        if (!m_command.isEmpty())  // `\α` no es ninguna orden
            m_out += QLatin1Char('\\') + m_command;
        m_i = end;
        endAtom();
    }

    // Lo que se acaba de escribir es el exponente o el subíndice que se esperaba, u otra base.
    void endAtom()
    {
        m_scriptsOfBase = m_pendingScript ? (m_scriptsOfBase & ~kOnlyPrimes) | m_pendingScript : 0;
        m_pendingScript = 0;
    }

    // Un segundo exponente detiene LaTeX; con `{}` delante es el de una base vacía.
    void separateScript(int bit)
    {
        if (m_pendingScript || !(m_scriptsOfBase & bit))
            return;
        m_out += QStringLiteral("{}");
        m_scriptsOfBase = 0;
    }

    void prime()
    {
        if (!(m_scriptsOfBase & kOnlyPrimes))  // `f''` y `f'^2` sí valen
            separateScript(kSuperscript);
        m_scriptsOfBase |= kSuperscript | kOnlyPrimes;
    }

    // `x_😀`: sin el signo, al subíndice le falta el argumento.
    void fillScript()
    {
        if (m_pendingScript)
            m_out += QStringLiteral("{}");
        m_pendingScript = 0;
    }

    void ascii(uint cp)
    {
        flush();
        if (cp == u'{') {
            Group inside = m_groups.last();
            if (!m_command.isEmpty())
                inside = {takesText(m_command), m_command == QLatin1String("mathrm")
                                                    || m_command == QLatin1String("operatorname")};
            inside.ofCommand = !m_command.isEmpty() || m_moreArguments;
            if (m_pendingScript)
                endAtom();
            else if (!inside.ofCommand)
                m_scriptsOfBase = 0;
            inside.scriptsAfter = m_scriptsOfBase;
            m_groups << inside;
            m_scriptsOfBase = 0;
            m_command.clear();
            m_out += QLatin1Char('{');
            return;
        }
        const bool text = m_groups.last().text;
        if (cp == u'}' && m_groups.size() > 1) {
            fillScript();
            const Group closed = m_groups.takeLast();
            m_scriptsOfBase = closed.scriptsAfter;
            m_moreArguments = closed.ofCommand && m_i < m_chars.size() && m_chars.at(m_i) == u'{';
            m_command.clear();
            m_out += QLatin1Char('}');
            return;
        }
        if (!text && (cp == u'^' || cp == u'_')) {
            const int bit = cp == u'^' ? kSuperscript : kSubscript;
            if (!(bit == kSuperscript && (m_scriptsOfBase & kOnlyPrimes)))
                separateScript(bit);
            m_pendingScript = bit;
            m_command.clear();
            m_out += QChar(char16_t(cp));
            return;
        }
        if (!text && cp == u'\'' && !m_pendingScript) {
            prime();
            m_command.clear();
            m_out += QLatin1Char('\'');
            return;
        }
        if (cp == u'$' && m_groups.size() > 1) {  // `\text{si $a$}`
            m_groups.last().text = !m_groups.last().text;
        } else if (cp == u'#' || (cp == u'%' && !m_chars.mid(m_i).contains(u'\n'))) {
            m_out += QLatin1Char('\\');  // un `%` sin más líneas comentaría el final de la fórmula
        }
        if (!QChar::isSpace(cp)) {
            m_command.clear();
            endAtom();
        } else {
            m_scriptsOfBase &= ~kOnlyPrimes;  // `f' ^2` no es `f'^2`
        }
        m_out += QChar(char16_t(cp));
    }

    void sign()
    {
        const uint cp = m_chars.at(m_i++);
        QString math = cp < 0x80 ? QString(QChar(char16_t(cp))) : mdmath::unicodeToLatexMath(cp);
        if (math.isEmpty())
            math = accentedSymbol(cp);
        if (math.isEmpty()) {
            math = text(cp);
            if (math.trimmed().isEmpty()) {
                flush();
                // Un hueco, que puede ser el argumento de una orden o la fórmula entera.
                m_out += math.isEmpty() ? QStringLiteral("{}") : math;
                if (math.isEmpty())
                    endAtom();
                return;
            }
            if (!math.startsWith(QLatin1Char('$'))) {  // una letra de otra escritura, o con tilde
                const bool upright = m_groups.last().upright || !QChar::isLetter(cp)
                                     || isCjkScriptChar(cp) || isRightToLeft(cp);
                if (upright != m_uprightLetters)
                    flush();
                m_uprightLetters = upright;
                m_letters += math;
                return;
            }
            math = math.mid(1, math.size() - 2);
        }
        flush();
        if (math.startsWith(QLatin1String("^{")) || math.startsWith(QLatin1String("_{"))) {
            script(math);
            return;
        }
        if (math.startsWith(QLatin1Char('\'')) && !m_pendingScript) {
            prime();
            m_out += math;
            m_command.clear();
            return;
        }
        if (m_i < m_chars.size()) {
            if (const QString accent = accentCommand(m_chars.at(m_i)); !accent.isEmpty()) {
                math = accent + QLatin1Char('{') + math + QLatin1Char('}');
                ++m_i;
            }
        }
        // Con argumento va entre llaves: puede ser él mismo el de una orden (`x^ℝ`, `\frac ℝ2`).
        if (math.contains(QLatin1Char('{')) && !math.startsWith(QLatin1Char('{')))
            math = QLatin1Char('{') + math + QLatin1Char('}');
        else if (math.startsWith(QLatin1Char('\\')) && m_i < m_chars.size()
                 && isAsciiLetter(m_chars.at(m_i)))
            math += QLatin1Char(' ');
        m_out += math;
        m_command.clear();
        endAtom();
    }

    // `ά` es una α con acento. Las latinas no: son las de una palabra, y van en cursiva.
    static QString accentedSymbol(uint cp)
    {
        const QString parts = QChar::decomposition(cp);
        if (QChar::decompositionTag(cp) != QChar::Canonical || parts.size() != 2)
            return QString();
        const QString base =
            parts.at(0).unicode() < 0x80 ? QString() : mdmath::unicodeToLatexMath(parts.at(0).unicode());
        const QString accent = accentCommand(parts.at(1).unicode());
        return base.isEmpty() || accent.isEmpty()
                   ? QString()
                   : accent + QLatin1Char('{') + base + QLatin1Char('}');
    }

    // `²³` es un solo exponente, y con dos LaTeX se detiene.
    void script(QString math)
    {
        const QChar kind = math.at(0);
        for (; m_i < m_chars.size(); ++m_i) {
            const QString next = mdmath::unicodeToLatexMath(m_chars.at(m_i));
            if (!next.startsWith(kind) || m_chars.at(m_i) < 0x80)
                break;
            math.insert(math.size() - 1, next.mid(2, next.size() - 3));
        }
        const int bit = kind == QLatin1Char('^') ? kSuperscript : kSubscript;
        if (m_pendingScript) {
            math = QLatin1Char('{') + math + QLatin1Char('}');
        } else {
            if (!(bit == kSuperscript && (m_scriptsOfBase & kOnlyPrimes)))
                separateScript(bit);
            m_pendingScript = bit;
        }
        endAtom();
        m_out += math;
        m_command.clear();
    }

    // En cursiva, como las demás letras de una fórmula. `\textit` y `\text` cambian de tamaño solas.
    void flush()
    {
        if (m_letters.isEmpty())
            return;
        const QString letters = (m_uprightLetters ? QStringLiteral("\\text{") : QStringLiteral("\\textit{"))
                                + m_letters + QLatin1Char('}');
        m_out += m_pendingScript ? QLatin1Char('{') + letters + QLatin1Char('}') : letters;
        m_letters.clear();
        m_command.clear();
        endAtom();
    }

    const QList<uint> m_chars;
    const Scripts m_scripts;
    LatexIssues *m_issues;
    qsizetype m_i = 0;
    QString m_out;
    QString m_letters;              // las que esperan su `\text`
    bool m_uprightLetters = false;
    QString m_command;              // la última, por si lo que sigue es su argumento
    QList<Group> m_groups = {Group()};
    static constexpr int kSuperscript = 1;
    static constexpr int kSubscript = 2;
    static constexpr int kOnlyPrimes = 4;
    int m_scriptsOfBase = 0;        // si lo anterior ya tiene exponente o subíndice
    bool m_moreArguments = false;   // lo que sigue es el segundo argumento de `\frac`
    int m_pendingScript = 0;        // detrás de un `^` o un `_`, cuál espera su argumento
};

// Los entornos que ya son una fórmula en su propia línea, y el equivalente que va dentro de otra.
const QHash<QString, QString> &displayEnvironments()
{
    static const QHash<QString, QString> m = {
        {QStringLiteral("align"), QStringLiteral("aligned")},
        {QStringLiteral("flalign"), QStringLiteral("aligned")},
        {QStringLiteral("eqnarray"), QStringLiteral("aligned")},
        {QStringLiteral("alignat"), QStringLiteral("alignedat")},
        {QStringLiteral("gather"), QStringLiteral("gathered")},
        {QStringLiteral("multline"), QStringLiteral("gathered")},
        {QStringLiteral("equation"), QStringLiteral("gathered")},
    };
    return m;
}

// El entorno que es toda la fórmula, si es uno solo de esos; vacío si no.
QString wholeEnvironment(const QString &formula)
{
    static const QRegularExpression beginRe(QStringLiteral("^\\\\begin\\{([a-z]+\\*?)\\}"));
    const QRegularExpressionMatch begin = beginRe.match(formula);
    if (!begin.hasMatch() || !displayEnvironments().contains(begin.captured(1).remove(QLatin1Char('*'))))
        return QString();
    const QString end = QStringLiteral("\\end{%1}").arg(begin.captured(1));
    return formula.indexOf(end) == formula.size() - end.size() ? begin.captured(1) : QString();
}

// MathJax admite estos entornos dentro de otra fórmula; LaTeX, no.
QString withInnerEnvironments(QString tex)
{
    static const QRegularExpression environmentRe(
        QStringLiteral("\\\\(begin|end)\\{([a-z]+)\\*?\\}"));
    for (qsizetype at = 0;;) {
        const QRegularExpressionMatch m = environmentRe.match(tex, at);
        if (!m.hasMatch())
            return tex;
        const QString inner = m.captured(2) == QLatin1String("split")
                                  ? QStringLiteral("aligned")
                                  : displayEnvironments().value(m.captured(2));
        at = m.capturedEnd();
        if (inner.isEmpty())
            continue;
        const QString changed = QStringLiteral("\\%1{%2}").arg(m.captured(1), inner);
        tex.replace(m.capturedStart(), m.capturedLength(), changed);
        at = m.capturedStart() + changed.size();
    }
}

// Un `\tag` solo vale fuera de todo lo demás, y \p allowed veces; los otros se escriben al lado de la
// fórmula. En \p kept, cuántos quedan.
QString withTags(const QString &tex, int allowed, int *kept = nullptr)
{
    static const QRegularExpression tokenRe(
        QStringLiteral("\\\\tag(\\*?)\\s*\\{|\\\\(begin|end)(?![A-Za-z])|\\\\[\\s\\S]|[{}]"));
    QString out;
    int depth = 0;
    int count = 0;
    qsizetype done = 0;
    for (QRegularExpressionMatch m = tokenRe.match(tex); m.hasMatch(); m = tokenRe.match(tex, done)) {
        const QString token = m.captured();
        out += QStringView(tex).mid(done, m.capturedStart() - done);
        done = m.capturedEnd();
        if (!token.startsWith(QLatin1String("\\tag"))) {
            if (token == QLatin1String("{") || token == QLatin1String("\\begin"))
                ++depth;
            else if (token == QLatin1String("}") || token == QLatin1String("\\end"))
                --depth;
            out += token;
            continue;
        }
        qsizetype end = done;
        for (int open = 1; end < tex.size(); ++end) {
            const QChar c = tex.at(end);
            if (c == QLatin1Char('\\'))
                ++end;
            else if (c == QLatin1Char('{'))
                ++open;
            else if (c == QLatin1Char('}') && --open == 0)
                break;
        }
        const QString content = tex.mid(done, end - done);
        done = qMin(end + 1, tex.size());
        if (depth == 0 && count < allowed) {
            ++count;
            out += token + content + QLatin1Char('}');
        } else {
            out += (m.captured(1).isEmpty() ? QStringLiteral("\\qquad\\text{(%1)}")
                                            : QStringLiteral("\\qquad\\text{%1}")).arg(content);
        }
    }
    if (kept)
        *kept = count;
    return out + tex.mid(done);
}

// ¿Acaba en un comentario? Se comería lo que se escriba detrás.
bool endsInComment(const QString &tex)
{
    static const QRegularExpression commentRe(QStringLiteral("(?<!\\\\)(?:\\\\\\\\)*%[^\\n]*$"));
    return tex.contains(commentRe);
}

// Lo que es el algoritmo de Unicode para el sentido de un texto, con los nombres de sus reglas.
using Direction = QChar::Direction;

bool isNumber(Direction d)
{
    return d == QChar::DirEN || d == QChar::DirAN;
}

// Para lo que tienen al lado, los números cuentan como texto de derecha a izquierda.
bool isStrong(Direction d)
{
    return d == QChar::DirL || d == QChar::DirR || isNumber(d);
}

Direction strongOf(Direction d)
{
    return d == QChar::DirL ? QChar::DirL : QChar::DirR;
}

// Números y los signos que llevan dentro (W1–W7).
void resolveNumbers(QList<Direction> &types, Direction own)
{
    Direction strong = own;
    for (qsizetype i = 0; i < types.size(); ++i) {
        if (types.at(i) == QChar::DirNSM)
            types[i] = i > 0 ? types.at(i - 1) : own;
        if (types.at(i) == QChar::DirL || types.at(i) == QChar::DirR || types.at(i) == QChar::DirAL)
            strong = types.at(i);
        else if (types.at(i) == QChar::DirEN && strong == QChar::DirAL)
            types[i] = QChar::DirAN;
    }
    std::replace(types.begin(), types.end(), QChar::DirAL, QChar::DirR);
    for (qsizetype i = 1; i + 1 < types.size(); ++i) {  // `2024/01`, `3,14`, `03-12`
        const Direction before = types.at(i - 1);
        if (before == types.at(i + 1)
            && ((types.at(i) == QChar::DirCS && isNumber(before))
                || (types.at(i) == QChar::DirES && before == QChar::DirEN)))
            types[i] = before;
    }
    for (qsizetype i = 0; i < types.size();) {  // `25 %`, `$5`
        qsizetype end = i;
        while (end < types.size() && types.at(end) == QChar::DirET)
            ++end;
        if (end > i
            && ((i > 0 && types.at(i - 1) == QChar::DirEN)
                || (end < types.size() && types.at(end) == QChar::DirEN)))
            std::fill(types.begin() + i, types.begin() + end, QChar::DirEN);
        i = end + 1;
    }
    strong = own;
    for (Direction &type : types) {
        if (type == QChar::DirL || type == QChar::DirR)
            strong = type;
        else if (type == QChar::DirEN && strong == QChar::DirL)
            type = QChar::DirL;
        else if (!isNumber(type))
            type = QChar::DirON;
    }
}

// Los dos paréntesis de una pareja van en el mismo sentido (N0).
void resolveBrackets(const QList<uint> &chars, QList<Direction> &types, Direction own)
{
    constexpr qsizetype kMaxOpen = 63;
    std::vector<std::pair<qsizetype, qsizetype>> pairs;
    QList<qsizetype> open;
    for (qsizetype i = 0; i < chars.size(); ++i) {
        if (types.at(i) != QChar::DirON || !QChar::hasMirrored(chars.at(i)))
            continue;
        if (QChar::category(chars.at(i)) == QChar::Punctuation_Open) {
            if (open.size() == kMaxOpen)
                break;
            open << i;
        } else if (QChar::category(chars.at(i)) == QChar::Punctuation_Close) {
            for (qsizetype o = open.size() - 1; o >= 0; --o) {
                if (QChar::mirroredChar(chars.at(open.at(o))) != chars.at(i))
                    continue;
                pairs.emplace_back(open.at(o), i);
                open.resize(o);
                break;
            }
        }
    }
    std::sort(pairs.begin(), pairs.end());
    for (const auto &[from, to] : pairs) {
        bool any = false;
        bool same = false;
        for (qsizetype i = from + 1; i < to && !same; ++i) {
            any = any || isStrong(types.at(i));
            same = isStrong(types.at(i)) && strongOf(types.at(i)) == own;
        }
        if (!any)
            continue;
        Direction direction = own;
        if (!same) {  // dentro solo hay del otro: lo es si también lo de delante
            qsizetype before = from - 1;
            while (before >= 0 && !isStrong(types.at(before)))
                --before;
            if (before >= 0)
                direction = strongOf(types.at(before));
        }
        types[from] = types[to] = direction;
    }
}

// Lo demás va como lo que tiene a los dos lados, o como el párrafo (N1 y N2).
void resolveNeutrals(QList<Direction> &types, Direction own)
{
    Direction before = own;
    for (qsizetype i = 0; i < types.size(); ++i) {
        if (isStrong(types.at(i))) {
            before = strongOf(types.at(i));
            continue;
        }
        qsizetype end = i;
        while (end < types.size() && !isStrong(types.at(end)))
            ++end;
        const Direction after = end < types.size() ? strongOf(types.at(end)) : own;
        std::fill(types.begin() + i, types.begin() + end, before == after ? before : own);
        i = end - 1;
    }
}

}  // namespace

Scripts scriptsIn(const QString &text)
{
    Scripts scripts;
    scripts.cjk = cjkScriptsIn(text).any();
    for (const uint cp : text.normalized(QString::NormalizationForm_C).toUcs4()) {
        scripts.other = scripts.other || needsOtherFont(cp);
        scripts.rightToLeft = scripts.rightToLeft || isRightToLeft(cp);
        if (scripts.other && scripts.rightToLeft)
            break;
    }
    return scripts;
}

QString formula(const QString &tex, const Scripts &scripts, LatexIssues *issues)
{
    return FormulaWriter(tex, scripts, issues).write();
}

QString mathMode(const QString &formula, bool block, bool displayed)
{
    // Una línea en blanco es un párrafo nuevo, y en una fórmula, un error.
    static const QRegularExpression blankRe(QStringLiteral("\\n(?:[ \\t]*\\n)+"));
    QString tex = formula.trimmed();
    tex.replace(blankRe, QStringLiteral("\n"));
    if (const QString name = displayed ? wholeEnvironment(tex) : QString(); !name.isEmpty()) {
        const qsizetype start = name.size() + 8;  // `\begin{…}`
        const qsizetype end = tex.size() - name.size() - 6;  // `\end{…}`
        const QString content = tex.mid(start, end - start);
        // `equation` con `align` dentro: con el de dentro basta.
        if (name.startsWith(QLatin1String("equation")) && !wholeEnvironment(content.trimmed()).isEmpty())
            return mathMode(content, block, displayed);
        const int tags = name.startsWith(QLatin1String("equation"))
                                 || name.startsWith(QLatin1String("multline"))
                             ? 1
                             : int(content.size());  // una por línea
        return tex.left(start) + withTags(withInnerEnvironments(content), tags) + tex.mid(end);
    }

    tex = withInnerEnvironments(tex);
    int tags = 0;
    tex = withTags(tex, block && displayed ? 1 : 0, &tags);
    if (tex.isEmpty())  // `$$` abriría una de bloque
        tex = QStringLiteral("{}");
    if (endsInComment(tex))
        tex += QLatin1Char('\n');
    if (block && displayed) {
        return tags > 0 ? QStringLiteral("\\begin{equation*}%1\\end{equation*}").arg(tex)
                        : mdmath::wrapTex(tex, true);
    }
    return mdmath::wrapTex(block ? QStringLiteral("\\displaystyle ") + tex : tex, false);
}

QList<int> directionLevels(const QString &text, bool rightToLeft)
{
    const Direction own = rightToLeft ? QChar::DirR : QChar::DirL;
    const QList<uint> chars = text.toUcs4();
    QList<uint> seen;  // las marcas de dirección sí cuentan, aunque no se vean
    QList<Direction> types;
    const auto counts = [](uint cp) {
        return !isInvisible(cp) || cp == 0x200E || cp == 0x200F;
    };
    for (const uint cp : chars) {
        if (counts(cp)) {
            seen << cp;
            types << QChar::direction(cp);
        }
    }
    resolveNumbers(types, own);
    resolveBrackets(seen, types, own);
    resolveNeutrals(types, own);

    QList<int> levels;
    levels.reserve(text.size());
    int level = rightToLeft ? 1 : 0;
    qsizetype at = 0;
    for (const uint cp : chars) {
        if (counts(cp)) {
            const Direction type = types.at(at++);
            level = type == QChar::DirR ? 1 : type == QChar::DirL && !rightToLeft ? 0 : 2;
        }
        const bool mirrored = level == 1 && QChar::hasMirrored(cp);
        levels << (mirrored ? kMirrored : level);
        if (QChar::requiresSurrogates(cp))
            levels << levels.last();
    }
    return levels;
}

void DirectionGroups::moveTo(int level)
{
    if (!changesAt(level))
        return;
    const auto closeTo = [this](int open) {
        for (; m_open > open; --m_open)
            m_out += QLatin1Char('}');
    };
    if (m_alone || level == kMirrored)
        closeTo(1);
    m_alone = level == kMirrored;
    const int wanted = qMin(level, 2);
    closeTo(wanted);
    for (; m_open < wanted; ++m_open)
        m_out += m_open == 1 ? QStringLiteral("\\textLR{") : QStringLiteral("\\textRL{");
}

QString directedText(const QString &text, Place place, const Scripts &scripts, LatexIssues *issues,
                     int longWord)
{
    if (!scripts.rightToLeft)
        return escape(text, place, scripts, issues, longWord);
    const QList<int> levels = directionLevels(text, text.isRightToLeft());
    QString out;
    DirectionGroups groups(out);
    for (qsizetype i = 0; i < text.size();) {
        const qsizetype end = directionEnd(levels, i, text.size());
        groups.moveTo(levels.at(i));
        out += escape(directionPiece(text, levels, i, end), place, scripts, issues, longWord);
        i = end;
    }
    groups.moveTo(0);
    return out;
}

qsizetype directionEnd(const QList<int> &levels, qsizetype from, qsizetype limit)
{
    qsizetype end = from + 1;
    while (levels.at(from) != kMirrored && end < limit && levels.at(end) == levels.at(from))
        ++end;
    return end;
}

QString directionPiece(const QString &text, const QList<int> &levels, qsizetype from, qsizetype end)
{
    return levels.at(from) == kMirrored ? QString(text.at(from).mirroredChar())
                                        : text.mid(from, end - from);
}

QString directionCommands()
{
    // Con lo que trae cada motor: el paquete bidi no está en todas las instalaciones.
    return QStringLiteral(
        "% Texto que se lee de derecha a izquierda, y al revés dentro de él.\n"
        "\\ifXeTeX\n"
        "  \\TeXXeTstate=1\n"
        "  \\DeclareRobustCommand{\\textRL}[1]{\\leavevmode\\beginR #1\\endR}\n"
        "  \\DeclareRobustCommand{\\textLR}[1]{\\leavevmode\\beginL #1\\endL}\n"
        "\\else\n"
        "  \\DeclareRobustCommand{\\textRL}[1]{\\leavevmode\\bgroup\\textdir TRT#1\\egroup}\n"
        "  \\DeclareRobustCommand{\\textLR}[1]{\\leavevmode\\bgroup\\textdir TLT#1\\egroup}\n"
        "\\fi\n"
        "\\pdfstringdefDisableCommands{\\def\\textRL#1{#1}\\def\\textLR#1{#1}}\n");
}

QString escape(const QString &text, Place place, const Scripts &scripts, LatexIssues *issues,
               int longWord, const Neighbours &around)
{
    const bool block = place == Place::CodeBlock;
    // Con las letras y sus tildes juntas, que es como las conoce LaTeX.
    const QList<uint> chars = text.normalized(QString::NormalizationForm_C).toUcs4();
    QString out;
    out.reserve(text.size());
    const auto raw = [&out](uint cp) {
        const char32_t c = cp;  // la versión con uint está obsoleta en Qt 6
        out += QString::fromUcs4(&c, 1);
    };
    const auto isSpace = [](uint cp) { return QChar::isSpace(cp); };
    // El chino y el japonés se parten por cualquier sitio sin ayuda.
    const auto endsWord = [&](uint cp) { return isSpace(cp) || isCjkScriptChar(cp) || isCjkCompanionChar(cp); };

    uint previous = around.previous;
    qsizetype wordEnd = 0;  // dónde acaba la palabra en la que se está
    qsizetype wordSize = 0;
    int sinceBreak = 0;
    for (qsizetype i = 0; i < chars.size(); ++i) {
        const uint original = chars.at(i);
        if (!block && i >= wordEnd) {  // Verbatim ya parte él las líneas
            wordEnd = i;
            while (wordEnd < chars.size() && !endsWord(chars.at(wordEnd)))
                ++wordEnd;
            sinceBreak = i == 0 ? around.before : 0;
            wordSize = wordEnd - i + sinceBreak + (wordEnd == chars.size() ? around.after : 0);
            if (wordEnd == i) {
                ++wordEnd;
                wordSize = 0;
            }
        }
        const bool afterSign =
            (isBreakPoint(previous) && !isBreakPoint(original))
            || (place == Place::Code && QChar::isLower(previous) && QChar::isUpper(original));
        if (sinceBreak > 0
            && ((wordSize > longWord && sinceBreak >= longWord)
                || (wordSize > longWord * 2 / 3 && afterSign))) {
            out += QStringLiteral("\\allowbreak{}");
            sinceBreak = 0;
            previous = 0;
        }
        ++sinceBreak;

        // Una escritura se conserva siempre; no es un símbolo suelto.
        if (isCjkScriptChar(original)) {
            raw(original);
            previous = original;
            continue;
        }
        uint cp = original;
        // Su puntuación solo es texto CJK si el documento trae esa escritura.
        if (isCjkCompanionChar(cp)) {
            if (scripts.cjk) {
                raw(cp);
                previous = cp;
                continue;
            }
            cp = foldFullWidth(cp);
        }
        if (isInvisible(cp))
            continue;
        if (!block && cp == previous && joinsWithItself(cp))
            out += QStringLiteral("{}");
        previous = cp;

        if (const QString command = special(cp, place); !command.isEmpty()) {
            out += command;
            continue;
        }
        if (cp < 0x80) {
            raw(cp);
            continue;
        }
        if (isSpace(cp) && cp != 0xA0) {  // los anchos y estrechos de Unicode
            out += QLatin1Char(' ');
            continue;
        }
        // En un texto griego son letras; en otro, símbolos de una fórmula.
        if (scripts.other && isGreek(cp)) {
            raw(cp);
            continue;
        }
        QString command = mdmath::unicodeToLatex(cp);
        if (command.isEmpty() && (cp >= kHighSymbolStart || !pdflatexComposes(cp)))
            command = symbolMap().value(cp);
        if (command.isEmpty())
            command = boxDrawing(cp);
        if (command.isEmpty() && cp >= 0x2460 && cp <= 0x2473)  // ①
            command = QStringLiteral("\\textcircled{%1}").arg(cp - 0x2460 + 1);
        if (!command.isEmpty()) {
            out += block ? forCodeBlock(command) : command;
            continue;
        }
        // Lo que queda al quitarle el estilo puede ser otro símbolo: 𝛼 es una α.
        if (const QString plain = plainForm(cp); !plain.isEmpty()) {
            if (cp >= 0x1D400) {  // y es de una fórmula: 𝚨 no es la letra de un texto griego
                command = QLatin1Char('$') + formula(plain, {}, issues) + QLatin1Char('$');
                out += block ? forCodeBlock(command) : command;
            } else {
                out += escape(plain, place, scripts, issues, longWord);
            }
        }
        else if (pdflatexComposes(cp) || isLetter(cp))
            raw(cp);
        else if (issues)
            ++issues->droppedSymbols;  // un emoji, por ejemplo
    }
    return out;
}

// No vale `escape`: su `~` → `\textasciitilde{}` deja las llaves dentro de la dirección, y hyperref
// acaba enlazando a «http://e.com/~{}manuel». Lee el argumento casi literal, así que basta con poner
// una barra a lo que TeX interpreta y codificar en porcentaje lo que no vale en una dirección.
QString url(const QString &url)
{
    static const QByteArray unsafe = "{}\\^\"<>|`";
    const QByteArray utf8 = url.toUtf8();
    QString out;
    out.reserve(utf8.size());
    for (const char raw : utf8) {
        const uchar b = static_cast<uchar>(raw);
        if (b == '#' || b == '%' || b == '&' || b == '_' || b == '$') {
            out += QLatin1Char('\\');
            out += QLatin1Char(static_cast<char>(b));
        } else if (b < 0x21 || b > 0x7E || unsafe.contains(static_cast<char>(b))) {
            // El `%` de la codificación va escapado: crudo comentaría la línea.
            out += QStringLiteral("\\%")
                   + QString::number(b, 16).rightJustified(2, QLatin1Char('0')).toUpper();
        } else {
            out += QLatin1Char(static_cast<char>(b));
        }
    }
    return out;
}

}  // namespace mdexport::latex
