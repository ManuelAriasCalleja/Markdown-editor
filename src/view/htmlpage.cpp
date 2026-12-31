/// \file
/// \brief Implementación de la carga segura de páginas web.

#include "htmlpage.h"

#include <QFileInfo>
#include <QPainter>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>

#include <utility>

namespace mdhtmlpage {

namespace {

// Rutas que Windows manda a la red: `\\servidor\x` y `\??\UNC\servidor\x`.
bool isNetworkPath(QString path)
{
    path.replace(QLatin1Char('\\'), QLatin1Char('/'));
    return path.startsWith(QLatin1String("//")) || path.startsWith(QLatin1String("/?""?/"));
}

// Una imagen que falta no molesta (la exportación ya la señala); esto es lo que no se
// debe ni intentar leer.
bool isForbidden(const QString &name, const QUrl &baseUrl)
{
    if (isNetworkPath(name))
        return true;
    const QUrl url = baseUrl.resolved(QUrl(name));
    if (!url.isLocalFile())
        return false;
    return !url.host().isEmpty() || isNetworkPath(url.toLocalFile())
           || (QFileInfo::exists(url.toLocalFile()) && !isRegularLocalFile(url));
}

}  // namespace

bool isRegularLocalFile(const QUrl &url)
{
    // La ruta se mira antes de tocar el disco: preguntar por ella ya saldría a la red.
    return url.isLocalFile() && url.host().isEmpty() && !isNetworkPath(url.toLocalFile())
           && QFileInfo(url.toLocalFile()).isFile();
}

QImage blockedImage()
{
    QImage image(16, 16, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setPen(Qt::gray);
    painter.drawRect(0, 0, 15, 15);
    return image;
}

QString withoutDeepTables(const QString &html)
{
    static const QRegularExpression tag(
        QStringLiteral("<(/?)(table|caption|colgroup|col|thead|tbody|tfoot|tr|td|th)\\b[^>]*>?"),
        QRegularExpression::CaseInsensitiveOption);
    QString out;
    qsizetype copied = 0;
    int depth = 0;
    QRegularExpressionMatchIterator it = tag.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const bool closing = m.capturedLength(1) > 0;
        const QStringView name = m.capturedView(2);
        const bool table = name.compare(QLatin1String("table"), Qt::CaseInsensitive) == 0;
        if (table && !closing)
            ++depth;
        if (depth > kMaxTableDepth) {
            out += QStringView(html).mid(copied, m.capturedStart() - copied);
            copied = m.capturedEnd();
            if (!closing && name.startsWith(QLatin1Char('t'), Qt::CaseInsensitive)
                && name.size() == 2)
                out += QLatin1String("<br>");  // tr, td, th: que no se peguen sus textos
        }
        if (table && closing && depth > 0)
            --depth;
    }
    if (copied == 0)
        return html;
    out += QStringView(html).mid(copied);
    return out;
}

Document::Document(const QString &html, const QUrl &baseUrl, const QFont &font)
{
    setDefaultFont(font);
    setBaseUrl(baseUrl);
    setHtml(withoutDeepTables(html));

    // Quien exporta trabaja sobre un clon, que ya no pasa por loadResource(), y lee los
    // archivos por su cuenta: hay que quitarlas del propio documento.
    QList<std::pair<int, int>> forbidden;
    for (QTextBlock b = begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.charFormat().isImageFormat()
                && isForbidden(f.charFormat().toImageFormat().name(), baseUrl))
                forbidden.append({f.position(), f.length()});
        }
    QTextCursor cursor(this);
    for (const auto &[position, length] : std::as_const(forbidden)) {
        cursor.setPosition(position);
        cursor.setPosition(position + length, QTextCursor::KeepAnchor);
        QTextImageFormat format = cursor.charFormat().toImageFormat();
        format.setName(QString());
        cursor.setCharFormat(format);
    }
}

QVariant Document::loadResource(int type, const QUrl &name)
{
    if (name.scheme() != QLatin1String("data") && !isRegularLocalFile(name))
        return QByteArray("");
    return QTextDocument::loadResource(type, name);
}

}  // namespace mdhtmlpage
