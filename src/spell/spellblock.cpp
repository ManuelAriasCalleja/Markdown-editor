/// \file
/// \brief Implementación de qué palabras de un párrafo se corrigen.

#include "spellblock.h"

#include <QBitArray>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextFragment>

#include "admonitions.h"
#include "footnotes.h"
#include "mathblocks.h"
#include "rawhtml.h"

namespace mdspell {

QList<Word> wordsIn(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    if (format.hasProperty(QTextFormat::BlockCodeFence)
        || format.hasProperty(QTextFormat::BlockCodeLanguage))
        return {};
    const QString text = block.text();
    QList<Word> words = tokenize(text);
    if (words.isEmpty())
        return words;

    // Una posición de más a cada lado: lo que va pegado a una fórmula es de su palabra.
    QBitArray stuck(text.size() + 2);
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat chars = fragment.charFormat();
        if (chars.fontFixedPitch() || chars.isAnchor()
            || chars.boolProperty(mdmath::IsMathProperty)) {
            const int start = fragment.position() - block.position() + 1;
            stuck.fill(true, start, start + fragment.length());
        }
    }

    QBitArray syntax(text.size());
    const auto skip = [&syntax](qsizetype start, qsizetype length) {
        syntax.fill(true, start, qMin(start + length, syntax.size()));
    };
    if (text.contains(QLatin1Char('<')))
        for (const auto &[start, length] : mdhtml::markupIn(text))
            skip(start, length);
    if (text.contains(QLatin1String("[^"))) {
        for (const mdfootnote::Footnote &note : mdfootnote::references(text))
            skip(note.start, note.length);
        for (const mdfootnote::Footnote &note : mdfootnote::definitions(text))
            skip(note.start, note.length);
    }
    if (!mdadmonition::markerKeyword(text).isEmpty())
        skip(0, text.indexOf(QLatin1Char(']')) + 1);
    if (text.count(QLatin1Char(':')) > 1) {
        static const QRegularExpression shortcodeRe(
            QStringLiteral("(?<![\\w:]):[A-Za-z][A-Za-z0-9_+-]*:(?![\\w:])"));
        for (auto it = shortcodeRe.globalMatch(text); it.hasNext();) {
            const QRegularExpressionMatch m = it.next();
            skip(m.capturedStart(), m.capturedLength());
        }
    }

    const auto any = [](const QBitArray &bits, int from, int to) {
        for (int i = from; i < to; ++i)
            if (bits.testBit(i))
                return true;
        return false;
    };
    words.removeIf([&](const Word &w) {
        return any(stuck, w.start, w.start + w.length + 2)
               || any(syntax, w.start, w.start + w.length);
    });
    return words;
}

}  // namespace mdspell
