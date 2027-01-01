/// \file
/// \brief Implementación de los saltos de línea dentro de un párrafo.

#include "hardbreaks.h"

#include <algorithm>

#include <QList>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>

#include "admonitions.h"
#include "codespanfix.h"
#include "fencescan.h"
#include "linkscan.h"
#include "sentinels.h"
#include "signs.h"
#include "tablescan.h"

namespace mdhardbreak {

namespace {

const QString kSpacesMark =
    mdsentinel::kCodeOpen + QStringLiteral("s") + mdsentinel::kCodeClose;
const QString kBackslashMark =
    mdsentinel::kCodeOpen + QStringLiteral("k") + mdsentinel::kCodeClose;
const QString kTitleMark =
    mdsentinel::kCodeOpen + QStringLiteral("t") + mdsentinel::kCodeClose;

bool isCode(const QTextBlock &block)
{
    const QTextBlockFormat format = block.blockFormat();
    return format.nonBreakableLines() || format.hasProperty(QTextFormat::BlockCodeFence)
           || format.hasProperty(QTextFormat::BlockCodeLanguage);
}

// ¿Admite un salto el sitio en el que está el cursor?
bool allowsBreak(const QTextCursor &c)
{
    return c.blockFormat().headingLevel() == 0 && !c.currentTable();
}

// Varios saltos seguidos solo caben en un párrafo si del segundo en adelante llevan barra (`\` sola en su
// línea), y eso es que ya venían así. Deja solo los saltos, sin los espacios de entre medias.
bool keepSeparators(QTextCursor c, int start, const QString &blanks)
{
    bool first = true;
    for (qsizetype i = 0; i < blanks.size(); ++i) {
        if (blanks.at(i) != QChar::LineSeparator)
            continue;
        c.setPosition(start + int(i) + 1);
        if (!first && !c.charFormat().boolProperty(BackslashProperty))
            return false;
        first = false;
    }
    for (qsizetype i = blanks.size() - 1; i >= 0; --i) {
        if (blanks.at(i) == QChar::LineSeparator)
            continue;
        c.setPosition(start + int(i));
        c.deleteChar();
    }
    return true;
}

}  // namespace

bool isLoneSign(const QString &line, bool below)
{
    static const QRegularExpression titleRe(QStringLiteral("^ *=+$"));
    static const QRegularExpression re(QStringLiteral(
        "^ *(?:(?:[-*+]|\\d{1,9}[.)]) +)*(?:[-*+]|\\d{1,9}[.)]|#{1,6}|-{3,}|\\*{3,}|_{3,})$"));
    return re.match(line).hasMatch() || (below && titleRe.match(line).hasMatch());
}

bool staysInParagraph(const QString &line)
{
    static const QRegularExpression re(
        QStringLiteral("^ *(?:(?:[*+]|\\d{1,9}[.)]) *\\\\?$|(?!0*1[.)])\\d{1,9}[.)] )"));
    return re.match(line).hasMatch();
}

QString protect(const QString &markdown)
{
    static const QRegularExpression endRe(QStringLiteral("(?: {2,}|(?<!\\\\)(?:\\\\\\\\)*(\\\\))$"));
    // Una línea detrás de la cual no sigue el mismo párrafo: un encabezado (los de una lista o una cita
    // llevan ya la marca de mdnestedheading) o una raya. Tampoco la definición de un enlace, ni el
    // destino de uno a medias: eso lo dice mdlinkscan, que `[a](b` sin cerrar es texto.
    static const QRegularExpression aloneRe(QStringLiteral(
        "^ *(?:(?:[-*+]|\\d{1,9}[.)]) +)*(?:#{1,6} |\\x{FDE1}|(?:[-*_] *){3,}$)"));
    // Y una que no sigue al de antes.
    static const QRegularExpression startRe(QStringLiteral(
        "^ *(?:$|#{1,6}(?: |$)|[-*+] +\\S|1[.)] +\\S|```|~~~|(?:[-*_] *){3,}$|=+ *$|-+ *$)"));
    static const QRegularExpression markerRe(QStringLiteral("^ *(?:[-*+]|\\d{1,9}[.)])(?: +|$)"));
    if (!markdown.contains(QLatin1String("  \n")) && !markdown.contains(QLatin1String("\\\n"))
        && !markdown.contains(QLatin1String("[!")))
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(lines, nullptr, &places);
    const QList<int> columns = mdtablescan::columns(lines);
    const auto spans = mdcodespan::inlineCode(markdown);
    const auto levelOf = [](const QString &line) {
        return QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>'));
    };
    QList<QPair<qsizetype, qsizetype>> targets;
    const QList<mdlinkscan::Link> links = mdlinkscan::links(markdown);
    for (const mdlinkscan::Link &link : links)
        if (link.end > link.textEnd + 1)
            targets << qMakePair(link.textEnd, link.end);
    // Un `[!info]` con su definición, o con una dirección detrás, es un enlace.
    const auto isLink = [&links](qsizetype at) {
        const auto link = std::lower_bound(links.begin(), links.end(), at,
                                           [](const mdlinkscan::Link &l, qsizetype pos) { return l.start < pos; });
        return link != links.end() && link->start == at;
    };
    const QList<mdlinkscan::Definition> definitions = mdlinkscan::definitions(markdown);
    for (const mdlinkscan::Definition &definition : definitions)
        targets << qMakePair(definition.start, definition.end + 1);
    std::sort(targets.begin(), targets.end());
    qsizetype target = 0;
    qsizetype span = 0;
    bool paragraph = false;  // ¿es la línea de antes de un párrafo?
    QList<qsizetype> items;  // dónde empieza el contenido de cada elemento de lista abierto
    qsizetype quotes = 0;
    qsizetype end = -1;  // dónde acaba la línea en `markdown`
    for (qsizetype i = 0; i + 1 < lines.size(); ++i) {
        QString &line = lines[i];
        end += line.size() + 1;
        const mdfence::Tracker::Line kind = places.at(i).kind;
        const bool text = kind == mdfence::Tracker::Line::Text && !indented.at(i);
        const QString body = line.mid(mdfence::quotePrefixLen(line));
        // ¿Sigue a un párrafo de su mismo elemento y su misma cita? Y si es así, ¿no puede abrir nada?
        bool below = false;
        bool stays = false;
        if ((text || kind == mdfence::Tracker::Line::Opens) && !body.trimmed().isEmpty()) {
            if (const qsizetype level = levelOf(line); level != quotes) {
                items.clear();
                paragraph = false;
                quotes = level;
            }
            qsizetype indent = 0;
            while (body.at(indent) == QLatin1Char(' '))
                ++indent;
            const qsizetype content = items.isEmpty() ? 0 : items.last();
            // Con más de tres columnas fuera del elemento tampoco empieza nada.
            const bool deep = paragraph && places.at(i).deep;
            below = deep || (paragraph && indent >= content);
            stays = deep || (below && (indent - content > 3 || staysInParagraph(body)));
            QRegularExpressionMatch marker = markerRe.match(body);
            const bool opens = !stays && marker.hasMatch();
            while ((!paragraph || opens) && !items.isEmpty() && indent < items.last())
                items.removeLast();
            for (qsizetype at = 0; opens && marker.hasMatch(); marker = markerRe.match(body.mid(at))) {
                at += marker.capturedLength();
                items << at;
            }
        }
        const QString own = body.trimmed();
        while (target < targets.size() && targets.at(target).second <= end)
            ++target;
        const bool inTarget = target < targets.size() && targets.at(target).first < end;
        paragraph = text && !own.isEmpty() && !inTarget
                    && ((stays && places.at(i).deep) || !aloneRe.match(body).hasMatch())
                    && (stays || !isLoneSign(own, below));
        while (span < spans.size() && spans.at(span).end <= end)
            ++span;
        if (!text || columns.at(i) > 0
            || (span < spans.size() && spans.at(span).start < end))
            continue;
        const QRegularExpressionMatch m = endRe.match(line);
        const QString &next = lines.at(i + 1);
        qsizetype start = 0;  // dónde empieza el texto: tras la `>` puede ir más de un espacio
        while (start < body.size() && (body.at(start) == QLatin1Char(' ') || body.at(start) == QLatin1Char('\t')))
            ++start;
        const bool title = !m.hasMatch() && places.at(i).quotes > 0 && !places.at(i).goesOn
                           && mdadmonition::isForeignTitle(body.mid(start)) && !isLink(end - body.size() + start)
                           && !next.mid(mdfence::quotePrefixLen(next)).trimmed().isEmpty();
        if ((!m.hasMatch() && !title) || !paragraph
            || (levelOf(next) > levelOf(line) && !places.at(i + 1).goesOn)  // a esta pueden faltarle las `>`
            || (!places.at(i + 1).deep  // tan sangrada, no abre nada
                && startRe.match(next.mid(mdfence::quotePrefixLen(next))).hasMatch()))
            continue;
        if (title) {
            line += QLatin1Char(' ') + mdsigns::kBreakTitle;
            continue;
        }
        const bool backslash = m.hasCaptured(1);
        const qsizetype kept = backslash ? m.capturedStart(1) : m.capturedStart();
        // Con espacios detrás, `-` o `1.` son un elemento vacío, si no siguen a un párrafo; con una
        // barra, texto. Con el espacio de abajo dejaría de serlo.
        const bool sign = isLoneSign(line.left(kept).mid(mdfence::quotePrefixLen(line)), below);
        if (sign && !backslash && !stays)
            continue;
        line.truncate(kept);
        if (sign) {
            line += backslash ? mdsigns::kBreakBackslash : mdsigns::kBreakSpaces;
            continue;
        }
        // El espacio, para que unas marcas de énfasis de al lado valgan lo mismo.
        line += QLatin1Char(' ') + (backslash ? mdsigns::kBreakBackslash : mdsigns::kBreakSpaces);
    }
    return lines.join(QLatin1Char('\n'));
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    QTextCursor c(doc);
    c.beginEditBlock();
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        const QString text = block.text();
        qsizetype limit = text.size();  // dónde empieza el salto siguiente, ya cambiado
        for (qsizetype at = text.lastIndexOf(mdsentinel::kOutlineMark); at >= 0;
             at = at > 0 ? text.lastIndexOf(mdsentinel::kOutlineMark, at - 1) : -1) {
            const QStringView rest = QStringView{text}.mid(at);
            const bool backslash = rest.startsWith(mdsigns::kBreakBackslash);
            const bool title = rest.startsWith(mdsigns::kBreakTitle);
            if (!backslash && !title && !rest.startsWith(mdsigns::kBreakSpaces))
                continue;
            qsizetype start = at;
            qsizetype end = at + mdsigns::kBreakSpaces.size();
            if (start > 0 && text.at(start - 1) == QLatin1Char(' '))
                --start;
            const bool last = end == text.size();
            if (end < limit && text.at(end) == QLatin1Char(' '))
                ++end;
            limit = start;
            c.setPosition(block.position() + int(at) + 1);
            QTextCharFormat format = c.charFormat();
            c.setPosition(block.position() + int(start));
            c.setPosition(block.position() + int(end), QTextCursor::KeepAnchor);
            if (last) {  // no seguía el mismo párrafo: la barra es texto
                c.insertText(backslash ? QStringLiteral("\\") : QString(), format);
            } else if (!allowsBreak(c)) {
                c.insertText(QStringLiteral(" "), format);
            } else {
                if (backslash)
                    format.setProperty(BackslashProperty, true);
                if (title)
                    format.setProperty(TitleProperty, true);
                c.insertText(QString(QChar::LineSeparator), format);
            }
        }
    }
    c.endEditBlock();
}

void normalize(QTextDocument *clone)
{
    static const QRegularExpression re(QStringLiteral("[ \\t]*\\x{2028}[ \\t\\x{2028}]*"));
    if (!clone)
        return;
    QTextCursor c(clone);
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada uno
    for (QTextBlock b = clone->lastBlock(); b.isValid(); b = b.previous()) {
        const QString text = b.text();
        if (!text.contains(QChar::LineSeparator) || isCode(b))
            continue;
        QList<QRegularExpressionMatch> found;
        QRegularExpressionMatchIterator it = re.globalMatch(text);
        while (it.hasNext())
            found << it.next();
        const int base = b.position();
        const bool list = b.textList();
        for (qsizetype i = found.size() - 1; i >= 0; --i) {
            const QRegularExpressionMatch &m = found.at(i);
            const qsizetype count = m.capturedView().count(QChar::LineSeparator);
            const qsizetype sign = m.capturedStart() + m.capturedView().indexOf(QChar::LineSeparator);
            c.setPosition(base + int(sign) + 1);
            const QTextCharFormat format = c.charFormat();
            // Los espacios de un código (`` ` ` ``) son suyos, no los de antes del salto.
            qsizetype begin = m.capturedStart();
            for (qsizetype at = sign; at > begin && !format.fontFixedPitch(); --at) {
                c.setPosition(base + int(at));
                if (c.charFormat().fontFixedPitch())
                    begin = at;
            }
            c.setPosition(base + int(begin));
            c.setPosition(base + int(m.capturedEnd()), QTextCursor::KeepAnchor);
            const bool edge = begin == 0 || m.capturedEnd() == text.size();
            if (edge)
                c.removeSelectedText();
            else if (allowsBreak(c) && !format.fontFixedPitch() && count > 1
                     && keepSeparators(c, base + int(begin), m.captured().mid(begin - m.capturedStart())))
                continue;
            else if (!allowsBreak(c) || (list && format.fontFixedPitch()))
                c.insertText(QStringLiteral(" "), format);
            else if (!list && (count > 1 || format.fontFixedPitch()))
                c.insertBlock();  // una línea en blanco es el final del párrafo
            else if (m.capturedEnd() - begin > 1)
                c.insertText(QString(QChar::LineSeparator), format);
        }
    }
    c.endEditBlock();
}

void replaceWithSentinels(QTextDocument *clone)
{
    if (!clone)
        return;
    QTextCursor c(clone);
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada uno
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (isCode(b))
            continue;
        const QString text = b.text();
        // Fuera de una cita, o detrás de una viñeta, ya no es un aviso: al reabrir sería un espacio.
        const bool quoted = b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) > 0 && !b.textList();
        for (qsizetype at = text.lastIndexOf(QChar::LineSeparator); at >= 0;
             at = at > 0 ? text.lastIndexOf(QChar::LineSeparator, at - 1) : -1) {
            c.setPosition(b.position() + int(at));
            c.setPosition(b.position() + int(at) + 1, QTextCursor::KeepAnchor);
            QTextCharFormat format = c.charFormat();
            const bool backslash = format.boolProperty(BackslashProperty);
            // Lo tecleado detrás hereda la propiedad: solo vale si sigue siendo el final del título.
            const bool title = quoted && format.boolProperty(TitleProperty) && mdadmonition::isForeignTitle(text.left(at))
                               && text.lastIndexOf(QChar::LineSeparator, at - 1) < 0;
            format.clearProperty(BackslashProperty);
            format.clearProperty(TitleProperty);
            c.insertText(title ? kTitleMark : backslash ? kBackslashMark : kSpacesMark, format);
        }
    }
    c.endEditBlock();
}

QString insertBeforeMarks(const QString &line, const QString &text)
{
    QString out = line;
    return out.replace(kSpacesMark, text + kSpacesMark).replace(kBackslashMark, text + kBackslashMark)
        .replace(kTitleMark, text + kTitleMark);
}

qsizetype next(const QString &line, qsizetype from, QString *written)
{
    // De una vez: buscar cada marca por su lado recorrería toda la línea si falta una.
    qsizetype at = line.indexOf(mdsentinel::kCodeOpen, from);
    for (; at >= 0; at = line.indexOf(mdsentinel::kCodeOpen, at + 1)) {
        const QStringView rest = QStringView{line}.mid(at);
        if (rest.startsWith(kSpacesMark) || rest.startsWith(kBackslashMark) || rest.startsWith(kTitleMark)) {
            *written = rest.startsWith(kSpacesMark)      ? QStringLiteral("  \n")
                       : rest.startsWith(kBackslashMark) ? QStringLiteral("\\\n")
                                                         : QStringLiteral("\n");
            break;
        }
    }
    return at;
}

}  // namespace mdhardbreak
