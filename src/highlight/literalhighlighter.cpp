/// \file
/// \brief Implementación del resaltador de documentos literales.

#include "literalhighlighter.h"

#include "spellchecker.h"
#include "spellscan.h"

#include <QColor>

QTextCharFormat misspelledFormat()
{
    QTextCharFormat format;
    format.setUnderlineStyle(QTextCharFormat::SpellCheckUnderline);
    format.setUnderlineColor(QColor(0xd0, 0x30, 0x30));
    return format;
}

void LiteralHighlighter::highlightBlock(const QString &text)
{
    if (!m_spell || !m_spell->isAvailable())
        return;
    const QTextCharFormat underline = misspelledFormat();
    for (const mdspell::Word &w : mdspell::tokenize(text))
        if (!m_spell->isCorrect(text.mid(w.start, w.length)))
            setFormat(w.start, w.length, underline);
}
