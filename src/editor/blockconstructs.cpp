/// \file
/// \brief Implementación de los constructos de bloque (cita, bloque de código) y sus transformaciones de texto.

#include "blockconstructs.h"

#include <QChar>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextFragment>
#include <QTextTable>

#include <memory>

#include "admonitions.h"
#include "codeblock.h"
#include "htmlanchors.h"
#include "listprefix.h"
#include "markdownrender.h"
#include "mathblocks.h"
#include "quotes.h"
#include "tableedit.h"
#include "typography.h"

// ---------------------------------------------------------------------------
// Transformaciones de texto puras
// ---------------------------------------------------------------------------

QString mdblock::addBlockquoteMarkers(const QString &markdown)
{
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList result;
    result.reserve(lines.size());
    for (const QString &line : lines)
        result << QLatin1String("> ") + line;
    return result.join(QLatin1Char('\n'));
}

QString mdblock::removeBlockquoteMarkers(const QString &markdown)
{
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList result;
    result.reserve(lines.size());
    for (QString line : lines) {
        if (line.startsWith(QLatin1String("> ")))
            line = line.mid(2);
        else if (line.startsWith(QLatin1Char('>')))
            line = line.mid(1);
        result << line;
    }
    return result.join(QLatin1Char('\n'));
}

bool mdblock::admitsBlocks(const QTextBlock &block)
{
    return !mdcodeblock::isCode(block.blockFormat()) && !QTextCursor(block).currentTable();
}

// ---------------------------------------------------------------------------
// Plumbing del editor (común a todos los constructos)
// ---------------------------------------------------------------------------

namespace {

// ¿Son dos líneas seguidas del mismo bloque de código? El sangrado no tiene valla.
bool sameCode(const QTextBlock &a, const QTextBlock &b)
{
    const QTextBlockFormat before = a.blockFormat();
    const QTextBlockFormat after = b.blockFormat();
    const int fences = int(before.hasProperty(QTextFormat::BlockCodeFence))
                       + int(after.hasProperty(QTextFormat::BlockCodeFence));
    if (fences > 0)
        return mdcodeblock::sameFence(before, after);
    return mdcodeblock::isCode(before) && mdcodeblock::isCode(after)
           && before.intProperty(QTextFormat::BlockQuoteLevel)
                  == after.intProperty(QTextFormat::BlockQuoteLevel);
}

// Expande el cursor a bloques completos. Si `c` no es nulo, abarca además todos
// los bloques contiguos que pertenecen al mismo constructo (p. ej. todas las
// líneas de un bloque de código o de una cita de varias líneas). Un bloque de código no se parte
// nunca: lo que se ponga en una de sus líneas es para todo él.
void expandSelection(QTextCursor &cursor, const BlockConstruct *c)
{
    QTextDocument *doc = cursor.document();
    int first = doc->findBlock(cursor.selectionStart()).blockNumber();
    int last = doc->findBlock(cursor.selectionEnd()).blockNumber();

    if (c) {
        const auto together = [doc, c](int a, int b) {
            return c->continues(doc->findBlockByNumber(a).blockFormat(),
                                doc->findBlockByNumber(b).blockFormat());
        };
        while (first > 0 && together(first - 1, first))
            --first;
        while (last < doc->blockCount() - 1 && together(last, last + 1))
            ++last;
    }
    while (first > 0 && sameCode(doc->findBlockByNumber(first - 1), doc->findBlockByNumber(first)))
        --first;
    while (last < doc->blockCount() - 1
           && sameCode(doc->findBlockByNumber(last), doc->findBlockByNumber(last + 1)))
        ++last;

    const QTextBlock fb = doc->findBlockByNumber(first);
    const QTextBlock lb = doc->findBlockByNumber(last);
    cursor.setPosition(fb.position());
    cursor.setPosition(lb.position() + lb.length() - 1, QTextCursor::KeepAnchor);
}

// insertFragment une el primer bloque del fragmento con el vacío en el que se inserta, que se queda
// sin su formato (un encabezado, una valla). Si es un elemento de lista no lo une, y el vacío sobra.
void repairFirstBlock(QTextCursor &cursor, int start, const QTextDocumentFragment &fragment)
{
    QTextDocument source;
    QTextCursor(&source).insertFragment(fragment);
    const QTextBlock first = source.begin();
    const QTextBlock inserted = cursor.document()->findBlock(start);
    QTextCursor edit(inserted);
    if (first.textList() && !inserted.textList()) {
        if (inserted.length() == 1 && inserted.next().isValid())
            edit.deleteChar();
        return;
    }
    QTextBlockFormat format = first.blockFormat();
    format.clearProperty(QTextFormat::ObjectIndex);
    edit.mergeBlockFormat(format);
}

} // namespace

void BlockConstruct::toggle(QTextEdit *editor) const
{
    QTextCursor cursor = editor->textCursor();
    if (!allowedAt(cursor))
        return;
    const bool removing = contains(cursor.blockFormat());

    // Al quitar, abarca todo el constructo; al poner, los bloques seleccionados.
    const QTextCursor before = cursor;
    expandSelection(cursor, removing ? this : nullptr);
    if (toggleInPlace(cursor, removing)) {
        editor->setTextCursor(before);
        editor->setFocus();
        return;
    }
    editor->setTextCursor(cursor);

    const QTextDocumentFragment fragment = buildReplacement(cursor, removing);

    cursor.beginEditBlock();
    const int start = cursor.selectionStart();
    cursor.removeSelectedText();
    // Reinicia el formato del bloque vacío resultante: la estructura nueva debe
    // venir solo del fragmento / de blockFormat(), no arrastrar el formato viejo.
    cursor.setBlockFormat(QTextBlockFormat());
    cursor.setBlockCharFormat(QTextCharFormat());
    cursor.insertFragment(fragment);
    repairFirstBlock(cursor, start, fragment);
    const int end = cursor.position();

    if (!removing) {
        // insertFragment fusiona el primer bloque del fragmento con el bloque
        // actual y, al hacerlo, descarta su formato de bloque (no el de
        // carácter): la primera línea perdería la valla/cita. Re-aplicamos el
        // formato canónico del constructo a TODOS los bloques insertados, lo que
        // además crea el bloque cuando el contenido estaba vacío (fragmento vacío
        // ⇒ el rango es el propio bloque, que así adquiere la valla/cita).
        QTextDocument *doc = cursor.document();
        const QTextBlockFormat bf = blockFormat();
        const QTextCharFormat bcf = blockCharFormat();
        const int firstNo = doc->findBlock(start).blockNumber();
        const int lastNo = doc->findBlock(end).blockNumber();
        for (int i = firstNo; i <= lastNo; ++i) {
            QTextCursor bc(doc->findBlockByNumber(i));
            bc.mergeBlockFormat(bf);
            if (bcf.propertyCount() > 0)
                bc.mergeBlockCharFormat(bcf);
        }
    }
    mdlistprefix::joinLists(cursor.document(), start, end);
    cursor.endEditBlock();
    editor->setTextCursor(cursor);
    editor->setFocus();
}

// ---------------------------------------------------------------------------
// Cita / blockquote
// ---------------------------------------------------------------------------

namespace {

// Devuelve el Markdown de la selección por la ruta CANÓNICA (mdtable::
// documentMarkdown): así las fórmulas TeX salen como `$tex$`, las tablas con su
// alineación y los code spans sin sobre-escapar, en vez de aplanarse con el
// toMarkdown crudo (que destruía las fórmulas del texto citado).
QString selectionToMarkdown(const QTextCursor &cursor)
{
    QTextDocument tmp;
    QTextCursor tc(&tmp);
    tc.insertFragment(cursor.selection());
    // La selección no lleva el formato del primer bloque: un encabezado o una valla se perdían.
    if (!tmp.begin().textList()) {
        QTextBlockFormat format =
            cursor.document()->findBlock(cursor.selectionStart()).blockFormat();
        format.clearProperty(QTextFormat::ObjectIndex);
        format.clearProperty(mdadmonition::LayoutProperty);  // fuera de la cita ya no es un aviso
        QTextCursor(&tmp).mergeBlockFormat(format);
    }
    // Sin las líneas en blanco, pero con la sangría de la primera: puede ser de un código.
    static const QRegularExpression blankRe(QStringLiteral("\\A(?:[ \\t]*\\n)+|\\s+\\z"));
    return mdtable::documentMarkdown(&tmp).remove(blankRe);
}

// Construye un fragmento a partir de Markdown re-renderizado con el MISMO pipeline
// que la carga (protege y renderiza fórmulas, notas al pie, admoniciones), para que
// el `$tex$` reinsertado vuelva a ser una fórmula y no texto plano.
QTextDocumentFragment renderedFragment(const QString &markdown)
{
    QTextDocument tmp;
    tmp.setMarkdown(mdrender::protect(markdown), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&tmp);
    return QTextDocumentFragment(&tmp);
}

} // namespace

bool Blockquote::contains(const QTextBlockFormat &bf) const
{
    return bf.intProperty(QTextFormat::BlockQuoteLevel) > 0;
}

bool Blockquote::continues(const QTextBlockFormat &a, const QTextBlockFormat &b) const
{
    return contains(a) && contains(b) && mdquote::splitLevel(a, b) != 0;
}

bool Blockquote::toggleInPlace(const QTextCursor &selection, bool removing) const
{
    QTextDocument *doc = selection.document();
    QList<QTextTable *> tables;
    QList<QTextBlock> blocks;
    for (QTextBlock b = doc->findBlock(selection.selectionStart());
         b.isValid() && b.position() <= selection.selectionEnd(); b = b.next()) {
        QTextTable *table = QTextCursor(b).currentTable();
        if (!table)
            blocks << b;
        else if (!tables.contains(table))
            tables << table;
    }
    if (tables.isEmpty())
        return false;
    const int step = removing ? -1 : 1;
    QTextCursor edit(doc);
    edit.beginEditBlock();
    for (const QTextBlock &b : std::as_const(blocks)) {
        QTextBlockFormat format = b.blockFormat();
        const int level = qMax(0, format.intProperty(QTextFormat::BlockQuoteLevel) + step);
        const qreal margin = blockFormat().leftMargin() * level;
        format.clearProperty(QTextFormat::BlockQuoteLevel);
        format.clearBackground();
        format.clearProperty(mdtypography::RuleTintProperty);  // el de una raya
        if (level > 0)
            format.setProperty(QTextFormat::BlockQuoteLevel, level);
        format.setLeftMargin(margin);
        format.setRightMargin(margin);
        QTextCursor(b).setBlockFormat(format);
    }
    for (QTextTable *table : std::as_const(tables))
        mdtable::setQuoteLevel(table, qMax(0, mdtable::quoteLevel(table) + step));
    mdlistprefix::joinLists(doc, selection.selectionStart(), selection.selectionEnd());
    edit.endEditBlock();
    return true;
}

QTextDocumentFragment Blockquote::buildReplacement(const QTextCursor &selection,
                                                   bool removing) const
{
    const QString md = selectionToMarkdown(selection);
    if (!removing && md.isEmpty())
        return {};  // cita vacía: el formato lo pone toggle() vía blockFormat()
    const QString out = removing ? mdblock::removeBlockquoteMarkers(md)
                                 : mdblock::addBlockquoteMarkers(md);
    const QTextDocumentFragment fragment = renderedFragment(out);
    // El párrafo vacío del final no se escribe en Markdown. Si es donde está el cursor, lo que se
    // tecleara después iría pegado al de antes. La línea vacía de un código sí se escribe.
    const QTextBlock last = selection.document()->findBlock(selection.selectionEnd());
    if (!removing || md.isEmpty() || last.length() > 1 || last.textList()
        || last.blockFormat().hasProperty(QTextFormat::BlockCodeFence)
        || last.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
        || last.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
        return fragment;
    QTextDocument whole;
    QTextCursor end(&whole);
    end.insertFragment(fragment);
    repairFirstBlock(end, 0, fragment);
    end.movePosition(QTextCursor::End);
    end.insertBlock(QTextBlockFormat(), QTextCharFormat());
    return QTextDocumentFragment(&whole);
}

QTextBlockFormat Blockquote::blockFormat() const
{
    // Capturamos el formato exacto que Qt asigna a una cita (propiedad
    // BlockQuoteLevel y sangrías), parseando una muestra: así el round-trip a
    // Markdown emite "> " sin tener que codificar las propiedades a mano.
    static const QTextBlockFormat fmt = [] {
        QTextDocument tmp;
        tmp.setMarkdown(QStringLiteral("> x"));
        return tmp.firstBlock().blockFormat();
    }();
    return fmt;
}

// ---------------------------------------------------------------------------
// Bloque de código
// ---------------------------------------------------------------------------

QString mdblock::literalText(const QTextCursor &selection)
{
    const std::unique_ptr<QTextDocument> clone(selection.document()->clone());
    clone->setUndoRedoEnabled(false);
    int start = selection.selectionStart();
    int end = selection.selectionEnd();
    mdanchor::restoreSource(clone.get(), &start, &end);
    mdmath::releaseStrays(clone.get());

    QList<QPair<int, int>> formulas = mdmath::mathGroupBounds(clone.get());
    QStringList lines;
    for (QTextBlock b = clone->findBlock(start); b.isValid() && b.position() <= end; b = b.next()) {
        QString line;
        int done = b.position();  // hasta aquí está ya escrito
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            const QTextCharFormat format = f.charFormat();
            if (f.position() + f.length() <= done)
                continue;  // el resto de una fórmula
            while (!formulas.isEmpty() && formulas.first().second <= f.position())
                formulas.removeFirst();
            if (!formulas.isEmpty() && formulas.first().first == f.position()) {
                line += mdmath::wrapTex(format.stringProperty(mdmath::MathTexProperty),
                                        format.boolProperty(mdmath::MathBlockProperty));
                done = formulas.first().second;
            } else if (format.isImageFormat()) {
                const QTextImageFormat image = format.toImageFormat();
                line += mdrender::imageMarkdown(
                            image.name(), image.stringProperty(QTextFormat::ImageAltText))
                            .repeated(f.length());
            } else {
                line += f.text();
            }
        }
        lines << line;
    }
    return lines.join(QLatin1Char('\n')).replace(QChar::LineSeparator, QLatin1Char('\n'));
}

bool CodeBlock::allowedAt(const QTextCursor &cursor) const
{
    return !cursor.currentTable();  // en una celda no cabe
}

bool CodeBlock::contains(const QTextBlockFormat &bf) const
{
    return bf.hasProperty(QTextFormat::BlockCodeFence);
}

bool CodeBlock::continues(const QTextBlockFormat &a, const QTextBlockFormat &b) const
{
    return mdcodeblock::sameFence(a, b);
}

QTextDocumentFragment CodeBlock::buildReplacement(const QTextCursor &selection,
                                                  bool removing) const
{
    const QString text = mdblock::literalText(selection);

    if (removing) {
        // Reinsertar como texto plano: no reinterpreta '*', '#', etc. como
        // Markdown y conserva las líneas tal cual.
        return QTextDocumentFragment::fromPlainText(text);
    }
    if (text.isEmpty())
        return {};  // bloque vacío: el formato lo pone toggle() vía blockFormat()
    // Sin pasar por Markdown: una valla en el propio texto cerraría el bloque, y Qt cambia los
    // tabuladores por espacios.
    QTextDocument code;
    QTextCursor(&code).insertText(text, blockCharFormat());
    return QTextDocumentFragment(&code);
}

QTextBlockFormat CodeBlock::blockFormat() const
{
    static const QTextBlockFormat fmt = [] {
        QTextDocument tmp;
        tmp.setMarkdown(QStringLiteral("```\nx\n```"));
        return tmp.firstBlock().blockFormat();
    }();
    // Con número propio, para que no se junte con otro que tenga pegado.
    QTextBlockFormat numbered = fmt;
    numbered.setProperty(mdcodeblock::FenceIdProperty, mdcodeblock::nextFenceId());
    return numbered;
}

QTextCharFormat CodeBlock::blockCharFormat() const
{
    // Monoespaciado: para que el texto tecleado en un bloque de código vacío
    // salga ya con la fuente de paso fijo (lo toma de la misma muestra).
    static const QTextCharFormat fmt = [] {
        QTextDocument tmp;
        tmp.setMarkdown(QStringLiteral("```\nx\n```"));
        const QTextBlock b = tmp.firstBlock();
        auto it = b.begin();
        return it.atEnd() ? b.charFormat() : it.fragment().charFormat();
    }();
    return fmt;
}
