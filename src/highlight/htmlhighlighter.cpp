/// \file
/// \brief Implementación del resaltador de HTML.

#include "htmlhighlighter.h"

#include "htmlsyntax.h"

#include <QFont>
#include <QTextCharFormat>

void HtmlHighlighter::setSyntaxColors(const mdtheme::SyntaxColors &colors)
{
    m_colors = colors;
    rehighlight();
}

void HtmlHighlighter::highlightBlock(const QString &text)
{
    QList<mdhtmlsyntax::Token> tokens;
    setCurrentBlockState(mdhtmlsyntax::scanLine(text, previousBlockState(), &tokens));
    for (const mdhtmlsyntax::Token &t : std::as_const(tokens)) {
        QTextCharFormat format;
        switch (t.kind) {
        case mdhtmlsyntax::Kind::Tag:
            format.setForeground(m_colors.keyword);
            format.setFontWeight(QFont::Bold);
            break;
        case mdhtmlsyntax::Kind::Attribute:
            format.setForeground(m_colors.number);
            break;
        case mdhtmlsyntax::Kind::String:
            format.setForeground(m_colors.string);
            break;
        case mdhtmlsyntax::Kind::Comment:
            format.setForeground(m_colors.comment);
            format.setFontItalic(true);
            break;
        case mdhtmlsyntax::Kind::Entity:
            format.setForeground(m_colors.math);
            break;
        }
        setFormat(t.start, t.length, format);
    }
}
