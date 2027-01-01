/// \file
/// \brief Serializador a ODF (.odt): Qt escribe los párrafos con sus estilos y aquí se pone lo
///        que no sabe: la estructura (listas, tablas, encabezados), las casillas y el idioma.

#include "exporters.h"
#include "blockseparators.h"
#include "exportutil.h"

#include <memory>

#include <QBuffer>
#include <QCoreApplication>
#include <QHash>
#include <QMap>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentWriter>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>
#include <QTextTableCell>

// Ver flattenColors.
#include <private/qtextdocument_p.h>
#include <private/qtextformat_p.h>
#include <private/qzipreader_p.h>
#include <private/qzipwriter_p.h>

namespace mdexport {

// --------------------------------------------------------------------------
// ODF
// --------------------------------------------------------------------------

QByteArray odfStylesXml(const Language &language)
{
    // Un default-style de párrafo con el idioma: LibreOffice lo aplica a todo el
    // documento (corrector, separación silábica). Los idiomas asiático/complejo
    // se marcan "zxx" (ninguno) para no confundir al corrector.
    const QString xml = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<office:document-styles"
        " xmlns:office=\"urn:oasis:names:tc:opendocument:xmlns:office:1.0\""
        " xmlns:style=\"urn:oasis:names:tc:opendocument:xmlns:style:1.0\""
        " xmlns:fo=\"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0\""
        " office:version=\"1.2\">\n"
        " <office:styles>\n"
        "  <style:default-style style:family=\"paragraph\">\n"
        "   <style:text-properties fo:language=\"%1\" fo:country=\"%2\""
        " style:language-asian=\"zxx\" style:country-asian=\"none\""
        " style:language-complex=\"zxx\" style:country-complex=\"none\"/>\n"
        "  </style:default-style>\n"
        " </office:styles>\n"
        "</office:document-styles>\n")
        .arg(language.odfLang, language.odfCountry);
    return xml.toUtf8();
}

QByteArray odfMetaXml(const Language &language, const QString &title)
{
    QString meta;
    if (!title.isEmpty())
        meta += QStringLiteral("  <dc:title>%1</dc:title>\n").arg(xmlEsc(title));
    meta += QStringLiteral("  <dc:language>%1-%2</dc:language>\n")
                .arg(language.odfLang, language.odfCountry);
    const QString xml = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<office:document-meta"
        " xmlns:office=\"urn:oasis:names:tc:opendocument:xmlns:office:1.0\""
        " xmlns:dc=\"http://purl.org/dc/elements/1.1/\""
        " xmlns:meta=\"urn:oasis:names:tc:opendocument:xmlns:meta:1.0\""
        " office:version=\"1.2\">\n"
        " <office:meta>\n%1"
        "  <meta:generator>md-editor</meta:generator>\n"
        " </office:meta>\n"
        "</office:document-meta>\n")
        .arg(meta);
    return xml.toUtf8();
}

QByteArray odfManifestWithLanguageFiles(const QByteArray &manifest)
{
    const QString entries = QStringLiteral(
        " <manifest:file-entry manifest:media-type=\"text/xml\""
        " manifest:full-path=\"styles.xml\"/>\n"
        " <manifest:file-entry manifest:media-type=\"text/xml\""
        " manifest:full-path=\"meta.xml\"/>\n");
    QString out = QString::fromUtf8(manifest);
    const int pos = out.indexOf(QStringLiteral("</manifest:manifest>"));
    if (pos >= 0)
        out.insert(pos, entries);
    return out.toUtf8();
}

namespace {

// Medidas en los píxeles del documento (96 por pulgada). La hoja la pone quien abre el archivo: esto
// cabe en una A4 y en una carta con los márgenes de LibreOffice.
constexpr qreal kPageWidth = 640;
constexpr qreal kPageHeight = 860;
constexpr qreal kListIndent = 30;  // lo que sangra Qt cada nivel de lista (8 mm)

struct Image {
    QString href;  // si lleva enlace
    QString alt;
};

struct Prepared {
    QList<Image> images;            // las que salen, en su orden
    QHash<int, QStringList> names;  // las anclas de cada bloque; una imagen no conserva la suya
};

// Qt escribe los colores sin su transparencia, y el tinte de una cita o de un aviso salía macizo. Se
// cambia por el color que se ve sobre el papel. Se hace en los formatos del documento, que así vale
// para párrafos, celdas y letras de una vez.
void flattenColors(QTextDocument *doc)
{
    QTextFormatCollection *formats = QTextDocumentPrivate::get(doc)->formatCollection();
    for (qsizetype i = 0; i < formats->formats.size(); ++i) {
        for (const int property : {int(QTextFormat::BackgroundBrush), int(QTextFormat::ForegroundBrush)}) {
            const QBrush brush = std::as_const(formats->formats).at(i).brushProperty(property);
            const QColor color = brush.color();
            if (brush.style() != Qt::SolidPattern || color.alpha() == 255)
                continue;
            if (color.alpha() == 0 && property == QTextFormat::BackgroundBrush) {
                formats->formats[i].clearProperty(property);
                continue;
            }
            const auto onPaper = [&color](int channel) {
                return 255 - (255 - channel) * color.alpha() / 255;
            };
            formats->formats[i].setProperty(
                property, QBrush(QColor(onPaper(color.red()), onPaper(color.green()),
                                        onPaper(color.blue()))));
        }
    }
}

// Cambia en `doc`, la copia que va a escribir Qt, lo que escribiría mal: el tamaño de los
// encabezados (no pasa el relativo), las imágenes que no caben, las que faltan y las repetidas (dos
// iguales seguidas son un solo fragmento, y no salía ninguna). Un enlace en una imagen deja el
// párrafo sin cerrar, y todo lo de detrás desaparecía: se quita, y se pone luego con lo que
// devuelve, que son las imágenes en su orden.
Prepared prepare(QTextDocument *doc)
{
    struct Edit {
        int start;
        int length;
        QTextCharFormat format;
        bool missing;
    };
    QList<Edit> edits;
    Prepared out;
    int imageCount = 0;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat bf = b.blockFormat();
        const int level = b.textList() ? b.textList()->format().indent() : bf.indent();
        const qreal maxWidth = qMax(kPageWidth - bf.leftMargin() - bf.rightMargin()
                                        - level * kListIndent, kPageWidth / 4);
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            QTextCharFormat format = f.charFormat();
            if (format.isAnchor())
                out.names[b.blockNumber()] << format.anchorNames();
            if (!format.isImageFormat()) {
                // Los mismos pasos que usa Qt en pantalla.
                static const qreal scales[] = {0.7, 0.8, 1.0, 1.2, 1.5, 2.0, 2.4};
                if (!format.hasProperty(QTextFormat::FontSizeAdjustment)
                    || format.hasProperty(QTextFormat::FontPointSize))
                    continue;
                const int step = format.intProperty(QTextFormat::FontSizeAdjustment);
                format.setFontPointSize(doc->defaultFont().pointSizeF()
                                        * scales[qBound(0, step + 2, 6)]);
                edits << Edit{f.position(), f.length(), format, false};
                continue;
            }
            QTextImageFormat image = format.toImageFormat();
            const QImage decoded = decodedImage(image.name(), doc);
            const Image info{image.anchorHref(), image.stringProperty(QTextFormat::ImageAltText)};
            if (!decoded.isNull()) {
                qreal width = image.width() > 0 ? image.width() : decoded.width();
                qreal height = image.height() > 0 ? image.height()
                                                  : width * decoded.height() / decoded.width();
                const qreal scale = qMin(1.0, qMin(maxWidth / width, kPageHeight / height));
                image.setWidth(width * scale);
                image.setHeight(height * scale);
                image.setAnchor(false);
                image.clearProperty(QTextFormat::AnchorHref);
            }
            for (int i = 0; i < f.length(); ++i) {
                if (!decoded.isNull())
                    out.images << info;
                // Para que no se junten. La cuenta sigue de un fragmento a otro: dos iguales con
                // enlaces distintos también se quedan sin nada que las distinga.
                image.setProperty(QTextFormat::UserProperty, imageCount++ % 2);
                edits << Edit{f.position() + i, 1, image, decoded.isNull()};
            }
        }
    }
    QTextCursor c(doc);
    for (auto e = edits.crbegin(); e != edits.crend(); ++e) {
        c.setPosition(e->start);
        c.setPosition(e->start + e->length, QTextCursor::KeepAnchor);
        if (!e->missing) {
            c.setCharFormat(e->format);
            continue;
        }
        QTextCharFormat text;
        if (const QString href = e->format.anchorHref(); !href.isEmpty()) {
            text.setAnchor(true);
            text.setAnchorHref(href);
        }
        c.insertText(missingImageText(e->format.toImageFormat().name(),
                                      e->format.stringProperty(QTextFormat::ImageAltText)), text);
    }
    return out;
}

// El content.xml de Qt, con la estructura puesta de nuevo a partir del documento. La de Qt no vale:
// no cierra una lista antes de una tabla (que desaparecía entera), no escribe encabezados ni el
// número en el que empieza una lista, y saca de ella los demás párrafos de un elemento. De lo suyo se
// toma, por orden, cada párrafo ya escrito y el nombre de los estilos.
class OdfContent
{
public:
    OdfContent(const QTextDocument *doc, const Prepared &prepared) : m_doc(doc), m_prepared(prepared) {}

    QByteArray rebuilt(const QByteArray &fromQt)
    {
        const QString content = QString::fromUtf8(fromQt);
        const QString start = QStringLiteral("<office:text>");
        const qsizetype from = content.indexOf(start) + start.size();
        const qsizetype to = content.lastIndexOf(QLatin1String("</office:text>"));
        // Si Qt lo escribiera de otra manera, mejor lo suyo que nada.
        if (from < start.size() || to < from || !read(content.mid(from, to - from)))
            return fromQt;
        writeContents(m_doc->rootFrame()->begin());
        closeLists(0);
        QString head = content.left(from);
        QString styles;
        for (auto it = m_startStyles.cbegin(); it != m_startStyles.cend(); ++it)
            styles += styleStartingAt(head, it.key(), it.value());
        head.replace(QLatin1String("</office:automatic-styles>"),
                     styles
                         + QStringLiteral("<style:style style:name=\"mdRule\" style:family=\"paragraph\">"
                                    "<style:paragraph-properties fo:border-bottom=\"0.75pt solid"
                                    " #808080\"/></style:style></office:automatic-styles>"));
        return (head + m_out + content.mid(to)).toUtf8();
    }

private:
    struct Paragraph {
        QString attributes;
        QString inner;
        QString cell;  // atributo con el estilo de la celda en la que está
    };
    struct OpenList {
        const QTextList *list = nullptr;  // nulo: un nivel que el documento se salta
        bool item = false;                // ¿hay un elemento abierto?
    };

    bool read(const QString &body)
    {
        static const QRegularExpression tagRe(QStringLiteral(
            "<(text:p|text:list|table:table|table:table-cell)((?: [^>]*?)?)(/?)>"));
        static const QRegularExpression listStyleRe(QStringLiteral("text:style-name=\"([^\"]*)\""));
        static const QRegularExpression cellStyleRe(QStringLiteral(" table:style-name=\"[^\"]*\""));
        QString listStyle;
        QString cellStyle;
        QTextBlock block = m_doc->begin();
        auto it = tagRe.globalMatch(body);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            const QString tag = m.captured(1);
            if (tag == QLatin1String("text:list")) {
                if (const auto style = listStyleRe.match(m.captured(2)); style.hasMatch())
                    listStyle = style.captured(1);
            } else if (tag == QLatin1String("table:table-cell")) {
                cellStyle = cellStyleRe.match(m.captured(2)).captured();
            } else if (tag == QLatin1String("table:table")) {
                // Con sus columnas, que van delante de la primera fila.
                const qsizetype end = body.indexOf(QLatin1String("<table:table-row"), m.capturedEnd());
                if (end < 0)
                    return false;
                m_tables << body.mid(m.capturedStart(), end - m.capturedStart()).trimmed();
            } else {
                if (!block.isValid())
                    return false;
                Paragraph paragraph{m.captured(2), QString(), cellStyle};
                if (m.captured(3).isEmpty()) {
                    const qsizetype end = body.indexOf(QLatin1String("</text:p>"), m.capturedEnd());
                    paragraph.inner = body.mid(m.capturedEnd(), end - m.capturedEnd());
                }
                m_paragraphs << paragraph;
                if (block.textList() && !m_listStyles.contains(block.textList()))
                    m_listStyles.insert(block.textList(), listStyle);
                block = block.next();
            }
        }
        return !block.isValid();
    }

    // Copia del estilo de lista `name`, el de Qt, que empieza en otro número. LibreOffice mira el del
    // elemento, y otros programas, este.
    static QString styleStartingAt(const QString &head, const QString &newName, int start)
    {
        const QString name = newName.section(QLatin1Char('-'), 0, 0);
        const qsizetype from =
            head.indexOf(QStringLiteral("<text:list-style style:name=\"%1\"").arg(name));
        const QString close = QStringLiteral("</text:list-style>");
        const qsizetype to = head.indexOf(close, from);
        if (from < 0 || to < 0)
            return QString();
        return head.mid(from, to + close.size() - from)
            .replace(QStringLiteral("style:name=\"%1\"").arg(name),
                     QStringLiteral("style:name=\"%1\"").arg(newName))
            .replace(QLatin1String("<text:list-level-style-number "),
                     QStringLiteral("<text:list-level-style-number text:start-value=\"%1\" ")
                         .arg(start));
    }

    void writeContents(QTextFrame::iterator it)
    {
        const QTextFrame *previous = nullptr;
        for (; !it.atEnd(); ++it) {
            QTextFrame *frame = it.currentFrame();
            if (!frame)
                writeBlock(it.currentBlock());
            else if (frame != previous) {
                if (auto *table = qobject_cast<QTextTable *>(frame))
                    writeTable(table);
                else
                    writeContents(frame->begin());
            }
            previous = frame;
        }
    }

    void writeTable(QTextTable *table)
    {
        closeLists(0);  // en ODF una lista no puede tener tablas dentro
        m_out += m_tables.value(m_nextTable++);
        for (int r = 0; r < table->rows(); ++r) {
            m_out += QStringLiteral("<table:table-row>");
            for (int c = 0; c < table->columns(); ++c) {
                const QTextTableCell cell = table->cellAt(r, c);
                if (cell.row() != r || cell.column() != c) {
                    m_out += QStringLiteral("<table:covered-table-cell/>");
                    continue;
                }
                const int first = cell.firstCursorPosition().blockNumber();
                m_out += QStringLiteral("<table:table-cell") + m_paragraphs.at(first).cell;
                if (cell.columnSpan() > 1)
                    m_out += QStringLiteral(" table:number-columns-spanned=\"%1\"")
                                 .arg(cell.columnSpan());
                if (cell.rowSpan() > 1)
                    m_out += QStringLiteral(" table:number-rows-spanned=\"%1\"").arg(cell.rowSpan());
                m_out += QLatin1Char('>');
                writeContents(cell.begin());
                closeLists(0);
                m_out += QStringLiteral("</table:table-cell>");
            }
            m_out += QStringLiteral("</table:table-row>\n");
        }
        m_out += QStringLiteral("</table:table>\n");
    }

    void closeLists(qsizetype depth)
    {
        while (m_open.size() > depth) {
            closeItem();
            m_out += QStringLiteral("</text:list>\n");
            m_open.removeLast();
        }
    }

    void closeItem()
    {
        if (m_open.last().item)
            m_out += QStringLiteral("</text:list-item>");
        m_open.last().item = false;
    }

    // Empieza un elemento de lista, abriendo y cerrando las que hagan falta.
    void openItem(const QTextBlock &block)
    {
        const QTextList *list = block.textList();
        const qsizetype depth = qMax(1, list->format().indent());
        closeLists(m_open.size() >= depth && m_open.at(depth - 1).list != list ? depth - 1 : depth);
        // Cada `text:list` empieza en 1. La que se ha tenido que cerrar por una tabla sigue por
        // donde iba.
        QString style = m_listStyles.value(list);
        QString start;
        if (m_open.size() < depth && isOrderedList(list)) {
            const int number = list->itemNumber(block) + list->format().start();
            start = QStringLiteral(" text:start-value=\"%1\"").arg(number);
            if (number != 1) {
                style += QStringLiteral("-%1").arg(number);
                m_startStyles.insert(style, number);
            }
        }
        while (m_open.size() < depth) {
            if (!m_open.isEmpty() && !m_open.last().item) {
                m_out += QStringLiteral("<text:list-item>");
                m_open.last().item = true;
            }
            const bool own = m_open.size() == depth - 1;
            m_out += QStringLiteral("<text:list text:style-name=\"%1\">").arg(style);
            m_open << OpenList{own ? list : nullptr, false};
        }
        closeItem();
        m_out += QStringLiteral("<text:list-item%1>").arg(start);
        m_open.last().item = true;
    }

    void writeBlock(const QTextBlock &block)
    {
        const QTextBlockFormat format = block.blockFormat();
        if (block.textList())
            openItem(block);
        else  // lo demás de un elemento sigue dentro de él; lo dice su sangría
            closeLists(qMax(0, format.indent()));

        Paragraph paragraph = m_paragraphs.at(block.blockNumber());
        if (format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
            paragraph.attributes = QStringLiteral(" text:style-name=\"mdRule\"");
        const int level = format.headingLevel();
        const QString tag = level > 0 ? QStringLiteral("text:h") : QStringLiteral("text:p");
        m_out += QLatin1Char('<') + tag + paragraph.attributes;
        if (level > 0)
            m_out += QStringLiteral(" text:outline-level=\"%1\"").arg(level);
        m_out += QLatin1Char('>') + bookmarks(block);
        if (block.textList() && format.marker() == QTextBlockFormat::MarkerType::Checked)
            m_out += QStringLiteral("☒ ");
        else if (block.textList() && format.marker() == QTextBlockFormat::MarkerType::Unchecked)
            m_out += QStringLiteral("☐ ");
        m_out += withImages(paragraph.inner) + QStringLiteral("</%1>\n").arg(tag);
    }

    QString bookmarks(const QTextBlock &block) const
    {
        QStringList names = m_prepared.names.value(block.blockNumber());
        names.removeDuplicates();
        QString out;
        for (const QString &name : std::as_const(names))
            out += QStringLiteral("<text:bookmark text:name=\"%1\"/>").arg(xmlEsc(name));
        return out;
    }

    // Pone a cada imagen su descripción y su enlace.
    QString withImages(const QString &inner)
    {
        static const QString close = QStringLiteral("</draw:frame>");
        static const QString open = QStringLiteral("<draw:frame");
        QString out;
        qsizetype last = 0;
        for (qsizetype at = inner.indexOf(open); at >= 0; at = inner.indexOf(open, last)) {
            const qsizetype end = inner.indexOf(close, at);
            if (end < 0)
                break;
            const Image image = m_prepared.images.value(m_nextImage++);
            // Qt la llama como su archivo, y LibreOffice solo enseña una de las que se llaman igual.
            static const QRegularExpression nameRe(QStringLiteral("draw:name=\"[^\"]*\""));
            QString frame = inner.mid(at, end - at);
            frame.replace(nameRe, QStringLiteral("draw:name=\"Image%1\"").arg(m_nextImage));
            if (!image.alt.isEmpty())
                frame += QStringLiteral("<svg:desc>%1</svg:desc>").arg(xmlEsc(image.alt));
            frame += close;
            if (!image.href.isEmpty())
                frame = QStringLiteral("<draw:a xlink:type=\"simple\" xlink:href=\"%1\">%2</draw:a>")
                            .arg(xmlEsc(image.href), frame);
            out += inner.mid(last, at - last) + frame;
            last = end + close.size();
        }
        return out + inner.mid(last);
    }

    const QTextDocument *m_doc;
    Prepared m_prepared;
    QList<Paragraph> m_paragraphs;  // uno por bloque del documento
    QStringList m_tables;           // la etiqueta de cada tabla, con sus columnas
    QHash<const QTextList *, QString> m_listStyles;
    QMap<QString, int> m_startStyles;  // los estilos de lista que hay que añadir
    QList<OpenList> m_open;
    QString m_out;
    int m_nextTable = 0;
    int m_nextImage = 0;
};

}  // namespace

bool writeOdf(const QTextDocument *doc, const QString &path, const Language &language,
              const QString &title, QString *error)
{
    // 1) Qt genera el ODT base (sin idioma) en memoria.
    const std::unique_ptr<QTextDocument> copy(doc->clone());
    copy->setBaseUrl(doc->baseUrl());  // clone() no la copia
    mdseparator::restoreFirstItem(doc, copy.get());
    const Prepared prepared = prepare(copy.get());
    flattenColors(copy.get());
    QByteArray odt;
    {
        QBuffer buffer(&odt);
        buffer.open(QIODevice::WriteOnly);
        QTextDocumentWriter writer(&buffer, "ODF");
        if (!writer.write(copy.get())) {
            if (error)
                *error = QString::fromUtf8(QT_TRANSLATE_NOOP("MainWindow", "QTextDocumentWriter falló al generar el ODF."));
            return false;
        }
    }

    // 2) Reempaqueta añadiendo styles.xml y meta.xml con el idioma, y la entrada
    //    correspondiente en el manifest. mimetype va primero y sin comprimir.
    QBuffer in(&odt);
    in.open(QIODevice::ReadOnly);
    QZipReader reader(&in);
    return writePackage(
        path, QT_TRANSLATE_NOOP("MainWindow", "Error al escribir el paquete ODF."), error,
        [&](QZipWriter &writer) {
            const QList<QZipReader::FileInfo> files = reader.fileInfoList();
            for (const QZipReader::FileInfo &fi : files) {
                if (!fi.isFile)
                    continue;
                QByteArray data = reader.fileData(fi.filePath);
                if (fi.filePath == QLatin1String("META-INF/manifest.xml"))
                    data = odfManifestWithLanguageFiles(data);
                else if (fi.filePath == QLatin1String("content.xml"))
                    data = OdfContent(copy.get(), prepared).rebuilt(data);
                writer.setCompressionPolicy(fi.filePath == QLatin1String("mimetype")
                                                ? QZipWriter::NeverCompress
                                                : QZipWriter::AutoCompress);
                writer.addFile(fi.filePath, data);
            }
            writer.setCompressionPolicy(QZipWriter::AutoCompress);
            writer.addFile(QStringLiteral("styles.xml"), odfStylesXml(language));
            writer.addFile(QStringLiteral("meta.xml"), odfMetaXml(language, title));
        });
}

}  // namespace mdexport
