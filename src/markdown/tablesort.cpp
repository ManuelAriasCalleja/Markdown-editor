/// \file
/// \brief Implementación de la ordenación pura de filas de tabla.

#include "tablesort.h"

#include <QDate>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <optional>
#include <utility>

namespace mdtablesort {
namespace {

// Una raya sola es una celda sin dato.
bool isBlank(const QString &key)
{
    static const QRegularExpression re(QStringLiteral("^\\s*[-\\x{2013}\\x{2014}\\x{2212}]?\\s*$"));
    return re.match(key).hasMatch();
}

// Un número tal como está escrito, a falta de saber qué es su separador si solo lleva uno con tres
// cifras detrás: `1.000` es mil o uno, según la columna.
struct Number {
    QString digits;  // sin separadores de millar y con punto decimal
    QChar doubtful;  // el separador dudoso, que en `digits` está en `at`
    qsizetype at = 0;
};

std::optional<Number> parseNumber(const QString &key, QSet<QChar> &decimals, QSet<QChar> &groups)
{
    static const QString kSpaces = QStringLiteral("[ \\x{A0}\\x{2009}\\x{202F}]");
    static const QRegularExpression numberRe(
        QStringLiteral("^(?:\\p{Sc}%1*)?([-+\\x{2212}]?)%1*(?:\\p{Sc}%1*)?"
                       "([0-9]*(?:(?:[.,'\\x{2019}]|%1)[0-9]+)*)(\\.?)([eE][-+]?[0-9]+)?"
                       "%1*(?:\\p{Sc}|[%\\x{2030}])?$").arg(kSpaces));
    static const QRegularExpression otherGroupRe(QStringLiteral("['\\x{2019} \\x{A0}\\x{2009}\\x{202F}]"));
    const QRegularExpressionMatch m = numberRe.match(key.trimmed());
    QString body = m.captured(2);
    static const QRegularExpression notDigitRe(QStringLiteral("[^0-9]"));
    if (body.isEmpty() || (!m.captured(3).isEmpty() && body.contains(notDigitRe)))
        return std::nullopt;  // un punto al final vale en `10.`, pero `1.10.` es un apartado

    const qsizetype dots = body.count(QLatin1Char('.'));
    const qsizetype commas = body.count(QLatin1Char(','));
    const qsizetype last = qMax(body.lastIndexOf(QLatin1Char('.')), body.lastIndexOf(QLatin1Char(',')));
    static const QRegularExpression otherMarkRe(QStringLiteral("[.,]"));
    const bool spaced = body.contains(otherGroupRe);
    // El decimal es el último, y solo puede haber uno.
    qsizetype decimal = -1;
    bool sure = false;
    Number number;
    if (last >= 0 && body.count(body.at(last)) == 1) {
        sure = (dots > 0 && commas > 0) || spaced || m.hasCaptured(4)
               || body.size() - last - 1 != 3 || last == 0 || last > 3
               || body.startsWith(QLatin1Char('0'));
        decimal = last;
        if (!sure)
            number.doubtful = body.at(last);
    }
    // Lo de delante, en grupos de tres (o de dos, como en la India) y todos con el mismo signo.
    const QString whole = decimal >= 0 ? body.left(decimal) : body;
    static const QRegularExpression groupedRe(
        QStringLiteral("^(?:[0-9]*|[0-9]{1,3}(?:([^0-9])[0-9]{2,3}(?:\\1[0-9]{2,3})*)?(?<=[^0-9][0-9]{3}))$"));
    if (!groupedRe.match(whole).hasMatch())
        return std::nullopt;
    if (sure)
        decimals << body.at(last);
    if (const QRegularExpressionMatch group = otherMarkRe.match(whole); group.hasMatch())
        groups << group.captured().front();
    number.digits = QString(whole).remove(notDigitRe);
    number.at = number.digits.size();
    if (decimal >= 0)
        number.digits += QLatin1Char('.') + body.mid(decimal + 1);
    number.digits += m.captured(4);
    if (!m.captured(1).isEmpty() && m.captured(1) != QLatin1String("+")) {
        number.digits.prepend(QLatin1Char('-'));
        ++number.at;
    }
    return number;
}

// Los valores de una columna de números; nada en las celdas que no lo son.
QList<std::optional<double>> numbersOf(const QStringList &keys, const QLocale &locale)
{
    QSet<QChar> decimals;
    QSet<QChar> groups;
    QList<std::optional<Number>> numbers;
    numbers.reserve(keys.size());
    for (const QString &key : keys)
        numbers << parseNumber(key, decimals, groups);
    // Lo que no aclare el resto de la columna se lee como se escribe en el idioma del usuario.
    const auto isDecimal = [&](QChar c) {
        if (groups.contains(c) != decimals.contains(c))
            return decimals.contains(c);
        if (decimals.isEmpty() != groups.isEmpty())
            return decimals.isEmpty();
        return locale.decimalPoint() == QString(c);
    };
    QList<std::optional<double>> out;
    out.reserve(keys.size());
    for (std::optional<Number> &number : numbers) {
        if (!number) {
            out << std::nullopt;
            continue;
        }
        if (!number->doubtful.isNull() && !isDecimal(number->doubtful))
            number->digits.remove(number->at, 1);
        bool ok = false;
        const double value = number->digits.toDouble(&ok);
        out << (ok ? std::optional<double>(value) : std::nullopt);
    }
    return out;
}

// Los días de una columna de fechas (31/12/2024 o 2024-12-31); vacía si alguna celda no lo es.
QList<std::optional<double>> datesOf(const QStringList &keys, const QLocale &locale)
{
    static const QRegularExpression re(QStringLiteral(
        "^\\s*(?:([0-9]{1,2})([/.-])([0-9]{1,2})\\2([0-9]{4})|([0-9]{4})-([0-9]{1,2})-([0-9]{1,2}))\\s*$"));
    QList<QRegularExpressionMatch> matches;
    bool dayFirst = false;
    bool monthFirst = false;
    for (const QString &key : keys) {
        matches << (isBlank(key) ? QRegularExpressionMatch() : re.match(key));
        if (!isBlank(key) && !matches.last().hasMatch())
            return {};
        dayFirst = dayFirst || matches.last().captured(1).toInt() > 12;
        monthFirst = monthFirst || matches.last().captured(3).toInt() > 12;
    }
    if (!dayFirst && !monthFirst) {
        const QString format = locale.dateFormat(QLocale::ShortFormat);
        monthFirst = format.startsWith(QLatin1Char('M'));
    }
    QList<std::optional<double>> out;
    for (const QRegularExpressionMatch &m : std::as_const(matches)) {
        if (!m.hasMatch()) {
            out << std::nullopt;
            continue;
        }
        const int first = m.captured(1).toInt();
        const int second = m.captured(3).toInt();
        const QDate date = m.hasCaptured(5)
                               ? QDate(m.captured(5).toInt(), m.captured(6).toInt(), m.captured(7).toInt())
                               : QDate(m.captured(4).toInt(), monthFirst ? first : second,
                                       monthFirst ? second : first);
        if (!date.isValid())
            return {};
        out << double(date.toJulianDay());
    }
    return out;
}

QList<std::optional<double>> valuesOf(const QStringList &keys, const QLocale &locale)
{
    const QList<std::optional<double>> dates = datesOf(keys, locale);
    return dates.isEmpty() ? numbersOf(keys, locale) : dates;
}

}  // namespace

bool looksNumeric(const QStringList &keys, const QLocale &locale)
{
    const QList<std::optional<double>> values = valuesOf(keys, locale);
    bool any = false;
    for (qsizetype i = 0; i < keys.size(); ++i) {
        if (!values.at(i) && !isBlank(keys.at(i)))
            return false;  // las celdas vacías no descartan el modo numérico
        any = any || values.at(i);
    }
    return any;
}

QList<int> sortedOrder(const QStringList &keys, bool numeric, bool ascending, const QLocale &locale)
{
    const QList<std::optional<double>> values =
        numeric ? valuesOf(keys, locale) : QList<std::optional<double>>();
    QList<int> order;
    order.reserve(keys.size());
    for (int i = 0; i < keys.size(); ++i)
        order.append(i);

    const auto compare = [&](int a, int b) -> int {
        if (numeric) {
            const std::optional<double> &va = values.at(a);
            const std::optional<double> &vb = values.at(b);
            if (va && vb)
                return *va < *vb ? -1 : (*va > *vb ? 1 : 0);
            if (va.has_value() != vb.has_value())
                return va ? -1 : 1;  // los numéricos, antes que los no numéricos
        }
        return QString::localeAwareCompare(keys.at(a).toLower(), keys.at(b).toLower());
    };

    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        const int c = compare(a, b);
        return ascending ? c < 0 : c > 0;  // empates: false → orden original (estable)
    });
    return order;
}

}  // namespace mdtablesort
