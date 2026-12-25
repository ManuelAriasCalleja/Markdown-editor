#ifndef SOURCEHIGHLIGHTER_H
#define SOURCEHIGHLIGHTER_H

/// \file
/// \brief Resaltador del código de los documentos literales (HTML, XML, JSON, CSS…).

#include <QSyntaxHighlighter>

#include "docformat.h"
#include "syntaxtoken.h"
#include "themespec.h"

/// \brief Colorea el editor de fuente con la paleta del tema y el analizador del formato.
/// Como LiteralHighlighter, solo se engancha mientras el documento sea de los suyos.
class SourceHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT

public:
    explicit SourceHighlighter(QObject *parent) : QSyntaxHighlighter(parent) {}

    /// \brief Colorea `document` según `syntax`; con Syntax::None, lo suelta.
    void attach(QTextDocument *document, mdformat::Syntax syntax);
    /// \brief Analiza una línea con el léxico de `syntax`; `state` es el userState() de la
    /// anterior. \return El de esta.
    static int scan(mdformat::Syntax syntax, const QString &text, int state,
                    QList<mdsyntax::Token> *tokens);
    /// \brief Fija los colores del tema y rehace el resaltado.
    void setSyntaxColors(const mdtheme::SyntaxColors &colors);

protected:
    void highlightBlock(const QString &text) override;

private:
    mdformat::Syntax m_syntax = mdformat::Syntax::None;
    mdtheme::SyntaxColors m_colors;
};

#endif // SOURCEHIGHLIGHTER_H
