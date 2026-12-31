/// \file
/// \brief Implementación de los destinos de enlaces e imágenes.

#include "linktargets.h"

#include <algorithm>

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include "codespanfix.h"
#include "sentinels.h"

namespace mdlink {

namespace {

// Al abrir, el signo que otro tomaría por suyo (`$`, `~`) o que partiría el texto alternativo viaja
// como una letra que va detrás de esta marca. Al guardar es otra cosa (mdoutline).
constexpr QChar kSign = mdsentinel::kOutlineMark;
constexpr ushort kShift = 0x100;

bool isAsciiPunct(QChar c)
{
    return c.unicode() > 0x20 && c.unicode() < 0x7F && !c.isLetterOrNumber();
}

void appendSign(QString &out, QChar c)
{
    out += kSign;
    out += QChar(ushort(c.unicode() + kShift));
}

QString withSigns(const QString &text)
{
    if (!text.contains(kSign))
        return text;
    QString out;
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text.at(i) == kSign && i + 1 < text.size())
            out += QChar(ushort(text.at(++i).unicode() - kShift));
        else
            out += text.at(i);
    }
    return out;
}

QString protectAlt(const QString &alt)
{
    static const QRegularExpression breakRe(QStringLiteral("[ \\t]*\\n[ \\t>]*"));
    QString text = alt;
    text.replace(breakRe, QStringLiteral(" "));
    QString out;
    for (qsizetype i = 0; i < text.size(); ++i) {
        QChar c = text.at(i);
        const bool escaped =
            c == QLatin1Char('\\') && i + 1 < text.size() && isAsciiPunct(text.at(i + 1));
        if (escaped)
            c = text.at(++i);
        if (escaped || QStringLiteral("*_~`&<$^:").contains(c))
            appendSign(out, c);
        else
            out += c;
    }
    return out;
}

// Una dirección con `$` o `~` no lleva dentro ni fórmulas ni subíndices. Y Qt empareja sus `*` y
// sus `_` con los del texto de fuera.
QString protectTarget(const QString &target)
{
    QString out;
    for (const QChar c : target) {
        if (QStringLiteral("$^~*_").contains(c))
            appendSign(out, c);
        else
            out += c;
    }
    return out;
}

// El destino, de manera que se vuelva a leer entero.
QString writable(const QString &target)
{
    int depth = 0;
    bool plain = !target.startsWith(QLatin1Char('<'));
    QString escaped;
    for (qsizetype i = 0; i < target.size(); ++i) {
        const QChar c = target.at(i);
        if (c == QLatin1Char('(')) {
            ++depth;
        } else if (c == QLatin1Char(')')) {
            --depth;
            plain = plain && depth >= 0;
        }
        plain = plain && !c.isSpace() && c.unicode() >= 0x20;
        if (c == QLatin1Char('\\') && i + 1 < target.size() && isAsciiPunct(target.at(i + 1)))
            escaped += c;  // sin otra delante, escaparía el signo que sigue
        escaped += c;
    }
    if (plain && depth == 0)
        return escaped;
    escaped.replace(QLatin1Char('<'), QStringLiteral("%3C"));
    escaped.replace(QLatin1Char('>'), QStringLiteral("%3E"));
    escaped.replace(QLatin1Char('\n'), QStringLiteral("%0A"));
    return QLatin1Char('<') + escaped + QLatin1Char('>');
}

struct Change {
    int start = 0;
    int end = 0;
    QTextCharFormat format;
};

void apply(QTextDocument *doc, const QList<Change> &changes)
{
    QTextCursor c(doc);
    for (const Change &change : changes) {
        c.setPosition(change.start);
        c.setPosition(change.end, QTextCursor::KeepAnchor);
        c.setCharFormat(change.format);
    }
}

}  // namespace

QString protect(const QString &markdown)
{
    // 1: `![…]` con lo que tenga dentro, corchetes por parejas incluidos, y algo detrás ·
    // 2: el destino de un enlace o de una imagen · 3: una dirección entre `<>`
    static const QRegularExpression re(
        QStringLiteral("(?<!\\\\)!\\[((?:\\\\.|[^\\]\\[\\\\\\n]|\\n(?![ \\t>]*(?:\\n|$))|\\[[^\\]\\[\\n]*\\])*)\\](?=[(\\[])"
                       "|(?<=\\]\\()(<[^<>\\n]*>|(?:\\\\.|[^\\s()\\\\]|\\([^\\s()]*\\))+)(?=[ \\t]*\\)|[ \\t\\n]+[\"'(])"
                       "|(<[A-Za-z][A-Za-z0-9+.-]*:[^\\s<>]*>)"),
        QRegularExpression::DotMatchesEverythingOption);
    QString out;
    qsizetype last = 0;
    qsizetype next = 0;  // el primer trozo de texto que no ha quedado atrás
    const auto texts = mdcodespan::outsideCode(markdown);
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        while (next < texts.size() && texts.at(next).end <= m.capturedStart())
            ++next;
        if (next == texts.size() || texts.at(next).start > m.capturedStart())
            continue;  // en un bloque de código o en código en línea
        const int group = m.lastCapturedIndex();
        out += QStringView{markdown}.mid(last, m.capturedStart(group) - last);
        out += group == 1 ? protectAlt(m.captured(1)) : protectTarget(m.captured(group));
        last = m.capturedEnd(group);
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    QList<Change> changes;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat before = fragment.charFormat();
            QTextCharFormat format = before;
            for (const int key : {QTextFormat::ImageAltText, QTextFormat::ImageName,
                                  QTextFormat::ImageTitle, QTextFormat::AnchorHref}) {
                const QString value = before.stringProperty(key);
                if (value.contains(kSign))
                    format.setProperty(key, withSigns(value));
            }
            if (format != before)
                changes << Change{fragment.position(), fragment.position() + fragment.length(),
                                  format};
        }
    }
    apply(doc, changes);
    // El texto de una dirección entre `<>`, y lo que al final no era una imagen ni un enlace.
    for (QTextCursor c = doc->find(QString(kSign)); !c.isNull(); c = doc->find(QString(kSign), c)) {
        const int start = c.selectionStart();
        c.setPosition(start);
        c.setPosition(start + 2, QTextCursor::KeepAnchor);
        c.insertText(withSigns(c.selectedText()), c.charFormat());
    }
}

void escapeTargets(QTextDocument *clone)
{
    if (!clone)
        return;
    static const QRegularExpression bracketRe(QStringLiteral("([\\[\\]\\\\])"));
    QList<Change> changes;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat before = fragment.charFormat();
            QTextCharFormat format = before;
            if (format.isImageFormat()) {
                const QString name = format.stringProperty(QTextFormat::ImageName);
                const QString alt = format.stringProperty(QTextFormat::ImageAltText);
                QString text = alt;
                text.replace(bracketRe, QStringLiteral("\\\\1"));
                if (writable(name) != name)
                    format.setProperty(QTextFormat::ImageName, writable(name));
                if (text != alt)
                    format.setProperty(QTextFormat::ImageAltText, text);
            }
            const QString href = format.anchorHref();
            if (format.isAnchor() && !href.isEmpty() && fragment.text() != href
                && writable(href) != href)
                format.setAnchorHref(writable(href));
            if (format != before)
                changes << Change{fragment.position(), fragment.position() + fragment.length(),
                                  format};
        }
    }
    apply(clone, changes);
}

void unifyFormats(QTextDocument *clone)
{
    if (!clone)
        return;
    QList<Change> changes;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat before = fragment.charFormat();
            if (!before.isAnchor() || before.anchorHref().isEmpty() || before.isImageFormat())
                continue;
            QTextCharFormat format;
            format.setAnchor(true);
            format.setAnchorHref(before.anchorHref());
            if (!before.toolTip().isEmpty())
                format.setToolTip(before.toolTip());  // el título del enlace
            changes << Change{fragment.position(), fragment.position() + fragment.length(), format};
        }
    }
    apply(clone, changes);
}

QString targetAt(const QString &markdown, qsizetype position)
{
    static const QRegularExpression linkRe(QStringLiteral(
        R"re(\[(?:[^\[\]\\]|\\.|!\[[^\]]*\]\([^)]*\))*\]\(\s*(?:<([^<>\n]*)>|((?:[^\s()]|\([^\s()]*\))+))(?:\s+(?:"[^"]*"|'[^']*'))?\s*\)|<([A-Za-z][A-Za-z0-9+.-]*:[^\s<>]*)>|(https?://[^\s<>()]+))re"));
    // El enlace puede seguir en la línea siguiente, pero no en otro párrafo.
    const qsizetype before = position > 0 ? markdown.lastIndexOf(QLatin1String("\n\n"), position - 1) : -1;
    const qsizetype start = before < 0 ? 0 : before;
    const qsizetype after = markdown.indexOf(QLatin1String("\n\n"), position);
    const QString paragraph = markdown.mid(start, after < 0 ? -1 : after - start);
    QRegularExpressionMatchIterator it = linkRe.globalMatch(paragraph);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        if (start + m.capturedStart() <= position && position <= start + m.capturedEnd())
            return m.captured(m.lastCapturedIndex());
    }
    return {};
}

}  // namespace mdlink
