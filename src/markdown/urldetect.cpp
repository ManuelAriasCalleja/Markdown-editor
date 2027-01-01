/// \file
/// \brief Implementación de la detección de URLs «pegables».

#include "urldetect.h"

#include <QRegularExpression>

bool mdurl::looksLikeUrl(const QString &text)
{
    const QString t = text.trimmed();
    if (t.isEmpty())
        return false;
    // `\S+` ya excluye cualquier espacio interno; se ancla a toda la cadena.
    static const QRegularExpression re(
        QStringLiteral(R"(^(?:https?|ftp)://\S+$|^mailto:\S+@\S+$)"),
        QRegularExpression::CaseInsensitiveOption);
    return re.match(t).hasMatch();
}

QList<QPair<qsizetype, qsizetype>> mdurl::addressesIn(const QString &text)
{
    QList<QPair<qsizetype, qsizetype>> found;
    if (!text.contains(QLatin1Char('.')) && !text.contains(QLatin1String("://")))
        return found;
    // Sin esquema (`a--b.com/x`), un dominio con su ruta. Sin ruta, solo en ASCII y con el final en
    // minúsculas: «hola--adiós.Luego» es una frase a la que le falta un espacio.
    static const QRegularExpression re(
        QStringLiteral(R"((?<!\w)(?:[a-z][a-z0-9]*://|www\.)[^\s<>"«»“”\x{FFFC}]+)"
                       R"(|(?<![\w.])(?<!\w-)(?:[\w-]+\.)+[^\W\d_]{2,}(?::\d+)?/[^\s<>"«»“”\x{FFFC}]*)"
                       R"(|(?<![\w.])(?<!\w-)(?-i:(?:[A-Za-z0-9][A-Za-z0-9-]*\.)+[a-z]{2,})(?![\w@.+-]*@)(?!\w))"
                       R"(|(?<![\w.+-])[\w.+-]+@[\w-]+(?:\.[\w-]*\w)+)"),
        QRegularExpression::CaseInsensitiveOption
            | QRegularExpression::UseUnicodePropertiesOption);
    for (auto it = re.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        const QStringView address = m.capturedView();
        qsizetype length = address.size();
        while (length > 0) {
            const QChar last = address.at(length - 1);
            const bool loose = last == QLatin1Char(')')
                               && address.first(length).count(QLatin1Char('('))
                                      < address.first(length).count(last);
            if (!loose && !QStringView(u".,;:!?'*_~…").contains(last))
                break;
            --length;
        }
        found.append({m.capturedStart(), length});
    }
    return found;
}
