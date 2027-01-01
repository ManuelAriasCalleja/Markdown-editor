/// \file
/// \brief Implementación de las transformaciones de texto sobre la selección.

#include "texttransform.h"

#include <QStringList>

#include <algorithm>

QString mdtext::toUpper(const QString &s)
{
    return s.toUpper();
}

QString mdtext::toLower(const QString &s)
{
    return s.toLower();
}

QString mdtext::folded(const QString &s)
{
    QString out;
    const QString decomposed = s.normalized(QString::NormalizationForm_D);
    out.reserve(decomposed.size());
    for (const QChar c : decomposed) {
        if (c.category() == QChar::Mark_NonSpacing)
            continue;
        const QChar lower = c.toLower();
        out += lower == QChar(0x0142) ? QChar(QLatin1Char('l')) : lower;  // la ł no se descompone
    }
    return out;
}

namespace {

// ¿Es `s[i]` un apóstrofo que va dentro de una palabra (don't, aujourd'hui, п'ять, 1990's)? Lo es
// salvo que detrás de un artículo o una preposición sin su vocal empiece otra (l'amour, dell'arte,
// O'Brien).
bool isInsideWord(const QString &s, int i)
{
    const auto isApostrophe = [&s](int at) {
        return s.at(at) == QLatin1Char('\'') || s.at(at) == QChar(0x2019);
    };
    if (!isApostrophe(i))
        return false;
    if (i > 0 && s.at(i - 1).isNumber())
        return true;  // 1990's
    int start = i;
    while (start > 0 && (s.at(start - 1).isLetter() || s.at(start - 1).isMark()))
        --start;
    if (start == i)
        return false;
    if (start > 1 && isApostrophe(start - 1) && s.at(start - 2).isLetter())
        return true;  // rock'n'roll
    static const QStringList elided = {
        // Francés, catalán e italiano, y los apellidos (O'Brien, D'Angelo, M'Bala).
        QStringLiteral("c"), QStringLiteral("d"), QStringLiteral("j"), QStringLiteral("l"),
        QStringLiteral("m"), QStringLiteral("n"), QStringLiteral("o"), QStringLiteral("s"),
        QStringLiteral("t"), QStringLiteral("v"), QStringLiteral("qu"), QStringLiteral("jusqu"),
        QStringLiteral("lorsqu"), QStringLiteral("puisqu"), QStringLiteral("quoiqu"),
        QStringLiteral("un"), QStringLiteral("all"), QStringLiteral("coll"),
        QStringLiteral("dall"), QStringLiteral("dell"), QStringLiteral("nell"),
        QStringLiteral("sull"), QStringLiteral("bell"), QStringLiteral("quell"),
        QStringLiteral("quest"), QStringLiteral("sant"), QStringLiteral("tutt"),
        QStringLiteral("mezz"), QStringLiteral("dov"), QStringLiteral("com"),
        QStringLiteral("anch"), QStringLiteral("senz")};
    if (!elided.contains(QStringView{s}.mid(start, i - start), Qt::CaseInsensitive))
        return true;
    int end = i + 1;
    while (end < s.size() && (s.at(end).isLetterOrNumber() || s.at(end).isMark()))
        ++end;
    static const QStringList endings = {
        QStringLiteral("d"), QStringLiteral("ll"), QStringLiteral("m"), QStringLiteral("re"),
        QStringLiteral("s"), QStringLiteral("t"),  QStringLiteral("ve")};
    return endings.contains(QStringView{s}.mid(i + 1, end - i - 1), Qt::CaseInsensitive);
}

// ¿Abre la comilla recta `quote` que va entre `before`, ya convertido, y `next`? `inQuote`: hay otra
// igual abierta.
bool opensQuote(QChar quote, QStringView before, QChar next, bool inQuote)
{
    const auto opensAfter = [](QStringView text) {
        return text.isEmpty() || text.back().isSpace()
               || QStringView(u"([{|\u00A1\u00BF\u00AB\u201C\u2018").contains(text.back());
    };
    const bool isDouble = quote == QLatin1Char('"');
    if (!before.isEmpty() && before.back() == (isDouble ? QChar(0x201C) : QChar(0x2018)))
        return false;  // vacías: ""
    if (opensAfter(before))
        return true;
    // Detrás de una raya, o de unos asteriscos en la vista de código, puede ir de las dos: «—"Dijo"» y
    // «"Pero—"». Abre si lo que sigue es texto y no un año: «1939–'45».
    if (!(next.isLetter() || (next.isDigit() && isDouble)
          || QStringView(u"\u00A1\u00BF").contains(next)))
        return false;
    // Con las marcas de énfasis, lo que cuenta es lo que hay delante de ellas.
    const qsizetype length = before.size();
    while (!before.isEmpty() && QStringView(u"*_~").contains(before.back()))
        before.chop(1);
    return (before.size() < length && opensAfter(before))
           || (!inQuote && QStringView(u"\u2013\u2014").contains(before.back()));
}

}  // namespace

QString mdtext::capitalize(const QString &s)
{
    QString out = s;
    bool startOfWord = true;
    bool afterDigit = false;
    for (int i = 0; i < out.size(); ++i) {
        const QChar c = out.at(i);
        if (c.isLetter()) {
            if (!afterDigit)  // «3rd», «3D», «H2O»: son así
                out[i] = startOfWord ? c.toUpper() : c.toLower();
            startOfWord = false;
        } else if (c.isMark() && i > 0) {
            continue;  // la tilde de la letra de antes, escrita aparte
        } else {
            afterDigit = c.isDigit();
            startOfWord = !afterDigit && !isInsideWord(s, i);
        }
    }
    return out;
}

QString mdtext::escapeMnemonic(const QString &s)
{
    return QString(s).replace(QLatin1Char('&'), QLatin1String("&&"));
}

QString mdtext::sortLines(const QString &s, bool ascending)
{
    QStringList lines = s.split(QLatin1Char('\n'));
    std::stable_sort(lines.begin(), lines.end(),
                     [ascending](const QString &a, const QString &b) {
                         const int cmp = QString::localeAwareCompare(a, b);
                         return ascending ? cmp < 0 : cmp > 0;
                     });
    return lines.join(QLatin1Char('\n'));
}

QString mdtext::smartTypography(const QString &s)
{
    // Guiones y puntos suspensivos (universales). El orden importa: `---` antes
    // que `--`, y como — y – son un solo carácter, no quedan `--` residuales.
    QString t = s;
    t.replace(QStringLiteral("..."), QString(QChar(0x2026)));   // …
    t.replace(QStringLiteral("---"), QString(QChar(0x2014)));   // —
    t.replace(QStringLiteral("--"), QString(QChar(0x2013)));    // –

    // Comillas rectas → tipográficas según el carácter anterior: tras un hueco o
    // un signo de apertura se abre; en otro caso se cierra (y la
    // comilla simple de cierre hace además de apóstrofo: don't → don’t).
    QString out;
    out.reserve(t.size());
    bool inDouble = false;
    bool inSingle = false;
    for (int i = 0; i < t.size(); ++i) {
        const QChar ch = t.at(i);
        const bool atOpen = (ch == QLatin1Char('"') || ch == QLatin1Char('\''))
                            && opensQuote(ch, out, i + 1 < t.size() ? t.at(i + 1) : QChar(),
                                          ch == QLatin1Char('"') ? inDouble : inSingle);
        if (ch == QLatin1Char('"'))
            out += atOpen ? QChar(0x201C) : QChar(0x201D);   // “ ”
        else if (ch == QLatin1Char('\''))
            out += atOpen ? QChar(0x2018) : QChar(0x2019);   // ‘ ’
        else
            out += ch;
        if (const QChar last = out.back(); last == QChar(0x201C) || last == QChar(0x201D))
            inDouble = last == QChar(0x201C);
        else if (last == QChar(0x2018) || last == QChar(0x2019))
            inSingle = last == QChar(0x2018);
        else if (last == QLatin1Char('\n') || last == QChar::ParagraphSeparator)
            inDouble = inSingle = false;  // una que no se cerró no pasa del párrafo
    }
    return out;
}
