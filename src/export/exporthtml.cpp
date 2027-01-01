/// \file
/// \brief Exportación a HTML: el cuerpo lo escribe Qt (`toHtml`) y aquí se le añade lo
///        que no pone (idioma, título) y se embeben las imágenes.

#include "exporters.h"
#include "exportutil.h"

#include <QHash>
#include <QRegularExpression>
#include <QStringList>
#include <QTextDocument>

#include <algorithm>

namespace mdexport {

// ---------------------------------------------------------------------------
// EPUB
// ---------------------------------------------------------------------------

namespace {

// Junta en uno los atributos `style` de una etiqueta. Qt escribe dos en un `<li>` cuyo bloque lleva
// formato de letra (se creó con Intro tras algo en negrita), y en XML un atributo repetido es un
// error que deja el libro sin abrir.
QString singleStyle(const QString &attributes)
{
    static const QRegularExpression styleRe(QStringLiteral(" style=\"([^\"]*)\""));
    QString styles;
    int count = 0;
    auto it = styleRe.globalMatch(attributes);
    for (; it.hasNext(); ++count)
        styles += it.next().captured(1);
    if (count < 2)
        return attributes;
    return QString(attributes).remove(styleRe).prepend(
        QStringLiteral(" style=\"%1\"").arg(styles));
}

// Vuelve a anidar las listas. Qt cierra el `<li>`, y hasta la lista, antes de lo que aún va dentro de él
// (otro párrafo, código), y a veces cierra uno que ya lo estaba. Aquí cada `<li>` sigue abierto hasta
// que empieza el siguiente o lo que ya no es suyo, que lo dice la sangría; los `</li>` de Qt no cuentan.
QString nestedLists(const QString &html)
{
    static const QRegularExpression tagRe(QStringLiteral("<(/?)([a-zA-Z][a-zA-Z0-9]*)([^>]*)>"));
    static const QString li = QStringLiteral("li");
    const auto isList = [](const QString &tag) {
        return tag == QLatin1String("ul") || tag == QLatin1String("ol");
    };
    QString out;
    QStringList open;
    const auto closeDownTo = [&](qsizetype size) {
        while (open.size() > size) {
            const QString tag = open.takeLast();
            // Detrás del texto, y no del salto de línea que haya entre las dos etiquetas.
            qsizetype at = out.size();
            while (tag == li && at > 0 && out.at(at - 1) == QLatin1Char('\n'))
                --at;
            out.insert(at, QStringLiteral("</%1>").arg(tag));
        }
    };
    const auto currentList = [&]() -> qsizetype {
        for (qsizetype i = open.size() - 1; i >= 0; --i) {
            if (isList(open.at(i)))
                return i;
            if (open.at(i) == QLatin1String("td"))
                break;  // la lista de fuera de la tabla no es la de esta celda
        }
        return -1;
    };

    struct List {
        int level;
        bool ended;  // ¿la ha dado Qt por acabada?
    };
    QList<List> lists;  // las abiertas
    const auto closeEnded = [&](int level) {  // las que tengan un nivel mayor que `level`
        while (!lists.isEmpty() && lists.last().ended && lists.last().level > level
               && currentList() >= 0) {
            closeDownTo(currentList());
            lists.removeLast();
        }
    };
    const auto number = [](const QRegularExpression &re, const QString &attributes) {
        return re.match(attributes).captured(1).toInt();
    };
    static const QRegularExpression blockIndentRe(QStringLiteral("-qt-block-indent: ?(\\d+)"));
    static const QRegularExpression listIndentRe(QStringLiteral("-qt-list-indent: ?(\\d+)"));
    static const QRegularExpression blockRe(QStringLiteral("^(?:p|pre|h[1-6]|hr|table)$"));

    qsizetype last = 0;
    auto it = tagRe.globalMatch(html);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        QStringView text = QStringView(html).mid(last, m.capturedStart() - last);
        // Dentro de un `<li>`, el salto de línea que pone Qt entre dos bloques se vería: lo de la lista
        // va con `white-space: pre-wrap`.
        if (m.captured(1).isEmpty() && text.endsWith(QLatin1Char('\n')) && open.contains(li))
            text.chop(1);
        out += text;
        last = m.capturedEnd();
        const QString tag = m.captured(2).toLower();
        if (!m.captured(1).isEmpty()) {
            if (isList(tag)) {
                const auto last = std::find_if(lists.rbegin(), lists.rend(),
                                               [](const List &list) { return !list.ended; });
                if (last != lists.rend())
                    last->ended = true;
            } else if (const qsizetype at = open.lastIndexOf(tag); tag != li && at >= 0) {
                lists.resize(std::count_if(open.cbegin(), open.cbegin() + at, isList));
                closeDownTo(at);
            }
            continue;
        }
        const int listLevel = qMax(1, number(listIndentRe, m.captured(3)));
        if (isList(tag))
            closeEnded(listLevel - 1);
        else if (tag == li)
            closeEnded(0);
        else if (blockRe.match(tag).hasMatch())
            closeEnded(number(blockIndentRe, m.captured(3)));
        if (tag == li) {
            closeDownTo(currentList() + 1);
        } else if (!open.isEmpty() && isList(open.last())) {
            out += QStringLiteral("<li style=\"list-style-type:none;\">");
            open << li;
        }
        out += QLatin1Char('<') + m.captured(2) + singleStyle(m.captured(3)) + QLatin1Char('>');
        if (!m.captured(3).endsWith(QLatin1Char('/'))) {
            open << tag;
            if (isList(tag))
                lists << List{listLevel, false};
        }
    }
    out += QStringView(html).mid(last);
    closeDownTo(0);
    // Un elemento que empieza por otra lista: con lo que Qt pone en su párrafo vacío, al volver a
    // leerlo lo da todo por vacío. El `<br />` se queda: sin él, lo une al elemento anterior.
    static const QRegularExpression emptyRe(
        QStringLiteral("(<li[^>]*?)-qt-paragraph-type:empty;([^>]*>)(?=<br />(?!</li>))"));
    return out.replace(emptyRe, QStringLiteral("\\1\\2"));
}

}  // namespace

QString htmlBodyToXhtml(const QString &fullHtml)
{
    QString inner;
    int start = fullHtml.indexOf(QLatin1String("<body"));
    if (start >= 0) {
        start = fullHtml.indexOf(QLatin1Char('>'), start);
        const int end = fullHtml.lastIndexOf(QLatin1String("</body>"));
        if (start >= 0 && end > start)
            inner = fullHtml.mid(start + 1, end - start - 1);
    }
    if (inner.isEmpty())
        inner = fullHtml;

    // `&nbsp;` no es una entidad XML válida sin DTD; los elementos vacíos deben
    // ir autocerrados (Qt ya lo hace, pero curamos `<br>`/`<hr>` por seguridad).
    inner.replace(QLatin1String("&nbsp;"), QLatin1String("&#160;"));
    static const QRegularExpression br(QStringLiteral("<br>"),
                                       QRegularExpression::CaseInsensitiveOption);
    inner.replace(br, QStringLiteral("<br/>"));
    static const QRegularExpression hr(QStringLiteral("<hr>"),
                                       QRegularExpression::CaseInsensitiveOption);
    inner.replace(hr, QStringLiteral("<hr/>"));
    return nestedLists(xmlChars(inner)).trimmed();
}

namespace {

// `data:` URI de una imagen del documento, o "" si no se puede obtener. Se
// conservan los bytes originales de los formatos que entiende el navegador.
QString imageDataUri(const QString &name, const QTextDocument *doc)
{
    static const QStringList browserFormats = {
        QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
        QStringLiteral("gif"), QStringLiteral("webp"), QStringLiteral("svg")};
    const ImageData image = imageData(name, doc, browserFormats);
    if (image.isNull())
        return QString();  // remota o ilegible: se deja el src original
    return QStringLiteral("data:%1;base64,%2")
        .arg(image.mediaType, QString::fromLatin1(image.bytes.toBase64()));
}

}  // namespace

QString toHtmlDocument(const QTextDocument *doc, const Language &language,
                       const QString &title)
{
    QString html = doc ? nestedLists(htmlOf(doc)) : QString();

    // Idioma en <html>: lo aprovechan el lector de pantalla, la separación silábica
    // y el corrector del navegador. Qt emite un `<html>` pelado.
    if (!language.odfLang.isEmpty()) {
        const QString tag = QStringLiteral("<html lang=\"%1\">").arg(language.odfLang);
        const int at = html.indexOf(QLatin1String("<html>"));
        if (at >= 0)
            html.replace(at, 6, tag);
    }

    // <title>: sin él el navegador rotula la pestaña con el nombre del fichero. El de una página
    // web ya lo ha escrito Qt.
    if (!title.isEmpty()) {
        static const QRegularExpression titleRe(QStringLiteral("<title>[^<]*</title>"));
        if (const QRegularExpressionMatch m = titleRe.match(html); m.hasMatch())
            html.remove(m.capturedStart(), m.capturedLength());
        const int head = html.indexOf(QLatin1String("<head>"));
        if (head >= 0)
            html.insert(head + 6, QStringLiteral("<title>%1</title>").arg(xmlEsc(title)));
    }

    // Imágenes embebidas: Qt deja la ruta relativa tal cual, así que el .html se
    // quedaba sin ellas en cuanto se movía de carpeta o se enviaba por correo.
    // Se resuelven contra el documento (que trae la baseUrl) y se meten como
    // `data:` URI; lo que no se pueda cargar —una URL remota— se deja igual.
    if (doc) {
        QHash<QString, QString> uris;
        html = replaceImageSources(html, [&](const QString &name) {
            if (name.startsWith(QLatin1String("data:")))
                return QString();
            if (!uris.contains(name))
                uris.insert(name, imageDataUri(name, doc));
            return uris.value(name);
        });
    }
    return html;
}

}  // namespace mdexport
