/// \file
/// \brief Implementación del resaltador de código, fórmulas y ortografía (CodeBlockHighlighter).

#include "codehighlighter.h"

#include "codeblock.h"
#include "literalhighlighter.h"
#include "mark.h"
#include "mathblocks.h"
#include "spellchecker.h"
#include "spellscan.h"

#include <QFont>
#include <QTextBlock>
#include <QTextFragment>

CodeBlockHighlighter::CodeBlockHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
    // Colores iniciales del tema claro; el tema real los reajusta al aplicarse.
    setSyntaxColors(mdtheme::specFor(mdtheme::ThemeId::Light).syntax);
}

void CodeBlockHighlighter::setSpellChecker(SpellChecker *checker)
{
    m_spell = checker;
}

void CodeBlockHighlighter::setSyntaxColors(const mdtheme::SyntaxColors &colors)
{
    // Idempotente: si los colores no cambian, no rehacemos el resaltado (caro). Esto
    // hace barato reaplicar el tema al activar una pestaña (ThemeController::retarget):
    // solo la primera activación tras un cambio de tema real cuesta un rehighlight.
    if (m_keywordColor == colors.keyword && m_stringColor == colors.string
        && m_commentColor == colors.comment && m_numberColor == colors.number
        && m_mathColor == colors.math && m_markColor == colors.mark
        && m_linkColor == colors.link)
        return;

    m_keywordColor = colors.keyword;
    m_stringColor = colors.string;
    m_commentColor = colors.comment;
    m_numberColor = colors.number;
    m_mathColor = colors.math;
    m_markColor = colors.mark;
    m_linkColor = colors.link;
    m_cache.clear();  // los colores de las reglas cambian con el tema
    rehighlight();
}

const QList<CodeBlockHighlighter::Rule> &
CodeBlockHighlighter::rulesFor(const QString &language, const LangSpec &spec)
{
    const QString key = language.trimmed().toLower();
    const auto cached = m_cache.constFind(key);
    if (cached != m_cache.constEnd())
        return cached.value();

    QList<Rule> rules;

    if (!spec.keywords.isEmpty()) {
        QTextCharFormat kw;
        kw.setForeground(m_keywordColor);
        kw.setFontWeight(QFont::Bold);
        rules.append({QRegularExpression(
                          QStringLiteral("\\b(%1)\\b").arg(spec.keywords.join('|'))),
                      kw});
    }

    QTextCharFormat number;
    number.setForeground(m_numberColor);
    rules.append({QRegularExpression(QStringLiteral("\\b[0-9][0-9._a-fA-FxXeE]*\\b")),
                  number});

    QTextCharFormat string;
    string.setForeground(m_stringColor);
    rules.append({QRegularExpression(QStringLiteral("\"([^\"\\\\]|\\\\.)*\"")), string});
    rules.append({QRegularExpression(QStringLiteral("'([^'\\\\]|\\\\.)*'")), string});

    QTextCharFormat comment;
    comment.setForeground(m_commentColor);
    comment.setFontItalic(true);
    if (spec.slash)
        rules.append({QRegularExpression(QStringLiteral("//[^\n]*")), comment});
    if (spec.hash)
        rules.append({QRegularExpression(QStringLiteral("#[^\n]*")), comment});

    return *m_cache.insert(key, rules);
}

void CodeBlockHighlighter::highlightBlock(const QString &text)
{
    const QTextBlockFormat bf = currentBlock().blockFormat();

    // Fuera de bloques de código: pasamos a colorear fragmentos de fórmula
    // (si los hay) y nos vamos. El estado de bloque vuelve a -1.
    if (!bf.hasProperty(QTextFormat::BlockCodeFence)) {
        setCurrentBlockState(-1);
        highlightMathFragments();
        highlightLinks();
        highlightMarks();
        highlightSpelling();
        return;
    }

    const QString language = bf.stringProperty(QTextFormat::BlockCodeLanguage);
    const LangSpec spec = LanguageRegistry::specFor(language);
    const QList<Rule> &rules = rulesFor(language, spec);

    for (const Rule &rule : rules) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    // Comentarios /* */ (pueden abarcar varias líneas dentro del bloque).
    if (spec.block)
        highlightMultilineComments(text);
    else
        setCurrentBlockState(0);
}

void CodeBlockHighlighter::highlightMathFragments()
{
    if (!m_mathColor.isValid())
        return;
    const QTextBlock block = currentBlock();
    const int basePos = block.position();
    QTextCharFormat fmt;
    fmt.setForeground(m_mathColor);
    for (auto it = block.begin(); it != block.end(); ++it) {
        const QTextFragment frag = it.fragment();
        if (!frag.isValid())
            continue;
        if (!frag.charFormat().boolProperty(mdmath::IsMathProperty))
            continue;
        // setFormat solo merge-a el foreground: la cursiva, vertical-align y
        // demás del fragmento se conservan.
        setFormat(frag.position() - basePos, frag.length(), fmt);
    }
}

void CodeBlockHighlighter::highlightLinks()
{
    if (!m_linkColor.isValid())
        return;
    // Qt fija en el documento el color que tenía el tema al cargarlo. Cambiarlo ahí con cada
    // tema entraba en el historial, y deshacer devolvía el color del tema anterior.
    const QTextBlock block = currentBlock();
    QTextCharFormat fmt;
    fmt.setForeground(m_linkColor);
    for (auto it = block.begin(); it != block.end(); ++it) {
        const QTextFragment frag = it.fragment();
        if (frag.isValid() && frag.charFormat().isAnchor())
            setFormat(frag.position() - block.position(), frag.length(), fmt);
    }
}

namespace {

// Recorre los fragmentos de PROSA del bloque —saltando lo que no lo es: código en
// línea (monoespaciado), fórmulas y enlaces— y llama a `apply` con el texto del
// fragmento y su desplazamiento dentro del bloque.
//
// La regla de qué cuenta como prosa vivía copiada en el subrayado ortográfico y en
// el resaltado de `==`: si mañana hay que excluir un cuarto tipo de fragmento, así
// se toca en un solo sitio.
template <typename Apply>
void forEachProseFragment(const QTextBlock &block, Apply apply)
{
    const int basePos = block.position();
    for (auto it = block.begin(); it != block.end(); ++it) {
        const QTextFragment frag = it.fragment();
        if (!frag.isValid())
            continue;
        const QTextCharFormat cf = frag.charFormat();
        if (cf.fontFixedPitch() || cf.boolProperty(mdmath::IsMathProperty) || cf.isAnchor())
            continue;
        apply(frag.text(), frag.position() - basePos);
    }
}

}  // namespace

void CodeBlockHighlighter::highlightMarks()
{
    if (!m_markColor.isValid())
        return;
    QTextCharFormat mark;
    mark.setBackground(m_markColor);
    // El fondo es de la capa de presentación: no toca el Markdown (`==` viaja como
    // texto literal).
    forEachProseFragment(currentBlock(), [this, &mark](const QString &text, int offset) {
        for (const mdmark::Span &s : mdmark::spansIn(text)) {
            // Solo el texto interior (entre los `==`), no los delimitadores.
            const int innerLen = s.length - 4;
            if (innerLen > 0)
                setFormat(offset + s.start + 2, innerLen, mark);
        }
    });
}

void CodeBlockHighlighter::highlightSpelling()
{
    if (!m_spell || !m_spell->isAvailable())
        return;  // sin diccionario no se subraya nada (coste cero)
    const QTextCharFormat underline = misspelledFormat();
    // El subrayado es de la capa de presentación: no toca el Markdown.
    forEachProseFragment(currentBlock(),
                         [this, &underline](const QString &text, int offset) {
        for (const mdspell::Word &w : mdspell::tokenize(text)) {
            if (!m_spell->isCorrect(text.mid(w.start, w.length)))
                setFormat(offset + w.start, w.length, underline);
        }
    });
}

void CodeBlockHighlighter::highlightMultilineComments(const QString &text)
{
    static const QRegularExpression startExpr(QStringLiteral("/\\*"));
    static const QRegularExpression endExpr(QStringLiteral("\\*/"));

    QTextCharFormat comment;
    comment.setForeground(m_commentColor);
    comment.setFontItalic(true);

    setCurrentBlockState(0);

    int startIndex = 0;
    // Un comentario sin cerrar no pasa de un bloque de código al siguiente.
    if (previousBlockState() != 1 || mdcodeblock::startsNextFence(currentBlock()))
        startIndex = text.indexOf(startExpr);

    while (startIndex >= 0) {
        const QRegularExpressionMatch endMatch = endExpr.match(text, startIndex);
        const int endIndex = endMatch.capturedStart();
        int commentLength;
        if (endIndex == -1) {
            setCurrentBlockState(1);  // el comentario sigue en el bloque siguiente
            commentLength = text.length() - startIndex;
        } else {
            commentLength = endIndex - startIndex + endMatch.capturedLength();
        }
        setFormat(startIndex, commentLength, comment);
        startIndex = text.indexOf(startExpr, startIndex + commentLength);
    }
}
