/// \file
/// \brief Implementación del dibujo de SVG.

#include "svgimage.h"

#include "svgcost.h"
#include "xmlmarkup.h"

#include <QBuffer>
#include <QHash>
#include <QImageReader>
#include <QRegularExpression>
#include <QSet>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>

namespace mdsvg {

namespace {

constexpr double kMaxElements = 50000;
constexpr double kEndless = kMaxElements * 2;
constexpr int kMaxDepth = 200;  // Qt dibuja con recursión
constexpr double kRulesPerElement = 500;  // selectores de CSS que Qt prueba en lo que dibuja uno

struct Reference {
    QString id;
    double times;
    double scale;  // a qué tamaño se repite
    Pen pen;       // lo que hereda el que se repite
};
struct Group {
    double elements = 0;
    double ink = 0;     // coste de los trazos, al tamaño que tienen en el grupo
    double length = 0;  // lo que miden, por si quien lo repite les pone otro trazo
    QList<Reference> references;
};

// Un elemento abierto.
struct Level {
    QString id;
    double scale;  // de lo que contiene, respecto al dibujo
    QTransform all;  // lo mismo, con todo lo que gira y mueve
    Pen pen;
    bool hidden;  // no se dibuja aquí, sino donde se repita
    bool text;
    bool buffered;  // se dibuja aparte y entero, aunque no se vea: lleva un filtro o una máscara
    bool masked;    // lleva una máscara
    // Lo que ocupa lo que contiene, en sus unidades; sin valor si no se sabe.
    std::optional<QRectF> box;
    bool exact;  // ¿es justo eso? De una curva, un trazo o un texto solo se sabe aproximadamente
};

bool isHidden(const QString &tag)
{
    static const QStringList hidden = {
        QStringLiteral("defs"), QStringLiteral("symbol"), QStringLiteral("marker"),
        QStringLiteral("mask"), QStringLiteral("pattern")};  // un `clipPath` no: Qt dibuja lo que lleva
    return hidden.contains(tag);
}

// Qt no aplica los recortes, así que lo que citan no se repite. Las gráficas de matplotlib llevan uno en
// cada figura.
bool isIgnored(QStringView property)
{
    return property.startsWith(QLatin1String("clip-path"));
}

// Lo que hay que saber del dibujo antes de copiarlo.
struct Header {
    QHash<QString, Filter> filters;  // por su id
    QSet<QString> masks;             // los id de las máscaras
    QSizeF size;     // el que declara, con decimales; nulo si no lo declara
    QSizeF viewBox;  // ídem
    QSizeF units;    // lo que abarca el dibujo en sus propias unidades
    QPointF origin;  // y dónde empieza
    bool moves = false;  // ¿puede haber algo donde no dicen los `transform`?
    double largestFont = 16;  // un texto que no dice el suyo puede heredarlo de quien lo repita
};

// Las medidas, como las toma Qt pero sin redondearlas: a un dibujo de menos de una unidad le
// salían cero, y a los de unas pocas les cambiaba la proporción.
// Una medida en otra unidad (`em`) vale cero, y entonces manda el `viewBox`.
double lengthOf(QStringView text, double whole)
{
    static const QRegularExpression length(
        QStringLiteral("^\\s*\\+?([0-9.]+(?:[eE][-+]?\\d+)?)\\s*(%|[a-z]*)\\s*$"),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = length.matchView(text);
    const double value = m.captured(1).toDouble();
    const QString unit = m.captured(2).toLower();
    static const QStringList same = {QString(), QStringLiteral("px"), QStringLiteral("pt"),
                                     QStringLiteral("pc")};
    return unit == QLatin1String("%")    ? value * whole / 100
           : unit == QLatin1String("mm") ? value * 3.543307
           : unit == QLatin1String("cm") ? value * 35.43307
           : unit == QLatin1String("in") ? value * 90
           : same.contains(unit)         ? value
                                         : 0;
}

void readSize(Header *header, const QXmlStreamAttributes &attributes)
{
    static const QRegularExpression separator(QStringLiteral("[\\s,]+"));
    const QStringList box = attributes.value(QLatin1String("viewBox")).toString().split(
        separator, Qt::SkipEmptyParts);
    if (box.size() == 4) {
        header->viewBox = QSizeF(box.at(2).toDouble(), box.at(3).toDouble());
        if (!header->viewBox.isEmpty())
            header->origin = QPointF(box.at(0).toDouble(), box.at(1).toDouble());
    }
    header->size = QSizeF(lengthOf(attributes.value(QLatin1String("width")), header->viewBox.width()),
                          lengthOf(attributes.value(QLatin1String("height")), header->viewBox.height()));
    if (qMin(header->size.width(), header->size.height()) < 1 && !header->viewBox.isEmpty())
        header->size = header->viewBox;
    if (header->size.isEmpty() || !std::isfinite(header->size.width() * header->size.height()))
        header->size = QSizeF();
    // En puntos y sin `viewBox`, Qt encoge el contenido, que va en píxeles, para que quepa.
    const bool points = attributes.value(QLatin1String("height")).trimmed().endsWith(
        QLatin1String("pt"), Qt::CaseInsensitive);
    header->units = !header->viewBox.isEmpty() ? header->viewBox : header->size * (points ? 1.25 : 1);
}

// Falso si está mal escrito o tiene demasiados elementos.
bool readHeader(const QString &svg, Header *header)
{
    QXmlStreamReader reader(svg);
    reader.setNamespaceProcessing(false);
    double elements = 0;
    int styleDepth = 0;
    int depth = 0;
    QString css;
    QString sizes;
    QString filter;      // en el que se está
    bool ended = false;  // lo que haya detrás del dibujo no se mira, aunque esté mal: Qt tampoco
    while (!ended && !reader.atEnd()) {
        switch (reader.readNext()) {
        case QXmlStreamReader::StartElement:
            ++depth;
            if (++elements > kMaxElements)
                return false;
            if (elements == 1)
                readSize(header, reader.attributes());
            if (const QStringView transform = reader.attributes().value(QLatin1String("transform"));
                !transform.isEmpty() && (elements == 1 || !isPlainTransform(transform)))
                header->moves = true;
            if (const QString tag = reader.qualifiedName().toString().section(QLatin1Char(':'), -1);
                tag == QLatin1String("filter")) {
                filter = reader.attributes().value(QLatin1String("id")).toString();
                header->filters.insert(filter, filterOf(reader.attributes()));
            } else if (const double cost = filterStepCost(tag); cost > 0) {
                header->filters[filter].perPixel += cost;
            } else if (tag == QLatin1String("mask")) {
                header->masks.insert(reader.attributes().value(QLatin1String("id")).toString());
            } else if (tag.startsWith(QLatin1String("animate")) || tag == QLatin1String("set")) {
                header->moves = true;
            }
            sizes += QStringLiteral("font-size:%1;%2;")
                         .arg(reader.attributes().value(QLatin1String("font-size")),
                              reader.attributes().value(QLatin1String("style")));
            if (styleDepth > 0
                || reader.qualifiedName().toString().section(QLatin1Char(':'), -1)
                       == QLatin1String("style"))
                ++styleDepth;
            break;
        case QXmlStreamReader::EndElement:
            styleDepth = qMax(0, styleDepth - 1);
            ended = --depth == 0;
            break;
        case QXmlStreamReader::Characters:
            if (styleDepth > 0)
                css += reader.text();
            break;
        default:
            break;
        }
    }
    static const QRegularExpression moved(QStringLiteral("(?<!text-)transform"),  // no un `text-transform`
                                          QRegularExpression::CaseInsensitiveOption);
    header->moves = header->moves || css.contains(moved) || sizes.contains(moved);
    header->largestFont = qMax(header->largestFont, qMax(largestFont(css), largestFont(sizes)));
    return !reader.hasError();
}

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

// ¿Se puede dibujar todo en un tiempo razonable, con lo que repite cada grupo?
bool isAffordable(const QHash<QString, Group> &groups, const QString &root)
{
    struct Total {
        double elements;
        double ink;
        double length;
    };
    constexpr Total endless = {kEndless, kEndless, kEndless};
    QHash<QString, Total> sizes;
    int depth = 0;
    const std::function<Total(const QString &)> sizeOf = [&](const QString &id) -> Total {
        const auto known = sizes.constFind(id);
        if (known != sizes.constEnd())
            return *known;
        const auto group = groups.constFind(id);
        if (group == groups.constEnd())
            return {0, 0, 0};
        if (depth > kMaxDepth)
            return endless;
        sizes.insert(id, endless);  // mientras se calcula: si vuelve a salir, es circular
        ++depth;
        Total total = {group->elements, group->ink, group->length};
        for (const Reference &r : group->references) {
            const Total part = sizeOf(r.id);
            total.elements = qMin(total.elements + part.elements * r.times, kEndless);
            total.ink += part.ink * r.times * r.scale;
            if (r.pen.stroke && r.scale > 0)
                total.ink += inkCost({part.length, 0}, r.pen, r.scale) * r.times;
            total.length += part.length * r.times * r.scale;
        }
        total.ink = qMin(total.ink, kEndless);
        --depth;
        sizes.insert(id, total);
        return total;
    };
    const Total all = sizeOf(root);
    return all.elements <= kMaxElements && all.ink <= kMaxElements;
}

// Copia de `source` que solo contiene lo que se puede dibujar sin peligro, o vacío si está mal
// escrito o es demasiado complejo para el tamaño al que se va a dibujar: ajustado a `box`, o al suyo
// si está vacío. Ese tamaño lo deja en `drawn`. Un dibujo que no dice lo que mide ocupa lo que
// ocupen sus figuras, que es `contents`; sin saberlo, `drawn` queda vacío.
//
// Se vuelve a escribir desde el XML ya leído, no se busca en el texto: con una entidad se puede
// disfrazar cualquier etiqueta.
QByteArray sanitized(const QString &source, const QSize &box, const QSize &contents, QSize *drawn)
{
    static const QRegularExpression url(QStringLiteral("url\\(\\s*[\"']?#([^\"')\\s]+)"));
    const QString root = QStringLiteral(" ");  // ningún id es un espacio
    QHash<QString, Group> groups;
    QList<Level> open;
    QString styles;
    double elements = 0;
    double vertices = 1;
    QHash<QString, int> masked;  // a cuántos les pone cada máscara una hoja de estilo
    int styleDepth = 0;
    // Las hojas que ya han salido: Qt no aplica a un elemento las que van detrás.
    Styles sheets;
    QString sheet;
    QString sheetType;

    const QString svg = mdxml::asVersion10(source);
    Header header;
    if (!readHeader(svg, &header))
        return {};
    const bool declared = !header.size.isEmpty();
    if (!declared) {
        header.size = contents;
        header.units = header.viewBox.isEmpty() ? QSizeF(contents) : header.viewBox;
    }
    // A cuántos píxeles sale cada unidad, que es de lo que depende lo que tarda un trazo.
    const QSize size = (box.isEmpty() ? header.size : header.size.scaled(box, Qt::KeepAspectRatio))
                           .toSize().expandedTo(QSize(1, 1));
    *drawn = header.size.isEmpty() ? QSize() : size;
    const QSizeF units = header.units;
    const double pixels = units.isEmpty() ? 1 : qMax(size.width() / units.width(),
                                                     size.height() / units.height());
    const double extent = std::hypot(size.width(), size.height());
    // Lo que se ve: si no tiene la misma proporción que el dibujo, también algo de alrededor.
    const double smallest = units.isEmpty() ? 1 : qMin(size.width() / units.width(),
                                                       size.height() / units.height());
    const QSizeF around = size.toSizeF() / smallest - units * 0.99;
    const QRectF visible = QRectF(header.origin, units)
                               .adjusted(-around.width(), -around.height(), around.width(), around.height());
    // Un relleno que no se ve no cuesta nada: hay iconos que llevan alrededor la hoja de la que salieron.
    const auto isUnseen = [&](const Level &level, const Outline &outline, const Pen &with) {
        if (!declared || header.moves || level.buffered || with.stroke || outline.box.isNull())
            return false;
        const QRectF at = level.all.mapRect(outline.box);
        return at.left() > visible.right() || at.right() < visible.left() || at.top() > visible.bottom()
               || at.bottom() < visible.top();
    };

    Pen pen;
    pen.fontSize = header.largestFont;
    // El dibujo entero y los grupos abiertos que se puedan repetir, con la escala a la que están.
    const auto forOwners = [&](const auto &add) {
        add(root, 1.0);
        double before = 1;
        for (const Level &o : std::as_const(open)) {
            if (!o.id.isEmpty())
                add(o.id, before);
            before = o.scale;
        }
    };
    // Suma una figura del último elemento abierto.
    const auto trace = [&](const Outline &outline, const Pen &with) {
        if (outline.length <= 0)
            return;
        const Level &level = open.constLast();
        const bool seen = !level.hidden && !isUnseen(level, outline, with);
        forOwners([&](const QString &owner, double ownerScale) {
            Group &g = groups[owner];
            const double scale = level.scale / ownerScale * pixels;
            g.length += outline.length * scale;
            if (owner == root) {
                if (seen)
                    g.ink += inkCost(outline, with, scale, extent);
                return;
            }
            // Repetido a otro tamaño, un trazo fino puede dejar de serlo.
            Pen thick = with;
            thick.width = qMax(thick.width, 1.01 / scale);
            g.ink += inkCost(outline, thick, scale);
        });
    };

    // Lo que ocupa cada elemento que se pueda repetir, en las unidades de donde está.
    struct Box {
        QRectF area;
        bool exact;
    };
    QHash<QString, Box> boxes;
    static const QStringList unmeasured = {QStringLiteral("symbol"), QStringLiteral("svg"),
                                           QStringLiteral("video")};
    const auto grow = [](std::optional<QRectF> &outer, const QRectF &box) {
        if (outer && !box.isNull())
            outer = outer->isNull() ? box : outer->united(box);
    };
    QPointF textAt;      // dónde empieza el texto en el que se está
    double textRun = 0;  // y lo que puede medir lo que lleva
    // Suma el filtro y la máscara del último elemento abierto, cuando ya se sabe lo que ocupa (si no, lo que el
    // dibujo), y le apunta al que lo contiene lo que ocupa él.
    const auto closeBox = [&] {
        const Level &level = open.constLast();
        if (!level.pen.filters.isEmpty() || level.masked) {
            const QTransform &t = level.all;
            const QSizeF scale = QSizeF(std::hypot(t.m11(), t.m12()), std::hypot(t.m21(), t.m22())) * pixels;
            QList<Filter> filters;
            for (const QString &id : level.pen.filters)
                filters << header.filters.value(id);
            // Además de los pasos del filtro, Qt rehace entera la zona cuando está girada, y otra vez, con
            // filtro o sin él, si hay una máscara: esas, con el rectángulo sin girar que las contiene.
            const int passes = int(!filters.isEmpty() && t.type() > QTransform::TxScale) + int(level.masked);
            if (filters.isEmpty())
                filters << Filter{0, false, {1, 1}};
            double cost = 0;
            for (Filter filter : std::as_const(filters)) {
                if (!level.box) {
                    cost = qMax(cost, (filter.perPixel + passes * kBufferCost) * size.width() * size.height());
                    continue;
                }
                if (filter.zone.width() < 0)
                    filter.zone.setWidth(units.width());
                if (filter.zone.height() < 0)
                    filter.zone.setHeight(units.height());
                const QSizeF box = level.box->size();
                const QSizeF zone = filter.userSpace ? filter.zone
                                                     : QSizeF(box.width() * filter.zone.width(),
                                                              box.height() * filter.zone.height());
                const bool exact = level.exact && t.type() <= QTransform::TxScale;
                cost = qMax(cost, filterCost(filter, QSizeF(box.width() * scale.width(), box.height() * scale.height()),
                                             scale, exact)
                                      + filterCost({passes * kBufferCost, false, {1, 1}},
                                                   t.mapRect(QRectF(QPointF(), zone)).size() * pixels, {}, exact));
            }
            forOwners([&](const QString &owner, double) {
                if (owner != root || !level.hidden)
                    groups[owner].ink += cost;
            });
        }
        if (open.size() < 2)
            return;
        const Level &parent = open.at(open.size() - 2);
        bool ok = false;
        const QTransform inner = level.all * parent.all.inverted(&ok);
        const std::optional<QRectF> box =
            level.box && ok ? std::optional(inner.mapRect(*level.box)) : std::nullopt;
        if (box && !level.id.isEmpty())
            boxes.insert(level.id, {*box, level.exact});
        open[open.size() - 2].exact = parent.exact && level.exact && inner.type() <= QTransform::TxScale;
        // Para Qt, un grupo ocupa también lo que tiene dentro y no se dibuja.
        std::optional<QRectF> &outer = open[open.size() - 2].box;
        if (!box)
            outer.reset();
        else
            grow(outer, *box);
    };

    QByteArray out;
    QXmlStreamWriter writer(&out);
    QXmlStreamReader reader(svg);
    // Los prefijos se copian tal cual, como parte del nombre.
    reader.setNamespaceProcessing(false);
    bool ended = false;
    while (!ended && !reader.atEnd()) {
        switch (reader.readNext()) {
        case QXmlStreamReader::StartElement: {
            ++elements;
            if (elements > kMaxElements || open.size() >= kMaxDepth
                || elements * double(sheets.count()) > kMaxElements * kRulesPerElement)
                return {};
            const QString name = reader.qualifiedName().toString();
            writer.writeStartElement(name);
            if (styleDepth > 0 || name.section(QLatin1Char(':'), -1) == QLatin1String("style")) {
                if (styleDepth == 0)
                    sheetType = reader.attributes().value(QLatin1String("type")).toString();
                ++styleDepth;
            }
            QList<Reference> references;
            QStringList repeated;  // los id de lo que repite un `use`
            const QXmlStreamAttributes attributes = reader.attributes();
            // Una marca (`marker`) se dibuja en cada vértice del trazo.
            const QString tag = name.section(QLatin1Char(':'), -1);
            const Outline outline = outlineOf(tag, attributes);
            const double corners = 1 + outline.vertices;
            vertices += corners;
            Level level = open.isEmpty() ? Level{QString(), 1, {}, pen, false, false, false, false, {}, true}
                                         : open.constLast();
            level.id.clear();
            const QTransform transform =
                transformOf(attributes.value(QLatin1String("transform")).toString());
            level.scale = qMax(1e-9, level.scale * scaleOf(transform));
            level.all = transform * level.all;
            level.hidden = level.hidden || isHidden(tag);
            level.text = level.text || tag == QLatin1String("text") || tag == QLatin1String("textArea");
            sheets.apply(&level.pen, tag, attributes);
            for (const QString &id : std::as_const(level.pen.masks))
                ++masked[id];
            level.hidden = level.hidden || (level.pen.none && !level.pen.shown);
            level.buffered = level.buffered || !level.pen.filters.isEmpty() || !level.pen.masks.isEmpty();
            level.masked = std::any_of(level.pen.masks.cbegin(), level.pen.masks.cend(),
                                       [&header](const QString &id) { return header.masks.contains(id); });
            Pen inherited = level.pen;  // en píxeles, como lo que miden los grupos
            inherited.width *= pixels;
            inherited.period *= pixels;
            const bool first = open.isEmpty() && declared;
            if (first) {
                // Qt redondea el tamaño a píxeles enteros, y no dibuja nada si sale cero.
                const double grow = 1000 / qMin(header.size.width(), header.size.height());
                writer.writeAttribute(QStringLiteral("width"),
                                      QString::number(header.size.width() * grow, 'f', 3));
                writer.writeAttribute(QStringLiteral("height"),
                                      QString::number(header.size.height() * grow, 'f', 3));
                if (header.viewBox.isEmpty())
                    writer.writeAttribute(QStringLiteral("viewBox"),
                                          QStringLiteral("0 0 %1 %2").arg(units.width())
                                              .arg(units.height()));
            }
            for (const QXmlStreamAttribute &a : attributes) {
                const QString key = a.qualifiedName().toString();
                if (first && (key == QLatin1String("width") || key == QLatin1String("height")
                              || (key == QLatin1String("viewBox") && header.viewBox.isEmpty())))
                    continue;
                const QString value = a.value().toString();
                const QString local = key.section(QLatin1Char(':'), -1).toLower();
                if (local == QLatin1String("href") || local == QLatin1String("src")) {
                    if (value.startsWith(QLatin1Char('#'))) {
                        references.append({value.mid(1), 1, level.scale, inherited});
                        repeated << value.mid(1);
                    } else if (!isEmbeddedBitmap(value))
                        continue;
                }
                if (local == QLatin1String("id"))
                    level.id = value;
                writer.writeAttribute(key, value);
                auto it = url.globalMatch(value);
                while (it.hasNext()) {
                    const QRegularExpressionMatch m = it.next();
                    // En un `style`, de qué propiedad es: los hay con `marker:none` y un filtro.
                    const QStringView before = QStringView(value).first(m.capturedStart());
                    const QStringView property =
                        key != QLatin1String("style")
                            ? QStringView(key)
                            : before.sliced(before.lastIndexOf(QLatin1Char(';')) + 1).trimmed();
                    if (isIgnored(property))
                        continue;
                    const bool mask = property.contains(QLatin1String("mask"), Qt::CaseInsensitive);
                    level.buffered = level.buffered || mask;
                    level.masked = level.masked || (mask && header.masks.contains(m.captured(1)));
                    const bool marker = property.startsWith(QLatin1String("marker"));
                    references.append({m.captured(1), marker ? corners : 1,
                                       level.scale * (marker ? qMax(1.0, level.pen.width) : 1),
                                       Pen()});
                }
            }
            level.box.reset();
            level.exact = !level.text && (outline.length <= 0 || (tag == QLatin1String("rect") && !level.pen.stroke));
            const double edge = level.pen.stroke ? level.pen.width / 2 : 0;
            if (tag == QLatin1String("use")) {
                // Con un trazo, que lo hereda lo repetido, no se sabe cuánto crece.
                if (const auto it = boxes.constFind(repeated.value(0));
                    repeated.size() == 1 && it != boxes.cend() && !level.pen.stroke) {
                    level.box = it->area.translated(sideOf(attributes.value(QLatin1String("x"))),
                                                    sideOf(attributes.value(QLatin1String("y"))));
                    level.exact = it->exact;
                }
            } else if (level.text) {
                // Un `tspan` no tiene su propio sitio. El de otros elementos no se sabe.
                if (tag == QLatin1String("text")) {
                    bool known = true;
                    const auto place = [&](const char *name) {
                        const QStringView value = attributes.value(QLatin1String(name));
                        bool ok = true;
                        const double number = value.isEmpty() ? 0 : value.toDouble(&ok);
                        known = known && ok;
                        return number;
                    };
                    textAt = QPointF(place("x"), place("y"));
                    textRun = 0;
                    // Para Qt, uno vacío también ocupa su sitio.
                    const double font = level.pen.fontSize;
                    if (known)
                        level.box = QRectF(textAt.x(), textAt.y() - 1.5 * font, 0, 2.2 * font);
                } else if (tag == QLatin1String("tspan")) {
                    level.box = QRectF();
                }
            } else if (outline.length > 0 || tag == QLatin1String("image")) {
                level.box = outline.box.adjusted(-edge, -edge, edge, edge);
            } else if (!unmeasured.contains(tag)) {
                level.box = QRectF();
            }
            open << level;
            forOwners([&](const QString &owner, double ownerScale) {
                Group &g = groups[owner];
                ++g.elements;
                for (Reference r : std::as_const(references)) {
                    r.scale = owner == root && level.hidden ? 0 : r.scale / ownerScale;
                    g.references << r;
                }
            });
            trace(outline, level.pen);
            break;
        }
        case QXmlStreamReader::EndElement:
            closeBox();
            open.removeLast();
            ended = open.isEmpty();
            if (styleDepth == 1) {
                sheets.add(sheet, sheetType);
                styles += sheet;
                sheet.clear();
            }
            styleDepth = qMax(0, styleDepth - 1);
            writer.writeEndElement();
            break;
        case QXmlStreamReader::Characters:
            if (styleDepth > 0)
                sheet += reader.text();
            else if (!open.isEmpty() && open.constLast().text) {
                const QStringView text = reader.text();
                const qsizetype letters = std::count_if(text.cbegin(), text.cend(),
                                                        [](QChar c) { return !c.isSpace(); });
                const Pen &own = open.constLast().pen;
                trace(outlineOfText(letters, own.fontSize), textPen(own));
                // La mitad a cada lado, que puede estar centrado: de media, una letra mide poco más de la mitad
                // que de alto. Son mucho más anchas algunas ligaduras y lo que no es del plano básico.
                textRun += 1.1 * own.fontSize * double(text.size());
                const double margin = own.stroke ? 2 * qMax(own.width, textPen(own).width) : 0;
                std::optional<QRectF> &around = open.last().box;
                if (std::any_of(text.cbegin(), text.cend(), [](QChar c) {
                        return c.isSurrogate() || (c.unicode() >= 0xFB50 && c.unicode() <= 0xFDFF);
                    }))
                    around.reset();
                grow(around, QRectF(textAt.x() - textRun / 2, textAt.y() - 1.5 * own.fontSize, textRun,
                                    2.2 * own.fontSize)
                                 .adjusted(-margin, -margin, margin, margin));
            }
            writer.writeCharacters(reader.text().toString());
            break;
        default:
            break;  // ni DOCTYPE, ni instrucciones, ni comentarios
        }
    }
    if (reader.hasError())
        return {};

    // Lo que repite una hoja de estilo puede aplicarse a cualquier elemento, o a los que estén dentro;
    // una máscara, no.
    static const QRegularExpression rule(
        QStringLiteral("([\\w-]+)\\s*:[^;{}]*?url\\(\\s*[\"']?#([^\"')\\s]+)"));
    const double times = styles.contains(QLatin1String("marker")) ? vertices : elements;
    auto it = rule.globalMatch(styles);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        if (isIgnored(m.capturedView(1)))
            continue;
        const bool own = m.captured(1) == QLatin1String("mask");
        groups[root].references.append({m.captured(2), own ? masked.value(m.captured(2)) : times, 1, Pen()});
    }
    return isAffordable(groups, root) ? out : QByteArray();
}

// Con \p box vacío, a su tamaño.
QImage draw(const QString &svg, const QSize &box)
{
    QSize size;
    QByteArray bytes = sanitized(svg, box, QSize(), &size);
    if (size.isEmpty() && !bytes.isEmpty()) {
        QBuffer buffer(&bytes);
        buffer.open(QIODevice::ReadOnly);
        const QSize contents = QImageReader(&buffer, "svg").size();
        buffer.close();
        if (!contents.isEmpty())
            bytes = sanitized(svg, box, contents, &size);
    }
    if (bytes.isEmpty() || size.isEmpty())
        return {};
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer, "svg");
    reader.setScaledSize(size);
    return reader.read();
}

}  // namespace

QImage render(const QString &svg, const QSize &box)
{
    return box.isEmpty() ? QImage() : draw(svg, box);
}

QImage image(const QString &svg)
{
    return draw(svg, QSize());
}

}  // namespace mdsvg
