#ifndef REHIGHLIGHT_H
#define REHIGHLIGHT_H

/// \file
/// \brief Rehacer el resaltado de un documento entero sin que cueste más de lo que mide.

#include <QSyntaxHighlighter>
#include <QTextDocument>

/// \brief Lo mismo que `highlighter.rehighlight()`, que recoloca el documento cada vez que un
/// párrafo cambia de formato: con miles de ellos tardaba muchos segundos. Aquí se recoloca una
/// sola vez, al final.
inline void rehighlightAll(QSyntaxHighlighter &highlighter)
{
    QTextDocument *const doc = highlighter.document();
    if (!doc)
        return;
    const bool layout = doc->isLayoutEnabled();
    doc->setLayoutEnabled(false);
    highlighter.rehighlight();
    doc->setLayoutEnabled(layout);
    doc->markContentsDirty(0, doc->characterCount());
}

#endif // REHIGHLIGHT_H
