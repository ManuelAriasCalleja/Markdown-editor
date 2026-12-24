/// \file
/// \brief Implementación del dibujo de SVG.

#include "svgimage.h"

#include <QBuffer>
#include <QHash>
#include <QImageReader>
#include <QRegularExpression>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <functional>

namespace mdsvg {

namespace {

constexpr double kMaxElements = 50000;
constexpr double kEndless = kMaxElements * 2;
constexpr int kMaxDepth = 200;  // Qt dibuja con recursión

struct Reference {
    QString id;
    double times;
};
struct Group {
    double elements = 0;
    QList<Reference> references;
};

// Una imagen incrustada puede ser a su vez un SVG, que se dibujaría sin revisar.
bool isEmbeddedBitmap(const QString &href)
{
    if (!href.startsWith(QLatin1String("data:")))
        return false;
    const qsizetype comma = href.indexOf(QLatin1Char(','));
    QByteArray bytes = QByteArray::fromBase64(QStringView(href).mid(comma + 1).toLatin1());
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::ReadOnly);
    static const QList<QByteArray> bitmaps = {"png", "jpeg", "jpg", "gif", "webp", "bmp"};
    return comma > 0 && bitmaps.contains(QImageReader::imageFormat(&buffer));
}

// Cuánto se dibuja en total con lo que repite cada grupo.
double drawnElements(const QHash<QString, Group> &groups, const QString &root)
{
    QHash<QString, double> sizes;
    int depth = 0;
    const std::function<double(const QString &)> sizeOf = [&](const QString &id) -> double {
        const auto known = sizes.constFind(id);
        if (known != sizes.constEnd())
            return *known;
        const auto group = groups.constFind(id);
        if (group == groups.constEnd())
            return 0;
        if (depth > kMaxDepth)
            return kEndless;
        sizes.insert(id, kEndless);  // mientras se calcula: si vuelve a salir, es circular
        ++depth;
        double total = group->elements;
        for (const Reference &r : group->references)
            total = qMin(total + sizeOf(r.id) * r.times, kEndless);
        --depth;
        sizes.insert(id, total);
        return total;
    };
    return sizeOf(root);
}

}  // namespace

QByteArray sanitized(const QString &svg)
{
    static const QRegularExpression url(QStringLiteral("url\\(\\s*[\"']?#([^\"')\\s]+)"));
    const QString root = QStringLiteral(" ");  // ningún id es un espacio
    QHash<QString, Group> groups;
    QStringList open;  // id de cada elemento abierto ("" si no tiene)
    QString styles;
    double elements = 0;
    double vertices = 1;
    int styleDepth = 0;

    QByteArray out;
    QXmlStreamWriter writer(&out);
    QXmlStreamReader reader(svg);
    // Los prefijos se copian tal cual, como parte del nombre.
    reader.setNamespaceProcessing(false);
    while (!reader.atEnd()) {
        switch (reader.readNext()) {
        case QXmlStreamReader::StartElement: {
            if (++elements > kMaxElements || open.size() >= kMaxDepth)
                return {};
            const QString name = reader.qualifiedName().toString();
            writer.writeStartElement(name);
            if (styleDepth > 0 || name.section(QLatin1Char(':'), -1) == QLatin1String("style"))
                ++styleDepth;
            QString id;
            QList<Reference> references;
            const QXmlStreamAttributes attributes = reader.attributes();
            // Una marca (`marker`) se dibuja en cada vértice del trazo.
            double corners = 1;
            for (const QXmlStreamAttribute &a : attributes)
                if (a.qualifiedName() == QLatin1String("d")
                    || a.qualifiedName() == QLatin1String("points"))
                    corners += double(a.value().size()) / 2;
            vertices += corners;
            for (const QXmlStreamAttribute &a : attributes) {
                const QString key = a.qualifiedName().toString();
                const QString value = a.value().toString();
                const QString local = key.section(QLatin1Char(':'), -1).toLower();
                if (local == QLatin1String("href") || local == QLatin1String("src")) {
                    if (value.startsWith(QLatin1Char('#')))
                        references.append({value.mid(1), 1});
                    else if (!isEmbeddedBitmap(value))
                        continue;
                }
                if (local == QLatin1String("id"))
                    id = value;
                writer.writeAttribute(key, value);
                const bool marker = key.startsWith(QLatin1String("marker"))
                                    || value.contains(QLatin1String("marker"));
                auto it = url.globalMatch(value);
                while (it.hasNext())
                    references.append({it.next().captured(1), marker ? corners : 1});
            }
            open << id;
            QStringList owners{root};
            for (const QString &o : std::as_const(open))
                if (!o.isEmpty())
                    owners << o;
            for (const QString &o : std::as_const(owners)) {
                Group &g = groups[o];
                ++g.elements;
                g.references += references;
            }
            break;
        }
        case QXmlStreamReader::EndElement:
            open.removeLast();
            styleDepth = qMax(0, styleDepth - 1);
            writer.writeEndElement();
            break;
        case QXmlStreamReader::Characters:
            if (styleDepth > 0)
                styles += reader.text();
            writer.writeCharacters(reader.text().toString());
            break;
        default:
            break;  // ni DOCTYPE, ni instrucciones, ni comentarios
        }
    }
    if (reader.hasError())
        return {};

    // Lo que repite una hoja de estilo puede aplicarse a cualquier elemento.
    const double times = styles.contains(QLatin1String("marker")) ? vertices : elements;
    auto it = url.globalMatch(styles);
    while (it.hasNext())
        groups[root].references.append({it.next().captured(1), times});
    return drawnElements(groups, root) <= kMaxElements ? out : QByteArray();
}

QImage render(const QString &svg, const QSize &box)
{
    QByteArray bytes = sanitized(svg);
    if (box.isEmpty() || bytes.isEmpty())
        return {};
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer, "svg");
    const QSize natural = reader.size();
    if (natural.isEmpty())
        return {};
    reader.setScaledSize(natural.scaled(box, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
    return reader.read();
}

}  // namespace mdsvg
