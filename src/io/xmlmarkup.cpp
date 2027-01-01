/// \file
/// \brief Implementación del recorrido del marcado de XML.

#include "xmlmarkup.h"

#include <QRegularExpression>

namespace mdxml {

qsizetype markupEnd(const QString &text, qsizetype start)
{
    const QStringView rest = QStringView(text).mid(start);
    const auto after = [&](QLatin1String closer, qsizetype from) {
        const qsizetype at = text.indexOf(closer, start + from);
        return at < 0 ? text.size() : at + closer.size();
    };
    if (rest.startsWith(QLatin1String("<!--")))
        return after(QLatin1String("-->"), 4);
    if (rest.startsWith(QLatin1String("<![CDATA[")))
        return after(QLatin1String("]]>"), 9);
    if (rest.startsWith(QLatin1String("<?")))
        return after(QLatin1String("?>"), 2);
    // Un `>` entre comillas no cierra, y un DOCTYPE lleva dentro otras declaraciones.
    int depth = 0;
    for (qsizetype i = start; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            i = text.indexOf(c, i + 1);
            if (i < 0)
                break;
        } else if (c == QLatin1Char('<')) {
            const QStringView inner = QStringView(text).mid(i, 4);
            if (i > start && (inner == QLatin1String("<!--") || inner.startsWith(QLatin1String("<?"))))
                i = markupEnd(text, i) - 1;
            else
                ++depth;
        } else if (c == QLatin1Char('>') && --depth == 0) {
            return i + 1;
        }
    }
    return text.size();
}

QString asVersion10(const QString &text)
{
    static const QRegularExpression version(
        QStringLiteral("\\A<\\?xml\\s+version\\s*=\\s*(?:\"1\\.(1)\"|'1\\.(1)')"));
    // Las referencias a un carácter de control solo valen en la 1.1.
    static const QRegularExpression control(QStringLiteral(
        "&#(?:x0*(?:1[0-9A-Fa-f]|[1-9A-Fa-f])|0*(?:3[01]|[12][0-9]|[1-9]));"));
    const QRegularExpressionMatch m = version.match(text.left(200));
    if (!m.hasMatch())
        return text;
    QString result = text;
    result[qMax(m.capturedStart(1), m.capturedStart(2))] = QLatin1Char('0');
    for (auto it = control.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch found = it.next();
        result.replace(found.capturedStart(), found.capturedLength(),
                       QString(found.capturedLength(), QLatin1Char(' ')));
    }
    return result;
}

}  // namespace mdxml
