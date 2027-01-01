/// \file
/// \brief Implementación del resaltador de documentos literales.

#include "sourcehighlighter.h"

#include "datasyntax.h"
#include "htmlsyntax.h"
#include "rehighlight.h"

#include <QFont>
#include <QTextCharFormat>

namespace {

bool isMarkup(mdformat::Syntax syntax)
{
    return syntax == mdformat::Syntax::Html || syntax == mdformat::Syntax::Xhtml
           || syntax == mdformat::Syntax::Xml || syntax == mdformat::Syntax::Dtd;
}

}  // namespace

int SourceHighlighter::scan(mdformat::Syntax syntax, const QString &text, int state,
                            QList<mdsyntax::Token> *tokens)
{
    using mdformat::Syntax;
    using mdhtmlsyntax::Dialect;
    switch (syntax) {
    case Syntax::Html: return mdhtmlsyntax::scanLine(text, state, tokens, Dialect::Html);
    case Syntax::Xhtml:  // es XML: `<script src="x"/>` no abre nada
    case Syntax::Xml: return mdhtmlsyntax::scanLine(text, state, tokens, Dialect::Xml);
    case Syntax::Dtd: return mdhtmlsyntax::scanLine(text, state, tokens, Dialect::Dtd);
    case Syntax::Json: return mddatasyntax::scanJson(text, state, tokens);
    case Syntax::Css: return mddatasyntax::scanCss(text, state, tokens);
    case Syntax::Yaml: return mddatasyntax::scanYaml(text, state, tokens);
    case Syntax::Ini: return mddatasyntax::scanIni(text, state, tokens);
    case Syntax::None: break;
    }
    return 0;
}

void SourceHighlighter::attach(QTextDocument *document, mdformat::Syntax syntax)
{
    const bool rescan = syntax != m_syntax;
    m_syntax = syntax;
    QTextDocument *const target = syntax == mdformat::Syntax::None ? nullptr : document;
    if (target != this->document())
        setDocument(target);
    else if (rescan && target)
        rehighlightAll(*this);
}

void SourceHighlighter::setSyntaxColors(const mdtheme::SyntaxColors &colors)
{
    m_colors = colors;
    rehighlightAll(*this);
}

void SourceHighlighter::highlightBlock(const QString &text)
{
    QList<mdsyntax::Token> tokens;
    setCurrentBlockState(scan(m_syntax, text, previousBlockState(), &tokens));
    for (const mdsyntax::Token &t : std::as_const(tokens)) {
        QTextCharFormat format;
        switch (t.kind) {
        case mdsyntax::Kind::Tag:
            format.setForeground(m_colors.keyword);
            format.setFontWeight(QFont::Bold);
            break;
        case mdsyntax::Kind::Attribute:
            // En los datos la clave es lo que se busca con la vista, y el color de los
            // atributos sería el mismo que el de los números.
            format.setForeground(isMarkup(m_syntax) ? m_colors.number : m_colors.keyword);
            break;
        case mdsyntax::Kind::String:
            format.setForeground(m_colors.string);
            break;
        case mdsyntax::Kind::Comment:
            format.setForeground(m_colors.comment);
            format.setFontItalic(true);
            break;
        case mdsyntax::Kind::Entity:
            format.setForeground(m_colors.math);
            break;
        case mdsyntax::Kind::Number:
            format.setForeground(m_colors.number);
            break;
        case mdsyntax::Kind::Keyword:
            format.setForeground(isMarkup(m_syntax) ? m_colors.keyword : m_colors.math);
            break;
        }
        setFormat(t.start, t.length, format);
    }
}
