/// \file
/// \brief Implementación de la escritura del código en línea.

#include "codespanfix.h"

#include <QFontInfo>
#include <QHash>
#include <QList>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "fencescan.h"
#include "mathblocks.h"
#include "memo.h"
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
    bool whole = false;  // con más barras que celdas la tabla: alguna es de un código, sin escapar
};

// ¿Empieza esta línea otro bloque, aunque la de antes sea de un párrafo? (un encabezado, un
// elemento de lista, una cita)
bool interrupts(const QString &line, const QString &previous)
{
    static const QRegularExpression headingRe(QStringLiteral("^ {0,3}#{1,6}(?:[ \\t]|$)"));
    static const QRegularExpression bulletRe(QStringLiteral("^ *[-*+][ \\t]+\\S"));
    static const QRegularExpression numberRe(QStringLiteral("^ *(\\d{1,9})[.)][ \\t]+\\S"));
    const auto level = [](const QString &text) {
        return QStringView{text}.left(mdfence::quotePrefixLen(text)).count(QLatin1Char('>'));
    };
    if (level(line) > level(previous))
        return true;
    const QString body = line.mid(mdfence::quotePrefixLen(line));
    const QString before = previous.mid(mdfence::quotePrefixLen(previous));
    if (headingRe.match(body).hasMatch() || headingRe.match(before).hasMatch()
        || bulletRe.match(body).hasMatch())
        return true;
    // Un número que no sea el 1 solo sigue a otro elemento.
    const QRegularExpressionMatch number = numberRe.match(body);
    return number.hasMatch()
           && (number.capturedView(1) == QLatin1String("1") || numberRe.match(before).hasMatch());
}

QList<Paragraph> scanParagraphs(const QString &markdown)
{
    QList<Paragraph> out;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<int> columns = mdtablescan::columns(lines);
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    bool open = false;
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const qsizetype end = start + line.size();
        const bool row = columns.at(i) > 0;
        const bool text = places.at(i).kind == mdfence::Tracker::Line::Text
                          && !code.at(i)
                          && !QStringView{line}.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty();
        if (text && open && !row && !interrupts(line, lines.at(i - 1)))
            out.last().end = end;
        else if (text)
            out << Paragraph{{start, end}, row, row && mdtablescan::cellCount(QStringView{line}.mid(mdfence::quotePrefixLen(line))) > columns.at(i)};
        open = text && !row;
        start = end + 1;
    }
    return out;
}

QList<Paragraph> paragraphs(const QString &markdown)
{
    static thread_local Memo<QString, QList<Paragraph>> memo;
    return memo(markdown, scanParagraphs);
}

QList<Range> scanCode(const QString &markdown)
{
    QList<Range> code;
    const QList<Paragraph> all = paragraphs(markdown);
    for (const Paragraph &paragraph : all) {
        // Una fila se parte en celdas antes que nada: ninguna comilla se cierra en otra.
        qsizetype start = paragraph.start;
        const auto bars = paragraph.row && !paragraph.whole ? mdtablescan::bars(QStringView{markdown}.mid(
                                              start, paragraph.end - start))
                                        : QList<qsizetype>();
        for (const qsizetype bar : bars) {
            scanParagraph(markdown, {start, paragraph.start + bar}, code);
            start = paragraph.start + bar + 1;
        }
        scanParagraph(markdown, {start, paragraph.end}, code);
    }
    return code;
}

}  // namespace

QList<Range> inlineCode(const QString &markdown)
{
    if (!markdown.contains(QLatin1Char('`')))
        return {};
    static thread_local Memo<QString, QList<Range>> memo;
    return memo(markdown, scanCode);
}

QString joinLines(const QString &markdown)
{
    static const QRegularExpression lineRe(QStringLiteral("\\n[ \\t>]*(?:`|[-:|][-:| \\t]*(?:\\n|$))"));
    static const QRegularExpression rulesRe(QStringLiteral("\\n[ \\t>]*(?=[-:|][-:| \\t]*(?:\\n|$))"));
    if (!lineRe.match(markdown).hasMatch())
        return markdown;
    QString out = markdown;
    const QList<Range> code = inlineCode(markdown);
    for (auto span = code.crbegin(); span != code.crend(); ++span) {
        qsizetype opening = span->start;
        while (markdown.at(opening) == QLatin1Char('`'))
            ++opening;
        const qsizetype closing = span->end - (opening - span->start);
        QString text = markdown.mid(opening, closing - opening);
        if (!text.contains(QLatin1Char('\n')))
            continue;
        if (markdown.at(opening).isSpace()) {
            qsizetype from = text.size();  // sin el prefijo de la línea
            while (from > 0 && (text.at(from - 1) == QLatin1Char('>') || text.at(from - 1) == QLatin1Char(' ')
                                || text.at(from - 1) == QLatin1Char('\t')))
                --from;
            if (from > 1 && text.at(from - 1) == QLatin1Char('\n'))
                text.replace(from - 1, text.size() - from + 1, QLatin1Char(' '));
        }
        text.replace(rulesRe, QStringLiteral(" "));
        out.replace(opening, closing - opening, text);
    }
    return out;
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

void markCode(QTextDocument *clone)
{
    if (!clone)
        return;
    QHash<QStringList, bool> fixed;  // preguntarlo cuesta
    QList<QPair<int, int>> found;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence))
            continue;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat format = it.fragment().charFormat();
            const QStringList families = format.fontFamilies().toStringList();
            if (families.isEmpty() || format.fontFixedPitch() || format.isImageFormat()
                || format.objectType() != QTextFormat::NoObject
                || format.boolProperty(mdmath::IsMathProperty))
                continue;
            if (!fixed.contains(families))
                fixed.insert(families, families.contains(QLatin1String("monospace"))
                                           || QFontInfo(format.font()).fixedPitch());
            if (fixed.value(families))
                found << qMakePair(it.fragment().position(), it.fragment().length());
        }
    }
    QTextCharFormat code;
    code.setFontFixedPitch(true);
    QTextCursor c(clone);
    c.beginEditBlock();
    for (const auto &range : std::as_const(found)) {
        c.setPosition(range.first);
        c.setPosition(range.first + range.second, QTextCursor::KeepAnchor);
        c.mergeCharFormat(code);
    }
    c.endEditBlock();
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
    QStringList codes;
    for (const Span &s : std::as_const(found))
        codes << s.code;
    QTextCursor c(clone);
    c.beginEditBlock();
    for (qsizetype i = found.size() - 1; i >= 0; --i) {
        c.setPosition(found.at(i).position);
        c.setPosition(found.at(i).position + found.at(i).length, QTextCursor::KeepAnchor);
        c.insertText(mdsentinel::kCodeOpen + QString::number(i) + mdsentinel::kCodeClose,
                     found.at(i).format);
    }
    c.endEditBlock();
    return codes;
}

QString restoreFromSentinels(const QString &markdown, const QStringList &codes)
{
    if (codes.isEmpty())
        return markdown;
    // Los que van seguidos son uno solo: escritos aparte, los acentos de los dos serían parte del código.
    static const QRegularExpression re(QStringLiteral("(?:[\\x{FDE8}][0-9]+[\\x{FDE9}])+"));
    static const QRegularExpression notDigitRe(QStringLiteral("[^0-9]+"));
    QString out;
    qsizetype last = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        QString code;
        const QStringList numbers = m.captured().split(notDigitRe, Qt::SkipEmptyParts);
        for (const QString &number : numbers)
            code += codes.value(number.toInt());
        out += spanMarkdown(code);
        last = m.capturedEnd();
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

}  // namespace mdcodespan
