/// \file
/// \brief Implementación de los escapes que Qt no conserva.

#include "literalescapes.h"

#include <algorithm>

#include <QFont>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "admonitions.h"
#include "codespanfix.h"
#include "emphasis.h"
#include "fencescan.h"
#include "hardbreaks.h"
#include "linkscan.h"
#include "linktargets.h"
#include "sentinels.h"
#include "signs.h"
#include "supsub.h"

namespace mdescape {

// 1: la exclamación de una imagen · 2: la barra del primer corchete, ya marcada. El de una nota (`[[^1]]`), no.
static const QRegularExpression &wikiRe()
{
    static const QRegularExpression re(QStringLiteral(
        "(!?)(\\x{FDEA}?)\\[\\x{FDEA}?\\[(?!\\x{FDEA}?\\^)[^\\[\\]\\n\\x{2028}]+\\]\\x{FDEA}?\\]"));
    return re;
}

static bool mayLink(const QString &text, qsizetype at, const QSet<QString> &labels);

namespace {

// Los signos del nombre de un `[[enlace]]` que se emparejarían (`[[__init__]]`, `[[Nota#^id]]`): para Obsidian son
// letras, y aquí se leen y se escriben como texto. Dónde está cada uno, en orden. `labels` son los rótulos con
// definición: `[[a]]` con una de `a` lleva dentro un enlace de verdad.
QList<qsizetype> wikiSigns(const QString &text, const QSet<QString> &labels)
{
    QList<qsizetype> found;
    if (!text.contains(QLatin1String("[[")))
        return found;
    QRegularExpressionMatchIterator it = wikiRe().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        if (mayLink(text, m.capturedEnd(), labels))  // puede ser el texto de otro enlace
            continue;
        if (!labels.isEmpty()
            && labels.contains(mdlinkscan::normalized(m.captured().section(QLatin1Char('['), 2).section(QLatin1Char(']'), 0, 0))))
            continue;
        // Un `x^2^` entero sí es un superíndice.
        const bool caret = m.capturedView().count(QLatin1Char('^')) == 1;
        for (qsizetype i = m.capturedStart(); i < m.capturedEnd(); ++i) {
            const QChar c = text.at(i);
            if (text.at(i - (i > 0 ? 1 : 0)) == QLatin1Char('\\'))
                continue;
            const auto isLow = [&text](qsizetype at) {
                return at >= 0 && at < text.size() && text.at(at) == QLatin1Char('_');
            };
            if ((c == QLatin1Char('^') && caret) || (isLow(i) && (isLow(i - 1) || isLow(i + 1))))
                found << i;
        }
    }
    return found;
}

// ¿Es seguro que el `(` de `at` no abre el destino de un enlace? `(b c)`, con más de una palabra, no puede.
bool isPlainParenthesis(const QString &text, qsizetype at)
{
    static const QRegularExpression re(
        QStringLiteral("\\G\\([ \\t]*[^\\s()<>\\\\\\x{2028}\\x{FDD0}-\\x{FDEF}]++[ \\t]+(?:\\x{FDEA}|[^\\s\"'()\\x{2028}\\x{FDD0}-\\x{FDEF}])"));
    return re.matchView(QStringView{text}.mid(at, 2000)).hasMatch();
}

// Los caracteres que abrirían o cerrarían algo al reabrir y que Qt no escapa, o escapa solo a
// veces. En el editor son texto, y tienen que seguir siéndolo.
void appendAmbiguous(QList<int> &positions, const QTextBlock &block, const QSet<QString> &labels)
{
    const bool heading = block.blockFormat().headingLevel() > 0;
    QString text = block.text();
    QList<QPair<int, int>> raw;  // el código, y lo de dentro de un super/subíndice
    QList<QPair<int, int>> links;
    bool asterisks = false;  // ¿va a haber de los nuestros en el bloque?
    bool underscores = false;
    bool tildes = false;
    bool script = false;
    QSet<int> edges;  // dónde cambia el formato
    QSet<int> signs;  // dónde va a haber un signo de Markdown: el de un enlace, un código o un énfasis
    QTextCharFormat previous;
    QTextCharFormat link;  // el enlace por el que va, y si hasta ahí está todo entre `_`
    bool wholeLink = false;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        QTextCharFormat format = fragment.charFormat();
        format.clearProperty(LiteralMarkerProperty);  // de quién es cada barra no cambia lo que se escribe
        if (it != block.begin() && format != previous)
            edges << fragment.position() - block.position();
        asterisks = asterisks || (mdemphasis::styleOf(format, heading) & (mdemphasis::Bold | mdemphasis::Italic));
        underscores = underscores || (format.fontUnderline() && !format.isAnchor());
        // Las de un enlace que esté entero en cursiva van por fuera.
        const bool underlined = mdemphasis::styleOf(format, heading) & mdemphasis::Underline;
        const QTextCharFormat target = mdlink::linkOnly(format);
        if (target != link) {
            underscores = underscores || wholeLink;
            wholeLink = target.isAnchor() && underlined;
            link = target;
        }
        wholeLink = wholeLink && underlined;
        if (it != block.begin()
            && (target != mdlink::linkOnly(previous)
                || format.fontFixedPitch() != previous.fontFixedPitch()
                || mdemphasis::styleOf(format, heading) != mdemphasis::styleOf(previous, heading)))
            signs << fragment.position() - block.position();
        previous = format;
        tildes = tildes || format.fontStrikeOut();
        script = script || format.boolProperty(mdsupsub::SupSubProperty);
        // También una dirección que es su propio texto: Qt la escribe como `<dirección>`, si no lleva marcas.
        if (format.fontFixedPitch() || format.boolProperty(mdsupsub::SupSubProperty)
            || (format.isAnchor() && format.anchorHref() == fragment.text() && mdemphasis::styleOf(format, heading) == 0))
            raw << qMakePair(fragment.position(), fragment.position() + fragment.length());
        else if (format.isAnchor())
            links << qMakePair(fragment.position() - block.position(), fragment.length());
    }
    underscores = underscores || wholeLink;
    // Los del nombre de un `[[enlace]]` no se emparejan con nada, salvo que vaya en el texto de otro enlace.
    QString names = text;
    const bool followed = text.contains(QLatin1String("]][")) || text.contains(QLatin1String("]]("));
    for (auto f = block.begin(); followed && !f.atEnd(); ++f) {
        const QTextFragment fragment = f.fragment();
        const int at = fragment.position() - block.position();
        // `[[a]]\[b]`, `[[a]]_[b]_`: con una barra o una marca delante, lo de detrás no puede hacer otro enlace.
        if (at > 1 && (signs.contains(at) || fragment.charFormat().boolProperty(LiteralMarkerProperty))
            && (text.at(at) == QLatin1Char('[') || text.at(at) == QLatin1Char('('))
            && QStringView{text}.mid(at - 2, 2) == QLatin1String("]]")
            && !QStringView{text}.mid(at).startsWith(QLatin1String("[[")))
            names[at] = QLatin1Char('.');
    }
    const QList<qsizetype> wiki = wikiSigns(names, labels);
    auto around = links.cbegin();  // los dos van por orden
    for (const qsizetype at : wiki) {
        while (around != links.cend() && around->first + around->second <= at)
            ++around;
        if (around == links.cend() || at < around->first)
            text[at] = QLatin1Char('.');
    }
    const auto add = [&](qsizetype from, qsizetype to) {
        for (qsizetype i = from; i < to; ++i) {
            const int position = block.position() + int(i);
            const bool inRaw = std::any_of(raw.cbegin(), raw.cend(), [&](const auto &range) {
                return position >= range.first && position < range.second;
            });
            if (!inRaw)
                positions << position;
        }
    };

    // Los corchetes del rótulo de un enlace.
    for (const auto &link : std::as_const(links))
        for (int i = link.first; i < link.first + link.second; ++i)
            if (text.at(i) == QLatin1Char('[') || text.at(i) == QLatin1Char(']'))
                add(i, i + 1);
    // Una comilla invertida, un enlace, una entidad. Las etiquetas de HTML no: aquí se leen como
    // texto con barra o sin ella, y con ella dejarían de ser HTML para los demás programas.
    static const QRegularExpression alwaysRe(
        QStringLiteral("`|<(?=[A-Za-z][A-Za-z0-9+.-]*:[^\\s<>]*>|[^\\s<>@]+@[^\\s<>@]+>)|&(?=[^\\s;]*;)"));
    QRegularExpressionMatchIterator it = alwaysRe.globalMatch(text);
    while (it.hasNext()) {
        const qsizetype at = it.next().capturedStart();
        add(at, at + 1);
    }
    // Con el texto `](`, se escapan el `[` que lo abre y los que se queden sin cerrar: valdría cualquiera.
    QList<qsizetype> open;
    const bool linkLike = text.contains(QLatin1String("]("));
    const bool closable = !links.isEmpty() || !raw.isEmpty() || text.contains(QChar::ObjectReplacementCharacter);
    const qsizetype lastClose = closable ? text.size() : text.lastIndexOf(QLatin1Char(')'));
    QSet<qsizetype> escaped;  // los paréntesis que venían con su barra
    for (auto f = block.begin(); linkLike && !f.atEnd(); ++f) {
        const QTextFragment fragment = f.fragment();
        if (!fragment.charFormat().boolProperty(LiteralMarkerProperty))
            continue;
        const int from = fragment.position() - block.position();
        for (int i = from; i < from + fragment.length(); ++i)
            if (text.at(i) == QLatin1Char('('))
                escaped << i;
    }
    for (qsizetype i = 0; linkLike && i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char('[')) {
            open << i;
        } else if (text.at(i) == QLatin1Char(']') && !open.isEmpty()) {
            const qsizetype last = open.takeLast();
            if (i + 1 >= text.size() || text.at(i + 1) != QLatin1Char('(')
                || lastClose < i)  // sin cerrar no es un enlace
                continue;
            // Un `[[x]]` que no puede ser un enlace va sin barra (`markWikiSyntax`).
            if (text.at(last + 1) == QLatin1Char('[') && text.at(i - 1) == QLatin1Char(']')
                && (escaped.contains(i + 1) || isPlainParenthesis(text, i + 1)))
                continue;
            add(last, last + 1);
            for (const qsizetype at : std::as_const(open))
                add(at, at + 1);
            open.clear();
        }
    }
    // Marcas de énfasis. Si no hay ninguna con la que emparejarse, no molestan.
    const auto addMarks = [&](QChar mark, bool paired) {
        QList<QPair<qsizetype, qsizetype>> found;
        bool opened = false;
        bool loose = false;
        for (qsizetype i = text.indexOf(mark); i >= 0; i = text.indexOf(mark, i)) {
            const qsizetype start = i;
            while (i < text.size() && text.at(i) == mark)
                ++i;
            const QChar before = signs.contains(int(start)) ? QLatin1Char(')')
                                 : start > 0                ? text.at(start - 1)
                                                            : QLatin1Char(' ');
            const QChar after = signs.contains(int(i)) ? QLatin1Char('[')
                                : i < text.size()      ? text.at(i)
                                                       : QLatin1Char(' ');
            // Un `_` entre letras (`mi_archivo`) no es una marca.
            const bool word = mark == QLatin1Char('_');
            const bool opens = !after.isSpace() && !(word && before.isLetterOrNumber());
            const bool closes = !before.isSpace() && !(word && after.isLetterOrNumber());
            // De una tira suelta Qt escapa solo el primero, y el siguiente podría cerrar una que esté
            // delante de un enlace o de otro signo, que Qt no escapa.
            paired = paired || (!word && i - start > 1 && loose && after.isPunct());
            loose = loose || (opens && (signs.contains(int(i)) || after.isPunct()));
            if (!opens && !closes)
                continue;
            found << qMakePair(start, i);
            paired = paired || (closes && opened);
            opened = opened || opens;
        }
        for (const auto &run : std::as_const(found))
            if (paired)
                add(run.first, run.second);
    };
    addMarks(QLatin1Char('*'), asterisks);
    addMarks(QLatin1Char('_'), underscores);
    // Aquí una barra es texto, y no escapa nada. Y un enlace o un código empiezan y acaban en un signo.
    QString written = QString(text).replace(QLatin1Char('\\'), QLatin1Char('.'));
    const auto sign = [&written](int at) {
        if (written.at(at) != QLatin1Char('~'))
            written[at] = QLatin1Char('.');
    };
    for (const auto &range : std::as_const(raw)) {
        sign(range.first - block.position());
        sign(range.second - block.position() - 1);
    }
    for (const auto &link : std::as_const(links)) {
        sign(link.first);
        sign(link.first + link.second - 1);
    }
    // Lo que va aparte (una dirección, una imagen), también. Y lo que ya lleva barra no es una marca.
    written.replace(mdsentinel::kCodeOpen, QLatin1Char('.')).replace(mdsentinel::kCodeClose, QLatin1Char('.'));
    for (auto f = block.begin(); !f.atEnd(); ++f) {
        const QTextFragment fragment = f.fragment();
        if (!fragment.charFormat().boolProperty(LiteralMarkerProperty))
            continue;
        const int from = fragment.position() - block.position();
        for (int i = from; i < from + fragment.length(); ++i)
            if (written.at(i) == QLatin1Char('~'))
                written[i] = QLatin1Char('.');
    }
    const QList<mdsupsub::Tildes> runs = mdsupsub::tildesIn(written, links);
    for (const mdsupsub::Tildes &run : runs) {
        // Donde cambia el formato habrá otra cosa al lado, y no se sabe si valdrá.
        const bool edge = edges.contains(int(run.start)) || edges.contains(int(run.end));
        if (tildes || run.paired || (edge && run.risky))
            add(run.start, run.end);
    }
    // Un super/subíndice, con otra marca del texto o con la de uno de verdad.
    const QList<qsizetype> scripts = mdsupsub::marksIn(text);
    for (const qsizetype at : scripts)
        add(at, at + 1);
    static const QRegularExpression caretRe(
        QStringLiteral("(?!(?<=\\[)\\^[^\\^\\s\\]]+\\])\\^"));  // no el de una nota al pie
    it = caretRe.globalMatch(text);
    while (script && it.hasNext()) {
        const qsizetype at = it.next().capturedStart();
        add(at, at + 1);
    }
    // Lo que al principio de una línea es una lista, un encabezado, una cita o una regla.
    static const QRegularExpression startRe(QStringLiteral(
        "^\\s*(?:[0-9]{1,9}(?=[.)](?:\\s|$))|(?=[-+*](?:\\s|$)|#{1,6}(?:\\s|$)|>|~~~"
        "|(?:[-_*]\\s*){3,}$))"));
    const QRegularExpressionMatch start = startRe.match(text);
    // Si empieza por un enlace o en negrita, lo primero de la línea serán sus marcas.
    bool marked = false;
    const bool cell = QTextCursor(block).currentTable();
    for (auto f = block.begin(); !heading && !cell && start.hasMatch() && !f.atEnd(); ++f) {
        if (QStringView{f.fragment().text()}.trimmed().isEmpty())
            continue;
        const QTextCharFormat format = f.fragment().charFormat();
        marked = (format.isAnchor() && !format.anchorHref().isEmpty())
                 || (mdemphasis::styleOf(format, false)
                     & (mdemphasis::Bold | mdemphasis::Italic | mdemphasis::Strike));
        break;
    }
    if (!heading && !marked && start.hasMatch()) {
        qsizetype end = start.capturedEnd() + 1;
        // De tres `~` no puede quedar una pareja: tacharía.
        while (text.at(end - 1) == QLatin1Char('~') && end < text.size() && text.at(end) == QLatin1Char('~'))
            ++end;
        add(start.capturedEnd(), end);
    }
    // Lo que en un elemento de lista sería la casilla de una tarea.
    static const QRegularExpression taskRe(QStringLiteral("^\\[ \\](?:[ \\t\\x{2028}]|$)"));
    if (!heading && !cell && block.textList() && taskRe.match(text).hasMatch()
        && block.blockFormat().marker() == QTextBlockFormat::MarkerType::NoMarker
        && mdemphasis::styleOf(block.begin().fragment().charFormat(), false) == 0)
        add(0, 1);
    // La definición de un enlace, aunque lleve más corchetes en el rótulo: con ellos escapados, lo es.
    if (!heading && !cell && text.startsWith(QLatin1Char('[')) && text.contains(QLatin1String("]:"))) {
        QString probe = QLatin1Char('[') + text.mid(1).replace(QLatin1Char('['), QLatin1Char('.'));
        bool styled = false;
        for (auto f = block.begin(); !f.atEnd(); ++f) {
            const QTextFragment fragment = f.fragment();
            styled = mdemphasis::styleOf(fragment.charFormat(), false) != 0;
            const int from = fragment.position() - block.position();
            if (fragment.charFormat().boolProperty(LiteralMarkerProperty))
                for (int i = from; i < from + fragment.length(); ++i)
                    if (probe.at(i) == QLatin1Char(']'))
                        probe[i] = QLatin1Char('.');  // lleva su barra
        }
        // Las marcas que cierran un énfasis al final harían de destino.
        if (mdlinkscan::isDefinitions(probe) || (styled && mdlinkscan::isDefinitions(probe + QLatin1Char('x'))))
            add(0, 1);
    }
}

}  // namespace

bool hasLiteralMarker(const QTextBlock &block)
{
    if (!block.isValid() || block.length() < 2)
        return false;
    QTextCursor c(block);
    c.movePosition(QTextCursor::NextCharacter);  // el formato es el del carácter de antes
    return c.charFormat().boolProperty(LiteralMarkerProperty);
}

// Los signos de `wikiSigns`, disfrazados para que Qt no los lea.
static QString withWikiSigns(const QString &markdown)
{
    if (!markdown.contains(QLatin1String("[[")))
        return markdown;
    const QList<mdlinkscan::Link> links = mdlinkscan::links(markdown);
    auto link = links.cbegin();  // los de dentro de otro van detrás de él
    qsizetype linked = 0;  // hasta dónde llega el último
    QSet<QString> labels;
    if (markdown.contains(QLatin1String("]:"))) {
        const QList<mdlinkscan::Definition> definitions = mdlinkscan::definitions(markdown);
        for (const mdlinkscan::Definition &definition : definitions)
            labels << mdlinkscan::normalized(definition.label);
    }
    QString out;
    qsizetype last = 0;
    const auto texts = mdcodespan::outsideCode(markdown);
    for (const mdcodespan::Range &text : texts) {
        const QList<qsizetype> signs = wikiSigns(markdown.mid(text.start, text.end - text.start), labels);
        for (const qsizetype sign : signs) {
            const qsizetype at = text.start + sign;
            for (; link != links.cend() && link->start < at; ++link)
                linked = std::max(linked, link->end);
            if (at < linked)
                continue;
            out += QStringView{markdown}.mid(last, at - last);
            mdsigns::append(out, markdown.at(at));
            last = at + 1;
        }
    }
    return out + markdown.mid(last);
}

QString protect(const QString &source)
{
    QString markdown = withWikiSigns(source);
    if (!markdown.contains(QLatin1Char('\\')))
        return markdown;
    static const QRegularExpression re(QStringLiteral(R"(\\[!-/:-@\[-`{-~])"));
    QString out;
    qsizetype last = 0;
    const auto texts = mdcodespan::outsideCode(markdown);
    for (const mdcodespan::Range &text : texts) {
        QRegularExpressionMatchIterator it =
            re.globalMatchView(QStringView{markdown}.mid(text.start, text.end - text.start));
        while (it.hasNext()) {
            const qsizetype end = text.start + it.next().capturedEnd();
            out += QStringView{markdown}.mid(last, end - last);
            // El punto es puntuación, como el carácter escapado: lo de al lado (unas marcas de
            // énfasis) se lee igual.
            out += mdsentinel::kBackslash;
            out += QChar(0xB7);
            last = end;
        }
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    QTextCursor c(doc);
    c.beginEditBlock();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        // De atrás adelante: lo que se quita no mueve lo que falta.
        for (qsizetype at = text.lastIndexOf(mdsentinel::kBackslash); at >= 0;
             at = at > 0 ? text.lastIndexOf(mdsentinel::kBackslash, at - 1) : -1) {
            const int start = b.position() + int(at);
            c.setPosition(start);
            c.setPosition(start + (text.size() > at + 1 && text.at(at + 1) == QChar(0xB7) ? 2 : 1),
                          QTextCursor::KeepAnchor);
            const bool code = c.charFormat().fontFixedPitch()
                              || b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage);
            c.removeSelectedText();
            if (code || at < 1 || text.at(at - 1) == QLatin1Char('\\'))
                continue;
            c.setPosition(start - 1);
            c.setPosition(start, QTextCursor::KeepAnchor);
            QTextCharFormat change;
            change.setProperty(LiteralMarkerProperty, true);
            c.mergeCharFormat(change);
        }
    }
    c.endEditBlock();
}

void clearMarks(QTextDocument *doc)
{
    if (!doc)
        return;
    QList<QPair<int, int>> marked;
    QList<QTextCharFormat> formats;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            QTextCharFormat format = fragment.charFormat();
            if (!format.hasProperty(LiteralMarkerProperty))
                continue;
            format.clearProperty(LiteralMarkerProperty);
            marked << qMakePair(fragment.position(), fragment.position() + fragment.length());
            formats << format;
        }
    }
    QTextCursor c(doc);
    for (qsizetype i = 0; i < marked.size(); ++i) {
        c.setPosition(marked.at(i).first);
        c.setPosition(marked.at(i).second, QTextCursor::KeepAnchor);
        c.setCharFormat(formats.at(i));
    }
}

// Los rótulos que tienen definición en `pieces`, los trozos de `mdhtml::placeholder`.
static QSet<QString> labelsIn(const QStringList &pieces)
{
    QSet<QString> labels;
    for (const QString &piece : pieces) {
        if (!piece.contains(QLatin1String("]:")) || !mdlinkscan::isDefinitions(piece))
            continue;
        const QList<mdlinkscan::Definition> definitions = mdlinkscan::definitions(piece);
        for (const mdlinkscan::Definition &definition : definitions)
            labels << mdlinkscan::normalized(definition.label);
    }
    return labels;
}

void replaceWithSentinels(QTextDocument *clone, const QStringList &pieces)
{
    if (!clone)
        return;
    const QSet<QString> labels = labelsIn(pieces);
    static const QRegularExpression closingRe(QStringLiteral("(?:^|\\s)#*(#)\\s*$"));
    QTextCursor c(clone);
    c.beginEditBlock();
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence))
            continue;
        const QString text = b.text();
        QList<int> positions;  // delante de qué caracteres
        appendAmbiguous(positions, b, labels);
        QList<QPair<QPair<int, int>, QTextCharFormat>> marked;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            if (fragment.charFormat().fontFixedPitch())
                continue;
            if (!fragment.charFormat().boolProperty(LiteralMarkerProperty))
                continue;
            QTextCharFormat format = fragment.charFormat();
            format.clearProperty(LiteralMarkerProperty);
            marked << qMakePair(qMakePair(fragment.position(), fragment.length()), format);
            for (int p = fragment.position(); p < fragment.position() + fragment.length(); ++p) {
                // Lo tecleado a continuación hereda la marca, pero una letra no se escapa. De las
                // barras se encarga Qt.
                const QChar ch = text.at(p - b.position());
                if (ch.unicode() < 0x80 && ch.isPrint() && !ch.isLetterOrNumber() && !ch.isSpace()
                    && ch != QLatin1Char('\\'))
                    positions << p;
            }
        }
        if (b.blockFormat().headingLevel() > 0) {
            const QRegularExpressionMatch m = closingRe.match(text);
            if (m.hasMatch())
                positions << b.position() + int(m.capturedStart(1));
        } else if (QTextCursor(b).currentTable()) {
            for (qsizetype i = text.indexOf(QLatin1Char('|')); i >= 0;
                 i = text.indexOf(QLatin1Char('|'), i + 1))
                positions << b.position() + int(i);
        }
        // La marca ya ha hecho su papel. Si se queda, el escritor ve un cambio de formato, y ahí
        // parte los enlaces en dos.
        for (const auto &m : std::as_const(marked)) {
            c.setPosition(m.first.first);
            c.setPosition(m.first.first + m.first.second, QTextCursor::KeepAnchor);
            c.setCharFormat(m.second);
        }
        std::sort(positions.begin(), positions.end());
        positions.erase(std::unique(positions.begin(), positions.end()), positions.end());
        for (qsizetype i = positions.size() - 1; i >= 0; --i) {
            c.setPosition(positions.at(i) + 1);  // el formato es el del carácter
            const QTextCharFormat format = c.charFormat();
            c.setPosition(positions.at(i));
            if (i == 0 && positions.at(i) == b.position()
                && text.startsWith(QLatin1String("[!")) && text.size() > 2 && text.at(2).isLetter()) {
                // El `[!` entero: suelto, Qt escaparía solo la exclamación.
                c.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor, 2);
                c.insertText(QString(2, mdsentinel::kBackslash), format);
            } else {
                c.insertText(QString(mdsentinel::kBackslash), format);
            }
        }
    }
    c.endEditBlock();
}

// ¿Podría lo que hay en `at`, detrás de un `[[a]]`, hacerlo un enlace (`[[a]](b)`, `[[a]][b]`)? `labels` son los
// rótulos que tienen definición.
static bool mayLink(const QString &text, qsizetype at, const QSet<QString> &labels)
{
    if (at >= text.size())
        return false;
    if (text.at(at) == QLatin1Char('('))
        return !isPlainParenthesis(text, at);
    if (text.at(at) != QLatin1Char('['))
        return false;
    // El principio de otro, una nota al pie o un rótulo vacío.
    static const QRegularExpression otherRe(QStringLiteral("\\G\\[(?:\\x{FDEA}?\\[|\\^[^\\s\\]]+\\]|\\])"));
    static const QRegularExpression labelRe(QStringLiteral("\\G\\[((?:\\\\.|[^\\[\\]\\\\\\x{FDD0}-\\x{FDEF}])+)\\]"));
    const QStringView rest = QStringView{text}.mid(at, 1000);
    if (otherRe.matchView(rest).hasMatch())
        return false;
    const QRegularExpressionMatch label = labelRe.matchView(rest);
    return !label.hasMatch() || labels.contains(mdlinkscan::normalized(label.captured(1)));
}

// Los corchetes de `text` que no son de un enlace ni de una tarea (`[/]`, `[TOC]`, `^[nota]`): Qt le pone una barra a
// casi todos, y con ella dejan de valer en los programas que los usan.
static void appendPlainBrackets(QList<qsizetype> &signs, const QString &text, const QSet<QString> &labels)
{
    static const QRegularExpression re(QStringLiteral("(?<![!\\[\\x{FDEA}])\\[([^!^\\[\\]\\x{2028}][^\\[\\]\\x{2028}]*+)\\]"));
    static const QRegularExpression taskRe(QStringLiteral("^[ xX]$"));
    static const QRegularExpression markRe(QStringLiteral("[\\x{FDD0}-\\x{FDEF}]"));
    QRegularExpressionMatchIterator it = re.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const qsizetype at = m.capturedStart();
        const QString label = m.captured(1);
        if (taskRe.match(label).hasMatch() && QStringView{text}.left(at).trimmed().isEmpty())
            continue;
        const QChar next = m.capturedEnd() < text.size() ? text.at(m.capturedEnd()) : QChar();
        if (next == QLatin1Char(':') || next == QLatin1Char('('))  // una definición, o un destino que falta por cerrar
            continue;
        // Con una marca dentro no se sabe cómo quedará el rótulo.
        if (!labels.isEmpty() && (label.contains(markRe) || labels.contains(mdlinkscan::normalized(label))))
            continue;
        if (!mayLink(text, m.capturedEnd(), labels))
            signs << at;
    }
}

// ¿Empieza `text` por una almohadilla que no es la de un título (`#etiqueta`)? Dónde, o -1.
static qsizetype tagAt(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("^\\s*+(#++)"));
    const QRegularExpressionMatch m = re.match(text);
    if (!m.hasMatch() || (m.capturedLength(1) <= 6
                          && (m.capturedEnd() == text.size() || text.at(m.capturedEnd()).isSpace())))
        return -1;
    QString written;
    return mdhardbreak::next(text, m.capturedEnd(), &written) == m.capturedEnd() ? -1 : m.capturedStart(1);
}

void markWikiSyntax(QTextDocument *clone, const QStringList &pieces)
{
    if (!clone)
        return;
    const QSet<QString> labels = labelsIn(pieces);
    QTextCursor c(clone);
    c.beginEditBlock();
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence))
            continue;
        const QString text = b.text();
        QList<qsizetype> signs;
        if (b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) > 0 && mdadmonition::isForeignTitle(text))
            signs << 0;
        QRegularExpressionMatchIterator it = wikiRe().globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            const qsizetype at = m.capturedStart();
            const bool escaped = at > 0 && text.at(at - 1) == mdsentinel::kBackslash;
            if (!escaped && !mayLink(text, m.capturedEnd(), labels)
                && (m.capturedLength(1) > 0 || m.capturedLength(2) == 0))
                signs << at;
        }
        if (text.contains(QLatin1Char('[')))
            appendPlainBrackets(signs, text, labels);
        if (const qsizetype tag = tagAt(text); tag >= 0)
            signs << tag;
        std::sort(signs.begin(), signs.end());
        for (qsizetype i = signs.size() - 1; i >= 0; --i) {
            c.setPosition(b.position() + int(signs.at(i)) + 1);  // el formato es el del signo
            const QTextCharFormat format = c.charFormat();
            c.setPosition(b.position() + int(signs.at(i)));
            c.insertText(QString(mdsentinel::kNoEscape), format);
        }
    }
    c.endEditBlock();
}

QString unescapeWikiSyntax(const QString &markdown)
{
    if (!markdown.contains(mdsentinel::kNoEscape))
        return markdown;
    QString out = markdown;
    return out.replace(mdsentinel::kNoEscape + QStringLiteral("\\"), QString()).remove(mdsentinel::kNoEscape);
}

QList<QPair<qsizetype, qsizetype>> wikiLinksIn(const QString &line)
{
    QList<QPair<qsizetype, qsizetype>> found;
    if (!line.contains(QLatin1String("[[")))
        return found;
    QRegularExpressionMatchIterator it = wikiRe().globalMatch(line);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        // Con una barra y un enlace posible detrás, es un texto cualquiera.
        const QChar next = m.capturedEnd() < line.size() ? line.at(m.capturedEnd()) : QChar();
        if (m.capturedStart() > 0 && line.at(m.capturedStart() - 1) == QLatin1Char('\\')
            && (next == QLatin1Char('(') || next == QLatin1Char('[')))
            continue;
        found << qMakePair(m.capturedStart(), m.capturedEnd());
    }
    return found;
}

QString unescapeTags(const QString &markdown)
{
    if (!markdown.contains(QLatin1String("\\<")))
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    mdfence::Tracker fences;
    for (QString &line : lines) {
        if (fences.feed(line) != mdfence::Tracker::Line::Text)
            continue;
        for (qsizetype i = line.indexOf(QLatin1String("\\<")); i >= 0;
             i = line.indexOf(QLatin1String("\\<"), i + 1)) {
            qsizetype first = i;
            while (first > 0 && line.at(first - 1) == QLatin1Char('\\'))
                --first;
            // Un número par de barras son barras del texto, y ninguna es del `<`.
            const bool escaped = (i - first) % 2 == 0;
            if (escaped && (first == 0 || line.at(first - 1) != mdsentinel::kBackslash))
                line.remove(i, 1);
        }
    }
    return lines.join(QLatin1Char('\n'));
}

QString restoreFromSentinels(const QString &markdown)
{
    if (!markdown.contains(mdsentinel::kBackslash))
        return markdown;
    QString out = markdown;
    out.replace(QString(2, mdsentinel::kBackslash), QStringLiteral("\\[!"));
    out.replace(mdsentinel::kBackslash + QStringLiteral("\\"), QStringLiteral("\\"));
    out.replace(mdsentinel::kBackslash, QLatin1Char('\\'));
    return out;
}

QString literalCell(const QString &text, bool whole)
{
    static const QRegularExpression entityRe(
        QStringLiteral("\\G&(?:#[0-9]{1,7}|#[xX][0-9a-fA-F]{1,6}|[A-Za-z][A-Za-z0-9]{0,47});"));
    // En una dirección los signos son suyos, y una barra la cambiaría. Si va pegada a algo que hay que
    // escapar, ya no se lee como una, y es texto como el demás.
    static const QRegularExpression urlRe(
        QStringLiteral("\\G(?<![^\\s(])(?:https?|ftp)://[^\\s<>`|\\\\*~^$&\\[\\]]+(?!\\S)"));
    const auto inWord = [&text](qsizetype i) {
        return i > 0 && i + 1 < text.size() && text.at(i - 1).isLetterOrNumber()
               && text.at(i + 1).isLetterOrNumber();
    };
    QString out;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        const QChar next = i + 1 < text.size() ? text.at(i + 1) : QChar();
        bool active = false;
        switch (c.unicode()) {
        case '`':
        case '[':
        case '|':
            active = true;
            break;
        case '\\':  // delante de una letra es una barra; de un signo, un escape
            active = next.isNull() || (next.unicode() < 0x80 && !next.isLetterOrNumber()
                                       && !next.isSpace());
            break;
        case '*':
        case '~':
        case '^':
        case '$':
            active = !whole || text.count(c) > 1;
            break;
        case '_':
            active = !inWord(i) && (!whole || text.count(c) > 1);
            break;
        case ']':
            active = !whole;  // podría cerrar el enlace en el que va
            break;
        case '<':
            active = next.isLetter() || next == QLatin1Char('/') || next == QLatin1Char('!')
                     || next == QLatin1Char('?');
            break;
        case '&':
            active = entityRe.match(text, i).hasMatch();
            break;
        case 'h':
        case 'f':
            if (const QRegularExpressionMatch url = urlRe.match(text, i); url.hasMatch()) {
                out += url.captured();
                i = url.capturedEnd() - 1;
                continue;
            }
            break;
        default:
            break;
        }
        if (active)
            out += QLatin1Char('\\');
        out += c;
    }
    return out;
}

}  // namespace mdescape
