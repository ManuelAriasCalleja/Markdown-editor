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
#include "emphasis.h"
#include "rawhtml.h"
#include "signs.h"

namespace mdlink {

namespace {

using mdsigns::kSign;

bool isAsciiPunct(QChar c)
{
    return c.unicode() > 0x20 && c.unicode() < 0x7F && !c.isLetterOrNumber();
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
            mdsigns::append(out, c);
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
            mdsigns::append(out, c);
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

// Un enlace siempre está subrayado, así que el `_` que lo rodea no se le nota.
QString protectUnderlined(const QString &markdown)
{
    static const QRegularExpression re(QStringLiteral("(?<=(?<!\\S)_)(?=\\[(?!\\^))"));
    // Y dentro del texto del enlace tampoco: `[_a_ b](x)`.
    static const QRegularExpression linkRe(QStringLiteral("(?<!\\\\)\\[([^\\[\\]\\n]*_[^\\[\\]\\n]*)\\](?=[(\\[])"));
    static const QRegularExpression insideRe(
        QStringLiteral("(?<![\\\\\\w])_((?=[^\\s_])[^_]*(?<=[^\\s_\\\\]))_(?!\\w)"));
    if (!markdown.contains(QLatin1Char('_')))
        return markdown;
    QString out;
    qsizetype last = 0;
    const auto texts = mdcodespan::outsideCode(markdown);
    for (const mdcodespan::Range &text : texts) {
        QRegularExpressionMatchIterator it =
            re.globalMatch(markdown.mid(text.start, text.end - text.start));
        QList<QPair<qsizetype, QString>> marks;
        while (it.hasNext())
            marks << qMakePair(text.start + it.next().capturedStart(), mdsigns::kUnderlined);
        it = linkRe.globalMatch(markdown.mid(text.start, text.end - text.start));
        while (it.hasNext()) {
            const QRegularExpressionMatch link = it.next();
            QRegularExpressionMatchIterator parts = insideRe.globalMatch(link.captured(1));
            while (parts.hasNext()) {
                const QRegularExpressionMatch part = parts.next();
                const qsizetype base = text.start + link.capturedStart(1);
                marks << qMakePair(base + part.capturedStart(1), mdsigns::kUnderlineStart)
                      << qMakePair(base + part.capturedEnd(1), mdsigns::kUnderlineEnd);
            }
        }
        std::stable_sort(marks.begin(), marks.end(),
                         [](const auto &a, const auto &b) { return a.first < b.first; });
        for (const auto &mark : std::as_const(marks)) {
            out += QStringView{markdown}.mid(last, mark.first - last);
            out += mark.second;
            last = mark.first;
        }
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

// Pasa lo que dicen las señales a la imagen o al enlace que tienen detrás.
void renderSignals(QTextDocument *doc)
{
    const auto formatAt = [doc](int position) {
        QTextCursor c(doc);
        c.setPosition(position + 1);  // el formato es el del carácter de antes
        return c.charFormat();
    };
    const auto each = [doc](const QString &mark, auto visit) {
        for (QTextCursor c = mdsigns::find(doc, mark); !c.isNull(); c = mdsigns::find(doc, mark, c)) {
            const QTextCharFormat format = c.charFormat();
            c.removeSelectedText();
            if (!c.atBlockEnd())
                visit(c, format);
        }
    };
    each(mdsigns::kLinkedImage, [&](QTextCursor c, const QTextCharFormat &format) {
        QTextCharFormat image = formatAt(c.position());
        if (!format.isAnchor() || !image.isImageFormat())
            return;
        image.setAnchor(true);
        image.setAnchorHref(format.anchorHref());
        if (!format.toolTip().isEmpty())
            image.setToolTip(format.toolTip());
        c.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        c.setCharFormat(image);
    });
    for (QTextCursor c = mdsigns::find(doc, mdsigns::kUnderlineStart); !c.isNull();
         c = mdsigns::find(doc, mdsigns::kUnderlineStart, c)) {
        const bool link = c.charFormat().isAnchor();
        c.removeSelectedText();
        QTextCursor end = mdsigns::find(doc, mdsigns::kUnderlineEnd, c);
        if (end.isNull() || end.block() != c.block())
            continue;
        end.removeSelectedText();
        if (link && end.position() > c.position())
            mdemphasis::addUnderline(doc, c.position(), end.position());
    }
    each(mdsigns::kUnderlined, [&](const QTextCursor &c, const QTextCharFormat &format) {
        const QTextCharFormat link = formatAt(c.position());
        if (!format.fontUnderline() || format.isAnchor() || !link.isAnchor())
            return;
        for (auto it = c.block().begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.position() + f.length() <= c.position() || !f.charFormat().isAnchor()
                || f.charFormat().anchorHref() != link.anchorHref())
                continue;
            mdemphasis::addUnderline(doc, f.position(), f.position() + f.length());
            break;
        }
    });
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
        if (group == 1) {
            // Con un corchete abierto delante, la imagen está en un enlace, y Qt lo olvidaría.
            const QStringView before =
                QStringView{markdown}.mid(texts.at(next).start, m.capturedStart() - texts.at(next).start);
            if (before.count(QLatin1Char('[')) > before.count(QLatin1Char(']')))
                out.insert(out.size() - 2, mdsigns::kLinkedImage);
            const QString alt = protectAlt(m.captured(1));
            out += alt.isEmpty() ? mdsigns::kNoAltText : alt;
        } else {
            out += protectTarget(m.captured(group));
        }
        last = m.capturedEnd(group);
    }
    out += QStringView{markdown}.mid(last);
    return protectUnderlined(out);
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    renderSignals(doc);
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
                    format.setProperty(key, mdsigns::decoded(value));
            }
            if (format != before)
                changes << Change{fragment.position(), fragment.position() + fragment.length(),
                                  format};
        }
    }
    apply(doc, changes);
    // El texto de una dirección entre `<>`, y lo que al final no era una imagen ni un enlace.
    for (QTextCursor c = doc->find(QString(kSign)); !c.isNull(); c = doc->find(QString(kSign), c)) {
        // Los seguidos, de una vez: una etiqueta lleva muchos.
        const QString text = c.block().text();
        const int start = c.selectionStart();
        const int base = c.block().position();
        int end = start;
        while (end - base + 1 < text.size() && text.at(end - base) == kSign)
            end += 2;
        c.setPosition(start);
        c.setPosition(qMax(end, start + 1), QTextCursor::KeepAnchor);
        const QTextCharFormat format = c.charFormat();
        c.insertText(mdsigns::decoded(text.mid(start - base, end - start)), format);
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

void replaceLinkedImages(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    QList<Change> images;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            const QTextCharFormat format = f.charFormat();
            // Sin texto alternativo, Qt escribe «image».
            if (format.isImageFormat()
                && ((format.isAnchor() && !format.anchorHref().isEmpty())
                    || format.stringProperty(QTextFormat::ImageAltText).isEmpty()))
                for (int i = 0; i < f.length(); ++i)
                    images << Change{f.position() + i, f.position() + i + 1, format};
        }
    QTextCursor c(clone);
    for (qsizetype i = images.size() - 1; i >= 0; --i) {
        const QTextCharFormat &image = images.at(i).format;
        QString text = QStringLiteral("![") + image.stringProperty(QTextFormat::ImageAltText)
                       + QStringLiteral("](") + image.stringProperty(QTextFormat::ImageName);
        QString title = image.stringProperty(QTextFormat::ImageTitle);
        if (!title.isEmpty())
            text += QStringLiteral(" \"") + title.replace(QLatin1Char('"'), QLatin1String("\\\""))
                    + QLatin1Char('"');
        QTextCharFormat link;
        if (!image.anchorHref().isEmpty()) {
            link.setAnchor(true);
            link.setAnchorHref(image.anchorHref());
        }
        if (!image.toolTip().isEmpty())
            link.setToolTip(image.toolTip());
        c.setPosition(images.at(i).start);
        c.setPosition(images.at(i).end, QTextCursor::KeepAnchor);
        if (c.currentTable())
            text.replace(QLatin1Char('|'), QLatin1String("\\|"));
        c.insertText(mdhtml::placeholder(pieces.size()), link);
        pieces << text + QLatin1Char(')');
    }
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
