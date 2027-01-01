/// \file
/// \brief Implementación del super/subíndice de texto `^x^` / `~x~`.

#include "supsub.h"

#include <algorithm>
#include <utility>

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include "codespanfix.h"
#include "emphasis.h"
#include "linkscan.h"
#include "linktargets.h"
#include "literalescapes.h"
#include "mathblocks.h"  // mdmath::IsMathProperty (no aplicar sobre fórmulas)
#include "sentinels.h"

namespace mdsupsub {
namespace {

using mdsentinel::kSubClose;
using mdsentinel::kSubOpen;
using mdsentinel::kSupClose;
using mdsentinel::kSupOpen;

// Formato de carácter de la posición `pos` del documento (mirando su fragmento),
// para saber si el tramo cae en código en línea o en una fórmula.
QTextCharFormat formatAt(const QTextDocument *doc, int pos)
{
    // Sin recorrer el párrafo: uno largo con muchos costaría un tiempo cuadrático.
    QTextCursor c(const_cast<QTextDocument *>(doc));
    c.setPosition(pos + 1);  // el formato es el del carácter de antes
    return c.charFormat();
}

// ¿Hay algo escrito con barra entre esas dos posiciones?
bool hasLiteral(const QTextDocument *doc, int from, int to)
{
    for (int i = from; i < to; ++i)
        if (formatAt(doc, i).boolProperty(mdescape::LiteralMarkerProperty))
            return true;
    return false;
}

// ¿Está todo ese tramo en un mismo enlace, o todo fuera?
bool isOneLink(const QTextDocument *doc, int from, int to)
{
    const QTextCharFormat link = mdlink::linkOnly(formatAt(doc, from));
    for (int i = from + 1; i < to; ++i)
        if (mdlink::linkOnly(formatAt(doc, i)) != link)
            return false;
    return true;
}

const QRegularExpression &marksRe()
{
    // Superíndice `^x^`: interior no vacío, sin espacios ni `^`. Subíndice `~x~`: una sola
    // `~` (ni antes ni después), interior sin espacios ni `~`. En una sola pasada: un texto
    // no puede ir a la vez arriba y abajo, así que en `~x^2^~` manda el de fuera y las
    // marcas de dentro son texto. Con dos pasadas se anidaban, y al quitarlas con las
    // posiciones ya movidas se borraban letras del texto de al lado, más en cada guardado.
    // El `^` de una nota al pie (`[^1]`) no abre ni cierra ninguno.
    static const QRegularExpression re(
        QStringLiteral("(?<!\\\\)(?!(?:(?<=\\[)|(?<=\\[[\\x{FDEA}]\\x{B7}))\\^[^\\^\\s\\]]+\\])\\^([^\\^\\s]+)"
                       "(?<!\\\\)(?!(?:(?<=\\[)|(?<=\\[[\\x{FDEA}]\\x{B7}))\\^[^\\^\\s\\]]+\\])\\^|(?<![~\\\\])~([^~\\s]+)(?<!\\\\)~(?!~)"));
    return re;
}

// Aplica las marcas de super/subíndice a un tramo de TEXTO (nunca código).
QString applyMarks(const QString &s)
{
    static const QRegularExpression tildeRe(QStringLiteral("(?<!\\\\)~"));
    QString out;
    qsizetype last = 0;
    QRegularExpressionMatchIterator it = marksRe().globalMatch(s);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const bool sup = m.hasCaptured(1);
        out += QStringView{s}.mid(last, m.capturedStart() - last);
        out += sup ? kSupOpen : kSubOpen;
        // Una `~` de dentro es texto, pero el lector la tomaría por un tachado.
        out += m.captured(sup ? 1 : 2).replace(tildeRe, QStringLiteral("\\~"));
        out += sup ? kSupClose : kSubClose;
        last = m.capturedEnd();
    }
    out += QStringView{s}.mid(last);
    return out;
}

// Una o dos `~` que no se emparejan según las reglas de GitHub, pero que Qt emparejaría igual: en
// `(~35 FPS) b (~35 FPS)` tachaba lo de en medio. Van con su barra.
QString withoutLooseTildes(const QString &markdown)
{
    if (markdown.count(QLatin1Char('~')) < 2)
        return markdown;
    const QString mask = mdlinkscan::masked(markdown);
    QString out = markdown;
    QList<QPair<int, int>> labels;
    for (const mdlinkscan::Link &link : mdlinkscan::links(markdown))
        if (!link.image)
            labels << qMakePair(int(link.textStart), int(link.textEnd - link.textStart));
    const QList<Tildes> runs = tildesIn(mask, labels);
    for (auto run = runs.crbegin(); run != runs.crend(); ++run) {
        if (run->paired || !run->risky)
            continue;
        out.replace(run->start, run->end - run->start,
                    QStringLiteral("\\~").repeated(run->end - run->start));
    }
    return out;
}

}  // namespace

QList<Tildes> tildesIn(const QString &text, const QList<QPair<int, int>> &links)
{
    QList<Tildes> runs;
    QList<qsizetype> open;  // las que podrían abrir
    QList<qsizetype> outside;  // las de antes del enlace en el que se está
    qsizetype inside = -1;     // dónde acaba ese enlace
    auto link = links.cbegin();
    bool lax = false;       // ¿hay en el párrafo alguna que para Qt abra?
    qsizetype first = 0;    // la primera del párrafo
    const auto endParagraph = [&] {
        // Sin otra con la que Qt la empareje, no molesta.
        for (qsizetype i = first; i < runs.size(); ++i)
            runs[i].risky = lax && runs.size() - first > 1;
        first = runs.size();
        open.clear();
        outside.clear();
        lax = false;
    };
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (inside >= 0 && i >= inside) {
            open = std::exchange(outside, {});
            inside = -1;
        }
        while (link != links.cend() && link->first + link->second <= i)
            ++link;
        if (inside < 0 && link != links.cend() && link->first <= i) {
            outside = std::exchange(open, {});
            inside = link->first + link->second;
        }
        const QChar c = text.at(i);
        if (c == QChar(0)) {
            endParagraph();
        } else if (c == QLatin1Char('\\')) {
            ++i;
        } else if (c == QLatin1Char('~')) {
            qsizetype end = i + 1;
            while (end < text.size() && text.at(end) == c)
                ++end;
            const mdemphasis::Flanking sides = mdemphasis::flanking(text, i, end);
            if (end - i <= 2) {
                Tildes run{i, end};
                if (sides.right) {
                    for (qsizetype o = open.size() - 1; o >= 0; --o) {
                        Tildes &opener = runs[open.at(o)];
                        if (opener.end - opener.start != end - i)
                            continue;
                        run.paired = opener.paired = true;
                        open.resize(o);
                        break;
                    }
                }
                lax = lax || (end < text.size() && !text.at(end).isSpace());
                runs << run;
                if (sides.left && !run.paired)
                    open << runs.size() - 1;
            }
            i = end - 1;
        }
    }
    endParagraph();
    return runs;
}

QList<Word> wordsIn(const QString &text)
{
    // Los mismos que separan al leer: un espacio duro puede ir dentro.
    const auto isSpace = [](QChar c) {
        return c == QLatin1Char(' ') || (c >= QLatin1Char('\t') && c <= QLatin1Char('\r'))
               || c == QChar::LineSeparator;
    };
    QList<Word> words;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const bool space = isSpace(text.at(i));
        if (words.isEmpty() || words.last().space != space)
            words << Word{i, 0, space};
        ++words.last().length;
    }
    return words;
}

QList<qsizetype> marksIn(const QString &text)
{
    QList<qsizetype> found;
    QRegularExpressionMatchIterator it = marksRe().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        found << m.capturedStart() << m.capturedEnd() - 1;
    }
    return found;
}

QString protect(const QString &markdown)
{
    // Aplica el super/subíndice SOLO fuera de código: bloques vallados (``` … ```) y
    // tramos de código en línea (`…`, ``…``) se copian tal cual. Las fórmulas ya
    // vienen envueltas en código en línea por mdmath::protectMath (que corre antes en
    // el pipeline de mdrender), así que esto también las respeta: si no, un `^…^`
    // podría emparejarse a través de la fórmula (p. ej. en `\pi^2}{GM}\,a^3`, el `^`
    // de `\pi` con el de `a`) y corromper su TeX.
    QString out;
    qsizetype last = 0;
    const auto texts = mdcodespan::outsideCode(markdown);
    for (const mdcodespan::Range &text : texts) {
        out += QStringView{markdown}.mid(last, text.start - last);
        out += applyMarks(markdown.mid(text.start, text.end - text.start));
        last = text.end;
    }
    out += QStringView{markdown}.mid(last);
    return withoutLooseTildes(out);
}

void renderInDocument(QTextDocument *doc)
{
    if (!doc)
        return;

    struct Hit
    {
        int start;
        int length;
        QString inner;
        bool sup;
    };
    QList<Hit> hits;
    const QString text = doc->toRawText();  // `toPlainText` cambia los espacios duros
    const auto scan = [&](const QRegularExpression &re, bool sup) {
        QRegularExpressionMatchIterator it = re.globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            hits.append({int(m.capturedStart()), int(m.capturedLength()), m.captured(1), sup});
        }
    };
    static const QRegularExpression supRe(QStringLiteral("[\\x{FDD2}]([^\\x{FDD3}]*)[\\x{FDD3}]"));
    static const QRegularExpression subRe(QStringLiteral("[\\x{FDD4}]([^\\x{FDD5}]*)[\\x{FDD5}]"));
    scan(supRe, true);
    scan(subRe, false);

    // De atrás hacia delante: cada reemplazo no invalida las posiciones anteriores.
    std::sort(hits.begin(), hits.end(), [](const Hit &a, const Hit &b) { return a.start > b.start; });

    for (const Hit &h : hits) {
        QTextCursor c(doc);
        c.setPosition(h.start);
        c.setPosition(h.start + h.length, QTextCursor::KeepAnchor);
        // En código (bloque o span) o dentro de una fórmula: NO aplicar formato;
        // restaurar el texto literal `^x^`/`~x~` (así el código se ve intacto y
        // el round-trip lo conserva).
        const bool inCodeBlock =
            doc->findBlock(h.start).blockFormat().hasProperty(QTextFormat::BlockCodeFence);
        const QTextCharFormat inner = formatAt(doc, h.start + 1);  // formato del interior
        const bool inCodeOrMath =
            inCodeBlock || inner.fontFixedPitch() || inner.boolProperty(mdmath::IsMathProperty);
        if (inCodeOrMath) {
            const QChar mark = h.sup ? QLatin1Char('^') : QLatin1Char('~');
            c.insertText(QString(mark) + h.inner + QString(mark));
            continue;
        }
        if (h.inner.contains(QChar::ObjectReplacementCharacter)
            || !isOneLink(doc, h.start + 1, h.start + h.length - 1)) {
            // Una imagen o un enlace sin texto no van aquí, y lo de al lado heredaría su formato. Ni algo
            // que solo en parte sea un enlace: lo sería todo.
            for (const int at : {h.start + h.length - 1, h.start}) {
                c.setPosition(at);
                c.setPosition(at + 1, QTextCursor::KeepAnchor);
                const QTextCharFormat format = c.charFormat();
                c.insertText(QString(h.sup ? QLatin1Char('^') : QLatin1Char('~')), format);
            }
            continue;
        }
        QTextCharFormat fmt = inner;  // con la negrita o la cursiva en las que esté
        fmt.setVerticalAlignment(h.sup ? QTextCharFormat::AlignSuperScript
                                       : QTextCharFormat::AlignSubScript);
        fmt.setProperty(SupSubProperty, true);
        // Lo escrito con barra (`^\[a]^`) lo estaba letra a letra, no todo.
        QTextCharFormat literal;
        literal.setProperty(mdescape::LiteralMarkerProperty, true);
        QList<int> escaped;
        if (fmt.hasProperty(mdescape::LiteralMarkerProperty) || hasLiteral(doc, h.start + 1, h.start + h.length - 1))
            for (int i = 1; i < h.length - 1; ++i)
                if (formatAt(doc, h.start + i).boolProperty(mdescape::LiteralMarkerProperty))
                    escaped << h.start + i - 1;
        fmt.clearProperty(mdescape::LiteralMarkerProperty);
        c.insertText(h.inner, fmt);
        for (const int at : std::as_const(escaped)) {
            c.setPosition(at);
            c.setPosition(at + 1, QTextCursor::KeepAnchor);
            c.mergeCharFormat(literal);
        }
    }
}

void dropUnreadable(QTextDocument *doc, const QStringList &pieces)
{
    if (!doc)
        return;
    // 1: el número del trozo de `pieces`, si lo es
    static const QRegularExpression pieceRe(QStringLiteral(
        "[\\x{FDE8}](?:h([0-9]+)|[0-9]+)[\\x{FDE9}]|[\\x{FDD7}][^\\x{FDD8}]*[\\x{FDD8}]|\\[\\^[^\\^\\s\\]]+\\]:?"));
    static const QRegularExpression imageOrSpaceRe(QStringLiteral("\\s|^!?\\["));
    QList<QPair<int, int>> found;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        QList<QPair<int, int>> raised;
        for (auto it = b.begin(); !it.atEnd(); ++it)
            if (it.fragment().charFormat().boolProperty(SupSubProperty))
                raised << qMakePair(it.fragment().position(), it.fragment().position() + it.fragment().length());
        if (raised.isEmpty())
            continue;
        // En el texto entero: el rótulo de una nota puede estar elevado solo en parte.
        qsizetype next = 0;
        QRegularExpressionMatchIterator matches = pieceRe.globalMatch(b.text());
        while (matches.hasNext()) {
            const QRegularExpressionMatch m = matches.next();
            if (m.hasCaptured(1) && !pieces.value(m.capturedView(1).toInt()).contains(imageOrSpaceRe))
                continue;
            const int start = b.position() + int(m.capturedStart());
            const int end = b.position() + int(m.capturedEnd());
            while (next < raised.size() && raised.at(next).second <= start)
                ++next;
            for (qsizetype i = next; i < raised.size() && raised.at(i).first < end; ++i)
                found << qMakePair(qMax(start, raised.at(i).first), qMin(end, raised.at(i).second));
        }
    }
    QTextCharFormat plain;
    plain.setVerticalAlignment(QTextCharFormat::AlignNormal);
    plain.setProperty(SupSubProperty, false);
    QTextCursor c(doc);
    c.beginEditBlock();
    for (const auto &range : std::as_const(found)) {
        c.setPosition(range.first);
        c.setPosition(range.second, QTextCursor::KeepAnchor);
        c.mergeCharFormat(plain);
    }
    c.endEditBlock();
}

void replaceWithSentinels(QTextDocument *doc)
{
    if (!doc)
        return;
    struct Run
    {
        int start;
        int end;
        QString text;
        bool sup;
        QTextCharFormat link;
        bool whole;  // ¿ocupa todo el enlace en el que está?
    };
    static const QRegularExpression spaceRe(QStringLiteral("\\s"));
    QList<Run> runs;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        QTextFragment previous;
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment f = it.fragment();
            const QTextFragment before = std::exchange(previous, f);
            if (!f.isValid() || !f.charFormat().boolProperty(SupSubProperty))
                continue;
            const bool sup =
                f.charFormat().verticalAlignment() == QTextCharFormat::AlignSuperScript;
            const QTextCharFormat link = mdlink::linkOnly(f.charFormat());
            const auto sameLink = [&](const QTextFragment &other) {
                return other.isValid() && mdlink::linkOnly(other.charFormat()) == link;
            };
            auto next = it;
            ++next;
            // Pegado a otro subíndice van por dentro: las dos `~` juntas serían un tachado.
            const auto isSub = [](const QTextFragment &other) {
                return other.isValid() && other.charFormat().boolProperty(SupSubProperty)
                       && other.charFormat().verticalAlignment() != QTextCharFormat::AlignSuperScript;
            };
            const bool glued = !sup && (isSub(before) || (next != b.end() && isSub(next.fragment())));
            const bool whole = link.isAnchor() && !glued && !sameLink(before)
                               && !(next != b.end() && sameLink(next.fragment()))
                               && !link.anchorHref().contains(spaceRe) && link.toolTip().isEmpty();
            runs.append({f.position(), f.position() + f.length(), f.text(), sup, link, whole});
        }
    }
    std::sort(runs.begin(), runs.end(), [](const Run &a, const Run &b) { return a.start > b.start; });
    QTextCursor c(doc);
    c.beginEditBlock();  // si no, Qt vuelve a maquetar el párrafo con cada uno
    for (const Run &r : runs) {
        c.setPosition(r.start);
        c.setPosition(r.end, QTextCursor::KeepAnchor);
        const QList<Word> words = wordsIn(r.text);
        const QChar open = r.sup ? kSupOpen : kSubOpen;
        const QChar close = r.sup ? kSupClose : kSubClose;
        // Sin más formato que el del enlace: los centinelas no deben quedar en un span que Qt escape.
        const QTextCharFormat around = r.whole && words.size() == 1 ? QTextCharFormat() : r.link;
        for (const Word &word : words) {
            if (!word.space)
                c.insertText(QString(open), around);
            c.insertText(r.text.mid(word.start, word.length), r.link);
            if (!word.space)
                c.insertText(QString(close), around);
        }
    }
    c.endEditBlock();
}

QString restoreFromSentinels(const QString &markdown)
{
    QString out = markdown;
    out.replace(kSupOpen, QLatin1Char('^'));
    out.replace(kSupClose, QLatin1Char('^'));
    out.replace(kSubOpen, QLatin1Char('~'));
    out.replace(kSubClose, QLatin1Char('~'));
    return out;
}

}  // namespace mdsupsub
