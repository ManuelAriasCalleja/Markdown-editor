/// \file
/// \brief Implementación de mdmath: scanning del Markdown e integración de fórmulas con el QTextDocument.

#include "mathblocks.h"
#include "mathlayout.h"  // needsTwoDLayout
#include "emphasis.h"
#include "sentinels.h"
#include "tablescan.h"

#include <QChar>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include <algorithm>
#include <atomic>

namespace mdmath {

namespace {

// ¿La línea es una valla de bloque de código ``` o ~~~ (al menos tres seguidas
// al inicio, opcionalmente con espacios)?
bool isFenceLine(const QString &line)
{
    const QString s = line.trimmed();
    if (s.size() < 3)
        return false;
    const QChar c = s.at(0);
    if (c != QLatin1Char('`') && c != QLatin1Char('~'))
        return false;
    int n = 0;
    while (n < s.size() && s.at(n) == c)
        ++n;
    return n >= 3;
}

// Devuelve los rangos [a,b) de una línea ocupados por código en línea
// (`...`/``...``…). El número de comillas invertidas que abre debe coincidir
// con el que cierra. Lo usamos para no detectar `$` dentro de código.
QList<QPair<int, int>> inlineCodeRanges(const QString &line)
{
    QList<QPair<int, int>> ranges;
    int i = 0;
    const int n = line.size();
    while (i < n) {
        if (line.at(i) != QLatin1Char('`')) {
            ++i;
            continue;
        }
        int run = 0;
        const int start = i;
        while (i < n && line.at(i) == QLatin1Char('`')) {
            ++run;
            ++i;
        }
        // Buscamos la misma longitud `run` de comillas como cierre.
        int j = i;
        while (j < n) {
            if (line.at(j) == QLatin1Char('`')) {
                int closing = 0;
                const int cstart = j;
                while (j < n && line.at(j) == QLatin1Char('`')) {
                    ++closing;
                    ++j;
                }
                if (closing == run) {
                    ranges.append({start, j});
                    i = j;  // reanuda TRAS el cierre; si no, el cierre se
                            // reempareja con la apertura del siguiente span
                    break;
                }
                Q_UNUSED(cstart);
            } else {
                ++j;
            }
        }
        if (j >= n) {
            // No hubo cierre: nada que proteger más allá.
            break;
        }
    }
    return ranges;
}

bool inRange(int pos, const QList<QPair<int, int>> &ranges)
{
    for (const auto &r : ranges)
        if (pos >= r.first && pos < r.second)
            return true;
    return false;
}

// ¿El `$` en la posición `i` está escapado con `\$` (precedido por un número
// impar de barras invertidas)?
bool isEscaped(const QString &s, int i)
{
    int back = 0;
    while (i - 1 - back >= 0 && s.at(i - 1 - back) == QLatin1Char('\\'))
        ++back;
    return (back % 2) == 1;
}

// ¿Puede abrir el `$` de `i` una fórmula en línea que cierre más adelante en la línea?
bool opensInlineMath(const QString &line, int i)
{
    const qsizetype n = line.size();
    if (i + 2 >= n || line.at(i + 1).isSpace() || line.at(i + 1) == QLatin1Char('$'))
        return false;
    for (qsizetype j = i + 2; j < n; ++j)
        if (line.at(j) == QLatin1Char('$') && !line.at(j - 1).isSpace()
            && !isEscaped(line, int(j)))
            return true;
    return false;
}

// Busca una fórmula que abre en `line[start]` (que es '$'). Devuelve el span
// (con `start` en absoluto sumando `lineOffset`) y true, o false si no
// reconoce un cierre razonable. `codeRanges` son los rangos de código en línea
// que no se deben cruzar.
bool matchAt(const QString &line, int start, int lineOffset,
             const QList<QPair<int, int>> &codeRanges, Span &out)
{
    const int n = line.size();
    const bool isBlock = (start + 1 < n && line.at(start + 1) == QLatin1Char('$'));
    const int delimLen = isBlock ? 2 : 1;
    const int contentStart = start + delimLen;

    // Inline ($...$): no se permite que el primer carácter sea un espacio (regla
    // habitual de Pandoc, evita falsos positivos con precios "$5 y $10").
    if (!isBlock) {
        if (contentStart >= n)
            return false;
        const QChar c = line.at(contentStart);
        if (c.isSpace())
            return false;
    }

    // Busca un cierre adecuado.
    for (int j = contentStart; j + delimLen - 1 < n; ++j) {
        if (line.at(j) != QLatin1Char('$'))
            continue;
        if (isEscaped(line, j))
            continue;
        if (inRange(j, codeRanges))
            continue;
        if (isBlock) {
            if (j + 1 >= n || line.at(j + 1) != QLatin1Char('$'))
                continue;
        } else {
            // Inline: el cierre no debe ir precedido por espacio, y no puede ser parte
            // de un $$ (evita confundir $...$ con $$..$$)... salvo que ese $$ sea el
            // cierre de una y la apertura de otra: `$a$$b$` son dos fórmulas pegadas,
            // que es como se guardan dos insertadas seguidas.
            if (j > contentStart && line.at(j - 1).isSpace())
                continue;
            if (j + 1 < n && line.at(j + 1) == QLatin1Char('$')
                && !opensInlineMath(line, j + 1))
                continue;
        }
        const int contentLen = j - contentStart;
        if (contentLen <= 0)
            return false;  // $$ vacío o $$ adyacentes no son fórmulas

        out.start = lineOffset + start;
        out.length = (j + delimLen) - start;
        out.block = isBlock;
        out.content = line.mid(contentStart, contentLen);
        return true;
    }
    return false;
}

} // namespace

QList<Span> findMath(const QString &text)
{
    QList<Span> spans;
    const QStringList lines = text.split(QLatin1Char('\n'));
    const QList<int> columns =
        text.contains(QLatin1Char('|')) ? mdtablescan::columns(lines) : QList<int>(lines.size(), 0);
    qsizetype index = -1;
    bool insideFence = false;
    int offset = 0;
    // Si >= 0, hay un `$$...$$` abierto cuya apertura está en la posición
    // absoluta `openStart`. El cierre se busca en líneas sucesivas; el
    // contenido entre medias preserva sus saltos de línea.
    int openStart = -1;
    for (const QString &line : lines) {
        ++index;
        if (openStart >= 0) {
            const QList<QPair<int, int>> ranges = inlineCodeRanges(line);
            int closeAt = -1;
            for (int j = 0; j + 1 < line.size(); ++j) {
                if (line.at(j) != QLatin1Char('$') || line.at(j + 1) != QLatin1Char('$'))
                    continue;
                if (isEscaped(line, j) || inRange(j, ranges))
                    continue;
                closeAt = j;
                break;
            }
            if (closeAt >= 0) {
                Span s;
                s.start = openStart;
                s.length = (offset + closeAt + 2) - openStart;
                s.block = true;
                s.content = text.mid(openStart + 2, s.length - 4);
                spans.append(s);
                openStart = -1;
                // El resto de la línea tras el cierre no se busca de nuevo
                // (caso típico: `$$` en su propia línea). Es una simplificación
                // consciente.
            }
            offset += line.size() + 1;
            continue;
        }
        if (isFenceLine(line)) {
            insideFence = !insideFence;
            offset += line.size() + 1;
            continue;
        }
        if (insideFence) {
            offset += line.size() + 1;
            continue;
        }

        const QList<QPair<int, int>> codeRanges = inlineCodeRanges(line);
        // Una fórmula no pasa de una celda a otra. Pero si la fila tiene más barras de las que
        // le tocan, las de más son de una: `$|x|$` se guardaba sin escaparlas.
        const bool row = columns.at(index) > 0;
        const QList<qsizetype> bars = row && mdtablescan::cellCount(line) <= columns.at(index)
                                          ? mdtablescan::bars(line)
                                          : QList<qsizetype>();
        int i = 0;
        while (i < line.size()) {
            if (line.at(i) != QLatin1Char('$') || isEscaped(line, i) || inRange(i, codeRanges)) {
                ++i;
                continue;
            }
            Span s;
            const auto bar = std::upper_bound(bars.begin(), bars.end(), qsizetype(i));
            if (matchAt(bar == bars.end() ? line : line.left(*bar), i, offset, codeRanges, s)) {
                spans.append(s);
                // s.start es absoluto (lineOffset + i): saltamos justo detrás
                // del cierre, en coordenadas de línea.
                i = (s.start - offset) + s.length;
                continue;
            }
            // matchAt no encontró cierre en la misma línea. Si es `$$`, PODRÍA ser
            // la apertura de un bloque multilínea cuyo cierre está en líneas
            // siguientes. Pero antes descartamos el caso de un `$$` que sí tiene un
            // `$$` de cierre en ESTA línea y que matchAt rechazó por vacío (p. ej.
            // `$$$$`): tratarlo como apertura engulliría los párrafos siguientes.
            if (i + 1 < line.size() && line.at(i + 1) == QLatin1Char('$')) {
                int closePos = -1;
                for (int j = i + 2; j + 1 < line.size(); ++j) {
                    if (line.at(j) == QLatin1Char('$') && line.at(j + 1) == QLatin1Char('$')
                        && !isEscaped(line, j) && !inRange(j, codeRanges)) {
                        closePos = j;
                        break;
                    }
                }
                if (closePos < 0 && row) {
                    i += 2;  // en una celda no caben varias líneas
                    continue;
                }
                if (closePos < 0) {
                    openStart = offset + i;  // apertura multilínea genuina
                    break;
                }
                i = closePos + 2;  // `$$…$$` vacío/rechazado: literal, saltarlo entero
                continue;
            }
            ++i;
        }
        offset += line.size() + 1;
    }
    // Si `openStart` quedó abierto, descartamos: el bloque nunca cerró.
    return spans;
}

// Ocupa el sitio de los saltos de línea dentro del contenido de una fórmula
// multilínea. Inline-code de Markdown no puede llevar `\n`, así
// que sustituimos los saltos por este char (que Qt deja como texto opaco) y
// los restauramos al extraer el TeX en renderMathInDocument.
static constexpr QChar kNewlinePlaceholder = mdsentinel::kMathNewline;

QString protectMath(const QString &markdown)
{
    const QList<Span> spans = findMath(markdown);
    if (spans.isEmpty())
        return markdown;
    // Una tira de comillas invertidas de una longitud que no haya en el texto: si no, una suelta
    // de antes se cerraría con la de la fórmula.
    static const QRegularExpression ticksRe(QStringLiteral("`+"));
    QSet<qsizetype> used;
    QRegularExpressionMatchIterator ticks = ticksRe.globalMatch(markdown);
    while (ticks.hasNext())
        used.insert(ticks.next().capturedLength());
    int length = 2;
    while (used.contains(length))
        ++length;
    const QString fence(length, QLatin1Char('`'));
    QString out;
    out.reserve(markdown.size() + spans.size() * 4);
    int cur = 0;
    for (const Span &s : spans) {
        out += QStringView{markdown}.mid(cur, s.start - cur);
        QString content = s.content;
        // Codifica saltos para que el inline-code resultante quepa en una
        // sola línea de Markdown (requisito para que setMarkdown lo trate
        // como código en línea).
        content.replace(QLatin1Char('\n'), kNewlinePlaceholder);
        // Pegadas a otras, las comillas invertidas serían una sola tira.
        if (out.endsWith(QLatin1Char('`')))
            out += mdsentinel::kMathJoint;
        out += fence;
        out += mdsentinel::kMathSpan;  // esto es una fórmula, no código escrito así
        out += wrapTex(content, s.block);
        out += fence;
        cur = s.start + s.length;
        if (cur < markdown.size() && markdown.at(cur) == QLatin1Char('`'))
            out += mdsentinel::kMathJoint;
    }
    out += QStringView{markdown}.mid(cur);
    return out;
}

QString unprotectMath(const QString &markdown)
{
    // Patrón: `…` o ``…`` (ya no más, suficiente). El contenido debe empezar por la marca
    // que puso protectMath y `$`, y acabar por `$` (uno o dos). El cuerpo puede tener
    // espacios opcionales entre la valla y el primer `$` (Qt los puede introducir si el
    // contenido empezara/acabara por `).
    static const QRegularExpression re(
        QStringLiteral("(`{1,2})[ ]?[\\x{FDDA}](\\${1,2})([^`]*?)(\\${1,2})[ ]?\\1"));
    QString out;
    out.reserve(markdown.size());
    int last = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const QString open = m.captured(2);
        const QString close = m.captured(4);
        if (open != close) {
            // No es una fórmula bien formada: déjala como código.
            continue;
        }
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        out += open;
        out += m.captured(3);
        out += close;
        last = m.capturedEnd();
    }
    out += QStringView{markdown}.mid(last);
    out.remove(mdsentinel::kMathJoint);
    return out;
}

// ---------------------------------------------------------------------------
// Render dentro del QTextDocument (Nivel 1)
// ---------------------------------------------------------------------------

QTextCharFormat mathCharFormat(const QString &tex, bool block)
{
    QTextCharFormat fmt;
    fmt.setProperty(IsMathProperty, true);
    fmt.setProperty(MathTexProperty, tex);
    fmt.setProperty(MathBlockProperty, block);
    // Cursiva como señal visual de que es una fórmula (las matemáticas se
    // componen en cursiva por convención tipográfica). Sin monoespaciado: el
    // texto visible es Unicode, no inline-code.
    fmt.setFontItalic(true);
    return fmt;
}

QTextCharFormat mathObjectFormat(const QString &tex, bool block)
{
    QTextCharFormat fmt;
    fmt.setProperty(IsMathProperty, true);
    fmt.setProperty(MathTexProperty, tex);
    fmt.setProperty(MathBlockProperty, block);
    fmt.setObjectType(MathObjectType);
    return fmt;
}

bool sameFormula(const QTextCharFormat &a, const QTextCharFormat &b)
{
    return a.boolProperty(IsMathProperty) && b.boolProperty(IsMathProperty)
           && a.intProperty(MathIdProperty) == b.intProperty(MathIdProperty)
           && a.boolProperty(MathBlockProperty) == b.boolProperty(MathBlockProperty)
           && a.stringProperty(MathTexProperty) == b.stringProperty(MathTexProperty);
}

QList<MathRun> renderFormulaRuns(const QString &tex, bool block)
{
    // Cada fórmula lleva su número: dos iguales y pegadas comparten todo lo demás, y se
    // tomarían por una sola (que es lo único que se guardaba).
    static std::atomic<int> lastId{0};
    const int id = ++lastId;
    if (needsTwoDLayout(tex)) {
        // Fórmula 2D: un único «run» con el carácter objeto. Lo pinta el
        // QTextObjectInterface registrado (MathObject). Comparte IsMath/MathTex
        // con los runs inline, así que la serialización y la edición atómica lo
        // tratan igual (un grupo de un solo fragmento).
        QTextCharFormat fmt = mathObjectFormat(tex, block);
        fmt.setProperty(MathIdProperty, id);
        return { { QString(QChar::ObjectReplacementCharacter), fmt } };
    }
    QTextCharFormat fmt = mathCharFormat(tex, block);
    fmt.setProperty(MathIdProperty, id);
    return renderTexAsRuns(tex, fmt);
}

namespace {

// Helper: ¿el texto de un fragmento de inline-code es una fórmula que protegió
// protectMath? No basta con que tenga la forma `$tex$`: un documento que explica TeX lleva
// código escrito así, y convertido en fórmula perdía las comillas invertidas al guardar.
// Devuelve también el TeX original (con los saltos de línea restaurados).
bool inlineCodeIsMath(const QString &code, QString &tex, bool &isBlock)
{
    if (!code.startsWith(mdsentinel::kMathSpan))
        return false;
    const QString text = code.mid(1);
    if (text.size() < 3 || !text.startsWith(QLatin1Char('$')) || !text.endsWith(QLatin1Char('$')))
        return false;
    if (text.startsWith(QStringLiteral("$$")) && text.endsWith(QStringLiteral("$$"))) {
        if (text.size() < 5) return false;
        isBlock = true;
        tex = text.mid(2, text.size() - 4);
    } else {
        isBlock = false;
        tex = text.mid(1, text.size() - 2);
    }
    tex.replace(kNewlinePlaceholder, QLatin1Char('\n'));
    return !tex.isEmpty();
}

// Una sustitución pendiente sobre el documento. La lista se aplica en orden
// descendente por `start` para no invalidar las posiciones de las siguientes.
// Un Repl puede emitir varios runs consecutivos (una fórmula con super/sub se
// rinde como varios fragmentos contiguos compartiendo MathTex).
struct Repl {
    int start;
    int end;
    QList<MathRun> runs;
};

void applyReplacements(QTextDocument *doc, QList<Repl> repls)
{
    std::sort(repls.begin(), repls.end(),
              [](const Repl &a, const Repl &b) { return a.start > b.start; });
    QTextCursor c(doc);
    c.beginEditBlock();
    for (const Repl &r : repls) {
        c.setPosition(r.start);
        c.setPosition(r.end, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        for (const MathRun &run : r.runs)
            c.insertText(run.text, run.fmt);
    }
    c.endEditBlock();
}

// Recorre los grupos de fragmentos consecutivos con IsMathProperty que
// son de la misma fórmula. `callback` recibe (start, end, tex, isBlock) en
// coordenadas absolutas del documento.
template <typename Fn>
void forEachMathGroup(QTextDocument *doc, Fn callback)
{
    int gStart = -1;
    int gEnd = -1;
    QString gTex;
    bool gBlock = false;
    QTextCharFormat gFormat;
    auto flush = [&] {
        if (gStart >= 0) {
            callback(gStart, gEnd, gTex, gBlock);
            gStart = -1;
        }
    };
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid())
                continue;
            const QTextCharFormat cf = frag.charFormat();
            if (!cf.boolProperty(IsMathProperty)) {
                flush();
                continue;
            }
            const QString tex = cf.property(MathTexProperty).toString();
            const bool isBlock = cf.boolProperty(MathBlockProperty);
            const int fs = frag.position();
            const int fe = fs + frag.length();
            // Agrupa si es contiguo al grupo abierto y de la misma fórmula.
            if (gStart >= 0 && gEnd == fs && sameFormula(gFormat, cf)) {
                gEnd = fe;
            } else {
                flush();
                gStart = fs; gEnd = fe; gTex = tex; gBlock = isBlock; gFormat = cf;
            }
        }
        flush();  // cambio de bloque cierra el grupo
    }
    flush();
}

} // namespace

void renderMathInDocument(QTextDocument *doc)
{
    QList<Repl> repls;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment frag = it.fragment();
            if (!frag.isValid())
                continue;
            const QTextCharFormat cf = frag.charFormat();
            // Si ya está renderizado, no se toca (idempotencia).
            if (cf.boolProperty(IsMathProperty))
                continue;
            if (!cf.fontFixedPitch())
                continue;
            QString tex;
            bool isBlock = false;
            if (!inlineCodeIsMath(frag.text(), tex, isBlock))
                continue;
            QList<MathRun> runs = renderFormulaRuns(tex, isBlock);
            if (const int style = mdemphasis::styleOf(cf, b.blockFormat().headingLevel() > 0))
                for (MathRun &run : runs)
                    run.fmt.setProperty(mdemphasis::StyleProperty, style);
            repls.append({frag.position(), frag.position() + frag.length(), runs});
        }
    }
    applyReplacements(doc, repls);
    for (const QChar mark : {mdsentinel::kMathJoint, mdsentinel::kMathSpan})
        for (QTextCursor c = doc->find(QString(mark)); !c.isNull(); c = doc->find(QString(mark), c))
            c.removeSelectedText();
}

// Qt los trata como texto opaco al serializar a Markdown (no los escapa), así que sirven
// como marcador estable que sobrevive a toMarkdown sin alteraciones.
static constexpr QChar kSentinelOpen = mdsentinel::kMathOpen;
static constexpr QChar kSentinelClose = mdsentinel::kMathClose;

QList<QPair<int, int>> mathGroupBounds(QTextDocument *doc)
{
    QList<QPair<int, int>> result;
    forEachMathGroup(doc, [&](int s, int e, const QString &, bool) {
        result.append({s, e});
    });
    return result;
}

MathSentinelTable replaceMathWithSentinels(QTextDocument *doc, bool escapeCells)
{
    MathSentinelTable table;
    QList<Repl> repls;
    // Una sentinela por GRUPO (fórmula entera), no por fragmento — una fórmula
    // con super/sub vive como varios fragmentos contiguos.
    forEachMathGroup(doc, [&](int start, int end, const QString &tex, bool isBlock) {
        const int index = table.entries.size();
        QString source = tex;
        QTextCursor cell(doc);
        cell.setPosition(start);
        if (escapeCells && cell.currentTable())
            source.replace(QLatin1Char('|'), QStringLiteral("\\|"));
        table.entries.append({source, isBlock});
        const QString sentinel = kSentinelOpen + QString::number(index) + kSentinelClose;
        // Sin formato: texto plano. Así no acaba dentro de un span de
        // negrita/cursiva/código que Qt pudiera escapar.
        QTextCharFormat plain;
        QTextCursor first(doc);
        first.setPosition(start + 1);
        if (const int style = first.charFormat().intProperty(mdemphasis::StyleProperty))
            plain.setProperty(mdemphasis::StyleProperty, style);
        repls.append({start, end, {{sentinel, plain}}});
    });
    applyReplacements(doc, repls);
    return table;
}

QString restoreMathFromSentinels(const QString &markdown,
                                 const MathSentinelTable &table)
{
    if (table.entries.isEmpty())
        return markdown;
    static const QRegularExpression re(
        QStringLiteral("[\\x{FDD7}]([0-9]+)[\\x{FDD8}]"));
    QString out;
    out.reserve(markdown.size());
    int last = 0;
    QRegularExpressionMatchIterator it = re.globalMatch(markdown);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        bool ok = false;
        const int idx = m.captured(1).toInt(&ok);
        // Comprueba `ok`: un índice enorme desbordaría a 0 y sustituiría por la
        // entrada 0 de la tabla (corrupción si el texto trae sentinelas espurios).
        if (!ok || idx < 0 || idx >= table.entries.size())
            continue;
        out += QStringView{markdown}.mid(last, m.capturedStart() - last);
        const auto &entry = table.entries.at(idx);
        out += wrapTex(entry.first, entry.second);
        last = m.capturedEnd();
    }
    out += QStringView{markdown}.mid(last);
    return out;
}

void unrenderMathInDocument(QTextDocument *doc)
{
    QList<Repl> repls;
    forEachMathGroup(doc, [&](int start, int end, const QString &tex, bool isBlock) {
        QTextCharFormat code;
        code.setFontFixedPitch(true);
        repls.append({start, end, {{mdsentinel::kMathSpan + wrapTex(tex, isBlock), code}}});
    });
    applyReplacements(doc, repls);
}

QString replaceMathWithUnicode(const QString &markdown)
{
    const QList<Span> spans = findMath(markdown);
    if (spans.isEmpty())
        return markdown;
    QString out;
    out.reserve(markdown.size());
    int cur = 0;
    for (const Span &s : spans) {
        out += QStringView{markdown}.mid(cur, s.start - cur);
        out += texToUnicode(s.content);
        cur = s.start + s.length;
    }
    out += QStringView{markdown}.mid(cur);
    return out;
}

} // namespace mdmath
