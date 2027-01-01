/// \file
/// \brief Implementación de la carga segura de páginas web.

#include "htmlpage.h"

#include <QFileInfo>
#include <QHash>
#include <QPainter>
#include <QRegularExpression>
#include <QSet>
#include <QTextBlock>
#include <QTextCursor>

#include <utility>

#include "localresource.h"

namespace mdhtmlpage {

bool isNetworkPath(QString path)
{
    path.replace(QLatin1Char('\\'), QLatin1Char('/'));
    return path.startsWith(QLatin1String("//")) || path.startsWith(QLatin1String("/?""?/"));
}

namespace {

// Una imagen que falta no molesta (la exportación ya la señala); esto es lo que no se
// debe ni intentar leer.
bool isForbidden(const QString &name, const QUrl &baseUrl)
{
    if (isNetworkPath(name))
        return true;
    return mdresource::isForbidden(baseUrl.resolved(QUrl(name)), baseUrl);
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

// Lo que sigue al nombre de una etiqueta. Un `>` entre comillas no la termina, pero solo valen las
// comillas que empiezan un valor: en `<p don't>` no lo son.
static const QString kAttributes =
    QStringLiteral("(?:[^>=]++|=\\s*+\"[^\"]*+\"?|=\\s*+'[^']*+'?|=)*+>?");

QString withoutDeepTables(const QString &html)
{
    static const QRegularExpression tag(
        QStringLiteral("<(/?)(table|caption|colgroup|col|thead|tbody|tfoot|tr|td|th)\\b")
            + kAttributes,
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

QString withoutDeepTags(const QString &html)
{
    // Los comentarios y el código no abren elementos.
    static const QRegularExpression tag(
        QStringLiteral("<!--[\\s\\S]*?(?:-->|$)|<(script|style)\\b[\\s\\S]*?(?:</\\1|$)"
                       "|<(/?)([a-z][\\w:-]*)")
            + kAttributes,
        QRegularExpression::CaseInsensitiveOption);
    static const QSet<QString> empty = {
        QStringLiteral("area"), QStringLiteral("base"),  QStringLiteral("br"),
        QStringLiteral("col"),  QStringLiteral("embed"), QStringLiteral("hr"),
        QStringLiteral("img"),  QStringLiteral("input"), QStringLiteral("link"),
        QStringLiteral("meta"), QStringLiteral("param"), QStringLiteral("source"),
        QStringLiteral("track"), QStringLiteral("wbr")};
    static const QSet<QString> blocks = {
        QStringLiteral("p"),  QStringLiteral("li"), QStringLiteral("ul"), QStringLiteral("ol"),
        QStringLiteral("dl"), QStringLiteral("dt"), QStringLiteral("dd"), QStringLiteral("div"),
        QStringLiteral("blockquote"), QStringLiteral("tr"), QStringLiteral("td")};
    // Los que se cierran solos al empezar otro igual, si no hay nada más abierto dentro.
    static const QSet<QString> selfClosing = {
        QStringLiteral("p"),  QStringLiteral("li"), QStringLiteral("dt"),    QStringLiteral("dd"),
        QStringLiteral("tr"), QStringLiteral("td"), QStringLiteral("th"),    QStringLiteral("tbody"),
        QStringLiteral("option")};

    // Qué etiquetas hay, y cuáles se cierran de verdad. Una que no se cierra nunca (`<a name=x>`,
    // `<font>`) deja todo lo que la sigue un nivel más dentro: si contara igual que las demás, a
    // partir de la última que cabe se perdería también lo bien escrito.
    struct Tag {
        qsizetype start;
        qsizetype end;
        QString name;
        qsizetype parent = -1;  // dónde está la que la contiene
        qsizetype opener = -1;  // en una de cierre, dónde está la que cierra
        bool closed = false;
        bool dropped = false;
        int closedDepth = 0;  // cuántas de cada clase hay abiertas, contándola y sin las quitadas
        int unclosedDepth = 0;
    };
    QList<Tag> tags;
    QList<qsizetype> open;
    QHash<QString, int> counts;
    const auto closeTop = [&tags, &open, &counts](bool closed) {
        Tag &top = tags[open.takeLast()];
        --counts[top.name];
        top.closed = closed;
    };
    const auto nameAt = [&tags, &open](qsizetype i) { return tags.at(open.at(i)).name; };
    QRegularExpressionMatchIterator it = tag.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const QString name = m.captured(3).toLower();
        if (name.isEmpty() || empty.contains(name) || m.capturedView().endsWith(QLatin1String("/>")))
            continue;
        if (m.capturedLength(2) > 0) {
            if (counts.value(name) == 0)
                continue;
            while (nameAt(open.size() - 1) != name) {
                const QString inner = nameAt(open.size() - 1);
                // El último elemento de una lista o de una fila se cierra con ella.
                closeTop(inner != QLatin1String("p") && selfClosing.contains(inner));
            }
            tags.append({m.capturedStart(), m.capturedEnd(), name, -1, open.constLast()});
            closeTop(true);
            continue;
        }
        if (!open.isEmpty() && selfClosing.contains(name) && counts.value(name) > 0) {
            qsizetype i = open.size() - 1;
            while (nameAt(i) != name && selfClosing.contains(nameAt(i)))
                --i;
            if (nameAt(i) == name)
                while (open.size() > i)
                    closeTop(true);
        }
        tags.append({m.capturedStart(), m.capturedEnd(), name,
                     open.isEmpty() ? -1 : open.constLast()});
        open.append(tags.size() - 1);
        ++counts[name];
    }

    QString out;
    qsizetype copied = 0;
    for (Tag &t : tags) {
        if (t.opener >= 0) {
            t.dropped = tags.at(t.opener).dropped;
        } else {
            if (t.parent >= 0) {
                t.closedDepth = tags.at(t.parent).closedDepth;
                t.unclosedDepth = tags.at(t.parent).unclosedDepth;
            }
            int &depth = t.closed ? t.closedDepth : t.unclosedDepth;
            t.dropped = depth >= (t.closed ? kMaxDepth : kMaxUnclosed);
            depth += t.dropped ? 0 : 1;
        }
        if (!t.dropped)
            continue;
        out += QStringView(html).mid(copied, t.start - copied);
        copied = t.end;
        if (t.opener < 0 && blocks.contains(t.name))
            out += QLatin1String("<br>");  // que no se peguen sus textos
    }
    if (copied == 0)
        return html;
    out += QStringView(html).mid(copied);
    return out;
}

QString prepared(const QString &html)
{
    return withoutDeepTags(withoutDeepTables(html));
}

Document::Document(const QString &html, const QUrl &baseUrl, const QFont &font)
{
    setDefaultFont(font);
    setBaseUrl(baseUrl);
    setHtml(prepared(html));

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
    const QVariant resource = mdresource::load(type, name, baseUrl());
    return resource.isNull() ? QVariant(QByteArray("")) : resource;
}

}  // namespace mdhtmlpage
