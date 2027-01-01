/// \file
/// \brief Implementación de los destinos de enlaces e imágenes.

#include "linktargets.h"

#include <algorithm>
#include <atomic>
#include <utility>

#include <QGuiApplication>
#include <QHash>
#include <QPalette>
#include <QRegularExpression>
#include <QSet>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "codeblock.h"
#include "codespanfix.h"
#include "emphasis.h"
#include "fencescan.h"
#include "htmlanchors.h"
#include "htmlentities.h"
#include "linkscan.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "signs.h"
#include "supsub.h"
#include "tablescan.h"

namespace mdlink {

namespace {

using mdlinkscan::isAsciiPunct;
using mdsigns::kSign;

// Una entidad del texto de una imagen se queda como está escrita (`&copy;`), y así se guarda. Si alguna
// lleva barra (`\&copy;`) es que es texto: entonces el de la imagen es el que se lee, y se dice con una señal.
QString protectAlt(const QString &alt)
{
    static const QRegularExpression entityRe(
        QStringLiteral("(?<!\\\\)(?:\\\\\\\\)*(\\\\?)&(#[xX][0-9a-fA-F]{1,6}|#[0-9]{1,7}|[A-Za-z][A-Za-z0-9]{0,47});"));
    static const QRegularExpression breakRe(QStringLiteral("[ \\t]*\\n[ \\t>]*"));
    QString text = alt;
    text.replace(breakRe, QStringLiteral(" "));
    QString out;
    QHash<qsizetype, QRegularExpressionMatch> entities;  // las que no llevan barra
    for (const QRegularExpressionMatch &m : entityRe.globalMatch(text)) {
        if (mdentity::decoded(m.capturedView(2)).isEmpty())
            continue;
        if (m.capturedLength(1) > 0)
            out = mdsigns::kNothing;
        else
            entities.insert(m.capturedStart(2) - 1, m);
    }
    const bool literal = !out.isEmpty();
    for (qsizetype i = 0; i < text.size(); ++i) {
        QChar c = text.at(i);
        if (literal && entities.contains(i)) {
            const QRegularExpressionMatch m = entities.value(i);
            const QString value = mdentity::decoded(m.capturedView(2));
            for (const QChar v : value) {
                if (isAsciiPunct(v))
                    mdsigns::append(out, v);
                else
                    out += v.isSpace() ? QLatin1Char(' ') : v;
            }
            i = m.capturedEnd() - 1;
            continue;
        }
        const bool escaped =
            c == QLatin1Char('\\') && i + 1 < text.size() && isAsciiPunct(text.at(i + 1));
        if (escaped)
            c = text.at(++i);
        if (escaped || QStringLiteral("*_~`&<$^:[]").contains(c))
            mdsigns::append(out, c);
        else
            out += c;
    }
    return out;
}

QString disguised(const QString &text, const QString &signs)
{
    QString out;
    for (const QChar c : text) {
        if (signs.contains(c))
            mdsigns::append(out, c);
        else
            out += c;
    }
    return out;
}

// Una dirección con `$` o `~` no lleva dentro ni fórmulas ni subíndices. Y Qt empareja sus `*` y
// sus `_` con los del texto de fuera. Lo escapado viaja ya sin su barra: con el signo disfrazado,
// sería parte de la dirección.
QString protectTarget(const QString &target)
{
    static const QRegularExpression re(QStringLiteral("\\\\([!-/:-@\\[-`{-~])"));
    static const QString kSigns = QStringLiteral("$^~*_");
    QString out;
    qsizetype last = 0;
    for (const QRegularExpressionMatch &m : re.globalMatch(target)) {
        if (!kSigns.contains(m.capturedView(1)))
            continue;
        out += QStringView{target}.mid(last, m.capturedStart() - last);
        last = m.capturedStart(1);
    }
    return disguised(out + target.mid(last), kSigns);
}

// Una dirección suelta, con sus entidades ya como el signo que son: no va a la página que dice otra cosa.
QString withoutEntities(const QString &address)
{
    static const QRegularExpression re(QStringLiteral("&(#[xX][0-9a-fA-F]{1,6}|#[0-9]{1,7}|[A-Za-z][A-Za-z0-9]{0,47});"));
    QString out;
    qsizetype last = 0;
    for (const QRegularExpressionMatch &m : re.globalMatch(address)) {
        const QString value = mdentity::decoded(m.capturedView(1));
        if (value.isEmpty() || value.contains(QLatin1Char('<')) || value.contains(QLatin1Char('>'))
            || std::any_of(value.cbegin(), value.cend(), [](QChar c) { return c.isSpace() || c < QLatin1Char(' '); }))
            continue;  // entre `<>` no cabría
        out += QStringView{address}.mid(last, m.capturedStart() - last);
        out += value;
        last = m.capturedEnd();
    }
    return out + address.mid(last);
}

// Un título, igual. En el editor es una línea, y el salto se perdía sin dejar ni un espacio.
QString protectTitle(const QString &title)
{
    static const QRegularExpression breakRe(QStringLiteral("[ \\t]*\\n[ \\t>]*"));
    return protectTarget(QString(title).replace(breakRe, QStringLiteral(" ")));
}

// El destino, de manera que se vuelva a leer entero.
QString writable(QString target)
{
    int depth = 0;
    if (target.startsWith(QLatin1Char('<')))  // ahí abriría unos `<>`
        target.replace(0, 1, QStringLiteral("%3C"));
    bool plain = true;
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
        if (c == QLatin1Char('\\') && (i + 1 == target.size() || isAsciiPunct(target.at(i + 1))))
            escaped += c;  // sin otra delante, escaparía el signo que sigue, o el paréntesis del final
        escaped += c;
    }
    if (plain && depth == 0)
        return escaped;
    escaped.replace(QLatin1Char('<'), QStringLiteral("%3C"));
    escaped.replace(QLatin1Char('>'), QStringLiteral("%3E"));
    escaped.replace(QLatin1Char('\n'), QStringLiteral("%0A"));
    return QLatin1Char('<') + escaped + QLatin1Char('>');
}

QString writableTitle(QString title)
{
    static const QRegularExpression re(QStringLiteral("(\\\\(?=[!-/:-@\\[-`{-~]|$)|\")"));
    return title.replace(re, QStringLiteral("\\\\1"));
}

// Un cambio en el fuente: `length` letras de `at`, por `text`.
struct Edit {
    qsizetype at = 0;
    qsizetype length = 0;
    QString text;
};

QString applied(const QString &markdown, QList<Edit> edits)
{
    std::stable_sort(edits.begin(), edits.end(),
                     [](const Edit &a, const Edit &b) { return a.at < b.at; });
    QString out;
    qsizetype last = 0;
    for (const Edit &edit : std::as_const(edits)) {
        if (edit.at < last)
            continue;  // ya se ha sustituido con lo que lo rodea
        out += QStringView{markdown}.mid(last, edit.at - last);
        out += edit.text;
        last = edit.at + edit.length;
    }
    return out + markdown.mid(last);
}

// El destino y el título, de un enlace o de una definición.
template <typename T>
void protectTargets(QList<Edit> &edits, const QString &markdown, const T &from)
{
    edits << Edit{from.targetStart, from.targetEnd - from.targetStart,
                  protectTarget(markdown.mid(from.targetStart, from.targetEnd - from.targetStart))};
    if (from.titleEnd > from.titleStart)
        edits << Edit{from.titleStart, from.titleEnd - from.titleStart,
                      protectTitle(markdown.mid(from.titleStart, from.titleEnd - from.titleStart))};
}

// Si cambia el texto de una referencia que es su propio rótulo (`[a]`, `[a][]`), hay que decirlo aparte.
void keepLabel(QList<Edit> &edits, const mdlinkscan::Link &link)
{
    using Form = mdlinkscan::Link::Form;
    const QString label = QLatin1Char('[') + mdlinkscan::singleLine(link.label) + QLatin1Char(']');
    if (link.form == Form::Collapsed)
        edits << Edit{link.textEnd + 1, link.end - link.textEnd - 1, label};
    else if (link.form == Form::Shortcut)
        edits << Edit{link.end, 0, label};
}

// Un correo entre `<>`, con las reglas de CommonMark: su nombre puede empezar por una cifra o un signo.
constexpr char kMailPart[] = "<[A-Za-z0-9.!#$%&'*+/=?^_{|}~-]+@[A-Za-z0-9-]+(?:\\.[A-Za-z0-9-]+)*>";

// Una dirección o un correo dentro del texto de un enlace: Qt haría ahí otro.
QList<Edit> addressesInside(const QString &markdown, const QList<mdlinkscan::Link> &links, qsizetype index)
{
    static const QRegularExpression re(QStringLiteral("\\\\[!-/:-@\\[-`{-~]|<[A-Za-z][A-Za-z0-9+.-]*:[^\\s<>]*>|%1|(:(?=//)|@|(?<=www)\\.)")
                                           .arg(QLatin1String(kMailPart)),
                                       QRegularExpression::CaseInsensitiveOption);
    const mdlinkscan::Link &link = links.at(index);
    QList<Edit> edits;
    for (const QRegularExpressionMatch &m :
         re.globalMatch(markdown.mid(link.textStart, link.textEnd - link.textStart))) {
        const qsizetype at = link.textStart + m.capturedStart();
        bool nested = !m.hasCaptured(1);  // lo escapado ya es texto
        for (qsizetype i = index + 1; i < links.size() && links.at(i).start <= at; ++i)
            nested = nested || at < links.at(i).end;
        QString sign;
        mdsigns::append(sign, markdown.at(at));
        if (!nested)
            edits << Edit{at, 1, sign};
    }
    return edits;
}

// Un `[` suelto en una celda: Qt haría un enlace con el `](…)` de otra de su fila, y se perdían las dos.
QList<Edit> looseBrackets(const QString &markdown, const QList<mdlinkscan::Link> &links)
{
    QList<Edit> edits;
    if (!markdown.contains(QLatin1Char('|')) || !markdown.contains(QLatin1Char('[')))
        return edits;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<int> columns = mdtablescan::columns(lines);
    if (std::all_of(columns.cbegin(), columns.cend(), [](int count) { return count == 0; }))
        return edits;
    const QString mask = mdlinkscan::masked(markdown);
    const auto isBar = [](QChar c) { return c == QLatin1Char('|') || c == QChar(0); };
    qsizetype next = 0;   // el primer enlace que no empieza antes
    qsizetype until = 0;  // dónde acaban los que sí
    qsizetype start = 0;  // de la línea
    for (qsizetype i = 0; i < lines.size(); start += lines.at(i).size() + 1, ++i) {
        if (columns.at(i) == 0)
            continue;
        // La última barra que tiene detrás el final de un enlace.
        const QStringView row = QStringView{mask}.mid(start, lines.at(i).size());
        qsizetype bar = qMax(row.lastIndexOf(QLatin1String("](")), row.lastIndexOf(QLatin1String("][")));
        while (bar >= 0 && !isBar(row.at(bar)))
            --bar;
        for (qsizetype n = 0; n < bar; ++n) {
            const qsizetype at = start + n;
            if (row.at(n) == QLatin1Char('\\')) {
                ++n;  // lo escapado ya es texto
                continue;
            }
            if (row.at(n) != QLatin1Char('[') || row.at(n + 1) == QLatin1Char('^'))
                continue;
            for (; next < links.size() && links.at(next).start <= at; ++next)
                until = qMax(until, links.at(next).end);
            if (at < until)
                continue;
            QString sign;
            mdsigns::append(sign, QLatin1Char('['));
            edits << Edit{at, 1, sign};
        }
    }
    return edits;
}

// Detrás de la casilla de una tarea no hay definiciones ni notas al pie, es texto. Qt sí las veía, y de
// la tarea no quedaba nada.
QList<Edit> taskColons(const QString &markdown)
{
    static const QRegularExpression re(
        QStringLiteral("^(?:[ \\t>]|(?:[-*+]|\\d{1,9}[.)])[ \\t])*\\[[ xX]\\][ \\t]+(\\[%1++\\]):")
            .arg(QLatin1String(mdlinkscan::kLabelPart)),
        QRegularExpression::MultilineOption);
    QList<Edit> edits;
    if (!markdown.contains(QLatin1String("]:")))
        return edits;
    QString sign;
    mdsigns::append(sign, QLatin1Char(':'));
    QString mask;
    for (const QRegularExpressionMatch &m : re.globalMatch(markdown)) {
        if (mask.isNull())
            mask = mdlinkscan::masked(markdown);
        // Todo el rótulo, que puede ocupar varias líneas, ha de ser del mismo párrafo.
        if (mask.at(m.capturedStart(1)) == QLatin1Char('[')
            && !QStringView{mask}.mid(m.capturedStart(1), m.capturedLength(1)).contains(QChar(0)))
            edits << Edit{m.capturedEnd(1), 1, sign};
    }
    return edits;
}

// El énfasis de una imagen, para el texto que la sustituye.
QTextCharFormat emphasisOf(const QTextCharFormat &format)
{
    QTextCharFormat out;
    for (const int key : {int(QTextFormat::FontWeight), int(QTextFormat::FontItalic),
                          int(QTextFormat::FontStrikeOut), mdemphasis::StyleProperty,
                          mdemphasis::ExplicitBoldProperty})
        if (format.hasProperty(key))
            out.setProperty(key, format.property(key));
    if (format.hasProperty(QTextFormat::FontSizeAdjustment)  // la del encabezado, que no es énfasis
        && !format.boolProperty(mdemphasis::ExplicitBoldProperty))
        out.clearProperty(QTextFormat::FontWeight);
    if (format.fontUnderline() && !format.isAnchor())
        out.setFontUnderline(true);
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
    const auto each = [doc](const QString &mark, auto visit, bool atEnd = false) {
        // De atrás adelante y de una vez: buscar tras cada cambio copia el párrafo entero.
        QTextCursor c(doc);
        c.beginEditBlock();
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
            const QString text = b.text();
            for (qsizetype at = text.lastIndexOf(mark); at >= 0;
                 at = at > 0 ? text.lastIndexOf(mark, at - 1) : -1) {
                c.setPosition(b.position() + int(at));
                c.setPosition(b.position() + int(at + mark.size()), QTextCursor::KeepAnchor);
                const QTextCharFormat format = c.charFormat();
                c.removeSelectedText();
                if (atEnd || !c.atBlockEnd())
                    visit(QTextCursor(c), format);
            }
        }
        c.endEditBlock();
    };
    // Dónde acaba el enlace que sigue al cursor.
    const auto linkEnd = [&formatAt](const QTextCursor &c, const QTextCharFormat &link) {
        const int last = c.block().position() + c.block().length() - 1;
        int end = c.position();
        while (end < last && linkOnly(formatAt(end)) == link)
            ++end;
        return end;
    };
    each(mdsigns::kEmptyLink, [&](QTextCursor c, const QTextCharFormat &format) {
        const QString target = mdsigns::decoded(format.anchorHref());
        const QString title = writableTitle(mdsigns::decoded(format.toolTip()));
        if (target.isEmpty())
            return;
        QTextCharFormat mark = emphasisOf(format);
        mark.setObjectType(mdanchor::AnchorObjectType);
        mark.setProperty(mdanchor::SourceProperty,
                         QStringLiteral("[](") + writable(target)
                             + (title.isEmpty() ? QString() : QStringLiteral(" \"%1\"").arg(title))
                             + QLatin1Char(')'));
        c.insertText(QString(QChar::ObjectReplacementCharacter), mark);
    }, true);
    each(mdsigns::kImageStyle, [&](QTextCursor c, const QTextCharFormat &format) {
        QTextCharFormat image = formatAt(c.position());
        const QTextCharFormat style = mdemphasis::importedStyle(format, c.block());
        if (!image.isImageFormat() || style.isEmpty())
            return;
        image.merge(style);
        c.setPosition(c.position() + 1, QTextCursor::KeepAnchor);
        c.setCharFormat(image);
    });
    each(mdsigns::kLinkedImage, [&](QTextCursor c, const QTextCharFormat &format) {
        QTextCharFormat image = formatAt(c.position());
        if (!format.isAnchor() || !image.isImageFormat())
            return;
        image.setAnchor(true);
        image.setAnchorHref(format.anchorHref());
        if (!format.toolTip().isEmpty())
            image.setToolTip(format.toolTip());
        c.setPosition(c.position() + 1, QTextCursor::KeepAnchor);
        c.setCharFormat(image);
    });
    // Las de subrayado van por parejas: la que cierra es la primera libre de las que siguen.
    QTextCursor pairs(doc);
    pairs.beginEditBlock();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        QList<qsizetype> marks;
        qsizetype close = 0;
        for (qsizetype at = text.indexOf(mdsigns::kUnderlineStart); at >= 0;
             at = text.indexOf(mdsigns::kUnderlineStart, at + 1)) {
            const qsizetype from = at + mdsigns::kUnderlineStart.size();
            marks << at;
            close = text.indexOf(mdsigns::kUnderlineEnd, qMax(close, from));
            if (close < 0) {
                close = text.size();
                continue;
            }
            marks << close;
            if (close > from && formatAt(b.position() + int(at)).isAnchor())
                mdemphasis::addUnderline(doc, b.position() + int(from), b.position() + int(close));
            close += mdsigns::kUnderlineEnd.size();
        }
        std::sort(marks.begin(), marks.end(), std::greater<>());
        for (const qsizetype at : std::as_const(marks)) {
            pairs.setPosition(b.position() + int(at));
            pairs.setPosition(b.position() + int(at + mdsigns::kUnderlineStart.size()), QTextCursor::KeepAnchor);
            pairs.removeSelectedText();
        }
    }
    pairs.endEditBlock();
    // Dos enlaces al mismo sitio y pegados eran uno: a partir del segundo llevan otro número.
    static std::atomic<int> nextId{0};
    each(mdsigns::kNextLink, [&](const QTextCursor &c, const QTextCharFormat &) {
        const QTextCharFormat link = linkOnly(formatAt(c.position()));
        if (!link.isAnchor() || c.atBlockStart())
            return;
        // Entre los dos puede haber alguna señal más.
        static const QRegularExpression signalsRe(
            QStringLiteral("(?:\\x{B7}?%1[\\x{100}-\\x{11F}]\\x{B7}?)+$").arg(kSign));
        QString near;  // letra a letra: el texto del párrafo entero se copiaría en cada enlace
        for (int at = qMax(c.block().position(), c.position() - 32); at < c.position(); ++at)
            near += doc->characterAt(at);
        const QRegularExpressionMatch signs = signalsRe.match(near);
        const int end = c.position() - int(signs.capturedLength());
        if (end == c.block().position())
            return;
        const QTextCharFormat before = formatAt(end - 1);
        if (mdsigns::decoded(before.anchorHref()) != mdsigns::decoded(link.anchorHref())
            || mdsigns::decoded(before.toolTip()) != mdsigns::decoded(link.toolTip()))
            return;
        QTextCharFormat id;
        id.setProperty(LinkIdProperty, ++nextId);
        QTextCursor whole(c);
        whole.setPosition(linkEnd(c, link), QTextCursor::KeepAnchor);
        whole.mergeCharFormat(id);
    });
    each(mdsigns::kUnderlined, [&](const QTextCursor &c, const QTextCharFormat &format) {
        const QTextCharFormat link = formatAt(c.position());
        if (!format.fontUnderline() || format.isAnchor() || !link.isAnchor())
            return;
        mdemphasis::addUnderline(doc, c.position(), linkEnd(c, linkOnly(link)));
    });
}

// Un espacio duro (`&nbsp;`) que se guardará como el carácter que es, al lado de un correo o una dirección:
// disfrazado, Qt no ve ahí un espacio, y no serían un enlace hasta la segunda vez que se abriera.
QList<Edit> spacesByAddresses(const QString &markdown)
{
    static const QRegularExpression mailRe(
        QStringLiteral("[A-Za-z0-9][A-Za-z0-9._+-]*+@[A-Za-z0-9][A-Za-z0-9-]*(?:\\.[A-Za-z0-9-]+)+"
                       "|(?:(?:https?|ftp)://|www\\.)[^\\s<\\x{0}%1]+").arg(kSign),
        QRegularExpression::CaseInsensitiveOption);
    QList<Edit> edits;
    if (!markdown.contains(kSign))
        return edits;
    const QString mask = mdlinkscan::masked(markdown);
    const auto spaceAt = [&mask](qsizetype at) {
        if (at < 0 || at + 1 >= mask.size() || mask.at(at) != kSign)
            return QString();
        const QString space = mdsigns::decoded(mask.mid(at, 2));
        // Uno corriente, solo entre dos palabras: en el extremo de una línea, Qt lo quitaría.
        const auto isText = [&mask](qsizetype i) {
            return i >= 0 && i < mask.size() && !mask.at(i).isSpace() && mask.at(i) != QChar(0) && mask.at(i) != kSign;
        };
        const bool plain = space == QLatin1String(" ") && isText(at - 1) && isText(at + 2);
        return plain || (!space.isEmpty() && space.front().isSpace() && space.front().unicode() > 0x80) ? space : QString();
    };
    // Unas marcas de énfasis que no valdrían junto a un espacio: las de la parte de dentro.
    const auto isInside = [&mask](qsizetype at, qsizetype step) {
        bool marks = false;
        for (; at >= 0 && at < mask.size() && QStringLiteral("*_~").contains(mask.at(at)); at += step)
            marks = true;
        return marks && (at < 0 || at >= mask.size() || mask.at(at).isSpace() || mask.at(at) == QChar(0));
    };
    qsizetype done = 0;
    for (const QRegularExpressionMatch &m : mailRe.globalMatch(mask)) {
        const qsizetype before = m.capturedStart() - 2;
        const qsizetype after = m.capturedEnd();
        const QString left = spaceAt(before);
        const QString right = spaceAt(after);
        if ((!left.isEmpty() && isInside(before - 1, -1)) || (!right.isEmpty() && isInside(after + 2, 1))) {
            // Con el espacio, esas marcas dejarían de serlo: se dice que es un enlace. De las direcciones se
            // ocupa `protect`.
            const QChar previous = m.capturedStart() > 0 ? mask.at(m.capturedStart() - 1) : QChar(0);
            const QChar next = after < mask.size() ? mask.at(after) : QChar(0);
            if (m.capturedView().contains(QLatin1Char('@')) && !m.capturedView().contains(QLatin1Char('/'))
                && (!left.isEmpty() || previous.isSpace() || QStringLiteral("([{*_~").contains(previous) || previous == QChar(0))
                && (!right.isEmpty() || next.isSpace() || QStringLiteral(".,;!?)]}*_~").contains(next) || next == QChar(0)))
                edits << Edit{m.capturedStart(), m.capturedLength(), QLatin1Char('<') + m.captured() + QLatin1Char('>')};
        } else {
            if (before >= done && !left.isEmpty())
                edits << Edit{before, 2, left};
            if (!right.isEmpty())
                edits << Edit{after, 2, right};
        }
        done = right.isEmpty() ? after : after + 2;
    }
    return edits;
}

struct Change {
    int start = 0;
    int end = 0;
    QTextCharFormat format;
};

void apply(QTextDocument *doc, const QList<Change> &changes)
{
    QTextCursor c(doc);
    c.beginEditBlock();
    for (const Change &change : changes) {
        c.setPosition(change.start);
        c.setPosition(change.end, QTextCursor::KeepAnchor);
        c.setCharFormat(change.format);
    }
    c.endEditBlock();
}

// Una línea que sigue a una definición era de su párrafo: es texto, empiece como empiece.
QString asText(const QString &line, int quotes)
{
    // Una cita, el subrayado de un título, un título, una raya o una valla.
    static const QRegularExpression blockRe(QStringLiteral(
        "^(?:[=>]|#{1,6}(?:\\s|$)|```|~~~|(?:\\*[ \\t]*){3,}$|(?:-[ \\t]*){3,}$|(?:_[ \\t]*){3,}$)"));
    // Los espacios del final se quedan: pueden ser un salto forzado.
    QString text = line.mid(mdfence::quotePrefixLen(line, quotes));
    text.remove(0, std::find_if_not(text.cbegin(), text.cend(), [](QChar c) { return c.isSpace(); }) - text.cbegin());
    const qsizetype marker = mdfence::markerLen(text, 0);
    if (marker > 0 && text.at(0).isDigit())
        text.insert(QStringView{text}.left(marker).trimmed().size() - 1, QLatin1Char('\\'));
    else if (marker > 0 || blockRe.match(text).hasMatch())
        text.prepend(QLatin1Char('\\'));
    return text;
}

// Qt no ve las definiciones que se usan, y dos listas que solo separe una serían la misma: pone detrás
// una cita vacía, que también las separa. Solo si la segunda volvería a otro número: dos de viñetas, o una
// que sigue la cuenta, se ven igual juntas, y habría que cambiarles el signo.
QString separateListsAt(const QString &markdown, const QList<mdlinkscan::Definition> &used,
                        const QList<mdfence::Place> &places)
{
    QStringList lines = markdown.split(QLatin1Char('\n'));
    const auto isBlank = [&lines](qsizetype i) {
        return lines.at(i).mid(mdfence::quotePrefixLen(lines.at(i))).trimmed().isEmpty();
    };
    // El número y el signo con los que empieza una línea.
    const auto numberAt = [&lines](qsizetype i) {
        static const QRegularExpression numberRe(QStringLiteral("^\\s*(\\d{1,9})([.)])(?=\\s|$)"));
        const QRegularExpressionMatch m = numberRe.match(lines.at(i).mid(mdfence::quotePrefixLen(lines.at(i))));
        return m.hasMatch() ? qMakePair(m.capturedView(1).toInt(), m.captured(2)) : qMakePair(-1, QString());
    };
    // ¿Vuelve a empezar la cuenta en el elemento de la línea `below`, tras la lista que acaba en `above`?
    const auto restarts = [&](qsizetype above, qsizetype below) {
        const auto number = numberAt(below);
        const mdfence::Place &item = places.at(below);
        if (number.first < 0 || item.deep || item.goesOn)
            return false;
        for (qsizetype i = above; i >= 0; --i) {
            const mdfence::Place &place = places.at(i);
            if (isBlank(i) || place.content > item.content || place.quotes > item.quotes || place.deep || place.goesOn)
                continue;
            const auto before = numberAt(i);
            return place.content == item.content && place.quotes == item.quotes && before.first >= 0
                   && before.second == number.second && before.first + 1 != number.first;
        }
        return false;
    };
    const auto quotesOf = [&lines](qsizetype i) {
        return lines.at(i).left(mdfence::quotePrefixLen(lines.at(i))).count(QLatin1Char('>'));
    };
    // ¿Son de una cita de nivel `quotes`, como mucho, las líneas que hay entre dos?
    const auto isBlankOf = [&quotesOf](qsizetype from, qsizetype to, int quotes) {
        for (qsizetype i = from; i < to; ++i)
            if (quotesOf(i) > quotes)
                return false;
        return true;
    };
    QList<QPair<qsizetype, QString>> dividers;  // detrás de qué línea van
    qsizetype row = 0;
    qsizetype counted = 0;
    qsizetype done = -1;  // la última línea de una definición que tiene una lista delante
    qsizetype tail = -1;  // y la de esa lista
    for (const mdlinkscan::Definition &d : used) {
        row += QStringView{markdown}.mid(counted, d.start - counted).count(QLatin1Char('\n'));
        counted = d.start;
        const mdfence::Place &place = places.at(row);
        if (place.inner > place.content)
            continue;
        // La separa ya una cita vacía si entre medias hay una línea con más `>` que ella.
        const auto skip = [&](qsizetype i, int step) {
            while (i >= 0 && i < lines.size() && isBlank(i)
                   && quotesOf(i) <= place.quotes)
                i += step;
            return i >= 0 && i < lines.size() && !isBlank(i) ? i : -1;
        };
        const qsizetype above = skip(row - 1, -1);
        if (above < 0 || (above != done && places.at(above).inner <= place.content))
            continue;
        if (above != done)
            tail = above;
        done = row + QStringView{markdown}.mid(d.start, d.end - d.start).count(QLatin1Char('\n'));
        const qsizetype below = skip(done + 1, 1);
        if (below < 0 || !restarts(tail, below))
            continue;
        const mdfence::Place &item = places.at(below);
        const QString &line = lines.at(row);
        const QString quoted = line.left(mdfence::quotePrefixLen(line, place.quotes));
        if (item.quotes == place.quotes && item.content == place.content) {
            dividers << qMakePair(done, quoted + QString(place.content, QLatin1Char(' ')) + QLatin1Char('>'));
        } else if (item.quotes < place.quotes && item.content == place.host && place.content == 0
                   && places.at(tail).quotes == item.quotes && isBlankOf(tail + 1, row, item.quotes)
                   && isBlankOf(done + 1, below, item.quotes)) {
            dividers << qMakePair(done, quoted);  // era todo lo que llevaba su cita
        }
    }
    for (auto it = dividers.crbegin(); it != dividers.crend(); ++it)
        lines.insert(it->first + 1, it->second);
    return dividers.isEmpty() ? markdown : lines.join(QLatin1Char('\n'));
}

// Los rótulos que usa lo que va aparte en una nota al pie: para Qt es código, que se guarda como está, y sin su
// definición el enlace se perdería.
QSet<QString> labelsInNotes(const QStringList &lines, const QList<mdfence::Place> &places, const QList<bool> &code)
{
    static const QRegularExpression noteRe(
        QStringLiteral("^(?:[ \\t>]|(?:[-*+]|\\d{1,9}[.)])[ \\t])*\\[\\^[^\\]\\s]+\\]:"));
    QStringList inside;
    bool note = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const mdfence::Place &place = places.at(i);
        const int prefix = mdfence::quotePrefixLen(line, place.quotes);
        if (note && code.at(i)) {
            qsizetype at = prefix;
            while (at < line.size() && line.at(at).isSpace() && mdfence::columnsOf(line, prefix, at) < place.content + 4)
                ++at;
            inside << line.mid(at);
        } else if (QStringView{line}.mid(prefix).trimmed().isEmpty()) {
            inside << QString();
        } else {
            note = place.kind == mdfence::LineKind::Text && !code.at(i)
                   && (place.ofNote || (!place.deep && noteRe.match(line).hasMatch()));
            inside << QString();
        }
    }
    QSet<QString> labels;
    mdlinkscan::links(inside.join(QLatin1Char('\n')), &labels);
    return labels;
}

}  // namespace

QString gatherDefinitions(const QString &markdown)
{
    QList<mdlinkscan::Definition> all = mdlinkscan::definitions(markdown);
    if (all.isEmpty())
        return markdown;
    if (markdown.contains(QLatin1Char('<'))) {  // dentro de un comentario no lo son
        const QList<bool> html = mdhtml::htmlLines(markdown);
        qsizetype line = 0;
        qsizetype from = 0;
        all.removeIf([&](const mdlinkscan::Definition &d) {
            line += QStringView{markdown}.mid(from, d.start - from).count(QLatin1Char('\n'));
            from = d.start;
            return html.at(line);
        });
    }
    QSet<qsizetype> unused;
    const QList<mdlinkscan::Definition> loose = mdlinkscan::unusedDefinitions(markdown);
    for (const mdlinkscan::Definition &d : loose)
        unused << d.start;
    static const QRegularExpression nextLineRe(QStringLiteral("\\n[ \\t>]*"));
    static const QRegularExpression ruleRe(QStringLiteral("^ {0,3}(?:-[ \\t]*){3,}$"));
    QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(lines, nullptr, &places);
    // Las que usa también una nota valen para el resto desde arriba, y se quedan además donde estaban.
    QSet<qsizetype> shared;
    if (unused.size() < all.size() && markdown.contains(QLatin1String("[^"))) {
        const QSet<QString> labels = labelsInNotes(lines, places, code);
        for (const mdlinkscan::Definition &d : std::as_const(all))
            if (!unused.contains(d.start) && labels.contains(mdlinkscan::normalized(d.label)))
                shared << d.start;
        unused += shared;
    }
    QList<mdlinkscan::Definition> hidden = all;
    hidden.removeIf([&unused](const mdlinkscan::Definition &d) { return unused.contains(d.start); });
    if (const QString separated = separateListsAt(markdown, hidden, places); separated != markdown)
        return gatherDefinitions(separated);
    QStringList used;
    QStringList out;
    const auto isBlank = [](const QString &line) {
        return line.mid(mdfence::quotePrefixLen(line)).trimmed().isEmpty();
    };
    // Si lo último es una viñeta sin nada a la que le toca lo que va en la columna `end`, la quita de ahí y la da
    // con un espacio detrás.
    const auto takeBullet = [&](qsizetype end) {
        qsizetype at = out.size() - 1;
        if (at > 0 && isBlank(out.at(at)) && out.at(at - 1).endsWith(mdsentinel::kItemFiller))
            --at;
        if (at < 0 || !mdfence::isBareBullet(out.at(at)))
            return QString();
        QString bullet = out.at(at);
        while (bullet.endsWith(mdsentinel::kItemFiller) || bullet.endsWith(QLatin1Char(' ')))
            bullet.chop(1);
        bullet += QLatin1Char(' ');
        if (bullet.size() > end)
            return QString();
        out.resize(at);
        return bullet;
    };
    QString prefix;  // de la definición de antes
    qsizetype column = 0;
    QString pending;     // la viñeta de la de antes, que pasa a esta
    qsizetype next = 0;  // la primera línea sin copiar
    qsizetype row = 0;
    qsizetype counted = 0;
    for (qsizetype n = 0; n < all.size(); ++n) {
        const mdlinkscan::Definition &d = all.at(n);
        row += QStringView{markdown}.mid(counted, d.start - counted).count(QLatin1Char('\n'));
        counted = d.start;
        for (; next < row; ++next)
            out << lines.at(next);
        const qsizetype lineStart = d.start > 0 ? markdown.lastIndexOf(QLatin1Char('\n'), d.start - 1) + 1 : 0;
        const mdfence::Place &place = places.at(row);
        QString lead = markdown.mid(lineStart, d.start - lineStart);
        const QString quoted = lead.left(mdfence::quotePrefixLen(lead));
        // La columna se cuenta detrás del blanco de la `>`, que puede ser parte de un tabulador.
        const QString margin = quoted.endsWith(QLatin1Char('>')) && place.content > 0 ? quoted + QLatin1Char(' ') : quoted;
        bool item = place.inner > place.content;
        const bool carried = !pending.isEmpty();
        if (carried) {  // en el mismo párrafo: está en el elemento, aunque le falte la sangría
            item = true;
            lead = pending;
            pending.clear();
        } else if (item)
            prefix = mdfence::withoutMarkers(lead);
        else if (!place.goesOn)  // si no, es del mismo sitio que la de antes
            prefix = margin + QString(place.content, QLatin1Char(' '));
        QString text = markdown.mid(d.start, d.end - d.start);
        next = row + text.count(QLatin1Char('\n')) + 1;
        // Las que van seguidas son del mismo sitio, aunque a una le falte la sangría o le sobre. La última
        // puede quedarse donde estaba, si no lleva nada pegado.
        // Fuera de la cita de la de antes, las columnas son otras.
        const bool sameQuote = quoted.count(QLatin1Char('>')) == prefix.count(QLatin1Char('>'));
        column = carried ? column : item ? place.inner : place.goesOn && sameQuote ? qMin(column, place.content) : place.content;
        if (!item) {
            const QString bullet = place.content > 0 ? takeBullet(quoted.size() + place.content) : QString();
            item = !bullet.isEmpty();
            lead = item ? bullet
                   : place.goesOn && next < lines.size() && !isBlank(lines.at(next)) ? prefix
                   : margin + QString(column, QLatin1Char(' '));
        }
        const qsizetype nextRow =
            n + 1 < all.size() ? row + QStringView{markdown}.mid(d.start, all.at(n + 1).start - d.start).count(QLatin1Char('\n'))
                               : -1;
        const bool another = nextRow == next;
        const bool follows = !another && next < lines.size() && places.at(next).goesOn;
        if (unused.contains(d.start)) {
            if (shared.contains(d.start))
                used << QString(text).replace(nextLineRe, QStringLiteral("\n"));
            out << (lead + text).split(QLatin1Char('\n'));
            if (follows) {
                out << mdfence::blankLine(prefix);
                lines[next] = prefix + asText(lines.at(next), places.at(next).quotes);
            }
            continue;
        }
        used << text.replace(nextLineRe, QStringLiteral("\n"));
        if (follows) {
            lines[next] = lead + asText(lines.at(next), places.at(next).quotes);
        } else if (item) {
            // Lo que siga es del elemento, aunque haya una línea en blanco por medio.
            if (another && places.at(next).goesOn) {
                pending = lead;
                continue;
            }
            const qsizetype inner = prefix.size() - quoted.size();
            qsizetype after = next;
            while (after < lines.size() && isBlank(lines.at(after)))
                ++after;
            const int level = int(quoted.count(QLatin1Char('>')));
            const QString rest =
                after < lines.size() ? lines.at(after).mid(mdfence::quotePrefixLen(lines.at(after), level)) : QString();
            if (after < lines.size() && places.at(after).quotes >= level
                && rest.startsWith(QString(inner, QLatin1Char(' ')))) {
                next = after;
                if (after == nextRow) {  // otra definición, que ya lo verá
                    out << lead;
                    continue;
                }
                // Con más de un espacio tras la viñeta, lo de debajo quedaría fuera del elemento.
                QString text = rest.mid(inner);
                if (const qsizetype blanks = text.size() - QStringView{text}.trimmed().size();
                    blanks > 0 && blanks < 4 && !text.endsWith(QLatin1Char(' ')))
                    text.remove(0, blanks);
                lines[next] = lead + (ruleRe.match(text).hasMatch() ? QStringLiteral("___") : text);
            } else {
                out << lead + mdsentinel::kItemFiller;
                if (next < lines.size() && !isBlank(lines.at(next)) && !places.at(next).goesOn
                    && places.at(next).inner == places.at(next).content)
                    out << mdfence::blankLine(quoted.left(mdfence::quotePrefixLen(lines.at(next))));
            }
        } else if (!out.isEmpty() && !isBlank(out.constLast())
                   && (mdfence::isBareBullet(out.constLast())
                       || mdfence::quotePrefixLen(out.constLast()) < quoted.size()
                       || (next < lines.size() && mdfence::quotePrefixLen(lines.at(next)) > quoted.size()))) {
            // Lo que siga no es de ese elemento, del párrafo que había encima de la cita ni de la cita de encima.
            out << mdfence::blankLine(quoted.left(mdfence::quotePrefixLen(out.constLast())));
            // Y una cita en la columna de una viñeta vacía se tomaría por suya.
            static const QRegularExpression leadRe(QStringLiteral("^ {1,3}(?=>)"));
            if (next < lines.size() && places.at(next).content == 0
                && mdfence::isBareBullet(out.at(out.size() - 2))) {
                QString rest = lines.at(next).mid(quoted.size());
                if (lines.at(next).startsWith(quoted) && rest.contains(leadRe))
                    lines[next] = quoted + rest.remove(leadRe);
            }
        }
    }
    for (; next < lines.size(); ++next)
        out << lines.at(next);
    if (!used.isEmpty())
        used << QString();
    return (used + out).join(QLatin1Char('\n'));
}

QString protect(const QString &markdown)
{
    using Form = mdlinkscan::Link::Form;
    static const QRegularExpression autoRe(QStringLiteral("<[A-Za-z][A-Za-z0-9+.-]*:[^\\s<>\\x{0}]*>"));
    static const QRegularExpression markRe(QStringLiteral("[*_~]"));
    static const QString kAddressSigns = QStringLiteral("$^~*_[]()&;!'\"|,>");
    QList<Edit> edits;
    const QList<mdlinkscan::Link> links = mdlinkscan::links(markdown);
    const QList<mdlinkscan::Definition> definitions = mdlinkscan::definitions(markdown);
    for (const mdlinkscan::Definition &definition : definitions)
        protectTargets(edits, markdown, definition);
    // Qt lee `<.a:b>` como una dirección, y hasta con el `>` en otra celda. Es texto. Sin volver atrás,
    // que un bloque de código son miles de ceros seguidos.
    static const QRegularExpression falseAutoRe(QStringLiteral(
        "(?!%1)<(?:(?![A-Za-z/!?])(?=[^\\s<>:@]*+[:@][^\\s<>]*+>)"
        "|(?=[^\\s<>:@]*+[:@])(?=[^\\s<>\\x{0}]*+\\x{0}[^\\s<>]*+>))")
            .arg(QLatin1String(kMailPart)));
    const auto isEscaped = [&markdown](qsizetype at) {
        bool escaped = false;
        for (--at; at >= 0 && markdown.at(at) == QLatin1Char('\\'); --at)
            escaped = !escaped;
        return escaped;
    };
    QString mask = markdown.contains(QLatin1Char('<')) ? mdlinkscan::masked(markdown) : QString();
    QList<qsizetype> falseOpenings;
    for (const QRegularExpressionMatch &m : falseAutoRe.globalMatch(mask))
        if (!isEscaped(m.capturedStart()))
            falseOpenings << m.capturedStart();
    const auto inImage = [&links](qsizetype parent) {
        while (parent >= 0 && !links.at(parent).image)
            parent = links.at(parent).parent;
        return parent >= 0;
    };
    QSet<qsizetype> ends;  // dónde acaba un enlace
    for (const mdlinkscan::Link &link : links)
        if (!link.image)
            ends << link.end;
    static const QRegularExpression gluedRe(QStringLiteral(">[*_~]*[<\\[]"));
    static const QRegularExpression mailRe(QString::fromLatin1(kMailPart));
    if (markdown.contains(gluedRe))
        for (const QRegularExpression *re : {&autoRe, &mailRe})
            for (const QRegularExpressionMatch &m : re->globalMatch(mask))
                ends << m.capturedEnd();
    // Las direcciones sueltas, como las lee GitHub: Qt las corta en un `;` o en un corchete.
    const QList<mdlinkscan::Address> addresses = mdlinkscan::addresses(markdown, links);
    for (const mdlinkscan::Address &address : addresses)
        ends << address.end;
    const bool marked = markdown.contains(markRe);
    // Entre dos enlaces puede haber unas marcas de énfasis, que en el documento no están.
    const auto pastMarks = [&markdown](qsizetype at) {
        while (at > 0 && QStringLiteral("*_~").contains(markdown.at(at - 1)))
            --at;
        return at;
    };
    for (qsizetype i = 0; i < links.size(); ++i) {
        const mdlinkscan::Link &link = links.at(i);
        if (inImage(link.parent))
            continue;  // es parte de su descripción
        if (!link.image && link.textEnd > link.textStart && ends.contains(pastMarks(link.start))) {
            edits << Edit{link.textStart, 0, mdsigns::kNextLink};
            keepLabel(edits, link);
        }
        const QString text = markdown.mid(link.textStart, link.textEnd - link.textStart);
        if (link.image) {
            if (link.parent >= 0)  // Qt olvidaría el enlace en el que está
                edits << Edit{link.start, 0, mdsigns::kLinkedImage};
            if (marked)  // y el énfasis
                edits << Edit{link.start, 0, mdsigns::kImageStyle};
            const QString alt = text.isEmpty() ? mdsigns::kNoAltText : protectAlt(text);
            if (alt != text) {
                edits << Edit{link.textStart, text.size(), alt};
                keepLabel(edits, link);
            }
        } else if (text.isEmpty()) {
            edits << Edit{link.textStart, 0, mdsigns::kEmptyLink};
        } else {
            const QList<Edit> inside = addressesInside(markdown, links, i);
            edits << inside;
            const auto opening = std::lower_bound(falseOpenings.cbegin(), falseOpenings.cend(), link.textStart);
            if (!inside.isEmpty() || (opening != falseOpenings.cend() && *opening < link.textEnd))
                keepLabel(edits, link);
        }
        if (link.form == Form::Inline)
            protectTargets(edits, markdown, link);
    }
    edits << taskColons(markdown);
    edits << spacesByAddresses(markdown);
    const QList<Edit> loose = looseBrackets(markdown, links);
    for (const mdlinkscan::Address &address : addresses) {
        const QString plain = withoutEntities(markdown.mid(address.start, address.end - address.start));
        const QString text = disguised(plain, kAddressSigns);
        // Junto a una marca de énfasis, el `<` y el `>` la harían valer donde una letra no.
        const auto isMark = [&markdown](qsizetype at) {
            return at >= 0 && at < markdown.size() && QStringLiteral("*_~").contains(markdown.at(at));
        };
        if (isMark(address.start - 1))
            edits << Edit{address.start, 0, mdsigns::kLikeLetter};
        if (isMark(address.end) && !isAsciiPunct(markdown.at(address.end - 1)))
            edits << Edit{address.end, 0, mdsigns::kLikeLetter};
        edits << Edit{address.start, address.end - address.start,
                      text.startsWith(QLatin1String("www."), Qt::CaseInsensitive)
                          // Con el punto a la vista, Qt haría otro enlace de la parte del rótulo que entiende.
                          ? QStringLiteral("[") + disguised(plain, kAddressSigns + QLatin1Char('.'))
                                + QStringLiteral("](http://") + text + QLatin1Char(')')
                          : QLatin1Char('<') + text + QLatin1Char('>')};
    }
    // Los corchetes de una dirección ya van con ella.
    for (const Edit &edit : loose)
        if (std::none_of(addresses.cbegin(), addresses.cend(), [&edit](const mdlinkscan::Address &a) {
                return a.start <= edit.at && edit.at < a.end;
            }))
            edits << edit;
    // Un destino ya está dicho entero, y lo de dentro no es texto.
    if (!mask.isEmpty()) {
        for (const mdlinkscan::Link &link : links)
            std::fill(mask.begin() + (link.image ? link.start : link.textEnd), mask.begin() + link.end, QChar(0));
        for (const mdlinkscan::Definition &definition : definitions)
            std::fill(mask.begin() + definition.start, mask.begin() + definition.end, QChar(0));
    }
    for (const qsizetype at : std::as_const(falseOpenings))
        if (mask.at(at) != QChar(0))
            edits << Edit{at, 1, disguised(QStringLiteral("<"), QStringLiteral("<"))};
    // Una que va entre `<>` pegada a otro enlace, como uno con su texto: así puede llevar la señal.
    const auto asLink = [&markdown](qsizetype start, const QString &text, const QString &scheme) {
        return (start > 0 && markdown.at(start - 1) == QLatin1Char(']') ? mdsigns::kLikeLetter  // sería su referencia
                                                                        : QString())
               + QLatin1Char('[') + mdsigns::kNextLink + disguised(text, QStringLiteral("$^~*_|:@.[]!`&\\"))
               + QStringLiteral("](") + scheme + disguised(text, QStringLiteral("$^~*_|()&\\")) + QLatin1Char(')');
    };
    if (!ends.isEmpty() && markdown.contains(mailRe))
        for (const QRegularExpressionMatch &m : mailRe.globalMatch(mask))
            if (!isEscaped(m.capturedStart()) && ends.contains(pastMarks(m.capturedStart())))
                edits << Edit{m.capturedStart(), m.capturedLength(),
                              asLink(m.capturedStart(), m.captured().mid(1, m.capturedLength() - 2),
                                     QStringLiteral("mailto:"))};
    // Y las que van entre `<>`. En ellas una barra no escapa nada, salvo la de una celda.
    if (markdown.contains(autoRe)) {
        QList<int> columns;
        for (const QRegularExpressionMatch &m : autoRe.globalMatch(mask)) {
            if (isEscaped(m.capturedStart()))
                continue;
            const qsizetype before = m.capturedStart() - 1;
            qsizetype slashes = 0;  // si son pares, son barras del texto
            while (slashes < before && mask.at(before - 1 - slashes) == QLatin1Char('\\'))
                ++slashes;
            if (before >= 0 && mask.at(before) == QLatin1Char('<') && slashes % 2 == 0)  // Qt lo metía en la dirección
                edits << Edit{before, 1, disguised(QStringLiteral("<"), QStringLiteral("<"))};
            QString text = m.captured();
            if (text.contains(QLatin1String("\\|"))) {
                if (columns.isEmpty())
                    columns = mdtablescan::columns(markdown.split(QLatin1Char('\n')));
                if (columns.value(QStringView{markdown}.left(m.capturedStart()).count(QLatin1Char('\n'))) > 0)
                    text.replace(QLatin1String("\\|"), QLatin1String("|"));
            }
            if (ends.contains(pastMarks(m.capturedStart()))) {
                edits << Edit{m.capturedStart(), m.capturedLength(),
                              asLink(m.capturedStart(), text.mid(1, text.size() - 2), QString())};
                continue;
            }
            edits << Edit{m.capturedStart(), m.capturedLength(), disguised(text, QStringLiteral("$^~*_|"))};
        }
    }
    return applied(markdown, edits);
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
                                  QTextFormat::ImageTitle, QTextFormat::AnchorHref,
                                  QTextFormat::TextToolTip}) {
                const QString value = before.stringProperty(key);
                if (value.contains(kSign))
                    format.setProperty(key, mdsigns::decoded(value));
                if (key == QTextFormat::ImageAltText && value.contains(mdsigns::kNothing))
                    format.setProperty(LiteralAltProperty, true);
            }
            if (format != before)
                changes << Change{fragment.position(), fragment.position() + fragment.length(),
                                  format};
        }
    }
    apply(doc, changes);
    // El texto de una dirección entre `<>`, y lo que al final no era una imagen ni un enlace.
    QTextCursor c(doc);
    c.beginEditBlock();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        // Los seguidos, de una vez: una etiqueta lleva muchos.
        QList<QPair<qsizetype, qsizetype>> runs;
        const int base = b.position();
        const auto formatAt = [&c, base](qsizetype at) {
            c.setPosition(base + int(at) + 1);
            return c.charFormat();
        };
        for (qsizetype at = text.indexOf(kSign); at >= 0;) {
            qsizetype end = at;
            // Solo los del mismo formato: uno puede acabar un enlace y el siguiente estar fuera.
            const QTextCharFormat format = formatAt(at);
            while (end + 1 < text.size() && text.at(end) == kSign && (end == at || formatAt(end) == format))
                end += 2;
            runs << qMakePair(at, qMax(end, at + 1));
            at = text.indexOf(kSign, runs.last().second);
        }
        // De atrás adelante: lo que se cambia no mueve lo que falta.
        for (auto run = runs.crbegin(); run != runs.crend(); ++run) {
            c.setPosition(b.position() + int(run->first));
            c.setPosition(b.position() + int(run->second), QTextCursor::KeepAnchor);
            const QTextCharFormat format = c.charFormat();
            c.insertText(mdsigns::decoded(text.mid(run->first, run->second - run->first)), format);
        }
    }
    c.endEditBlock();
}

QTextCharFormat linkOnly(const QTextCharFormat &format)
{
    QTextCharFormat link;
    if (!format.isAnchor() || format.anchorHref().isEmpty())
        return link;
    link.setAnchor(true);
    link.setAnchorHref(format.anchorHref());
    if (!format.toolTip().isEmpty())
        link.setToolTip(format.toolTip());  // el título
    if (const int id = format.intProperty(LinkIdProperty); id != 0)
        link.setProperty(LinkIdProperty, id);
    return link;
}

QTextCharFormat withoutLink(const QTextCharFormat &format)
{
    QTextCharFormat out = format;
    if (!format.isAnchor() && !format.hasProperty(QTextFormat::AnchorHref))
        return out;
    // Uno de estos con valor nulo no basta: Qt mira si la propiedad está, y escribía `[texto]()`.
    for (const int property : {int(QTextFormat::IsAnchor), int(QTextFormat::AnchorHref),
                               int(QTextFormat::AnchorName), int(QTextFormat::TextToolTip),
                               int(QTextFormat::ForegroundBrush), int(QTextFormat::FontUnderline),
                               int(QTextFormat::TextUnderlineStyle), LinkIdProperty})
        out.clearProperty(property);
    if (out.intProperty(mdemphasis::StyleProperty) == 0)  // decía que el enlace no va entre `_`
        out.clearProperty(mdemphasis::StyleProperty);
    return out;
}

namespace {

struct Piece {
    int start;
    int end;
    QTextCharFormat format;
};

// Los trozos de la selección que pueden ir en un enlace. Entre unas celdas, solo los de las elegidas.
QList<Piece> piecesIn(const QTextCursor &selection)
{
    QList<Piece> pieces;
    const QTextTable *table = selection.hasComplexSelection() ? selection.currentTable() : nullptr;
    int row = 0;
    int rows = 0;
    int column = 0;
    int columns = 0;
    if (table)
        selection.selectedTableCells(&row, &rows, &column, &columns);
    const int start = table ? table->cellAt(row, column).firstPosition() : selection.selectionStart();
    const int end = table ? table->cellAt(row + rows - 1, column + columns - 1).lastPosition()
                          : selection.selectionEnd();
    for (QTextBlock b = selection.document()->findBlock(start); b.isValid() && b.position() < end;
         b = b.next()) {
        if (mdcodeblock::isCode(b.blockFormat()) || mdhtml::isBlock(b))
            continue;
        if (table) {
            const QTextTableCell cell = table->cellAt(b.position());
            if (cell.row() < row || cell.row() >= row + rows || cell.column() < column
                || cell.column() >= column + columns)
                continue;
        }
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            const int from = qMax(start, f.position());
            const int to = qMin(end, f.position() + f.length());
            if (from < to && f.charFormat().objectType() != mdanchor::AnchorObjectType)
                pieces << Piece{from, to, f.charFormat()};
        }
    }
    return pieces;
}

// Lo que se enlaza al lado de un enlace que ya llevaba al mismo sitio es parte de él: el número que le toca.
// Con uno a cada lado, los tres son uno, y el de la derecha se añade a `pieces`.
int joinNeighbours(const QTextDocument *doc, QList<Piece> &pieces, const QString &href)
{
    const int start = pieces.first().start;
    const int end = pieces.last().end;
    const auto isSame = [&href](const QTextCharFormat &format, const Piece &piece) {
        return format.isAnchor() && format.anchorHref() == href && format.toolTip() == piece.format.toolTip();
    };
    const QTextBlock first = doc->findBlock(start);
    const QTextBlock last = doc->findBlock(end - 1);
    QTextCharFormat left;
    QTextCharFormat right;
    QList<Piece> following;
    for (auto it = first.begin(); !it.atEnd() && it.fragment().position() < start; ++it)
        left = it.fragment().charFormat();
    for (auto it = last.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        if (f.position() + f.length() <= end)
            continue;
        if (following.isEmpty())
            right = f.charFormat();
        else if (linkOnly(f.charFormat()) != linkOnly(right))
            break;
        following << Piece{qMax(end, f.position()), f.position() + f.length(), f.charFormat()};
    }
    const bool joinsLeft = isSame(left, pieces.first());
    if (!isSame(right, pieces.last()))
        return joinsLeft ? left.intProperty(LinkIdProperty) : 0;
    if (!joinsLeft)
        return right.intProperty(LinkIdProperty);
    pieces << following;
    return left.intProperty(LinkIdProperty);
}

}  // namespace

QTextCursor wholeLink(const QTextCursor &cursor)
{
    const int position = cursor.position();
    const QTextBlock block = cursor.block();
    if (cursor.hasSelection())
        return cursor;
    QTextCharFormat link;
    int start = 0;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment f = it.fragment();
        const QTextCharFormat own = linkOnly(f.charFormat());
        if (own != link)
            start = f.position();
        link = own;
        if (!link.isAnchor() || start > position || (start == position && !cursor.atBlockStart()))
            continue;
        int end = f.position() + f.length();
        for (auto next = ++QTextBlock::iterator(it);
             !next.atEnd() && linkOnly(next.fragment().charFormat()) == link; ++next)
            end = next.fragment().position() + next.fragment().length();
        if (position > end)
            continue;
        QTextCursor whole = cursor;
        whole.setPosition(start);
        whole.setPosition(end, QTextCursor::KeepAnchor);
        return whole;
    }
    return cursor;
}

QString firstTarget(const QTextCursor &selection)
{
    const QList<Piece> pieces = piecesIn(selection);
    for (const Piece &piece : pieces)
        if (piece.format.isAnchor() && !piece.format.anchorHref().isEmpty())
            return piece.format.anchorHref();
    return {};
}

QTextCharFormat linkedTo(const QTextCharFormat &format, const QString &href)
{
    if (href.isEmpty())
        return withoutLink(format);
    QTextCharFormat linked = format;
    if (format.anchorHref() != href) {
        linked.clearProperty(LinkIdProperty);
        linked.setAnchor(true);
        linked.setAnchorHref(href);
        linked.setForeground(QGuiApplication::palette().link());
        linked.setFontUnderline(true);
    }
    return linked;
}

void setLink(const QTextCursor &selection, const QString &href)
{
    QList<Piece> pieces = piecesIn(selection);
    const auto sameLink = [&pieces](const QTextCharFormat &format) {
        return linkOnly(format) == linkOnly(pieces.first().format);
    };
    if (pieces.isEmpty()
        || (pieces.first().format.anchorHref() == href && !href.isEmpty()
            && std::all_of(pieces.cbegin(), pieces.cend(), [&](const Piece &p) { return sameLink(p.format); })))
        return;
    const int id = href.isEmpty() ? 0 : joinNeighbours(selection.document(), pieces, href);
    QTextCursor c(selection.document());
    c.beginEditBlock();
    for (const Piece &piece : pieces) {
        QTextCharFormat format = linkedTo(piece.format, href);
        format.clearProperty(LinkIdProperty);  // lo que se enlaza de una vez es un solo enlace
        if (id != 0)
            format.setProperty(LinkIdProperty, id);
        if (format == piece.format)
            continue;
        c.setPosition(piece.start);
        c.setPosition(piece.end, QTextCursor::KeepAnchor);
        c.setCharFormat(format);
    }
    c.endEditBlock();
}

void escapeTargets(QTextDocument *clone)
{
    if (!clone)
        return;
    QList<Change> changes;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const bool cell = QTextCursor(b).currentTable();
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat before = fragment.charFormat();
            QTextCharFormat format = before;
            if (!format.isAnchor() || format.anchorHref().isEmpty())
                continue;
            QString href = writable(format.anchorHref());
            QString title = format.toolTip();
            if (cell) {
                href.replace(QLatin1Char('|'), QLatin1String("\\|"));
                title.replace(QLatin1Char('|'), QLatin1String("\\|"));
            }
            if (href != format.anchorHref())
                format.setAnchorHref(href);
            if (title != format.toolTip())
                format.setToolTip(title);
            if (format != before)
                changes << Change{fragment.position(), fragment.position() + fragment.length(),
                                  format};
        }
    }
    apply(clone, changes);
}

void replaceEmptyLinks(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    QList<Change> found;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.charFormat().objectType() == mdanchor::AnchorObjectType
                && f.charFormat().stringProperty(mdanchor::SourceProperty).startsWith(QLatin1Char('[')))
                for (int i = 0; i < f.length(); ++i)
                    found << Change{f.position() + i, f.position() + i + 1, f.charFormat()};
        }
    QTextCursor c(clone);
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada uno
    for (auto link = found.crbegin(); link != found.crend(); ++link) {
        QString source = link->format.stringProperty(mdanchor::SourceProperty);
        c.setPosition(link->start);
        c.setPosition(link->end, QTextCursor::KeepAnchor);
        if (c.currentTable())
            source.replace(QLatin1Char('|'), QLatin1String("\\|"));
        c.insertText(mdhtml::placeholder(pieces.size()), emphasisOf(link->format));
        pieces << source;
    }
    c.endEditBlock();
}

// ¿Hay que escribir dentro del enlace las marcas de su énfasis? Fuera de unos `<>` no valen pegadas a una
// letra (`Ver**<http://e.com>**`), ni a otras marcas.
static bool needsInnerMarks(const QTextCharFormat &format, const QTextFragment &before, const QTextFragment &after,
                            bool bold)
{
    const int style = mdemphasis::styleOf(format, bold);
    const auto blocks = [&](const QTextFragment &side, bool atStart) {
        if (!side.isValid())
            return false;
        const int other = mdemphasis::styleOf(side.charFormat(), bold);
        const QString text = side.text();
        const QChar c = atStart ? text.back() : text.front();
        return (style & ~other) != 0
               && (c.isLetterOrNumber() || c.isSurrogate() || c.isSymbol() || (other & ~style) != 0);
    };
    return style != 0 && (blocks(before, true) || blocks(after, false));
}

void replaceAddresses(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    static const QRegularExpression re(QStringLiteral("^[A-Za-z][A-Za-z0-9+.-]{1,31}:[^\\s<]*$"));
    static const QRegularExpression signRe(QStringLiteral("([\\\\`*_\\[\\]<>&~^$])"));
    QList<Change> found;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        const QTextTable *table = QTextCursor(b).currentTable();
        const bool bold = b.blockFormat().headingLevel() > 0 || (table && table->cellAt(b.position()).row() == 0);
        QTextCharFormat last;
        QTextFragment before;
        for (auto it = b.begin(); !it.atEnd();) {
            const QTextFragment f = it.fragment();
            const QTextCharFormat format = f.charFormat();
            const QTextCharFormat link = linkOnly(format);
            ++it;
            const QTextFragment previous = std::exchange(before, f);
            // Tiene que ser el enlace entero.
            const bool whole = link != last && (it.atEnd() || linkOnly(it.fragment().charFormat()) != link);
            last = link;
            if (whole && f.text() == format.anchorHref() && format.toolTip().isEmpty()
                && !format.fontFixedPitch() && !format.boolProperty(mdsupsub::SupSubProperty)
                && !needsInnerMarks(format, previous, it.atEnd() ? QTextFragment() : it.fragment(), bold)
                && re.match(f.text()).hasMatch())
                found << Change{f.position(), f.position() + f.length(), format};
        }
    }
    QTextCursor c(clone);
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada uno
    for (auto address = found.crbegin(); address != found.crend(); ++address) {
        c.setPosition(address->start);
        c.setPosition(address->end, QTextCursor::KeepAnchor);
        QString text = address->format.anchorHref();
        // Una que lleva un `>` no cabe entre `<>`.
        const bool fits = !text.contains(QLatin1Char('>'));
        if (!fits)
            text = QStringLiteral("[%1](%2)").arg(QString(text).replace(signRe, QStringLiteral("\\\\1")),
                                                  writable(text));
        if (c.currentTable())
            text.replace(QLatin1Char('|'), QLatin1String("\\|"));
        c.insertText(mdhtml::placeholder(pieces.size()), emphasisOf(address->format));
        pieces << (fits ? QLatin1Char('<') + text + QLatin1Char('>') : text);
    }
    c.endEditBlock();
}

void replaceImages(QTextDocument *clone, QStringList &pieces)
{
    if (!clone)
        return;
    static const QRegularExpression bracketRe(QStringLiteral("([\\[\\]\\\\])"));
    QList<Change> images;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.charFormat().isImageFormat())
                for (int i = 0; i < f.length(); ++i)
                    images << Change{f.position() + i, f.position() + i + 1, f.charFormat()};
        }
    QTextCursor c(clone);
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada uno
    for (qsizetype i = images.size() - 1; i >= 0; --i) {
        const QTextCharFormat &image = images.at(i).format;
        const QString alt =
            image.stringProperty(QTextFormat::ImageAltText).replace(bracketRe, QStringLiteral("\\\\1"));
        QString text =
            QStringLiteral("![")
            + (image.boolProperty(LiteralAltProperty) ? mdentity::escaped(alt) : alt)
            + QStringLiteral("](") + writable(image.stringProperty(QTextFormat::ImageName));
        const QString title = writableTitle(image.stringProperty(QTextFormat::ImageTitle));
        if (!title.isEmpty())
            text += QStringLiteral(" \"") + title + QLatin1Char('"');
        QTextCharFormat link = emphasisOf(image);
        link.merge(linkOnly(image));
        c.setPosition(images.at(i).start);
        c.setPosition(images.at(i).end, QTextCursor::KeepAnchor);
        if (c.currentTable())
            text.replace(QLatin1Char('|'), QLatin1String("\\|"));
        c.insertText(mdhtml::placeholder(pieces.size()), link);
        pieces << text + QLatin1Char(')');
    }
    c.endEditBlock();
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
            const QTextCharFormat format = linkOnly(before);
            if (!format.isAnchor() || before.isImageFormat())
                continue;
            changes << Change{fragment.position(), fragment.position() + fragment.length(), format};
        }
    }
    apply(clone, changes);
}

QString targetAt(const QString &markdown, qsizetype position)
{
    static const QRegularExpression escapeRe(QStringLiteral("\\\\([!-/:-@\\[-`{-~])"));
    static const QRegularExpression autoRe(QStringLiteral("<([A-Za-z][A-Za-z0-9+.-]*:[^\\s<>\\x{0}]*)>"));
    static const QRegularExpression mailRe(QStringLiteral(
        "(?<![\\w.+-])[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(?:\\.[A-Za-z0-9-]+)+"));
    // También lo que GitHub no enlaza, como lo que va pegado a otra cosa.
    static const QRegularExpression looseRe(QStringLiteral("(?:https?|ftp)://[^\\s<>()`\\x{0}]*[^\\s<>()`\\x{0}?!.,:;*_~'\"]"),
                                            QRegularExpression::CaseInsensitiveOption);
    const auto touches = [position](qsizetype start, qsizetype end) {
        return start <= position && position <= end;
    };
    const auto plain = [](QString target) {
        if (target.startsWith(QLatin1Char('<')))
            target = target.mid(1, target.size() - 2);
        return target.replace(escapeRe, QStringLiteral("\\1"));
    };
    const QList<mdlinkscan::Link> links = mdlinkscan::links(markdown);
    const mdlinkscan::Link *found = nullptr;
    // Una imagen dentro de un enlace lleva a donde el enlace.
    for (const mdlinkscan::Link &link : links)
        if (touches(link.start, link.end) && (!found || found->image))
            found = &link;
    if (found && found->form == mdlinkscan::Link::Form::Inline)
        return plain(markdown.mid(found->targetStart, found->targetEnd - found->targetStart));
    const QList<mdlinkscan::Definition> definitions = mdlinkscan::definitions(markdown);
    for (const mdlinkscan::Definition &d : definitions)
        if (touches(d.targetStart, d.targetEnd))
            return plain(markdown.mid(d.targetStart, d.targetEnd - d.targetStart));
    if (found) {
        const QString label = mdlinkscan::normalized(found->label);
        for (const mdlinkscan::Definition &d : definitions)
            if (mdlinkscan::normalized(d.label) == label)
                return plain(markdown.mid(d.targetStart, d.targetEnd - d.targetStart));
    }
    const QString mask = mdlinkscan::masked(markdown);
    for (const QRegularExpressionMatch &m : autoRe.globalMatch(mask))
        if (touches(m.capturedStart(), m.capturedEnd()))
            return m.captured(1);
    const QList<mdlinkscan::Address> addresses = mdlinkscan::addresses(markdown, links);
    for (const mdlinkscan::Address &address : addresses) {
        const QString text = withoutEntities(markdown.mid(address.start, address.end - address.start));
        if (touches(address.start, address.end))
            return text.startsWith(QLatin1String("www."), Qt::CaseInsensitive)
                       ? QStringLiteral("http://") + text : text;
    }
    for (const QRegularExpressionMatch &m : looseRe.globalMatch(mask))
        if (touches(m.capturedStart(), m.capturedEnd()))
            return m.captured();
    for (const QRegularExpressionMatch &m : mailRe.globalMatch(mask))
        if (touches(m.capturedStart(), m.capturedEnd()))
            return QStringLiteral("mailto:") + m.captured();
    return {};
}

}  // namespace mdlink
