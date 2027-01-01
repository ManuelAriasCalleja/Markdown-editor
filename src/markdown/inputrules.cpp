/// \file
/// \brief Implementación del reconocimiento de marcadores de entrada.

#include "inputrules.h"

#include <QRegularExpression>

namespace mdinputrules {

Rule ruleForPrefix(const QString &beforeCursor)
{
    // No se recorta: el marcador debe empezar en el inicio del bloque (sin sangría),
    // y `beforeCursor` es justo lo que hay antes del espacio a punto de teclearse.
    static const QRegularExpression heading(QStringLiteral("^(#{1,6})$"));
    const QRegularExpressionMatch h = heading.match(beforeCursor);
    if (h.hasMatch())
        return {Kind::Heading, int(h.captured(1).size()), 1, QLatin1Char('.')};

    if (beforeCursor == QLatin1String(">"))
        return {Kind::Quote, 0};

    if (beforeCursor == QLatin1String("-") || beforeCursor == QLatin1String("*")
        || beforeCursor == QLatin1String("+"))
        return {Kind::BulletList, 0};

    static const QRegularExpression numbered(QStringLiteral("^([0-9]{1,9})([.)])$"));
    if (const QRegularExpressionMatch n = numbered.match(beforeCursor); n.hasMatch())
        return {Kind::NumberedList, 0, n.captured(1).toInt(), n.captured(2).at(0)};

    if (beforeCursor == QLatin1String("[ ]"))
        return {Kind::Task};
    if (beforeCursor.compare(QLatin1String("[x]"), Qt::CaseInsensitive) == 0)
        return {Kind::Task, 0, 1, QLatin1Char('.'), true};

    return {Kind::None, 0};
}

}  // namespace mdinputrules
