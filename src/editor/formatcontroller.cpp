/// \file
/// \brief Implementación de FormatController: comandos de formato WYSIWYG y estado de sus acciones.

#include "formatcontroller.h"

#include <QAction>
#include <QCoreApplication>
#include <QFont>
#include <QHash>
#include <QInputDialog>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>

#include <algorithm>

#include "blockconstructs.h"
#include "codeblock.h"
#include "codehighlighter.h"
#include "emphasis.h"
#include "footnotes.h"
#include "headingedit.h"
#include "listprefix.h"
#include "mathblocks.h"
#include "rawhtml.h"
#include "rehighlight.h"
#include "selectiontext.h"
#include "outline.h"  // mdoutline::shiftedLevel
#include "supsub.h"        // mdsupsub::SupSubProperty
#include "tableedit.h"

// Los textos visibles de setCodeLanguage conservan el contexto de traducción
// "MainWindow" (QCoreApplication::translate) para no re-hogar las cadenas ya
// traducidas en los .ts al moverlas. Ver la nota de i18n en CLAUDE.md.

FormatController::FormatController(QTextEdit *editor, CodeBlockHighlighter *highlighter,
                                   QWidget *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_highlighter(highlighter)
    , m_parent(parent)
{
}

namespace {

// Lo que se guarda tal cual, sin formato: el código y los bloques de HTML.
bool isCode(const QTextBlock &b)
{
    return mdcodeblock::isCode(b.blockFormat()) || mdhtml::isBlock(b);
}

// Los bloques de la selección, o el del cursor.
QList<QTextBlock> blocksIn(const QTextCursor &cursor)
{
    const QTextDocument *doc = cursor.document();
    QList<QTextBlock> out;
    const QTextBlock last = doc->findBlock(cursor.selectionEnd());
    for (QTextBlock b = doc->findBlock(cursor.selectionStart());
         b.isValid() && b.blockNumber() <= last.blockNumber(); b = b.next())
        out << b;
    return out;
}

// Los que pueden ser encabezado o elemento de lista. Los párrafos vacíos que Qt deja detrás de una
// tabla, y delante si empieza el documento, no son nada suyo, salvo que el cursor esté en ellos.
QList<QTextBlock> changeableBlocksIn(const QTextCursor &cursor)
{
    QList<QTextBlock> blocks = blocksIn(cursor);
    const bool several = blocks.size() > 1;
    blocks.removeIf([several](const QTextBlock &b) {
        const bool leading = b.blockNumber() == 0 && b.text().isEmpty() && b.next().isValid()
                             && QTextCursor(b.next()).currentTable();
        return !mdblock::admitsBlocks(b) || (several && (leading || mdtable::isTableFiller(b)));
    });
    return blocks;
}

// ¿Cumple `accepts` alguno de los bloques de la selección?
template <typename Accepts>
bool anyBlock(const QTextCursor &cursor, Accepts accepts)
{
    const QTextDocument *doc = cursor.document();
    for (QTextBlock b = doc->findBlock(cursor.selectionStart());
         b.isValid() && b.position() <= cursor.selectionEnd(); b = b.next())
        if (accepts(b))
            return true;
    return false;
}

bool isTask(const QTextBlock &b)
{
    return b.blockFormat().marker() != QTextBlockFormat::MarkerType::NoMarker;
}

// Los trozos de la selección que pueden ir arriba o abajo. El código, las fórmulas, las notas, las
// imágenes y las anclas no: con las marcas a su lado, al reabrir el documento se verían como texto.
// `all` dice si lo son todos.
QList<QPair<int, int>> scriptableIn(const QTextCursor &cursor, bool *all)
{
    QList<QPair<int, int>> found;
    *all = true;
    const int end = cursor.selectionEnd();
    for (QTextBlock b = cursor.document()->findBlock(cursor.selectionStart());
         b.isValid() && b.position() <= end; b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const int from = qMax(fragment.position(), cursor.selectionStart());
            const int to = qMin(fragment.position() + fragment.length(), end);
            if (from >= to)
                continue;
            const QTextCharFormat format = fragment.charFormat();
            if (isCode(b) || format.fontFixedPitch() || format.isImageFormat()
                || format.objectType() != QTextFormat::NoObject || format.boolProperty(mdmath::IsMathProperty)
                || format.boolProperty(mdfootnote::IsFootnoteRefProperty))
                *all = false;
            else
                found << qMakePair(from, to);
        }
    }
    return found;
}

void setMarker(const QTextBlock &b, QTextBlockFormat::MarkerType marker)
{
    QTextBlockFormat format;
    format.setMarker(marker);
    QTextCursor(b).mergeBlockFormat(format);
}

// Los tramos seguidos de la selección: uno, o las celdas elegidas de una tabla.
QList<QPair<int, int>> rangesIn(const QTextCursor &cursor)
{
    const QTextTable *table = cursor.hasComplexSelection() ? cursor.currentTable() : nullptr;
    if (!table)
        return {{cursor.selectionStart(), cursor.selectionEnd()}};
    int row = 0;
    int rows = 0;
    int column = 0;
    int columns = 0;
    cursor.selectedTableCells(&row, &rows, &column, &columns);
    QList<QPair<int, int>> out;
    for (int r = row; r < row + rows; ++r) {
        for (int c = column; c < column + columns; ++c) {
            const QTextTableCell cell = table->cellAt(r, c);
            if (cell.row() == r && cell.column() == c)
                out << qMakePair(cell.firstPosition(), cell.lastPosition());
        }
    }
    return out;
}

// `cursor.mergeCharFormat(format)`. Además, si cambia el subrayado, los enlaces olvidan lo que se anotó al
// cargar de si iban en un `_…_`: lo que manda ya es la orden.
void mergeFormat(QTextCursor cursor, const QTextCharFormat &format)
{
    struct Piece {
        int start;
        int end;
        QTextCharFormat link;  // vacío si no es uno de esos enlaces
    };
    QList<Piece> pieces;
    bool any = false;
    const QList<QPair<int, int>> ranges =
        format.hasProperty(QTextFormat::TextUnderlineStyle) ? rangesIn(cursor) : QList<QPair<int, int>>();
    for (const auto &[first, last] : ranges) {
        int from = first;
        for (QTextBlock b = cursor.document()->findBlock(first); b.isValid() && b.position() < last;
             b = b.next()) {
            for (auto it = b.begin(); !it.atEnd(); ++it) {
                const QTextFragment f = it.fragment();
                const int start = qMax(f.position(), first);
                const int end = qMin(f.position() + f.length(), last);
                QTextCharFormat link = f.charFormat();
                if (start >= end || !link.isAnchor() || !link.hasProperty(mdemphasis::StyleProperty))
                    continue;
                const int style = link.intProperty(mdemphasis::StyleProperty);
                if (!format.fontUnderline())
                    link.setProperty(mdemphasis::StyleProperty, style & ~mdemphasis::Underline);
                else if (style == 0)
                    link.clearProperty(mdemphasis::StyleProperty);
                link.merge(format);
                pieces << Piece{from, start, QTextCharFormat()} << Piece{start, end, link};
                from = end;
                any = true;
            }
        }
        pieces << Piece{from, last, QTextCharFormat()};
    }
    if (!any) {
        cursor.mergeCharFormat(format);  // también si son celdas sueltas de una tabla
        return;
    }
    // Cada trozo, una sola vez: con dos cambios en el mismo sitio, al rehacer Qt pierde el cursor.
    cursor.beginEditBlock();
    for (const Piece &piece : std::as_const(pieces)) {
        if (piece.start >= piece.end)
            continue;
        cursor.setPosition(piece.start);
        cursor.setPosition(piece.end, QTextCursor::KeepAnchor);
        if (piece.link.isEmpty())
            cursor.mergeCharFormat(format);
        else
            cursor.setCharFormat(piece.link);
    }
    cursor.endEditBlock();
}

}  // namespace

void FormatController::mergeCharFormatOnSelection(const QTextCharFormat &format)
{
    QTextCursor cursor = m_editor->textCursor();
    if (!anyBlock(cursor, [](const QTextBlock &b) { return !isCode(b); }))
        return;  // en el código, las marcas serían texto
    if (!cursor.hasSelection()) {
        // La palabra en la que está el cursor, pero no si está en un borde: al apagar la negrita
        // detrás de la palabra recién escrita, se le quitaría. Ahí solo cambia lo que se escriba.
        cursor.select(QTextCursor::WordUnderCursor);
        const int at = m_editor->textCursor().position();
        if (cursor.selectionStart() < at && at < cursor.selectionEnd())
            mergeFormat(cursor, format);
        m_editor->mergeCurrentCharFormat(format);
    } else if (!anyBlock(cursor, isCode)) {
        mergeFormat(cursor, format);
    } else {
        cursor.beginEditBlock();
        const QList<QTextBlock> blocks = blocksIn(cursor);
        for (const QTextBlock &b : blocks) {
            if (isCode(b))
                continue;
            QTextCursor part(b);
            part.setPosition(qMax(b.position(), cursor.selectionStart()));
            part.setPosition(qMin(b.position() + b.length() - 1, cursor.selectionEnd()),
                             QTextCursor::KeepAnchor);
            mergeFormat(part, format);
        }
        cursor.endEditBlock();
    }
    m_editor->setFocus();
    updateActions();
}

void FormatController::toggleCharFormat(
    const std::function<void(QTextCharFormat &, const QTextCharFormat &)> &mutate)
{
    QTextCharFormat fmt;
    mutate(fmt, m_editor->currentCharFormat());
    mergeCharFormatOnSelection(fmt);
}

void FormatController::setHeadings(const std::function<int(int)> &newLevel)
{
    QTextCursor cursor = m_editor->textCursor();
    cursor.beginEditBlock();
    const QList<QTextBlock> blocks = changeableBlocksIn(cursor);
    bool changed = false;
    for (const QTextBlock &b : blocks) {
        const int level = b.blockFormat().headingLevel();
        const int target = newLevel(level);
        if (target == level)
            continue;
        mdheading::setLevel(b, target);
        changed = true;
    }
    cursor.endEditBlock();

    if (changed)
        matchTypedFormat();
    m_editor->setFocus();
    updateActions();
}

void FormatController::matchTypedFormat()
{
    const QTextCursor cursor = m_editor->textCursor();
    if (cursor.hasSelection())
        return;
    // El peso, el de lo que hay junto al cursor. Se pregunta con otro cursor: el del editor, y sus
    // copias, responden con el formato de lo que se vaya a escribir.
    const int level = cursor.blockFormat().headingLevel();
    QTextCursor written(m_editor->document());
    written.setPosition(cursor.position());
    const bool bold = level > 0
                      || (cursor.block().length() > 1
                          && written.charFormat().fontWeight() >= QFont::DemiBold);
    QTextCharFormat typed;
    typed.setProperty(QTextFormat::FontSizeAdjustment, level > 0 ? 4 - level : 0);
    typed.setFontWeight(bold ? QFont::Bold : QFont::Normal);
    m_editor->mergeCurrentCharFormat(typed);
}

void FormatController::applyHeading(int level)
{
    const int current = m_editor->textCursor().blockFormat().headingLevel();
    const int target = current == level ? 0 : level;  // volver a pulsar = quitar
    setHeadings([target](int) { return target; });
}

void FormatController::shiftHeading(int delta)
{
    // Cada encabezado desde su nivel, y los párrafos se quedan como están.
    setHeadings([delta](int level) { return mdoutline::shiftedLevel(level, delta); });
}

void FormatController::promoteHeading()
{
    shiftHeading(-1);  // hacia H1 (menos '#')
}

void FormatController::demoteHeading()
{
    shiftHeading(1);  // hacia H6 (más '#')
}

void FormatController::toggleVerticalAlign(QTextCharFormat::VerticalAlignment va)
{
    const auto isOn = [va](const QTextCharFormat &format) {
        return format.verticalAlignment() == va && format.boolProperty(mdsupsub::SupSubProperty);
    };
    QTextCursor cursor = m_editor->textCursor();
    bool whole = true;
    QList<QPair<int, int>> parts;
    if (cursor.hasSelection() && !cursor.hasComplexSelection())
        parts = scriptableIn(cursor, &whole);
    bool already = isOn(m_editor->currentCharFormat());
    if (!whole)
        already = std::all_of(parts.cbegin(), parts.cend(), [&](const QPair<int, int> &part) {
            QTextCursor written(m_editor->document());
            written.setPosition(part.first + 1);  // el formato es el del carácter de antes
            return isOn(written.charFormat());
        });
    QTextCharFormat fmt;
    if (already) {
        // Quitar: vuelve a la línea base y desmarca (false, no borra la propiedad:
        // mergeCharFormat no puede borrarla, y la serialización mira su valor bool).
        fmt.setVerticalAlignment(QTextCharFormat::AlignNormal);
        fmt.setProperty(mdsupsub::SupSubProperty, false);
    } else {
        fmt.setVerticalAlignment(va);
        fmt.setProperty(mdsupsub::SupSubProperty, true);
    }
    if (whole) {
        mergeCharFormatOnSelection(fmt);
        return;
    }
    cursor.beginEditBlock();
    for (const QPair<int, int> &part : std::as_const(parts)) {
        QTextCursor c(m_editor->document());
        c.setPosition(part.first);
        c.setPosition(part.second, QTextCursor::KeepAnchor);
        c.mergeCharFormat(fmt);
    }
    cursor.endEditBlock();
    m_editor->setFocus();
    updateActions();
}

void FormatController::toggleSuperscript()
{
    toggleVerticalAlign(QTextCharFormat::AlignSuperScript);
}

void FormatController::toggleSubscript()
{
    toggleVerticalAlign(QTextCharFormat::AlignSubScript);
}

void FormatController::insertHighlight()
{
    if (anyBlock(m_editor->textCursor(), isCode))
        return;
    // Unos `==` dentro de una fórmula, o con su formato, serían parte de ella.
    QTextCursor cursor = mdmath::wholeFormulas(m_editor->textCursor());
    if (cursor.hasSelection()) {
        // Inserta `==` alrededor de la selección SIN reemplazarla (así conserva su
        // formato). De atrás hacia delante para no invalidar la posición inicial.
        const int start = cursor.selectionStart();
        const int end = cursor.selectionEnd();
        QTextCursor c(m_editor->document());
        c.beginEditBlock();
        c.setPosition(end);
        c.insertText(QStringLiteral("=="), mdmath::plainFormat(c.charFormat()));
        c.setPosition(start);
        c.insertText(QStringLiteral("=="), mdmath::plainFormat(c.charFormat()));
        c.endEditBlock();
    } else {
        // Sin selección: inserta `====` y deja el cursor en el centro para escribir.
        cursor.insertText(QStringLiteral("===="), mdmath::plainFormat(cursor.charFormat()));
        cursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::MoveAnchor, 2);
        m_editor->setTextCursor(cursor);
    }
    m_editor->setFocus();
}

namespace {

// Pone en listas de `style` los bloques de la selección, cada uno en su nivel. Con una sola lista
// para todos, los anidados pasaban al nivel del primero. Con `keep`, lo que ya es lista sigue en la
// suya.
void makeLists(const QList<QTextBlock> &blocks, QTextListFormat::Style style, bool keep)
{
    QHash<int, QTextList *> open;  // por nivel
    int quotes = -1;
    int level = 0;  // del último elemento
    for (const QTextBlock &b : blocks) {
        QTextList *own = b.textList();
        const QTextBlockFormat format = b.blockFormat();
        if (format.intProperty(QTextFormat::BlockQuoteLevel) != quotes) {
            open.clear();
            level = 0;
            quotes = format.intProperty(QTextFormat::BlockQuoteLevel);
        }
        if (!own && level > 0 && format.indent() >= level)
            continue;  // otro párrafo del elemento de encima
        if (!own && isTask(b))  // de una lista en la que ya no está
            setMarker(b, QTextBlockFormat::MarkerType::NoMarker);
        level = own ? own->format().indent() : 1;
        open.removeIf([level](QHash<int, QTextList *>::iterator it) { return it.key() > level; });
        QTextList *list = open.value(level);
        if (list && (!keep || !own || own->format().style() == list->format().style())) {
            if (own != list)
                list->add(b);
            continue;
        }
        if (own && (keep || own->format().style() == style)) {
            open.insert(level, own);
            continue;
        }
        QTextListFormat made = own ? own->format() : QTextListFormat();
        made.setStyle(style);
        open.insert(level, QTextCursor(b).createList(made));
    }
}

}  // namespace

void FormatController::applyList(QTextListFormat::Style style)
{
    QTextCursor cursor = m_editor->textCursor();
    const QList<QTextBlock> blocks = changeableBlocksIn(cursor);
    if (blocks.isEmpty())
        return;
    const QTextList *currentList = cursor.currentList();

    cursor.beginEditBlock();
    const bool bullets = style == QTextListFormat::ListDisc;
    // Unas tareas no son viñetas, aunque por dentro sean la misma lista: pasan a serlo.
    if (currentList && currentList->format().style() == style
        && !(bullets && isTask(cursor.block()))) {
        // Ya es ese tipo de lista: se quita, con las casillas. Cada bloque conserva lo demás.
        const QList<QTextBlock> all = blocksIn(cursor);
        for (const QTextBlock &b : all) {
            QTextBlockFormat format = b.blockFormat();
            if (QTextCursor(b).currentTable() || (!b.textList() && format.indent() == 0))
                continue;
            format.setObjectIndex(-1);
            format.setIndent(0);
            format.setMarker(QTextBlockFormat::MarkerType::NoMarker);
            QTextCursor(b).setBlockFormat(format);
        }
    } else {
        makeLists(blocks, style, false);
        for (const QTextBlock &b : blocks)
            if (bullets && isTask(b))
                setMarker(b, QTextBlockFormat::MarkerType::NoMarker);
        mdlistprefix::joinLists(m_editor->document(), blocks.first().position(), blocks.last().position());
    }
    cursor.endEditBlock();

    m_editor->setFocus();
    updateActions();
}

void FormatController::startNumberedList(int number, const QString &suffix)
{
    QTextCursor cursor = m_editor->textCursor();
    if (!mdblock::admitsBlocks(cursor.block()))
        return;
    QTextListFormat format;
    format.setStyle(QTextListFormat::ListDecimal);
    format.setStart(number);
    format.setNumberSuffix(suffix);
    cursor.beginEditBlock();
    if (isTask(cursor.block()))  // de una lista en la que ya no está
        setMarker(cursor.block(), QTextBlockFormat::MarkerType::NoMarker);
    cursor.createList(format);
    mdlistprefix::joinLists(m_editor->document(), cursor.position(), cursor.position(), true);
    cursor.endEditBlock();
    updateActions();
}

void FormatController::startTask(bool done)
{
    const QTextBlock b = m_editor->textCursor().block();
    if (!b.textList())
        return;
    setMarker(b, done ? QTextBlockFormat::MarkerType::Checked : QTextBlockFormat::MarkerType::Unchecked);
    updateActions();
}

void FormatController::toggleBlockquote()
{
    Blockquote().toggle(m_editor);
    updateActions();
}

void FormatController::toggleCodeBlock()
{
    CodeBlock().toggle(m_editor);
    updateActions();
}

void FormatController::toggleTaskItem()
{
    QTextCursor cursor = m_editor->textCursor();
    QList<QTextBlock> blocks = changeableBlocksIn(cursor);
    // Una raya no puede ser una tarea: detrás de la casilla sería texto.
    blocks.removeIf([](const QTextBlock &b) {
        return b.text().isEmpty()
               && b.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
    });
    if (blocks.isEmpty()) {
        m_editor->setFocus();
        updateActions();
        return;
    }
    const bool remove = cursor.currentList() && isTask(cursor.block());
    bool wasHeading = false;
    cursor.beginEditBlock();
    if (!remove)
        makeLists(blocks, QTextListFormat::ListDisc, true);
    for (const QTextBlock &b : std::as_const(blocks)) {
        if (!b.textList())
            continue;
        if (!remove && b.blockFormat().headingLevel() > 0) {
            mdheading::setLevel(b, 0);  // detrás de la casilla, las almohadillas serían texto
            wasHeading = true;
        }
        if (remove || !isTask(b))
            setMarker(b, remove ? QTextBlockFormat::MarkerType::NoMarker
                                : QTextBlockFormat::MarkerType::Unchecked);
    }
    cursor.endEditBlock();
    if (wasHeading)
        matchTypedFormat();
    m_editor->setFocus();
    updateActions();
}

void FormatController::indentList()
{
    changeListIndent(+1);
}

void FormatController::outdentList()
{
    changeListIndent(-1);
}

namespace {

using mdselection::belongsTo;

// ¿Es de una celda, o el párrafo vacío que Qt deja detrás de una tabla?
bool isOfTable(const QTextBlock &b)
{
    return mdtable::isTableFiller(b) || QTextCursor(b).currentTable();
}

// ¿Hay delante un elemento del que `item` pueda colgar? Un nivel sin otro encima no se puede guardar.
bool canIndent(const QTextBlock &item)
{
    const int level = item.textList()->format().indent();
    const int quotes = item.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
    QTextBlock previous = item.previous();
    while (previous.isValid()
           && (isOfTable(previous) ? belongsTo(previous, 1, quotes)
                                   : !previous.textList() && previous.blockFormat().indent() > 0))
        previous = previous.previous();
    return previous.isValid() && previous.textList()
           && previous.textList()->format().indent() >= level
           && previous.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) == quotes;
}

// La lista de nivel `level` que tiene delante `b` y a la que puede unirse.
QTextList *listAbove(const QTextBlock &b, int level)
{
    const int quotes = b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
    for (QTextBlock p = b.previous(); belongsTo(p, level - 1, quotes); p = p.previous()) {
        if (isOfTable(p))
            continue;
        QTextList *list = p.textList();
        if (list && list->format().indent() == level)
            return p.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) == quotes ? list : nullptr;
        if (!list && p.blockFormat().indent() < level)
            break;
    }
    return nullptr;
}

}  // namespace

void FormatController::changeListIndent(int delta)
{
    QTextCursor cursor = m_editor->textCursor();
    if (!cursor.currentList())
        return;  // la sangría de lista solo aplica dentro de una lista

    // Cada elemento, con todo lo que cuelga de él: si no, pasaría a ser del de encima.
    struct Part {
        QTextBlock block;
        QTextList *list = nullptr;  // la que tenía
        int level = 0;
        bool chosen = false;  // está en la selección
    };
    QList<Part> parts;
    const QTextDocument *doc = m_editor->document();
    const QTextBlock last = doc->findBlock(cursor.selectionEnd());
    int level = 0;  // el del elemento del que cuelga lo que se está mirando
    int quotes = 0;
    // Un elemento que no se puede mover. Lo que va detrás en su lista se queda también: si no,
    // cambiaría de padre.
    bool stuck = false;
    for (QTextBlock b = doc->findBlock(cursor.selectionStart()); b.isValid(); b = b.next()) {
        const bool below = level > 0 && belongsTo(b, level, quotes);
        const bool chosen = b.blockNumber() <= last.blockNumber() && b.textList() && !isOfTable(b);
        if (!below && !chosen) {
            if (b.blockNumber() >= last.blockNumber())
                break;
            level = 0;
            stuck = stuck && (b.textList() || b.blockFormat().indent() > 0);
            continue;
        }
        if (!below) {
            level = b.textList()->format().indent();
            quotes = b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
            stuck = stuck || level + delta < 1 || (delta > 0 && !canIndent(b));
        }
        if (stuck || mdtable::isTableFiller(b))
            continue;
        if (const QTextTable *table = QTextCursor(b).currentTable()) {
            if (b.position() == table->firstPosition())
                parts << Part{b, nullptr, mdtable::listLevel(table), false};
            continue;
        }
        QTextList *list = b.textList();
        parts << Part{b, list, list ? list->format().indent() : b.blockFormat().indent(), !below};
    }

    if (parts.isEmpty())
        return;

    QTextCursor edit(m_editor->document());
    edit.beginEditBlock();
    QHash<QPair<QTextList *, int>, QTextList *> moved;  // a qué lista ha ido cada una
    for (const Part &part : std::as_const(parts)) {
        edit.setPosition(part.block.position());
        const int to = part.level + delta;
        if (QTextTable *table = edit.currentTable()) {
            mdtable::setListLevel(table, to);
            continue;
        }
        if (!part.list) {
            QTextBlockFormat format;
            format.setIndent(to);
            edit.mergeBlockFormat(format);
            continue;
        }
        QTextList *target = part.chosen ? listAbove(part.block, to) : nullptr;
        const auto key = qMakePair(part.list, to);
        if (!target && moved.contains(key))
            target = moved.value(key);
        if (target) {
            target->add(part.block);
        } else {
            QTextListFormat format = part.list->format();
            format.setIndent(to);
            if (part.chosen)
                format.setStart(1);  // la suya empieza por el principio
            target = edit.createList(format);
        }
        moved.insert(key, target);
    }
    edit.endEditBlock();
    m_editor->setFocus();
    updateActions();
}

void FormatController::setCodeLanguage()
{
    QTextCursor cursor = m_editor->textCursor();
    if (!cursor.blockFormat().hasProperty(QTextFormat::BlockCodeFence)) {
        emit statusMessage(QCoreApplication::translate(
            "MainWindow", "Coloca el cursor dentro de un bloque de código"), 3000);
        return;
    }

    const QString current =
        cursor.blockFormat().stringProperty(QTextFormat::BlockCodeLanguage);

    const QStringList langs = {QString(), QStringLiteral("cpp"),
        QStringLiteral("c"), QStringLiteral("python"),
        QStringLiteral("javascript"), QStringLiteral("typescript"),
        QStringLiteral("java"), QStringLiteral("go"), QStringLiteral("rust"),
        QStringLiteral("bash"), QStringLiteral("json"), QStringLiteral("sql"),
        QStringLiteral("html"), QStringLiteral("css")};
    const int currentIndex = qMax(0, langs.indexOf(current));

    bool ok = false;
    QString lang = QInputDialog::getItem(
        m_parent, QCoreApplication::translate("MainWindow", "Lenguaje del bloque"),
        QCoreApplication::translate("MainWindow", "Lenguaje (vacío = ninguno):"),
        langs, currentIndex, /*editable=*/true, &ok);
    if (!ok)
        return;
    // Un acento grave en la línea de la valla la rompe: se escribe con ellos.
    lang = lang.remove(QLatin1Char('`')).simplified();

    // Aplica el lenguaje a todas las líneas del bloque de código. El número nuevo evita que se
    // funda con el bloque de al lado si ahora coinciden en el lenguaje.
    QTextDocument *doc = m_editor->document();
    const mdcodeblock::Group group =
        mdcodeblock::groupAt(doc, cursor.block().blockNumber());

    QTextCursor edit(doc);
    edit.beginEditBlock();
    const int fence = mdcodeblock::nextFenceId();
    for (int i = group.firstBlock; i <= group.lastBlock; ++i) {
        QTextCursor bc(doc->findBlockByNumber(i));
        QTextBlockFormat add;
        add.setProperty(QTextFormat::BlockCodeLanguage, lang);
        add.setProperty(mdcodeblock::FenceIdProperty, fence);
        bc.mergeBlockFormat(add);
    }
    edit.endEditBlock();

    rehighlightAll(*m_highlighter);
    m_editor->setFocus();
}

void FormatController::updateActions()
{
    const QTextCharFormat cf = m_editor->currentCharFormat();
    m_actions.bold->setChecked(cf.fontWeight() >= QFont::Bold);
    m_actions.italic->setChecked(cf.fontItalic());
    m_actions.underline->setChecked(cf.fontUnderline());
    m_actions.strike->setChecked(cf.fontStrikeOut());
    m_actions.code->setChecked(cf.fontFixedPitch());
    m_actions.link->setChecked(cf.isAnchor());

    const QTextCursor cursor = m_editor->textCursor();
    const int level = cursor.blockFormat().headingLevel();
    m_actions.h1->setChecked(level == 1);
    m_actions.h2->setChecked(level == 2);
    m_actions.h3->setChecked(level == 3);
    m_actions.h4->setChecked(level == 4);
    m_actions.h5->setChecked(level == 5);
    m_actions.h6->setChecked(level == 6);

    // En un encabezado, el formato de carácter (negrita, cursiva, etc.) no
    // round-trip-ea a Markdown: el `#` ya implica el peso del título y Qt no
    // serializa cursiva/subrayado dentro de un heading. Para no engañar al
    // usuario (ni dejarle «quitar» la negrita del título), se deshabilitan.
    const bool heading = level > 0;
    // En el código, las marcas serían texto.
    const bool inlines = anyBlock(cursor, [](const QTextBlock &b) { return !isCode(b); });
    for (QAction *a : {m_actions.bold, m_actions.italic, m_actions.underline,
                       m_actions.strike, m_actions.code})
        a->setEnabled(inlines && !heading);
    m_actions.link->setEnabled(inlines);
    for (QAction *a : m_actions.inlineOnly)
        a->setEnabled(inlines);
    // Ni el código ni una celda pueden llevar dentro un encabezado o una lista.
    const bool blocks = anyBlock(cursor, mdblock::admitsBlocks);
    for (QAction *a : {m_actions.h1, m_actions.h2, m_actions.h3, m_actions.h4, m_actions.h5,
                       m_actions.h6, m_actions.bullet, m_actions.numbered, m_actions.task})
        a->setEnabled(blocks);

    const QTextList *list = cursor.currentList();
    const QTextListFormat::Style style =
        list ? list->format().style() : QTextListFormat::ListStyleUndefined;
    const QTextBlockFormat bf = cursor.blockFormat();
    const bool task = list && isTask(cursor.block());
    // Una lista de tareas es internamente una ListDisc con marcador: marca solo
    // «tareas», no «viñetas». Una viñeta normal (sin marcador) marca solo «viñetas».
    m_actions.bullet->setChecked(style == QTextListFormat::ListDisc && !task);
    m_actions.numbered->setChecked(style == QTextListFormat::ListDecimal);
    m_actions.task->setChecked(task);

    // La sangría de lista solo tiene efecto dentro de una lista.
    m_actions.indent->setEnabled(list != nullptr);
    m_actions.outdent->setEnabled(list != nullptr);

    m_actions.quote->setChecked(bf.intProperty(QTextFormat::BlockQuoteLevel) > 0);
    m_actions.codeBlock->setChecked(bf.hasProperty(QTextFormat::BlockCodeFence));
    m_actions.codeBlock->setEnabled(!cursor.currentTable());
    // El lenguaje solo se puede fijar con el cursor dentro de un bloque de código.
    m_actions.lang->setEnabled(bf.hasProperty(QTextFormat::BlockCodeFence));

    emit actionsUpdated();  // p. ej. para refrescar las acciones de tabla
}
