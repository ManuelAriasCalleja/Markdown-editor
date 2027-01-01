/// \file
/// \brief Implementación de `mdheading`.

#include "headingedit.h"

#include <QFont>
#include <QList>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include "blockconstructs.h"
#include "emphasis.h"
#include "mathblocks.h"
#include "rawhtml.h"

namespace mdheading {

void setLevel(const QTextBlock &b, int level)
{
    const bool wasHeading = b.blockFormat().headingLevel() > 0;
    QTextBlockFormat format;
    format.setHeadingLevel(level);
    // Detrás de una casilla, las almohadillas serían texto.
    if (level > 0 && b.blockFormat().marker() != QTextBlockFormat::MarkerType::NoMarker)
        format.setMarker(QTextBlockFormat::MarkerType::NoMarker);
    QTextCursor edit(b);
    edit.mergeBlockFormat(format);

    // La negrita que ya tenía el texto se anota al poner el encabezado, en el que todo está en
    // negrita, y es la que queda al quitarlo.
    // Cada trozo se cambia una sola vez: con dos cambios en el mismo sitio, al rehacer Qt suma lo que
    // miden y manda el cursor más allá del texto.
    struct Run {
        int start;
        int end;
        bool bold;
    };
    QList<Run> runs;
    for (auto it = b.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        runs << Run{f.position(), f.position() + f.length(),
                    bool(mdemphasis::styleOf(f.charFormat(), wasHeading) & mdemphasis::Bold)};
    }
    for (const Run &run : std::as_const(runs)) {
        QTextCharFormat change;
        change.setProperty(QTextFormat::FontSizeAdjustment, level > 0 ? 4 - level : 0);
        change.setFontWeight(level > 0 || run.bold ? QFont::Bold : QFont::Normal);
        if (wasHeading || run.bold)
            change.setProperty(mdemphasis::ExplicitBoldProperty, run.bold && level > 0);
        edit.setPosition(run.start);
        edit.setPosition(run.end, QTextCursor::KeepAnchor);
        edit.mergeCharFormat(change);
    }
}

bool joinsLevels(const QTextCursor &cursor)
{
    if (!cursor.hasSelection() || cursor.hasComplexSelection())
        return false;
    const QTextBlock first = cursor.document()->findBlock(cursor.selectionStart());
    const QTextBlock last = cursor.document()->findBlock(cursor.selectionEnd());
    // Si del primero no queda nada, Qt se queda con el formato del segundo.
    if (first == last || cursor.selectionStart() == first.position()
        || first.blockFormat().headingLevel() == last.blockFormat().headingLevel())
        return false;
    return mdblock::admitsBlocks(first) && mdblock::admitsBlocks(last)
           && !last.blockFormat().boolProperty(mdhtml::BlockProperty);
}

void removeSelection(QTextCursor &cursor)
{
    cursor.beginEditBlock();
    if (joinsLevels(cursor))
        setLevel(cursor.document()->findBlock(cursor.selectionEnd()),
                 cursor.document()->findBlock(cursor.selectionStart()).blockFormat().headingLevel());
    cursor.removeSelectedText();
    cursor.endEditBlock();
}

bool splitBlock(QTextCursor &cursor)
{
    const QTextBlock start = cursor.document()->findBlock(cursor.selectionStart());
    const auto isDone = [](const QTextBlockFormat &format) {
        return format.marker() == QTextBlockFormat::MarkerType::Checked;
    };
    // Con una selección de varios bloques, Qt mira el del cursor, y no el que queda al quitarla: le ponía a
    // uno el formato de otro. Y si ese no tiene texto, cree que se está saliendo de una lista o de una
    // cita, y no la quita.
    const QTextBlock last = cursor.document()->findBlock(cursor.selectionEnd());
    const bool several = !cursor.hasComplexSelection() && start != last;
    const int position = cursor.selectionStart() - start.position();
    const bool inHeading = start.blockFormat().headingLevel() > 0
                           && position < start.length() - 1;
    if (!several && !inHeading
        && !(isDone(start.blockFormat()) && position == 0 && start.length() > 1))
        return false;

    cursor.beginEditBlock();
    if (!several)
        cursor.removeSelectedText();
    const int from = cursor.selectionStart();
    const int to = cursor.selectionEnd();
    // Lo de detrás de la selección se separa antes de quitarla, y sigue siendo lo que era.
    cursor.setPosition(to);
    const QTextBlockFormat format = cursor.blockFormat();
    const bool rule = format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
    const bool opensAbove = from == start.position() && !cursor.atBlockEnd();
    // Si la selección empieza dentro de otro bloque y no coge nada de este, no se ha partido nada.
    const bool untouched = several && from > start.position() && to == last.position()
                           && (rule || !cursor.atBlockEnd());
    const int level = format.headingLevel();
    // El formato de una imagen o una fórmula es solo suyo.
    cursor.insertBlock(format, mdmath::plainFormat(cursor.charFormat()));
    QTextCursor upper(cursor.document());
    upper.setPosition(from);
    upper.setPosition(to, QTextCursor::KeepAnchor);
    upper.removeSelectedText();
    QTextCursor fresh(opensAbove ? cursor.block().previous() : cursor.block());
    if (level > 0 && !untouched) {
        setLevel(fresh.block(), 0);
        if (fresh.block().length() == 1)
            fresh.setBlockCharFormat(QTextCharFormat());
    }
    if (isDone(format) && !untouched) {
        QTextBlockFormat pending;
        pending.setMarker(QTextBlockFormat::MarkerType::Unchecked);
        fresh.mergeBlockFormat(pending);
    }
    // En una raya no se escribe: queda debajo de la línea nueva.
    if (rule && untouched) {
        cursor.insertBlock(format, QTextCharFormat());
        fresh = QTextCursor(cursor.block().previous());
        cursor = fresh;
    }
    if (rule) {
        QTextBlockFormat plain = fresh.blockFormat();
        plain.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        fresh.setBlockFormat(plain);
    }
    cursor.endEditBlock();
    return true;
}

}  // namespace mdheading
