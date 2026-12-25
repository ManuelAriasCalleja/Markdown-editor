/// \file
/// \brief Implementación del recorrido del marcado de XML.

#include "xmlmarkup.h"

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

}  // namespace mdxml
