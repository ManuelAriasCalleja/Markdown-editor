/// \file
/// \brief Implementación de la localización e identidad de los bloques de código.

#include "codeblock.h"

#include <QMap>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>

#include <atomic>
#include <limits>

#include "blockseparators.h"
#include "codespanfix.h"
#include "fencescan.h"
#include "listprefix.h"
#include "mathblocks.h"
#include "quotes.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "signs.h"
#include "tableedit.h"

namespace mdcodeblock {

namespace {
bool isFence(const QTextBlock &b)
{
    return b.isValid() && b.blockFormat().hasProperty(QTextFormat::BlockCodeFence);
}

// La marca tal como la deja Qt en el lenguaje del bloque: lo lee como Latin-1, así que los
// tres bytes de su UTF-8 llegan como tres caracteres.
const QString &markInLanguage()
{
    static const QString mark =
        QString::fromLatin1(QString(mdsentinel::kFenceStart).toUtf8());
    return mark;
}
// Lo que lleva la valla detrás del lenguaje, donde Qt solo lee una palabra: en hexadecimal y detrás
// de otra marca.
const QString &infoMarkInLanguage()
{
    static const QString mark =
        QString::fromLatin1(QString(mdsentinel::kFenceWidth).toUtf8());
    return mark;
}

// Un tabulador del código, Qt lo cambia por espacios. En los que sangran la valla no se toca nada.
void protectTabs(QString &line, qsizetype from)
{
    if (!line.contains(QLatin1Char('\t')))
        return;
    QString out = line.left(from);
    for (qsizetype i = from; i < line.size(); ++i) {
        if (line.at(i) == QLatin1Char('\t'))
            mdsigns::append(out, line.at(i));
        else
            out += line.at(i);
    }
    line = out;
}

// Una línea de código sin nada, tan sangrada como `fence`, la valla que la abre o la cierra.
QString emptyCodeLine(const QString &fence)
{
    static const QRegularExpression startRe(QStringLiteral("[`~]"));
    static const QRegularExpression markerRe(QStringLiteral("[^ \\t>]"));
    return fence.left(fence.indexOf(startRe)).replace(markerRe, QStringLiteral(" "))
           + mdsentinel::kFenceLine;
}

// El cierre de `fence`, la valla que abre un bloque, en su misma columna.
QString closingLine(const QString &fence)
{
    static const QRegularExpression re(QStringLiteral("^([^`~]*)(`+|~+)"));
    static const QRegularExpression markerRe(QStringLiteral("[^ \\t>]"));
    const QRegularExpressionMatch m = re.match(fence);
    return m.captured(1).replace(markerRe, QStringLiteral(" ")) + m.captured(2);
}

bool isCode(const QTextBlock &b)
{
    return mdcodeblock::isCode(b.blockFormat());
}

// Un salto de Mayús+Intro (U+2028) en el código es una línea más, con su prefijo como las otras.
void splitLines(QTextDocument *clone)
{
    QTextCursor c(clone);
    for (QTextBlock b = clone->lastBlock(); b.isValid();) {
        const QTextBlock previous = b.previous();
        const QString text = isCode(b) ? b.text() : QString();
        const int start = b.position();
        for (qsizetype at = text.lastIndexOf(QChar::LineSeparator); at >= 0;
             at = at > 0 ? text.lastIndexOf(QChar::LineSeparator, at - 1) : -1) {
            c.setPosition(start + int(at));
            c.setPosition(start + int(at) + 1, QTextCursor::KeepAnchor);
            c.insertBlock();
        }
        b = previous;
    }
}

// Qt escribe el código trozo a trozo: con las marcas del formato que tuviera el texto que se le ha
// unido y, en una lista, con la sangría repetida delante de cada uno. De una imagen queda su código.
void plainCode(QTextDocument *clone)
{
    struct Piece {
        int start;
        int end;
        QString image;
    };
    QList<Piece> pieces;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (!isCode(b))
            continue;
        if (b.blockFormat().headingLevel() > 0) {
            QTextBlockFormat text;
            text.setHeadingLevel(0);
            QTextCursor(b).mergeBlockFormat(text);
        }
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            const QTextCharFormat format = f.charFormat();
            QString image;
            if (format.isImageFormat())
                image = QStringLiteral("![%1](%2)")
                            .arg(format.stringProperty(QTextFormat::ImageAltText),
                                 format.stringProperty(QTextFormat::ImageName))
                            .repeated(f.length());
            pieces << Piece{f.position(), f.position() + f.length(), image};
        }
    }
    QTextCursor c(clone);
    c.beginEditBlock();
    for (qsizetype i = pieces.size() - 1; i >= 0; --i) {
        const Piece &piece = pieces.at(i);
        c.setPosition(piece.start);
        c.setPosition(piece.end, QTextCursor::KeepAnchor);
        if (piece.image.isEmpty())
            c.setCharFormat(QTextCharFormat());
        else
            c.insertText(piece.image, QTextCharFormat());
    }
    c.endEditBlock();
}

// ¿Va `code` justo detrás de una lista? Su sangría sería la del elemento, y el código, texto. El
// elemento puede acabar en una cita o en una tabla.
bool followsItem(const QTextBlock &code)
{
    int indent = std::numeric_limits<int>::max();  // la menor de esas citas
    for (QTextBlock before = code.previous(); before.isValid(); before = before.previous()) {
        const QTextBlockFormat format = before.blockFormat();
        const QTextList *list = before.textList();
        if (const QTextTable *table = QTextCursor(before).currentTable()) {
            const int item = mdtable::listLevel(table);
            if (table->format().intProperty(mdlistprefix::TableQuotesProperty) == 0)
                return item > 0 && indent > 0;
            indent = qMin(indent, item);
        } else if (before.text().isEmpty() && !list && format.indent() == 0 && !isCode(before)
                   && !format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth)) {
            continue;
        } else if (format.hasProperty(QTextFormat::BlockQuoteLevel)) {
            indent = qMin(indent, list ? list->format().indent() - 1 : format.indent());
        } else {
            const int item = list ? list->format().indent() : format.indent();
            return item > 0 && indent > 0;
        }
    }
    return false;
}

// Retroceso al principio de una línea le quita la sangría solo a ella. Manda la primera: con unas
// líneas dentro de la lista y otras fuera, la valla no se cerraba.
void evenIndent(QTextDocument *clone, const Group &group)
{
    const int indent = clone->findBlockByNumber(group.firstBlock).blockFormat().indent();
    for (int i = group.firstBlock + 1; i <= group.lastBlock; ++i) {
        const QTextBlock line = clone->findBlockByNumber(i);
        if (line.blockFormat().indent() == indent)
            continue;
        QTextBlockFormat format;
        format.setIndent(indent);
        QTextCursor(line).mergeBlockFormat(format);
    }
}

// Recorriendo los bloques en orden, dice cuáles son de una nota al pie aunque Qt los lea como código: van
// cuatro columnas dentro, en la misma cita y el mismo elemento. Con una valla dejarían de ser de ella.
class NoteBlocks
{
public:
    bool contains(const QTextBlock &block)
    {
        const QTextBlockFormat format = block.blockFormat();
        const bool code = isCode(block) && !isFence(block);
        const int indent = block.textList() ? block.textList()->format().indent() : format.indent();
        const int quotes = format.intProperty(QTextFormat::BlockQuoteLevel);
        if (code)
            return m_open && !block.textList() && indent == m_indent && quotes == m_quotes;
        static const QRegularExpression re(QStringLiteral("^\\[\\^[^\\]\\s]+\\]:"));
        m_open = re.match(block.text()).hasMatch();
        m_indent = indent;
        m_quotes = quotes;
        return false;
    }

private:
    bool m_open = false;
    int m_indent = 0;
    int m_quotes = 0;
};

// El código sangrado de una lista, Qt lo escribe como código en línea, y al reabrir se unía al
// elemento siguiente; el de una cita, como un párrafo. Con una valla es lo mismo y se lee bien.
void fenceIndentedCode(QTextDocument *clone)
{
    int id = 0;
    NoteBlocks notes;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (notes.contains(b) || isFence(b) || !format.hasProperty(QTextFormat::BlockCodeLanguage)
            || (id == 0 && format.indent() == 0 && !b.textList()
                && !format.hasProperty(QTextFormat::BlockQuoteLevel) && !followsItem(b))) {
            id = 0;
            continue;
        }
        if (id == 0)
            id = nextFenceId();
        QTextBlockFormat change;
        change.setProperty(QTextFormat::BlockCodeFence, QStringLiteral("`"));
        change.setProperty(FenceIdProperty, id);
        change.setNonBreakableLines(true);
        QTextCursor(b).mergeBlockFormat(change);
    }
}
}  // namespace

int nextFenceId()
{
    static std::atomic<int> last{0};
    return ++last;
}

bool sameFence(const QTextBlockFormat &a, const QTextBlockFormat &b)
{
    return a.hasProperty(QTextFormat::BlockCodeFence)
           && b.hasProperty(QTextFormat::BlockCodeFence)
           && a.intProperty(FenceIdProperty) == b.intProperty(FenceIdProperty)
           && a.intProperty(QTextFormat::BlockQuoteLevel)
                  == b.intProperty(QTextFormat::BlockQuoteLevel)
           && a.stringProperty(QTextFormat::BlockCodeLanguage)
                  == b.stringProperty(QTextFormat::BlockCodeLanguage)
           && mdquote::splitLevel(a, b) < 0;
}

bool startsNextFence(const QTextBlock &block)
{
    const QTextBlock previous = block.previous();
    return isFence(block) && isFence(previous)
           && !sameFence(previous.blockFormat(), block.blockFormat());
}

QString joinContinuations(const QString &markdown)
{
    static const QRegularExpression breakRe(QStringLiteral("(?: {2,}|(?<!\\\\)(?:\\\\\\\\)*(\\\\))$"));
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<bool> continuations;
    QList<mdfence::Place> places;
    mdfence::indentedCode(lines, &continuations, &places);
    if (!continuations.contains(true))
        return markdown;
    QStringList out;
    out.reserve(lines.size());
    // Con el párrafo ya en una línea, Qt haría una tabla de esta raya: necesita tantas celdas como ella.
    static const QRegularExpression rowRe(QStringLiteral("^[ \\t>]*\\|?[ \\t]*:?-+:?[ \\t]*\\|[ \\t]*:?-[-:| \\t]*$"));
    // Dentro de un código en línea, una barra o dos espacios al final no son un salto.
    const auto spans = mdcodespan::inlineCode(markdown);
    auto span = spans.cbegin();
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); start += lines.at(i).size() + 1, ++i) {
        while (span != spans.cend() && span->end <= start)
            ++span;
        const bool inCode = span != spans.cend() && span->start < start;
        const bool row = i > 0 && continuations.at(i - 1) && places.at(i).inner == places.at(i).content
                         && !lines.at(i - 1).contains(QLatin1Char('|'))
                         && rowRe.match(lines.at(i)).hasMatch();
        if (!continuations.at(i) && !row) {
            out << lines.at(i);
            continue;
        }
        QString &above = out.last();
        // Un salto forzado va dentro de la línea: el que hay al final lo quitaría la unión.
        QString joint(QLatin1Char(' '));
        if (const QRegularExpressionMatch m = breakRe.match(above); m.hasMatch() && !inCode) {
            const bool backslash = m.hasCaptured(1);
            above.truncate(backslash ? m.capturedStart(1) : m.capturedStart());
            joint += (backslash ? mdsigns::kBreakBackslash : mdsigns::kBreakSpaces) + joint;
        }
        above += joint + lines.at(i).mid(mdfence::quotePrefixLen(lines.at(i), places.at(i).quotes)).trimmed();
        // Y el que tenga esta al final, si el párrafo sigue.
        if (lines.at(i).endsWith(QLatin1String("  ")) && i + 1 < lines.size()
            && !QStringView{lines.at(i + 1)}.mid(mdfence::quotePrefixLen(lines.at(i + 1))).trimmed().isEmpty())
            above += QLatin1String("  ");
    }
    return out.join(QLatin1Char('\n'));
}

QString protectAdjacentFences(const QString &markdown)
{
    // El lenguaje es la primera palabra tras la valla (y tras las citas y viñetas que haya).
    static const QRegularExpression languageRe(
        QStringLiteral("^[\\s>*+.)\\d-]*(?:`{3,}|~{3,})[ \\t]*\\S*"));
    static const QRegularExpression itemRe(QStringLiteral("^[ \\t]*(?:[-*+]|\\d{1,9}[.)])(?:[ \\t]|$)"));
    const QStringList source = markdown.split(QLatin1Char('\n'));
    QStringList lines;
    lines.reserve(source.size());
    // En un elemento de lista sin líneas en blanco, Qt toma el código por otro elemento, y por
    // código el texto de detrás. Con una entre medias, no. Lo mismo con una cita.
    const auto quotesOf = [](const QString &line) {
        return line.left(mdfence::quotePrefixLen(line));
    };
    const auto levelOf = [](const QString &quotes) { return int(quotes.count(QLatin1Char('>'))); };
    QString quotes;  // las de la línea anterior
    const auto isText = [](const QString &line) {
        return !QStringView{line}.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty();
    };
    bool opened = false;     // la línea anterior abre un bloque
    bool closed = false;     // la línea anterior cierra un bloque
    bool afterText = false;  // la línea anterior es texto
    int marks = 0;         // cuántas lleva el último bloque: 1 y 2 se alternan
    bool adjacent = false;  // lo último que ha habido es el cierre de otro bloque
    bool changed = false;
    qsizetype opening = 0;    // la línea que abre el bloque en el que se está
    qsizetype codeLines = 0;  // cuántas lleva
    qsizetype indent = 0;     // las columnas de delante de su valla
    qsizetype surplus = 0;    // las que Qt no quitaría del código
    QString fence;            // la línea que lo abre
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(source, nullptr, &places);
    qsizetype index = -1;
    for (QString line : source) {
        ++index;
        const mdfence::Tracker::Line kind = places.at(index).kind;
        // Las `>` de más de una línea de código son del código, y las de una muy sangrada, también.
        const bool code = kind == mdfence::Tracker::Line::Code;
        const QString body = line.mid(mdfence::quotePrefixLen(
            line, code || indented.at(index) ? places.at(index).quotes : -1));
        // Un bloque sin nada dentro Qt no lo lee, lo cierre una valla o acabe con su elemento.
        if (opened && !code) {
            lines << emptyCodeLine(fence);
            changed = true;
        }
        // Uno sin cerrar acaba con su elemento, pero Qt toma por su cierre la valla que venga detrás.
        if (kind == mdfence::Tracker::Line::Opens && index > 0
            && (places.at(index - 1).kind == mdfence::LineKind::Opens
                || places.at(index - 1).kind == mdfence::LineKind::Code)) {
            lines << closingLine(fence);
            adjacent = true;
            changed = true;
        }
        opened = kind == mdfence::Tracker::Line::Opens;
        const qsizetype quoted = line.size() - body.size();
        if (opened) {
            static const QRegularExpression startRe(QStringLiteral("[`~]"));
            indent = mdfence::columnsOf(line, quoted, quoted + body.indexOf(startRe));
            fence = line;
            // En una cita, Qt toma por código los espacios de delante de la valla.
            surplus = quoted > 0 && places.at(index).inner == 0 ? indent : 0;
            if (surplus > 0) {
                line.remove(quoted, body.indexOf(startRe));
                fence = line;
                changed = true;
            }
        } else if (kind == mdfence::LineKind::Closes && surplus > 0) {
            line = line.left(quoted) + body.trimmed();
        } else if (code) {
            qsizetype from = quoted;
            while (from < line.size() && line.at(from).isSpace()
                   && mdfence::columnsOf(line, quoted, from) < indent)
                ++from;
            if (surplus > 0) {  // un tabulador puede llegar más allá
                const int more = qMax(0, int(mdfence::columnsOf(line, quoted, from) - indent));
                line.replace(quoted, from - quoted, QString(more, QLatin1Char(' ')));
                protectTabs(line, quoted + more);
                changed = true;
            } else if (mdfence::columnsOf(line, quoted, from) >= indent) {
                changed = changed || line.contains(QLatin1Char('\t'));
                protectTabs(line, from);
            }
            // Al principio del documento Qt se salta las líneas en blanco con las que empieza.
            if (codeLines == 0 && index + 1 < source.size() && body.trimmed().isEmpty()) {
                line = body.size() > indent ? line + mdsentinel::kFenceLine : emptyCodeLine(fence);
                changed = true;
            }
        } else if (indented.at(index) && places.at(index).content == 0) {  // en una lista, Qt las cuenta bien
            changed = changed || line.contains(QLatin1Char('\t'));
            qsizetype from = quoted;
            while (from < line.size() && line.at(from).isSpace()
                   && mdfence::columnsOf(line, quoted, from) < 4)
                ++from;
            protectTabs(line, from);
        }
        codeLines = opened ? 0 : codeLines + 1;
        const bool item = itemRe.match(body).hasMatch();
        const bool apart = !item && !body.isEmpty() && body.at(0).isSpace()
                           && ((kind == mdfence::Tracker::Line::Opens && afterText)
                               || (kind == mdfence::Tracker::Line::Text && closed && isText(line)));
        const int inQuotes = indented.at(index) ? places.at(index).quotes : levelOf(quotesOf(line));
        const bool quote = afterText && isText(line) && !places.at(index).afterText
                           && inQuotes > levelOf(quotes);
        if (apart || quote) {
            // Con la sangría del elemento en el que esté: sin ella, acabaría ahí.
            const int level = quote ? levelOf(quotes) : indented.at(index) ? places.at(index).quotes : -1;
            lines << mdfence::blankLine(line.left(mdfence::quotePrefixLen(line, level)));
            changed = true;
        }
        // A una línea que sigue a un párrafo le puede faltar la `>`.
        if (!places.at(index).goesOn || levelOf(quotesOf(line)) > levelOf(quotes))
            quotes = quotesOf(line);
        closed = kind == mdfence::Tracker::Line::Closes;
        afterText = kind == mdfence::Tracker::Line::Text && isText(line) && !indented.at(index);
        switch (kind) {
        case mdfence::Tracker::Line::Opens:
            {
                const qsizetype end = languageRe.match(line).capturedLength();
                const QString info = line.mid(end).trimmed();
                if (!info.isEmpty()) {
                    line = line.left(end) + mdsentinel::kFenceWidth
                           + QString::fromLatin1(info.toUtf8().toHex());
                    changed = true;
                }
            }
            marks = adjacent ? 1 + marks % 2 : 0;
            if (marks > 0) {
                line.insert(languageRe.match(line).capturedLength(),
                            QString(marks, mdsentinel::kFenceStart));
                changed = true;
            }
            adjacent = false;
            break;
        case mdfence::Tracker::Line::Closes:
            adjacent = true;
            break;
        case mdfence::Tracker::Line::Code:
            break;
        case mdfence::Tracker::Line::Text:
            if (isText(line))
                adjacent = false;
            break;
        }
        opening = opened ? lines.size() : opening;
        lines << line;
    }
    // Lo mismo si el documento se acaba nada más abrirlo.
    const bool inside = places.constLast().kind == mdfence::LineKind::Opens
                        || places.constLast().kind == mdfence::LineKind::Code;
    if (inside && (codeLines == 0 || (codeLines == 1 && lines.last().isEmpty()))) {
        lines.insert(opening + 1, emptyCodeLine(lines.at(opening)));
        changed = true;
    }
    return changed ? lines.join(QLatin1Char('\n')) : markdown;
}

void numberFences(QTextDocument *doc)
{
    if (!doc)
        return;
    int id = 0;
    // Qt lee el lenguaje como Latin-1. Uno que no lo sea al revés es que ya estaba bien.
    const auto fixed = [](const QString &language) {
        const QString text = QString::fromUtf8(language.toLatin1());
        return text.contains(QChar::ReplacementCharacter) ? language : text;
    };
    QTextBlockFormat previous;  // el de la línea anterior, con la marca todavía puesta
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (isFence(b)) {
            if (!sameFence(previous, format))
                id = nextFenceId();
            QTextBlockFormat change;
            QString language = format.stringProperty(QTextFormat::BlockCodeLanguage);
            language.remove(markInLanguage());
            if (language != format.stringProperty(QTextFormat::BlockCodeLanguage)
                || fixed(language) != language)
                change.setProperty(QTextFormat::BlockCodeLanguage, fixed(language));
            if (const qsizetype at = language.indexOf(infoMarkInLanguage()); at >= 0) {
                const QByteArray info =
                    language.mid(at + infoMarkInLanguage().size()).toLatin1();
                language.truncate(at);
                change.setProperty(QTextFormat::BlockCodeLanguage, fixed(language));
                change.setProperty(InfoProperty, QString(fixed(language) + QLatin1Char(' ')
                                                 + QString::fromUtf8(QByteArray::fromHex(info))));
            }
            change.setProperty(FenceIdProperty, id);
            QTextCursor(b).mergeBlockFormat(change);
        }
        previous = format;
    }
    // Una marca puesta en algo que al final no era un bloque de código no se queda en el texto,
    // ni la que ha hecho de contenido de uno vacío.
    static const QRegularExpression infoRe(QStringLiteral("[\\x{FDE4}]([0-9a-f]+)"));
    for (QTextCursor c = doc->find(infoRe); !c.isNull(); c = doc->find(infoRe, c)) {
        const QByteArray info = c.selectedText().mid(1).toLatin1();
        c.insertText(QLatin1Char(' ') + QString::fromUtf8(QByteArray::fromHex(info)));
    }
    for (const QChar c : {mdsentinel::kFenceStart, mdsentinel::kFenceLine}) {
        const QString mark(c);
        for (QTextCursor found = doc->find(mark); !found.isNull(); found = doc->find(mark, found))
            found.removeSelectedText();
    }
}

void markFences(QTextDocument *clone)
{
    if (!clone)
        return;
    mdmath::writeAsText(clone);
    splitLines(clone);
    plainCode(clone);
    fenceIndentedCode(clone);
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (!isFence(b) || (isFence(b.previous())
                            && sameFence(b.previous().blockFormat(), b.blockFormat())))
            continue;
        const QString mark = b.blockFormat().stringProperty(QTextFormat::BlockCodeFence);
        const Group group = groupAt(clone, b.blockNumber());
        evenIndent(clone, group);
        int longest = 0;
        for (int i = group.firstBlock; i <= group.lastBlock; ++i) {
            const QTextBlock line = clone->findBlockByNumber(i);
            const mdfence::Fence fence = mdfence::fenceOf(line.text());
            // Dentro de una lista o detrás de ella, el escritor pone dos saltos por cada línea vacía.
            if (line.length() < 2 && group.firstBlock != group.lastBlock)
                QTextCursor(line).insertText(QString(mdsentinel::kFenceLine), QTextCharFormat());
            if (!fence.ok || !mark.startsWith(fence.ch))
                continue;
            longest = qMax(longest, fence.len);
            QTextCursor(line).insertText(QString(mdsentinel::kFenceLine), QTextCharFormat());
        }
        QTextCursor end(clone->findBlockByNumber(group.lastBlock));
        end.movePosition(QTextCursor::EndOfBlock);
        // Dos, si no hay nada dentro: entonces sobra también la línea.
        const bool empty = group.firstBlock == group.lastBlock && end.block().length() < 2;
        // Una línea vacía puede tener el formato de un título o de una negrita, y Qt escribiría sus marcas.
        end.insertText(QString(empty ? 2 : 1, mdsentinel::kFenceEnd), QTextCharFormat());
        // Tras el código de una lista, con párrafos vacíos hasta el final o hasta otro código, el escritor
        // no lo cierra bien: le da a la valla la sangría dos veces, o los une. No dicen nada: se quitan.
        QTextBlock next = end.block().next();
        while (next.isValid() && next.length() < 2 && !isCode(next) && !next.textList()
               && !next.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth)
               && !QTextCursor(next).currentTable())
            next = next.next();
        if (b.blockFormat().indent() > 0 && end.block().next() != next && !QTextCursor(b).currentTable()
            && (!next.isValid() || isCode(next))) {
            const QTextBlock last = next.isValid() ? next.previous() : clone->lastBlock();
            QTextCursor blanks(end);
            blanks.setPosition(last.position(), QTextCursor::KeepAnchor);
            blanks.removeSelectedText();
        }
        // Si se le ha puesto otro lenguaje, lo demás ya no vale.
        const QString info = b.blockFormat().stringProperty(InfoProperty);
        const bool hasInfo = info.startsWith(group.language + QLatin1Char(' '));
        // Una barra delante de un signo no se vería al volver a abrirlo.
        static const QRegularExpression escapeRe(QStringLiteral("\\\\(?=[!-/:-@\\[-`{-~])"));
        QString language = group.language;
        language.replace(escapeRe, QStringLiteral("\\\\"));
        if (language.startsWith(QLatin1Char('~')))  // sería parte de la valla
            language.prepend(QLatin1Char('\\'));
        if (longest == 0 && !hasInfo && language == group.language)
            continue;
        if (hasInfo)
            language += info.mid(group.language.size());
        if (longest > 0)
            language += mdsentinel::kFenceWidth + QString::number(longest + 1);
        QTextBlockFormat change;
        change.setProperty(QTextFormat::BlockCodeLanguage, language);
        for (int i = group.firstBlock; i <= group.lastBlock; ++i)
            QTextCursor(clone->findBlockByNumber(i)).mergeBlockFormat(change);
    }
}

// Un número sin nada detrás (`1.`, con una lista debajo) da a lo suyo una columna menos de las que escribe Qt:
// con las mismas, el código ganaría un espacio cada vez que se guardara.
static bool isBareNumber(const QTextBlock &item)
{
    const QTextBlockFormat format = item.blockFormat();
    const QTextBlock next = item.next();
    return item.length() < 2 && next.textList() && item.textList()->format().style() <= QTextListFormat::ListDecimal
           && format.marker() == QTextBlockFormat::MarkerType::NoMarker && format.headingLevel() == 0
           && !format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth)
           && format.intProperty(QTextFormat::BlockQuoteLevel)
                  == next.blockFormat().intProperty(QTextFormat::BlockQuoteLevel)
           && item.textList()->itemText(item).size() == 2;  // los de más cifras ya ocupan lo justo
}

void replaceIndented(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    const auto isIndented = [](const QTextBlock &b) { return b.isValid() && isCode(b) && !isFence(b); };
    QMap<int, int> bareNumbers;  // por nivel de lista, los elementos abiertos así, y en cuántas citas
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const int level = b.textList() ? b.textList()->format().indent() : b.blockFormat().indent();
        const int quoted = b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
        // Un elemento cierra los de su nivel; lo demás, los de dentro.
        // Un párrafo vacío o de relleno no cierra nada: no se escribe. Ni la tabla de un elemento.
        if (!bareNumbers.isEmpty() && !QTextCursor(b).currentTable()
            && (b.textList() || (b.length() > 1 && b.text() != QString(mdsentinel::kBlockSeparator))))
            bareNumbers.erase(b.textList() ? bareNumbers.lowerBound(level) : bareNumbers.upperBound(level),
                              bareNumbers.end());
        if (b.textList() && isBareNumber(b))
            bareNumbers.insert(level, quoted);
        if (!isIndented(b))
            continue;
        QStringList lines{b.text()};
        QTextBlock last = b;
        const auto sameSite = [&b](const QTextBlock &other) {
            return other.blockFormat().indent() == b.blockFormat().indent()
                   && other.blockFormat().intProperty(QTextFormat::BlockQuoteLevel)
                          == b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
        };
        for (; isIndented(last.next()) && sameSite(last.next()); last = last.next())
            lines << last.next().text();
        if (lines.join(QString()).trimmed().isEmpty()) {
            b = last;
            continue;
        }
        const QString indent(bareNumbers.value(level, -1) == quoted ? 3 : 4, QLatin1Char(' '));
        for (QString &line : lines)
            line.prepend(indent);
        QTextCursor c(b);
        c.setPosition(last.position() + last.length() - 1, QTextCursor::KeepAnchor);
        c.insertText(mdhtml::placeholder(pieces.size()), QTextCharFormat());
        QTextBlockFormat format;  // una nota puede ir en una cita o en una lista
        format.setIndent(b.blockFormat().indent());
        if (const int quotes = b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel))
            format.setProperty(QTextFormat::BlockQuoteLevel, quotes);
        if (b.blockFormat().hasProperty(mdquote::PathProperty))
            format.setProperty(mdquote::PathProperty, b.blockFormat().property(mdquote::PathProperty));
        c.setBlockFormat(format);
        pieces << lines.join(QLatin1Char('\n'));
        b = c.block();
    }
}

QString restoreFences(const QString &markdown)
{
    // Entre la última línea del código y su cierre no hay nada del usuario.
    static const QRegularExpression endRe(QStringLiteral("[\\x{FDEE}]\\n(?:[ \\t>]*\\n)?"));
    static const QRegularExpression emptyRe(
        QStringLiteral("^[ \\t>]*[\\x{FDEE}]{2}\\n(?:[ \\t>]*\\n)?"),
        QRegularExpression::MultilineOption);
    QString out = markdown;
    out.remove(emptyRe);
    out.replace(endRe, QStringLiteral("\n"));
    if (!out.contains(mdsentinel::kFenceWidth))
        return out.remove(mdsentinel::kFenceLine);
    QStringList lines = out.split(QLatin1Char('\n'));
    QChar sign;     // de qué es la valla
    qsizetype level = 0;  // en cuántas citas está
    int width = 0;  // lo que tiene que medir la valla de cierre que falta por ver
    for (QString &line : lines) {
        const qsizetype mark = line.indexOf(mdsentinel::kFenceWidth);
        if (width == 0 && mark >= 0) {
            width = QStringView{line}.mid(mark + 1).toInt();
            line.truncate(mark);
        } else if (width == 0 || line.contains(mdsentinel::kFenceLine)) {
            line.remove(mdsentinel::kFenceLine);
            continue;
        }
        const qsizetype quoted = mdfence::quotePrefixLen(line);
        const mdfence::Fence fence = mdfence::fenceOf(line.mid(quoted));
        const qsizetype quotes = QStringView{line}.left(quoted).count(QLatin1Char('>'));
        if (!fence.ok || (mark < 0 && (fence.ch != sign || quotes != level)))
            continue;  // las del otro signo, o citadas, son del código
        sign = fence.ch;
        level = quotes;
        line.insert(line.indexOf(fence.ch, quoted), QString(width - fence.len, fence.ch));
        if (mark < 0)
            width = 0;
    }
    return lines.join(QLatin1Char('\n'));
}

bool isCode(const QTextBlockFormat &format)
{
    // El sangrado no lleva valla, pero sí el lenguaje (vacío).
    return format.hasProperty(QTextFormat::BlockCodeFence)
           || format.hasProperty(QTextFormat::BlockCodeLanguage);
}

Group groupAt(const QTextDocument *doc, int blockNumber)
{
    Group g;
    if (!doc)
        return g;
    const QTextBlock block = doc->findBlockByNumber(blockNumber);
    if (!isFence(block))
        return g;

    const QTextBlockFormat format = block.blockFormat();
    int first = blockNumber;
    int last = blockNumber;
    while (first > 0 && sameFence(doc->findBlockByNumber(first - 1).blockFormat(), format))
        --first;
    while (last < doc->blockCount() - 1
           && sameFence(doc->findBlockByNumber(last + 1).blockFormat(), format))
        ++last;

    g.firstBlock = first;
    g.lastBlock = last;
    g.language =
        doc->findBlockByNumber(first).blockFormat().stringProperty(QTextFormat::BlockCodeLanguage);
    g.valid = true;
    return g;
}

QString groupText(const QTextDocument *doc, const Group &group)
{
    if (!doc || !group.valid)
        return {};
    QStringList lines;
    for (int i = group.firstBlock; i <= group.lastBlock; ++i)
        lines << doc->findBlockByNumber(i).text();
    return lines.join(QLatin1Char('\n'));
}

}  // namespace mdcodeblock
