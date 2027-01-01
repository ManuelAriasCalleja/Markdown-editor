/// \file
/// \brief Implementación de la lectura y escritura del énfasis.

#include "emphasis.h"

#include <algorithm>

#include <QFont>
#include <QHash>
#include <QList>
#include <QPair>
#include <QSet>
#include <QMap>
#include <QRegularExpression>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "codespanfix.h"
#include "footnotes.h"
#include "linkscan.h"
#include "linktargets.h"
#include "sentinels.h"
#include "signs.h"
#include "supsub.h"
#include "tablescan.h"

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

// Lo que es para las marcas de al lado un signo disfrazado: una señal es un punto, salvo que diga otra cosa.
char32_t undisguised(const QString &sign)
{
    if (sign == mdsigns::kLikeLetter)
        return U'a';
    return mdsigns::decoded(sign).isEmpty() ? U'.' : sign.at(1).unicode() - mdsigns::kShift;
}

// El carácter que acaba justo antes de `at`, o el que empieza ahí. Un signo disfrazado (mdsigns)
// cuenta como lo que es.
char32_t characterBefore(const QString &text, qsizetype at)
{
    if (at < 1)
        return U' ';
    const QChar c = text.at(at - 1);
    if (at > 1 && text.at(at - 2) == mdsigns::kSign)
        return undisguised(text.mid(at - 2, 2));
    return c.isLowSurrogate() && at > 1 ? QChar::surrogateToUcs4(text.at(at - 2), c)
                                        : char32_t(c.unicode());
}

char32_t characterAt(const QString &text, qsizetype at)
{
    if (at >= text.size())
        return U' ';
    const QChar c = text.at(at);
    if (c == mdsigns::kSign && at + 1 < text.size())
        return undisguised(text.mid(at, 2));
    return c.isHighSurrogate() && at + 1 < text.size() ? QChar::surrogateToUcs4(c, text.at(at + 1))
                                                       : char32_t(c.unicode());
}

// En un encabezado y en la primera fila de una tabla todo está en negrita.
bool isStructurallyBold(const QTextBlock &block)
{
    const QTextTable *table = QTextCursor(block).currentTable();
    return block.blockFormat().headingLevel() > 0
           || (table && table->cellAt(block.position()).row() == 0);
}

// Una pieza del bloque que no se puede partir: una letra, un código, un enlace entero…
struct Item {
    int start = 0;
    int end = 0;
    int style = 0;
    int link = -1;  // a qué enlace del bloque pertenece
    Kind first = Kind::Other;
    Kind last = Kind::Other;
    bool apart = false;    // es de un enlace del que se sabe si va entre `_`
    bool literal = false;  // es un `*`, `_` o `~` del texto
    bool escaped = false;  // y ya lleva su barra
    bool super = false;
    bool subStart = false;  // empieza o acaba por la `~` de un subíndice
    bool subEnd = false;
    bool formula = false;
    int piece = -1;  // el número del trozo que sustituye (mdhtml::placeholder)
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
            if (c == mdsentinel::kCodeOpen && QStringView{text}.mid(i + 1).startsWith(QLatin1Char('h')))
                item.piece = QStringView{text}.mid(i + 2, length - 3).toInt();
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

// Los superíndices y subíndices, palabra a palabra: entre sus marcas no cabe un espacio.
void appendSupSub(QList<Item> &items, const QTextFragment &fragment, const Item &base)
{
    const bool sub = fragment.charFormat().verticalAlignment() != QTextCharFormat::AlignSuperScript;
    const QList<mdsupsub::Word> words = mdsupsub::wordsIn(fragment.text());
    for (const mdsupsub::Word &word : words) {
        const int start = fragment.position() + int(word.start);
        const int end = start + int(word.length);
        if (!word.space && !items.isEmpty() && items.last().super && items.last().end == start
            && items.last().link == base.link) {
            items.last().end = end;
            items.last().style &= base.style;
            items.last().subEnd = sub;
            continue;
        }
        Item item = base;
        item.start = start;
        item.end = end;
        item.super = !word.space;
        item.subStart = item.subEnd = sub && !word.space;
        if (word.space)
            item.first = item.last = Kind::Space;
        items << item;
    }
}

// Una referencia a una nota (`[^1]`) es una sola pieza: con unas marcas dentro dejaría de serlo. Salvo
// si las traía el archivo (`[^_a_]`): son parte de su nombre.
void joinFootnotes(QList<Item> &items, const QTextBlock &block)
{
    const QList<mdfootnote::Footnote> notes = mdfootnote::references(block.text());
    for (auto note = notes.crbegin(); note != notes.crend(); ++note) {
        const int start = block.position() + note->start;
        const int end = start + note->length;
        const auto at = [](const Item &item, int position) { return item.start < position; };
        const auto first = std::lower_bound(items.begin(), items.end(), start, at);
        const auto last = std::lower_bound(items.begin(), items.end(), end, at);
        if (first == last || first->start != start || (last - 1)->end != end
            || std::any_of(first, last, [&](const Item &item) { return item.link != first->link; }))
            continue;
        QTextCursor c(block);
        c.setPosition(start + 1);
        if (c.charFormat().boolProperty(mdfootnote::MarkedIdProperty)) {
            // El énfasis que empiece o acabe en ella, pegado a una letra, tampoco cabe: se metería dentro.
            for (const int style : {Bold, Italic, Strike, Underline}) {
                const auto lacks = [style](const Item &item) { return !(item.style & style); };
                const bool starts = first != items.begin() && lacks(*(first - 1))
                                    && (first - 1)->last == Kind::Other;
                const bool ends = last != items.end() && lacks(*last) && last->first == Kind::Other;
                if ((starts || ends) && std::none_of(first, last, lacks))
                    std::for_each(first, last, [style](Item &item) { item.style &= ~style; });
            }
            continue;
        }
        for (auto item = first + 1; item != last; ++item)
            first->style &= item->style;
        first->end = end;
        first->last = Kind::Punctuation;
        items.erase(first + 1, last);
    }
}

QList<Item> itemsOf(const QTextBlock &block)
{
    const bool heading = isStructurallyBold(block);
    QList<Item> items;
    QTextCharFormat last;
    int link = -1;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat format = fragment.charFormat();
        const bool linked = format.isAnchor() && !format.anchorHref().isEmpty();
        const QTextCharFormat target = mdlink::linkOnly(format);
        if (linked && (items.isEmpty() || items.last().link < 0 || target != last))
            ++link;
        last = target;
        Item base;
        base.style = styleOf(format, heading);
        base.link = linked ? link : -1;
        base.apart = linked && format.hasProperty(StyleProperty);
        if (format.boolProperty(mdsupsub::SupSubProperty)) {
            appendSupSub(items, fragment, base);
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
    joinFootnotes(items, block);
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

// De cada etiqueta que se abre y se cierra, dónde está la otra: en los dos sentidos.
QHash<qsizetype, qsizetype> tagPairs(const QList<Item> &items, const QStringList &pieces)
{
    static const QRegularExpression tagRe(QStringLiteral("^<(/?)([A-Za-z][A-Za-z0-9-]*)(?=[\\s>])"));
    QHash<qsizetype, qsizetype> pairs;
    QHash<QString, QList<qsizetype>> open;
    for (qsizetype i = 0; i < items.size(); ++i) {
        if (items.at(i).piece < 0)
            continue;
        const QString piece = pieces.value(items.at(i).piece);
        const QRegularExpressionMatch tag = tagRe.match(piece);
        if (!tag.hasMatch() || piece.endsWith(QLatin1String("/>")))
            continue;
        QList<qsizetype> &others = open[tag.captured(2).toLower()];
        if (tag.capturedLength(1) == 0) {
            others << i;
        } else if (!others.isEmpty()) {
            pairs.insert(i, others.last());
            pairs.insert(others.takeLast(), i);
        }
    }
    return pairs;
}

// Los énfasis de un tramo de piezas, entre `before` y `after`.
class Nesting
{
public:
    Nesting(const QList<Item> &items, const QStringList &pieces, Kind before, Kind after)
        : m_items(items)
        , m_tags(tagPairs(items, pieces))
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

    bool fitsRight(const Span &s) const
    {
        return isBoundary(right(s)) || m_starts.contains(s.to);
    }

    // ¿Valen las marcas de fuera de palabra (`_`, `~~`) puestas ahí? Las de asterisco cuentan
    // como puntuación si están entre medias.
    bool fits(const Span &s) const
    {
        const bool leftOk = isBoundary(left(s)) || m_ends.contains(s.from);
        const bool rightOk = fitsRight(s);
        const bool sharesStart = m_starts.contains(s.from);
        const bool sharesEnd = m_ends.contains(s.to);
        if (s.style == Strike)
            return (leftOk || !sharesStart) && (rightOk || !sharesEnd);
        return leftOk && rightOk;
    }

    // Un `*` que abre pegado a otro que cierra (`**a***b*`): no se sabría cuál es cuál.
    bool startsGlued(const Span &s) const { return m_ends.contains(s.from); }
    bool endsGlued(const Span &s) const { return m_starts.contains(s.to); }

    void add(const Span &s)
    {
        m_spans << s;
        if (asterisks(s)) {
            m_starts.insert(s.from);
            m_ends.insert(s.to);
            m_asterisks[s.style == Bold ? 0 : 1].insert(s.from, s.to);
        }
    }

    // `***a*=*b***`: el `*` que abre la segunda cursiva cerraría la negrita, porque abrió junto a
    // la primera. Con un espacio delante solo puede abrir.
    bool closesOuter(const Span &s) const
    {
        if (left(s) == Kind::Space)
            return false;
        // Los de un mismo estilo no se pisan: solo puede ser el último que empezó antes.
        const QMap<qsizetype, qsizetype> &others = m_asterisks[s.style == Bold ? 1 : 0];
        auto outer = others.lowerBound(s.from);
        if (outer == others.cbegin())
            return false;
        --outer;
        if (outer.value() <= s.from)
            return false;
        return m_asterisks[s.style == Bold ? 0 : 1].contains(outer.key());
    }

    // Las `~~` de un tachado junto a la `~` de un subíndice serían tres, que no son nada, o una valla de
    // código. ¿Hay unas de asterisco entre medias?
    bool touchesSub(const Span &s, bool start) const
    {
        const qsizetype edge = start ? s.from : s.to;
        const Item &inside = m_items.at(start ? edge : edge - 1);
        if (start ? inside.subStart : inside.subEnd)
            return std::none_of(m_spans.begin(), m_spans.end(), [&](const Span &o) {
                return asterisks(o) && (start ? o.from : o.to) == edge && o.from >= s.from && o.to <= s.to
                       && (o.from != s.from || o.to != s.to);
            });
        if (start ? edge == 0 || !m_items.at(edge - 1).subEnd
                  : edge >= m_items.size() || !m_items.at(edge).subStart)
            return false;
        return std::none_of(m_spans.begin(), m_spans.end(), [&](const Span &o) {
            return asterisks(o) && (start ? o.from : o.to) == edge && o.from <= s.from && o.to >= s.to;
        });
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
            else if (s.style == Strike && touchesSub(s, true))
                ++s.from;
            else if (s.style == Strike && touchesSub(s, false))
                --s.to;
            else if (s.style != Underline && risky(first.first) && !isBoundary(left(s)))
                ++s.from;
            else if (s.style != Underline && risky(last.last) && !isBoundary(right(s)))
                --s.to;
            else if (s.style == Underline && !fits(s))
                fitsRight(s) ? ++s.from : --s.to;
            else
                return asterisks(s) || fits(s);
        }
        return false;
    }

    // Lo que queda de `s` al recortarlo. Si se ha quedado fuera una sola de las dos etiquetas de un
    // elemento (`**hola <b>adios**</b>que`), se parte en la otra: con las marcas cruzadas, un ancla deja
    // de serlo.
    QList<Span> fitted(const Span &s) const
    {
        Span rest = s;
        if (!trim(rest))
            return {};
        const auto cutAt = [&](qsizetype from, qsizetype to) -> qsizetype {
            for (qsizetype i = from; i < to; ++i)
                if (const qsizetype other = m_tags.value(i, -1); other >= rest.from && other < rest.to)
                    return other;
            return -1;
        };
        qsizetype cut = m_tags.isEmpty() ? -1 : cutAt(s.from, rest.from);
        if (cut < 0 && !m_tags.isEmpty())
            cut = cutAt(rest.to, s.to);
        if (cut < 0)
            return {rest};
        return fitted({rest.from, cut, s.style}) + fitted({cut + 1, rest.to, s.style});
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
            const QList<Span> parts = fitted(s);
            for (const Span &part : parts)
                add(part);
        }
    }

    // Parte los que se cruzan (`**a *b** c*`), que en Markdown no se pueden escribir.
    void nest()
    {
        QList<Span> pending;
        pending.swap(m_spans);
        m_starts.clear();
        m_ends.clear();
        m_asterisks[0].clear();
        m_asterisks[1].clear();
        QList<Span> open;
        while (!pending.isEmpty()) {
            Span s = pending.takeFirst();
            while (!open.isEmpty() && open.last().to <= s.from)
                open.removeLast();
            if (asterisks(s) && closesOuter(s)) {
                enqueue(pending, fitted(s));
                continue;
            }
            if (!open.isEmpty() && open.last().to < s.to) {
                const Span outer = open.last();
                Span rest{outer.to, s.to, s.style};
                s.to = outer.to;
                enqueue(pending, fitted(rest));
                // Otra vez a la cola: más corto, puede tocarle ir dentro de otro.
                enqueue(pending, fitted(s));
                continue;
            }
            open << s;
            add(s);
        }
    }

    static void enqueue(QList<Span> &pending, const QList<Span> &spans)
    {
        for (const Span &s : spans)
            pending.insert(std::upper_bound(pending.begin(), pending.end(), s, &Nesting::opensFirst), s);
    }

    const QList<Item> &m_items;
    const QHash<qsizetype, qsizetype> m_tags;
    Kind m_before;
    Kind m_after;
    QList<Span> m_spans;
    QSet<qsizetype> m_starts;  // dónde empiezan y acaban los de asterisco
    QSet<qsizetype> m_ends;
    QMap<qsizetype, qsizetype> m_asterisks[2];  // los de negrita y los de cursiva: de dónde a dónde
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

QList<Insertion> marksFor(const QTextBlock &block, const QStringList &pieces)
{
    QList<Item> items = itemsOf(block);
    bridgeFormulas(items);

    // Un enlace siempre está subrayado: el que se pone junto a un texto que también lo está va en su mismo
    // `_…_`, salvo que el archivo dijera que no (`render`).
    for (qsizetype i = 0; i < items.size();) {
        qsizetype end = i + 1;
        while (items.at(i).link >= 0 && end < items.size() && items.at(end).link == items.at(i).link)
            ++end;
        const int around = (i > 0 && items.at(i - 1).link < 0 ? items.at(i - 1).style : 0)
                           | (end < items.size() && items.at(end).link < 0 ? items.at(end).style : 0);
        for (qsizetype k = i; items.at(i).link >= 0 && !items.at(i).apart && k < end; ++k)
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
            // Uno que es todo él un superíndice o un subíndice lleva las marcas de este por fuera.
            if (!item.super || end > i + 1)
                item.first = item.last = Kind::Punctuation;
            item.literal = false;
            item.piece = -1;
            item.subStart = item.subStart && end == i + 1;
            item.subEnd = item.subEnd && end == i + 1;
        }
        outer << item;
        links << qMakePair(i, end);
        i = end;
    }

    QList<Insertion> out;
    const Nesting nesting(outer, pieces, Kind::Space, Kind::Space);
    write(out, outer, nesting.spans(), false, QTextCharFormat());
    QList<int> around(outer.size(), 0);  // el énfasis que ya lleva cada pieza por fuera
    for (const Span &s : nesting.spans())
        for (qsizetype i = s.from; i < s.to; ++i)
            around[i] |= s.style;
    for (qsizetype i = 0; i < outer.size(); ++i) {
        if (outer.at(i).link < 0)
            continue;
        const int covered = around.at(i);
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
        QTextCharFormat format = withoutEmphasis(c.charFormat());
        if (format.boolProperty(mdsupsub::SupSubProperty)) {
            // Empieza por un superíndice, y las marcas se escribirían como parte de él.
            format.clearProperty(mdsupsub::SupSubProperty);
            format.clearProperty(QTextFormat::TextVerticalAlignment);
        }
        write(out, inner, Nesting(inner, pieces, Kind::Punctuation, Kind::Punctuation).spans(), true,
              format);
    }
    return out;
}

}  // namespace

Flanking flanking(const QString &text, qsizetype start, qsizetype end)
{
    const auto isSpace = [](char32_t c) { return c == 0 || QChar::isSpace(c); };
    const auto isPunct = [](char32_t c) { return kindOf(c) == Kind::Punctuation; };
    const char32_t before = characterBefore(text, start);
    const char32_t after = characterAt(text, end);
    Flanking sides;
    sides.afterPunctuation = isPunct(before) && before != 0;
    sides.beforePunctuation = isPunct(after) && after != 0;
    sides.left = !isSpace(after)
                 && (!sides.beforePunctuation || isSpace(before) || sides.afterPunctuation);
    sides.right = !isSpace(before)
                  && (!sides.afterPunctuation || isSpace(after) || sides.beforePunctuation);
    return sides;
}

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

QTextCharFormat importedStyle(const QTextCharFormat &format, const QTextBlock &block)
{
    QTextCharFormat out;
    const bool heading = block.blockFormat().headingLevel() > 0;
    const bool structural = isStructurallyBold(block);
    // En un encabezado la del autor no lleva el ajuste de tamaño; en una cabecera de tabla va anotada.
    if (format.fontWeight() >= QFont::DemiBold
        && (!structural || format.boolProperty(ExplicitBoldProperty)
            || (heading && isImportedBoldRun(format)))) {
        out.setFontWeight(QFont::Bold);
        if (structural)
            out.setProperty(ExplicitBoldProperty, true);
    }
    if (format.fontItalic())
        out.setFontItalic(true);
    if (format.fontStrikeOut())
        out.setFontStrikeOut(true);
    if (format.fontUnderline() && !format.isAnchor())
        out.setFontUnderline(true);
    return out;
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

// Una tira de `*` o de `_`: cuántos le quedan, y desde dónde.
struct Delimiter {
    QChar sign;
    qsizetype start = 0;
    qsizetype length = 0;
    qsizetype original = 0;
    bool opens = false;
    bool closes = false;
};

// Dos marcas que se emparejan: dónde empieza cada una, y si son de uno o de dos signos.
struct Pair {
    QChar sign;
    qsizetype open = 0;
    qsizetype close = 0;
    qsizetype length = 0;
};

// Las marcas que se emparejan entre `from` y `to`, con las reglas de CommonMark. Los `holes`, unos
// enlaces que hay entre medias, son para ellas un signo de puntuación.
QList<Pair> pairsIn(const QString &text, qsizetype from, qsizetype to, const QList<mdlinkscan::Link> &holes)
{
    QList<Pair> pairs;
    QList<Delimiter> delimiters;
    const auto pair = [&] {
        for (qsizetype c = 0; c < delimiters.size(); ++c) {
            Delimiter &closer = delimiters[c];
            while (closer.closes && closer.length > 0) {
                qsizetype o = c - 1;
                for (; o >= 0; --o) {
                    const Delimiter &opener = delimiters.at(o);
                    if (opener.sign != closer.sign || !opener.opens || opener.length == 0)
                        continue;
                    // La regla del tres: `**a*b**` no se cierra en el asterisco de en medio.
                    if ((opener.closes || closer.opens) && (opener.original + closer.original) % 3 == 0
                        && (opener.original % 3 != 0 || closer.original % 3 != 0))
                        continue;
                    break;
                }
                if (o < 0)
                    break;
                Delimiter &opener = delimiters[o];
                const qsizetype used = opener.length >= 2 && closer.length >= 2 ? 2 : 1;
                pairs << Pair{closer.sign, opener.start + opener.length - used, closer.start, used};
                opener.length -= used;
                closer.length -= used;
                closer.start += used;
                for (qsizetype i = o + 1; i < c; ++i)
                    delimiters[i].length = 0;  // lo de en medio ya no se empareja
            }
        }
        delimiters.clear();
    };
    qsizetype hole = 0;
    for (qsizetype i = from; i < to;) {
        if (hole < holes.size() && holes.at(hole).start == i) {
            i = holes.at(hole++).end;
            continue;
        }
        const QChar c = text.at(i);
        if (c == QChar(0))
            pair();
        if (c == QLatin1Char('\\') && i + 1 < to && mdlinkscan::isAsciiPunct(text.at(i + 1))) {
            i += 2;
            continue;
        }
        qsizetype end = i + 1;
        if (c == QLatin1Char('*') || c == QLatin1Char('_')) {
            while (end < to && text.at(end) == c)
                ++end;
            const Flanking sides = flanking(text, i, end);
            const bool word = c == QLatin1Char('_');  // estos no valen dentro de una palabra
            Delimiter d{c, i, end - i, end - i, sides.left, sides.right};
            if (word) {
                d.opens = sides.left && (!sides.right || sides.afterPunctuation);
                d.closes = sides.right && (!sides.left || sides.beforePunctuation);
            }
            delimiters << d;
        }
        i = end;
    }
    pair();
    return pairs;
}

// Un signo que viaja disfrazado es para Qt una letra, y unas marcas pegadas a él dejarían de valer (o
// valdrían sin deber). Entre los dos va un punto: para la norma, lo que hay al lado de las marcas es el
// `;` o el `&` de la entidad, aunque esta sea un espacio.
QString separatedFromSigns(const QString &markdown)
{
    if (!markdown.contains(mdsigns::kSign))
        return markdown;
    const QString mask = mdlinkscan::masked(markdown);
    const auto isRun = [](QChar c) { return isMark(c); };
    QString out;
    qsizetype last = 0;
    for (auto at = std::find_if(mask.cbegin(), mask.cend(), isRun); at != mask.cend();) {
        const auto end = std::find_if_not(at, mask.cend(), isRun);
        const qsizetype from = at - mask.cbegin();
        const qsizetype to = end - mask.cbegin();
        out += QStringView{markdown}.mid(last, from - last);
        if (from > 1 && mask.at(from - 2) == mdsigns::kSign
            && QStringView{mask}.mid(from - 2, 2) != mdsigns::kLikeLetter)
            out += mdsigns::kStrongAfter;
        out += QStringView{markdown}.mid(from, to - from);
        if (to + 1 < mask.size() && mask.at(to) == mdsigns::kSign
            && QStringView{mask}.mid(to, 2) != mdsigns::kLikeLetter)
            out += mdsigns::kStrongBefore;
        last = to;
        at = std::find_if(end, mask.cend(), isRun);
    }
    return out + markdown.mid(last);
}

// ¿Dónde están las cabeceras de las tablas?
QList<mdcodespan::Range> tableHeaders(const QString &markdown)
{
    QList<mdcodespan::Range> out;
    if (!markdown.contains(QLatin1Char('|')))
        return out;
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    const QList<int> columns = mdtablescan::columns(lines);
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (columns.at(i) > 0 && (i == 0 || columns.at(i - 1) == 0))
            out << mdcodespan::Range{start, start + lines.at(i).size()};
        start += lines.at(i).size() + 1;
    }
    return out;
}

// Lo que Qt no sabe de las marcas de énfasis. `__a__` es negrita, y lo subraya: al guardarlo sería la cursiva de `_a_`.
// Y un enlace siempre está subrayado, así que al que va entre `_` no se le nota, ni a lo de dentro.
// La cabecera de una tabla está entera en negrita, y la que sea del autor no se distinguiría.
QString protectMarks(const QString &markdown)
{
    const QList<mdcodespan::Range> headers =
        markdown.contains(QLatin1String("**")) ? tableHeaders(markdown) : QList<mdcodespan::Range>();
    if (!markdown.contains(QLatin1Char('_')) && headers.isEmpty())
        return markdown;
    const auto inHeader = [&headers](qsizetype at) {
        return std::any_of(headers.cbegin(), headers.cend(), [at](const mdcodespan::Range &range) {
            return range.start <= at && at < range.end;
        });
    };
    struct Edit {
        qsizetype at;
        qsizetype length;
        QString text;
    };
    QList<Edit> edits;
    QString mask = mdlinkscan::masked(markdown);
    // Una definición no es texto: su rótulo tiene que seguir igual que donde se usa.
    const QList<mdlinkscan::Definition> definitions = mdlinkscan::definitions(markdown);
    for (const mdlinkscan::Definition &d : definitions)
        std::fill(mask.begin() + d.start, mask.begin() + d.end, QChar(0));
    const QList<mdlinkscan::Link> links = mdlinkscan::links(markdown);
    // Las direcciones y los correos que son su propio texto.
    static const QRegularExpression addressRe(QStringLiteral(
        "<[A-Za-z][A-Za-z0-9+.-]*:[^\\s<>\\x{0}]*>|<?(?<![A-Za-z0-9.%+-])[A-Za-z0-9][\\w.%+-]*@[A-Za-z0-9-]+(?:\\.[A-Za-z0-9-]+)+>?"));
    QList<mdlinkscan::Address> addresses;
    for (const QRegularExpressionMatch &m : addressRe.globalMatch(mask)) {
        const qsizetype at = m.capturedStart();
        if (std::none_of(links.cbegin(), links.cend(), [at](const mdlinkscan::Link &link) {
                return link.start <= at && at < link.end;
            }))
            addresses << mdlinkscan::Address{at, m.capturedEnd()};
    }
    QSet<qsizetype> bracketed;  // los que necesitan unos `<>`, que se ponen una vez aunque lo pidan dos marcas
    // El texto de cada enlace es un mundo aparte; el -1 es todo lo demás.
    for (qsizetype scope = -1; scope < links.size(); ++scope) {
        if (scope >= 0 && links.at(scope).image)
            continue;
        const qsizetype from = scope < 0 ? 0 : links.at(scope).textStart;
        const qsizetype to = scope < 0 ? mask.size() : links.at(scope).textEnd;
        QList<mdlinkscan::Link> inside;
        for (qsizetype i = scope + 1; i < links.size() && links.at(i).start < to; ++i)
            if (links.at(i).parent == scope)
                inside << links.at(i);
        const QList<Pair> pairs = pairsIn(mask, from, to, inside);
        const qsizetype before = edits.size();
        for (const Pair &pair : pairs) {
            if (pair.sign != QLatin1Char('_') && !(pair.length == 2 && inHeader(pair.open)))
                continue;
            if (pair.length == 2) {
                // Un correo suelto pegado a una señal dejaría de serlo.
                for (const mdlinkscan::Address &address : std::as_const(addresses))
                    if (address.start == pair.open + 2 || address.end == pair.close)
                        bracketed << address.start;
                // Junto a la letra de la señal, un `_` no valdría.
                const bool stars = pair.sign == QLatin1Char('*');
                const bool glued = stars && pair.open > 0 && mask.at(pair.open - 1) == QLatin1Char('_');
                const bool after = stars && pair.close + 2 < mask.size()
                                   && mask.at(pair.close + 2) == QLatin1Char('_');
                edits << Edit{pair.open, 2,
                              (glued ? mdsigns::kStrongBefore : QString()) + mdsigns::kStrongStart}
                      << Edit{pair.close, 2,
                              mdsigns::kStrongEnd + (after ? mdsigns::kStrongAfter : QString())};
            } else if (scope >= 0) {
                edits << Edit{pair.open + 1, 0, mdsigns::kUnderlineStart}
                      << Edit{pair.close, 0, mdsigns::kUnderlineEnd};
            } else {
                for (const mdlinkscan::Link &link : std::as_const(inside))
                    if (!link.image && pair.open < link.start && link.end <= pair.close)
                        edits << Edit{link.start, 0, mdsigns::kUnderlined};
                for (const mdlinkscan::Address &address : std::as_const(addresses)) {
                    if (address.start < pair.open || address.start > pair.close)
                        continue;
                    edits << Edit{address.start, 0, mdsigns::kUnderlined};
                    bracketed << address.start;
                }
            }
        }
        // Si cambia un texto que es su propio rótulo (`[_a_]`), el rótulo se dice aparte.
        if (scope >= 0 && edits.size() > before) {
            using Form = mdlinkscan::Link::Form;
            const mdlinkscan::Link &link = links.at(scope);
            const QString label = QLatin1Char('[') + mdlinkscan::singleLine(link.label) + QLatin1Char(']');
            if (link.form == Form::Collapsed)
                edits << Edit{link.textEnd + 1, link.end - link.textEnd - 1, label};
            else if (link.form == Form::Shortcut)
                edits << Edit{link.end, 0, label};
        }
    }
    // El `>`, antes que lo que siga a la dirección; y el `<`, pegado a ella.
    for (const mdlinkscan::Address &address : std::as_const(addresses))
        if (bracketed.contains(address.start) && mask.at(address.start) != QLatin1Char('<')) {
            edits.prepend(Edit{address.end, 0, QStringLiteral(">")});
            edits << Edit{address.start, 0, QStringLiteral("<")};
        }
    // Lo que se pone delante de un signo, antes que lo que lo sustituye.
    std::stable_sort(edits.begin(), edits.end(), [](const Edit &a, const Edit &b) {
        return a.at != b.at ? a.at < b.at : a.length == 0 && b.length > 0;
    });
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

}  // namespace

QString protect(const QString &source)
{
    const QString markdown = protectMarks(separatedFromSigns(source));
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

void renderStrong(QTextDocument *doc)
{
    if (!doc)
        return;
    QTextCursor c(doc);
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        if (!text.contains(mdsigns::kSign))
            continue;
        QTextCharFormat bold;
        bold.setFontWeight(QFont::Bold);
        if (isStructurallyBold(b))
            bold.setProperty(ExplicitBoldProperty, true);
        QList<QPair<qsizetype, qsizetype>> marks;  // dónde está cada una, y cuánto ocupa
        QList<qsizetype> open;
        for (qsizetype i = 0; i < text.size(); ++i) {
            const QStringView rest = QStringView{text}.mid(i);
            if (rest.startsWith(mdsigns::kStrongStart)) {
                open << i;
                marks << qMakePair(i, mdsigns::kStrongStart.size());
            } else if (rest.startsWith(mdsigns::kStrongEnd)) {
                marks << qMakePair(i, mdsigns::kStrongEnd.size());
                if (open.isEmpty())
                    continue;
                c.setPosition(b.position() + int(open.takeLast()));
                c.setPosition(b.position() + int(i), QTextCursor::KeepAnchor);
                c.mergeCharFormat(bold);
            } else if (rest.startsWith(mdsigns::kStrongBefore) || rest.startsWith(mdsigns::kStrongAfter)) {
                marks << qMakePair(i, mdsigns::kStrongBefore.size());
            }
        }
        for (auto mark = marks.crbegin(); mark != marks.crend(); ++mark) {
            c.setPosition(b.position() + int(mark->first));
            c.setPosition(b.position() + int(mark->first + mark->second), QTextCursor::KeepAnchor);
            c.removeSelectedText();
        }
    }
}

// Un enlace pegado a un `_…_` y que no está dentro (`_a_[b](c)`): se anota, porque con los dos subrayados no
// se vería la diferencia. Los de dentro ya llevan su señal.
static void setLinksApart(QTextDocument *doc)
{
    QList<QPair<int, int>> links;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        bool underlined = false;  // ¿lo está lo último que no es un enlace?
        qsizetype first = links.size();  // los que van detrás de eso
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const QTextCharFormat format = fragment.charFormat();
            if (format.isAnchor() && !format.anchorHref().isEmpty()) {
                if (!format.hasProperty(StyleProperty))
                    links << qMakePair(fragment.position(), fragment.position() + fragment.length());
                continue;
            }
            const bool before = underlined;
            underlined = styleOf(format, false) & Underline;
            if (!before && !underlined)
                links.resize(first);
            first = links.size();
        }
        if (!underlined)
            links.resize(first);
    }
    QTextCharFormat apart;
    apart.setProperty(StyleProperty, 0);
    QTextCursor c(doc);
    for (const QPair<int, int> &link : std::as_const(links)) {
        c.setPosition(link.first);
        c.setPosition(link.second, QTextCursor::KeepAnchor);
        c.mergeCharFormat(apart);
    }
}

void render(QTextDocument *doc)
{
    if (!doc)
        return;
    struct Mark {
        int start = 0;  // con el punto de delante
        int code = 0;   // dónde empieza el código
        int end = 0;    // y dónde acaba, si hay que darle formato
        QTextCharFormat change;
    };
    QTextCursor c(doc);
    c.beginEditBlock();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        if (!text.contains(mdsentinel::kCodeOpen))
            continue;
        QList<Mark> marks;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            const int from = fragment.position() - b.position();
            const QTextCharFormat format = fragment.charFormat();
            if (!marks.isEmpty() && marks.last().code == fragment.position()
                && format.fontFixedPitch())
                marks.last().end = fragment.position() + fragment.length();
            for (qsizetype at = text.indexOf(mdsentinel::kCodeOpen, from);
                 at >= 0 && at < from + fragment.length();
                 at = text.indexOf(mdsentinel::kCodeOpen, at + 1)) {
                Mark mark;
                mark.code = b.position() + int(at) + 1;
                mark.start = mark.code - (at > 0 && text.at(at - 1) == QChar(0xB7) ? 2 : 1);
                // La negrita de un encabezado que no viene de unos `**` no es del código.
                const int style = format.fontFixedPitch()
                                      ? 0
                                      : styleOf(format, false)
                                            & ~(isImportedBoldRun(format) ? 0 : Bold);
                if (style & Bold)
                    mark.change.setFontWeight(QFont::Bold);
                if (style & Italic)
                    mark.change.setFontItalic(true);
                if (style & Strike)
                    mark.change.setFontStrikeOut(true);
                if (style & Underline)
                    mark.change.setFontUnderline(true);
                marks << mark;
            }
        }
        for (auto mark = marks.crbegin(); mark != marks.crend(); ++mark) {
            if (mark->end > 0 && !mark->change.isEmpty()) {
                c.setPosition(mark->code);
                c.setPosition(mark->end, QTextCursor::KeepAnchor);
                c.mergeCharFormat(mark->change);
            }
            c.setPosition(mark->start);
            c.setPosition(mark->code, QTextCursor::KeepAnchor);
            c.removeSelectedText();
        }
    }
    setLinksApart(doc);
    c.endEditBlock();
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
            if ((!isTextFragment(cf) && !cf.isImageFormat()) || !isImportedBoldRun(cf))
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

void replaceWithSentinels(QTextDocument *clone, const QStringList &pieces)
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
            marks = marksFor(b, pieces);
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
