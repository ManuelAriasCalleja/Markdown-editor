/// \file
/// \brief Serializador a DOCX (.docx, OOXML WordprocessingML): un ZIP de XML propio,
///        sin dependencias externas (Qt no sabe escribir DOCX).

#include "exporters.h"
#include "exportutil.h"
#include "tableedit.h"

#include <QCoreApplication>
#include <QHash>
#include <QImage>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>
#include <QTextTableCell>

#include <utility>
#include <private/qzipwriter_p.h>

namespace mdexport {

// --------------------------------------------------------------------------
// DOCX (OOXML WordprocessingML)
// --------------------------------------------------------------------------

namespace {

constexpr qint64 kEmuPerPx = 9525;       // 1 px = 9525 EMU
constexpr qint64 kMaxImageCx = 5731200;  // ancho útil A4 con márgenes de 1"
// Alto útil (pgSz 16838 − 2×pgMar 1440), menos un 10 %: el interlineado también agranda la línea de
// la imagen, y si no cabe entera en la página se corta.
constexpr qint64 kMaxImageCy = 7976000;
constexpr qint64 kEmuPerTwip = 635;
// Lo que se sangra cada nivel de lista o de cita, en twips.
constexpr int kIndentTwips = 720;
constexpr int kMaxLevels = 9;  // los que define numbering.xml
constexpr int kBulletNumId = 1;
constexpr int kOrderedNumId = 2;  // las numeradas, si no se recogen sus números
// El mismo ancho útil en twips (pgSz 11906 − 2×pgMar 1440), para repartirlo entre
// las columnas de una tabla.
constexpr int kUsableWidthTwips = 9026;

// La sangría de un bloque, en twips: la de las citas y las listas en las que está.
int indentOf(const QTextBlock &block)
{
    const QTextBlockFormat bf = block.blockFormat();
    const int level = block.textList() ? qMax(1, block.textList()->format().indent()) : bf.indent();
    return kIndentTwips
           * (bf.intProperty(QTextFormat::BlockQuoteLevel) + qBound(0, level, kMaxLevels));
}

// Convierte un QTextDocument a OOXML: párrafos, encabezados, formato de carácter
// (negrita/cursiva/subrayado/tachado/código + super/subíndice de las fórmulas),
// enlaces, listas, citas, tablas, reglas e imágenes embebidas. El estado mutable
// (las imágenes y los enlaces registrados, con sus rId) vive aquí.
class DocxWriter
{
public:
    DocxWriter(const QTextDocument *doc, QList<DocxImage> *images,
               QList<DocxHyperlink> *hyperlinks, QList<DocxNumbering> *numberings)
        : m_doc(doc), m_images(images), m_hyperlinks(hyperlinks), m_numberings(numberings) {}

    QString document(const QString &title);

private:
    QString paragraph(const QString &pPr, const QString &runs) const;
    QString blockProps(const QTextBlock &block);
    QString runsForBlock(const QTextBlock &block, bool ignoreBold);
    QString runProps(const QTextCharFormat &cf, bool ignoreBold, bool asLink, bool code) const;
    QString makeRun(const QString &text, const QString &rPr) const;
    QString imageRun(const QTextCharFormat &cf, int indent);
    QString bookmarks(const QTextCharFormat &cf);
    void collectBookmarks();
    int numIdFor(const QTextBlock &item);
    QString linkRelationshipId(const QString &href);
    QString tableXml(QTextTable *table);
    QString nextRelationshipId() { return QStringLiteral("rId%1").arg(m_nextRelId++); }

    const QTextDocument *m_doc;
    QList<DocxImage> *m_images;            // nulo = omitir imágenes
    QList<DocxHyperlink> *m_hyperlinks;    // nulo = enlaces sin destino
    QList<DocxNumbering> *m_numberings;    // nulo = una sola numeración para todas
    struct Count {
        int numId = 0;
        int next = 0;  // el número que llevaría en Word el siguiente elemento
    };
    QHash<const QTextList *, Count> m_counts;
    QHash<QString, QString> m_bookmarks;   // del nombre de un ancla al de su marcador
    QSet<QString> m_written;               // los marcadores ya puestos
    int m_docPrId = 1;                     // id de cada <wp:docPr> (debe ser único)
    int m_nextRelId = 3;                   // rId1 = styles.xml, rId2 = numbering.xml
};

QString DocxWriter::paragraph(const QString &pPr, const QString &runs) const
{
    QString o = QStringLiteral("<w:p>");
    if (!pPr.isEmpty())
        o += QStringLiteral("<w:pPr>") + pPr + QStringLiteral("</w:pPr>");
    o += runs + QStringLiteral("</w:p>\n");
    return o;
}

QString DocxWriter::makeRun(const QString &text, const QString &rPr) const
{
    // Los saltos suaves (\n, U+2028) dentro de un fragmento van como <w:br/>.
    static const QRegularExpression breaks(QStringLiteral("[\\n\\x{2028}]"));
    const QStringList parts = text.split(breaks);
    QString inner;
    for (int i = 0; i < parts.size(); ++i) {
        if (i > 0)
            inner += QStringLiteral("<w:br/>");
        inner += QStringLiteral("<w:t xml:space=\"preserve\">") + xmlEsc(parts.at(i))
                 + QStringLiteral("</w:t>");
    }
    return QStringLiteral("<w:r>") + rPr + inner + QStringLiteral("</w:r>");
}

QString DocxWriter::runProps(const QTextCharFormat &cf, bool ignoreBold, bool asLink,
                             bool code) const
{
    // El orden de los hijos de <w:rPr> lo fija el esquema (CT_RPr): rStyle, rFonts,
    // b, i, strike, color, u, vertAlign. Los consumidores tolerantes lo perdonan;
    // conviene no depender de ello.
    QString p;
    if (asLink)  // estilo de carácter «Hyperlink» (azul subrayado), como Word
        p += QStringLiteral("<w:rStyle w:val=\"Hyperlink\"/>");
    if (code || cf.fontFixedPitch())
        p += QStringLiteral("<w:rFonts w:ascii=\"Courier New\" w:hAnsi=\"Courier New\""
                            " w:cs=\"Courier New\"/>");
    if (!ignoreBold && cf.fontWeight() >= QFont::Bold)
        p += QStringLiteral("<w:b/>");
    if (cf.fontItalic())
        p += QStringLiteral("<w:i/>");
    if (cf.fontStrikeOut())
        p += QStringLiteral("<w:strike/>");
    // El resaltado del código. En el resto, los colores son los de la pantalla.
    if (code && cf.foreground().style() == Qt::SolidPattern)
        p += QStringLiteral("<w:color w:val=\"%1\"/>")
                 .arg(cf.foreground().color().name().mid(1).toUpper());
    if (cf.fontUnderline() && !asLink)
        p += QStringLiteral("<w:u w:val=\"single\"/>");
    const QTextCharFormat::VerticalAlignment va = cf.verticalAlignment();
    if (va == QTextCharFormat::AlignSuperScript)
        p += QStringLiteral("<w:vertAlign w:val=\"superscript\"/>");  // super/subíndice de fórmulas
    else if (va == QTextCharFormat::AlignSubScript)
        p += QStringLiteral("<w:vertAlign w:val=\"subscript\"/>");
    return p.isEmpty() ? QString()
                       : QStringLiteral("<w:rPr>") + p + QStringLiteral("</w:rPr>");
}

QString DocxWriter::imageRun(const QTextCharFormat &cf, int indent)
{
    if (!m_images)
        return QString();
    const QString name = cf.toImageFormat().name();
    if (name.isEmpty())
        return QString();
    const QString alt = cf.stringProperty(QTextFormat::ImageAltText);

    // Siempre PNG: `[Content_Types].xml` solo declara esa extensión, así que meter
    // los bytes originales de un JPEG dejaría el paquete incoherente. El clon de
    // exportación trae la baseUrl, así que las rutas relativas se resuelven desde
    // disco; si no se obtiene la imagen, queda lo que la describe.
    const ImageData image = imageData(name, m_doc, {});
    if (image.isNull()) {
        const QString text = missingImageText(name, alt);
        return text.isEmpty() ? QString() : makeRun(text, QString());
    }
    const QByteArray png = image.bytes;

    // El tamaño en EMU sale de los píxeles, así que hace falta decodificarla.
    const QImage img = QImage::fromData(png, "PNG");
    if (img.isNull())
        return QString();

    const int index = m_images->size() + 1;
    const QString rId = nextRelationshipId();
    m_images->append({QStringLiteral("media/image%1.png").arg(index), png, rId});

    // Se encoge para que quepa en la página, en las dos direcciones y sin perder la proporción.
    const qint64 width = static_cast<qint64>(img.width()) * kEmuPerPx;
    const qint64 height = static_cast<qint64>(img.height()) * kEmuPerPx;
    const qint64 maxWidth = qMax(kMaxImageCx - indent * kEmuPerTwip, kMaxImageCx / 4);
    qint64 cx = width;
    qint64 cy = height;
    if (cx > maxWidth) {
        cy = height * maxWidth / width;
        cx = maxWidth;
    }
    if (cy > kMaxImageCy) {
        cx = width * kMaxImageCy / height;
        cy = kMaxImageCy;
    }
    const int id = m_docPrId++;
    // El `w:hyperlink` que la envuelve no le basta a LibreOffice.
    const QString href = cf.anchorHref();
    const QString linkId = href.isEmpty() || href.startsWith(QLatin1Char('#'))
                               ? QString() : linkRelationshipId(href);
    const QString click =
        linkId.isEmpty() ? QString() : QStringLiteral("<a:hlinkClick r:id=\"%1\"/>").arg(linkId);
    return QStringLiteral(
        "<w:r><w:drawing><wp:inline distT=\"0\" distB=\"0\" distL=\"0\" distR=\"0\">"
        "<wp:extent cx=\"%1\" cy=\"%2\"/>"
        "<wp:docPr id=\"%3\" name=\"Picture %3\" descr=\"%6\">%7</wp:docPr>"
        "<a:graphic><a:graphicData uri=\"http://schemas.openxmlformats.org/drawingml/2006/picture\">"
        "<pic:pic><pic:nvPicPr><pic:cNvPr id=\"%3\" name=\"image%4.png\"/><pic:cNvPicPr/>"
        "</pic:nvPicPr><pic:blipFill><a:blip r:embed=\"%5\"/>"
        "<a:stretch><a:fillRect/></a:stretch></pic:blipFill>"
        "<pic:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"%1\" cy=\"%2\"/></a:xfrm>"
        "<a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></pic:spPr></pic:pic>"
        "</a:graphicData></a:graphic></wp:inline></w:drawing></w:r>")
        .arg(QString::number(cx), QString::number(cy), QString::number(id),
             QString::number(index), rId, xmlEsc(alt), click);
}

// Un enlace en OOXML apunta a una RELACIÓN externa (`w:hyperlink r:id=…`), como
// escribe Word. La alternativa —el campo `w:fldSimple w:instr=" HYPERLINK … "`—
// la entiende Word, pero otros consumidores (Pandoc, y con él la reimportación de
// la propia app) descartan el campo ENTERO, texto visible incluido: el enlace y
// su rótulo desaparecían del documento. Los destinos repetidos comparten rId.
QString DocxWriter::linkRelationshipId(const QString &href)
{
    if (!m_hyperlinks)
        return QString();
    for (const DocxHyperlink &link : std::as_const(*m_hyperlinks)) {
        if (link.target == href)
            return link.relationshipId;
    }
    const QString rId = nextRelationshipId();
    m_hyperlinks->append({rId, href});
    return rId;
}

// Los sitios a los que salta algún enlace del documento. Un marcador de Word no admite cualquier
// nombre (ni guiones ni más de 40 letras), así que se numeran.
void DocxWriter::collectBookmarks()
{
    QSet<QString> wanted;
    QStringList names;
    for (QTextBlock b = m_doc->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat cf = it.fragment().charFormat();
            if (cf.anchorHref().startsWith(QLatin1Char('#')))
                wanted.insert(cf.anchorHref().mid(1));
            if (cf.isAnchor())
                names << cf.anchorNames();
        }
    for (const QString &name : std::as_const(names))
        if (wanted.contains(name) && !m_bookmarks.contains(name))
            m_bookmarks.insert(name, QStringLiteral("marca%1").arg(m_bookmarks.size() + 1));
}

QString DocxWriter::bookmarks(const QTextCharFormat &cf)
{
    QString out;
    if (!cf.isAnchor())
        return out;
    const QStringList names = cf.anchorNames();
    for (const QString &name : names) {
        // Cada uno va una vez: el nombre lo llevan todos los fragmentos de su texto.
        const QString bookmark = m_bookmarks.value(name);
        if (bookmark.isEmpty() || m_written.contains(bookmark))
            continue;
        out += QStringLiteral("<w:bookmarkStart w:id=\"%1\" w:name=\"%2\"/>"
                              "<w:bookmarkEnd w:id=\"%1\"/>")
                   .arg(m_written.size()).arg(bookmark);
        m_written.insert(bookmark);
    }
    return out;
}

// Una numeración por lista: las que comparten número son la misma lista, y cada una seguía la
// cuenta de la anterior. También empieza otra si falta un elemento: el que empieza por una tabla lleva
// el suyo en la primera celda, que se escribe sin él.
int DocxWriter::numIdFor(const QTextBlock &item)
{
    const QTextList *list = item.textList();
    if (!isOrderedList(list))
        return kBulletNumId;
    if (!m_numberings)
        return kOrderedNumId;
    Count &count = m_counts[list];
    const int number = list->format().start() + list->itemNumber(item);
    if (count.numId == 0 || count.next != number) {
        m_numberings->append({qMin(kMaxLevels, qMax(1, list->format().indent())) - 1, number});
        count.numId = kOrderedNumId + int(m_numberings->size());
    }
    count.next = number + 1;
    return count.numId;
}

// Las propiedades de un párrafo. Se suman: un encabezado puede ir en una lista, y la lista en una
// cita. El orden lo fija el esquema (CT_PPr): pStyle, numPr, pBdr, shd, ind, jc.
QString DocxWriter::blockProps(const QTextBlock &block)
{
    const QTextBlockFormat bf = block.blockFormat();
    const QTextList *list = block.textList();
    const int quote = bf.intProperty(QTextFormat::BlockQuoteLevel);
    const int heading = bf.headingLevel();
    QString pPr;
    if (heading >= 1 && heading <= 6)
        pPr += QStringLiteral("<w:pStyle w:val=\"Heading%1\"/>").arg(heading);
    else if (list)
        pPr += QStringLiteral("<w:pStyle w:val=\"ListParagraph\"/>");
    // Lo que sigue dentro de un elemento. La sangría la da el estilo: puesta a mano, otros programas
    // la leen como una cita.
    const int continued = list || quote > 0 ? 0 : qBound(0, bf.indent(), kMaxLevels);
    if (continued > 0 && heading == 0)
        pPr += QStringLiteral("<w:pStyle w:val=\"ListContinue%1\"/>").arg(continued);
    const int listLevel = list ? qMin(kMaxLevels, qMax(1, list->format().indent())) : 0;
    if (list)
        pPr += QStringLiteral("<w:numPr><w:ilvl w:val=\"%1\"/><w:numId w:val=\"%2\"/></w:numPr>")
                   .arg(listLevel - 1).arg(numIdFor(block));

    QString borders;
    if (quote > 0)
        borders += QStringLiteral("<w:left w:val=\"single\" w:sz=\"18\" w:space=\"12\""
                                  " w:color=\"CCCCCC\"/>");
    if (bf.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
        borders += QStringLiteral("<w:bottom w:val=\"single\" w:sz=\"6\" w:space=\"1\""
                                  " w:color=\"auto\"/>");
    if (!borders.isEmpty())
        pPr += QStringLiteral("<w:pBdr>") + borders + QStringLiteral("</w:pBdr>");
    if (isCodeLine(block))
        pPr += QStringLiteral("<w:shd w:val=\"clear\" w:color=\"auto\" w:fill=\"F2F2F2\"/>");

    // Un elemento de lista ya tiene la sangría de su nivel en numbering.xml.
    const int left = indentOf(block);
    if (list && quote > 0)
        pPr += QStringLiteral("<w:ind w:left=\"%1\" w:hanging=\"360\"/>").arg(left);
    else if (!list && left > 0 && (continued == 0 || heading > 0))
        pPr += QStringLiteral("<w:ind w:left=\"%1\"/>").arg(left);

    const Qt::Alignment a = bf.alignment();
    if (a & Qt::AlignHCenter)
        pPr += QStringLiteral("<w:jc w:val=\"center\"/>");
    else if (a & Qt::AlignRight)
        pPr += QStringLiteral("<w:jc w:val=\"right\"/>");
    else if (a & Qt::AlignJustify)
        pPr += QStringLiteral("<w:jc w:val=\"both\"/>");
    return pPr;
}

QString DocxWriter::runsForBlock(const QTextBlock &block, bool ignoreBold)
{
    const bool code = isCodeLine(block);
    const int indent = indentOf(block);
    QString out;
    for (auto it = block.begin(); it != block.end(); ++it) {
        const QTextFragment frag = it.fragment();
        if (!frag.isValid())
            continue;
        const QTextCharFormat cf = frag.charFormat();
        const bool asLink = cf.isAnchor() && !cf.anchorHref().isEmpty();
        out += bookmarks(cf);
        QString run;
        if (cf.isImageFormat()) {
            // Un fragmento puede ser la misma imagen varias veces seguidas.
            for (int i = 0; i < frag.length(); ++i)
                run += imageRun(cf, indent);
        } else if (!frag.text().isEmpty()) {
            run = makeRun(frag.text(), runProps(cf, ignoreBold, asLink, code));
        }
        if (run.isEmpty())
            continue;
        const QString bookmark =
            asLink ? m_bookmarks.value(cf.anchorHref().mid(1)) : QString();
        if (!bookmark.isEmpty() && cf.anchorHref().startsWith(QLatin1Char('#'))) {
            out += QStringLiteral("<w:hyperlink w:anchor=\"%1\" w:history=\"1\">").arg(bookmark)
                   + run + QStringLiteral("</w:hyperlink>");
            continue;
        }
        const QString rId = asLink ? linkRelationshipId(cf.anchorHref()) : QString();
        if (!rId.isEmpty()) {
            out += QStringLiteral("<w:hyperlink r:id=\"%1\" w:history=\"1\">").arg(rId)
                   + run + QStringLiteral("</w:hyperlink>");
        } else {
            // Sin lista de enlaces (llamada sin recogerlos) el destino no cabe en
            // ninguna relación: se conserva el texto con su estilo, sin enlazar.
            out += run;
        }
    }
    return out;
}

QString DocxWriter::tableXml(QTextTable *table)
{
    static const QString borders = QStringLiteral(
        "<w:tblBorders>"
        "<w:top w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"auto\"/>"
        "<w:left w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"auto\"/>"
        "<w:bottom w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"auto\"/>"
        "<w:right w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"auto\"/>"
        "<w:insideH w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"auto\"/>"
        "<w:insideV w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"auto\"/>"
        "</w:tblBorders>");
    // En qué cita o lista está la tabla solo lo dice su primera celda.
    const int indent = indentOf(table->cellAt(0, 0).firstCursorPosition().block());
    QString out = QStringLiteral("<w:tbl><w:tblPr><w:tblW w:w=\"0\" w:type=\"auto\"/>")
                  + (indent > 0 ? QStringLiteral("<w:tblInd w:w=\"%1\" w:type=\"dxa\"/>").arg(indent)
                                : QString())
                  + borders + QStringLiteral("</w:tblPr><w:tblGrid>");
    // El ancho de cada columna es obligatorio en la práctica: con `<w:gridCol/>`
    // pelado hay consumidores (Pandoc, y con él la reimportación de la propia app)
    // que leen la tabla como si no tuviera columnas y PIERDEN todas las celdas.
    const int colWidth = qMax(kUsableWidthTwips - indent, kUsableWidthTwips / 4) / qMax(1, table->columns());
    for (int c = 0; c < table->columns(); ++c)
        out += QStringLiteral("<w:gridCol w:w=\"%1\"/>").arg(colWidth);
    out += QStringLiteral("</w:tblGrid>");
    for (int r = 0; r < table->rows(); ++r) {
        out += QStringLiteral("<w:tr>");
        // La fila 0 es siempre el encabezado en el modelo del editor (toda tabla
        // se serializa a Markdown con fila de encabezado). Marcarla hace que Word
        // la repita al partir la tabla entre páginas y que los importadores la
        // reconozcan, en vez de inventarse un encabezado vacío.
        if (r == 0)
            out += QStringLiteral("<w:trPr><w:tblHeader/></w:trPr>");
        for (int c = 0; c < table->columns(); ++c) {
            const QTextTableCell cell = table->cellAt(r, c);
            // Celdas combinadas (solo las tienen las páginas web): cellAt() devuelve la
            // misma en todas las posiciones que ocupa, y repetía su texto en cada una.
            if (cell.column() != c)
                continue;  // la cubre el gridSpan de la anterior
            const bool continues = cell.row() != r;
            QString tcPr = QStringLiteral("<w:tcW w:w=\"0\" w:type=\"auto\"/>");
            if (cell.columnSpan() > 1)
                tcPr += QStringLiteral("<w:gridSpan w:val=\"%1\"/>").arg(cell.columnSpan());
            if (continues)
                tcPr += QStringLiteral("<w:vMerge/>");
            else if (cell.rowSpan() > 1)
                tcPr += QStringLiteral("<w:vMerge w:val=\"restart\"/>");

            QString paragraphs;
            for (QTextFrame::iterator fit = cell.begin(); !continues && !fit.atEnd(); ++fit) {
                const QTextBlock b = fit.currentBlock();
                // Qt deja a veces un bloque vacío delante del contenido de la celda.
                const QString runs = b.isValid() ? runsForBlock(b, false) : QString();
                if (runs.isEmpty())
                    continue;
                const Qt::Alignment a = b.blockFormat().alignment();
                QString jc;
                if (a & Qt::AlignHCenter)
                    jc = QStringLiteral("<w:jc w:val=\"center\"/>");
                else if (a & Qt::AlignRight)
                    jc = QStringLiteral("<w:jc w:val=\"right\"/>");
                paragraphs += paragraph(jc, runs);
            }
            if (paragraphs.isEmpty())  // una celda sin ningún <w:p> no es válida
                paragraphs = paragraph(QString(), QString());
            out += QStringLiteral("<w:tc><w:tcPr>") + tcPr + QStringLiteral("</w:tcPr>")
                   + paragraphs + QStringLiteral("</w:tc>");
        }
        out += QStringLiteral("</w:tr>");
    }
    out += QStringLiteral("</w:tbl>\n");
    return out;
}

QString DocxWriter::document(const QString &title)
{
    QString out = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<w:document"
        " xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\""
        " xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\""
        " xmlns:wp=\"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing\""
        " xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\""
        " xmlns:pic=\"http://schemas.openxmlformats.org/drawingml/2006/picture\">\n"
        "<w:body>\n");

    if (!title.isEmpty())
        out += paragraph(QStringLiteral("<w:pStyle w:val=\"Title\"/>"),
                         makeRun(title, QString()));

    collectBookmarks();
    QList<QTextTable *> doneTables;
    for (QTextBlock block = m_doc->begin(); block.isValid(); block = block.next()) {
        // Tablas: se emiten una vez, al ver su primer bloque. Tras la tabla hace
        // falta un párrafo (OOXML no admite tabla pegada a otra ni al final).
        if (QTextTable *table = QTextCursor(block).currentTable()) {
            if (!doneTables.contains(table)) {
                doneTables.append(table);
                out += tableXml(table) + QStringLiteral("<w:p/>\n");
            }
            continue;
        }

        if (mdtable::isTableFiller(block))
            continue;  // el párrafo de detrás de la tabla ya está puesto

        // Las tareas no tienen casilla nativa: se prefija el carácter ☐/☒.
        QString marker;
        const QTextBlockFormat::MarkerType task = block.blockFormat().marker();
        if (block.textList() && task == QTextBlockFormat::MarkerType::Checked)
            marker = makeRun(QStringLiteral("☒ "), QString());
        else if (block.textList() && task == QTextBlockFormat::MarkerType::Unchecked)
            marker = makeRun(QStringLiteral("☐ "), QString());
        const bool heading = block.blockFormat().headingLevel() >= 1;
        out += paragraph(blockProps(block), marker + runsForBlock(block, /*ignoreBold=*/heading));
    }

    out += QStringLiteral(
        "<w:sectPr><w:pgSz w:w=\"11906\" w:h=\"16838\"/>"
        "<w:pgMar w:top=\"1440\" w:right=\"1440\" w:bottom=\"1440\" w:left=\"1440\""
        " w:header=\"720\" w:footer=\"720\" w:gutter=\"0\"/></w:sectPr>\n"
        "</w:body>\n</w:document>\n");
    return out;
}

QByteArray docxContentTypesXml()
{
    return QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Default Extension=\"png\" ContentType=\"image/png\"/>"
        "<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
        "<Override PartName=\"/word/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml\"/>"
        "<Override PartName=\"/word/numbering.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.numbering+xml\"/>"
        "<Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/>"
        "</Types>\n");
}

QByteArray docxRootRelsXml()
{
    return QByteArrayLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/>"
        "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/>"
        "</Relationships>\n");
}

QByteArray docxDocumentRelsXml(const QList<DocxImage> &images,
                               const QList<DocxHyperlink> &hyperlinks)
{
    QString out = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>"
        "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/numbering\" Target=\"numbering.xml\"/>");
    for (const DocxImage &img : images)
        out += QStringLiteral(
            "<Relationship Id=\"%1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image\" Target=\"%2\"/>")
            .arg(img.relationshipId, img.partName);
    // Los destinos de los enlaces son externos (URL, correo…): TargetMode obligado.
    for (const DocxHyperlink &link : hyperlinks)
        out += QStringLiteral(
            "<Relationship Id=\"%1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/hyperlink\" Target=\"%2\" TargetMode=\"External\"/>")
            .arg(link.relationshipId, xmlEsc(link.target));
    out += QStringLiteral("</Relationships>\n");
    return out.toUtf8();
}

QByteArray docxCoreXml(const Language &language, const QString &title)
{
    QString meta;
    if (!title.isEmpty())
        meta += QStringLiteral("<dc:title>%1</dc:title>").arg(xmlEsc(title));
    meta += QStringLiteral("<dc:language>%1-%2</dc:language>")
                .arg(language.odfLang, language.odfCountry);
    const QString xml = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<cp:coreProperties"
        " xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\""
        " xmlns:dc=\"http://purl.org/dc/elements/1.1/\">"
        "%1</cp:coreProperties>\n").arg(meta);
    return xml.toUtf8();
}

}  // namespace

QString toDocxDocumentXml(const QTextDocument *doc, const QString &title,
                          QList<DocxImage> *images, QList<DocxHyperlink> *hyperlinks,
                          QList<DocxNumbering> *numberings)
{
    DocxWriter writer(doc, images, hyperlinks, numberings);
    return writer.document(title);
}

QByteArray docxStylesXml(const Language &language)
{
    const QString lang = language.odfLang + QLatin1Char('-') + language.odfCountry;

    QString styles;
    styles += QStringLiteral(
        "<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\">"
        "<w:name w:val=\"Normal\"/></w:style>");
    styles += QStringLiteral(
        "<w:style w:type=\"paragraph\" w:styleId=\"Title\"><w:name w:val=\"Title\"/>"
        "<w:basedOn w:val=\"Normal\"/><w:next w:val=\"Normal\"/>"
        "<w:pPr><w:spacing w:after=\"300\"/><w:contextualSpacing/></w:pPr>"
        "<w:rPr><w:b/><w:sz w:val=\"56\"/><w:szCs w:val=\"56\"/></w:rPr></w:style>");
    styles += QStringLiteral(
        "<w:style w:type=\"paragraph\" w:styleId=\"ListParagraph\">"
        "<w:name w:val=\"List Paragraph\"/><w:basedOn w:val=\"Normal\"/>"
        "<w:pPr><w:contextualSpacing/></w:pPr></w:style>");
    for (int level = 1; level <= kMaxLevels; ++level)  // los de Word: «List Continue», «… 2»
        styles += QStringLiteral(
            "<w:style w:type=\"paragraph\" w:styleId=\"ListContinue%1\">"
            "<w:name w:val=\"List Continue%2\"/><w:basedOn w:val=\"Normal\"/>"
            "<w:pPr><w:ind w:left=\"%3\"/><w:contextualSpacing/></w:pPr></w:style>")
            .arg(QString::number(level),
                 level > 1 ? QLatin1Char(' ') + QString::number(level) : QString(),
                 QString::number(level * kIndentTwips));
    // Estilo de carácter de los enlaces, el que Word aplica y los importadores
    // reconocen por su nombre (mejor que pintar color y subrayado a mano en cada
    // run: así al reimportar no se cuela un subrayado suelto sobre el rótulo).
    styles += QStringLiteral(
        "<w:style w:type=\"character\" w:styleId=\"Hyperlink\">"
        "<w:name w:val=\"Hyperlink\"/>"
        "<w:rPr><w:color w:val=\"0563C1\"/><w:u w:val=\"single\"/></w:rPr></w:style>");

    const int sizes[6] = {32, 28, 26, 24, 23, 22};  // medio-puntos
    for (int n = 1; n <= 6; ++n)
        styles += QStringLiteral(
            "<w:style w:type=\"paragraph\" w:styleId=\"Heading%1\">"
            "<w:name w:val=\"heading %1\"/><w:basedOn w:val=\"Normal\"/>"
            "<w:next w:val=\"Normal\"/>"
            "<w:pPr><w:keepNext/><w:spacing w:before=\"240\" w:after=\"60\"/>"
            "<w:outlineLvl w:val=\"%2\"/></w:pPr>"
            "<w:rPr><w:b/><w:color w:val=\"2E74B5\"/><w:sz w:val=\"%3\"/>"
            "<w:szCs w:val=\"%3\"/></w:rPr></w:style>")
            .arg(n).arg(n - 1).arg(sizes[n - 1]);

    const QString xml = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<w:styles xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
        "<w:docDefaults><w:rPrDefault><w:rPr>"
        "<w:rFonts w:ascii=\"Calibri\" w:hAnsi=\"Calibri\"/>"
        "<w:sz w:val=\"22\"/><w:szCs w:val=\"22\"/><w:lang w:val=\"%1\"/>"
        "</w:rPr></w:rPrDefault>"
        "<w:pPrDefault><w:pPr><w:spacing w:after=\"160\" w:line=\"259\""
        " w:lineRule=\"auto\"/></w:pPr></w:pPrDefault></w:docDefaults>"
        "%2</w:styles>\n").arg(lang, styles);
    return xml.toUtf8();
}

QByteArray docxNumberingXml(const QList<DocxNumbering> &numberings)
{
    QString bullet, decimal;
    for (int i = 0; i < 9; ++i) {
        const int left = (i + 1) * 720;
        bullet += QStringLiteral(
            "<w:lvl w:ilvl=\"%1\"><w:start w:val=\"1\"/><w:numFmt w:val=\"bullet\"/>"
            "<w:lvlText w:val=\"•\"/><w:lvlJc w:val=\"left\"/>"
            "<w:pPr><w:ind w:left=\"%2\" w:hanging=\"360\"/></w:pPr></w:lvl>")
            .arg(i).arg(left);
        // El lvlText decimal lleva «%N.» (con % literal): se concatena para que no
        // colisione con los marcadores de QString::arg.
        decimal += QStringLiteral("<w:lvl w:ilvl=\"") + QString::number(i)
            + QStringLiteral("\"><w:start w:val=\"1\"/><w:numFmt w:val=\"decimal\"/>"
                             "<w:lvlText w:val=\"%")
            + QString::number(i + 1) + QStringLiteral(".\"/><w:lvlJc w:val=\"left\"/>"
                                                      "<w:pPr><w:ind w:left=\"")
            + QString::number(left) + QStringLiteral("\" w:hanging=\"360\"/></w:pPr></w:lvl>");
    }
    QString own;
    int id = kOrderedNumId;
    for (const DocxNumbering &numbering : numberings)
        own += QStringLiteral("<w:num w:numId=\"%1\"><w:abstractNumId w:val=\"1\"/>"
                              "<w:lvlOverride w:ilvl=\"%2\"><w:startOverride w:val=\"%3\"/>"
                              "</w:lvlOverride></w:num>")
                   .arg(++id).arg(numbering.level).arg(numbering.start);
    const QString xml = QStringLiteral(
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<w:numbering xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
        "<w:abstractNum w:abstractNumId=\"0\"><w:multiLevelType w:val=\"hybridMultilevel\"/>%1</w:abstractNum>"
        "<w:abstractNum w:abstractNumId=\"1\"><w:multiLevelType w:val=\"multilevel\"/>%2</w:abstractNum>"
        "<w:num w:numId=\"1\"><w:abstractNumId w:val=\"0\"/></w:num>"
        "<w:num w:numId=\"2\"><w:abstractNumId w:val=\"1\"/></w:num>"
        "%3</w:numbering>\n").arg(bullet, decimal, own);
    return xml.toUtf8();
}

bool writeDocx(const QTextDocument *doc, const QString &path, const Language &language,
               const QString &title, QString *error)
{
    QList<DocxImage> images;
    QList<DocxHyperlink> hyperlinks;
    QList<DocxNumbering> numberings;
    const QByteArray documentXml =
        toDocxDocumentXml(doc, title, &images, &hyperlinks, &numberings).toUtf8();

    return writePackage(
        path, QT_TRANSLATE_NOOP("MainWindow", "Error al escribir el paquete DOCX."), error,
        [&](QZipWriter &zip) {
            zip.setCompressionPolicy(QZipWriter::AutoCompress);
            zip.addFile(QStringLiteral("[Content_Types].xml"), docxContentTypesXml());
            zip.addFile(QStringLiteral("_rels/.rels"), docxRootRelsXml());
            zip.addFile(QStringLiteral("docProps/core.xml"), docxCoreXml(language, title));
            zip.addFile(QStringLiteral("word/document.xml"), documentXml);
            zip.addFile(QStringLiteral("word/styles.xml"), docxStylesXml(language));
            zip.addFile(QStringLiteral("word/numbering.xml"), docxNumberingXml(numberings));
            zip.addFile(QStringLiteral("word/_rels/document.xml.rels"),
                        docxDocumentRelsXml(images, hyperlinks));
            for (const DocxImage &img : std::as_const(images))
                zip.addFile(QStringLiteral("word/") + img.partName, img.data);
        });
}

}  // namespace mdexport
