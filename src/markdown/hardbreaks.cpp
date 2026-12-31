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

#include "codespanfix.h"
#include "fencescan.h"
#include "sentinels.h"
#include "signs.h"
#include "tablescan.h"

namespace mdhardbreak {

namespace {

const QString kSpacesMark =
    mdsentinel::kCodeOpen + QStringLiteral("s") + mdsentinel::kCodeClose;
const QString kBackslashMark =
    mdsentinel::kCodeOpen + QStringLiteral("k") + mdsentinel::kCodeClose;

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

}  // namespace

QString protect(const QString &markdown)
{
    static const QRegularExpression endRe(QStringLiteral("(?: {2,}|(?<!\\\\)(?:\\\\\\\\)*(\\\\))$"));
    // Una línea detrás de la cual no sigue el mismo párrafo: un encabezado, una raya, la definición
    // de un enlace, o el destino de uno a medias.
    static const QRegularExpression aloneRe(QStringLiteral(
        "^ *(?:(?:[-*+]|\\d{1,9}[.)]) +)*(?:#{1,6} |(?:[-*_] *){3,}$|\\[[^\\]]+\\]:)|\\]\\([^)]*$"));
    // Y una que no sigue al de antes.
    static const QRegularExpression startRe(QStringLiteral(
        "^ *(?:$|#{1,6}(?: |$)|[-*+] |1[.)] |```|~~~|(?:[-*_] *){3,}$|=+ *$|-+ *$)"));
    if (!markdown.contains(QLatin1String("  \n")) && !markdown.contains(QLatin1String("\\\n")))
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<bool> indented = mdfence::indentedCode(lines);
    const QList<int> columns = mdtablescan::columns(lines);
    const auto spans = mdcodespan::inlineCode(markdown);
    const auto levelOf = [](const QString &line) {
        return QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>'));
    };
    mdfence::Tracker tracker;
    qsizetype span = 0;
    qsizetype end = -1;  // dónde acaba la línea en `markdown`
    for (qsizetype i = 0; i + 1 < lines.size(); ++i) {
        QString &line = lines[i];
        end += line.size() + 1;
        const bool text = tracker.feed(line, indented.at(i)) == mdfence::Tracker::Line::Text;
        while (span < spans.size() && spans.at(span).end <= end)
            ++span;
        if (!text || indented.at(i) || columns.at(i) > 0
            || (span < spans.size() && spans.at(span).start < end))
            continue;
        const QRegularExpressionMatch m = endRe.match(line);
        const QString &below = lines.at(i + 1);
        const QString body = line.mid(mdfence::quotePrefixLen(line));
        if (!m.hasMatch() || body.trimmed().isEmpty() || aloneRe.match(body).hasMatch()
            || levelOf(below) > levelOf(line)
            || startRe.match(below.mid(mdfence::quotePrefixLen(below))).hasMatch())
            continue;
        const bool backslash = m.hasCaptured(1);
        line.truncate(backslash ? m.capturedStart(1) : m.capturedStart());
        // El espacio, para que unas marcas de énfasis de al lado valgan lo mismo.
        line += QLatin1Char(' ') + (backslash ? mdsigns::kBreakBackslash : mdsigns::kBreakSpaces);
    }
    return lines.join(QLatin1Char('\n'));
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    for (const QString &signal : {mdsigns::kBreakSpaces, mdsigns::kBreakBackslash}) {
        for (QTextCursor c = mdsigns::find(doc, signal); !c.isNull();
             c = mdsigns::find(doc, signal, c)) {
            QTextCharFormat format = c.charFormat();
            const QTextBlock block = c.block();
            const QString text = block.text();
            int start = c.selectionStart();
            int end = c.selectionEnd();
            if (start > block.position() && text.at(start - 1 - block.position()) == QLatin1Char(' '))
                --start;
            const bool last = end == block.position() + block.length() - 1;
            if (!last && text.at(end - block.position()) == QLatin1Char(' '))
                ++end;
            c.setPosition(start);
            c.setPosition(end, QTextCursor::KeepAnchor);
            const bool backslash = signal == mdsigns::kBreakBackslash;
            if (last) {  // no seguía el mismo párrafo: la barra es texto
                c.insertText(backslash ? QStringLiteral("\\") : QString(), format);
            } else if (!allowsBreak(c)) {
                c.insertText(QStringLiteral(" "), format);
            } else {
                if (backslash)
                    format.setProperty(BackslashProperty, true);
                c.insertText(QString(QChar::LineSeparator), format);
            }
        }
    }
}

void normalize(QTextDocument *clone)
{
    static const QRegularExpression re(QStringLiteral("[ \\t]*\\x{2028}[ \\t\\x{2028}]*"));
    if (!clone)
        return;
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
            QTextCursor c(clone);
            c.setPosition(base + int(sign) + 1);
            const QTextCharFormat format = c.charFormat();
            c.setPosition(base + int(m.capturedStart()));
            c.setPosition(base + int(m.capturedEnd()), QTextCursor::KeepAnchor);
            const bool edge = m.capturedStart() == 0 || m.capturedEnd() == text.size();
            if (edge)
                c.removeSelectedText();
            else if (!allowsBreak(c) || (list && format.fontFixedPitch()))
                c.insertText(QStringLiteral(" "), format);
            else if (!list && (count > 1 || format.fontFixedPitch()))
                c.insertBlock();  // una línea en blanco es el final del párrafo
            else if (m.capturedLength() > 1)
                c.insertText(QString(QChar::LineSeparator), format);
        }
    }
}

void replaceWithSentinels(QTextDocument *clone)
{
    if (!clone)
        return;
    const QString separator(QChar::LineSeparator);
    for (QTextCursor c = clone->find(separator); !c.isNull(); c = clone->find(separator, c)) {
        if (isCode(c.block()))
            continue;
        QTextCharFormat format = c.charFormat();
        const bool backslash = format.boolProperty(BackslashProperty);
        format.clearProperty(BackslashProperty);
        c.insertText(backslash ? kBackslashMark : kSpacesMark, format);
    }
}

qsizetype next(const QString &line, qsizetype from, QString *written)
{
    const qsizetype spaces = line.indexOf(kSpacesMark, from);
    const qsizetype backslash = line.indexOf(kBackslashMark, from);
    const bool useSpaces = spaces >= 0 && (backslash < 0 || spaces < backslash);
    *written = useSpaces ? QStringLiteral("  \n") : QStringLiteral("\\\n");
    return useSpaces ? spaces : backslash;
}

}  // namespace mdhardbreak
