/// \file
/// \brief Implementación del resaltador de código, fórmulas y ortografía (CodeBlockHighlighter).

#include "codehighlighter.h"

#include "admonitions.h"
#include "codeblock.h"
#include "codescan.h"
#include "literalhighlighter.h"
#include "mark.h"
#include "mathblocks.h"
#include "rehighlight.h"
#include "spellblock.h"
#include "spellchecker.h"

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
        && m_linkColor == colors.link && m_pageColor == colors.page)
        return;

    m_keywordColor = colors.keyword;
    m_stringColor = colors.string;
    m_commentColor = colors.comment;
    m_numberColor = colors.number;
    m_mathColor = colors.math;
    m_markColor = colors.mark;
    m_linkColor = colors.link;
    m_pageColor = colors.page;
    m_cache.clear();  // los colores de las reglas cambian con el tema
    rehighlightAll(*this);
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
        highlightAdmonition(text);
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

    // Después de lo anterior: dentro de una cadena o un comentario no hay palabras clave.
    QTextCharFormat string;
    string.setForeground(m_stringColor);
    QTextCharFormat comment;
    comment.setForeground(m_commentColor);
    comment.setFontItalic(true);
    // Lo que queda sin cerrar no pasa de un bloque de código al siguiente.
    const int state =
        mdcodeblock::startsNextFence(currentBlock()) ? 0 : qMax(0, previousBlockState());
    QList<mdsyntax::Token> tokens;
    setCurrentBlockState(mdcodescan::scanLine(text, spec, state, &tokens));
    for (const mdsyntax::Token &t : std::as_const(tokens))
        setFormat(t.start, t.length, t.kind == mdsyntax::Kind::Comment ? comment : string);
}

void CodeBlockHighlighter::addFormat(int start, int length, const QTextCharFormat &extra)
{
    for (int i = start; i < start + length; ++i) {
        QTextCharFormat merged = format(i);
        merged.merge(extra);
        setFormat(i, 1, merged);
    }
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

void CodeBlockHighlighter::highlightAdmonition(const QString &text)
{
    if (!m_pageColor.isValid() || !mdadmonition::isMarker(currentBlock()))
        return;
    const QString keyword = mdadmonition::markerKeyword(text);
    QTextCharFormat fmt;
    fmt.setForeground(mdadmonition::titleColor(keyword, m_pageColor));
    const qsizetype end = text.indexOf(QChar::LineSeparator);
    setFormat(0, int(end < 0 ? text.size() : end), fmt);
}

namespace {

// Recorre los fragmentos de PROSA del bloque —saltando lo que no lo es: código en
// línea (monoespaciado), fórmulas y enlaces— y llama a `apply` con el texto del
// fragmento y su desplazamiento dentro del bloque.
//
// El corrector no va por aquí sino por `mdspell::wordsIn`: una palabra puede estar repartida
// entre varios fragmentos.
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
    // Una marca puede llevar dentro negrita o código, que parten el texto en fragmentos: se
    // busca en el bloque entero, sin contar los `==` de lo que no es prosa.
    const QString text = currentBlock().text();
    QString prose(text.size(), QChar::ObjectReplacementCharacter);
    forEachProseFragment(currentBlock(), [&prose](const QString &piece, int offset) {
        prose.replace(offset, piece.size(), piece);
    });
    // El fondo es de la capa de presentación: no toca el Markdown (`==` viaja como
    // texto literal).
    for (const mdmark::Span &s : mdmark::spansIn(prose)) {
        // Solo el texto interior (entre los `==`), no los delimitadores.
        const int innerLen = s.length - 4;
        if (innerLen > 0)
            addFormat(s.start + 2, innerLen, mark);
    }
}

void CodeBlockHighlighter::highlightSpelling()
{
    if (!m_spell || !m_spell->isAvailable())
        return;  // sin diccionario no se subraya nada (coste cero)
    const QTextCharFormat underline = misspelledFormat();
    // El subrayado es de la capa de presentación: no toca el Markdown.
    const QTextBlock block = currentBlock();
    const QString text = block.text();
    for (const mdspell::Word &w : mdspell::wordsIn(block))
        if (!m_spell->isCorrect(text.mid(w.start, w.length)))
            addFormat(w.start, w.length, underline);
}
