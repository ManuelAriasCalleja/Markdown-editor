/// \file
/// \brief Implementación del reconocimiento de bloques de código vallados.

#include "fencescan.h"

#include <algorithm>

#include <QStringList>
#include <QRegularExpression>

#include "memo.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "tablescan.h"

namespace mdfence {

namespace {

// Posición del primer carácter no blanco (tras la sangría) de la línea.
int firstNonSpace(const QString &line)
{
    int i = 0;
    while (i < line.size()
           && (line.at(i) == QLatin1Char(' ') || line.at(i) == QLatin1Char('\t')))
        ++i;
    return i;
}

// Un `- - -` no es un elemento de lista.
const QRegularExpression &ruleRe()
{
    static const QRegularExpression re(QStringLiteral("^ {0,3}(?:(?:-[ \\t]*){3,}|(?:\\*[ \\t]*){3,})$"));
    return re;
}

QRegularExpressionMatch markerAt(const QString &line, qsizetype from)
{
    static const QRegularExpression re(QStringLiteral("(?:[-*+]|(\\d{1,9})[.)])(?:([ \\t]+)|$)"));
    return re.match(line, from, QRegularExpression::NormalMatch,
                    QRegularExpression::AnchorAtOffsetMatchOption);
}

// La columna en la que se está tras los blancos `from`..`to` de la línea.
qsizetype columnAt(const QString &line, qsizetype from, qsizetype to, qsizetype column)
{
    for (qsizetype i = from; i < to; ++i)
        column = line.at(i) == QLatin1Char('\t') ? column - column % 4 + 4 : column + 1;
    return column;
}

// Lo que dice una línea de las de debajo, vista desde dentro de `level` citas.
enum class ListHint { Item, Outside, Same };

ListHint listHint(const QString &line, int level)
{
    static const QRegularExpression itemRe(
        QStringLiteral("^ {0,3}(?:[-*+]|\\d{1,9}[.)])[ \\t]"));
    const int prefix = quotePrefixLen(line, level);
    QString body = line.mid(prefix);
    if (const int blanks = firstNonSpace(body); QStringView{body}.left(blanks).contains(QLatin1Char('\t')))
        body.replace(0, blanks, QString(columnsOf(line, prefix, prefix + blanks), QLatin1Char(' ')));
    const bool within = QStringView{line}.left(prefix).count(QLatin1Char('>')) == level;
    if (!within || ruleRe().match(body).hasMatch())
        return body.trimmed().isEmpty() ? ListHint::Same : ListHint::Outside;
    if (itemRe.match(body).hasMatch())
        return ListHint::Item;
    return body.isEmpty() || body.at(0).isSpace() ? ListHint::Same : ListHint::Outside;
}

}  // namespace

qsizetype columnsOf(const QString &line, qsizetype from, qsizetype to)
{
    const qsizetype start = columnAt(line, 0, from, 0);
    // El blanco que sigue a una `>` es de la cita, y de un tabulador es una de sus columnas.
    const bool shared = from > 0 && from < to && line.at(from - 1) == QLatin1Char('>')
                        && line.at(from) == QLatin1Char('\t');
    return columnAt(line, from, to, start) - start - (shared ? 1 : 0);
}

int quotePrefixLen(const QString &line, int most)
{
    int i = 0;
    for (int n = 0; most < 0 || n < most; ++n) {
        int j = i;
        while (j < line.size()
               && (line.at(j) == QLatin1Char(' ') || line.at(j) == QLatin1Char('\t')))
            ++j;
        if (j < line.size() && line.at(j) == QLatin1Char('>')) {
            ++j;
            if (j < line.size() && line.at(j) == QLatin1Char(' '))
                ++j;  // un único espacio tras `>`
            i = j;
        } else {
            break;
        }
    }
    return i;
}

bool insideList(const QStringList &lines, qsizetype i)
{
    while (--i >= 0) {
        const ListHint hint = listHint(lines.at(i), 0);
        if (hint != ListHint::Same)
            return hint == ListHint::Item;
    }
    return false;
}

QList<bool> insideList(const QStringList &lines)
{
    QList<bool> out;
    out.reserve(lines.size());
    QList<bool> inside{false};  // en cada nivel de cita
    for (const QString &line : lines) {
        const int level =
            int(QStringView{line}.left(quotePrefixLen(line)).count(QLatin1Char('>')));
        const bool blank = level == 0 && line.trimmed().isEmpty();
        while (!blank && inside.size() > level + 1)
            inside.removeLast();
        while (inside.size() < level + 1)
            inside << false;
        out << inside.last();
        for (int n = 0; !blank && n <= level; ++n) {
            const ListHint hint = listHint(line, n);
            if (hint != ListHint::Same)
                inside[n] = hint == ListHint::Item;
        }
    }
    return out;
}

QString blankLine(QString prefix)
{
    while (!prefix.isEmpty() && prefix.back().isSpace())
        prefix.chop(1);
    return prefix;
}

qsizetype markerLen(const QString &line, qsizetype from)
{
    const QRegularExpressionMatch m = markerAt(line, from);
    if (!m.hasMatch() || ruleRe().match(line.mid(from)).hasMatch())
        return 0;
    // Con más de cuatro columnas de blancos, lo de detrás es código, y solo una es de la viñeta.
    if (columnsOf(line, m.capturedStart(2), m.capturedEnd(2)) > 4 && m.capturedEnd() < line.size())
        return m.capturedStart(2) + 1 - from;
    return m.capturedLength();
}

bool isBareBullet(const QString &line)
{
    static const QRegularExpression re(
        QStringLiteral("^(?:[ \\t>]*(?:[-*+]|\\d{1,9}[.)])(?=[ \\t%1]|$))+[ \\t>%1]*$").arg(mdsentinel::kItemFiller));
    static const QRegularExpression lastIsRuleRe(
        QStringLiteral("(?:^|[ \\t>])(?:(?:-[ \\t]*+){3,}|(?:\\*[ \\t]*+){3,})$"));
    return re.match(line).hasMatch() && !lastIsRuleRe.match(line).hasMatch();
}

QString withoutMarkers(QString item)
{
    static const QRegularExpression markerRe(QStringLiteral("[^ \\t>]"));
    return item.replace(markerRe, QStringLiteral(" "));
}

bool interruptsText(const QString &line, qsizetype from)
{
    const QRegularExpressionMatch m = markerAt(line, from);
    return m.hasMatch() && m.capturedEnd() < line.size()
           && (!m.hasCaptured(1) || m.capturedView(1).toInt() == 1);
}

namespace {

// Lo que se sabe de cada línea.
struct Analysis {
    QList<bool> code;
    QList<bool> continuations;
    QList<Place> places;
};

Analysis analyze(const QStringList &lines)
{
    Analysis result{QList<bool>(lines.size(), false), QList<bool>(lines.size(), false), QList<Place>(lines.size())};
    QList<bool> &out = result.code;
    QList<bool> &continuations = result.continuations;
    QList<Place> &places = result.places;
    static const QRegularExpression notTextRe(
        QStringLiteral("^ *(?:#{1,6}(?:[ \\t]|$)|(?:[-*_][ \\t]*){3,}$)"));
    // La raya de debajo de un título.
    static const QRegularExpression underlineRe(QStringLiteral("^[ \\t]*(?:=+|-+)[ \\t]*$"));
    static const QRegularExpression noteRe(
        QStringLiteral("^\\[\\^[^\\]\\s]+\\][:%1]").arg(mdsentinel::kFootnoteColon));
    Tracker tracker;
    QList<qsizetype> items;  // dónde empieza el contenido de cada elemento abierto
    int quotes = 0;
    QList<QList<qsizetype>> outer;  // los que lo estaban fuera de cada una de las citas
    QList<qsizetype> deepest;  // hasta dónde puede ir la `>` de cada una, si es la de una nota al pie
    bool hollow = false;  // ¿la línea de antes es una viñeta sin nada?
    bool ended = false;  // ¿y además la sigue una en blanco? Entonces el elemento ya ha acabado
    bool note = false;  // ¿se está en el párrafo de una? Lo suyo va cuatro columnas dentro
    bool text = false;  // ¿sigue la línea a un párrafo?
    bool defines = false;  // ¿y solo lleva definiciones de enlace? Un `-` debajo no es su subrayado
    static const QRegularExpression definitionRe(
        QStringLiteral("^[ \\t]*\\[(?!\\^[^\\]\\s]+\\])[^\\[\\]]+\\]:[ \\t]*\\S+[ \\t]*$"));
    QString html;  // la primera línea del bloque de HTML en el que se está: hasta que acabe, todo es suyo
    const auto enter = [&](int level, const QString &line) {
        while (quotes > level) {
            items = outer.takeLast();
            deepest.removeLast();
            --quotes;
        }
        for (; quotes < level; ++quotes) {
            deepest << 0;
            if (!items.isEmpty() || note) {
                const int from = quotePrefixLen(line, quotes);
                const qsizetype lead = columnsOf(line, from, from + firstNonSpace(line.mid(from)));
                while (!items.isEmpty() && lead < items.last())
                    items.removeLast();
                deepest.last() = note ? lead : 0;
            }
            outer << items;
            items.clear();
        }
    };
    // Dónde empieza lo del elemento abierto en el que va algo en la columna `lead`, en `level` citas.
    const auto hostOf = [&](int level, qsizetype lead) {
        qsizetype host = 0;
        if (level <= quotes)
            for (const qsizetype open : level < quotes ? std::as_const(outer.at(level)) : std::as_const(items))
                host = open <= lead ? open : host;
        return host;
    };
    // Lo que ocupan las citas de una línea, `most` como mucho: una `>` tan sangrada es código o texto.
    const auto prefixOf = [&](const QString &line, int most) {
        int end = 0;
        for (int level = 0; most < 0 || level < most; ++level) {
            int at = end;
            while (at < line.size() && (line.at(at) == QLatin1Char(' ') || line.at(at) == QLatin1Char('\t')))
                ++at;
            if (at == line.size() || line.at(at) != QLatin1Char('>'))
                return end;
            const qsizetype lead = at > end ? columnsOf(line, end, at) : 0;
            const bool ofNote = text && note && level == quotes;
            if (!ofNote && lead > 3 && lead > deepest.value(level) && lead - hostOf(level, lead) > 3)
                return end;
            end = at + 1 + (at + 1 < line.size() && line.at(at + 1) == QLatin1Char(' ') ? 1 : 0);
        }
        return end;
    };
    // Una `>` a la izquierda del elemento en el que está la cita abierta es de otra, fuera de él.
    const auto reopensQuote = [&](const QString &line) {
        const int prefix = prefixOf(line, quotes);
        int from = 0;
        for (int level = 0; from < prefix; ++level) {
            const int at = from + firstNonSpace(line.mid(from));
            if (!outer.at(level).isEmpty() && columnsOf(line, from, at) < outer.at(level).last()) {
                enter(level, line);
                return true;
            }
            from = at + 1 + (at + 1 < line.size() && line.at(at + 1) == QLatin1Char(' ') ? 1 : 0);
        }
        return false;
    };
    bool table = false;  // ¿sigue a una fila de una tabla?
    qsizetype tableContent = 0;  // y en qué elemento va
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        tracker.leave(line);
        if (ended && !line.mid(prefixOf(line, quotes)).trimmed().isEmpty()) {
            ended = false;
            if (!items.isEmpty())
                items.removeLast();
        }
        if (!tracker.inside() && reopensQuote(line)) {
            text = false;
            table = false;
            html.clear();
        }
        if (!html.isEmpty()) {
            const int quoted = prefixOf(line, quotes);
            const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
            const QString rest = line.mid(quoted);
            const bool blank = rest.trimmed().isEmpty();
            const qsizetype column = columnsOf(line, quoted, quoted + firstNonSpace(rest));
            const qsizetype content = items.isEmpty() ? 0 : items.last();
            // También acaba donde su elemento o su cita.
            const bool inside = level == quotes && (blank || column >= content);
            const bool ends = !inside || mdhtml::endsBlock(html, rest);
            if (inside && !blank) {
                Place &place = places[i];
                place.quotes = level;
                place.content = place.inner = content;
                place.afterText = place.goesOn = true;
                place.deep = column - content > 3;
                for (const QList<qsizetype> &open : std::as_const(outer))
                    place.depth += int(open.size());
                place.depth += int(items.size());
            }
            text = text && !ends;
            if (ends)
                html.clear();
            if (inside && (!blank || !ends)) {
                places[i].html = true;
                places[i].quotes = level;
                continue;
            }
        }
        const int prefix = prefixOf(line, -1);
        if (text && !tracker.inside()) {
            // Tan adentro, una valla (también tras una viñeta), una `>` o una etiqueta no empiezan nada: son
            // del párrafo.
            const int quoted = prefixOf(line, quotes);
            const QString rest = line.mid(quoted);
            const int start = firstNonSpace(rest);
            const bool opens = start < rest.size()
                               && (rest.at(start) == QLatin1Char('>') || rest.at(start) == QLatin1Char('<')
                                   || Tracker().feed(rest) == Tracker::Line::Opens);
            // Cuenta desde el elemento en el que va, que sin las `>` de la cita es uno de fuera.
            const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
            const qsizetype lead = columnsOf(line, quoted, quoted + start);
            if (opens && !note && lead - hostOf(level, lead) > 3) {
                continuations[i] = true;
                places[i].deep = true;
                places[i].goesOn = true;
                places[i].quotes = level;
                continue;
            }
        }
        const QString body = line.mid(prefix);
        if (tracker.inside()) {
            const LineKind kind = tracker.feed(line);
            places[i].kind = kind;
            places[i].quotes = tracker.level();
            text = false;
            continue;
        }
        if (body.trimmed().isEmpty()) {
            places[i].quotes = int(QStringView{line}.left(prefix).count(QLatin1Char('>')));
            places[i].opensQuote = places[i].quotes > quotes;
            if (places.at(i).opensQuote) {  // a la izquierda de un elemento, lo cierra
                const int from = prefixOf(line, quotes);
                const qsizetype lead = columnsOf(line, from, from + firstNonSpace(line.mid(from)));
                while (!items.isEmpty() && lead < items.last())
                    items.removeLast();
                hollow = false;  // y si no, es lo primero que lleva
                places[i].depth = int(items.size());
                for (const QList<qsizetype> &open : std::as_const(outer))
                    places[i].depth += int(open.size());
            }
            text = false;
            table = false;
            ended = ended || hollow;
            hollow = false;
            if (prefix == 0 && quotes > 0) {  // la cita acaba aquí
                enter(0, line);
                ended = false;
            }
            continue;
        }
        const int level = int(QStringView{line}.left(prefix).count(QLatin1Char('>')));
        if (text && level < quotes) {
            // El párrafo de la cita sigue aunque la línea no lleve su `>`, si no empieza otra cosa.
            const qsizetype lead = columnsOf(line, prefix, prefix + firstNonSpace(body));
            const bool deep = lead - hostOf(level, lead) > 3;  // del elemento de fuera de la cita
            if (deep || (markerLen(line, prefix + firstNonSpace(body)) == 0
                         && !notTextRe.match(body).hasMatch() && !opensFence(fenceOf(body))
                         && !noteRe.match(body.mid(firstNonSpace(body))).hasMatch()
                         && !mdhtml::opensBlock(body.mid(firstNonSpace(body))))) {
                places[i].afterText = true;
                places[i].goesOn = true;
                places[i].quotes = level;
                places[i].content = places[i].inner = hostOf(level, lead);
                places[i].deep = deep;
                continue;
            }
        }
        hollow = false;
        Place place;
        if (level != quotes) {
            place.opensQuote = level > quotes;
            enter(level, line);
            text = false;
            table = false;
        }
        const int blanks = firstNonSpace(body);
        const qsizetype column = columnsOf(line, prefix, prefix + blanks);
        // Una raya, un título, una valla o un bloque de HTML no siguen al párrafo de un elemento si van
        // fuera de él.
        for (const qsizetype item : std::as_const(items))
            place.content = item <= column ? item : place.content;
        // La columna en la que empieza cuenta desde su elemento.
        const bool ownNote = column - place.content < 4 && noteRe.match(body.mid(blanks)).hasMatch();
        const bool follows = text && (column - place.content > 3
                                      || (!notTextRe.match(body).hasMatch()
                                          && !ownNote
                                          && !(!items.isEmpty() && column < items.last()
                                               && mdhtml::opensBlock(body.mid(blanks)))
                                          && !opensFence(fenceOf(body))));
        while (!follows && !items.isEmpty() && column < items.last())
            items.removeLast();
        const qsizetype content = items.isEmpty() ? 0 : items.last();
        place.inner = place.content;
        place.host = outer.isEmpty() || outer.first().isEmpty() ? 0 : outer.first().last();
        place.afterText = text && place.content == content;
        place.afterNote = text && note && column - place.content < 4;
        place.deep = text && column - place.content > 3;
        place.quotes = level;
        for (const QList<qsizetype> &open : std::as_const(outer))
            place.depth += int(open.size());
        place.depth += int(std::count_if(items.cbegin(), items.cend(),
                                         [&](qsizetype item) { return item <= column; }));
        places[i] = place;
        if (!text && column - content > 3) {
            out[i] = true;
            table = false;
            continue;
        }
        // Una línea puede abrir varios elementos (`- 1. a`), cada uno dentro del anterior.
        qsizetype start = prefix;  // de lo que hay detrás de las viñetas
        const auto openItems = [&] {
            while (!items.isEmpty() && column < items.last())
                items.removeLast();
            qsizetype at = prefix + blanks;
            for (qsizetype length = 0; (length = markerLen(line, at)) > 0; at += length) {
                const QRegularExpressionMatch m = markerAt(line, at);
                const qsizetype end = columnsOf(line, prefix, at + length);
                // Uno vacío empieza una columna detrás de su viñeta.
                items << (m.capturedEnd() == line.size()
                              ? columnsOf(line, prefix, at + m.captured().trimmed().size()) + 1 : end);
            }
            start = at;
            hollow = start == line.size();
            if (!items.isEmpty())
                places[i].inner = items.last();
        };
        const bool item = !place.deep && column - content <= 3 && markerLen(line, prefix + blanks) > 0
                          && !(place.afterText && !interruptsText(line, prefix + blanks));
        places[i].goesOn = text && follows && !item && (place.deep || !mdhtml::opensBlock(body.mid(blanks)));
        // Detrás de una viñeta que no corta el párrafo (`9. ```` `), es texto.
        const bool loose = (place.deep && !note) || (!item && markerLen(line, prefix + blanks) > 0);
        // La de una nota va cuatro columnas dentro, y su código llega hasta donde llegue la nota.
        const qsizetype inside = text && note && place.deep ? place.content + 4 : content;
        if (!loose && tracker.feed(line, false, inside) == Tracker::Line::Opens) {
            places[i].kind = LineKind::Opens;
            // Puede ir en la línea de su viñeta: lo de dentro cuenta desde ahí.
            if (item)
                openItems();
            text = false;
            table = false;
            continue;
        }
        if (item)
            openItems();
        // Una fila no es un párrafo: lo que haya debajo, más adentro, es código.
        // Y un título, una raya, una nota, otro elemento o lo que va fuera del suyo ya no son de la tabla.
        if (table && (item || place.content != tableContent || ownNote
                      || notTextRe.match(body).hasMatch()))
            table = false;
        if (!table && text && mdtablescan::startsTable(
                                  QStringView{lines.at(i - 1)}.mid(quotePrefixLen(lines.at(i - 1))), body)) {
            table = true;
            tableContent = place.content;
        }
        const QString inner = line.mid(start);
        note = (item ? noteRe.match(inner.trimmed()).hasMatch() : ownNote) || (note && text && !item);
        places[i].ofNote = note;
        // Con tantos blancos detrás de la viñeta, el elemento empieza por código.
        const bool startsCode = start > prefix && columnsOf(line, start, start + firstNonSpace(inner)) > 3;
        places[i].startsCode = startsCode;
        const QString first = inner.trimmed();
        const bool opens = !startsCode && !place.deep && first.startsWith(QLatin1Char('<'))
                           && (mdhtml::opensBlock(first)
                               || ((!text || start > prefix) && mdhtml::isLoneTag(first)));
        const bool closed = opens && mdhtml::isClosed({first});  // un comentario, que acaba en su línea
        if (opens && !mdhtml::isLoneAnchor(first)) {
            places[i].html = true;
            html = closed ? QString() : first;
        }
        const bool underlined = text && !defines && underlineRe.match(body).hasMatch();
        defines = (!text || defines || start > prefix) && definitionRe.match(inner).hasMatch();
        text = !table && !startsCode && !closed && !inner.trimmed().isEmpty()
               && (place.deep || (!notTextRe.match(inner).hasMatch()
                                  && !underlined));
    }
    return result;
}

}  // namespace

QList<bool> indentedCode(const QStringList &lines, QList<bool> *continuations, QList<Place> *places)
{
    static thread_local Memo<QStringList, Analysis> memo;
    const Analysis analysis = memo(lines, analyze);
    if (continuations)
        *continuations = analysis.continuations;
    if (places)
        *places = analysis.places;
    return analysis.code;
}

Fence fenceOf(const QString &line)
{
    Fence f;
    int i = firstNonSpace(line);
    if (line.size() - i < 3)
        return f;
    const QChar c = line.at(i);
    if (c != QLatin1Char('`') && c != QLatin1Char('~'))
        return f;
    int run = 0;
    while (i < line.size() && line.at(i) == c) {
        ++i;
        ++run;
    }
    if (run < 3)
        return f;
    bool onlySpaces = true;
    bool hasBacktick = false;
    for (int j = i; j < line.size(); ++j) {
        const QChar x = line.at(j);
        if (x != QLatin1Char(' ') && x != QLatin1Char('\t'))
            onlySpaces = false;
        if (x == QLatin1Char('`'))
            hasBacktick = true;
    }
    f.ok = true;
    f.ch = c;
    f.len = run;
    f.bare = onlySpaces;
    f.backtickAfter = hasBacktick;
    return f;
}

bool opensFence(const Fence &f)
{
    return f.ok && !(f.ch == QLatin1Char('`') && f.backtickAfter);
}

bool closesFence(const Fence &f, QChar openCh, int openLen)
{
    return f.ok && f.ch == openCh && f.len >= openLen && f.bare;
}

void Tracker::leave(const QString &line)
{
    const int quoted = quotePrefixLen(line, m_level);  // otra `>` ya es de dentro
    const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
    const int blanks = firstNonSpace(line.mid(quoted));
    if (level < m_level
        || (level == m_level && quoted + blanks < line.size()
            && columnsOf(line, quoted, quoted + blanks) < m_content))
        m_inside = false;
}

Tracker::Line Tracker::feed(const QString &line, bool indented, qsizetype content)
{
    if (m_inside)
        leave(line);
    if (indented && !m_inside)
        return Line::Text;
    static const QRegularExpression markersRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]+)+"));
    static const QRegularExpression quotedItemRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}+)+(?=>)"));
    const int quoted = quotePrefixLen(line);
    const int level = int(QStringView{line}.left(quoted).count(QLatin1Char('>')));
    QString body = line.mid(quoted);
    if (m_inside) {
        // Con más `>` que la que lo abrió, es código que habla de citas.
        if (level > m_level || !closesFence(fenceOf(body), m_ch, m_len)
            || columnsOf(line, quoted, quoted + firstNonSpace(body)) > m_farthest)
            return Line::Code;
        m_inside = false;
        return Line::Closes;
    }
    // La cita puede ir en la misma línea que la viñeta de su elemento de lista, y la valla también.
    int inner = level;
    const qsizetype size = line.size();
    qsizetype start = quoted;  // de lo que hay tras la última `>`
    while (const qsizetype markers = quotedItemRe.match(body).capturedLength()) {
        const int more = quotePrefixLen(body = body.mid(markers));
        inner += int(QStringView{body}.left(more).count(QLatin1Char('>')));
        body = body.mid(more);
        start = size - body.size();
    }
    const qsizetype markers = markersRe.match(body).capturedLength();
    const Fence fence = fenceOf(body.mid(markers));
    if (!opensFence(fence))
        return Line::Text;
    // El cierre puede ir hasta tres columnas más adentro que el elemento, y la apertura también.
    const qsizetype column = columnsOf(line, start, size - body.size() + markers + firstNonSpace(body.mid(markers)));
    m_content = content < 0 || inner > level ? -1 : markers > 0 ? column : content;
    m_farthest = (m_content < 0 ? column : m_content) + 3;
    m_inside = true;
    m_level = inner;
    m_ch = fence.ch;
    m_len = fence.len;
    return Line::Opens;
}

}  // namespace mdfence
