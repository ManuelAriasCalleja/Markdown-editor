/// \file
/// \brief Implementación de la escritura del código en línea.

#include "codespanfix.h"

#include <QList>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "fencescan.h"
#include "mathblocks.h"
#include "sentinels.h"
#include "tablescan.h"

namespace mdcodespan {

namespace {

// Busca el código en línea de un párrafo, que puede cruzar líneas.
void scanParagraph(const QString &markdown, Range paragraph, QList<Range> &code)
{
    const auto runLength = [&](qsizetype i) {
        qsizetype end = i;
        while (end < paragraph.end && markdown.at(end) == QLatin1Char('`'))
            ++end;
        return end - i;
    };
    for (qsizetype i = paragraph.start; i < paragraph.end;) {
        if (markdown.at(i) == QLatin1Char('\\')) {
            i += 2;
            continue;
        }
        const qsizetype ticks = runLength(i);
        if (ticks == 0) {
            ++i;
            continue;
        }
        // Se cierra con otras tantas, ni más ni menos.
        qsizetype close = i + ticks;
        while (close < paragraph.end && runLength(close) != ticks)
            close += qMax(runLength(close), qsizetype(1));
        if (close >= paragraph.end) {
            i += ticks;
            continue;
        }
        code << Range{i, close + ticks};
        i = close + ticks;
    }
}

// Los párrafos: líneas seguidas que no son de un bloque de código. En una tabla, cada fila.
struct Paragraph : Range {
    bool row = false;
};

QList<Paragraph> paragraphs(const QString &markdown)
{
    QList<Paragraph> out;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<int> columns = mdtablescan::columns(lines);
    const QList<bool> code = mdfence::indentedCode(lines);
    mdfence::Tracker tracker;
    bool open = false;
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const qsizetype end = start + line.size();
        const bool row = columns.at(i) > 0;
        const bool text = tracker.feed(line, code.at(i)) == mdfence::Tracker::Line::Text && !code.at(i)
                          && !QStringView{line}.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty();
        if (text && open && !row)
            out.last().end = end;
        else if (text)
            out << Paragraph{{start, end}, row};
        open = text && !row;
        start = end + 1;
    }
    return out;
}

}  // namespace

QList<Range> inlineCode(const QString &markdown)
{
    QList<Range> code;
    if (!markdown.contains(QLatin1Char('`')))
        return code;
    const QList<Paragraph> all = paragraphs(markdown);
    for (const Paragraph &paragraph : all)
        scanParagraph(markdown, paragraph, code);
    return code;
}

QList<Range> outsideCode(const QString &markdown)
{
    QList<Range> out;
    const QList<Range> code = inlineCode(markdown);
    const QList<Paragraph> all = paragraphs(markdown);
    const auto add = [&](qsizetype start, qsizetype end, bool row) {
        if (row) {
            // Celda a celda.
            const auto bars = mdtablescan::bars(QStringView{markdown}.mid(start, end - start));
            const qsizetype first = start;
            for (const qsizetype bar : bars) {
                out << Range{start, first + bar};
                start = first + bar + 1;
            }
        }
        out << Range{start, end};
    };
    qsizetype next = 0;
    for (const Paragraph &paragraph : all) {
        qsizetype start = paragraph.start;
        for (; next < code.size() && code.at(next).start < paragraph.end; ++next) {
            add(start, code.at(next).start, paragraph.row);
            start = code.at(next).end;
        }
        add(start, paragraph.end, paragraph.row);
    }
    return out;
}

void unescapeCellPipes(QTextDocument *doc)
{
    if (!doc)
        return;
    const QString escaped = QStringLiteral("\\|");
    for (QTextCursor c = doc->find(escaped); !c.isNull(); c = doc->find(escaped, c)) {
        if (!c.charFormat().fontFixedPitch() || !c.currentTable())
            continue;
        c.setPosition(c.selectionStart());
        c.deleteChar();
    }
}

QString spanMarkdown(const QString &code)
{
    // Tantas comillas como la primera longitud que no aparezca dentro.
    QList<int> runs;
    int run = 0;
    for (const QChar c : code) {
        if (c == QLatin1Char('`')) {
            ++run;
        } else if (run > 0) {
            runs << run;
            run = 0;
        }
    }
    if (run > 0)
        runs << run;
    int ticks = 1;
    while (runs.contains(ticks))
        ++ticks;
    // Un espacio a cada lado si se juntarían con las de dentro. También si ya los hay: el
    // lector de Markdown quita uno.
    const bool touches = code.startsWith(QLatin1Char('`')) || code.endsWith(QLatin1Char('`'));
    const bool padded = code.startsWith(QLatin1Char(' ')) && code.endsWith(QLatin1Char(' '))
                        && !code.trimmed().isEmpty();
    const QString pad = touches || padded ? QStringLiteral(" ") : QString();
    const QString fence(ticks, QLatin1Char('`'));
    return fence + pad + code + pad + fence;
}

QStringList replaceWithSentinels(QTextDocument *clone)
{
    struct Span {
        int position;
        int length;
        QString code;
        QTextCharFormat format;
    };
    QList<Span> found;
    if (!clone)
        return {};
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence))
            continue;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment frag = it.fragment();
            QTextCharFormat format = frag.charFormat();
            if (!format.fontFixedPitch() || format.boolProperty(mdmath::IsMathProperty))
                continue;
            format.clearProperty(QTextFormat::FontFixedPitch);
            format.clearProperty(QTextFormat::FontFamilies);
            // Con el formato del texto de al lado, el escritor no ve un cambio en el que partir.
            if (format.fontWeight() == QFont::Normal)
                format.clearProperty(QTextFormat::FontWeight);
            if (!format.fontItalic())
                format.clearProperty(QTextFormat::FontItalic);
            QString code = frag.text();
            // Lo contrario de unescapeCellPipes.
            if (QTextCursor(b).currentTable())
                code.replace(QLatin1Char('|'), QLatin1String("\\|"));
            found.append({frag.position(), frag.length(), code, format});
        }
    }
    QStringList spans;
    for (const Span &s : std::as_const(found))
        spans << spanMarkdown(s.code);
    QTextCursor c(clone);
    c.beginEditBlock();
    for (qsizetype i = found.size() - 1; i >= 0; --i) {
        c.setPosition(found.at(i).position);
        c.setPosition(found.at(i).position + found.at(i).length, QTextCursor::KeepAnchor);
        c.insertText(mdsentinel::kCodeOpen + QString::number(i) + mdsentinel::kCodeClose,
                     found.at(i).format);
    }
    c.endEditBlock();
    return spans;
}

QString restoreFromSentinels(const QString &markdown, const QStringList &spans)
{
    if (spans.isEmpty())
        return markdown;
    static const QRegularExpression re(QStringLiteral("[\\x{FDE8}]([0-9]+)[\\x{FDE9}]"));
    QString out;
    qsizetype last = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        out += spans.value(m.capturedView(1).toInt());
        last = m.capturedEnd();
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

}  // namespace mdcodespan
