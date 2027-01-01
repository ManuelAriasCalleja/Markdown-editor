/// \file
/// \brief Implementación de la lectura y escritura de encabezados dentro de listas y citas.

#include "nestedheadings.h"

#include <algorithm>

#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "codespanfix.h"
#include "fencescan.h"
#include "mathblocks.h"
#include "sentinels.h"
#include "tablescan.h"

namespace mdnestedheading {

namespace {

constexpr QChar kMark = mdsentinel::kNestedHeading;

// En vez del nivel: una raya, según con qué signo se escribió. La que es un elemento va con guiones bajos, que tras una viñeta
// (`- - - -`) sería otra cosa.
constexpr QChar kRule(u'0');
constexpr QChar kStarRule(u'8');
constexpr QChar kLowRule(u'9');
constexpr QChar kItemRule(u'7');

// Una línea sin su prefijo de cita. `quotes` es ese prefijo, y `level` cuántas citas son.
struct Line {
    QString source;
    QString quotes;
    QString body;
    qsizetype level = 0;

    explicit Line(const QString &line)
        : source(line)
        , quotes(line.left(mdfence::quotePrefixLen(line)))
        , body(line.mid(quotes.size()))
        , level(quotes.count(QLatin1Char('>')))
    {
    }
    bool blank() const { return body.trimmed().isEmpty(); }
    qsizetype column() const;
};

// Longitud de las viñetas con las que empieza lo que hay en `from` (0 si no va en una lista). Con la línea
// entera, porque lo que ocupa un tabulador depende de la columna.
qsizetype markersLength(const QString &line, qsizetype from)
{
    qsizetype start = from;
    while (start < line.size() && line.at(start).isSpace())
        ++start;
    qsizetype end = start;
    while (const qsizetype length = mdfence::markerLen(line, end))
        end += length;
    return end == start ? 0 : end - from;
}

qsizetype indentOf(const QString &body)
{
    return std::find_if(body.begin(), body.end(), [](QChar c) { return !c.isSpace(); }) - body.begin();
}

qsizetype Line::column() const
{
    return mdfence::columnsOf(source, quotes.size(), quotes.size() + indentOf(body));
}

// ¿Es `line` el subrayado (`===`, `---`) que hace encabezado del párrafo de encima, si este va en la
// columna `column`? Devuelve el nivel, o 0.
int underlineLevel(const Line &line, qsizetype column)
{
    static const QRegularExpression re(QStringLiteral("^[ \\t]*(=+|-+)[ \\t]*$"));
    const QRegularExpressionMatch m = re.match(line.body);
    const qsizetype own = line.column();
    if (!m.hasMatch() || own < column || own > column + 3)
        return 0;
    return m.capturedView(1).startsWith(QLatin1Char('=')) ? 1 : 2;
}

// Las líneas de un párrafo en una sola. En un título no hay saltos forzados, y la barra del que
// hubiera se vería; en mitad de un código en línea es una barra.
QString joined(const QStringList &lines)
{
    QString out;
    QList<qsizetype> breaks;  // dónde está la barra de cada uno
    for (const QString &line : lines) {
        if (!out.isEmpty())
            out += QLatin1Char(' ');
        out += line.trimmed();
        qsizetype bars = 0;
        while (bars < line.size() && line.at(line.size() - 1 - bars) == QLatin1Char('\\'))
            ++bars;
        if (bars % 2 == 1)
            breaks.prepend(out.size() - 1);
    }
    if (!breaks.isEmpty() && breaks.first() == out.size() - 1)
        breaks.removeFirst();  // la última línea no tiene salto
    const QList<mdcodespan::Range> code =
        breaks.isEmpty() ? QList<mdcodespan::Range>() : mdcodespan::inlineCode(out);
    for (const qsizetype bar : std::as_const(breaks))
        if (std::none_of(code.begin(), code.end(), [bar](const mdcodespan::Range &range) {
                return range.start <= bar && bar < range.end;
            }))
            out.remove(bar, 1);
    return out;
}

}  // namespace

QString protect(const QString &markdown)
{
    // 1: sangría · 2: almohadillas · 3: espacio · 4: título · 5: almohadillas de cierre
    static const QRegularExpression headingRe(
        QStringLiteral("^( {0,3})(#{1,6})([ \\t]+|$)(.*?)([ \\t]+#+[ \\t]*)?$"));
    static const QRegularExpression emptyRe(
        QStringLiteral("^( {0,3}#{1,6})(?:[ \\t]+#+)?[ \\t]*$"));
    static const QRegularExpression ruleRe(
        QStringLiteral("^ {0,3}(?:(?:-[ \\t]*){3,}|(?:\\*[ \\t]*){3,}|(?:_[ \\t]*){3,})$"));

    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(lines, nullptr, &places);
    const QList<bool> formulas = mdmath::formulaLines(markdown, lines);
    const QList<int> widths = mdtablescan::columns(lines);
    bool changed = false;
    bool afterText = false;  // la línea anterior tiene texto con el que esta podría juntarse
    // El párrafo abierto: sus líneas, dónde está la primera en `out`, lo que lleva delante, en
    // cuántas citas va, en qué columna, y la línea en blanco que lo separe del de antes.
    QStringList paragraph;
    qsizetype firstLine = 0;
    QString before;
    qsizetype quotes = 0;
    qsizetype column = 0;
    qsizetype host = 0;  // dónde empieza el elemento en el que está la cita
    QString separator;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &source = lines.at(i);
        const bool text = places.at(i).kind == mdfence::Tracker::Line::Text
                          && !indented.at(i);
        const Line line(source);
        const bool afterRow = i > 0 && widths.at(i - 1) > 0;  // una fila no es un párrafo: no se subraya
        const mdfence::Place &place = places.at(i);
        const bool plain = place.deep || formulas.at(i);  // no empieza un título ni una raya
        // Pegado a un párrafo, `2. a` es texto suyo.
        const bool items = !place.deep
                           && (!place.afterText
                               || mdfence::interruptsText(line.body, indentOf(line.body)));
        const qsizetype markers = items ? markersLength(source, line.quotes.size()) : 0;
        if (!text || line.blank() || (line.level == 0 && markers == 0 && place.content == 0)) {
            // Con algo dentro: al principio del documento, Qt se salta uno vacío.
            const QRegularExpressionMatch empty =
                text && !plain ? emptyRe.match(source) : QRegularExpressionMatch();
            changed = changed || empty.hasMatch();
            out << (empty.hasMatch() ? empty.captured(1) + QLatin1Char(' ') + mdsentinel::kItemFiller
                                     : source);
            // Puede seguir al párrafo de una cita o de un elemento sin llevar su prefijo.
            const bool follows = text && !line.blank() && afterText && !afterRow && !paragraph.isEmpty()
                                 && (plain || (!headingRe.match(line.body).hasMatch()
                                              && !ruleRe.match(line.body).hasMatch()));
            afterText = text && !line.blank();
            if (follows) {
                paragraph << line.body.mid(indentOf(line.body));
            } else {
                paragraph.clear();
                quotes = 0;
            }
            continue;
        }

        // Dentro de un elemento, la sangría es la suya.
        qsizetype start = markers == 0 && place.content > 0 ? indentOf(line.body) : markers;
        // Tan adentro de un párrafo, las `>` son de su texto.
        qsizetype level = place.deep ? place.quotes : line.level;
        qsizetype ownColumn = place.inner;
        qsizetype ownHost = place.host;
        // La viñeta puede llevar detrás una cita, y esta más viñetas.
        while (markers > 0) {
            const QString rest = line.body.mid(start);
            const int quoted = indentOf(rest) < 4 ? mdfence::quotePrefixLen(rest) : 0;
            if (quoted == 0)
                break;
            if (level == 0)
                ownHost = place.inner;
            level += QStringView{rest}.left(quoted).count(QLatin1Char('>'));
            ownColumn = markersLength(source, line.quotes.size() + start + quoted);
            start += quoted + ownColumn;
        }
        const QString content = place.deep ? source.mid(mdfence::quotePrefixLen(source, place.quotes)) : line.body.mid(start);
        const bool outside = !place.deep && line.level > 0 && mdfence::columnsOf(source, 0, indentOf(source)) < host;
        const bool starts = !afterText || afterRow || markers > 0 || level > quotes || outside;
        // El subrayado tiene que ir en la cita y en el elemento en los que empezó el párrafo.
        const int underline = !starts && !plain && level == quotes ? underlineLevel(line, column) : 0;
        // Un encabezado o una raya se separan solos del texto de alrededor; un párrafo, no. Si abre
        // una cita, la línea en blanco va fuera: una que empiece por `>` a secas la lee mal Qt.
        const QString blank =
            afterText && markers == 0
                ? mdfence::blankLine(source.left(mdfence::quotePrefixLen(source, int(quotes))))
                      + QLatin1Char('\n')
                : QString();
        const QRegularExpressionMatch m = headingRe.match(content);
        if (underline > 0) {
            out.resize(firstLine);
            out << separator + before + kMark + QString::number(underline) + QLatin1Char(' ')
                       + joined(paragraph);
        } else if (!plain && m.hasMatch()) {
            // El espacio de detrás se conserva: sin él, un `_énfasis_` pegado a la marca no
            // se abriría. Las almohadillas de cierre se marcan para quitarlas luego.
            const QString closing = m.captured(5);
            const qsizetype hashes = closing.indexOf(QLatin1Char('#'));
            out << blank + line.quotes + line.body.left(start) + kMark
                       + QString::number(m.capturedLength(2)) + m.captured(3) + m.captured(4)
                       + (hashes < 0 ? QString()
                                     : closing.left(hashes) + kMark + closing.mid(hashes));
        } else if (!plain && ruleRe.match(content).hasMatch()) {
            const QChar sign = content.at(indentOf(content));
            out << blank + line.quotes + line.body.left(start) + kMark
                       + (sign == QLatin1Char('*')   ? kStarRule
                          : sign == QLatin1Char('_') ? kLowRule
                                                     : kRule);
        } else {
            out << source;
            afterText = !content.trimmed().isEmpty();
            if (starts) {
                paragraph.clear();
                firstLine = out.size() - 1;
                separator = blank;
                before = line.quotes + line.body.left(start);
                quotes = level;
                column = ownColumn;
                host = ownHost;
            }
            if (afterText)
                paragraph << content.mid(indentOf(content));
            continue;
        }
        paragraph.clear();
        quotes = 0;
        if (i + 1 < lines.size()) {
            const Line next(lines.at(i + 1));
            // Una lista de dentro se separa sola si puede ir pegada a un párrafo. Una viñeta tan
            // sangrada es código: detrás de un encabezado no sigue a ningún párrafo.
            const bool alone = !indented.at(i + 1) && markersLength(next.source, next.quotes.size()) > 0
                               && (places.at(i + 1).content < place.inner
                                   || mdfence::interruptsText(next.body, indentOf(next.body)));
            if (!next.blank() && !alone) {  // fuera de la cita que se abra, como arriba
                const int quoted = indented.at(i + 1) ? qMin(int(level), places.at(i + 1).quotes) : int(level);
                out << mdfence::blankLine(next.source.left(mdfence::quotePrefixLen(next.source, quoted)));
            }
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
            const int digit = i + 1 < text.size() ? text.at(i + 1).digitValue() : -1;
            return digit >= 0 && digit <= 6 ? digit : -1;
        };
        const auto isRule = [&text](qsizetype i) {
            const QChar kind = i + 1 < text.size() ? text.at(i + 1) : QChar();
            return kind == kRule || kind == kStarRule || kind == kLowRule;
        };
        const bool code = b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
                          || b.blockFormat().nonBreakableLines();
        const int level = !code && text.startsWith(kMark) ? levelAt(0) : -1;
        const auto replace = [&](qsizetype from, qsizetype length, const QString &with) {
            c.setPosition(b.position() + int(from));
            c.setPosition(b.position() + int(from + length), QTextCursor::KeepAnchor);
            c.insertText(with);
            text = b.text();
        };
        if (!code && text.startsWith(kMark) && isRule(0) && text.size() == 2) {
            replace(0, 2, QString());
            QTextBlockFormat rule;
            rule.setProperty(QTextFormat::BlockTrailingHorizontalRulerWidth,
                             QTextLength(QTextLength::PercentageLength, 100));
            QTextCursor(b).mergeBlockFormat(rule);
        }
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
            if (isRule(i)) {
                const QChar kind = text.at(i + 1);
                replace(i, 2, QString(3, QLatin1Char(kind == kStarRule  ? '*'
                                                     : kind == kLowRule ? '_' : '-')));
                continue;
            }
            const int hashes = levelAt(i);
            replace(i, hashes >= 0 ? 2 : 1, QString(qMax(0, hashes), QLatin1Char('#')));
        }
    }
}

void replaceWithSentinels(QTextDocument *clone)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        QTextBlockFormat format = b.blockFormat();
        const int level = format.headingLevel();
        const bool rule = format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        // El de un elemento lo escribe bien Qt; el que va debajo, no.
        const bool nested = format.intProperty(QTextFormat::BlockQuoteLevel) > 0
                            || (format.indent() > 0 && !b.textList());
        // Y detrás de uno sin texto no acaba la línea: lo siguiente pasaba a ser el título.
        const bool empty = level > 0 && !b.textList() && b.text().trimmed().isEmpty();
        // Y una raya con más sangría debajo (un elemento al que se le ha quitado la viñeta) se la salta.
        const bool skipped = rule && b.next().isValid() && b.next().blockFormat().indent() > format.indent();
        if ((level < 1 && !rule) || !(nested || empty || skipped || (rule && b.textList())))
            continue;
        QTextCursor c(b);
        if (rule) {
            // Detrás de una casilla no hay rayas, solo texto.
            format.setMarker(QTextBlockFormat::MarkerType::NoMarker);
            format.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
            c.setBlockFormat(format);
            c.insertText(QString(kMark) + (b.textList() ? kItemRule : kRule), QTextCharFormat());
        } else {
            c.insertText(kMark + QString::number(level) + QLatin1Char(' '), QTextCharFormat());
        }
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
        const QChar kind = i + 1 < markdown.size() ? markdown.at(i + 1) : QChar();
        out += kind == kRule       ? QStringLiteral("- - -")
               : kind == kItemRule ? QStringLiteral("___")
                                   : QString(kind.digitValue(), QLatin1Char('#'));
        last = i + 2;
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

}  // namespace mdnestedheading
