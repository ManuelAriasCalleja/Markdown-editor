/// \file
/// \brief Implementación de los prefijos de los bloques de una lista.

#include "listprefix.h"

#include <QHash>
#include <QMap>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>

#include <functional>

#include "codeblock.h"
#include "fencescan.h"
#include "quotes.h"
#include "sentinels.h"
#include "signs.h"
#include "tableedit.h"

namespace mdlistprefix {

namespace {

constexpr QChar kTag = mdsentinel::kListBlock;
const QString kLooseMark =
    mdsentinel::kCodeOpen + QStringLiteral("b") + mdsentinel::kCodeClose;

// Lo que ha puesto el escritor delante: citas y espacios.
qsizetype writtenPrefix(const QString &line)
{
    qsizetype i = 0;
    while (i < line.size() && (line.at(i) == QLatin1Char(' ') || line.at(i) == QLatin1Char('>')))
        ++i;
    return i;
}

QString quoteMarks(int count)
{
    return QStringLiteral("> ").repeated(count);
}

Block blockOf(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    Block out;
    out.quotes = format.intProperty(QTextFormat::BlockQuoteLevel);
    if (const QTextList *list = block.textList()) {
        out.item = true;
        out.level = qMax(1, list->format().indent());
        if (format.marker() == QTextBlockFormat::MarkerType::Checked)
            out.checkbox = QStringLiteral("[x] ");
        else if (format.marker() == QTextBlockFormat::MarkerType::Unchecked)
            out.checkbox = QStringLiteral("[ ] ");
    } else {
        out.level = format.indent();
    }
    return out;
}

}  // namespace

QString withoutPrefix(const QString &line, int quotes)
{
    qsizetype i = 0;
    for (; i < line.size(); ++i) {
        if (line.at(i) == QLatin1Char('>') ? --quotes < 0 : line.at(i) != QLatin1Char(' '))
            break;
    }
    return line.mid(i);
}

bool isEmptyItem(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("^ *(?:[-*+]|\\d{1,9}[.)]) *$"));
    return re.match(QString(text).remove(kLooseMark)).hasMatch();
}

Blocks insert(QTextDocument *clone)
{
    Blocks blocks;
    if (!clone)
        return blocks;
    QTextCursor c(clone);
    QTextBlockFormat previous;
    bool closed = false;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        Block block = blockOf(b);
        block.closed = closed;
        const QTextTable *table = QTextCursor(b).currentTable();
        if (table && mdtable::listLevel(table) > 0) {
            if (b.position() == table->firstPosition()) {
                block.item = false;
                block.level = mdtable::listLevel(table);
                block.quotes = table->format().intProperty(TableQuotesProperty);
                block.closed = closed;
                closed = false;
                for (int row = 0; row < table->rows(); ++row) {
                    table->cellAt(row, 0).firstCursorPosition().insertText(
                        kTag + QString::number(blocks.texts.size()) + kTag, QTextCharFormat());
                    blocks.texts << block;
                    block.closed = false;
                }
            }
            previous = format;
            continue;
        }
        const bool written = b.length() > 1 && b.text() != QString(mdsentinel::kBlockSeparator);
        if (table || (block.level < 1 && (written || format.hasProperty(QTextFormat::BlockCodeLanguage)
                                          || format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))))
            closed = true;
        if (format.hasProperty(QTextFormat::BlockCodeFence)) {
            if (!mdcodeblock::sameFence(previous, format)) {
                blocks.fences << block;
                closed = block.level < 1;
            }
        } else if (!format.hasProperty(QTextFormat::BlockCodeLanguage) && !table) {
            if (block.level > 0) {
                closed = false;
                c.setPosition(b.position() + b.length() - 1);
                c.insertText(kTag + QString::number(blocks.texts.size()) + kTag,
                             QTextCharFormat());
                blocks.texts << block;
            }
        }
        previous = format;
    }
    return blocks;
}

Writer::Writer(const Blocks &blocks)
    : m_blocks(blocks)
    , m_levels{Level()}
{
}

QString Writer::prefixInside(const Block &block)
{
    if (block.closed)
        m_levels.resize(1);
    const int parent = block.item ? block.level - 1 : block.level;
    while (m_levels.size() > 1 && m_levels.last().level > parent)
        m_levels.removeLast();
    const Level &level = m_levels.last();
    m_joined = m_emptyItem && block.item && level.level > 0 && level.quotes == block.quotes;
    m_emptyItem = false;
    if (block.quotes >= level.quotes)
        return level.prefix + quoteMarks(block.quotes - level.quotes);
    return quoteMarks(block.quotes);  // fuera de la cita en la que está la lista
}

static const QRegularExpression &tagRe()
{
    static const QRegularExpression re(QStringLiteral("[\\x{FDEF}]([0-9]+)[\\x{FDEF}]"));
    return re;
}

QString Writer::row(const QString &line)
{
    m_joined = false;
    static const QRegularExpression ruleRe(QStringLiteral("^\\|(?=.*-)[-:| ]+$"));
    const QRegularExpressionMatch tag = tagRe().match(line);
    const bool below = !tag.hasMatch() && m_inTable && ruleRe.match(line).hasMatch();
    m_inTable = tag.hasMatch() || below;
    if (!tag.hasMatch())
        return below ? m_rowPrefix + line : line;
    m_rowPrefix = prefixInside(m_blocks.texts.value(tag.capturedView(1).toLongLong()));
    return m_rowPrefix + QString(line).remove(tag.capturedStart(), tag.capturedLength());
}

QStringList Writer::text(const QStringList &lines)
{
    m_joined = false;
    m_inTable = false;
    static const QRegularExpression markerRe(QStringLiteral("^((?:[-*+]|[0-9]+[.)]) *)(\\[[ xX]\\](?: +|$))?"));
    QStringList out = lines;
    qsizetype index = -1;
    for (QString &line : out) {
        const QRegularExpressionMatch tag = tagRe().match(line);
        if (!tag.hasMatch())
            continue;
        index = tag.capturedView(1).toLongLong();
        line.remove(tag.capturedStart(), tag.capturedLength());
        break;
    }
    if (index < 0 || index >= m_blocks.texts.size())
        return lines;
    const Block &block = m_blocks.texts.at(index);

    QString prefix = prefixInside(block);
    QString first = out.first().mid(writtenPrefix(out.first()));
    if (block.item) {
        const QRegularExpressionMatch marker = markerRe.match(first);
        // Lo de dentro se alinea con el texto; la casilla es ya parte de él.
        const QString mark = marker.captured(1);
        const QString content = block.checkbox + first.mid(marker.capturedLength());
        m_emptyItem = QString(content).remove(kLooseMark).trimmed()
                      == QString(2, mdsentinel::kWordGap);
        first = mark + content;
        m_levels << Level{prefix + QString(mark.size(), QLatin1Char(' ')), block.quotes, block.level};
    }
    out.first() = prefix + first;
    if (block.item)
        prefix = m_levels.last().prefix;
    for (qsizetype i = 1; i < out.size(); ++i)
        out[i] = prefix + withoutPrefix(out.at(i), block.quotes);
    return out;
}

QStringList Writer::fence(const QStringList &lines)
{
    m_joined = false;
    m_inTable = false;
    if (m_nextFence >= m_blocks.fences.size())
        return lines;
    const Block &block = m_blocks.fences.at(m_nextFence++);
    if (block.level < 1) {
        // Tras un párrafo de una lista, Qt le deja a la valla la sangría de este, y al código no.
        QStringList out = lines;
        if (block.quotes == 0) {
            out.first() = out.first().mid(writtenPrefix(out.first()));
            out.last() = out.last().mid(writtenPrefix(out.last()));
        }
        return out;
    }
    // En el código los espacios de delante son suyos: solo se quitan los que lleva la valla.
    const qsizetype written = writtenPrefix(lines.first());
    const QString prefix = prefixInside(block);
    QStringList out;
    out.reserve(lines.size());
    for (const QString &line : lines) {
        const QString code = line.mid(qMin(written, writtenPrefix(line)));
        out << (code.isEmpty() ? mdfence::blankLine(prefix) : prefix + code);
    }
    return out;
}

void trimItems(QTextDocument *clone)
{
    for (QTextBlock b = clone ? clone->begin() : QTextBlock(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (format.nonBreakableLines() || format.hasProperty(QTextFormat::BlockCodeFence)
            || format.hasProperty(QTextFormat::BlockCodeLanguage) || QTextCursor(b).currentTable())
            continue;
        const QString text = b.text();
        qsizetype blanks = 0;
        while (blanks < text.size()
               && (text.at(blanks) == QLatin1Char(' ') || text.at(blanks) == QLatin1Char('\t')))
            ++blanks;
        QTextCursor c(b);
        c.setPosition(b.position() + 1 - int(b.length() < 2));
        if (blanks == 0 || c.charFormat().fontFixedPitch())
            continue;
        // El texto de un enlace puede ser un espacio.
        for (auto it = b.begin(); !it.atEnd(); ++it)
            if (it.fragment().charFormat().isAnchor()) {
                blanks = qMin<qsizetype>(blanks, it.fragment().position() - b.position());
                break;
            }
        c.setPosition(b.position());
        c.setPosition(b.position() + int(blanks), QTextCursor::KeepAnchor);
        c.removeSelectedText();
    }
}

QString protectLoose(const QString &markdown)
{
    // 1: la sangría · 2: la viñeta · 3: la casilla
    static const QRegularExpression itemRe(
        QStringLiteral("^([ \\t]*)((?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}+)(\\[[ xX]\\] +)?(?=\\S)"));
    // Lo que tiene que ir lo primero en su línea para ser lo que es.
    static const QRegularExpression startRe(
        QStringLiteral("^(?:#{1,6}(?: |$)|>|```|~~~|(?:[-*+]|\\d{1,9}[.)])(?: |$)|(?:[-*_] *){3,}$)"));
    static const QRegularExpression ruleRe(QStringLiteral("^ {0,3}(?:(?:- *){3,}|(?:\\* *){3,})$"));
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    QList<qsizetype> items;  // dónde empieza el contenido de cada elemento abierto
    int quotes = 0;
    bool blank = false;
    bool fence = false;  // lo de antes es el cierre de un bloque de código
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString &line = lines[i];
        const mdfence::Tracker::Line kind = places.at(i).kind;
        const bool text = kind == mdfence::Tracker::Line::Text && !code.at(i);
        // Las `>` de más de un código son suyas: no es una línea en blanco, ni otra cita.
        const qsizetype prefix = mdfence::quotePrefixLen(line, text ? -1 : places.at(i).quotes);
        const QString body = line.mid(prefix);
        if (body.trimmed().isEmpty()) {
            blank = true;
            continue;
        }
        const int level = int(QStringView{line}.left(prefix).count(QLatin1Char('>')));
        if (level != quotes)
            items.clear();
        quotes = level;
        const bool afterBlank = blank;
        blank = false;
        const bool afterFence = fence;
        fence = kind == mdfence::Tracker::Line::Closes;
        qsizetype blanks = 0;
        while (blanks < body.size() && (body.at(blanks) == QLatin1Char(' ') || body.at(blanks) == QLatin1Char('\t')))
            ++blanks;
        const qsizetype indent = mdfence::columnsOf(line, prefix, prefix + blanks);
        const QRegularExpressionMatch m = itemRe.match(body);
        const bool rule = ruleRe.match(body).hasMatch();
        const bool item = text && m.hasMatch() && !places.at(i).startsCode && !rule;
        bool sibling = false;
        while (!items.isEmpty() && indent < items.last() && (item || rule || afterBlank)) {
            items.removeLast();
            sibling = true;
        }
        if (!item)
            continue;
        items << mdfence::columnsOf(line, prefix, prefix + m.capturedEnd(2));
        // `- [x](u)` no es una tarea, y Qt se quedaría con el corchete.
        static const QRegularExpression notTaskRe(QStringLiteral("^\\[[ xX]\\](?=[(\\[])(?!\\[\\])"));
        if (!m.hasCaptured(3) && notTaskRe.match(body.mid(m.capturedEnd())).hasMatch())
            line.insert(prefix + m.capturedEnd() + 1, mdsigns::kNothing);
        // Una casilla sola en su línea tiene el texto en la siguiente. Con la señal delante no sería una
        // casilla, y sin un espacio detrás Qt no siempre la ve.
        static const QRegularExpression loneBoxRe(QStringLiteral("^\\[[ xX]\\][ \\t]*$"));
        qsizetype start = prefix + m.capturedEnd();
        if (!m.hasCaptured(3) && loneBoxRe.match(body.mid(m.capturedEnd())).hasMatch()) {
            line = line.left(start + 3) + QLatin1Char(' ');
            start = line.size();
        }
        if ((sibling || afterFence) && afterBlank && !startRe.match(body.mid(m.capturedEnd())).hasMatch())
            line.insert(start, mdsigns::kLooseItem);
    }
    return lines.join(QLatin1Char('\n'));
}

void renderLoose(QTextDocument *doc)
{
    if (!doc)
        return;
    for (QTextCursor c = mdsigns::find(doc, mdsigns::kLooseItem); !c.isNull();
         c = mdsigns::find(doc, mdsigns::kLooseItem, c)) {
        c.removeSelectedText();
        if (!c.block().textList())
            continue;
        // El salto de línea que sigue a una casilla sola en la suya.
        if (c.atBlockStart() && doc->characterAt(c.position()) == QLatin1Char(' '))
            c.deleteChar();
        QTextBlockFormat format;
        format.setProperty(LooseProperty, true);
        c.mergeBlockFormat(format);
    }
}

namespace {

// Lo que va detrás del número. Sin la propiedad, Qt pone un punto, pero `numberSuffix` no lo dice.
QString suffixOf(const QTextListFormat &format)
{
    return format.hasProperty(QTextFormat::ListNumberSuffix) ? format.numberSuffix() : QStringLiteral(".");
}

// ¿Se escribirían dos listas con el mismo signo? Pegadas, al leerlas serían una sola.
bool sameSign(const QTextListFormat &a, const QTextListFormat &b)
{
    return a.style() == b.style()
           && (a.style() != QTextListFormat::ListDecimal || suffixOf(a) == suffixOf(b));
}

// El mismo tipo de lista con otro signo: `*` en vez de `-`, `1)` en vez de `1.`.
QTextListFormat withOtherSign(QTextListFormat format)
{
    if (format.style() == QTextListFormat::ListDecimal)
        format.setNumberSuffix(suffixOf(format) == QLatin1String(")") ? QStringLiteral(".") : QStringLiteral(")"));
    else
        format.setStyle(format.style() == QTextListFormat::ListDisc ? QTextListFormat::ListCircle
                                                                    : QTextListFormat::ListDisc);
    return format;
}

int numberOf(const QTextBlock &item)
{
    const QTextList *list = item.textList();
    return list->itemText(item).chopped(suffixOf(list->format()).size()).toInt();
}

// Pasa a `visit` cada elemento y el que tiene delante en su mismo nivel, si no hay nada entre los dos. El
// nivel es el que tendrán escritos: una sublista que se ha quedado sin su elemento va al de la de fuera.
void forEachSiblings(QTextDocument *doc, const std::function<void(const QTextBlock &, const QTextBlock &)> &visit)
{
    QMap<int, QTextBlock> open;  // el último elemento de cada nivel
    const auto close = [&open](int level) {
        open.erase(open.upperBound(level), open.end());
    };
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (const QTextTable *table = QTextCursor(b).currentTable()) {
            close(mdtable::listLevel(table));
            continue;
        }
        const QTextList *list = b.textList();
        if (!list) {
            // Un párrafo vacío no se escribe: no separa nada.
            if (b.length() > 1 || format.headingLevel() > 0
                || format.hasProperty(QTextFormat::BlockCodeLanguage)
                || format.hasProperty(QTextFormat::BlockCodeFence)
                || format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
                close(format.indent());
            continue;
        }
        const int level = list->format().indent();
        // Los de una cita que ya ha acabado no cuentan: lo que haya detrás se escribe fuera de ella.
        const int quotes = blockOf(b).quotes;
        open.removeIf([&](const QMap<int, QTextBlock>::iterator &it) {
            return blockOf(it.value()).quotes > quotes
                   || mdquote::splitLevel(it.value().blockFormat(), format) >= 0;
        });
        const QTextBlock before = open.lowerBound(level) == open.end() ? QTextBlock() : *open.lowerBound(level);
        close(level);
        open.insert(level, b);
        if (before.isValid() && blockOf(before).quotes == quotes)
            visit(before, b);
    }
}

}  // namespace

void separateLists(QTextDocument *doc, bool always)
{
    if (!doc)
        return;
    QHash<const QTextList *, QTextListFormat> formats;  // el que tenían las que se han cambiado
    forEachSiblings(doc, [&](const QTextBlock &before, const QTextBlock &b) {
        QTextList *list = b.textList();
        const QTextList *other = before.textList();
        const QTextListFormat own = list->format();
        if (other == list || !sameSign(other->format(), own))
            return;
        // En el documento se distinguen por el nivel: solo se confunden al escribirlas.
        if (always && other->format().indent() != own.indent())
            return;
        const bool restarts = own.style() == QTextListFormat::ListDecimal
                              && numberOf(b) != numberOf(before) + 1;
        // Si ya se distinguían, lo que se ha cambiado es la de antes.
        if (!always && !restarts && sameSign(formats.value(other, other->format()), own))
            return;
        if (!always && list->itemNumber(b) > 0) {
            // Los de antes ya están escritos con el signo que tenían: solo cambia de aquí en adelante.
            QTextListFormat rest = own;
            rest.setStart(numberOf(b));
            QList<QTextBlock> items;
            for (int i = list->itemNumber(b) + 1; i < list->count(); ++i)
                items << list->item(i);
            list = QTextCursor(b).createList(rest);
            for (const QTextBlock &item : std::as_const(items))
                list->add(item);
        }
        formats.insert(list, own);
        list->setFormat(withOtherSign(list->format()));
        QTextBlockFormat loose;
        loose.setProperty(LooseProperty, true);
        QTextCursor(b).mergeBlockFormat(loose);
    });
}

void joinLists(QTextDocument *doc, int from, int to, bool typed)
{
    const auto isNumbered = [](const QTextList *list) {
        return list->format().style() == QTextListFormat::ListDecimal;
    };
    const auto isChanged = [from, to](const QTextBlock &b) {
        return b.position() <= to && b.position() + b.length() > from;
    };
    forEachSiblings(doc, [&](const QTextBlock &before, const QTextBlock &b) {
        QTextList *list = b.textList();
        QTextList *other = before.textList();
        if (other == list || !isNumbered(list) || !isNumbered(other) || (!isChanged(before) && !isChanged(b)))
            return;
        // La que se acaba de crear no tiene signo propio: toma el de la otra.
        const bool newOne = !list->format().hasProperty(QTextFormat::ListNumberSuffix);
        const bool newOther = !other->format().hasProperty(QTextFormat::ListNumberSuffix);
        if ((!newOne && !newOther && suffixOf(list->format()) != suffixOf(other->format()))
            || numberOf(b) > numberOf(before) + 1 || list->format().indent() != other->format().indent()
            || (typed && isChanged(b) && numberOf(b) != numberOf(before) + 1))
            return;
        // A la de detrás, si ya era otra, solo se le une lo nuevo cuando seguía la cuenta: si no, al
        // deshacer la orden con la misma orden acabaría con otros números.
        if (!newOne && !isChanged(b)) {
            int added = 0;
            for (int i = other->itemNumber(before); i >= 0 && isChanged(other->item(i)); --i)
                ++added;
            if (numberOf(b) != numberOf(before) - added + 1 && !(typed && numberOf(b) == numberOf(before) + 1))
                return;
        }
        if (!newOne && newOther) {
            QTextListFormat format = other->format();
            format.setNumberSuffix(suffixOf(list->format()));
            other->setFormat(format);
        }
        QList<QTextBlock> items;
        for (int i = 0; i < list->count(); ++i)
            items << list->item(i);
        for (const QTextBlock &item : std::as_const(items))
            other->add(item);
    });
}

// ¿Sería texto del párrafo de antes, pegado a él? Un elemento sin nada, o el primero de una lista
// que no empieza en 1.
static bool needsBlankLine(const QTextBlock &item)
{
    const QTextBlock before = item.previous();
    const QTextBlockFormat format = before.blockFormat();
    if (format.headingLevel() > 0 || format.hasProperty(QTextFormat::BlockCodeLanguage)
        || format.hasProperty(QTextFormat::BlockCodeFence)
        // La casilla de una tarea sin texto es ya el texto.
        || (before.text().isEmpty() && format.marker() == QTextBlockFormat::MarkerType::NoMarker)
        || before.text().startsWith(mdsentinel::kBlockSeparator)
        || QTextCursor(before).currentTable() || blockOf(before).level >= blockOf(item).level)
        return false;
    if (item.text().isEmpty() && item.blockFormat().marker() == QTextBlockFormat::MarkerType::NoMarker)
        return true;
    const QString number = item.textList()->itemText(item);
    return !number.isEmpty() && number.at(0).isDigit() && number != QLatin1String("1.")
           && number != QLatin1String("1)");
}

// ¿Es el primero de dentro de un elemento sin texto? Con una línea en blanco debajo, ese ya habría
// acabado, y lo suyo sería código.
static bool isInEmptyItem(const QTextBlock &item)
{
    const QTextBlock before = item.previous();
    const QTextBlockFormat format = before.blockFormat();
    return before.textList() && before.text().isEmpty() && format.headingLevel() < 1
           && format.marker() == QTextBlockFormat::MarkerType::NoMarker
           && !format.hasProperty(QTextFormat::BlockCodeLanguage)
           && !format.hasProperty(QTextFormat::BlockCodeFence)
           && blockOf(before).level < blockOf(item).level;
}

void markLoose(QTextDocument *clone)
{
    if (!clone)
        return;
    // De atrás adelante: la marca de uno no tiene que hacerle pasar por lleno al mirar el siguiente.
    for (QTextBlock b = clone->lastBlock(); b.isValid(); b = b.previous())
        if (b.textList() && b.previous().isValid()
            && !b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            && !isInEmptyItem(b) && (b.blockFormat().boolProperty(LooseProperty) || needsBlankLine(b)))
            QTextCursor(b).insertText(kLooseMark, QTextCharFormat());
}

QString restoreLoose(const QString &markdown)
{
    if (!markdown.contains(kLooseMark))
        return markdown;
    const auto isBlank = [](const QString &line) {
        return QStringView{line}.mid(writtenPrefix(line)).trimmed().isEmpty();
    };
    QStringList out;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    for (QString line : lines) {
        if (line.contains(kLooseMark)) {
            line.remove(kLooseMark);
            static const QRegularExpression emptyRe(QStringLiteral("^([ >]*(?:[-*+]|\\d+[.)])) +$"));
            line.replace(emptyRe, QStringLiteral("\\1"));
            const QString prefix = line.left(writtenPrefix(line));
            if (!out.isEmpty() && !isBlank(out.last()))
                out << prefix.left(prefix.lastIndexOf(QLatin1Char('>')) + 1);
        }
        out << line;
    }
    return out.join(QLatin1Char('\n'));
}

}  // namespace mdlistprefix
