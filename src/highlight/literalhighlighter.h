#ifndef LITERALHIGHLIGHTER_H
#define LITERALHIGHLIGHTER_H

/// \file
/// \brief Resaltador de los documentos literales (texto plano).

#include <QSyntaxHighlighter>
#include <QTextCharFormat>

class SpellChecker;

/// \brief Formato con el que se subraya una errata, común a todos los editores.
QTextCharFormat misspelledFormat();

/// \brief Subraya las erratas de un documento literal de prosa. Vive en el editor de
/// fuente y solo se engancha a su documento (setDocument) mientras este sea un texto
/// en prosa: ni el código ni la vista de fuente de un Markdown se corrigen.
class LiteralHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT

public:
    explicit LiteralHighlighter(QObject *parent) : QSyntaxHighlighter(parent) {}
    /// \brief Motor de corrección (propiedad del llamador). Tras cambiarlo, rehighlight().
    void setSpellChecker(SpellChecker *checker) { m_spell = checker; }

protected:
    void highlightBlock(const QString &text) override;

private:
    SpellChecker *m_spell = nullptr;
};

#endif // LITERALHIGHLIGHTER_H
