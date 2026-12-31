/// \file
/// \brief Implementación de las admoniciones: detección de marcadores, estilo de
///        «callout» en el documento y des-escapado para la serialización.

#include "admonitions.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>

#include "fencescan.h"
#include "literalescapes.h"
#include "sentinels.h"
#include "tableedit.h"

namespace {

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

// ¿Puede ir `body` justo debajo del marcador sin dejar de ser lo que es? No, si es código sangrado,
// el subrayado de un título o una lista que no empieza en uno.
bool fitsBelow(const QString &body)
{
    static const QRegularExpression re(
        QStringLiteral("^(?: {4}|\\t| {0,3}(?:=+|-+)[ \\t]*$| {0,3}(?!1[.)])\\d{1,9}[.)](?:[ \\t]|$))"));
    return !body.trimmed().isEmpty() && !re.match(body).hasMatch();
}

// ¿Está la línea `i`, con más de tres espacios delante, dentro de una lista? Si no, es código.
bool insideList(const QStringList &lines, qsizetype i)
{
    static const QRegularExpression itemRe(
        QStringLiteral("^ {0,3}(?:[-*+]|\\d{1,9}[.)])[ \\t]"));
    while (--i >= 0) {
        const QString &line = lines.at(i);
        if (itemRe.match(line).hasMatch())
            return true;
        if (!line.isEmpty() && !line.at(0).isSpace())
            return false;
    }
    return false;
}

}  // namespace

QString mdadmonition::protect(const QString &markdown)
{
    if (!markdown.contains(QLatin1String("[!")))
        return markdown;
    // 1: sangría y viñetas · 2: las `>` · 3: el marcador
    static const QRegularExpression re(
        QStringLiteral("^((?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4})*[ \\t]*)((?:>[ \\t]{0,4})+)"
                       "(\\[!(?:NOTE|TIP|IMPORTANT|WARNING|CAUTION)\\])[ \\t]*$"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression headingRe(QStringLiteral("^ {0,3}#{1,6}(?:[ \\t]|$)"));
    static const QRegularExpression notSpaceRe(QStringLiteral("\\S"));
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QStringList out;
    out.reserve(lines.size());
    mdfence::Tracker tracker;
    bool open = true;  // ¿puede empezar un párrafo en esta línea de la cita?
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Tracker::Line kind = tracker.feed(line);
        const QRegularExpressionMatch m = re.match(line);
        const bool starts = open;
        open = kind == mdfence::Tracker::Line::Closes || bodyOf(line).trimmed().isEmpty()
               || headingRe.match(bodyOf(line)).hasMatch();
        if (kind != mdfence::Tracker::Line::Text || !m.hasMatch()) {
            out << line;
            continue;
        }
        QString indent = m.captured(1);
        const bool item = !indent.trimmed().isEmpty();
        const int level = int(m.capturedView(2).count(QLatin1Char('>')));
        const bool inside = !item && i > 0 && levelOf(lines.at(i - 1)) >= level;
        const qsizetype spaces = line.indexOf(notSpaceRe);
        if ((inside && !starts) || (spaces > 3 && !insideList(lines, i))) {
            out << line;
            continue;
        }
        open = true;
        const bool tight = i + 1 < lines.size() && levelOf(lines.at(i + 1)) == level
                           && fitsBelow(bodyOf(lines.at(i + 1)));
        const int layout = (tight ? Tight : 0) | (inside ? InsideQuote : 0);
        out << m.captured(1) + m.captured(2) + m.captured(3)
                   + QString(layout, mdsentinel::kItemFiller);
        if (tight)
            out << indent.replace(notSpaceRe, QStringLiteral(" ")) + m.captured(2).trimmed();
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
        if (!isBlockquote(b.blockFormat()) || markerKeyword(b.text()).isEmpty()
            || mdescape::hasLiteralMarker(b) || c.currentTable())
            continue;
        c.movePosition(QTextCursor::EndOfBlock);
        // Una más, para que lo normal (ninguna de las dos cosas) también se vea.
        c.insertText(QString(1 + b.blockFormat().intProperty(LayoutProperty),
                             mdsentinel::kAdmonition), QTextCharFormat());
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
                out << (level > 1 ? line.left(line.lastIndexOf(QLatin1Char('>'))).trimmed()
                                  : QString());
        }
        out << line;
        if (!(layout & Tight))
            continue;
        qsizetype next = i + 1;
        while (next < lines.size() && levelOf(lines.at(next)) == level && blankQuote(lines.at(next)))
            ++next;
        if (next > i + 1 && next < lines.size() && levelOf(lines.at(next)) == level
            && fitsBelow(bodyOf(lines.at(next))))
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

QColor mdadmonition::accentFor(const QString &keyword)
{
    for (const Type &t : types())
        if (t.keyword == keyword)
            return t.accent;
    return QColor(47, 109, 222);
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
        if (!isBlockquote(block.blockFormat()))
            continue;
        const QString kw = markerKeyword(block.text());
        if (kw.isEmpty() || mdescape::hasLiteralMarker(block))
            continue;

        const QColor accent = accentFor(kw);
        QColor tint = accent;
        tint.setAlpha(28);  // fondo translúcido: legible en temas claros y oscuros
        const int level = block.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);

        // El callout abarca el bloque del marcador y las citas siguientes (su
        // contenido) hasta que se acaba la cita o empieza otro marcador.
        for (QTextBlock cur = block; cur != doc->end(); cur = cur.next()) {
            const bool isMarker = (cur == block);
            if (!isMarker) {
                if (!isBlockquote(cur.blockFormat())
                    || cur.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) < level
                    || !markerKeyword(cur.text()).isEmpty())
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

            if (isMarker) {
                // Título (la línea del marcador) en color de acento. Solo color:
                // la negrita/cursiva sí se serializan a Markdown (`**…**`) y
                // romperían el marcador; el color no es expresable, así que se
                // descarta al guardar y no afecta al round-trip.
                const int lineLen = firstLineOf(cur.text()).size();
                QTextCursor tc(cur);
                tc.movePosition(QTextCursor::StartOfBlock);
                tc.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, lineLen);
                QTextCharFormat cf;
                cf.setForeground(accent);
                tc.mergeCharFormat(cf);
            }
        }
    }
    guard.endEditBlock();
}
