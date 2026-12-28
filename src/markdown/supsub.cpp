/// \file
/// \brief Implementación del super/subíndice de texto `^x^` / `~x~`.

#include "supsub.h"

#include <algorithm>

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include "codespanfix.h"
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
    const QTextBlock b = doc->findBlock(pos);
    for (auto it = b.begin(); it != b.end(); ++it) {
        const QTextFragment f = it.fragment();
        if (f.isValid() && f.position() <= pos && pos < f.position() + f.length())
            return f.charFormat();
    }
    return {};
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
        QStringLiteral("(?<!\\\\)(?!(?<=\\[)\\^[^\\^\\s\\]]+\\])\\^([^\\^\\s]+)"
                       "(?<!\\\\)(?!(?<=\\[)\\^[^\\^\\s\\]]+\\])\\^|(?<![~\\\\])~([^~\\s]+)(?<!\\\\)~(?!~)"));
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

}  // namespace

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
    return out;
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
    const QString text = doc->toPlainText();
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
        QTextCharFormat fmt = inner;  // con la negrita o la cursiva en las que esté
        fmt.setVerticalAlignment(h.sup ? QTextCharFormat::AlignSuperScript
                                       : QTextCharFormat::AlignSubScript);
        fmt.setProperty(SupSubProperty, true);
        c.insertText(h.inner, fmt);
    }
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
    };
    QList<Run> runs;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment f = it.fragment();
            if (!f.isValid() || !f.charFormat().boolProperty(SupSubProperty))
                continue;
            const bool sup =
                f.charFormat().verticalAlignment() == QTextCharFormat::AlignSuperScript;
            runs.append({f.position(), f.position() + f.length(), f.text(), sup});
        }
    }
    std::sort(runs.begin(), runs.end(), [](const Run &a, const Run &b) { return a.start > b.start; });
    for (const Run &r : runs) {
        QTextCursor c(doc);
        c.setPosition(r.start);
        c.setPosition(r.end, QTextCursor::KeepAnchor);
        const QChar open = r.sup ? kSupOpen : kSubOpen;
        const QChar close = r.sup ? kSupClose : kSubClose;
        // Texto plano: los centinelas no deben quedar dentro de un span que Qt escape.
        c.insertText(QString(open) + r.text + QString(close), QTextCharFormat());
    }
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
