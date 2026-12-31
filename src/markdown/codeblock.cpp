/// \file
/// \brief Implementación de la localización e identidad de los bloques de código.

#include "codeblock.h"

#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include <atomic>

#include "fencescan.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "signs.h"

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

// El código sangrado de una lista, Qt lo escribe como código en línea, y al reabrir se unía al
// elemento siguiente; el de una cita, como un párrafo. Con una valla es lo mismo y se lee bien.
void fenceIndentedCode(QTextDocument *clone)
{
    int id = 0;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (isFence(b) || !format.hasProperty(QTextFormat::BlockCodeLanguage)
            || (format.indent() == 0 && !b.textList()
                && !format.hasProperty(QTextFormat::BlockQuoteLevel))) {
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
                  == b.stringProperty(QTextFormat::BlockCodeLanguage);
}

bool startsNextFence(const QTextBlock &block)
{
    const QTextBlock previous = block.previous();
    return isFence(block) && isFence(previous)
           && !sameFence(previous.blockFormat(), block.blockFormat());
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
    QString quotes;  // las de la línea anterior
    const auto isText = [](const QString &line) {
        return !QStringView{line}.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty();
    };
    mdfence::Tracker tracker;
    bool opened = false;     // la línea anterior abre un bloque
    bool closed = false;     // la línea anterior cierra un bloque
    bool afterText = false;  // la línea anterior es texto
    int marks = 0;         // cuántas lleva el último bloque: 1 y 2 se alternan
    bool adjacent = false;  // lo último que ha habido es el cierre de otro bloque
    bool changed = false;
    qsizetype opening = 0;    // la línea que abre el bloque en el que se está
    qsizetype codeLines = 0;  // cuántas lleva
    qsizetype indent = 0;     // los espacios de delante de su valla
    const QList<bool> indented = mdfence::indentedCode(source);
    qsizetype index = -1;
    for (QString line : source) {
        ++index;
        const mdfence::Tracker::Line kind = tracker.feed(line, indented.at(index));
        const QString body = line.mid(mdfence::quotePrefixLen(line));
        // Un bloque sin nada dentro Qt no lo lee.
        if (opened && kind == mdfence::Tracker::Line::Closes) {
            lines << emptyCodeLine(line);
            changed = true;
        }
        opened = kind == mdfence::Tracker::Line::Opens;
        const qsizetype quoted = line.size() - body.size();
        if (opened) {
            static const QRegularExpression startRe(QStringLiteral("[`~]"));
            indent = body.indexOf(startRe);
        } else if (kind == mdfence::Tracker::Line::Code) {
            qsizetype from = quoted;
            while (from < line.size() && from < quoted + indent && line.at(from) == QLatin1Char(' '))
                ++from;
            if (from == quoted + indent) {
                changed = changed || line.contains(QLatin1Char('\t'));
                protectTabs(line, from);
            }
        } else if (indented.at(index) && !mdfence::insideList(source, index)) {
            changed = changed || line.contains(QLatin1Char('\t'));
            protectTabs(line, quoted + (body.startsWith(QLatin1Char('\t')) ? 1 : 4));
        }
        codeLines = opened ? 0 : codeLines + 1;
        const bool item = itemRe.match(body).hasMatch();
        const bool code = !item && body.startsWith(QLatin1Char(' '))
                          && ((kind == mdfence::Tracker::Line::Opens && afterText)
                              || (kind == mdfence::Tracker::Line::Text && closed && isText(line)));
        const bool quote = afterText && isText(line) && !indented.at(index)
                           && quotesOf(line).count(QLatin1Char('>'))
                                  > quotes.count(QLatin1Char('>'));
        if (code || quote) {
            lines << (quote ? quotes : quotesOf(line)).trimmed();
            changed = true;
        }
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
    if (tracker.inside() && (codeLines == 0 || (codeLines == 1 && lines.last().isEmpty()))) {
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
    QTextBlockFormat previous;  // el de la línea anterior, con la marca todavía puesta
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (isFence(b)) {
            if (!sameFence(previous, format))
                id = nextFenceId();
            QTextBlockFormat change;
            QString language = format.stringProperty(QTextFormat::BlockCodeLanguage);
            if (language.contains(markInLanguage())) {
                language.remove(markInLanguage());
                change.setProperty(QTextFormat::BlockCodeLanguage, language);
            }
            if (const qsizetype at = language.indexOf(infoMarkInLanguage()); at >= 0) {
                const QByteArray info =
                    language.mid(at + infoMarkInLanguage().size()).toLatin1();
                language.truncate(at);
                change.setProperty(QTextFormat::BlockCodeLanguage, language);
                change.setProperty(InfoProperty, QString(language + QLatin1Char(' ')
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
    fenceIndentedCode(clone);
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (!isFence(b) || (isFence(b.previous())
                            && sameFence(b.previous().blockFormat(), b.blockFormat())))
            continue;
        const QString mark = b.blockFormat().stringProperty(QTextFormat::BlockCodeFence);
        const Group group = groupAt(clone, b.blockNumber());
        int longest = 0;
        for (int i = group.firstBlock; i <= group.lastBlock; ++i) {
            const QTextBlock line = clone->findBlockByNumber(i);
            const mdfence::Fence fence = mdfence::fenceOf(line.text());
            // Dentro de una lista, el escritor pone dos saltos por cada línea vacía.
            if (line.length() < 2 && line.blockFormat().indent() > 0
                && group.firstBlock != group.lastBlock)
                QTextCursor(line).insertText(QString(mdsentinel::kFenceLine));
            if (!fence.ok || !mark.startsWith(fence.ch))
                continue;
            longest = qMax(longest, fence.len);
            QTextCursor(line).insertText(QString(mdsentinel::kFenceLine));
        }
        QTextCursor end(clone->findBlockByNumber(group.lastBlock));
        end.movePosition(QTextCursor::EndOfBlock);
        // Dos, si no hay nada dentro: entonces sobra también la línea.
        const bool empty = group.firstBlock == group.lastBlock && end.block().length() < 2;
        end.insertText(QString(empty ? 2 : 1, mdsentinel::kFenceEnd));
        // Si se le ha puesto otro lenguaje, lo demás ya no vale.
        const QString info = b.blockFormat().stringProperty(InfoProperty);
        const bool hasInfo = info.startsWith(group.language + QLatin1Char(' '));
        if (longest == 0 && !hasInfo)
            continue;
        QString language = hasInfo ? info : group.language;
        if (longest > 0)
            language += mdsentinel::kFenceWidth + QString::number(longest + 1);
        QTextBlockFormat change;
        change.setProperty(QTextFormat::BlockCodeLanguage, language);
        for (int i = group.firstBlock; i <= group.lastBlock; ++i)
            QTextCursor(clone->findBlockByNumber(i)).mergeBlockFormat(change);
    }
}

void replaceIndented(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (isFence(b) || !b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.text().trimmed().isEmpty())
            continue;
        const QString text = b.text();
        QTextCursor c(b);
        c.setPosition(b.position() + 1);
        const QTextCharFormat format = c.charFormat();
        c.setPosition(b.position());
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.insertText(mdhtml::placeholder(pieces.size()), format);
        pieces << text;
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
