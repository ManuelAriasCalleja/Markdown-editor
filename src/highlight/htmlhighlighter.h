#ifndef HTMLHIGHLIGHTER_H
#define HTMLHIGHLIGHTER_H

/// \file
/// \brief Resaltador de los documentos HTML en el editor de fuente.

#include <QSyntaxHighlighter>

#include "themespec.h"

/// \brief Colorea el código HTML con la paleta del tema. Como LiteralHighlighter, solo se
/// engancha al editor de fuente mientras el documento sea de los suyos.
class HtmlHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT

public:
    explicit HtmlHighlighter(QObject *parent) : QSyntaxHighlighter(parent) {}
    /// \brief Fija los colores del tema y rehace el resaltado.
    void setSyntaxColors(const mdtheme::SyntaxColors &colors);

protected:
    void highlightBlock(const QString &text) override;

private:
    mdtheme::SyntaxColors m_colors;
};

#endif // HTMLHIGHLIGHTER_H
