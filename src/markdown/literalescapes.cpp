/// \file
/// \brief Implementación de los escapes que Qt no conserva.

#include "literalescapes.h"

#include <algorithm>

#include <QFont>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "codespanfix.h"
#include "fencescan.h"
#include "sentinels.h"
#include "supsub.h"

namespace mdescape {

namespace {

// Los caracteres que abrirían o cerrarían algo al reabrir y que Qt no escapa, o escapa solo a
// veces. En el editor son texto, y tienen que seguir siéndolo.
void appendAmbiguous(QList<int> &positions, const QTextBlock &block)
{
    const bool heading = block.blockFormat().headingLevel() > 0;
    const QString text = block.text();
    QList<QPair<int, int>> raw;  // el código, y lo de dentro de un super/subíndice
    QList<QPair<int, int>> links;
    bool asterisks = false;  // ¿va a haber de los nuestros en el bloque?
    bool underscores = false;
    bool tildes = false;
    bool script = false;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat format = fragment.charFormat();
        asterisks = asterisks || format.fontItalic()
                    || (!heading && format.fontWeight() >= QFont::DemiBold);
        underscores = underscores || (format.fontUnderline() && !format.isAnchor());
        tildes = tildes || format.fontStrikeOut();
        script = script || format.boolProperty(mdsupsub::SupSubProperty);
        // También una dirección que es su propio texto: Qt la escribe como `<dirección>`.
        if (format.fontFixedPitch() || format.boolProperty(mdsupsub::SupSubProperty)
            || (format.isAnchor() && format.anchorHref() == fragment.text()))
            raw << qMakePair(fragment.position(), fragment.position() + fragment.length());
        else if (format.isAnchor())
            links << qMakePair(fragment.position() - block.position(), fragment.length());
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
        QStringLiteral("`|<(?=[A-Za-z][A-Za-z0-9+.-]*:[^\\s<>]*>|[^\\s<>@]+@[^\\s<>@]+>)|&(?=[^\\s;]*;)|\\[(?=[^\\]]*\\]\\()"));
    QRegularExpressionMatchIterator it = alwaysRe.globalMatch(text);
    while (it.hasNext()) {
        const qsizetype at = it.next().capturedStart();
        add(at, at + 1);
    }
    // Marcas de énfasis. Si no hay ninguna con la que emparejarse, no molestan.
    const auto addMarks = [&](QChar mark, bool paired) {
        QList<QPair<qsizetype, qsizetype>> found;
        bool opened = false;
        for (qsizetype i = text.indexOf(mark); i >= 0; i = text.indexOf(mark, i)) {
            const qsizetype start = i;
            while (i < text.size() && text.at(i) == mark)
                ++i;
            const QChar before = start > 0 ? text.at(start - 1) : QLatin1Char(' ');
            const QChar after = i < text.size() ? text.at(i) : QLatin1Char(' ');
            // Un `_` entre letras (`mi_archivo`) no es una marca.
            const bool word = mark == QLatin1Char('_');
            const bool opens = !after.isSpace() && !(word && before.isLetterOrNumber());
            const bool closes = !before.isSpace() && !(word && after.isLetterOrNumber());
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
    addMarks(QLatin1Char('~'), tildes);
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
    if (!heading && start.hasMatch())
        add(start.capturedEnd(), start.capturedEnd() + 1);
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

QString protect(const QString &markdown)
{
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
    const QString mark(mdsentinel::kBackslash);
    for (QTextCursor c = doc->find(mark); !c.isNull(); c = doc->find(mark, c)) {
        const QTextBlock block = c.block();
        const bool code = c.charFormat().fontFixedPitch()
                          || block.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage);
        const int start = c.selectionStart();
        const QString text = block.text();
        const qsizetype at = start - block.position();
        c.setPosition(start);
        c.setPosition(start + (text.size() > at + 1 && text.at(at + 1) == QChar(0xB7) ? 2 : 1),
                      QTextCursor::KeepAnchor);
        c.removeSelectedText();
        if (code || at < 1 || text.at(at - 1) == QLatin1Char('\\'))
            continue;
        QTextCursor literal(doc);
        literal.setPosition(start - 1);
        literal.setPosition(start, QTextCursor::KeepAnchor);
        QTextCharFormat change;
        change.setProperty(LiteralMarkerProperty, true);
        literal.mergeCharFormat(change);
    }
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

void replaceWithSentinels(QTextDocument *clone)
{
    if (!clone)
        return;
    static const QRegularExpression closingRe(QStringLiteral("(?:^|\\s)#*(#)\\s*$"));
    QTextCursor c(clone);
    c.beginEditBlock();
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence))
            continue;
        const QString text = b.text();
        QList<int> positions;  // delante de qué caracteres
        appendAmbiguous(positions, b);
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
                // barras y los corchetes se encarga Qt, salvo del que abre un `[!NOTE]`.
                const QChar ch = text.at(p - b.position());
                if (ch.unicode() < 0x80 && ch.isPrint() && !ch.isLetterOrNumber() && !ch.isSpace()
                    && ch != QLatin1Char('\\')
                    && (ch != QLatin1Char('[') || p == b.position()))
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
                && text.startsWith(QLatin1String("[!"))) {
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

}  // namespace mdescape
