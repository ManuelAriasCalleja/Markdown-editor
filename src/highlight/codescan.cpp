/// \file
/// \brief Implementación de la búsqueda de cadenas y comentarios en los bloques de código.

#include "codescan.h"

#include <QRegularExpression>

#include <algorithm>

using mdsyntax::Kind;

namespace mdcodescan {

namespace {

enum class Comment { None, Line, Block };

// Lo que puede quedar abierto al final de una línea.
enum State {
    Nothing,
    InComment,
    InTemplate,
    InRaw,
    InTripleDouble,
    InTripleSingle,
    // Estos dos no colorean nada: la comilla suelta puede no haber abierto un texto. Solo dicen que la
    // próxima quizá lo cierre.
    MaybeDouble,
    MaybeSingle
};

Comment commentAt(const QString &line, qsizetype i, const LangSpec &spec)
{
    const QChar c = line.at(i);
    if (c == QLatin1Char('/') && i + 1 < line.size()) {
        if (spec.block && line.at(i + 1) == QLatin1Char('*'))
            return Comment::Block;
        if (spec.slash && line.at(i + 1) == QLatin1Char('/'))
            return Comment::Line;
    }
    // `$#`, `${#a}` o `http://x/a#b` no son comentarios en los lenguajes que piden un espacio.
    if (spec.hash && c == QLatin1Char('#')
        && (spec.hashAnywhere || i == 0 || line.at(i - 1).isSpace()
            || line.at(i - 1) == QLatin1Char(';')))
        return Comment::Line;
    return Comment::None;
}

// Después de la comilla de cierre, o -1 si no se cierra en la línea.
qsizetype stringEnd(const QString &line, qsizetype from)
{
    for (qsizetype i = from + 1; i < line.size(); ++i) {
        if (line.at(i) == QLatin1Char('\\'))
            ++i;
        else if (line.at(i) == line.at(from))
            return i + 1;
    }
    return -1;
}

// `don't`, `1'000` o `&'a str`: ¿puede no abrir una cadena el apóstrofo de `i`?
bool isDoubtful(const QString &line, qsizetype i, const LangSpec &spec)
{
    if (line.at(i) != QLatin1Char('\''))
        return false;
    if (spec.quoteIsChar)
        return true;
    qsizetype start = i;
    while (start > 0 && i - start < 3 && line.at(start - 1).isLetterOrNumber())
        --start;
    // Los prefijos de Python (`r'…'`, `rb'…'`).
    const QString word = line.mid(start, i - start).toLower();
    return !word.isEmpty()
           && !QStringList{QStringLiteral("r"), QStringLiteral("b"), QStringLiteral("u"),
                           QStringLiteral("f"), QStringLiteral("rb"), QStringLiteral("br"),
                           QStringLiteral("rf"), QStringLiteral("fr")}.contains(word);
}

// `don't`: no hay cadenas que empiecen ni acaben así.
bool isInsideWord(const QString &line, qsizetype i)
{
    return line.at(i) == QLatin1Char('\'') && i > 0 && i + 1 < line.size() && line.at(i - 1).isLetter()
           && line.at(i + 1).isLetter();
}

// ¿Empieza un comentario entre la comilla de `start` y la que la cerraría, que acaba en `end`?
bool crossesComment(const QString &line, qsizetype start, qsizetype end, const LangSpec &spec)
{
    for (qsizetype k = start + 1; k < end; ++k)
        if (commentAt(line, k, spec) != Comment::None)
            return true;
    return false;
}

bool opensExpression(const QString &line, qsizetype i)
{
    return line.at(i) == QLatin1Char('$') && i + 1 < line.size()
           && line.at(i + 1) == QLatin1Char('{');
}

// Después de la llave que cierra el `${` de una plantilla, o -1 si no se cierra en la línea. Dentro
// puede haber otras plantillas. `from` es lo que sigue a la llave que abre.
qsizetype expressionEnd(const QString &line, qsizetype from)
{
    constexpr qsizetype kMaxLength = 2000;
    const qsizetype size = qMin(line.size(), from + kMaxLength);
    QString open(QLatin1Char('{'));  // las llaves y los acentos graves por cerrar
    for (qsizetype i = from; i < size; ++i) {
        const QChar c = line.at(i);
        const bool inText = open.back() == QLatin1Char('`');
        if (inText && c == QLatin1Char('\\')) {
            ++i;
        } else if (c == QLatin1Char('`')) {
            if (inText)
                open.chop(1);
            else
                open += c;
        } else if (inText) {
            if (opensExpression(line, i)) {
                open += QLatin1Char('{');
                ++i;
            }
        } else if (c == QLatin1Char('{')) {
            open += c;
        } else if (c == QLatin1Char('}')) {
            open.chop(1);
            if (open.isEmpty())
                return i + 1;
        } else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            const qsizetype end = stringEnd(line, i);
            if (end > 0)
                i = end - 1;
        }
    }
    return -1;
}

// Después del acento grave que cierra una plantilla de JavaScript, o -1. `from` está dentro.
qsizetype templateEnd(const QString &line, qsizetype from)
{
    bool expressions = true;
    for (qsizetype i = from; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (c == QLatin1Char('\\')) {
            ++i;
        } else if (c == QLatin1Char('`')) {
            return i + 1;
        } else if (expressions && opensExpression(line, i)) {
            const qsizetype end = expressionEnd(line, i + 2);
            expressions = end > 0;
            if (expressions)
                i = end - 1;
        }
    }
    return -1;
}

// Después de las tres comillas que cierran, o -1. `from` está dentro.
qsizetype tripleEnd(const QString &line, qsizetype from, QChar quote)
{
    const QString close(3, quote);
    for (qsizetype i = from; i < line.size(); ++i) {
        if (quote == QLatin1Char('"') && line.at(i) == QLatin1Char('\\'))
            ++i;
        else if (line.at(i) == quote && QStringView(line).mid(i, 3) == close)
            return i + 3;
    }
    return -1;
}

// ¿Acaba en `end` una expresión regular, y no son dos divisiones? Detrás va una orden o el final.
bool endsExpression(const QString &line, qsizetype start, qsizetype end)
{
    if (line.at(start + 1).isSpace())
        return false;
    while (end < line.size() && line.at(end).isLetter())
        ++end;
    return end >= line.size() || QStringLiteral(".;,)]").contains(line.at(end));
}

// Después del trozo que abre el signo de `i`, o -1 si no se cierra en la línea.
qsizetype delimitedEnd(const QString &line, qsizetype i)
{
    static const QString opening = QStringLiteral("{([<");
    static const QString closing = QStringLiteral("})]>");
    const QChar open = line.at(i);
    const qsizetype pair = opening.indexOf(open);
    const QChar close = pair < 0 ? open : closing.at(pair);
    int depth = 1;
    constexpr qsizetype kMaxLength = 1000;
    const qsizetype size = qMin(line.size(), i + kMaxLength);
    for (qsizetype k = i + 1; k < size; ++k) {
        const QChar c = line.at(k);
        if (c == QLatin1Char('\\'))
            ++k;
        else if (c == close && --depth == 0)
            return k + 1;
        else if (pair >= 0 && c == open)
            ++depth;
    }
    return -1;
}

// Después de un `s/"//g`, un `qq{…}` o cualquier otro de los de Perl que empiece en `i`, o -1.
qsizetype perlQuoteEnd(const QString &line, qsizetype i)
{
    if (!line.at(i).isLower()
        || (i > 0 && (line.at(i - 1).isLetterOrNumber()
                      || QStringLiteral("_$@%&>-'").contains(line.at(i - 1)))))
        return -1;
    qsizetype at = i;
    while (at < line.size() && at - i < 3 && line.at(at).isLower())
        ++at;
    const QStringView word = QStringView{line}.mid(i, at - i);
    const bool twice = word == QLatin1String("s") || word == QLatin1String("tr") || word == QLatin1String("y");
    if (!twice && word != QLatin1String("m") && word != QLatin1String("q") && word != QLatin1String("qq")
        && word != QLatin1String("qr") && word != QLatin1String("qw"))
        return -1;
    const bool apart = at < line.size() && line.at(at) == QLatin1Char(' ');
    at += apart ? 1 : 0;
    if (at >= line.size() || !QStringView(apart ? u"/{([" : u"/{([<!|#~@%+:^\"'").contains(line.at(at)))
        return -1;
    const bool pairs = QStringLiteral("{([<").contains(line.at(at));
    qsizetype end = delimitedEnd(line, at);
    if (twice && end > 0) {
        if (pairs)
            while (end < line.size() && line.at(end).isSpace())
                ++end;
        end = end < line.size() || !pairs ? delimitedEnd(line, pairs ? end : end - 1) : -1;
    }
    return end;
}

// Después de la expresión regular que abre la barra de `i`, o -1 si es una división o no se cierra.
// `afterCondition`: lo de delante es el paréntesis de un `if`, y no un valor.
qsizetype regexEnd(const QString &line, qsizetype i, bool afterCondition)
{
    bool doubtful = false;
    // Solo puede haberla donde se espera un valor.
    qsizetype before = i - 1;
    while (before >= 0 && line.at(before).isSpace())
        --before;
    if (before < 0) {
        if (line.mid(i + 1, 1).trimmed().isEmpty())
            return -1;
    } else if (line.at(before).isLetter()) {
        static const QStringList words = {
            QStringLiteral("return"), QStringLiteral("typeof"), QStringLiteral("case"),
            QStringLiteral("when"),   QStringLiteral("if"),     QStringLiteral("elsif"),
            QStringLiteral("unless"), QStringLiteral("and"),    QStringLiteral("or"),
            QStringLiteral("not"),    QStringLiteral("split"),  QStringLiteral("grep")};
        constexpr qsizetype kMaxWord = 8;
        qsizetype start = before;
        while (start > 0 && before - start < kMaxWord && line.at(start - 1).isLetterOrNumber())
            --start;
        if (!words.contains(line.mid(start, before + 1 - start)))
            return -1;
    } else if (const QChar c = line.at(before); c == QLatin1Char(')')) {
        if (!afterCondition)
            return -1;
    } else if (c == QLatin1Char('}')) {
        doubtful = true;  // de un bloque o de un objeto: lo dice lo que sigue
    } else {
        const QChar previous = before > 0 ? line.at(before - 1) : QChar();
        // `a++ / b` es una división, y el `>` de `</b>` no es el de `=>`.
        if (!QStringLiteral("(,=:[!&|?{;+-*%~^>").contains(c)
            || (c == previous && (c == QLatin1Char('+') || c == QLatin1Char('-')))
            || (c == QLatin1Char('>') && previous != QLatin1Char('=')))
            return -1;
    }
    constexpr qsizetype kMaxLength = 1000;
    const qsizetype size = qMin(line.size(), i + kMaxLength);
    bool inClass = false;  // en `[…]` una barra no la cierra
    for (qsizetype k = i + 1; k < size; ++k) {
        const QChar c = line.at(k);
        if (c == QLatin1Char('\\'))
            ++k;
        else if (c == QLatin1Char('['))
            inClass = true;
        else if (c == QLatin1Char(']'))
            inClass = false;
        else if (c == QLatin1Char('/') && !inClass)
            return !doubtful || endsExpression(line, i, k + 1) ? k + 1 : -1;
    }
    return -1;
}

}  // namespace

static int scanFrom(const QString &line, qsizetype from, const LangSpec &spec, int state,
                    QList<mdsyntax::Token> *tokens, bool decided)
{
    const auto add = [&](qsizetype start, qsizetype end, Kind kind) {
        if (tokens && end > start)
            tokens->append({int(start), int(end - start), kind});
    };
    qsizetype i = from;
    QList<bool> parentheses;  // los abiertos: ¿son de un `if`?
    bool afterCondition = false;
    // Sigue desde `from` el texto de varias líneas que empezó en `start`.
    const auto longText = [&](qsizetype start, qsizetype from) {
        const qsizetype end =
            state == InTemplate ? templateEnd(line, from)
            : state == InRaw    ? line.indexOf(QLatin1Char('`'), from) + 1
                                : tripleEnd(line, from, QLatin1Char(state == InTripleDouble ? '"' : '\''));
        i = end <= 0 ? line.size() : end;
        if (end > 0)
            state = Nothing;
        add(start, i, Kind::String);
    };
    if (state >= InTemplate && state < MaybeDouble)
        longText(0, 0);
    while (i < line.size()) {
        const qsizetype start = i;
        const bool inComment = state == InComment;
        const Comment comment = inComment ? Comment::Block : commentAt(line, i, spec);
        if (comment == Comment::Line) {
            add(start, line.size(), Kind::Comment);
            return state;
        }
        if (comment == Comment::Block) {
            const qsizetype end = line.indexOf(QLatin1String("*/"), inComment ? i : i + 2);
            state = end < 0 ? InComment : Nothing;
            i = end < 0 ? line.size() : end + 2;
            add(start, i, Kind::Comment);
            continue;
        }
        const QChar c = line.at(i);
        if (c == QLatin1Char('\\')) {
            i += 2;  // un signo escapado fuera de una cadena tampoco la abre
            continue;
        }
        if (spec.regex && c == QLatin1Char('/')) {
            // Se salta sin colorearla: lo que importa es que sus comillas no abren nada.
            i = qMax(i + 1, regexEnd(line, i, afterCondition));
            continue;
        }
        if (spec.perlQuotes)
            if (const qsizetype end = perlQuoteEnd(line, i); end > 0) {
                i = end;
                continue;
            }
        if (spec.regex && c == QLatin1Char('(')) {
            static const QRegularExpression conditionRe(QStringLiteral("\\b(?:if|while|for|with)\\s*$"));
            constexpr qsizetype kWord = 12;
            parentheses << conditionRe.matchView(QStringView{line}.mid(qMax(qsizetype(0), i - kWord), qMin(i, kWord)))
                               .hasMatch();
        } else if (spec.regex && c == QLatin1Char(')')) {
            afterCondition = !parentheses.isEmpty() && parentheses.takeLast();
        }
        ++i;
        if (!spec.quotes.contains(c))
            continue;
        if (c == QLatin1Char('`')) {
            state = spec.rawTicks ? InRaw : InTemplate;
            longText(start, i);
            continue;
        }
        if (spec.triple.contains(c) && QStringView(line).mid(start, 3) == QString(3, c)) {
            state = c == QLatin1Char('"') ? InTripleDouble : InTripleSingle;
            longText(start, start + 3);
            continue;
        }
        const qsizetype end = stringEnd(line, start);
        const State maybe = c == QLatin1Char('"') ? MaybeDouble : MaybeSingle;
        if (state == maybe && !decided && !isInsideWord(line, start)) {
            // ¿Cierra el texto que quizá quedó abierto, o abre otro? Lo que deje la línea sin comillas
            // sueltas ni un comentario a medias.
            decided = true;
            QList<mdsyntax::Token> strings;
            const auto isOdd = [&](const mdsyntax::Token &t) {
                const QChar first = line.at(t.start + 1);  // `'http://x'` y `'#f00'` no lo son
                return t.kind == Kind::String && !first.isLetterOrNumber() && first != QLatin1Char('#')
                       && crossesComment(line, t.start, t.start + t.length, spec);
            };
            if (end < 0 || scanFrom(line, start, spec, state, &strings, true) != state
                || std::any_of(strings.cbegin(), strings.cend(), isOdd)) {
                state = Nothing;
                continue;
            }
        }
        // Si hay un comentario por medio, la pareja del apóstrofo estaba en él.
        const bool opens = end >= 0
                           && !((isDoubtful(line, start, spec) || isInsideWord(line, end - 1))
                                && crossesComment(line, start, end, spec));
        if (opens) {
            add(start, end, Kind::String);
            i = end;
        } else if (spec.longQuotes && !isInsideWord(line, start) && (state == Nothing || state == maybe)) {
            state = state == maybe ? Nothing : maybe;
        }
    }
    return state;
}

int scanLine(const QString &line, const LangSpec &spec, int state, QList<mdsyntax::Token> *tokens)
{
    return scanFrom(line, 0, spec, qMax<int>(Nothing, state), tokens, false);
}

}  // namespace mdcodescan
