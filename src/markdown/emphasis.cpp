/// \file
/// \brief Implementación de la lectura y escritura del énfasis.

#include "emphasis.h"

#include <algorithm>

#include <QFont>
#include <QList>
#include <QPair>
#include <QSet>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "codespanfix.h"
#include "sentinels.h"
#include "supsub.h"

namespace mdemphasis {
namespace {

using mdsentinel::kBoldClose;
using mdsentinel::kBoldOpen;
using mdsentinel::kItalicClose;
using mdsentinel::kItalicOpen;
using mdsentinel::kStrikeClose;
using mdsentinel::kStrikeOpen;
using mdsentinel::kUnderlineClose;
using mdsentinel::kUnderlineOpen;

// De fuera adentro, cuando dos empiezan y acaban a la vez. Los de asterisco, fuera: junto a unos
// `~~` y a un signo (`~~**(`) no se sabría si abren o cierran.
constexpr int Bold = 1;
constexpr int Italic = 2;
constexpr int Strike = 4;
constexpr int Underline = 8;  // `_así_`: Qt lo lee como subrayado

// Los fragmentos que no son texto (una imagen, el carácter objeto de una fórmula 2D)
// no llevan énfasis que anotar.
bool isTextFragment(const QTextCharFormat &cf)
{
    return !cf.isImageFormat() && cf.objectType() == QTextFormat::NoObject;
}

// ¿La negrita de este run viene del `**` del fuente? Solo vale recién importado: el
// run estructural del encabezado trae el ajuste de tamaño del nivel, y el span de
// énfasis no. Después de repairHeadingRuns todos lo llevan y ya no se distinguen.
bool isImportedBoldRun(const QTextCharFormat &cf)
{
    return cf.fontWeight() >= QFont::Bold && !cf.hasProperty(QTextFormat::FontSizeAdjustment);
}

// Lo que hay a un lado de unas marcas, que es de lo que depende que lo sean. De los símbolos
// no se sabe: unas versiones del lector de Markdown los cuentan como puntuación y otras no.
enum class Kind { Space, Punctuation, Symbol, Other };

Kind kindOf(char32_t c)
{
    if (QChar::isSpace(c))
        return Kind::Space;
    if (c < 0x80)
        return QChar::isLetterOrNumber(c) ? Kind::Other : Kind::Punctuation;
    if (QChar::isPunct(c))
        return Kind::Punctuation;
    return QChar::isSymbol(c) ? Kind::Symbol : Kind::Other;
}

bool isBoundary(Kind k)
{
    return k == Kind::Space || k == Kind::Punctuation;
}

// Una pieza del bloque que no se puede partir: una letra, un código, un enlace entero…
struct Item {
    int start = 0;
    int end = 0;
    int style = 0;
    int link = -1;  // a qué enlace del bloque pertenece
    Kind first = Kind::Other;
    Kind last = Kind::Other;
    bool literal = false;  // es un `*`, `_` o `~` del texto
    bool escaped = false;  // y ya lleva su barra
    bool super = false;
    bool formula = false;
};

// Un énfasis, de la pieza `from` a la anterior a `to`.
struct Span {
    qsizetype from = 0;
    qsizetype to = 0;
    int style = 0;
};

// Un trozo que insertar. En la misma posición, por orden de `phase` y de `order`.
struct Insertion {
    int position = 0;
    int phase = 0;
    qsizetype order = 0;
    QString text;
    QTextCharFormat format;
};

// El formato sin el énfasis. Hecho de nuevo y en orden: para Qt, dos con las mismas propiedades
// puestas en otro orden son distintos, y donde cambia el formato el escritor parte los enlaces.
QTextCharFormat withoutEmphasis(const QTextCharFormat &format)
{
    QTextCharFormat out;
    const QMap<int, QVariant> properties = format.properties();
    for (auto p = properties.cbegin(); p != properties.cend(); ++p) {
        switch (p.key()) {
        case QTextFormat::FontWeight:
        case QTextFormat::FontItalic:
        case QTextFormat::FontStrikeOut:
        case QTextFormat::FontUnderline:
        case QTextFormat::TextUnderlineStyle:
        case ExplicitBoldProperty:
        case StyleProperty:
            break;
        default:
            out.setProperty(p.key(), p.value());
        }
    }
    return out;
}

bool isMark(QChar c)
{
    return c == QLatin1Char('*') || c == QLatin1Char('_') || c == QLatin1Char('~');
}

void appendText(QList<Item> &items, const QTextFragment &fragment, const Item &base)
{
    const QString text = fragment.text();
    items.reserve(items.size() + text.size());
    for (qsizetype i = 0; i < text.size();) {
        Item item = base;
        const QChar c = text.at(i);
        qsizetype length = 1;
        if (c == mdsentinel::kCodeOpen || c == mdsentinel::kMathOpen) {
            const QChar close = c == mdsentinel::kCodeOpen ? mdsentinel::kCodeClose
                                                           : mdsentinel::kMathClose;
            length = qMax(qsizetype(0), text.indexOf(close, i) - i) + 1;
            item.formula = c == mdsentinel::kMathOpen;
            item.first = item.last = Kind::Punctuation;
        } else if (c == mdsentinel::kBackslash) {
            length = qMin(qsizetype(2), text.size() - i);
            item.first = item.last = Kind::Punctuation;
            item.escaped = true;
            item.literal = length == 2 && isMark(text.at(i + 1));
        } else if (c.isHighSurrogate() && i + 1 < text.size()) {
            length = 2;
            item.first = item.last = kindOf(QChar::surrogateToUcs4(c, text.at(i + 1)));
        } else {
            item.first = item.last = kindOf(c.unicode());
            item.literal = isMark(c);
        }
        item.start = fragment.position() + int(i);
        item.end = item.start + int(length);
        items << item;
        i += length;
    }
}

QList<Item> itemsOf(const QTextBlock &block)
{
    // La primera fila de una tabla está en negrita entera, como un encabezado.
    const QTextTable *table = QTextCursor(block).currentTable();
    const bool heading = block.blockFormat().headingLevel() > 0
                         || (table && table->cellAt(block.position()).row() == 0);
    QList<Item> items;
    QString href;
    int link = -1;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat format = fragment.charFormat();
        const bool linked = format.isAnchor() && !format.anchorHref().isEmpty();
        if (linked && (items.isEmpty() || items.last().link < 0 || format.anchorHref() != href))
            ++link;
        href = format.anchorHref();
        Item base;
        base.style = styleOf(format, heading);
        base.link = linked ? link : -1;
        if (format.boolProperty(mdsupsub::SupSubProperty)) {
            if (!items.isEmpty() && items.last().super && items.last().link == base.link) {
                items.last().end = fragment.position() + fragment.length();
                items.last().style &= base.style;
                continue;
            }
            base.start = fragment.position();
            base.end = base.start + fragment.length();
            base.super = true;
            items << base;
        } else if (!isTextFragment(format)) {
            base.first = base.last = Kind::Punctuation;
            for (int i = 0; i < fragment.length(); ++i) {
                base.start = fragment.position() + i;
                base.end = base.start + 1;
                items << base;
            }
        } else {
            appendText(items, fragment, base);
        }
    }
    return items;
}

// Una fórmula sin énfasis anotado, porque se ha insertado después, toma el de alrededor.
void bridgeFormulas(QList<Item> &items)
{
    for (qsizetype i = 0; i < items.size(); ++i) {
        if (!items.at(i).formula)
            continue;
        const int before = i > 0 ? items.at(i - 1).style : 0;
        const int after = i + 1 < items.size() ? items.at(i + 1).style : 0;
        items[i].style |= before & after;
    }
}

// Los énfasis de un tramo de piezas, entre `before` y `after`.
class Nesting
{
public:
    Nesting(const QList<Item> &items, Kind before, Kind after)
        : m_items(items)
        , m_before(before)
        , m_after(after)
    {
        // Primero los de asterisco: de ellos depende si los otros valen.
        for (const int style : {Bold, Italic, Strike, Underline})
            collect(style);
        std::sort(m_spans.begin(), m_spans.end(), &Nesting::opensFirst);
        nest();
    }

    const QList<Span> &spans() const { return m_spans; }

private:
    static bool opensFirst(const Span &a, const Span &b)
    {
        if (a.from != b.from)
            return a.from < b.from;
        return a.to != b.to ? a.to > b.to : a.style < b.style;
    }
    static bool asterisks(const Span &s) { return s.style == Bold || s.style == Italic; }

    Kind left(const Span &s) const
    {
        return s.from > 0 ? m_items.at(s.from - 1).last : m_before;
    }
    Kind right(const Span &s) const
    {
        return s.to < m_items.size() ? m_items.at(s.to).first : m_after;
    }

    // ¿Valen las marcas de fuera de palabra (`_`, `~~`) puestas ahí? Las de asterisco cuentan
    // como puntuación si están entre medias.
    bool fits(const Span &s) const
    {
        bool leftOk = isBoundary(left(s));
        bool rightOk = isBoundary(right(s));
        bool sharesStart = false;
        bool sharesEnd = false;
        for (const Span &other : m_spans) {
            if (!asterisks(other))
                continue;
            leftOk = leftOk || other.to == s.from;
            rightOk = rightOk || other.from == s.to;
            sharesStart = sharesStart || other.from == s.from;
            sharesEnd = sharesEnd || other.to == s.to;
        }
        if (s.style == Strike)
            return (leftOk || !sharesStart) && (rightOk || !sharesEnd);
        return leftOk && rightOk;
    }

    // Un `*` que abre pegado a otro que cierra (`**a***b*`): no se sabría cuál es cuál.
    bool startsGlued(const Span &s) const
    {
        return std::any_of(m_spans.begin(), m_spans.end(),
                           [&s](const Span &o) { return asterisks(o) && o.to == s.from; });
    }
    bool endsGlued(const Span &s) const
    {
        return std::any_of(m_spans.begin(), m_spans.end(),
                           [&s](const Span &o) { return asterisks(o) && o.from == s.to; });
    }

    // `***a*=*b***`: el `*` que abre la segunda cursiva cerraría la negrita, porque abrió junto a
    // la primera. Con un espacio delante solo puede abrir.
    bool closesOuter(const Span &s) const
    {
        if (left(s) == Kind::Space)
            return false;
        for (const Span &outer : m_spans) {
            if (!asterisks(outer) || outer.style == s.style || outer.from >= s.from
                || outer.to <= s.from)
                continue;
            if (std::any_of(m_spans.begin(), m_spans.end(), [&](const Span &o) {
                    return o.style == s.style && o.from == outer.from;
                }))
                return true;
        }
        return false;
    }

    // Quita de los extremos lo que no puede llevar las marcas al lado. ¿Queda algo? Mejor una
    // letra sin énfasis que con asteriscos alrededor.
    bool trim(Span &s) const
    {
        const auto risky = [](Kind k) { return k == Kind::Punctuation || k == Kind::Symbol; };
        while (s.from < s.to) {
            const Item &first = m_items.at(s.from);
            const Item &last = m_items.at(s.to - 1);
            if (first.first == Kind::Space)
                ++s.from;
            else if (last.last == Kind::Space)
                --s.to;
            else if (asterisks(s) && (startsGlued(s) || closesOuter(s)))
                ++s.from;
            else if (asterisks(s) && endsGlued(s))
                --s.to;
            else if (s.style != Underline && risky(first.first) && !isBoundary(left(s)))
                ++s.from;
            else if (s.style != Underline && risky(last.last) && !isBoundary(right(s)))
                --s.to;
            else
                return asterisks(s) || fits(s);
        }
        return false;
    }

    void collect(int style)
    {
        for (qsizetype i = 0; i < m_items.size(); ++i) {
            if (!(m_items.at(i).style & style))
                continue;
            Span s{i, i, style};
            while (s.to < m_items.size() && (m_items.at(s.to).style & style))
                ++s.to;
            i = s.to;
            if (trim(s))
                m_spans << s;
        }
    }

    // Parte los que se cruzan (`**a *b** c*`), que en Markdown no se pueden escribir.
    void nest()
    {
        QList<Span> pending;
        pending.swap(m_spans);
        QList<Span> open;
        while (!pending.isEmpty()) {
            Span s = pending.takeFirst();
            while (!open.isEmpty() && open.last().to <= s.from)
                open.removeLast();
            if (asterisks(s) && closesOuter(s)) {
                if (trim(s))
                    enqueue(pending, s);
                continue;
            }
            if (!open.isEmpty() && open.last().to < s.to) {
                const Span outer = open.last();
                Span rest{outer.to, s.to, s.style};
                s.to = outer.to;
                if (trim(rest))
                    enqueue(pending, rest);
                // Otra vez a la cola: más corto, puede tocarle ir dentro de otro.
                if (trim(s))
                    enqueue(pending, s);
                continue;
            }
            open << s;
            m_spans << s;
        }
    }

    static void enqueue(QList<Span> &pending, const Span &s)
    {
        pending.insert(std::upper_bound(pending.begin(), pending.end(), s, &Nesting::opensFirst),
                       s);
    }

    const QList<Item> &m_items;
    Kind m_before;
    Kind m_after;
    QList<Span> m_spans;
};

QChar openMark(int style)
{
    return style == Bold ? kBoldOpen
           : style == Italic ? kItalicOpen
           : style == Strike ? kStrikeOpen
                             : kUnderlineOpen;
}

QChar closeMark(int style)
{
    return style == Bold ? kBoldClose
           : style == Italic ? kItalicClose
           : style == Strike ? kStrikeClose
                             : kUnderlineClose;
}

// Las marcas de `spans`. Las de dentro de un enlace llevan su formato, para que siga siendo uno.
void write(QList<Insertion> &out, const QList<Item> &items, const QList<Span> &spans, bool inLink,
           const QTextCharFormat &format)
{
    for (qsizetype i = 0; i < spans.size(); ++i) {
        const Span &s = spans.at(i);
        out << Insertion{items.at(s.to - 1).end, inLink ? 0 : 1, -i, closeMark(s.style), format};
        out << Insertion{items.at(s.from).start, inLink ? 3 : 2, i, openMark(s.style), format};
        // Los asteriscos del texto pegados a las marcas se tomarían por una de ellas.
        const auto escape = [&](qsizetype at, qsizetype step) {
            for (; at >= 0 && at < items.size() && items.at(at).literal; at += step)
                if (!items.at(at).escaped)
                    out << Insertion{items.at(at).start, 4, 0, QString(mdsentinel::kBackslash), format};
        };
        escape(s.from - 1, -1);
        escape(s.from, 1);
        escape(s.to - 1, -1);
        escape(s.to, 1);
    }
}

QList<Insertion> marksFor(const QTextBlock &block)
{
    QList<Item> items = itemsOf(block);
    bridgeFormulas(items);

    // Un enlace pegado a un texto subrayado está en el mismo `_…_`: no se escribe uno sin espacio.
    for (qsizetype i = 0; i < items.size();) {
        qsizetype end = i + 1;
        while (items.at(i).link >= 0 && end < items.size() && items.at(end).link == items.at(i).link)
            ++end;
        const int around = (i > 0 && items.at(i - 1).link < 0 ? items.at(i - 1).style : 0)
                           | (end < items.size() && items.at(end).link < 0 ? items.at(end).style : 0);
        for (qsizetype k = i; items.at(i).link >= 0 && k < end; ++k)
            items[k].style |= around & Underline;
        i = end;
    }

    // Un enlace es una sola pieza para lo de fuera, con lo que tenga todo él.
    QList<Item> outer;
    QList<QPair<qsizetype, qsizetype>> links;  // de cada pieza, las que contiene
    for (qsizetype i = 0; i < items.size();) {
        qsizetype end = i + 1;
        Item item = items.at(i);
        if (item.link >= 0) {
            while (end < items.size() && items.at(end).link == item.link)
                item.style &= items.at(end++).style;
            item.end = items.at(end - 1).end;
            item.first = item.last = Kind::Punctuation;
            item.literal = false;
        }
        outer << item;
        links << qMakePair(i, end);
        i = end;
    }

    QList<Insertion> out;
    const Nesting nesting(outer, Kind::Space, Kind::Space);
    write(out, outer, nesting.spans(), false, QTextCharFormat());
    for (qsizetype i = 0; i < outer.size(); ++i) {
        if (outer.at(i).link < 0)
            continue;
        int covered = 0;
        for (const Span &s : nesting.spans())
            if (s.from <= i && i < s.to)
                covered |= s.style;
        QList<Item> inner = items.mid(links.at(i).first, links.at(i).second - links.at(i).first);
        bool any = false;
        for (Item &item : inner) {
            item.style &= ~covered;
            any = any || item.style != 0;
        }
        if (!any)
            continue;
        QTextCursor c(block);
        c.setPosition(inner.first().start + 1);
        const QTextCharFormat format = withoutEmphasis(c.charFormat());
        write(out, inner, Nesting(inner, Kind::Punctuation, Kind::Punctuation).spans(), true,
              format);
    }
    return out;
}

}  // namespace

int styleOf(const QTextCharFormat &format, bool heading)
{
    int style = format.intProperty(StyleProperty);
    // En un encabezado la negrita se toma de la marca de carga, no del peso: todo él está en
    // negrita. Se exige además que siga en negrita, por si el usuario se la ha quitado.
    if (format.fontWeight() >= QFont::DemiBold
        && (!heading || format.boolProperty(ExplicitBoldProperty)))
        style |= Bold;
    if (format.fontItalic())
        style |= Italic;
    if (format.fontStrikeOut())
        style |= Strike;
    if (format.fontUnderline() && !format.isAnchor())
        style |= Underline;
    return style;
}

void addUnderline(QTextDocument *doc, int start, int end)
{
    QTextCursor c(doc);
    c.setPosition(start + 1);
    QTextCharFormat change;
    change.setProperty(StyleProperty, c.charFormat().intProperty(StyleProperty) | Underline);
    c.setPosition(start);
    c.setPosition(end, QTextCursor::KeepAnchor);
    c.mergeCharFormat(change);
}

namespace {

// `__a__` es negrita, y Qt lo subraya: al guardarlo sería la cursiva de `_a_`.
QString withStrongStars(const QString &markdown)
{
    static const QRegularExpression re(
        QStringLiteral("(?<![\\\\\\w*])__(?=[^\\s_*])((?:(?!__|\\*\\*|\\n[ \\t>]*\\n).)+)(?<![\\s_*\\\\])__(?![\\w*])"),
        QRegularExpression::UseUnicodePropertiesOption
            | QRegularExpression::DotMatchesEverythingOption);
    if (!markdown.contains(QLatin1String("__")))
        return markdown;
    QString out;
    qsizetype last = 0;
    const auto texts = mdcodespan::outsideCode(markdown);
    for (const mdcodespan::Range &text : texts) {
        out += QStringView{markdown}.mid(last, text.start - last);
        out += markdown.mid(text.start, text.end - text.start)
                   .replace(re, QStringLiteral("**\\1**"));
        last = text.end;
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

}  // namespace

QString protect(const QString &source)
{
    const QString markdown = withStrongStars(source);
    QString out;
    qsizetype last = 0;
    // El punto hace que las marcas de énfasis de alrededor valgan lo mismo que junto a la
    // comilla invertida: es puntuación, como ella.
    const QString mark = QChar(0xB7) + QString(mdsentinel::kCodeOpen);
    const auto spans = mdcodespan::inlineCode(markdown);
    for (const mdcodespan::Range &span : spans) {
        out += QStringView{markdown}.mid(last, span.start - last);
        out += mark;
        last = span.start;
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    const QString mark(mdsentinel::kCodeOpen);
    for (QTextCursor c = doc->find(mark); !c.isNull(); c = doc->find(mark, c)) {
        const QTextCharFormat format = c.charFormat();
        const int start = c.selectionStart();
        const QTextBlock block = c.block();
        const bool dotted = start > block.position()
                            && block.text().at(start - 1 - block.position()) == QChar(0xB7);
        if (dotted) {
            c.setPosition(start - 1);
            c.setPosition(start + 1, QTextCursor::KeepAnchor);
        }
        c.removeSelectedText();
        if (format.fontFixedPitch() || c.atBlockEnd())
            continue;
        // La negrita de un encabezado que no viene de unos `**` no es del código.
        const int style = styleOf(format, false)
                          & ~(isImportedBoldRun(format) ? 0 : Bold);
        if (style == 0)
            continue;
        for (auto it = c.block().begin(); !it.atEnd(); ++it) {
            const QTextFragment code = it.fragment();
            if (code.position() != c.position() || !code.charFormat().fontFixedPitch())
                continue;
            QTextCharFormat change;
            if (style & Bold)
                change.setFontWeight(QFont::Bold);
            if (style & Italic)
                change.setFontItalic(true);
            if (style & Strike)
                change.setFontStrikeOut(true);
            if (style & Underline)
                change.setFontUnderline(true);
            QTextCursor run(doc);
            run.setPosition(code.position());
            run.setPosition(code.position() + code.length(), QTextCursor::KeepAnchor);
            run.mergeCharFormat(change);
            break;
        }
    }
}

void markExplicitBold(QTextDocument *doc)
{
    if (!doc)
        return;
    // Se recogen los tramos antes de tocar nada: cambiar el formato parte y fusiona
    // fragmentos, y mutar mientras se recorre el bloque invalidaría el iterador.
    QList<QPair<int, int>> spans;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().headingLevel() < 1)
            continue;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid() || frag.length() == 0)
                continue;
            const QTextCharFormat cf = frag.charFormat();
            if (!isTextFragment(cf) || !isImportedBoldRun(cf))
                continue;
            spans.append({frag.position(), frag.position() + frag.length()});
        }
    }
    if (spans.isEmpty())
        return;
    QTextCharFormat mark;
    mark.setProperty(ExplicitBoldProperty, true);
    QTextCursor c(doc);
    c.beginEditBlock();
    for (const auto &s : spans) {
        c.setPosition(s.first);
        c.setPosition(s.second, QTextCursor::KeepAnchor);
        c.mergeCharFormat(mark);
    }
    c.endEditBlock();
}

void replaceWithSentinels(QTextDocument *clone)
{
    if (!clone)
        return;
    QTextCursor c(clone);
    c.beginEditBlock();
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (b.length() < 2 || b.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage)
            || b.blockFormat().hasProperty(QTextFormat::BlockCodeFence)
            || b.blockFormat().nonBreakableLines())
            continue;
        const auto first = b.begin();
        if (!first.atEnd() && first.fragment().length() == b.length() - 1
            && first.fragment().charFormat().isEmpty())
            continue;  // un párrafo sin nada
        bool styled = false;
        for (auto it = b.begin(); !styled && !it.atEnd(); ++it)
            styled = styleOf(it.fragment().charFormat(), false) != 0;
        QList<Insertion> marks;
        if (styled)
            marks = marksFor(b);
        std::sort(marks.begin(), marks.end(), [](const Insertion &x, const Insertion &y) {
            if (x.position != y.position)
                return x.position < y.position;
            return x.phase != y.phase ? x.phase < y.phase : x.order < y.order;
        });
        QList<QPair<int, int>> pieces;
        QList<QTextCharFormat> formats;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat format = withoutEmphasis(fragment.charFormat());
            if (format == fragment.charFormat())
                continue;
            pieces << qMakePair(fragment.position(), fragment.position() + fragment.length());
            formats << format;
        }
        for (qsizetype i = 0; i < pieces.size(); ++i) {
            c.setPosition(pieces.at(i).first);
            c.setPosition(pieces.at(i).second, QTextCursor::KeepAnchor);
            c.setCharFormat(formats.at(i));
        }
        QSet<int> escaped;
        for (qsizetype i = marks.size() - 1; i >= 0; --i) {
            const Insertion &m = marks.at(i);
            if (m.phase == 4) {
                if (escaped.contains(m.position))
                    continue;
                escaped.insert(m.position);
            }
            QTextCharFormat format = m.format;
            if (m.phase == 4) {  // la barra, con el formato del carácter al que va
                c.setPosition(m.position + 1);
                format = c.charFormat();
            }
            c.setPosition(m.position);
            c.insertText(m.text, format);
        }
    }
    c.endEditBlock();
}

QString restoreFromSentinels(const QString &markdown)
{
    QString out = markdown;
    out.replace(kBoldOpen, QLatin1String("**"));
    out.replace(kBoldClose, QLatin1String("**"));
    out.replace(kItalicOpen, QLatin1String("*"));
    out.replace(kItalicClose, QLatin1String("*"));
    out.replace(kStrikeOpen, QLatin1String("~~"));
    out.replace(kStrikeClose, QLatin1String("~~"));
    out.replace(kUnderlineOpen, QLatin1String("_"));
    out.replace(kUnderlineClose, QLatin1String("_"));
    return out;
}

}  // namespace mdemphasis
