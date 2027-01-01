/// \file
/// \brief Implementación de las admoniciones: detección de marcadores, estilo de
///        «callout» en el documento y des-escapado para la serialización.

#include "admonitions.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>

#include "codeblock.h"
#include "fencescan.h"
#include "listprefix.h"
#include "literalescapes.h"
#include "quotes.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "tableedit.h"
#include "themespec.h"

namespace {

constexpr int kTintAlpha = 28;  // el del fondo del aviso

// Primera «línea» de un bloque: dentro de un QTextBlock los saltos de párrafo son
// separadores Unicode (U+2028/U+2029), no '\n'. Cortamos por el primero de ellos.
QString firstLineOf(const QString &text)
{
    for (int i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('\n') || c == QChar::LineSeparator
            || c == QChar::ParagraphSeparator)
            return text.left(i);
    }
    return text;
}

const QRegularExpression &markerRe()
{
    static const QRegularExpression re(
        QStringLiteral(R"(^\s*\[!(NOTE|TIP|IMPORTANT|WARNING|CAUTION)\]\s*$)"),
        QRegularExpression::CaseInsensitiveOption);
    return re;
}

bool isBlockquote(const QTextBlockFormat &bf)
{
    return bf.intProperty(QTextFormat::BlockQuoteLevel) > 0;
}

int levelOf(const QString &line)
{
    return int(QStringView{line}.left(mdfence::quotePrefixLen(line)).count(QLatin1Char('>')));
}

QString bodyOf(const QString &line)
{
    return line.mid(mdfence::quotePrefixLen(line));
}

// La línea `next` sigue al párrafo del marcador sin llevar su cita: la misma, con el principio de las
// del aviso (`prefix`). En su propio párrafo no puede empezar otra cosa.
QString broughtInside(const QString &next, const QString &prefix)
{
    static const QRegularExpression blockRe(QStringLiteral(
        "^(?:#{1,6}(?:[ \\t]|$)|>|\\[!|```|~~~|(?:[-+*]|\\d{1,9}(?=[.)]))(?:[.)]?(?:[ \\t]|$))|(?:[-*_][ \\t]*+){3,}$)"));
    static const QRegularExpression signRe(QStringLiteral("\\D"));
    QString text = bodyOf(next).trimmed();
    // Una barra o dos espacios al final son un salto forzado.
    text += QStringView{next}.mid(next.lastIndexOf(text) + text.size());
    if (blockRe.match(text).hasMatch())
        text.insert(text.indexOf(signRe), QLatin1Char('\\'));
    return prefix + QLatin1Char(' ') + text;
}

// ¿Puede ir `body` justo debajo del marcador sin dejar de ser lo que es? No, si es código sangrado,
// el subrayado de un título o una lista que no empieza en uno.
bool fitsBelow(const QString &body)
{
    static const QRegularExpression re(
        QStringLiteral("^(?: {4}|\\t| {0,3}(?:=+|-+)[ \\t]*$| {0,3}(?!1[.)])\\d{1,9}[.)](?:[ \\t]|$))"));
    return !body.trimmed().isEmpty() && !re.match(body).hasMatch();
}

}  // namespace

QString mdadmonition::protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1String("[!")))
        return markdown;
    // 1: sangría y viñetas · 2: las `>` · 3: el marcador
    static const QRegularExpression re(
        QStringLiteral("^((?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}+)*[ \\t]*)((?:>[ \\t]*)+)"
                       "(\\[!(?:NOTE|TIP|IMPORTANT|WARNING|CAUTION)\\])[ \\t]*$"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression headingRe(QStringLiteral("^ {0,3}#{1,6}(?:[ \\t]|$)"));
    static const QRegularExpression notSpaceRe(QStringLiteral("\\S"));
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(lines, nullptr, &places);
    const QList<bool> html = mdhtml::blockLines(markdown);
    bool open = true;  // ¿puede empezar un párrafo en esta línea de la cita?
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = places.at(i).kind;
        const QRegularExpressionMatch m = re.match(line);
        const bool starts = open;
        // Lo de un bloque de HTML es suyo, y se guarda como está.
        if (html.at(i)) {
            out << line;
            open = true;
            continue;
        }
        open = kind == mdfence::Tracker::Line::Closes || bodyOf(line).trimmed().isEmpty()
               || headingRe.match(bodyOf(line)).hasMatch();
        if (kind != mdfence::Tracker::Line::Text || indented.at(i) || !m.hasMatch()) {
            out << line;
            continue;
        }
        QString indent = m.captured(1);
        const bool item = !indent.trimmed().isEmpty();
        const int level = int(m.capturedView(2).count(QLatin1Char('>')));
        const bool inside =
            !item && i > 0 && levelOf(lines.at(i - 1)) >= level && !places.at(i).opensQuote;
        if ((inside && !starts) || places.at(i).afterText || places.at(i).deep) {
            out << line;
            continue;
        }
        open = true;
        // El marcador es un bloque aparte: lo de debajo no sigue a ningún párrafo.
        const QString prefix = indent.replace(notSpaceRe, QStringLiteral(" ")) + m.captured(2).trimmed();
        const bool follows = i + 1 < lines.size() && levelOf(lines.at(i + 1)) < level
                             && places.at(i + 1).kind == mdfence::Tracker::Line::Text;
        if (follows && places.at(i + 1).goesOn)
            lines[i + 1] = broughtInside(lines.at(i + 1), prefix);
        const QString below = i + 1 < lines.size() && levelOf(lines.at(i + 1)) == level
                                  ? bodyOf(lines.at(i + 1)) : QString();
        const bool tight = fitsBelow(below);
        const int layout = (tight ? Tight : 0) | (inside ? InsideQuote : 0);
        out << m.captured(1) + m.captured(2) + m.captured(3)
                   + QString(layout, mdsentinel::kItemFiller);
        // Fuera de la cita, un número que no es el 1 es para Qt texto del párrafo.
        const QString outside = follows && below.isNull() ? lines.at(i + 1) : QString();
        const qsizetype start = outside.indexOf(notSpaceRe, mdfence::quotePrefixLen(outside));
        if (!below.trimmed().isEmpty() || (start >= 0 && mdfence::markerLen(outside, start) > 0))
            out << prefix;
        // Una etiqueta sola ahí es texto del aviso. Tras la línea en blanco empezaría un bloque de HTML, que
        // se llevaría la lista que tuviera debajo.
        if (mdhtml::isLoneTag(below.trimmed()) && !mdhtml::opensBlock(below.trimmed()))
            lines[i + 1].insert(lines.at(i + 1).indexOf(QLatin1Char('<')), mdsentinel::kItemFiller);
    }
    return out.join(QLatin1Char('\n'));
}

void mdadmonition::applyMarks(QTextDocument *doc)
{
    if (!doc)
        return;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        const int layout = int(text.count(mdsentinel::kItemFiller));
        if (layout == 0 || !isBlockquote(b.blockFormat())
            || markerKeyword(QString(text).remove(mdsentinel::kItemFiller)).isEmpty())
            continue;
        QTextBlockFormat format;
        format.setProperty(LayoutProperty, layout);
        QTextCursor(b).mergeBlockFormat(format);  // las marcas las quita `clearItemFillers`
    }
}

void mdadmonition::markBlocks(QTextDocument *clone)
{
    if (!clone)
        return;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        QTextCursor c(b);
        if (!isMarker(b) || c.currentTable())
            continue;
        c.movePosition(QTextCursor::EndOfBlock);
        // Una más, para que lo normal (ninguna de las dos cosas) también se vea.
        c.insertText(QString(1 + b.blockFormat().intProperty(LayoutProperty),
                             mdsentinel::kAdmonition), QTextCharFormat());
    }
}

void mdadmonition::protectCode(QTextDocument *clone)
{
    if (!clone)
        return;
    QTextCursor c(clone);
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (!mdcodeblock::isCode(b.blockFormat()))
            continue;
        if (const qsizetype at = b.text().indexOf(QLatin1String("\\[!")); at >= 0) {
            c.setPosition(b.position() + int(at) + 1);
            c.insertText(QString(mdsentinel::kAdmonition));
        }
    }
}

QString mdadmonition::restoreLines(const QString &markdown)
{
    if (!markdown.contains(mdsentinel::kAdmonition))
        return markdown;
    const auto blankQuote = [](const QString &line) { return bodyOf(line).trimmed().isEmpty(); };
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const int layout = int(line.count(mdsentinel::kAdmonition)) - 1;
        line.remove(mdsentinel::kAdmonition);
        const int level = levelOf(line);
        if (layout < 0 || level == 0 || markerKeyword(bodyOf(line)).isEmpty()) {
            out << line;
            continue;
        }
        // Una línea en blanco de verdad: con `>` sería la misma cita, y GitHub no vería el aviso.
        if (!(layout & InsideQuote) && !out.isEmpty() && levelOf(out.last()) >= level) {
            while (!out.isEmpty() && blankQuote(out.last()))
                out.removeLast();
            if (!out.isEmpty())
                out << (level > 1 ? mdfence::blankLine(line.left(line.lastIndexOf(QLatin1Char('>'))))
                                  : QString());
        }
        out << line;
        if (!(layout & Tight))
            continue;
        qsizetype next = i + 1;
        while (next < lines.size() && levelOf(lines.at(next)) == level && blankQuote(lines.at(next)))
            ++next;
        if (next > i + 1 && next < lines.size() && levelOf(lines.at(next)) == level
            && fitsBelow(bodyOf(lines.at(next))) && !mdlistprefix::isEmptyItem(bodyOf(lines.at(next))))
            i = next - 1;
    }
    return out.join(QLatin1Char('\n'));
}

const QList<mdadmonition::Type> &mdadmonition::types()
{
    static const QList<Type> t = {
        {QStringLiteral("NOTE"), QColor(47, 109, 222)},       // azul
        {QStringLiteral("TIP"), QColor(34, 160, 80)},         // verde
        {QStringLiteral("IMPORTANT"), QColor(137, 87, 229)},  // violeta
        {QStringLiteral("WARNING"), QColor(191, 135, 0)},     // ámbar
        {QStringLiteral("CAUTION"), QColor(210, 60, 55)},     // rojo
    };
    return t;
}

QString mdadmonition::markerKeyword(const QString &blockText)
{
    const QRegularExpressionMatch m = markerRe().match(firstLineOf(blockText));
    return m.hasMatch() ? m.captured(1).toUpper() : QString();
}

bool mdadmonition::isForeignTitle(const QString &line)
{
    static const QRegularExpression re(
        QStringLiteral("^\\[!(?!(?:NOTE|TIP|IMPORTANT|WARNING|CAUTION)\\][ \\t]*$)[^\\]\\[!\\s][^\\]\\[]*\\][-+]?(?:[ \\t\\x{2028}\\x{FDD2}-\\x{FDEF}]|$)"),
        QRegularExpression::CaseInsensitiveOption);
    return re.match(line).hasMatch();
}

bool mdadmonition::isMarker(const QTextBlock &block)
{
    return isBlockquote(block.blockFormat()) && !mdcodeblock::isCode(block.blockFormat())
           && !markerKeyword(block.text()).isEmpty() && !mdescape::hasLiteralMarker(block);
}

QColor mdadmonition::accentFor(const QString &keyword)
{
    for (const Type &t : types())
        if (t.keyword == keyword)
            return t.accent;
    return QColor(47, 109, 222);
}

QColor mdadmonition::titleColor(const QString &keyword, const QColor &page)
{
    // Algo más de los 4,5:1 de la norma: con la luz cálida la página pierde una décima parte.
    constexpr double kWanted = 5.1;
    constexpr double kTint = kTintAlpha / 255.0;
    const QColor accent = accentFor(keyword);
    const auto mix = [&](int a, int b) { return qRound(a * kTint + b * (1 - kTint)); };
    const QColor ground(mix(accent.red(), page.red()), mix(accent.green(), page.green()),
                        mix(accent.blue(), page.blue()));
    const int step = mdtheme::contrastRatio(ground, Qt::white) > mdtheme::contrastRatio(ground, Qt::black)
                         ? 2 : -2;
    int hue = 0;
    int saturation = 0;
    int lightness = 0;
    accent.getHsl(&hue, &saturation, &lightness);
    QColor color = accent;
    while (mdtheme::contrastRatio(color, ground) < kWanted && lightness > 1 && lightness < 254) {
        lightness += step;
        color = QColor::fromHsl(hue, saturation, lightness);
    }
    return color;
}

QString mdadmonition::skeleton(const QString &keyword)
{
    // Línea en blanco de cita entre el marcador y el contenido para que Qt los
    // mantenga en bloques separados (si no, los fundiría en un solo párrafo).
    return QStringLiteral("> [!%1]\n>\n> ").arg(keyword);
}

QString mdadmonition::unescapeMarkers(const QString &markdown)
{
    // Quita la barra que toMarkdown() antepone al `[` del marcador, solo cuando va
    // en una línea de cita (`>`), para no tocar texto que diga `\[!...]` a propósito.
    static const QRegularExpression re(
        QStringLiteral(R"((^|\n)([ \t]*(?:>[ \t]*)+)\\(\[!(?:NOTE|TIP|IMPORTANT|WARNING|CAUTION)\]))"),
        QRegularExpression::CaseInsensitiveOption);
    QString out = markdown;
    out.replace(re, QStringLiteral("\\1\\2\\3"));
    return out;
}

void mdadmonition::renderAdmonitionsInDocument(QTextDocument *doc)
{
    if (!doc)
        return;

    // Un solo edit block para todos los callouts: cada mergeBlockFormat/
    // mergeCharFormat sería si no un re-trazado y un undo independientes (parpadeo
    // con varias admoniciones). Anidado bajo renderPasses al cargar; suelto al
    // insertar desde insertcontroller. beginEditBlock anida sin problema.
    QTextCursor guard(doc);
    guard.beginEditBlock();
    for (QTextBlock block = doc->begin(); block != doc->end(); block = block.next()) {
        if (!isMarker(block))
            continue;
        const QString kw = markerKeyword(block.text());
        const QColor accent = accentFor(kw);
        QColor tint = accent;
        tint.setAlpha(kTintAlpha);  // fondo translúcido: legible en temas claros y oscuros
        const int level = block.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);

        // El callout abarca el bloque del marcador y las citas siguientes (su
        // contenido) hasta que se acaba la cita o empieza otro marcador.
        for (QTextBlock cur = block; cur != doc->end(); cur = cur.next()) {
            const bool first = (cur == block);
            if (!first) {
                if (!isBlockquote(cur.blockFormat())
                    || mdquote::splitLevel(cur.previous().blockFormat(), cur.blockFormat()) >= 0
                    || cur.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) < level
                    || isMarker(cur))
                    break;
            }

            QTextCursor bc(cur);
            if (QTextTable *table = bc.currentTable()) {  // el fondo, en la tabla entera
                if (cur.position() == table->firstPosition())
                    mdtable::setBackground(table, tint);
                continue;
            }
            if (mdtable::isTableFiller(cur))
                continue;
            QTextBlockFormat bf;
            bf.setBackground(tint);
            bc.mergeBlockFormat(bf);  // solo añade el fondo; conserva la cita

            if (first) {
                // Título (la línea del marcador) en color de acento. Solo color:
                // la negrita/cursiva sí se serializan a Markdown (`**…**`) y
                // romperían el marcador; el color no es expresable, así que se
                // descarta al guardar y no afecta al round-trip.
                const int lineLen = firstLineOf(cur.text()).size();
                QTextCursor tc(cur);
                tc.movePosition(QTextCursor::StartOfBlock);
                tc.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, lineLen);
                QTextCharFormat cf;
                // El de una página blanca, para el papel y lo exportado. En pantalla lo cambia el
                // resaltador por el que se lee sobre la del tema.
                cf.setForeground(titleColor(kw, Qt::white));
                tc.mergeCharFormat(cf);
            }
        }
    }
    guard.endEditBlock();
}
