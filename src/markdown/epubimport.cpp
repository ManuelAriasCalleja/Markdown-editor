/// \file
/// \brief Implementación de la importación de EPUB (ZIP → OPF → capítulos XHTML).

#include "epubimport.h"

#include <QByteArray>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QUrl>
#include <QXmlStreamReader>

#include <optional>
#include <utility>

#include "diskfile.h"
#include "gunzip.h"
#include "htmlimport.h"  // mdimport::decodeHtml
#include "markdownrender.h"
#include "richpaste.h"   // mdrichpaste::htmlToMarkdown

namespace mdimport {
namespace {

// ¿El item apunta a un documento XHTML? (por media-type o por extensión).
bool isXhtml(const QString &mediaType, const QString &href)
{
    if (mediaType.contains(QLatin1String("xhtml"), Qt::CaseInsensitive)
        || mediaType.contains(QLatin1String("html"), Qt::CaseInsensitive))
        return true;
    return href.endsWith(QLatin1String(".xhtml"), Qt::CaseInsensitive)
           || href.endsWith(QLatin1String(".html"), Qt::CaseInsensitive)
           || href.endsWith(QLatin1String(".htm"), Qt::CaseInsensitive);
}

// Une un directorio con un href relativo y normaliza («../»), en rutas de ZIP (siempre con «/»).
QString resolveAgainst(const QString &dir, const QString &href)
{
    if (dir.isEmpty())
        return QDir::cleanPath(href);
    return QDir::cleanPath(dir + QLatin1Char('/') + href);
}

QString dirOf(const QString &path)
{
    return path.left(qMax<qsizetype>(0, path.lastIndexOf(QLatin1Char('/'))));
}

// Un archivo de un mega puede descomprimirse en gigas, y quedarse sin memoria cierra el programa.
// Nada de lo que trae un libro se acerca a esto.
constexpr qint64 kMaxText = 32LL * 1024 * 1024;
constexpr qint64 kMaxImage = 64LL * 1024 * 1024;

// El ZIP de un libro. No se lee con QZipReader, que descomprime sin límite: el tamaño que declara
// puede ser falso. Además, de lo hecho en un sistema que no conoce no da ni los nombres.
class Book
{
public:
    explicit Book(const QByteArray &zip)
        : m_bytes(zip)
    {
        const qsizetype end = zip.lastIndexOf(QByteArrayLiteral("PK\x05\x06"));
        m_valid = end >= 0 && end + 22 <= zip.size();
        if (!m_valid)
            return;
        // El directorio: 46 bytes por archivo, más su nombre y otros dos campos.
        for (qsizetype at = number(end + 16, 4); isRecord(at, "PK\x01\x02", 46);
             at += 46 + number(at + 28, 2) + number(at + 30, 2) + number(at + 32, 2)) {
            const QByteArray raw = zip.mid(at + 46, number(at + 28, 2));
            QString name = raw.isValidUtf8() ? QString::fromUtf8(raw) : QString::fromLatin1(raw);
            static const QRegularExpression leadingRe(QStringLiteral("^[./]+"));
            name.replace(QLatin1Char('\\'), QLatin1Char('/')).remove(leadingRe);
            m_files.insert(name, {number(at + 42, 4), number(at + 20, 4), int(number(at + 10, 2)),
                                  (number(at + 8, 2) & 1) != 0});
        }
    }
    bool isValid() const { return m_valid; }
    bool tooBig() const { return m_tooBig; }

    // El límite del texto es para todo el libro.
    QByteArray text(const QString &path)
    {
        const QByteArray out = m_tooBig ? QByteArray() : read(path, kMaxText - m_text, &m_tooBig);
        m_text += out.size();
        return out;
    }
    QByteArray image(const QString &path) const { return read(path, kMaxImage, nullptr); }

private:
    struct File {
        qsizetype header;  // dónde empieza
        qsizetype packed;  // lo que ocupa comprimido
        int method;
        bool encrypted;
    };

    qsizetype number(qsizetype at, int bytes) const
    {
        qsizetype value = 0;
        for (int i = bytes - 1; i >= 0; --i)
            value = value * 256 + quint8(m_bytes.at(at + i));
        return value;
    }
    bool isRecord(qsizetype at, const char *mark, qsizetype size) const
    {
        return at + size <= m_bytes.size() && QByteArrayView(m_bytes).sliced(at).startsWith(mark);
    }
    QByteArray read(const QString &path, qint64 max, bool *tooBig) const
    {
        const auto file = m_files.constFind(path);
        if (file == m_files.cend() || file->encrypted || !isRecord(file->header, "PK\x03\x04", 30))
            return {};
        const qsizetype at =
            file->header + 30 + number(file->header + 26, 2) + number(file->header + 28, 2);
        const QByteArray packed = m_bytes.mid(at, file->packed);
        if (file->method == 8)
            return mdgzip::inflated(packed, max, tooBig);
        if (file->method != 0)
            return {};
        if (tooBig)
            *tooBig = packed.size() > max;
        return packed.size() > max ? QByteArray() : packed;
    }

    QByteArray m_bytes;
    QHash<QString, File> m_files;
    qint64 m_text = 0;
    bool m_valid = false;
    bool m_tooBig = false;
};

// Las imágenes que se van sacando a una carpeta.
class Media
{
public:
    Media(Book &book, const QString &dir, EpubReport *report)
        : m_book(book)
        , m_dir(dir)
        , m_report(report)
    {
    }

    // La dirección de la imagen `path` del libro, ya en la carpeta; vacía si no se ha podido sacar.
    QString extract(const QString &path)
    {
        if (const auto it = m_done.constFind(path); it != m_done.cend())
            return *it;
        const QString out = write(path);
        m_done.insert(path, out);
        ++(out.isEmpty() ? m_report->lostImages : m_report->images);
        return out;
    }

private:
    QString write(const QString &path)
    {
        static const QStringList kSuffixes{
            QStringLiteral("png"), QStringLiteral("jpg"),  QStringLiteral("jpeg"),
            QStringLiteral("gif"), QStringLiteral("svg"),  QStringLiteral("webp"),
            QStringLiteral("bmp"), QStringLiteral("tif"),  QStringLiteral("tiff"),
            QStringLiteral("avif")};
        // Solo el nombre, sin lo que no admita algún sistema: la ruta la ha escrito el autor del
        // libro, y no puede llevar fuera de la carpeta.
        static const QRegularExpression badRe(QStringLiteral("[\\x00-\\x1f<>:\"/\\\\|?*]"));
        QString name = path.section(QLatin1Char('/'), -1).replace(badRe, QStringLiteral("_"));
        const QFileInfo info(name);
        const QString suffix = info.suffix();
        if (!kSuffixes.contains(suffix.toLower()))
            return {};
        const QByteArray bytes = m_book.image(path);
        if (bytes.isEmpty() || !QDir().mkpath(m_dir))
            return {};
        // Dos carpetas del libro pueden tener una con el mismo nombre (y hay sistemas que no
        // distinguen las mayúsculas).
        for (int n = 2; m_names.contains(name.toLower()); ++n)
            name = QStringLiteral("%1-%2.%3").arg(info.completeBaseName(), QString::number(n), suffix);
        m_names.insert(name.toLower());
        const QString file = m_dir + QLatin1Char('/') + name;
        return mdfile::write(file, bytes) ? mdrender::encodedPath(file) : QString();
    }

    Book &m_book;
    QString m_dir;
    EpubReport *m_report;
    QHash<QString, QString> m_done;
    QSet<QString> m_names;
};

// Un enlace o una imagen del capítulo: el archivo del libro al que va (el propio capítulo si solo
// trae `#sitio`) y el sitio. Sin valor si lleva fuera del libro.
struct Target {
    QString path;
    QString id;
};
std::optional<Target> targetOf(const QString &chapter, const QString &href)
{
    static const QRegularExpression outsideRe(QStringLiteral("^(?:[A-Za-z][A-Za-z0-9+.-]*:|//)"));
    if (href.isEmpty() || outsideRe.match(href).hasMatch())
        return std::nullopt;
    const qsizetype hash = href.indexOf(QLatin1Char('#'));
    const QString file = QUrl::fromPercentEncoding(href.left(hash).toUtf8());
    return Target{file.isEmpty() ? chapter : resolveAgainst(dirOf(chapter), file),
                  hash < 0 ? QString() : QUrl::fromPercentEncoding(href.mid(hash + 1).toUtf8())};
}

// El nombre del ancla de ese sitio en el documento, donde los `id` de dos capítulos pueden coincidir.
QString anchorName(qsizetype chapter, const QString &id)
{
    static const QRegularExpression badRe(QStringLiteral("[^\\w.-]+"),
                                          QRegularExpression::UseUnicodePropertiesOption);
    const QString name = QStringLiteral("c%1").arg(chapter + 1);
    return id.isEmpty() ? name : name + QLatin1Char('-') + QString(id).replace(badRe, QStringLiteral("-"));
}

// Cada sitio al que lleva algún enlace, por capítulos. Los enlaces sin nada dentro no cuentan: Pandoc
// pone uno en cada línea de código, a sí misma.
QHash<QString, QSet<QString>> linkedPlaces(const QStringList &paths, const QStringList &pages)
{
    static const QRegularExpression hrefRe(
        QStringLiteral("<a\\s(?:[^<>\"']|\"[^\"]*+\"|'[^']*+')*?\\bhref\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)')"
                       "(?:[^<>\"']|\"[^\"]*+\"|'[^']*+')*+(?<!/)>(?!\\s*</a\\s*>)"),
        QRegularExpression::CaseInsensitiveOption);
    QHash<QString, QSet<QString>> out;
    for (qsizetype i = 0; i < pages.size(); ++i)
        for (auto it = hrefRe.globalMatch(pages.at(i)); it.hasNext();) {
            const QRegularExpressionMatch m = it.next();
            if (const auto target = targetOf(paths.at(i), m.captured(m.lastCapturedIndex())))
                out[target->path].insert(target->id);
        }
    return out;
}

// Delante del nombre de los que se ponen aquí, para no confundirlos con los que Qt sí lee, que a veces
// deja en el párrafo de antes.
const QString kPlace = QStringLiteral("md-editor:");

// La página, con lo que Qt no lee puesto de otra forma: las imágenes que van dentro de un `<svg>`, como
// muchas portadas, y los `id` a los que lleva algún enlace. Qt olvida los de algunas etiquetas
// (`<aside>`, `<table>`, `<ul>`, un `<a>` vacío delante de un título): cada uno se repite justo
// delante del primer texto o imagen que tenga detrás.
QString readable(const QString &page, const QSet<QString> &places)
{
    static const QRegularExpression tokenRe(
        QStringLiteral("<!--.*?-->|<(head|style|script)\\b.*?</\\1\\s*>"
                       "|<(?:[^<>\"']|\"[^\"]*+\"|'[^']*+')*+>|[^<\\s]"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression idRe(
        QStringLiteral("\\s(?:id|name)\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)')"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression svgImageRe(
        QStringLiteral("^<(?:\\w+:)?image\\b.*?[\\s:]href\\s*=\\s*(\"[^\"]*\"|'[^']*')"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression imgRe(QStringLiteral("^<(?:\\w+:)?im(?:g|age)\\b"),
                                          QRegularExpression::CaseInsensitiveOption);
    QString out;
    QString pending;
    qsizetype last = 0;
    qsizetype lastText = 0;
    const auto holder = [&pending] {  // uno solo para todos: de varios, Qt se queda con alguno
        return pending.isEmpty() ? QString()
                                 : QStringLiteral("<span id=\"%1\"></span>").arg(std::exchange(pending, QString()));
    };
    for (QRegularExpressionMatch m = tokenRe.match(page); m.hasMatch();) {
        const QString token = m.captured();
        const bool isTag = token.startsWith(QLatin1Char('<'));
        const bool skipped = token.startsWith(QLatin1String("<!")) || m.hasCaptured(1);
        if (isTag && !skipped)
            for (auto it = idRe.globalMatch(token); it.hasNext();) {
                const QRegularExpressionMatch id = it.next();
                const QString name = id.captured(id.lastCapturedIndex());
                if (!name.isEmpty() && places.contains(name))
                    pending += kPlace + QString(name).replace(QLatin1Char('"'), QLatin1String("&quot;"));
            }
        const bool isImage = isTag && !skipped && imgRe.match(token).hasMatch();
        if (!isTag) {
            out += QStringView{page}.mid(last, m.capturedStart() - last);
            lastText = out.size();
            out += holder();
            last = m.capturedStart();
        } else if (isImage) {
            out += QStringView{page}.mid(last, m.capturedStart() - last);
            last = m.capturedEnd();
            QString image = token;
            if (const QRegularExpressionMatch svg = svgImageRe.match(token); svg.hasMatch())
                image = QStringLiteral("<img src=%1/>").arg(svg.captured(1));
            // El de la propia imagen: el de un elemento vacío no llega hasta ella, y solo vale el último.
            if (!pending.isEmpty())
                image.insert(image.size() - (image.endsWith(QLatin1String("/>")) ? 2 : 1),
                             QStringLiteral(" id=\"%1\"").arg(std::exchange(pending, QString())));
            out += image;
        }
        // Tras una letra, hasta la etiqueta siguiente no hay nada que mirar.
        const qsizetype next = isTag ? m.capturedEnd() : page.indexOf(QLatin1Char('<'), m.capturedEnd());
        if (next < 0)
            break;
        m = tokenRe.match(page, next);
    }
    out += QStringView{page}.mid(last);
    return out.insert(lastText, holder());  // los que no tienen nada detrás
}

// Dónde va un ancla que apunta a `position`: fuera del código, donde la etiqueta sería texto.
int anchorPosition(const QTextDocument &doc, int position)
{
    QTextBlock block = doc.findBlock(position);
    if (mdrichpaste::isCode(block)) {
        while (!mdrichpaste::startsCode(block))
            block = block.previous();
        return block.position();
    }
    int start = -1;  // del código en línea, que puede ir en varios trozos
    for (auto it = block.begin(); !it.atEnd() && it.fragment().position() <= position; ++it)
        if (const QTextCharFormat f = it.fragment().charFormat();  // Qt lee `<code>` solo con la familia
            !f.fontFixedPitch() && !f.fontFamilies().toStringList().contains(QLatin1String("monospace")))
            start = -1;
        else if (start < 0)
            start = it.fragment().position();
    if (start >= 0)
        return start;
    return position;
}

// Escribe las anclas `tags` en `position`; ante un bloque de código, en un párrafo para ellas.
void insertAnchors(QTextDocument &doc, int position, const QString &tags)
{
    QTextCursor c(&doc);
    c.setPosition(position);
    const QTextBlock block = c.block();
    if (mdrichpaste::isCode(block) && !c.currentTable()) {
        QTextBlockFormat format = block.blockFormat();
        format.clearProperty(QTextFormat::BlockNonBreakableLines);
        QTextBlockFormat code = block.blockFormat();
        if (const QTextList *list = block.textList()) {  // `<li><pre>`: el elemento es el párrafo
            code.setObjectIndex(-1);
            code.setIndent(list->format().indent());
        }
        c.insertBlock(code);
        c.setPosition(position);
        c.setBlockFormat(format);
    }
    c.insertText(tags, QTextCharFormat());
}

// Los enlaces de dentro del libro, a su ancla, y las anclas del capítulo `index`.
void joinLinks(QTextDocument &doc, qsizetype index, const QStringList &paths, const QSet<QString> &places)
{
    QList<std::pair<int, QString>> anchors;  // dónde va cada una
    if (places.contains(QString()))
        anchors << std::pair(0, anchorName(index, QString()));
    QSet<QString> done;
    QTextCursor c(&doc);
    c.beginEditBlock();  // sin él, cada cambio recoloca el documento entero
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        QList<std::pair<std::pair<int, int>, QTextCharFormat>> links;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            QTextCharFormat format = f.charFormat();
            const QStringList names = format.anchorNames();
            for (const QString &ours : names) {
                if (!ours.startsWith(kPlace))
                    continue;
                const QStringList here = ours.split(kPlace, Qt::SkipEmptyParts);
                for (const QString &name : here)
                    if (!done.contains(name)) {
                        anchors << std::pair(f.position(), anchorName(index, name));
                        done.insert(name);
                    }
            }
            const auto target = targetOf(paths.at(index), format.anchorHref());
            if (!target)
                continue;
            const qsizetype chapter = paths.indexOf(target->path);
            if (chapter < 0)
                continue;
            format.setAnchorHref(QLatin1Char('#') + anchorName(chapter, target->id));
            links << std::pair(std::pair(f.position(), f.position() + f.length()), format);
        }
        for (const auto &[range, format] : std::as_const(links)) {
            c.setPosition(range.first);
            c.setPosition(range.second, QTextCursor::KeepAnchor);
            c.setCharFormat(format);
        }
    }
    QMap<int, QString> tags;
    for (const auto &[position, name] : std::as_const(anchors))
        tags[anchorPosition(doc, position)] += QStringLiteral("<a id=\"%1\"></a>").arg(name);
    while (!tags.isEmpty()) {
        const int position = tags.lastKey();
        insertAnchors(doc, position, tags.take(position));
    }
    c.endEditBlock();
}

}  // namespace

QString epubOpfPath(const QByteArray &containerXml)
{
    QXmlStreamReader xml(containerXml);
    while (!xml.atEnd()) {
        if (xml.readNext() == QXmlStreamReader::StartElement
            && xml.name() == QLatin1String("rootfile")) {
            const QString path =
                xml.attributes().value(QLatin1String("full-path")).toString();
            if (!path.isEmpty())
                return path;
        }
    }
    return {};
}

QStringList epubSpineHrefs(const QByteArray &opfXml)
{
    QHash<QString, QString> href;   // id → href
    QHash<QString, QString> media;  // id → media-type
    QStringList spine;              // idrefs en orden de lectura

    QXmlStreamReader xml(opfXml);
    while (!xml.atEnd()) {
        if (xml.readNext() != QXmlStreamReader::StartElement)
            continue;
        const auto name = xml.name();
        if (name == QLatin1String("item")) {
            const QXmlStreamAttributes a = xml.attributes();
            const QString id = a.value(QLatin1String("id")).toString();
            if (!id.isEmpty()) {
                href.insert(id, a.value(QLatin1String("href")).toString());
                media.insert(id, a.value(QLatin1String("media-type")).toString());
            }
        } else if (name == QLatin1String("itemref")) {
            const QString idref = xml.attributes().value(QLatin1String("idref")).toString();
            if (!idref.isEmpty())
                spine.append(idref);
        }
    }

    QStringList out;
    for (const QString &id : std::as_const(spine)) {
        const QString h = href.value(id);
        if (h.isEmpty() || !isXhtml(media.value(id), h))
            continue;
        // Los href pueden venir escapados de porcentaje (espacios, acentos).
        out.append(QUrl::fromPercentEncoding(h.toUtf8()));
    }
    return out;
}

QString epubToMarkdown(const QByteArray &epubBytes, const QString &mediaDir, EpubReport *report)
{
    EpubReport own;
    if (!report)
        report = &own;
    *report = {};
    Book book(epubBytes);
    if (!book.isValid())
        return {};

    const QString opfPath = epubOpfPath(book.text(QStringLiteral("META-INF/container.xml")));
    const QByteArray opf = book.text(opfPath);

    QStringList paths;
    QStringList pages;
    const QStringList hrefs = epubSpineHrefs(opf);
    for (const QString &href : hrefs) {
        const QString path = resolveAgainst(dirOf(opfPath), href);
        const QByteArray data = book.text(path);
        if (data.isEmpty() || paths.contains(path))
            continue;
        paths << path;
        pages << decodeHtml(data);
    }
    report->tooBig = book.tooBig();
    if (report->tooBig)
        return {};

    const QHash<QString, QSet<QString>> places = linkedPlaces(paths, pages);
    Media media(book, mediaDir, report);
    QStringList parts;
    for (qsizetype i = 0; i < paths.size(); ++i) {
        const QString md = mdrichpaste::htmlToMarkdown(readable(pages.at(i), places.value(paths.at(i))), [&](QTextDocument &doc) {
            if (!mediaDir.isEmpty())
                changeImages(doc, [&](const QString &name) {
                    const auto target = targetOf(paths.at(i), name);
                    const QString file = target ? media.extract(target->path) : QString();
                    return file.isEmpty() ? name : file;
                });
            joinLinks(doc, i, paths, places.value(paths.at(i)));
        }).trimmed();
        if (!md.isEmpty())
            parts.append(md);
    }
    // Un capítulo por bloque, separados por una línea en blanco.
    return parts.join(QStringLiteral("\n\n"));
}

}  // namespace mdimport
