/// \file
/// \brief Implementación de la detección TSV/CSV y su conversión a tabla Markdown.

#include "csvtable.h"

#include <algorithm>
#include <utility>

#include "literalescapes.h"

namespace mdcsvtable {

namespace {

// «| a | b |» a partir de una lista de celdas ya en Markdown.
QString rowLine(const QStringList &cells)
{
    QString line = QStringLiteral("|");
    for (const QString &c : cells)
        line += QLatin1Char(' ') + c + QStringLiteral(" |");
    return line;
}

QStringList literalCells(const QStringList &cells)
{
    QStringList out;
    out.reserve(cells.size());
    for (const QString &c : cells)
        out << mdescape::literalCell(c);
    return out;
}

// Los registros de `text` según RFC 4180: un campo entre comillas puede llevar dentro separadores y
// saltos de línea, y `""` es una comilla. El que empieza por una comilla que no cierra justo antes de
// un separador es texto corriente: en una hoja de cálculo, `"Ana" y otros` se copia tal cual. También lo
// son las comillas que se usan de «ídem»: entre la de una fila y la de otra hay un tabulador, o nada.
// Cuándo lo son las de un campo con un tabulador dentro lo dice `tabs`.
enum class Tabs { Ditto, Tight, Inside };  // siempre · si no van pegadas a un texto de una línea · nunca

QList<QStringList> recordsOf(const QString &text, QChar delim, Tabs tabs = Tabs::Ditto)
{
    const auto holdsTab = [tabs](const QString &cell) {
        return tabs == Tabs::Inside
               || (tabs == Tabs::Tight && !cell.contains(QLatin1Char('\n')) && !cell.front().isSpace()
                   && !cell.back().isSpace());
    };
    const auto isEnd = [&](qsizetype i) {
        return i >= text.size() || text.at(i) == delim || text.at(i) == QLatin1Char('\n');
    };
    const auto skipSpaces = [&](qsizetype i) {
        while (i < text.size() && text.at(i) == QLatin1Char(' '))
            ++i;
        return i;
    };
    QList<QStringList> records{QStringList()};
    for (qsizetype i = 0;;) {
        QString cell;
        qsizetype end = -1;
        if (const qsizetype open = skipSpaces(i); open < text.size() && text.at(open) == QLatin1Char('"')) {
            for (qsizetype k = open + 1; k < text.size(); ++k) {
                if (text.at(k) != QLatin1Char('"')) {
                    cell += text.at(k);
                } else if (k + 1 < text.size() && text.at(k + 1) == QLatin1Char('"')) {
                    cell += text.at(k++);
                } else {
                    const qsizetype after = skipSpaces(k + 1);
                    const bool ditto = delim == QLatin1Char('\t')
                                       && ((cell.contains(delim) && !holdsTab(cell))
                                           || (!cell.isEmpty() && cell.trimmed().isEmpty()));
                    end = isEnd(after) && !ditto ? after : -1;
                    break;
                }
            }
        }
        if (end < 0) {
            end = i;
            while (!isEnd(end))
                ++end;
            cell = text.mid(i, end - i);
        }
        // Una celda de Markdown es de una sola línea.
        records.last() << cell.replace(QLatin1Char('\n'), QLatin1Char(' '))
                              .replace(QLatin1Char('\t'), QLatin1Char(' ')).trimmed();
        if (end >= text.size())
            return records;
        if (text.at(end) == QLatin1Char('\n'))
            records << QStringList();
        i = end + 1;
    }
}

}  // namespace

Delimited detectDelimited(const QString &text)
{
    Delimited out;

    QString norm = text;
    norm.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    norm.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    while (norm.endsWith(QLatin1Char('\n')))
        norm.chop(1);
    while (norm.startsWith(QLatin1Char('\n')))
        norm.remove(0, 1);

    const auto wide = [](const QStringList &r) { return r.size() > 1; };
    // Con coma o punto y coma (no TAB), conservador: exige ≥2 registros y que TODOS los lleven, para
    // no convertir una frase con comas en una tabla de una fila.
    const auto isTable = [&wide](const QList<QStringList> &rows) {
        return rows.size() > 1 && std::all_of(rows.cbegin(), rows.cend(), wide);
    };
    const auto sameWidth = [](const QList<QStringList> &rows) {
        return std::all_of(rows.cbegin(), rows.cend(), [&rows](const QStringList &r) {
            return r.size() == rows.constFirst().size();
        });
    };
    QList<QStringList> rows;
    if (norm.contains(QLatin1Char('\t'))) {
        rows = recordsOf(norm, QLatin1Char('\t'));
        // Un campo puede llevar dentro un tabulador de verdad. Se sabe por las demás filas: así todas
        // tienen las mismas columnas.
        if (norm.contains(QLatin1Char('"'))) {
            const bool even = sameWidth(rows);
            for (const Tabs tabs : {Tabs::Tight, Tabs::Inside}) {
                const QList<QStringList> other = recordsOf(norm, QLatin1Char('\t'), tabs);
                if ((tabs == Tabs::Tight || !even) && sameWidth(other) && wide(other.constFirst())) {
                    rows = other;
                    break;
                }
            }
        }
    }
    // Si el tabulador deja sin partir la mayoría de las filas y otro signo las parte todas por igual, es del
    // texto de un campo. Si son menos, serán un título o una nota. Y `1,5;2,5`: el punto y coma va antes, porque la coma puede ser la de los decimales.
    if (rows.isEmpty() || 2 * std::count_if(rows.cbegin(), rows.cend(), wide) < rows.size()) {
        for (const char16_t delim : {u';', u','}) {
            const QList<QStringList> other = recordsOf(norm, QChar(delim));
            if (isTable(other) && sameWidth(other)) {
                rows = other;
                break;
            }
        }
    }
    if (std::none_of(rows.cbegin(), rows.cend(), wide)) {
        rows = recordsOf(norm, QLatin1Char(','));
        if (!isTable(rows))
            rows = recordsOf(norm, QLatin1Char(';'));
        if (!isTable(rows))
            return out;
    }

    qsizetype maxCols = 0;
    for (const QStringList &r : std::as_const(rows))
        maxCols = std::max(maxCols, r.size());
    for (QStringList &r : rows)  // rellena las filas cortas
        while (r.size() < maxCols)
            r << QString();

    out.rows = rows;
    out.ok = true;
    return out;
}

QString toMarkdownTable(const QList<QStringList> &rows)
{
    if (rows.isEmpty())
        return QString();

    const int cols = rows.constFirst().size();
    QString md = rowLine(literalCells(rows.constFirst())) + QLatin1Char('\n');

    QStringList sep;
    sep.reserve(cols);
    for (int i = 0; i < cols; ++i)
        sep << QStringLiteral("---");
    md += rowLine(sep) + QLatin1Char('\n');

    for (int i = 1; i < rows.size(); ++i)
        md += rowLine(literalCells(rows.at(i))) + QLatin1Char('\n');
    return md;
}

}  // namespace mdcsvtable
