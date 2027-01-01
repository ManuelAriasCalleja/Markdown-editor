/// \file
/// \brief Implementación de las piezas compartidas por los serializadores.

#include "exportutil.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>
#include <QUrl>
#include <QVariant>
#include <QXmlStreamReader>

#include <algorithm>
#include <memory>

#include <private/qzipwriter_p.h>

#include "blockseparators.h"
#include "localresource.h"
#include "sentinels.h"
#include "typography.h"

namespace mdexport {

bool isCodeLine(const QTextBlock &block)
{
    const QTextBlockFormat bf = block.blockFormat();
    if (bf.hasProperty(QTextFormat::BlockCodeFence))
        return true;
    if (!bf.nonBreakableLines())
        return false;
    // Un `<pre>` no lleva fontFixedPitch: Qt solo le cambia la familia.
    const QTextBlock::iterator first = block.begin();
    const QTextCharFormat cf = first.atEnd() ? block.charFormat() : first.fragment().charFormat();
    const QStringList families = cf.fontFamilies().toStringList();
    return cf.fontFixedPitch()
           || std::any_of(families.cbegin(), families.cend(), [](const QString &family) {
                  return family.contains(QLatin1String("mono"), Qt::CaseInsensitive)
                         || family.startsWith(QLatin1String("courier"), Qt::CaseInsensitive);
              });
}

bool isOrderedList(const QTextList *list)
{
    const int style = list->format().style();
    return style <= QTextListFormat::ListDecimal && style >= QTextListFormat::ListUpperRoman;
}

QString localFileFor(const QString &name, const QUrl &baseUrl)
{
    QUrl u(name);
    if (u.isRelative())
        u = baseUrl.resolved(u);
    if (!u.isRelative())
        u = mdresource::located(u);  // `C:/x%231.png`
    if (u.isLocalFile()) {
        if (mdresource::canRead(u, baseUrl))
            return u.toLocalFile();
    }
    // Por si era ya una ruta de sistema de ficheros. Una relativa se buscaría en el directorio de
    // trabajo, donde puede haber otra imagen con ese nombre.
    if (QDir::isAbsolutePath(name) && mdresource::canRead(QUrl::fromLocalFile(name), baseUrl))
        return name;
    return QString();
}

QString imageMediaType(const QString &extension)
{
    static const QHash<QString, QString> types = {
        {QStringLiteral("png"), QStringLiteral("image/png")},
        {QStringLiteral("jpg"), QStringLiteral("image/jpeg")},
        {QStringLiteral("jpeg"), QStringLiteral("image/jpeg")},
        {QStringLiteral("gif"), QStringLiteral("image/gif")},
        {QStringLiteral("webp"), QStringLiteral("image/webp")},
        {QStringLiteral("svg"), QStringLiteral("image/svg+xml")},
        {QStringLiteral("bmp"), QStringLiteral("image/bmp")},
        {QStringLiteral("tif"), QStringLiteral("image/tiff")},
        {QStringLiteral("tiff"), QStringLiteral("image/tiff")},
    };
    return types.value(extension.toLower(), QStringLiteral("image/png"));
}

// La extensión que le corresponde a una imagen por su contenido; vacía si no se reconoce. No se
// pregunta a QImageReader: solo conoce los formatos cuyos plugins están instalados, y un WebP o un
// PDF valen para el destino aunque Qt no sepa pintarlos.
static QString imageFormatOf(const QByteArray &bytes)
{
    if (bytes.startsWith("\x89PNG\r\n"))
        return QStringLiteral("png");
    if (bytes.startsWith("\xFF\xD8\xFF"))
        return QStringLiteral("jpg");
    if (bytes.startsWith("GIF8"))
        return QStringLiteral("gif");
    if (bytes.startsWith("RIFF") && bytes.mid(8, 4) == "WEBP")
        return QStringLiteral("webp");
    if (bytes.startsWith("%PDF-"))
        return QStringLiteral("pdf");
    QXmlStreamReader xml(bytes);
    if (xml.readNextStartElement() && xml.name() == QLatin1String("svg"))
        return QStringLiteral("svg");
    return QString();
}

QImage decodedImage(const QString &name, const QTextDocument *doc)
{
    if (name.isEmpty() || !doc)
        return {};
    const QVariant res = doc->resource(QTextDocument::ImageResource, QUrl(name));
    const QImage img = qvariant_cast<QImage>(res);
    return img.isNull() ? qvariant_cast<QPixmap>(res).toImage() : img;
}

ImageData imageData(const QString &name, const QTextDocument *doc,
                    const QStringList &keepFormats)
{
    if (name.isEmpty() || !doc)
        return {};

    const QString local = keepFormats.isEmpty() ? QString() : localFileFor(name, doc->baseUrl());
    if (QFile in(local); !local.isEmpty() && in.open(QIODevice::ReadOnly)) {
        const QByteArray bytes = in.readAll();
        const QString format = imageFormatOf(bytes);
        if (keepFormats.contains(format))
            return {bytes, format, imageMediaType(format)};
    }

    // Rasterizado: el documento resuelve la ruta relativa y decodifica el formato
    // (incluido el SVG, con el mismo plugin que lo pinta en el editor).
    const QImage img = decodedImage(name, doc);
    if (img.isNull())
        return {};

    QByteArray png;
    QBuffer buf(&png);
    buf.open(QIODevice::WriteOnly);
    img.save(&buf, "PNG");
    if (png.isEmpty())
        return {};
    return {png, QStringLiteral("png"), QStringLiteral("image/png")};
}

QString missingImageText(const QString &name, const QString &alt)
{
    QString text = alt.simplified();
    if (text.isEmpty() && !name.startsWith(QLatin1String("data:")))
        text = QFileInfo(name).fileName();
    return text.isEmpty() ? QString() : QStringLiteral("[%1]").arg(text);
}

namespace {

// La tabla con la que empieza un elemento de lista, si Qt ha puesto el número o la viñeta en su primera
// celda: el `<li>` queda ahí dentro, y los siguientes, sin lista.
QTextTable *tableHoldingItem(const QTextBlock &block)
{
    const QTextList *list = block.textList();
    QTextTable *table = list ? QTextCursor(block).currentTable() : nullptr;
    if (!table || table->cellAt(0, 0).firstPosition() != block.position())
        return nullptr;
    const auto isOutside = [table](const QTextBlock &item) {
        return item.position() < table->firstPosition() || item.position() > table->lastPosition();
    };
    return isOutside(list->item(0)) || isOutside(list->item(list->count() - 1)) ? table : nullptr;
}

// Pone el número delante de la tabla, en un elemento vacío, que es donde está en el Markdown.
void moveItemBefore(QTextTable *table)
{
    QTextCursor cell = table->cellAt(0, 0).firstCursorPosition();
    const QTextBlockFormat item = cell.blockFormat();
    QTextCursor before(cell);
    before.setPosition(table->firstPosition() - 1);
    if (before.position() == 0)  // el bloque que hay siempre delante de una tabla
        before.setBlockFormat(item);
    else
        before.insertBlock(item, QTextCharFormat());
    // Con algo dentro: los párrafos vacíos que tocan una tabla Qt no los escribe.
    before.insertText(QString(mdsentinel::kItemFiller), QTextCharFormat());
    QTextBlockFormat plain = item;
    plain.setObjectIndex(-1);
    plain.clearProperty(QTextFormat::BlockMarker);
    cell.setBlockFormat(plain);
}

}  // namespace

QString htmlOf(const QTextDocument *doc)
{
    // Una regla que es un elemento de lista: Qt deja el `<li` a medias y la lista sin cerrar. Se
    // escribe como un elemento con una marca de texto, que ningún documento lleva.
    std::unique_ptr<QTextDocument> copy;
    const auto makeCopy = [&] {
        if (copy)
            return;
        copy.reset(doc->clone());
        mdseparator::restoreFirstItem(doc, copy.get());
    };
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (!b.textList()
            || !b.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
            continue;
        makeCopy();
        QTextCursor c(copy->findBlockByNumber(b.blockNumber()));
        QTextBlockFormat format = c.blockFormat();  // el del original apunta a otra lista
        format.clearProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        c.setBlockFormat(format);
        c.insertText(QString(mdsentinel::kBlockSeparator), QTextCharFormat());
    }
    // Un elemento vacío con una tabla detrás es el que empieza por ella. Si es lo primero del documento,
    // Qt no lo escribe, y la lista se quedaba sin abrir.
    const auto isTableItem = [](const QTextBlock &b) {
        return b.textList() && b.text().isEmpty() && !QTextCursor(b).currentTable()
               && QTextCursor(b.next()).currentTable();
    };
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (tableHoldingItem(b) || isTableItem(b)) {
            makeCopy();
            break;
        }
    for (QTextBlock b = copy ? copy->begin() : QTextBlock(); b.isValid(); b = b.next())
        if (QTextTable *table = tableHoldingItem(b)) {
            moveItemBefore(table);
            b = table->cellAt(0, 0).firstCursorPosition().block();
        } else if (isTableItem(b)) {
            QTextCursor(b).insertText(QString(mdsentinel::kItemFiller), QTextCharFormat());
        }
    QString html = (copy ? copy.get() : doc)->toHtml();
    mdtypography::fixTableBorders(html);
    if (copy) {
        static const QRegularExpression ruleRe(
            QStringLiteral("(?:<span[^>]*>)?%1(?:</span>)?").arg(mdsentinel::kBlockSeparator));
        html.replace(ruleRe, QStringLiteral("<hr />"));
        static const QRegularExpression fillerRe(
            QStringLiteral("(?:<span[^>]*>)?%1(?:</span>)?").arg(mdsentinel::kItemFiller));
        html.remove(fillerRe);
    }

    // De las anclas de un texto Qt solo escribe la primera, y a un encabezado pueden llegar varias:
    // la que le puso el autor y la de su título. Van por orden, que un nombre puede repetirse.
    QList<QStringList> names;
    bool several = false;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat format = it.fragment().charFormat();
            if (!format.isAnchor() || format.anchorNames().isEmpty())
                continue;
            names << format.anchorNames();
            several = several || names.last().size() > 1;
        }
    if (!several)
        return html;
    static const QRegularExpression anchorRe(QStringLiteral("<a name=\"([^\"]*)\"></a>"));
    QString out;
    qsizetype last = 0;
    qsizetype next = 0;
    auto it = anchorRe.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += QStringView(html).mid(last, m.capturedEnd() - last);
        last = m.capturedEnd();
        while (next < names.size() && names.at(next).first().toHtmlEscaped() != m.captured(1))
            ++next;
        const QStringList all = names.value(next++);
        for (qsizetype i = 1; i < all.size(); ++i)
            out += QStringLiteral("<a name=\"%1\"></a>").arg(all.at(i).toHtmlEscaped());
    }
    return out + html.mid(last);
}

QString replaceImageSources(const QString &html,
                            const std::function<QString(const QString &)> &replacement)
{
    // De una pasada: sustituyendo una tras otra, el resultado de una podía ser el nombre de la
    // siguiente (`images/image1.png`), y se intercambiaban.
    static const QRegularExpression imgRe(QStringLiteral("(<img src=\")([^\"]+)(?=\")"));
    QString out;
    qsizetype last = 0;
    auto it = imgRe.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        QString name = m.captured(2);
        name.replace(QLatin1String("&lt;"), QLatin1String("<"))
            .replace(QLatin1String("&gt;"), QLatin1String(">"))
            .replace(QLatin1String("&quot;"), QLatin1String("\""))
            .replace(QLatin1String("&amp;"), QLatin1String("&"));
        const QString src = replacement(name);
        out += html.mid(last, m.capturedStart(2) - last) + (src.isEmpty() ? m.captured(2) : src);
        last = m.capturedEnd(2);
    }
    return out + html.mid(last);
}

bool writePackage(const QString &path, const char *zipError, QString *error,
                  const std::function<void(QZipWriter &)> &fill)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    QZipWriter zip(&buffer);
    fill(zip);
    zip.close();
    if (zip.status() != QZipWriter::NoError) {
        if (error)
            *error = QString::fromUtf8(zipError);
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

QString xmlChars(const QString &s)
{
    QString o;
    o.reserve(s.size());
    for (qsizetype i = 0; i < s.size(); ++i) {
        const QChar c = s.at(i);
        const char16_t u = c.unicode();
        if ((u < 0x20 && u != u'\t' && u != u'\n' && u != u'\r') || u == 0xFFFE || u == 0xFFFF)
            continue;
        if (c.isHighSurrogate()) {  // un par válido viaja entero; suelto, fuera
            if (i + 1 < s.size() && s.at(i + 1).isLowSurrogate()) {
                o += c;
                o += s.at(++i);
            }
            continue;
        }
        if (c.isLowSurrogate())  // suplente bajo huérfano
            continue;
        o += c;
    }
    return o;
}

QString xmlEsc(const QString &s)
{
    return xmlChars(s).toHtmlEscaped().replace(QLatin1Char('\''), QLatin1String("&apos;"));
}

}  // namespace mdexport
