/// \file
/// \brief Implementación de la carga de lo que cita un documento.

#include "localresource.h"

#include <QBuffer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QStringDecoder>
#include <QTextBlock>
#include <QTextDocument>

#include "diskfile.h"
#include "gunzip.h"
#include "htmlpage.h"
#include "svgimage.h"

namespace mdresource {

namespace {

constexpr qint64 kMaxSize = 256LL * 1024 * 1024;
constexpr qsizetype kMaxSvgSize = 32LL * 1024 * 1024;  // ya descomprimido

bool isData(const QUrl &url)
{
    return url.scheme() == QLatin1String("data");
}

QByteArray dataOf(const QUrl &url)
{
    // Como lo lee Qt: entero, que un SVG sin codificar lleva `#` y `?`.
    const QByteArray text =
        QByteArray::fromPercentEncoding(url.url(QUrl::FullyEncoded | QUrl::RemoveScheme).toLatin1());
    const qsizetype comma = text.indexOf(',');
    if (comma < 0)
        return {};
    const QByteArray data = text.mid(comma + 1);
    return text.left(comma).trimmed().endsWith(";base64") ? QByteArray::fromBase64(data) : data;
}

// Qt reconoce un SVG por su contenido o, si abre el archivo por su nombre, por la extensión.
bool isSvg(QIODevice *device, const QUrl &url)
{
    return QImageReader::imageFormat(device).startsWith("svg")
           || (!isData(url)
               && QFileInfo(url.path()).suffix().startsWith(QLatin1String("svg"),
                                                            Qt::CaseInsensitive));
}

QString textOf(const QByteArray &source)
{
    const QByteArray bytes = mdgzip::isCompressed(source) ? mdgzip::unpacked(source, kMaxSvgSize)
                                                          : source;
    const auto unicode = QStringConverter::encodingForData(bytes, u'<');
    QStringDecoder decoder(unicode.value_or(QStringConverter::Utf8));
    const QString text = decoder(bytes);
    return decoder.hasError() ? QString::fromLatin1(bytes) : text;
}

// `C:/x.png`: para QUrl, la unidad es el esquema.
bool hasDrive(const QUrl &url)
{
    return url.scheme().size() == 1;
}

}  // namespace

QUrl located(const QUrl &url)
{
    if (hasDrive(url))
        return QUrl::fromLocalFile(url.scheme() + QLatin1Char(':') + url.path(QUrl::FullyDecoded));
    if (!url.scheme().isEmpty())
        return url;
    QUrl file = url;
    file.setScheme(QStringLiteral("file"));
    return file;
}

bool canRead(const QUrl &address, const QUrl &baseUrl)
{
    const QUrl url = located(address);
    if (!url.isLocalFile())
        return false;
    // Antes de tocar el disco: preguntar por una ruta de red ya saldría a la red.
    const bool sameServer = !url.host().isEmpty() && url.host() == baseUrl.host();
    const QFileInfo file(url.toLocalFile());
    return (sameServer ? file.isFile() : mdhtmlpage::isRegularLocalFile(url)) && file.size() > 0
           && file.size() <= kMaxSize;
}

bool isForbidden(const QUrl &address, const QUrl &baseUrl)
{
    const QUrl url = located(address);
    if (!url.isLocalFile() || canRead(url, baseUrl))
        return false;
    const QString path = url.toLocalFile();
    // Con una barra invertida puede ser una ruta de red de Windows escrita sin más.
    return !url.host().isEmpty() || mdhtmlpage::isNetworkPath(path)
           || path.contains(QLatin1Char('\\')) || QFileInfo::exists(path);
}

QVariant load(int type, const QUrl &address, const QUrl &baseUrl)
{
    const QUrl url = located(address);
    if (!isData(url) && !url.isLocalFile())
        return {};
    const bool image = type == QTextDocument::ImageResource;
    if (isForbidden(url, baseUrl))
        return image ? QVariant(mdhtmlpage::blockedImage()) : QVariant(QByteArray(""));
    QByteArray bytes;
    if (isData(url))
        bytes = dataOf(url);
    else if (!canRead(url, baseUrl))
        return {};  // falta: el documento se queda con lo que no sea nulo, y puede aparecer luego
    else
        mdfile::read(url.toLocalFile(), &bytes, nullptr);
    if (bytes.isEmpty())
        return QByteArray("");  // nulo no: Qt lo intentaría por su cuenta
    if (!image)
        return bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::ReadOnly);
    if (!isSvg(&buffer, url))
        return bytes;
    const QImage drawing = mdsvg::image(textOf(bytes));
    return drawing.isNull() ? mdhtmlpage::blockedImage() : drawing;
}

void guardImages(QTextDocument *clone)
{
    const QUrl base = clone->baseUrl();
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); it != b.end(); ++it) {
            const QTextCharFormat format = it.fragment().charFormat();
            if (!format.isImageFormat())
                continue;
            const QUrl name(format.toImageFormat().name());
            const QUrl url = base.resolved(name);
            bool risky = isForbidden(url, base);
            if (!risky && canRead(url, base)) {
                QFile file(located(url).toLocalFile());
                // Con la unidad delante, Qt tomaría el `%23` de la ruta por parte del nombre.
                risky = hasDrive(url) || (file.open(QIODevice::ReadOnly) && isSvg(&file, url));
            } else if (!risky && isData(url)) {
                QByteArray bytes = dataOf(url);
                QBuffer buffer(&bytes);
                buffer.open(QIODevice::ReadOnly);
                risky = isSvg(&buffer, url);
            }
            if (!risky)
                continue;
            // Qt los busca por la dirección completa; con el nombre, si se vuelve a clonar, que
            // entonces pierde la dirección base.
            QVariant image = load(QTextDocument::ImageResource, url, base);
            // Lo que se pone con addResource() no lo decodifica Qt.
            if (const QImage decoded = QImage::fromData(image.toByteArray()); !decoded.isNull())
                image = decoded;
            clone->addResource(QTextDocument::ImageResource, url, image);
            clone->addResource(QTextDocument::ImageResource, name, image);
        }
}

}  // namespace mdresource
