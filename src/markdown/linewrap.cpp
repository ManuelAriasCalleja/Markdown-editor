/// \file
/// \brief Implementación de la reparación de los saltos de línea de `toMarkdown`.

#include "linewrap.h"

#include <algorithm>

#include <QList>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "admonitions.h"
#include "fencescan.h"
#include "hardbreaks.h"
#include "listprefix.h"
#include "literalescapes.h"
#include "rawhtml.h"
#include "sentinels.h"

namespace mdwrap {

namespace {

constexpr QChar kGap = mdsentinel::kWordGap;
constexpr QChar kHard = mdsentinel::kHardSpace;

bool isLineSeparator(QChar c)
{
    return c == QChar::LineSeparator;
}

// Un espacio que no es del texto: ver `withBreaks`. Ninguna otra cosa deja esas dos seguidas y
// un espacio detrás.
const QString kFalseSpace = QString(kHard) + QString(kGap) + QLatin1Char(' ');

// Al principio de un trozo con otro formato, y de cada línea de las suyas, el escritor escapa lo que
// en una línea de verdad sería una lista o un título. Aquí no lo es, y la barra se quedaba.
QString withoutStart(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("^\\s*(?=[-+*#]|\\d+[.)])"));
    const QRegularExpressionMatch m = re.match(text);
    return m.hasMatch() ? QString(text).insert(m.capturedStart(), mdsentinel::kNotFirst) : text;
}

// ¿Se puede partir `text` delante de `at`? No dentro de un par, ni entre una marca y su número o
// lo que escapa.
bool splitsAt(const QString &text, qsizetype at)
{
    if (text.at(at).isLowSurrogate() || text.at(at - 1) == mdsentinel::kBackslash
        || text.at(at - 1) == mdsentinel::kNoEscape || text.at(at - 1) == QLatin1Char('['))
        return false;
    const QStringView around = QStringView{text}.mid(qMax(qsizetype(0), at - 8), 16);
    return std::none_of(around.begin(), around.end(), [](QChar c) {
        return mdsentinel::isMark(c) && c != mdsentinel::kBackslash && c != mdsentinel::kNoEscape;
    });
}

// Con una palabra más larga que la línea, el escritor pierde una letra cada vez que la parte
// (también en un texto en chino, que no lleva espacios). Se le dan espacios donde hacerlo.
QString withBreaks(const QString &text)
{
    constexpr qsizetype kLetters = 30;  // con las barras de escape, el doble como mucho
    if (text.size() < kLetters)
        return text;
    QString out;
    qsizetype start = 0;  // de la palabra, o de lo que queda de ella
    qsizetype marks = 0;  // las barras que Qt no ve: al reabrir pueden ser otras, y el sitio, el mismo
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char(' ') || isLineSeparator(text.at(i))) {
            start = i + 1;
            marks = 0;
        } else if (text.at(i) == mdsentinel::kBackslash) {
            ++marks;
        } else if (i - start - marks >= kLetters && splitsAt(text, i)
                   && ((text.at(i - 1).isLetterOrNumber() && text.at(i).isLetterOrNumber())
                       || i - start - marks >= kLetters + 10)) {
            out += kFalseSpace + QString(mdsentinel::kNotFirst);
            start = i;
            marks = 0;
        }
        out += text.at(i);
    }
    return out;
}

// Una línea que Qt escribe sin que haya un párrafo dentro: sus espacios no llevan marca.
bool isStructure(const QString &line)
{
    static const QRegularExpression re(QStringLiteral("^[ >]*(?:- - -|\\|.*\\|) *$"));
    return !line.contains(kGap) && re.match(line).hasMatch();
}

// ¿Sería otra cosa una línea que empezara por esta palabra? (una lista, un encabezado, una
// cita, una regla, una tabla, una valla, el subrayado de un título, una nota al pie)
bool opensBlock(const QString &word)
{
    static const QRegularExpression re(QStringLiteral(
        "^(?:(?:[-+*_]|\\d{1,9}[.)]|#{1,6})(?:\\t|$)|>|\\||```|~~~|\\[\\^|[-=*_:|]+$)"));
    return re.match(word).hasMatch() || mdhtml::opensBlock(word);
}

QString leading(const QString &line)
{
    qsizetype i = 0;
    while (i < line.size() && (line.at(i) == QLatin1Char(' ') || line.at(i) == QLatin1Char('>')))
        ++i;
    return line.left(i);
}

bool isBlank(const QString &line)
{
    return leading(line).size() == line.size();
}

// Las citas en las que están las dos líneas, para la línea en blanco que va entre ellas.
QString commonQuotes(const QString &a, const QString &b)
{
    const QString before = leading(a);
    const QString after = leading(b);
    qsizetype common = 0;
    while (common < qMin(before.size(), after.size()) && before.at(common) == after.at(common))
        ++common;
    return common == 0 ? QString() : before.left(before.lastIndexOf(QLatin1Char('>'), common - 1) + 1);
}

// Entre una tabla de un elemento de lista y lo de alrededor, una sola línea en blanco, sin los párrafos de
// separación: con ellos en medio no se sabría en qué cita va.
void joinAroundRows(QStringList &lines, QList<bool> &moved, QList<bool> &code, const QList<bool> &rows)
{
    const auto isGap = [](const QString &line) {
        return isBlank(QString(line).remove(mdsentinel::kBlockSeparator));
    };
    QStringList out;
    QList<bool> outMoved;
    QList<bool> outCode;
    for (qsizetype i = 0; i < lines.size();) {
        qsizetype next = i;
        while (next < lines.size() && isGap(lines.at(next)))
            ++next;
        if (next > i && i > 0 && next < lines.size() && (rows.at(i - 1) || rows.at(next))) {
            out << commonQuotes(lines.at(i - 1), lines.at(next));
            outMoved << false;
            outCode << false;
            i = next;
        }
        out << lines.at(i);
        outMoved << moved.at(i);
        outCode << code.at(i);
        ++i;
    }
    lines = out;
    moved = outMoved;
    code = outCode;
}

// Una línea en blanco entre dos bloques es de las citas en las que están los dos. Las de un código son suyas,
// y una que solo lleve `>` no está en blanco.
void fitBlankLines(QStringList &lines, const QList<bool> &moved, const QList<bool> &code)
{
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (code.at(i) || !isBlank(lines.at(i)))
            continue;
        qsizetype next = i;
        while (next < lines.size() && !code.at(next) && isBlank(lines.at(next)))
            ++next;
        if (i > 0 && next < lines.size() && (moved.at(i - 1) || moved.at(next))) {
            const QString quotes = commonQuotes(lines.at(i - 1), lines.at(next));
            // Entre dos citas distintas llega hasta la segunda, que es como la escribe Qt si había ya una
            // línea en blanco: el archivo no tiene que cambiar al guardarlo otra vez.
            const int level = int(quotes.count(QLatin1Char('>')));
            const qsizetype opens = level == 0 ? -1 : mdfence::quotePrefixLen(lines.at(next), level);
            const bool opened = opens > 0 && mdfence::quotePrefixLen(lines.at(i - 1)) > opens && mdfence::quotePrefixLen(lines.at(next)) > opens;
            const QString blank =
                opened ? lines.at(next).left(lines.at(next).indexOf(QLatin1Char('>'), opens)) : quotes;
            for (qsizetype k = i; k < next; ++k)
                if (lines.at(k).trimmed() != quotes || (opened && lines.at(k) == quotes))
                    lines[k] = blank;
        }
        i = next;
    }
}

// Un párrafo sin nada de una cita no se lee al reabrir: de las líneas en blanco seguidas vale una, la que
// esté en menos citas.
void joinQuoteBlanks(QStringList &lines, const QList<bool> &code)
{
    static const QRegularExpression blankRe(QStringLiteral("^[ >]*$"));
    QStringList out;
    out.reserve(lines.size());
    bool blank = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const bool before = blank;
        blank = !code.at(i) && blankRe.match(line).hasMatch();
        const bool quoted = blank && before && (line.contains(QLatin1Char('>')) || out.last().contains(QLatin1Char('>')));
        if (!quoted)
            out << line;
        else if (line.count(QLatin1Char('>')) < out.last().count(QLatin1Char('>')))
            out.last() = line;
    }
    lines = out;
}

// En un párrafo sangrado (el segundo de un elemento de lista), el escritor repite la sangría
// cada vez que cambia el formato. Los espacios del texto llevan todos su marca detrás; los de
// una dirección o de la descripción de una imagen, no, y esos no se tocan.
QString withoutPadding(const QString &text)
{
    static const QRegularExpression re(
        QStringLiteral("((?<![\\\\\\x{FDEA}])\\[(?:[\\\\\\x{FDEA}].|[^\\]\\[\\n])*\\]\\([^)\\n]*\\))|(?<=[^\\s>]|[^\\s>]>) {2,}(\\x{FFFF}(?!\\x{FFFF}))?"));
    static const QRegularExpression markerRe(QStringLiteral(
        "^[ >]*(?:(?:[-*+]|\\d+[.)]) +(?:\\[[ xX]\\] +)?)?"));
    static const QRegularExpression headingRe(QStringLiteral("^#{1,6} "));
    if (headingRe.match(text).hasMatch())
        return text;  // sus espacios no llevan marca
    const qsizetype start = markerRe.match(text).capturedEnd();
    QString out = text.left(start);
    qsizetype last = start;
    QRegularExpressionMatchIterator it = re.globalMatch(text, start);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        if (m.hasCaptured(1))
            continue;
        out += QStringView{text}.mid(last, m.capturedStart() - last);
        if (m.hasCaptured(2))
            out += QLatin1Char(' ') + QString(kGap);
        last = m.capturedEnd();
    }
    out += QStringView{text}.mid(last);
    return out;
}

// Un párrafo escrito en varias líneas, en una. Quedan las marcas de los espacios.
QString join(const QStringList &lines)
{
    const QString end(2, kGap);
    QString out = lines.first();
    const int quotes = int(leading(out).count(QLatin1Char('>')));
    for (qsizetype i = 1; i < lines.size(); ++i) {
        const QString text = mdlistprefix::withoutPrefix(lines.at(i), quotes);
        // La marca va detrás de su espacio: si la línea empieza por una, el salto ocupa el sitio
        // del espacio. Si no, sobra.
        if (text.startsWith(kGap) && text != end)
            out += QLatin1Char(' ');
        out += text;
    }
    out = withoutPadding(out);
    out.remove(out.lastIndexOf(end), 2);
    static const QRegularExpression emptyItemRe(QStringLiteral("^([ >]*(?:[-*+]|\\d+[.)])) +$"));
    out.replace(emptyItemRe, QStringLiteral("\\1"));
    if (out.contains(mdsentinel::kNestedHeading))
        out.remove(kGap);  // un encabezado no puede ocupar dos líneas
    return out;
}

// Un tramo sin cambios de formato: las marcas con las que empieza y el texto de detrás.
struct Run {
    qsizetype start = 0;
    qsizetype marks = 0;
    qsizetype end = 0;
};

QList<Run> runsOf(const QString &text)
{
    // Lo escapado y los enlaces, para saltárselos · 1: comillas invertidas · 2: otras marcas
    static const QRegularExpression re(QStringLiteral(
        "\\\\.|\\[[^\\]]*\\]\\([^)]*\\)|(`+)|(\\*+|~~|(?<!\\w)_(?=\\S)|(?<=\\S)_(?!\\w))"));
    QList<Run> runs{Run{}};
    QString code;  // las comillas que cierran el código en el que se está
    QRegularExpressionMatchIterator it = re.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        if (!m.hasCaptured(1) && !m.hasCaptured(2))
            continue;
        if (!code.isEmpty() && m.captured() != code)
            continue;
        if (m.hasCaptured(1))
            code = code.isEmpty() ? m.captured() : QString();
        Run &last = runs.last();
        if (last.start + last.marks == m.capturedStart()) {
            last.marks += m.capturedLength();
        } else {
            last.end = m.capturedStart();
            runs << Run{m.capturedStart(), m.capturedLength(), 0};
        }
    }
    runs.last().end = text.size();
    return runs;
}

// Qué espacios de `gaps` se cambian por saltos. Las cuentas son las del escritor de Qt, con sus
// rarezas (no cuenta las marcas que abren el tramo en el que parte), para que un archivo que ya
// se guardó con él salga igual. Solo es otro el sitio cuando él partía donde no hay un espacio.
QList<qsizetype> breaksOf(const QString &text, const QList<qsizetype> &gaps, qsizetype indent)
{
    constexpr qsizetype kColumns = 80;
    QList<qsizetype> breaks;
    qsizetype origin = 0;  // dónde estaría la columna cero de esta línea
    const QList<Run> runs = runsOf(text);
    for (const Run &run : runs) {
        if (run.end - origin + run.marks <= kColumns)
            continue;
        while (true) {
            const bool starts = breaks.isEmpty() || breaks.last() < run.start;
            const qsizetype limit = origin + kColumns + (starts ? run.marks : 0);
            if (run.end <= limit)
                break;
            const auto after = std::upper_bound(gaps.begin(), gaps.end(),
                                                breaks.isEmpty() ? -1 : breaks.last());
            auto best = std::lower_bound(after, gaps.end(), limit);
            if (best != after)
                --best;  // el último que cabe; si no cabe ninguno, el primero que haya
            if (best == gaps.end() || *best >= run.end)
                break;
            breaks << *best;
            origin = *best + 1 - indent;
        }
    }
    return breaks;
}

}  // namespace

QString insert(QTextDocument *clone)
{
    constexpr qsizetype kLongest = 4000;
    constexpr int PieceProperty = QTextFormat::UserProperty + 90;
    struct Piece {
        int position;
        int length;
        QString text;
        QTextCharFormat format;
    };
    QList<Piece> pieces;
    QString hardSpaces;
    if (!clone)
        return hardSpaces;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (b.length() < 2 || format.nonBreakableLines()
            || format.hasProperty(QTextFormat::BlockCodeLanguage)
            || format.hasProperty(QTextFormat::BlockCodeFence))
            continue;
        const bool cell = QTextCursor(b).currentTable();
        bool first = true;  // ¿no hay nada escrito delante?
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const bool start = first;
            first = first && QStringView{fragment.text()}.trimmed().isEmpty();
            // Un enlace va entero en una línea, como lo escribe Qt.
            if (fragment.charFormat().isImageFormat() || fragment.charFormat().isAnchor())
                continue;
            const QString source = fragment.text();
            QString text;
            // Los encabezados y las celdas no los parte: basta con saber dónde acaban.
            if (cell || format.headingLevel() > 0) {
                text = start ? source : withoutStart(source);
                if (text != source)
                    pieces.append({fragment.position(), fragment.length(), text, fragment.charFormat()});
                continue;
            }
            for (const QChar c : source) {
                if (c == QLatin1Char(' ') || isLineSeparator(c)) {
                    text += c;
                    text += kGap;
                } else if (c.isSpace()) {
                    hardSpaces += c;
                    text += kHard;
                } else {
                    text += c;
                }
            }
            // Unas líneas cortas seguidas son para él una palabra larga.
            text = withBreaks(mdhardbreak::insertBeforeMarks(text, kFalseSpace));
            if (!start)
                text = withoutStart(text);
            // Qt repasa el trozo entero en cada línea que escribe: uno muy largo va partido en varios.
            QTextCharFormat format = fragment.charFormat();
            int position = fragment.position();
            int length = fragment.length();
            for (bool odd = true;; odd = !odd) {
                const qsizetype gap = text.size() > 2 * kLongest ? text.indexOf(kGap, kLongest) : -1;
                if (gap < 0)
                    break;
                pieces.append({position, length, text.left(gap + 1), format});
                position += length;
                length = 0;
                text = withoutStart(text.mid(gap + 1));
                format.setProperty(PieceProperty, odd);  // distinto del anterior, o Qt los uniría
            }
            if (text != source)
                pieces.append({position, length, text, format});
        }
        if (!cell)
            pieces.append({b.position() + b.length() - 1, 0, QString(2, kGap), QTextCharFormat()});
    }
    QTextCursor c(clone);
    c.beginEditBlock();
    for (qsizetype i = pieces.size() - 1; i >= 0; --i) {
        const Piece &piece = pieces.at(i);
        c.setPosition(piece.position);
        c.setPosition(piece.position + piece.length, QTextCursor::KeepAnchor);
        c.insertText(piece.text, piece.format);
    }
    c.endEditBlock();
    return hardSpaces;
}

QString remove(const QString &markdown, const QString &hardSpaces,
               const mdlistprefix::Blocks &lists)
{
    // Una palabra más larga que la línea también la parte, y podría hacerlo por una marca.
    static const QRegularExpression brokenTagRe(
        QStringLiteral("([\\x{FDEF}][0-9]*)\\n[ >]*(?=[0-9]*[\\x{FDEF}])"));
    static const QRegularExpression brokenEndRe(
        QStringLiteral("(\\x{FFFF})\\n[ >]*(?=\\x{FFFF}(?:\\n|$))"));
    QString source = markdown;
    static const QRegularExpression falseSpaceRe(
        QStringLiteral("\\x{FDE2}\\x{FFFF}(?: |\\n[ >]*)"));
    source.remove(falseSpaceRe).remove(mdsentinel::kNotFirst);
    source.replace(brokenTagRe, QStringLiteral("\\1")).replace(brokenEndRe, QStringLiteral("\\1"));

    const QString end(2, kGap);
    const QStringList lines = source.split(QLatin1Char('\n'));
    QList<bool> text;  // ¿podría ser de un párrafo?
    QList<bool> code;  // ¿es de un bloque de código, y no su cierre?
    text.reserve(lines.size());
    code.reserve(lines.size());
    mdfence::Tracker tracker;
    for (const QString &line : lines) {
        const mdfence::Tracker::Line kind = tracker.feed(line);
        text << (kind == mdfence::Tracker::Line::Text && !isStructure(line) && !isBlank(line));
        code << (kind == mdfence::Tracker::Line::Opens || kind == mdfence::Tracker::Line::Code);
    }

    QStringList out;
    QList<bool> moved;  // ¿se le ha cambiado el prefijo a esa línea?
    QList<bool> fenced;  // ¿es de un bloque de código?
    QList<bool> rows;   // ¿es de una tabla de un elemento de lista?
    out.reserve(lines.size());
    moved.reserve(lines.size());
    mdlistprefix::Writer writer(lists);
    for (qsizetype i = 0; i < lines.size();) {
        qsizetype last = i;
        const bool fence = code.at(i);
        while (last + 1 < lines.size()
               && (fence ? code.at(last)
                         : text.at(last) && !lines.at(last).contains(end) && text.at(last + 1)))
            ++last;
        const QStringList part = lines.mid(i, last - i + 1);
        QStringList written = part;
        if (fence)
            written = writer.fence(part);
        else if (lines.at(last).contains(end))
            written = QStringList{join(writer.text(part))};
        else if (!text.at(i))
            written = QStringList{writer.row(part.first())};
        while (writer.joined() && !out.isEmpty() && isBlank(out.last())) {
            out.removeLast();
            moved.removeLast();
            rows.removeLast();
            fenced.removeLast();
        }
        const bool changed = leading(written.first()) != leading(part.first());
        for (const QString &line : std::as_const(written)) {
            out << line;
            moved << changed;
            rows << writer.inTable();
            fenced << fence;
        }
        i = last + 1;
    }
    if (rows.contains(true))
        joinAroundRows(out, moved, fenced, rows);
    fitBlankLines(out, moved, fenced);
    joinQuoteBlanks(out, fenced);
    QString md = out.join(QLatin1Char('\n'));
    qsizetype next = 0;
    for (qsizetype i = md.indexOf(kHard); i >= 0; i = md.indexOf(kHard, i + 1))
        md[i] = next < hardSpaces.size() ? hardSpaces.at(next++) : QLatin1Char(' ');
    return md;
}

namespace {

// ¿No puede partirse un párrafo detrás de `text`, que es su principio? Con una etiqueta sola sería un
// bloque de HTML, y con solo el rótulo de una nota al pie, la línea siguiente ya no sería de ella.
bool mustGoOn(QStringView text)
{
    static const QRegularExpression noteRe(QStringLiteral("^\\[\\^[^\\]\\s]+\\]: *"));
    if (const qsizetype label = text.startsWith(QLatin1String("[^")) ? noteRe.matchView(text).capturedLength() : 0) {
        text = text.mid(label);
        if (text.isEmpty())
            return true;
    }
    return mdhtml::isLoneTag(text);
}

// Una línea del documento, partida a 80 columnas. `prefix` es lo que llevan las siguientes, y `first`
// dice si es la que empieza el párrafo.
QString wrapped(const QString &line, const QString &prefix, bool first)
{
    // Partido, un `[[Nota larga]]` no se lee en Obsidian, y el título de uno de sus avisos perdería lo de detrás.
    if (first && prefix.contains(QLatin1Char('>')) && mdadmonition::isForeignTitle(line.mid(prefix.size())))
        return QString(line).remove(kGap);
    const QStringList words = line.split(QLatin1Char(' ') + QString(kGap));
    QString text = words.first();
    QList<qsizetype> gaps;  // los espacios que pueden ser un salto
    for (qsizetype i = 1; i < words.size(); ++i) {
        // Tras dos espacios o una barra, sería un salto duro.
        if (!words.at(i).isEmpty() && !text.endsWith(QLatin1Char(' '))
            && !text.endsWith(QLatin1Char('\\')) && !opensBlock(words.at(i))
            && text.size() > prefix.size()
            && !(first && mustGoOn(QStringView{text}.mid(prefix.size()))))
            gaps << text.size();
        text += QLatin1Char(' ') + words.at(i);
    }
    const auto wikiLinks = mdescape::wikiLinksIn(text);
    auto link = wikiLinks.cbegin();  // los dos van por orden
    gaps.removeIf([&](qsizetype at) {
        while (link != wikiLinks.cend() && link->second <= at)
            ++link;
        return link != wikiLinks.cend() && link->first < at;
    });
    QString out;
    qsizetype last = 0;
    const QList<qsizetype> breaks = breaksOf(text, gaps, prefix.size());
    for (const qsizetype at : breaks) {
        out += QStringView{text}.mid(last, at - last);
        out += QLatin1Char('\n') + prefix;
        last = at + 1;
    }
    out += QStringView{text}.mid(last);
    return out;
}

// Lo que va detrás de un salto forzado empieza una línea, y podría pasar a ser otra cosa. También la
// primera línea del párrafo, si es solo un signo: Qt no la escapa, porque para él sigue.
QString escapedStart(const QString &text, bool first = false)
{
    static const QRegularExpression numberRe(QStringLiteral("^(\\d{1,9})([.)])(?=[ \\t]|$)"));
    QString written;
    if (const qsizetype mark = mdhardbreak::next(text, 0, &written); mark >= 0) {
        const QString own = text.left(mark);
        // Con una barra detrás no es una lista ni un título, y hay signos que no cortan un párrafo.
        if (mdhardbreak::isLoneSign(own, !first))
            return written.startsWith(QLatin1Char('\\')) || (!first && mdhardbreak::staysInParagraph(own))
                       ? text : escapedStart(own) + text.mid(mark);
    }
    if (first)
        return text;
    if (const QRegularExpressionMatch m = numberRe.match(text); m.hasMatch())
        return m.captured(1) + QLatin1Char('\\') + text.mid(m.capturedStart(2));
    static const QRegularExpression noteRe(QStringLiteral("^\\[\\^[^\\]\\s]+\\]:"));
    if (noteRe.match(text).hasMatch())
        return QLatin1Char('\\') + text;  // sería la definición de una nota
    const QString word = text.section(QLatin1Char(' '), 0, 0);
    if (opensBlock(word) && word.startsWith(QLatin1Char('<')))
        return QString(4, QLatin1Char(' ')) + text;  // tan adentro no empieza un bloque de HTML
    if (!opensBlock(word) || word.startsWith(QLatin1Char('[')))
        return text;
    return QLatin1Char('\\') + text;
}

}  // namespace

QString wrap(const QString &markdown)
{
    static const QRegularExpression markerRe(QStringLiteral("^(?:[-*+]|\\d+[.)]) +"));
    QStringList lines = markdown.split(QLatin1Char('\n'));
    for (QString &line : lines) {
        QString written;
        qsizetype mark = mdhardbreak::next(line, 0, &written);
        if (!line.contains(kGap) && mark < 0)
            continue;
        QString prefix = leading(line);
        const QRegularExpressionMatch marker =
            markerRe.matchView(QStringView{line}.mid(prefix.size()));
        prefix += QString(marker.capturedLength(), QLatin1Char(' '));

        QString out;
        QString part = line.left(prefix.size()) + escapedStart(line.mid(prefix.size()), true);
        QStringList rows;
        QStringList own;  // lo mismo, sin el prefijo
        QStringList ends;
        for (qsizetype from = 0;;) {
            mark = mdhardbreak::next(part, from, &written);
            // Con su marca: lo que hay que escapar depende de cómo acabe la línea.
            const qsizetype end = mark < 0 ? part.size() : mark + mdhardbreak::kMarkLength;
            const QString row = part.mid(from, end - from);
            // Detrás de un comentario ya cerrado, los cuatro espacios serían un bloque de código.
            const bool over = from > 0 && row.startsWith(QLatin1Char('<')) && mdhtml::isClosed(own);
            rows << (from == 0 ? row : prefix + (over ? row : escapedStart(row)));
            own << (from == 0 ? row.mid(prefix.size()) : row);
            if (mark < 0)
                break;
            rows.last().chop(mdhardbreak::kMarkLength);
            own.last().chop(mdhardbreak::kMarkLength);
            ends << written;
            from = end;
        }
        for (qsizetype i = 0; i < ends.size(); ++i)
            out += wrapped(rows.at(i), prefix, i == 0) + ends.at(i);
        line = out + wrapped(rows.constLast(), prefix, ends.isEmpty());
    }
    // Ninguna marca puede llegar al archivo, pase lo que pase con un texto raro.
    // Menos la del esquema, que la ha puesto quien pide el texto y la busca en él, y la que quita
    // después mdseparator::joinItems.
    static const QRegularExpression marksRe(
        QStringLiteral("[\\x{FDD0}-\\x{FDE6}\\x{FDE8}-\\x{FDEA}\\x{FDEC}-\\x{FDEF}\\x{FFFE}\\x{FFFF}]"));
    return lines.join(QLatin1Char('\n')).remove(marksRe);
}

}  // namespace mdwrap
