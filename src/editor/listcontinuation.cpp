/// \file
/// \brief Implementación de la continuación inteligente de listas/tareas (análisis de línea Markdown).

#include "listcontinuation.h"

#include <QRegularExpression>
#include <QRegularExpressionMatch>

namespace mdlist {

Continuation analyze(const QString &line)
{
    // (1) sangría · (2) viñeta | (3) número (4) delimitador · espacios ·
    // (5) casilla de tarea opcional · (6) contenido.
    static const QRegularExpression re(
        QStringLiteral(R"(^([ \t]*)(?:([-*+])|([0-9]+)([.)]))[ \t]+(\[[ xX]\][ \t]+)?(.*)$)"));
    static const QRegularExpression ruleRe(QStringLiteral(R"(^ {0,3}([-*])(?:[ \t]*\1){2,}[ \t]*$)"));
    const QRegularExpressionMatch m = re.match(line);
    if (!m.hasMatch() || ruleRe.match(line).hasMatch())
        return {};

    const QString indent = m.captured(1);
    const QString bullet = m.captured(2);
    const QString number = m.captured(3);
    const QString delim = m.captured(4);
    const bool isTask = !m.captured(5).isEmpty();
    const QString content = m.captured(6);

    QString marker;
    if (!number.isEmpty()) {
        // Usa long long y comprueba el desbordamiento: un número enorme (más de
        // ~10 dígitos) desbordaría int y toInt daría 0, continuando con «1.».
        bool ok = false;
        const qlonglong value = number.toLongLong(&ok);
        const QString next = ok ? QString::number(value + 1) : number;
        marker = next + delim + QLatin1Char(' ');
    } else {
        marker = bullet + QLatin1Char(' ');
    }
    if (isTask)  // la tarea nueva siempre nace sin marcar
        marker += QStringLiteral("[ ] ");

    Continuation c;
    c.isItem = true;
    c.empty = content.trimmed().isEmpty();
    c.nextPrefix = indent + marker;
    c.contentStart = int(m.capturedStart(6));
    return c;
}

} // namespace mdlist
