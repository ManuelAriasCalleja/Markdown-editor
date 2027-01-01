/// \file
/// \brief Implementación de las notas al pie: detección, protección de las
///        definiciones y renderizado de las referencias.

#include "footnotes.h"

#include <algorithm>

#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include "emphasis.h"
#include "fencescan.h"
#include "literalescapes.h"
#include "rawhtml.h"
#include "mathblocks.h"
#include "sentinels.h"
#include "tablescan.h"

namespace {

// `[^id]` con id sin espacios ni `]`. El id admite letras, dígitos, `-` y `_`,
// que es lo que aceptan las implementaciones habituales de footnotes.
const QRegularExpression &tokenRe()
{
    static const QRegularExpression re(QStringLiteral(R"(\[\^([^\]\s]+)\])"));
    return re;
}

// Sustituye temporalmente al `:` de una definición durante la carga.
constexpr QChar kColonSentinel = mdsentinel::kFootnoteColon;

// Dónde cambia el énfasis en un bloque, en orden y contando desde su principio.
QList<int> styleChanges(const QTextBlock &block)
{
    QList<int> changes;
    int last = -1;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        // En un encabezado solo cuenta la negrita propia, y en lo demás, el peso.
        const int style = mdemphasis::styleOf(fragment.charFormat(), true) * 16
                          + mdemphasis::styleOf(fragment.charFormat(), false);
        if (last >= 0 && style != last)
            changes << fragment.position() - block.position();
        last = style;
    }
    return changes;
}

// Lo que empieza en `at`, ya en la columna de lo de una nota, y puede ir pegado a un párrafo.
enum class Start { None, Item, Line, Table };

Start startOf(const QString &line, qsizetype at, const QString &next)
{
    static const QRegularExpression re(QStringLiteral(
        "^(?:#{1,6}(?:[ \\t]|$)|(?:(?:\\*[ \\t]*+){3,}|(?:_[ \\t]*+){3,}|(?:-[ \\t]++){2,}-[ \\t]*)$)"));
    const QStringView text = QStringView{line}.mid(at);
    if (mdfence::markerLen(line, at) > 0 && mdfence::interruptsText(line, at))
        return Start::Item;
    if (re.matchView(text).hasMatch())
        return Start::Line;
    return mdtablescan::startsTable(text.trimmed(), QStringView{next}.mid(mdfence::quotePrefixLen(next)).trimmed())
               ? Start::Table : Start::None;
}

}  // namespace

QList<mdfootnote::Footnote> mdfootnote::references(const QString &text)
{
    QList<Footnote> out;
    auto it = tokenRe().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        // Una definición es `[^id]:`; su rótulo no es una referencia.
        const int after = m.capturedEnd();
        if (after < text.size() && text.at(after) == QLatin1Char(':'))
            continue;
        out.append({int(m.capturedStart()), int(m.capturedLength()), m.captured(1)});
    }
    return out;
}

QList<mdfootnote::Footnote> mdfootnote::definitions(const QString &text)
{
    // `[^id]:` al principio de línea, con hasta 3 espacios de sangría.
    static const QRegularExpression defRe(
        QStringLiteral(R"((?:^|\n)[ ]{0,3}(\[\^([^\]\s]+)\]):)"));
    QList<Footnote> out;
    auto it = defRe.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        // El grupo 1 es el rótulo `[^id]` (sin los `:`); longitud +1 para incluir
        // los dos puntos en el token de la definición.
        out.append({int(m.capturedStart(1)), int(m.capturedLength(1)) + 1, m.captured(2)});
    }
    return out;
}

QString mdfootnote::separateEdges(const QString &markdown)
{
    static const QRegularExpression lineRe(QStringLiteral("^(?:=+|--)[ \\t]*$"));
    static const QRegularExpression ruleRe(QStringLiteral("^-{3,}[ \\t]*$"));
    if (!markdown.contains(QLatin1String("[^")))
        return markdown;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    mdfence::indentedCode(lines, nullptr, &places);
    const QList<bool> html = mdhtml::htmlLines(markdown);
    QStringList out;
    out.reserve(lines.size());
    // Separado de la nota, un número abre un elemento, y lo que vaya en su columna es de él.
    qsizetype item = -1;
    bool apart = false;  // ¿va ya lo de la nota separado de su párrafo?
    bool left = false;   // ¿o ha acabado ya la nota en un número o una raya sin sangría?
    QString inside;      // con qué empiezan las líneas de lo que va aparte
    int quotes = 0;      // y en cuántas citas está
    Start last = Start::None;  // y qué es lo último que lleva; nada, un párrafo
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const int prefix = mdfence::quotePrefixLen(line);
        qsizetype at = prefix;
        while (at < line.size() && line.at(at).isSpace())
            ++at;
        const mdfence::Place &place = places.at(i);
        const qsizetype column = mdfence::columnsOf(line, prefix, at) - place.content;
        // Una cita pegada a la nota: lo de debajo es del mismo código, y no texto de la cita.
        if (!apart && !left && !html.at(i) && i > 0 && places.at(i - 1).ofNote
            && place.quotes > places.at(i - 1).quotes) {
            const int own = mdfence::quotePrefixLen(line, places.at(i - 1).quotes);
            const qsizetype lead = mdfence::columnsOf(line, own, line.indexOf(QLatin1Char('>'), own))
                                   - places.at(i - 1).content;
            if (lead > 3 && lead < 8)
                out << mdfence::blankLine(line.left(own));
        }
        // Una valla pegada a la nota va también en el código.
        if (!apart && !left && place.kind == mdfence::LineKind::Opens && place.deep && column < 8 && i > 0
            && places.at(i - 1).ofNote)
            out << mdfence::blankLine(line.left(prefix));
        apart = apart && place.goesOn;
        left = left && place.goesOn;
        // Sin la sangría, o sin la `>`, seguía al último párrafo, que ya va aparte.
        if (apart && (place.afterNote || place.quotes < quotes) && (last == Start::None || last == Start::Item)
            && (mdfence::markerLen(line, at) == 0 || (place.deep && place.quotes < quotes)) && !ruleRe.match(line.mid(at)).hasMatch()) {
            out << inside + line.mid(at);
            continue;
        }
        apart = apart && !place.afterNote;
        // Lo de la nota va cuatro columnas dentro, y Qt lo toma por texto de su primer párrafo. Detrás de una
        // línea en blanco es un código sangrado, que se guarda letra a letra.
        if (!left && place.ofNote && place.deep && (apart || column < 8) && !html.at(i)) {
            const Start start =
                startOf(line, at, i + 1 < lines.size() && places.at(i + 1).deep ? lines.at(i + 1) : QString());
            if (!apart && start != Start::None) {
                out << mdfence::blankLine(line.left(prefix));
                apart = true;
                inside = line.left(prefix) + QString(place.content + 4, QLatin1Char(' '));
                quotes = place.quotes;
            }
            last = start == Start::None && last == Start::Table ? last : start;
        }
        item = places.at(i).afterNote ? item : -1;
        if (places.at(i).afterNote && !html.at(i)
            && (item < 0 || mdfence::columnsOf(line, prefix, at) < item)) {
            // Y unos guiones de más son una raya, no el subrayado de la nota.
            if ((mdfence::markerLen(line, at) > 0 && !mdfence::interruptsText(line, at))
                || ruleRe.match(line.mid(at)).hasMatch()) {
                out << mdfence::blankLine(line.left(prefix));
                left = true;
                // Sin nada detrás, lo suyo empieza a una columna del número.
                const int length = mdfence::markerLen(line, at);
                if (mdfence::isBareBullet(line)) {
                    qsizetype end = line.size();
                    while (end > at && line.at(end - 1).isSpace())
                        --end;
                    item = mdfence::columnsOf(line, prefix, end) + 1;
                } else {
                    item = length > 0 ? mdfence::columnsOf(line, prefix, at + length) : -1;
                }
            } else if (lineRe.match(line.mid(at)).hasMatch())
                line.insert(at, QLatin1Char('\\'));
        }
        out << line;
    }
    return out.join(QLatin1Char('\n'));
}

QString mdfootnote::protectFootnotes(const QString &markdown)
{
    // 1: las citas y las viñetas en las que esté · 2: el rótulo
    static const QRegularExpression defRe(
        QStringLiteral("^((?:[ \\t>]|(?:[-*+]|\\d{1,9}[.)])[ \\t])*)(\\[\\^[^\\]\\s]+\\]):"));
    static const QRegularExpression markerRe(QStringLiteral("[^ \\t>]"));
    if (!markdown.contains(QLatin1String("[^")))
        return markdown;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    QStringList out;
    out.reserve(lines.size());
    for (qsizetype i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const bool text = places.at(i).kind == mdfence::LineKind::Text && !code.at(i);
        const QRegularExpressionMatch m = defRe.match(line);
        if (!text || !m.hasMatch()) {
            out << line;
            continue;
        }
        const QString prefix = m.captured(1);
        line[m.capturedEnd(2)] = kColonSentinel;
        // Empieza un bloque aunque vaya pegada al texto de antes, y Qt las juntaba en un párrafo. Más de
        // tres columnas dentro de donde esté, sí es del párrafo.
        const int quotes = mdfence::quotePrefixLen(line);
        if (!out.isEmpty() && !places.at(i).deep && !prefix.contains(markerRe)) {
            const QString &above = out.last();
            const int before = mdfence::quotePrefixLen(above);
            if (!QStringView{above}.mid(before).trimmed().isEmpty() 
                && !(mdfence::isBareBullet(above) && places.at(i - 1).inner > places.at(i - 1).content))
                out << mdfence::blankLine(before < quotes ? above.left(before) : line.left(quotes));
        }
        out << line;
    }
    return out.join(QLatin1Char('\n'));
}

QString mdfootnote::nextId(const QString &markdown)
{
    int maxId = 0;
    auto it = tokenRe().globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        bool ok = false;
        const int n = m.captured(1).toInt(&ok);
        if (ok && n > maxId)
            maxId = n;
    }
    return QString::number(maxId + 1);
}

QTextCharFormat mdfootnote::refFormat(const QString &id)
{
    QTextCharFormat f;
    f.setVerticalAlignment(QTextCharFormat::AlignSuperScript);
    f.setProperty(IsFootnoteRefProperty, true);
    f.setProperty(FootnoteIdProperty, id);
    return f;
}

void mdfootnote::renderFootnotesInDocument(QTextDocument *doc)
{
    if (!doc)
        return;
    QTextCursor edit(doc);
    edit.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada una
    // Restaura los `:` de las definiciones que protectFootnotes() sustituyó por el
    // centinela antes de setMarkdown(). Se hace primero para que el texto de los
    // bloques quede ya canónico al buscar referencias.
    for (QTextCursor c = doc->find(QString(kColonSentinel)); !c.isNull();
         c = doc->find(QString(kColonSentinel), c))
        c.insertText(QStringLiteral(":"));

    for (QTextBlock block = doc->begin(); block != doc->end(); block = block.next()) {
        // En el código, `[^a-z]` no es una nota.
        const QTextBlockFormat format = block.blockFormat();
        if (format.hasProperty(QTextFormat::BlockCodeLanguage)
            || format.hasProperty(QTextFormat::BlockCodeFence) || format.nonBreakableLines())
            continue;
        const QString text = block.text();
        const QList<Footnote> refs = references(text);
        if (refs.isEmpty())
            continue;
        const int base = block.position();
        const QList<int> changes = styleChanges(block);  // una vez por párrafo, que puede tener miles
        for (const Footnote &r : refs) {
            // No tocar referencias dentro de código o de una fórmula: se mira el
            // formato del primer carácter del token.
            QTextCursor probe(doc);
            probe.setPosition(base + r.start + 1);
            const QTextCharFormat at = probe.charFormat();
            if (at.fontFixedPitch() || at.boolProperty(mdmath::IsMathProperty))
                continue;
            if (at.boolProperty(IsFootnoteRefProperty))
                continue;  // ya renderizada (idempotencia)
            // Con una barra delante (`\[^1]`, `[\^1]`) es texto.
            probe.setPosition(base + r.start + 2);
            if (at.boolProperty(mdescape::LiteralMarkerProperty)
                || probe.charFormat().boolProperty(mdescape::LiteralMarkerProperty))
                continue;

            QTextCursor cur(doc);
            cur.setPosition(base + r.start);
            cur.setPosition(base + r.start + r.length, QTextCursor::KeepAnchor);
            QTextCharFormat format = refFormat(r.id);
            const auto change = std::upper_bound(changes.cbegin(), changes.cend(), r.start);
            if (change != changes.cend() && *change < r.start + r.length)
                format.setProperty(MarkedIdProperty, true);
            cur.mergeCharFormat(format);
        }
    }
    edit.endEditBlock();
}

int mdfootnote::definitionBlockNumber(const QTextDocument *doc, const QString &id)
{
    if (!doc)
        return -1;
    for (QTextBlock block = doc->begin(); block != doc->end(); block = block.next()) {
        const QList<Footnote> defs = definitions(block.text());
        for (const Footnote &d : defs)
            if (d.id == id)
                return block.blockNumber();
    }
    return -1;
}
