/// \file
/// \brief Implementación de copiar y pegar trozos del documento.

#include "docclipboard.h"

#include <QDataStream>
#include <QGuiApplication>
#include <QHash>
#include <QIODevice>
#include <QMap>
#include <QMimeData>
#include <QPalette>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>
#include <QVariant>

#include <algorithm>

#include "blockconstructs.h"
#include "codeblock.h"
#include "diagramdoc.h"
#include "emphasis.h"
#include "footnotes.h"
#include "headingedit.h"
#include "linktargets.h"
#include "listprefix.h"
#include "literalescapes.h"
#include "markdownrender.h"
#include "mathblocks.h"
#include "quotes.h"
#include "rawhtml.h"
#include "richpaste.h"
#include "supsub.h"
#include "tableedit.h"
#include "typography.h"

namespace mdclip {

namespace {

const QString &mimeType()
{
    static const QString type = QStringLiteral("application/x-md-editor-fragment");
    return type;
}

QTextTable *tableOf(const QTextBlock &block)
{
    return QTextCursor(block).currentTable();
}

int quoteLevel(const QTextBlockFormat &format)
{
    return format.intProperty(QTextFormat::BlockQuoteLevel);
}

// En cuántos elementos de lista está un bloque. Un elemento no está dentro de sí mismo.
int depthOf(const QTextBlock &block)
{
    const QTextList *list = block.textList();
    return list ? qMax(0, list->format().indent() - 1) : block.blockFormat().indent();
}

bool isOrdered(const QTextList *list)
{
    return list->format().style() <= QTextListFormat::ListDecimal;
}

bool isRule(const QTextBlockFormat &format)
{
    return format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
}

// ¿Es algo más que un párrafo? Entonces no se puede juntar con el texto que tenga al lado.
bool isStructure(const QTextBlock &block, int quotes)
{
    const QTextBlockFormat format = block.blockFormat();
    return block.textList() || tableOf(block) || isLiteral(block) || format.headingLevel() > 0
           || isRule(format) || quoteLevel(format) != quotes;
}

// El formato de un texto al salir de su bloque: la negrita y el tamaño de un título son del título, y
// la letra de un bloque de código hay que decirla en el propio texto.
QTextCharFormat inlineFormat(QTextCharFormat format, const QTextBlock &from, int toHeading)
{
    const bool structural = from.blockFormat().headingLevel() > 0;
    if (structural) {
        format.clearProperty(QTextFormat::FontSizeAdjustment);
        if (!format.boolProperty(mdemphasis::ExplicitBoldProperty))
            format.clearProperty(QTextFormat::FontWeight);
        format.clearProperty(mdemphasis::ExplicitBoldProperty);
    }
    if (mdcodeblock::isCode(from.blockFormat()))
        format.setFontFixedPitch(true);
    if (toHeading > 0 && !format.isImageFormat() && format.objectType() == QTextFormat::NoObject) {
        if (format.fontWeight() >= QFont::Bold)
            format.setProperty(mdemphasis::ExplicitBoldProperty, true);
        format.setFontWeight(QFont::Bold);
        format.setProperty(QTextFormat::FontSizeAdjustment, 4 - toHeading);
    }
    return format;
}

// Escribe en el cursor el texto de `block`. Si pasa a ser parte del párrafo en el que está, `from` es el
// bloque del que sale. `after` es el formato de lo que irá detrás.
void insertRuns(QTextCursor &cursor, const QTextBlock &block, const QTextBlock &from = QTextBlock(),
                const QTextCharFormat &after = QTextCharFormat())
{
    const int heading = cursor.blockFormat().headingLevel();
    // En medio de un enlace, lo que lleva al mismo sitio sigue siendo de él.
    QTextCursor left(cursor.document());
    left.setPosition(cursor.position());
    const QTextCharFormat around = cursor.atBlockStart() ? QTextCharFormat() : mdlink::linkOnly(left.charFormat());
    const bool inside = around.hasProperty(mdlink::LinkIdProperty) && around == mdlink::linkOnly(after);
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        QTextCharFormat format = from.isValid() ? inlineFormat(fragment.charFormat(), from, heading)
                                                : fragment.charFormat();
        if (inside && format.anchorHref() == around.anchorHref() && format.toolTip() == around.toolTip())
            format.merge(around);
        cursor.insertText(fragment.text(), format);
    }
}

bool sameCode(const QTextBlock &a, const QTextBlock &b)
{
    return a.isValid() && b.isValid() && mdcodeblock::isCode(a.blockFormat())
           && mdcodeblock::sameFence(a.blockFormat(), b.blockFormat());
}

// ¿Es la selección, que no sale de un párrafo, todo lo que tiene? De un bloque de código, todas sus
// líneas.
bool isWholeBlock(const QTextCursor &selection, const QTextBlock &block)
{
    return selection.selectionStart() == block.position()
           && selection.selectionEnd() == block.position() + block.length() - 1
           && !tableOf(block) && !sameCode(block.previous(), block) && !sameCode(block, block.next());
}

// Lo que hay en la selección, sin las previsualizaciones de los diagramas.
Piece selected(const QTextCursor &selection, QString *text = nullptr, bool *previews = nullptr)
{
    const QTextDocument *source = selection.document();
    const QTextBlock first = source->findBlock(selection.selectionStart());
    const QTextBlock last = source->findBlock(selection.selectionEnd());
    const bool cells = selection.hasComplexSelection() || tableOf(first) || tableOf(last);

    Piece piece;
    piece.doc = std::make_shared<QTextDocument>();
    QTextDocument *doc = piece.doc.get();
    doc->setUndoRedoEnabled(false);
    QTextCursor(doc).insertFragment(selection.selection());
    // Delante de un elemento de lista, Qt añade un párrafo vacío.
    if (!cells && doc->blockCount() > last.blockNumber() - first.blockNumber() + 1)
        QTextCursor(doc).deleteChar();
    piece.wholeStart = selection.selectionStart() == first.position();
    piece.wholeEnd = selection.selectionEnd() == last.position() + last.length() - 1;
    if (!cells && first == last && !isWholeBlock(selection, first)) {
        // Un trozo de un párrafo es solo su texto.
        const auto part = std::make_shared<QTextDocument>();
        part->setUndoRedoEnabled(false);
        QTextCursor c(part.get());
        insertRuns(c, doc->begin(), first);
        piece.doc = part;
        doc = part.get();
    } else if (!cells) {
        // El trozo no lleva el formato de su primer bloque, ni la lista en la que está.
        QTextBlockFormat format = first.blockFormat();
        format.setObjectIndex(-1);
        QTextCursor c(doc->begin());
        c.setBlockFormat(format);
        QTextList *list = first.textList();
        QTextList *twin = nullptr;
        QTextBlock copy = doc->begin().next();
        for (QTextBlock b = first.next(); list && !twin && copy.isValid() && b.isValid();
             b = b.next(), copy = copy.next())
            twin = b.textList() == list ? copy.textList() : nullptr;
        if (list) {
            QTextListFormat listFormat = list->format();
            listFormat.setStart(listFormat.start() + list->itemNumber(first));
            if (twin) {
                twin->add(doc->begin());
                twin->setFormat(listFormat);
            } else {
                c.createList(listFormat);
            }
        }
    } else if (first == last && tableOf(first)) {
        // La negrita de la cabecera no es del texto.
        QTextTable *table = tableOf(first);
        if (table->cellAt(first.position()).row() == 0) {
            QTextCharFormat plain;
            plain.setFontWeight(QFont::Normal);
            QTextCursor c(doc);
            c.select(QTextCursor::Document);
            c.mergeCharFormat(plain);
        }
    }
    const int count = doc->blockCount();
    mddiagram::removePreviewBlocks(doc);
    if (previews)
        *previews = doc->blockCount() != count || mddiagram::isPreview(first);
    if (text) {
        QTextCursor all(doc);
        all.select(QTextCursor::Document);
        *text = mdblock::literalText(all);
        // Delante y detrás de una tabla hay siempre un párrafo que no es de lo copiado.
        if (tableOf(doc->begin().next()) && text->startsWith(QLatin1Char('\n')))
            text->remove(0, 1);
        if (tableOf(doc->lastBlock().previous()) && text->endsWith(QLatin1Char('\n')))
            text->chop(1);
    }

    // Un salto de línea suelto en un extremo no es un bloque: es el final de otro.
    if (!cells && first != last) {
        QTextCursor c(doc);
        if (selection.selectionEnd() == last.position() && doc->blockCount() > 1
            && doc->lastBlock().text().isEmpty() && !mdtable::isTableFiller(last)
            && (!last.text().isEmpty() || !isStructure(last, 0))) {
            piece.breakAfter = true;
            piece.wholeEnd = true;
            const QTextBlock end = doc->lastBlock().previous();
            if (!tableOf(end)) {  // detrás de una tabla siempre hay uno
                const QTextBlockFormat format = end.blockFormat();
                c.movePosition(QTextCursor::End);
                c.deletePreviousChar();
                c.setBlockFormat(format);
            }
        }
        if (selection.selectionStart() > first.position()
            && selection.selectionStart() == first.position() + first.length() - 1) {
            piece.breakBefore = true;
            piece.wholeStart = true;
            if (doc->blockCount() > 1 && !tableOf(doc->begin().next())) {
                const QTextBlockFormat format = doc->begin().next().blockFormat();
                c.movePosition(QTextCursor::Start);
                c.deleteChar();
                c.setBlockFormat(format);
            }
        }
    }
    return piece;
}

QString trimmedMarkdown(const QTextDocument *doc)
{
    QString md = mdtable::documentMarkdown(doc);
    while (md.endsWith(QLatin1Char('\n')))
        md.chop(1);
    return md;
}

// Los blancos que hay en un extremo de un texto, que Markdown no guarda.
QString leadingSpace(const QString &text)
{
    const auto end = std::find_if(text.cbegin(), text.cend(), [](QChar c) { return !c.isSpace(); });
    return text.left(end - text.cbegin());
}

QString trailingSpace(const QString &text)
{
    const auto end = std::find_if(text.crbegin(), text.crend(), [](QChar c) { return !c.isSpace(); });
    return text.right(end - text.crbegin());
}

struct Ends {
    QString before;
    QString after;
};

Ends endsOf(const QTextDocument *doc)
{
    const auto isText = [](const QTextBlock &b) { return !isLiteral(b) && !tableOf(b); };
    return {isText(doc->begin()) ? leadingSpace(doc->begin().text()) : QString(),
            isText(doc->lastBlock()) ? trailingSpace(doc->lastBlock().text()) : QString()};
}

void restoreEnds(QTextDocument *doc, const Ends &ends)
{
    const QTextBlock first = doc->begin();
    const QTextBlock last = doc->lastBlock();
    if (first.text().isEmpty() || last.text().isEmpty())
        return;
    QTextCursor c(last);
    c.movePosition(QTextCursor::EndOfBlock);
    if (!last.text().endsWith(ends.after))
        c.insertText(ends.after, QTextCharFormat());
    c.movePosition(QTextCursor::Start);
    if (!first.text().startsWith(ends.before))
        c.insertText(ends.before, QTextCharFormat());
}

// El enlace con el que empieza o acaba el párrafo vuelve a ser el número `id` (mdlink::LinkIdProperty).
void restoreLink(const QTextBlock &block, bool start, int id)
{
    QList<QTextFragment> run;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        if (!run.isEmpty() && mdlink::linkOnly(f.charFormat()) != mdlink::linkOnly(run.last().charFormat())) {
            if (start)
                break;
            run.clear();
        }
        run << f;
    }
    if (run.isEmpty() || !run.first().charFormat().isAnchor()
        || run.first().charFormat().intProperty(mdlink::LinkIdProperty) == id)
        return;
    QTextCursor c(block);
    QTextCharFormat number;
    number.setProperty(mdlink::LinkIdProperty, id);
    c.setPosition(run.first().position());
    c.setPosition(run.last().position() + run.last().length(), QTextCursor::KeepAnchor);
    c.mergeCharFormat(number);
}

// El formato de `block`, de dentro de lo pegado, ya en su sitio: la cita y los elementos de lista en los
// que está el cursor, y además los suyos.
struct Place {
    int quotes = 0;
    QStringList path;
    QBrush background;
    bool empty = false;    // no hay nada escrito en el párrafo del cursor
    int depth = 0;         // en cuántos elementos está lo que se escriba ahí
    bool siblings = false;  // los elementos pegados van al lado del que tiene el cursor
};

void setQuotes(QTextBlockFormat &format, int level, int common, const Place &place)
{
    QStringList path = place.path;
    while (path.size() < place.quotes)
        path << QStringLiteral("0");  // no se sabe: es parte de la que tenga pegada
    path = path.mid(0, place.quotes)
           + format.stringProperty(mdquote::PathProperty)
                 .split(QLatin1Char(','), Qt::SkipEmptyParts)
                 .mid(common);
    path.resize(qMin(path.size(), qsizetype(level)));
    format.setProperty(QTextFormat::BlockQuoteLevel, level);
    if (std::any_of(path.cbegin(), path.cend(), [](const QString &id) { return id != QLatin1String("0"); }))
        format.setProperty(mdquote::PathProperty, path.join(QLatin1Char(',')));
    constexpr qreal kQuoteMargin = 40;  // el que pone Qt
    format.setLeftMargin(kQuoteMargin * level);
    format.setRightMargin(kQuoteMargin * level);
    if (level == place.quotes && place.background.style() != Qt::NoBrush)
        format.setBackground(place.background);  // el de un aviso
}

void moveInto(QTextDocument *doc, const Place &place)
{
    int shallow = -1;
    int fewest = -1;
    const QTextTable *seen = nullptr;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextTable *table = tableOf(b);
        if (b.text().isEmpty() && !isStructure(b, 0))
            continue;  // los que Qt pone junto a una tabla
        if (table && table == seen)
            continue;  // `quoteLevel` la recorre entera: una vez por tabla y no por celda
        seen = table;
        const int quotes = table ? mdtable::quoteLevel(table) : quoteLevel(b.blockFormat());
        fewest = fewest < 0 ? quotes : qMin(fewest, quotes);
        const int depth = table ? mdtable::listLevel(table) : depthOf(b);
        shallow = shallow < 0 ? depth : qMin(shallow, depth);
    }
    // En un párrafo vacío, una cita es otra que ocupa su sitio, con su propio nivel: si se acaba de
    // cortar, Qt ha dejado el de su último párrafo.
    const int deeper = place.empty && fewest > 0 ? 0 : qMax(0, place.quotes - qMax(0, fewest));
    const int common = qMin(qMax(0, fewest), place.quotes);
    QHash<QTextList *, int> done;
    int limit = 0;  // nada puede estar más dentro que lo que cuelga del elemento de antes
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (QTextTable *table = tableOf(b)) {
            if (b.position() != table->firstPosition())
                continue;
            if (deeper > 0)
                mdtable::setQuoteLevel(table, mdtable::quoteLevel(table) + deeper);
            limit = qMin(limit, qMax(0, mdtable::listLevel(table) - qMax(0, shallow)));
            mdtable::setListLevel(table, place.depth + limit + (place.siblings && limit == 0 ? 1 : 0));
            continue;
        }
        if (mdtable::isTableFiller(b))
            continue;  // ya va con ella
        QTextBlockFormat format = b.blockFormat();
        QTextList *list = b.textList();
        const int depth = list && done.contains(list)
                              ? done.value(list)
                              : qMin(limit, qMax(0, depthOf(b) - qMax(0, shallow)));
        limit = depth + (list ? 1 : 0);
        if (list && !done.contains(list)) {
            done.insert(list, depth);
            QTextListFormat listFormat = list->format();
            listFormat.setIndent(place.depth + depth + 1);
            list->setFormat(listFormat);
        }
        if (!list)
            format.setIndent(place.depth + depth + (place.siblings && depth == 0 ? 1 : 0));
        if (place.quotes > 0)
            setQuotes(format, quoteLevel(format) + deeper, common, place);
        QTextCursor(b).setBlockFormat(format);
    }
}

// El bloque en el que queda el cursor si se quita la selección: el primero, si no le queda nada, se va con
// su formato.
QTextBlock landingBlock(const QTextCursor &cursor)
{
    const QTextBlock first = cursor.document()->findBlock(cursor.selectionStart());
    const QTextBlock last = cursor.document()->findBlock(cursor.selectionEnd());
    return cursor.selectionStart() > first.position() || tableOf(first) || tableOf(last) ? first : last;
}

}  // namespace

bool isLiteral(const QTextCursor &cursor)
{
    return isLiteral(cursor.document()->findBlock(cursor.selectionStart()))
           && isLiteral(landingBlock(cursor));
}

// Lo que tiene delante y detrás el cursor, en el bloque de HTML en el que queda al quitar la selección.
struct HtmlEdge {
    bool valid = false;  // es de HTML, y no se está en medio
    bool before = false;
    bool after = false;
};

static HtmlEdge htmlEdge(const QTextCursor &cursor)
{
    const QTextBlock target = landingBlock(cursor);
    const QTextBlock last = cursor.document()->findBlock(cursor.selectionEnd());
    HtmlEdge edge;
    edge.before = cursor.selectionStart() > target.position();
    edge.after = cursor.selectionEnd() < last.position() + last.length() - 1;
    // Lo de detrás puede ser de otro párrafo.
    edge.valid = !(edge.before && edge.after && last == target) && !mdcodeblock::isCode(target.blockFormat())
                 && target.blockFormat().boolProperty(mdhtml::BlockProperty);
    return edge;
}

// ¿Es un solo párrafo sin formato?
static bool isPlain(const QTextDocument &doc)
{
    if (doc.blockCount() > 1 || mdrichpaste::hasBlocks(doc))
        return false;
    const QTextBlock only = doc.begin();
    for (auto it = only.begin(); !it.atEnd(); ++it) {
        const QTextCharFormat format = it.fragment().charFormat();
        if (format.isAnchor() || format.fontFixedPitch() || format.objectType() != QTextFormat::NoObject
            || format.boolProperty(mdmath::IsMathProperty)
            || format.verticalAlignment() != QTextCharFormat::AlignNormal || mdemphasis::styleOf(format, false) != 0)
            return false;
    }
    return true;
}

static Piece beside(const HtmlEdge &edge, Piece piece)
{
    piece.breakBefore = edge.before;
    piece.breakAfter = edge.after;
    return piece;
}

static Piece besideAsText(const HtmlEdge &edge, const QString &text)
{
    // Unas líneas de HTML sí pueden ser del mismo bloque.
    const bool breaks = (edge.after && text.endsWith(QLatin1Char('\n')))
                        || (edge.before && text.startsWith(QLatin1Char('\n')));
    if (!breaks || text.startsWith(QLatin1Char('<')))
        return {};
    qsizetype from = 0;
    qsizetype to = text.size();
    while (from < to && text.at(from) == QLatin1Char('\n'))
        ++from;
    while (to > from && text.at(to - 1) == QLatin1Char('\n'))
        --to;
    return beside(edge, fromText(text.mid(from, to - from)));
}

Piece besideHtml(const QTextCursor &cursor, const QMimeData *data)
{
    const HtmlEdge edge = htmlEdge(cursor);
    if (!edge.valid || !data)
        return {};
    const bool own = data->hasFormat(mimeType());
    if (!own && data->text().startsWith(QLatin1Char('<')))
        return {};
    const Piece piece = mdrichpaste::prefersPlainText(data) ? Piece() : read(data);
    if (!piece.doc)
        return besideAsText(edge, data->text());
    const bool breaks = (edge.after && piece.breakAfter) || (edge.before && piece.breakBefore);
    const bool html = piece.doc->blockCount() == 1
                      && piece.doc->begin().blockFormat().boolProperty(mdhtml::BlockProperty);
    return breaks || (!html && !isPlain(*piece.doc)) ? beside(edge, piece) : Piece();
}

Piece besideHtml(const QTextCursor &cursor, const QString &markdown)
{
    const HtmlEdge edge = htmlEdge(cursor);
    if (!edge.valid || markdown.startsWith(QLatin1Char('<')))
        return {};
    const Piece piece = fromMarkdown(markdown);
    return isPlain(*piece.doc) ? besideAsText(edge, markdown) : beside(edge, piece);
}

bool needsBlocks(const QTextCursor &cursor, const QString &text)
{
    const QTextBlockFormat format = landingBlock(cursor).blockFormat();
    return isRule(format) || (format.headingLevel() > 0 && text.contains(QLatin1Char('\n')));
}

Piece fromText(const QString &text)
{
    Piece piece;
    piece.doc = std::make_shared<QTextDocument>();
    piece.doc->setUndoRedoEnabled(false);
    piece.doc->setPlainText(text);
    return piece;
}

bool isLiteral(const QTextBlock &block)
{
    return mdcodeblock::isCode(block.blockFormat())
           || block.blockFormat().boolProperty(mdhtml::BlockProperty);
}

QString markdownOf(const QTextCursor &selection)
{
    if (!selection.hasSelection())
        return QString();
    return trimmedMarkdown(selected(selection).doc.get());
}

void addTo(QMimeData *data, const QTextCursor &selection)
{
    if (!data || !selection.hasSelection())
        return;
    QString text;
    bool previews = false;
    const Piece piece = selected(selection, &text, &previews);
    const QString markdown = trimmedMarkdown(piece.doc.get());
    const Ends ends = endsOf(piece.doc.get());

    // Qt rellena sus formatos la primera vez que se le pide uno, y pisaría los de aquí.
    data->data(QStringLiteral("text/html"));
    if (previews)
        data->setHtml(QTextDocumentFragment(piece.doc.get()).toHtml());
    data->setText(text);
    data->setData(QStringLiteral("text/markdown"), markdown.toUtf8());
    if (markdown.isEmpty()) {
        // En el HTML de Qt, un salto de línea solo es el título o el elemento vacío que tenga detrás.
        if (std::all_of(text.cbegin(), text.cend(), [](QChar c) { return c == QLatin1Char('\n'); }))
            data->removeFormat(QStringLiteral("text/html"));
        return;
    }
    QByteArray bytes;
    QDataStream out(&bytes, QIODevice::WriteOnly);
    out << markdown << ends.before << ends.after << piece.wholeStart << piece.wholeEnd << piece.breakBefore
        << piece.breakAfter;
    // Y de qué enlace son el primero y el último, por si tenían al lado otro al mismo sitio.
    QTextCursor edge(selection.document());
    edge.setPosition(selection.selectionStart() + 1);
    out << edge.charFormat().intProperty(mdlink::LinkIdProperty);
    edge.setPosition(selection.selectionEnd());
    out << edge.charFormat().intProperty(mdlink::LinkIdProperty);
    data->setData(mimeType(), bytes);
}

Piece fromMarkdown(const QString &markdown)
{
    Piece piece;
    piece.doc = std::make_shared<QTextDocument>();
    piece.doc->setUndoRedoEnabled(false);
    mdrender::load(piece.doc.get(), markdown);
    // Delante de una raya, Qt deja un párrafo vacío.
    const QTextBlock first = piece.doc->begin();
    if (first.length() == 1 && first.next().isValid() && isRule(first.next().blockFormat())
        && !isStructure(first, 0)) {
        const QTextBlockFormat rule = first.next().blockFormat();
        QTextCursor c(piece.doc.get());
        c.deleteChar();
        c.setBlockFormat(rule);
    }
    return piece;
}

Piece read(const QMimeData *data)
{
    if (!data)
        return {};
    if (data->hasFormat(mimeType())) {
        QDataStream in(data->data(mimeType()));
        QString markdown;
        Ends ends;
        Piece piece;
        in >> markdown >> ends.before >> ends.after >> piece.wholeStart >> piece.wholeEnd
            >> piece.breakBefore >> piece.breakAfter;
        if (in.status() == QDataStream::Ok) {
            piece.doc = fromMarkdown(markdown).doc;
            piece.copied = true;
            restoreEnds(piece.doc.get(), ends);
            int first = 0;
            int last = 0;
            in >> first >> last;
            if (in.status() == QDataStream::Ok) {
                restoreLink(piece.doc->lastBlock(), false, last);
                restoreLink(piece.doc->begin(), true, first);
            }
            return piece;
        }
    }
    if (!data->hasHtml())
        return {};
    Ends ends;
    const QString markdown = mdrichpaste::htmlToMarkdown(data->html(), [&ends](QTextDocument &doc) {
        ends = endsOf(&doc);
    });
    if (markdown.trimmed().isEmpty())
        return {};
    Piece piece = fromMarkdown(markdown);
    restoreEnds(piece.doc.get(), ends);
    return piece;
}

// El formato de un texto que sustituya a la selección: el que tienen su primera letra y la última. El
// resto es solo de una parte, y lo nuevo acabaría en un enlace o en un código que no lo contenía.
static QTextCharFormat commonFormat(const QTextCursor &selection)
{
    const bool joins = mdheading::joinsLevels(selection);
    const QTextDocument *doc = selection.document();
    const QTextBlock firstBlock = doc->findBlock(selection.selectionStart());
    const int level = firstBlock.blockFormat().headingLevel();
    // Un cursor nuevo: el del editor responde con el formato de lo que se vaya a teclear.
    QTextCursor probe(firstBlock);
    const auto formatAt = [&](int position) {
        probe.setPosition(position);
        return joins ? inlineFormat(probe.charFormat(), probe.block(), level) : probe.charFormat();
    };
    // Un salto de línea no tiene formato: si empieza por él, cuenta lo que tiene delante.
    const int start = selection.selectionStart();
    const bool atBreak = doc->characterAt(start) == QChar::ParagraphSeparator;
    const QTextCharFormat first = formatAt(atBreak ? start : start + 1);
    QTextCharFormat format = formatAt(selection.selectionEnd());
    const QMap<int, QVariant> properties = format.properties();
    for (auto it = properties.cbegin(); it != properties.cend(); ++it)
        if (first.property(it.key()) != it.value())
            format.clearProperty(it.key());
    return format;
}

void insertText(QTextCursor &cursor, const QString &text)
{
    const bool replaces = cursor.hasSelection();
    QTextCharFormat format = replaces ? commonFormat(cursor) : QTextCharFormat();
    const bool wholeNote = format.boolProperty(mdfootnote::IsFootnoteRefProperty)
                           && cursor.selectedText().startsWith(QLatin1String("[^"));
    cursor.beginEditBlock();
    mdheading::removeSelection(cursor);
    if (!replaces)
        format = cursor.charFormat();
    if (format.boolProperty(mdmath::IsMathProperty) || format.objectType() != QTextFormat::NoObject)
        format = inlineFormat(QTextCharFormat(), QTextBlock(), cursor.blockFormat().headingLevel());
    // Un superíndice con espacios no se puede guardar, y lo que sustituye a una nota entera no es una nota.
    const bool spaces = std::any_of(text.cbegin(), text.cend(), [](QChar c) { return c.isSpace(); });
    if (replaces && (wholeNote || (spaces && format.boolProperty(mdsupsub::SupSubProperty))))
        format.clearProperty(QTextFormat::TextVerticalAlignment);
    if (replaces && format.verticalAlignment() == QTextCharFormat::AlignNormal)
        for (const int id : {mdsupsub::SupSubProperty, mdfootnote::IsFootnoteRefProperty,
                             mdfootnote::FootnoteIdProperty})
            format.clearProperty(id);
    if (const QTextTable *table = cursor.currentTable(); table && table->cellAt(cursor).row() == 0)
        format.setFontWeight(QFont::Bold);
    cursor.insertText(text, format);
    cursor.endEditBlock();
}

void insertLiteral(QTextCursor &cursor, const QString &text)
{
    cursor.beginEditBlock();
    const QTextBlock target = landingBlock(cursor);
    const QTextCharFormat format = target.charFormat();
    const bool html = target.blockFormat().boolProperty(mdhtml::BlockProperty);
    QString literal = text;
    literal.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    // Un bloque de HTML es un solo párrafo, con sus saltos de línea dentro.
    if (html)
        literal.replace(QLatin1Char('\n'), QChar::LineSeparator);
    cursor.insertText(literal, html ? QTextCharFormat() : format);
    cursor.endEditBlock();
}

void insert(QTextCursor &cursor, const Piece &piece, bool emptied)
{
    if (!piece.doc)
        return;
    QTextDocument *pasted = piece.doc.get();
    cursor.beginEditBlock();
    const bool replaces = cursor.hasSelection();
    const bool several = cursor.document()->blockCount() > 1;
    const bool htmlBehind = cursor.document()->findBlock(cursor.selectionEnd())
                                .blockFormat().boolProperty(mdhtml::BlockProperty);
    mdheading::removeSelection(cursor);
    emptied = emptied || (replaces && several && cursor.document()->isEmpty());
    // En una regla no cabe nada: lo pegado va detrás, salvo que sea lo que queda de lo que sustituye.
    if (isRule(cursor.blockFormat())) {
        QTextBlockFormat plain = cursor.blockFormat();
        plain.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        if (emptied || replaces)
            cursor.setBlockFormat(plain);
        else
            cursor.insertBlock(plain, QTextCharFormat());
    }

    const bool oneBlock = pasted->blockCount() == 1;
    const QTextBlock target = cursor.block();
    // Al cortar el documento entero, queda el formato de su último párrafo.
    if (emptied
        && (isStructure(pasted->begin(), 0) || (!oneBlock && mdrichpaste::hasBlocks(*pasted)))) {
        cursor.setBlockFormat(QTextBlockFormat());
        cursor.setBlockCharFormat(QTextCharFormat());
    }
    const QTextBlockFormat targetFormat = target.blockFormat();
    QTextList *targetList = target.textList();
    const bool textBefore = !cursor.atBlockStart();
    const bool textAfter = !cursor.atBlockEnd();
    QTextCursor next(cursor.document());
    next.setPosition(textAfter ? cursor.position() + 1 : cursor.position());
    const QTextCharFormat behind = textAfter ? next.charFormat() : QTextCharFormat();
    const QTextBlockFormat onlyFormat = pasted->begin().blockFormat();
    // De una página, también un título; y una línea de código, que pasa a ser código en línea.
    const bool isText =
        piece.copied     ? !onlyFormat.boolProperty(mdhtml::BlockProperty)
        : piece.ownBlock ? !isStructure(pasted->begin(), 0)
                         : onlyFormat.headingLevel() > 0 || mdcodeblock::isCode(onlyFormat)
                               || !isStructure(pasted->begin(), 0);
    if (oneBlock && isText && !piece.breakBefore && !piece.breakAfter && (textBefore || textAfter)) {
        // Al guardar se vuelven a escapar los signos que lo necesiten donde han quedado.
        mdescape::clearMarks(pasted);
        insertRuns(cursor, pasted->begin(), pasted->begin(), behind);
        cursor.endEditBlock();
        return;
    }

    Place place;
    place.quotes = quoteLevel(targetFormat);
    place.path = targetFormat.stringProperty(mdquote::PathProperty)
                     .split(QLatin1Char(','), Qt::SkipEmptyParts);
    place.background = mdtypography::tint(targetFormat);
    place.depth = targetList ? targetList->format().indent() : targetFormat.indent();
    place.empty = !textBefore && !textAfter;
    // Un elemento no puede empezar por una cita, un código o una regla: se queda vacío y eso va dentro.
    const bool quoted = quoteLevel(onlyFormat) > place.quotes;
    const bool goesInside =
        targetList && !textBefore && (quoted || isLiteral(pasted->begin()) || isRule(onlyFormat));
    place.siblings = targetList && pasted->begin().textList() && !quoted;
    if (place.siblings)
        --place.depth;
    // Sin un elemento encima del que colgar, no está dentro de ninguno.
    const QTextBlock above = target.previous();
    place.depth = qMin(place.depth, (targetList && !place.siblings ? 1 : 0)
                                        + (!above.isValid() ? 0
                                           : above.textList() ? above.textList()->format().indent()
                                                              : above.blockFormat().indent()));
    // Una lista que no tiene más que ese elemento vacío es la que se pega.
    const bool replacesList = place.siblings && place.empty && targetList->count() == 1;
    moveInto(pasted, place);
    mdtypography::apply(pasted);
    mdtypography::frameTables(pasted, QGuiApplication::palette().color(QPalette::Mid));

    // Lo de detrás, en su propio párrafo; si lo último pegado es texto, al final se le une.
    const bool splits = textAfter || piece.breakAfter;
    if (splits) {
        cursor.insertBlock();
        // Detrás de un título entero va un párrafo, no otro título vacío. De un bloque de HTML, lo mismo, y
        // también lo que ya era de otro párrafo.
        if (targetFormat.boolProperty(mdhtml::BlockProperty) ? !textAfter || !htmlBehind
                                                             : !textAfter && targetFormat.headingLevel() > 0) {
            QTextBlockFormat plain = targetFormat;
            plain.clearProperty(QTextFormat::HeadingLevel);
            plain.clearProperty(mdhtml::BlockProperty);
            cursor.setBlockFormat(plain);
            if (!textAfter)
                cursor.setBlockCharFormat(QTextCharFormat());
        }
        cursor.movePosition(QTextCursor::PreviousBlock);
        cursor.movePosition(QTextCursor::EndOfBlock);
    }
    // El título es su texto: lo vacío que queda delante de un código, una cita o una tabla no lo es.
    const bool startsWithTable = pasted->begin().length() == 1 && pasted->begin().next().isValid()
                                 && tableOf(pasted->begin().next());
    if ((goesInside || (startsWithTable && !textBefore)) && targetFormat.headingLevel() > 0) {
        mdheading::setLevel(cursor.block(), 0);
        cursor.setBlockCharFormat(QTextCharFormat());
    }

    const QTextBlock first = pasted->begin();
    const bool separate =
        textBefore
        && (piece.breakBefore
            || (isStructure(first, place.quotes) && (piece.wholeStart || isLiteral(first))));
    QHash<QTextList *, QTextList *> lists;
    bool reuse = !separate && !goesInside;  // ¿se escribe en el párrafo en el que está el cursor?
    bool spare = reuse;  // ¿sobra ese párrafo si lo que sigue es una tabla?
    for (QTextBlock b = first; b.isValid(); b = b.next()) {
        if (QTextTable *table = tableOf(b)) {
            QTextCursor whole(pasted);
            whole.setPosition(table->firstPosition() - 1);
            whole.setPosition(table->lastPosition() + 1, QTextCursor::KeepAnchor);
            // El párrafo vacío en el que se pega, o el que Qt pone delante de una tabla, sobra, salvo que
            // sea lo único que hay delante.
            const QTextBlock above = cursor.block().previous();
            if (spare && cursor.block().text().isEmpty() && above.isValid() && !tableOf(above)) {
                // Si el de encima tampoco tiene texto (una regla), Qt se quedaría con el formato de este.
                const QTextBlockFormat format = above.blockFormat();
                const QTextCharFormat charFormat = above.charFormat();
                cursor.deletePreviousChar();
                cursor.setBlockFormat(format);
                cursor.setBlockCharFormat(charFormat);
            }
            cursor.insertFragment(whole.selection());
            b = pasted->findBlock(table->lastPosition());
            reuse = cursor.block().text().isEmpty();
            spare = reuse;
            continue;
        }
        QTextList *list = b.textList();
        const bool joins = reuse && b == first
                           && (textBefore || ((targetList || targetFormat.headingLevel() > 0)
                                              && !isStructure(b, place.quotes)));
        QTextBlockFormat format = b.blockFormat();
        format.setObjectIndex(-1);
        // La línea en blanco de delante es del sitio, no de quien lo ocupa.
        if (b == first && !goesInside && targetFormat.boolProperty(mdlistprefix::LooseProperty))
            format.setProperty(mdlistprefix::LooseProperty, true);
        if (targetFormat.hasProperty(QTextFormat::LineHeight))
            format.setLineHeight(targetFormat.lineHeight(), targetFormat.lineHeightType());
        // La alineación es de la columna, y al guardar se toma de sus celdas.
        if (tableOf(cursor.block()) && targetFormat.hasProperty(QTextFormat::BlockAlignment))
            format.setAlignment(targetFormat.alignment());
        if (!reuse) {
            cursor.insertBlock(format, b.charFormat());
        } else if (!joins) {
            if (b == first && targetList && !replacesList) {
                // Sigue siendo el elemento que era, con otra cosa dentro.
                format.setIndent(0);
                if (list && targetFormat.hasProperty(QTextFormat::BlockMarker) && !format.hasProperty(QTextFormat::BlockMarker))
                    format.setMarker(QTextBlockFormat::MarkerType::NoMarker);
                format.setObjectIndex(targetList->objectIndex());
            }
            cursor.setBlockFormat(format);
            cursor.setBlockCharFormat(b.charFormat());
        }
        if (list && !(reuse && b == first && targetList && !replacesList)) {
            QTextList *&to = lists[list];
            if (!to && place.siblings && !replacesList && list->format().indent() == targetList->format().indent()
                && isOrdered(list) == isOrdered(targetList))
                to = targetList;
            if (to)
                to->add(cursor.block());
            else
                to = cursor.createList(list->format());
        } else if (list) {
            lists.insert(list, targetList);
        }
        insertRuns(cursor, b, joins ? b : QTextBlock(), b == pasted->lastBlock() ? behind : QTextCharFormat());
        reuse = false;
        spare = !isStructure(b, quoteLevel(b.blockFormat()));
    }

    if (splits) {
        const bool stays = piece.breakAfter
                           || (piece.wholeEnd && isStructure(pasted->lastBlock(), place.quotes))
                           || targetFormat.headingLevel() > 0;  // lo de detrás sigue siendo un título
        const int end = cursor.position();
        if (stays) {
            if (piece.breakAfter)
                cursor.movePosition(QTextCursor::NextBlock);
        } else {
            cursor.deleteChar();
            cursor.setPosition(end);
        }
    }
    cursor.endEditBlock();
}

namespace {

using Runs = QList<QPair<QString, QTextCharFormat>>;

// El texto de `block` entre dos posiciones del documento.
Runs runsIn(const QTextBlock &block, int from, int to)
{
    Runs runs;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const int start = qMax(from, fragment.position());
        const int end = qMin(to, fragment.position() + fragment.length());
        if (start < end)
            runs.append({fragment.text().mid(start - fragment.position(), end - start), fragment.charFormat()});
    }
    return runs;
}

// Los bloques enteros de `first` a `last`; del primero, el texto desde `from`.
QList<Cut::Block> blocksBetween(const QTextBlock &first, const QTextBlock &last, int from)
{
    QList<Cut::Block> blocks;
    QHash<const QTextList *, int> lists;
    const QTextTable *outer = tableOf(first);
    for (QTextBlock b = first; b.isValid() && b.position() <= last.position(); b = b.next()) {
        Cut::Block block;
        if (const QTextTable *table = tableOf(b); table != outer) {
            QTextCursor whole(b);
            whole.setPosition(table->firstPosition() - 1);
            whole.setPosition(table->lastPosition() + 1, QTextCursor::KeepAnchor);
            block.table = whole.selection();
            blocks << block;
            b = b.document()->findBlock(table->lastPosition());
            continue;
        }
        block.format = b.blockFormat();
        block.charFormat = b.charFormat();
        if (QTextList *list = b.textList()) {
            block.list = list;
            block.listFormat = list->format();
            if (!lists.contains(list))
                lists.insert(list, int(lists.size()));
            block.listId = lists.value(list);
        }
        block.runs = runsIn(b, b == first ? from : b.position(), b.position() + b.length());
        blocks << block;
    }
    return blocks;
}

// Escribe `blocks` en el cursor, que está al final de su bloque; el primero es ese.
void writeBlocks(QTextCursor &cursor, const QList<Cut::Block> &blocks)
{
    QHash<int, QPointer<QTextList>> lists;
    bool ready = true;  // ¿está ya el bloque en el que se escribe?
    for (const Cut::Block &block : blocks) {
        if (!block.table.isEmpty()) {
            cursor.insertFragment(block.table);
            ready = true;
            continue;
        }
        QTextBlockFormat format = block.format;
        QTextList *list = block.list ? block.list.data() : lists.value(block.listId).data();
        format.setObjectIndex(list ? list->objectIndex() : -1);
        if (!ready)
            cursor.insertBlock(format, block.charFormat);
        else if (cursor.blockFormat() != format)
            cursor.setBlockFormat(format);
        if (ready && cursor.block().charFormat() != block.charFormat)
            cursor.setBlockCharFormat(block.charFormat);
        if (block.listId >= 0 && !list)
            lists.insert(block.listId, cursor.createList(block.listFormat));
        for (const auto &[text, charFormat] : block.runs)
            cursor.insertText(text, charFormat);
        ready = false;
    }
}

}  // namespace

Cut cutOf(const QTextCursor &selection)
{
    Cut cut;
    if (!selection.hasSelection())
        return cut;
    const QTextDocument *doc = selection.document();
    cut.start = selection.selectionStart();
    const int end = selection.selectionEnd();
    if (selection.hasComplexSelection()) {
        const QTextTable *table = selection.currentTable();
        int row = 0;
        int rows = 0;
        int column = 0;
        int columns = 0;
        selection.selectedTableCells(&row, &rows, &column, &columns);
        for (int r = row; table && r < row + rows; ++r)
            for (int c = column; c < column + columns; ++c) {
                const QTextTableCell cell = table->cellAt(r, c);
                const int first = cell.firstPosition();
                const int last = cell.lastPosition();
                if (cell.row() != r || cell.column() != c || first == last)
                    continue;
                cut.cells.append({r, c, blocksBetween(doc->findBlock(first), doc->findBlock(last), first)});
                cut.length += last - first;
            }
        cut.valid = !cut.cells.isEmpty();
        if (table && cut.valid) {
            const QTextTableCell last = table->cellAt(selection);
            cut.table = selection.currentTable();
            cut.places = {{row, column}, {last.row(), last.column()}};
        }
        return cut;
    }
    const QTextBlock first = doc->findBlock(cut.start);
    const QTextBlock last = doc->findBlock(end);
    const QTextTable *table = tableOf(first);
    if (tableOf(last) != table || (table && table->cellAt(cut.start) != table->cellAt(end)))
        return cut;
    cut.valid = true;
    cut.length = end - cut.start;
    cut.partial = first == last;
    if (cut.partial) {
        Cut::Block block;
        block.runs = runsIn(first, cut.start, end);
        cut.blocks << block;
    } else {
        cut.blocks = blocksBetween(first, last, cut.start);
    }
    return cut;
}

void restore(QTextCursor &cursor, const Cut &cut)
{
    cursor.beginEditBlock();
    if (cut.partial) {
        for (const auto &[text, format] : cut.blocks.constFirst().runs)
            cursor.insertText(text, format);
    } else if (cut.cells.isEmpty()) {
        cursor.setPosition(cut.start);
        // Lo de detrás del corte también: al unirse a lo de delante tomó su formato.
        const int behind = cursor.block().position() + cursor.block().length() - 1 - cut.start;
        cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
        writeBlocks(cursor, cut.blocks);
        cursor.setPosition(cursor.position() - behind);
    } else if (QTextTable *table = cursor.currentTable()) {
        for (const Cut::Cell &old : cut.cells) {
            cursor = table->cellAt(old.row, old.column).firstCursorPosition();
            writeBlocks(cursor, old.blocks);
        }
    }
    cursor.endEditBlock();
}

bool isWhereCut(const QTextCursor &cursor, const Cut &cut)
{
    if (cut.cells.isEmpty())
        return cursor.position() == cut.start;
    const QTextTable *table = cursor.currentTable();
    if (!table || table != cut.table)
        return false;
    const QTextTableCell cell = table->cellAt(cursor);
    return cut.places.contains(qMakePair(cell.row(), cell.column()));
}

QPair<QString, QByteArray> contentOf(const QMimeData *data)
{
    return data ? qMakePair(data->text(), data->data(mimeType())) : QPair<QString, QByteArray>();
}

}  // namespace mdclip
