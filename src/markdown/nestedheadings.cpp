/// \file
/// \brief Implementación de la lectura y escritura de encabezados dentro de listas y citas.

#include "nestedheadings.h"

#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "fencescan.h"
#include "sentinels.h"

namespace mdnestedheading {

namespace {

constexpr QChar kMark = mdsentinel::kNestedHeading;

// Una línea sin su prefijo de cita. `quotes` es ese prefijo, y `level` cuántas citas son.
struct Line {
    QString quotes;
    QString body;
    qsizetype level = 0;

    explicit Line(const QString &line)
        : quotes(line.left(mdfence::quotePrefixLen(line)))
        , body(line.mid(quotes.size()))
        , level(quotes.count(QLatin1Char('>')))
    {
    }
    bool blank() const { return body.trimmed().isEmpty(); }
};

// Longitud de las viñetas con las que empieza `body` (0 si no va en una lista).
qsizetype markersLength(const QString &body)
{
    static const QRegularExpression re(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4})+"));
    return re.match(body).capturedLength();
}

// ¿Es `body` el subrayado (`===`, `---`) que hace encabezado de la línea de encima, si esta
// empieza su texto en la columna `column`? Devuelve el nivel, o 0.
int underlineLevel(const QString &body, qsizetype column)
{
    static const QRegularExpression re(QStringLiteral("^( *)(=+|-{2,})[ \\t]*$"));
    const QRegularExpressionMatch m = re.match(body);
    if (!m.hasMatch() || m.capturedLength(1) < column || m.capturedLength(1) > column + 3)
        return 0;
    return m.capturedView(2).startsWith(QLatin1Char('=')) ? 1 : 2;
}

}  // namespace

QString protect(const QString &markdown)
{
    // 1: sangría · 2: almohadillas · 3: espacio · 4: título · 5: almohadillas de cierre
    static const QRegularExpression headingRe(
        QStringLiteral("^( {0,3})(#{1,6})([ \\t]+|$)(.*?)([ \\t]+#+[ \\t]*)?$"));
    static const QRegularExpression ruleRe(
        QStringLiteral("^[ \\t]*(?:=+|(?:[-*_][ \\t]*){3,})$"));

    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    const QList<bool> indented = mdfence::indentedCode(lines);
    mdfence::Tracker tracker;
    bool changed = false;
    bool afterText = false;  // la línea anterior tiene texto con el que esta podría juntarse
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &source = lines.at(i);
        const bool text = tracker.feed(source, indented.at(i)) == mdfence::Tracker::Line::Text
                          && !indented.at(i);
        const Line line(source);
        const qsizetype markers = markersLength(line.body);
        if (!text || line.blank() || (line.level == 0 && markers == 0)) {
            out << source;
            afterText = text && !line.blank();
            continue;
        }

        const QString content = line.body.mid(markers);
        int level = 0;
        QString paragraph;
        bool underlined = false;
        const QRegularExpressionMatch m = headingRe.match(content);
        if (m.hasMatch()) {
            level = int(m.capturedLength(2));
            // El espacio de detrás se conserva: sin él, un `_énfasis_` pegado a la marca no
            // se abriría. Las almohadillas de cierre se marcan para quitarlas luego.
            const QString closing = m.captured(5);
            const qsizetype hashes = closing.indexOf(QLatin1Char('#'));
            paragraph = m.captured(3) + m.captured(4)
                        + (hashes < 0 ? QString()
                                      : closing.left(hashes) + kMark + closing.mid(hashes));
        } else if ((markers > 0 || !afterText) && i + 1 < lines.size()
                   && line.body.indexOf(line.body.trimmed()) < 4
                   && !ruleRe.match(line.body).hasMatch()) {
            // Subrayado. Con sangría de código no se toca: habría que quitarle una línea.
            const Line next(lines.at(i + 1));
            if (next.level == line.level)
                level = underlineLevel(next.body, markers);
            if (level > 0) {
                paragraph = QLatin1Char(' ') + content.trimmed();
                underlined = true;
            }
        }
        if (level == 0) {
            out << source;
            afterText = true;
            continue;
        }

        // Un encabezado se separa solo del texto de alrededor; un párrafo, no.
        if (afterText && markers == 0)
            out << line.quotes.trimmed();
        out << line.quotes + line.body.left(markers) + kMark + QString::number(level) + paragraph;
        if (underlined) {
            ++i;
            tracker.feed(lines.at(i));
        }
        if (i + 1 < lines.size()) {
            const Line next(lines.at(i + 1));
            if (!next.blank() && markersLength(next.body) == 0)
                out << next.quotes.trimmed();
        }
        changed = true;
        afterText = false;
    }
    return changed ? out.join(QLatin1Char('\n')) : markdown;
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    QTextCursor c(doc);
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        QString text = b.text();
        if (!text.contains(kMark))
            continue;
        const auto levelAt = [&text](qsizetype i) {
            const int digit = i + 1 < text.size() ? text.at(i + 1).digitValue() : 0;
            return digit >= 1 && digit <= 6 ? digit : 0;
        };
        const bool code = b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
                          || b.blockFormat().nonBreakableLines();
        const int level = !code && text.startsWith(kMark) ? levelAt(0) : 0;
        const auto replace = [&](qsizetype from, qsizetype length, const QString &with) {
            c.setPosition(b.position() + int(from));
            c.setPosition(b.position() + int(from + length), QTextCursor::KeepAnchor);
            c.insertText(with);
            text = b.text();
        };
        if (level > 0) {
            qsizetype start = 2;
            while (start < text.size() && text.at(start).isSpace())
                ++start;
            replace(0, start, QString());
            qsizetype end = text.indexOf(kMark);
            if (end >= 0) {
                while (end > 0 && text.at(end - 1).isSpace())
                    --end;
                replace(end, text.size() - end, QString());
            }
            QTextBlockFormat heading;
            heading.setHeadingLevel(level);
            QTextCursor(b).mergeBlockFormat(heading);
        }
        // Lo que no era un encabezado (código sangrado) vuelve a estar como estaba.
        for (qsizetype i = text.indexOf(kMark); i >= 0; i = text.indexOf(kMark)) {
            const int hashes = levelAt(i);
            replace(i, hashes > 0 ? 2 : 1, QString(hashes, QLatin1Char('#')));
        }
    }
}

void replaceWithSentinels(QTextDocument *clone)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const int level = b.blockFormat().headingLevel();
        if (level < 1 || b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) < 1)
            continue;
        QTextCursor c(b);
        c.insertText(kMark + QString::number(level) + QLatin1Char(' '), QTextCharFormat());
        QTextBlockFormat paragraph;
        paragraph.setHeadingLevel(0);
        c.mergeBlockFormat(paragraph);
    }
}

QString restoreFromSentinels(const QString &markdown)
{
    if (!markdown.contains(kMark))
        return markdown;
    QString out;
    qsizetype last = 0;
    for (qsizetype i = markdown.indexOf(kMark); i >= 0; i = markdown.indexOf(kMark, last)) {
        out += QStringView{markdown}.mid(last, i - last);
        out += QString(markdown.at(i + 1).digitValue(), QLatin1Char('#'));
        last = i + 2;
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

}  // namespace mdnestedheading
