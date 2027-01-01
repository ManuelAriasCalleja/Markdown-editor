/// \file
/// \brief Implementación de la limpieza/normalización del texto Markdown.

#include "markdowntidy.h"

#include <algorithm>
#include <utility>

#include <QList>
#include <QRegularExpression>
#include <QStringList>

#include "fencescan.h"
#include "mathblocks.h"
#include "rawhtml.h"

namespace mdtidy {

namespace {

// Quita espacios y tabuladores finales.
QString rstripPlain(const QString &s)
{
    int i = s.size();
    while (i > 0 && (s.at(i - 1) == QLatin1Char(' ') || s.at(i - 1) == QLatin1Char('\t')))
        --i;
    return s.left(i);
}

// Como rstripPlain, pero preserva el salto de línea duro de Markdown: una línea
// con contenido que acaba en 2+ espacios se deja con exactamente dos.
QString rstripKeepHardBreak(const QString &s)
{
    QString stripped = rstripPlain(s);
    if (stripped.isEmpty())
        return QString();
    if (s.size() - stripped.size() >= 2 && s.at(s.size() - 1) == QLatin1Char(' ')
        && s.at(s.size() - 2) == QLatin1Char(' '))
        return stripped + QLatin1String("  ");
    return stripped;
}

// Cuántos blancos lleva delante.
qsizetype leadOf(const QString &line)
{
    qsizetype at = 0;
    while (at < line.size() && (line.at(at) == QLatin1Char(' ') || line.at(at) == QLatin1Char('\t')))
        ++at;
    return at;
}

// Las viñetas de listas contiguas del mismo sitio. Un signo distinto es lo que separa dos listas: si
// los hay, se quedan como están, o serían una sola.
struct Group {
    QChar sign;
    bool mixed = false;
};

struct Bullet {
    qsizetype at = 0;  // dónde está su signo en la línea
    int group = 0;
};

enum class Kind {
    Text,
    Starts,  // empieza un código con valla o un HTML: solo puede cambiar el signo de su viñeta
    Inside,  // de un código o un HTML: no se toca
    Formula,  // dentro de una fórmula: tampoco, pero para las listas es texto
};

// Las viñetas que hay en cada línea, y en `groups` los grupos que forman.
QList<QList<Bullet>> bulletsOf(const QStringList &lines, const QList<Kind> &kinds,
                               QList<Group> *groups)
{
    struct Item {
        qsizetype content;  // la columna en la que empieza lo suyo
        int group;          // -1, una numerada
    };
    QList<Item> open;
    QList<QList<Bullet>> out(lines.size());
    // Un título, una raya o una nota al pie, que no siguen a un párrafo.
    static const QRegularExpression ownLineRe(
        QStringLiteral("\\G[ \\t]*(?:#{1,6}(?:[ \\t]|$)|(?:[-*_][ \\t]*){3,}$|\\[\\^[^\\]\\s]+\\]:)"));
    static const QRegularExpression ruleRe(
        QStringLiteral("\\G[ \\t]*(?:#{1,6}(?:[ \\t]|$)|(?:[-*_][ \\t]*){3,}$)"));
    bool afterText = false;  // ¿sigue la línea a un párrafo?
    bool quoted = false;     // ¿y es el de una cita?
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        if (line.trimmed().isEmpty()) {
            afterText = false;
            continue;
        }
        qsizetype at = leadOf(line);
        const qsizetype column = mdfence::columnsOf(line, 0, at);
        qsizetype base = 0;  // del elemento en el que cae
        for (const Item &o : std::as_const(open))
            base = o.content <= column ? o.content : base;
        // Tan adentro, lo que sigue a un párrafo es suyo aunque empiece como una viñeta.
        const bool deep = afterText && column - base > 3;
        if (kinds.at(i) == Kind::Inside || kinds.at(i) == Kind::Formula || deep) {
            afterText = kinds.at(i) != Kind::Inside;
            continue;
        }
        const bool sameParagraph = afterText && !quoted && (open.isEmpty() || column >= open.last().content);
        const bool marker = mdfence::markerLen(line, at) > 0;
        const bool item = marker && !(sameParagraph && !mdfence::interruptsText(line, at));
        if (!item) {
            // La línea que sigue a un párrafo puede ir fuera de su elemento sin cerrarlo.
            const bool quote = line.at(at) == QLatin1Char('>');
            const bool follows = afterText && kinds.at(i) == Kind::Text && !quote
                                 && !ownLineRe.match(line).hasMatch();
            quoted = quote || (quoted && follows);
            while (!follows && !open.isEmpty() && column < open.last().content)
                open.removeLast();
            // Un guion solo, ahí, es el subrayado de un título.
            afterText = kinds.at(i) == Kind::Text && !ruleRe.match(line).hasMatch()
                        && !(marker && line.at(at) == QLatin1Char('-'))
                        && !(quote && mdfence::isBareBullet(line));
            continue;
        }
        int sibling = -1;
        while (!open.isEmpty() && column < open.last().content)
            sibling = open.takeLast().group;
        // `* ---` con un guion sería una raya.
        static const QRegularExpression onlySignsRe(QStringLiteral("^[-*+ \\t]*$"));
        for (qsizetype length = 0; (length = mdfence::markerLen(line, at)) > 0; at += length) {
            const QChar sign = line.at(at);
            int group = -1;
            if (!sign.isDigit()) {
                if (sibling < 0) {
                    sibling = int(groups->size());
                    *groups << Group{sign};
                }
                group = sibling;
                Group &g = (*groups)[group];
                const QString rest = line.mid(at);
                const bool keep = onlySignsRe.match(rest).hasMatch() && rest.contains(QLatin1Char('-'));
                g.mixed = g.mixed || g.sign != sign || keep;
                out[i] << Bullet{at, group};
            }
            // Una vacía empieza una columna detrás de su signo, o del punto de su número.
            const qsizetype end = at + length < line.size()
                                      ? mdfence::columnsOf(line, 0, at + length)
                                      : mdfence::columnsOf(line, 0, at)
                                            + QStringView{line}.mid(at, length).trimmed().size() + 1;
            open << Item{end, group};
            sibling = -1;
        }
        quoted = false;
        // Detrás de una vacía, de una con código o de una con una raya no hay párrafo que siga.
        afterText = kinds.at(i) == Kind::Text && at < line.size() && line.at(at) != QLatin1Char(' ')
                    && line.at(at) != QLatin1Char('\t') && !ruleRe.match(line, at).hasMatch();
    }
    return out;
}

// ¿Hay algo en el elemento de la línea `i`, debajo, que dependa de la columna en la que empieza su
// texto? `column` es la de su viñeta.
bool hasHanging(const QStringList &lines, qsizetype i, qsizetype column)
{
    bool afterBlank = false;
    for (++i; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        if (line.trimmed().isEmpty()) {
            afterBlank = true;
            continue;
        }
        const qsizetype lead = leadOf(line);
        if (mdfence::columnsOf(line, 0, lead) > column)
            return true;
        if (afterBlank || mdfence::markerLen(line, lead) > 0)
            return false;
    }
    return false;
}

QList<Kind> kindsOf(const QString &text, const QStringList &lines)
{
    QList<Kind> out(lines.size(), Kind::Text);
    QList<bool> starts;  // puede haber varios seguidos, cada uno en su elemento
    QList<bool> html = mdhtml::blockLines(text, &starts);
    // En una cita que empieza en la línea de su viñeta hay que mirarlo sin ella.
    static const QRegularExpression quoteRe(
        QStringLiteral("^(?:[ \\t]*(?:[-*+]|\\d{1,9}[.)])[ \\t]{1,4}+)+(?=>)"));
    QStringList quotes = lines;
    bool found = false;
    for (QString &line : quotes)
        if (const qsizetype length = quoteRe.match(line).capturedLength(); length > 0 && length < 4) {
            line.replace(0, length, QString(length, QLatin1Char(' ')));
            found = true;
        }
    if (found) {
        QList<bool> moreStarts;
        const QList<bool> more = mdhtml::blockLines(quotes.join(QLatin1Char('\n')), &moreStarts);
        for (qsizetype i = 0; i < lines.size(); ++i) {
            starts[i] = html.at(i) ? starts.at(i) : moreStarts.at(i);
            html[i] = html.at(i) || more.at(i);
        }
    }
    // Para saber qué es código sangrado, el HTML es una línea que no es texto: una viñeta ahí dentro
    // no abre ningún elemento.
    QStringList visible = lines;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const qsizetype lead = leadOf(lines.at(i));
        if (html.at(i) && lead < lines.at(i).size()
            && (!starts.at(i) || mdfence::markerLen(lines.at(i), lead) == 0))
            visible[i] = lines.at(i).left(lead) + QLatin1String("# x");
    }
    QList<mdfence::Place> places;
    const QList<bool> code = mdfence::indentedCode(visible, nullptr, &places);
    for (qsizetype i = 0; i < lines.size(); ++i) {
        if (html.at(i)) {  // una valla ahí dentro no lo es
            out[i] = starts.at(i) ? Kind::Starts : Kind::Inside;
            continue;
        }
        const mdfence::Tracker::Line line = places.at(i).kind;
        if (line == mdfence::Tracker::Line::Opens)
            out[i] = Kind::Starts;
        else if (line != mdfence::Tracker::Line::Text || code.at(i))
            out[i] = Kind::Inside;
    }
    // Las líneas en blanco de un bloque de código sangrado también son código.
    for (qsizetype i = 0, last = -1; i < lines.size(); ++i) {
        if (lines.at(i).trimmed().isEmpty())
            continue;
        if (code.at(i) && last >= 0 && code.at(last))
            std::fill(out.begin() + last, out.begin() + i, Kind::Inside);
        last = i;
    }
    // Una fórmula puede ocupar varias líneas: las que empiezan dentro de ella.
    const QList<mdmath::Span> formulas = mdmath::findMath(text);
    qsizetype start = 0;
    qsizetype f = 0;
    for (qsizetype i = 0; i < lines.size(); start += lines.at(i).size() + 1, ++i) {
        while (f < formulas.size()
               && (!formulas.at(f).block || formulas.at(f).start + formulas.at(f).length <= start))
            ++f;
        if (f < formulas.size() && formulas.at(f).start < start)
            out[i] = Kind::Formula;
    }
    return out;
}

} // namespace

QString tidy(const QString &markdown)
{
    QString text = markdown;
    text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    static const QRegularExpression headingRe(QStringLiteral("^(#{1,6})[ \\t]+(.*)$"));
    static const QRegularExpression thematicRe(
        QStringLiteral("^[ \\t]*([*\\-_])([ \\t]*\\1){2,}[ \\t]*$"));
    static const QRegularExpression bulletRe(QStringLiteral("^([ \\t]*)[*+\\-][ \\t]+(?=\\S)"));

    const QStringList lines = text.split(QLatin1Char('\n'));
    const QList<Kind> kinds = kindsOf(text, lines);
    QList<Group> groups;
    const QList<QList<Bullet>> bullets = bulletsOf(lines, kinds, &groups);

    QStringList out;
    bool lastBlank = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const bool literal = kinds.at(i) != Kind::Text;
        QString line = literal ? lines.at(i) : rstripKeepHardBreak(lines.at(i));
        for (const Bullet &b : bullets.at(i))
            if (!groups.at(b.group).mixed)
                line[b.at] = QLatin1Char('-');  // viñeta uniforme
        if (literal) {
            out << line;
            lastBlank = false;
            continue;
        }
        if (line.isEmpty()) {
            if (lastBlank)
                continue;                  // colapsa líneas en blanco consecutivas
            out << QString();
            lastBlank = true;
            continue;
        }
        lastBlank = false;

        if (thematicRe.match(line).hasMatch()) {
            out << line;                   // regla / separador temático: no tocar
            continue;
        }
        const QRegularExpressionMatch hm = headingRe.match(line);
        if (hm.hasMatch()) {
            out << hm.captured(1) + QLatin1Char(' ') + hm.captured(2);  // un espacio tras #
            continue;
        }
        if (bullets.at(i).isEmpty()) {
            out << line;
            continue;
        }
        // Un solo espacio detrás, si no hay nada debajo que se descoloque. Con cinco o más, lo que
        // sigue es un bloque de código.
        const QRegularExpressionMatch bm = bulletRe.match(line);
        const qsizetype sign = bm.capturedEnd(1);
        if (bm.hasMatch() && mdfence::columnsOf(line, sign + 1, bm.capturedEnd()) < 5
            && !hasHanging(lines, i, mdfence::columnsOf(line, 0, sign)))
            line.replace(sign + 1, bm.capturedEnd() - sign - 1, QLatin1Char(' '));
        out << line;
    }

    while (!out.isEmpty() && out.first().isEmpty())
        out.removeFirst();
    // Las últimas de un bloque de código sin cerrar son suyas; la del salto final, de nadie.
    if (lines.constLast().isEmpty() && kinds.constLast() != Kind::Text)
        out.removeLast();
    else
        while (!out.isEmpty() && out.last().isEmpty())
            out.removeLast();
    if (out.isEmpty())
        return QString();
    return out.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

} // namespace mdtidy
