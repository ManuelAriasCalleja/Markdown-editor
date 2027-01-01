/// \file
/// \brief Implementación del cálculo de lo que cuesta dibujar un SVG.

#include "svgcost.h"

#include <QPointF>
#include <QRectF>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>

namespace mdsvg {

namespace {

constexpr double kPi = 3.14159265358979;
constexpr double kFar = 1e300;

// Lee los números de un atributo, separados como sea («1-2.5.3» son tres).
class Numbers
{
public:
    explicit Numbers(QStringView text) : m_text(text) {}

    // La orden de un trazo que haya aquí, o nulo si sigue un número.
    char16_t command()
    {
        skip();
        if (m_at >= m_text.size() || !m_text.at(m_at).isLetter())
            return 0;
        return m_text.at(m_at++).unicode();
    }
    bool next(double *value)
    {
        skip();
        const qsizetype start = m_at;
        bool point = false;
        for (; m_at < m_text.size(); ++m_at) {
            const char16_t c = m_text.at(m_at).unicode();
            const bool sign = c == u'-' || c == u'+';
            const char16_t before = m_at > start ? m_text.at(m_at - 1).unicode() : u'\0';
            if (sign ? m_at > start && before != u'e' && before != u'E'
                     : c == u'.' ? point
                                 : !(c >= u'0' && c <= u'9')
                                       && !((c == u'e' || c == u'E') && m_at > start))
                break;
            point = point || c == u'.';
        }
        bool ok = false;
        *value = m_text.mid(start, m_at - start).toDouble(&ok);
        ok = ok && std::isfinite(*value);
        return ok;
    }
    // Las dos marcas de un arco pueden ir pegadas a lo que las sigue.
    bool flag(bool *on)
    {
        skip();
        if (m_at >= m_text.size())
            return false;
        const QChar c = m_text.at(m_at++);
        *on = c == QLatin1Char('1');
        return *on || c == QLatin1Char('0');
    }
    bool atEnd()
    {
        skip();
        return m_at >= m_text.size();
    }

private:
    void skip()
    {
        while (m_at < m_text.size()
               && (m_text.at(m_at).isSpace() || m_text.at(m_at) == QLatin1Char(',')))
            ++m_at;
    }

    QStringView m_text;
    qsizetype m_at = 0;
};

class Tracer
{
public:
    void moveTo(QPointF p)
    {
        m_start = p;
        m_at = p;
        include(p);
    }
    void lineTo(QPointF p)
    {
        m_step = std::hypot(p.x() - m_at.x(), p.y() - m_at.y());
        m_outline.length += m_step;
        m_at = p;
        include(p);
    }
    void close() { lineTo(m_start); }
    void add(double length) { m_outline.length += length; }
    // Hasta aquí llega el trazo, aunque no tenga un vértice: solo cuenta para la caja.
    void reach(QPointF p)
    {
        if (!std::isfinite(p.x()) || !std::isfinite(p.y()))
            return;
        m_reach = QRectF(QPointF(qMin(m_reach.left(), p.x()), qMin(m_reach.top(), p.y())),
                         QPointF(qMax(m_reach.right(), p.x()), qMax(m_reach.bottom(), p.y())));
    }
    QPointF at() const { return m_at; }
    double lastStep() const { return m_step; }
    Outline outline()
    {
        m_outline.box = QRectF(QPointF(m_left, m_top), QPointF(m_right, m_bottom));
        m_outline.diagonal = std::hypot(m_outline.box.width(), m_outline.box.height());
        if (!m_empty) {
            reach(m_outline.box.topLeft());
            reach(m_outline.box.bottomRight());
            m_outline.box = m_reach;
        }
        return m_outline;
    }

private:
    void include(QPointF p)
    {
        m_left = m_empty ? p.x() : qMin(m_left, p.x());
        m_right = m_empty ? p.x() : qMax(m_right, p.x());
        m_top = m_empty ? p.y() : qMin(m_top, p.y());
        m_bottom = m_empty ? p.y() : qMax(m_bottom, p.y());
        m_empty = false;
        ++m_outline.vertices;
    }

    Outline m_outline;
    QPointF m_start, m_at;
    double m_left = 0, m_right = 0, m_top = 0, m_bottom = 0;
    double m_step = 0;
    bool m_empty = true;
    QRectF m_reach = QRectF(QPointF(kFar, kFar), QPointF(-kFar, -kFar));  // vacía: del revés
};

// Apunta por dónde pasa un arco, que puede salirse mucho de la caja de sus extremos.
void reachArc(Tracer *tracer, QPointF from, QPointF to, QSizeF radii, double rotation, bool large,
              bool sweep)
{
    const double rx = std::abs(radii.width());
    const double ry = std::abs(radii.height());
    const double c = std::cos(rotation * kPi / 180);
    const double s = std::sin(rotation * kPi / 180);
    // Donde la elipse es un círculo de radio 1, con el origen en el punto de partida.
    const QPointF step = to - from;
    const QPointF end((step.x() * c + step.y() * s) / rx, (step.y() * c - step.x() * s) / ry);
    const double chord = std::hypot(end.x(), end.y());
    if (!(chord > 0) || !std::isfinite(chord))
        return;  // sin radios es una línea
    const double radius = qMax(1.0, chord / 2);  // si no llega, se agranda
    const double away = std::sqrt(qMax(0.0, radius * radius - chord * chord / 4))
                        * (large == sweep ? -1 : 1) / chord;
    const QPointF center(end.x() / 2 - end.y() * away, end.y() / 2 + end.x() * away);
    const double start = std::atan2(-center.y(), -center.x());
    double turn = std::atan2(end.y() - center.y(), end.x() - center.x()) - start;
    if (sweep && turn < 0)
        turn += 2 * kPi;
    else if (!sweep && turn > 0)
        turn -= 2 * kPi;
    constexpr int kSteps = 24;
    for (int i = 1; i < kSteps; ++i) {
        const double angle = start + turn * i / kSteps;
        const double x = (center.x() + radius * std::cos(angle)) * rx;
        const double y = (center.y() + radius * std::sin(angle)) * ry;
        tracer->reach(from + QPointF(x * c - y * s, x * s + y * c));
    }
}

Outline outlineOfPath(QStringView d)
{
    Tracer tracer;
    Numbers in(d);
    char16_t command = 0;
    char16_t before = 0;  // la orden anterior, en minúscula
    QPointF control;      // y su último punto de control
    while (!in.atEnd()) {
        if (const char16_t c = in.command()) {
            command = c;
            if (c == u'z' || c == u'Z') {
                tracer.close();
                before = u'z';
                continue;
            }
        }
        const char16_t kind = QChar(command).toLower().unicode();
        const QPointF origin = QChar(command).isLower() ? tracer.at() : QPointF();
        const auto point = [&in, &origin](QPointF *p) {
            double x = 0;
            double y = 0;
            if (!in.next(&x) || !in.next(&y))
                return false;
            *p = origin + QPointF(x, y);
            return true;
        };
        double a = 0;
        double b = 0;
        QPointF p;
        if (kind == u'm' && point(&p)) {
            tracer.moveTo(p);
            command = command == u'm' ? u'l' : u'L';  // los pares que sigan son líneas
        } else if (kind == u'h' && in.next(&a)) {
            tracer.lineTo({origin.x() + a, tracer.at().y()});
        } else if (kind == u'v' && in.next(&a)) {
            tracer.lineTo({tracer.at().x(), origin.y() + a});
        } else if (kind == u'a' && in.next(&a) && in.next(&b)) {
            double rotation = 0;
            bool large = false;
            bool sweep = false;
            if (!in.next(&rotation) || !in.flag(&large) || !in.flag(&sweep) || !point(&p))
                break;
            reachArc(&tracer, tracer.at(), p, {a, b}, rotation, large, sweep);
            tracer.lineTo(p);  // un arco corto mide como mucho la mitad más que su cuerda
            tracer.add(large ? 2 * kPi * qMax(std::abs(a), std::abs(b)) : tracer.lastStep() * 0.6);
        } else if (kind == u'l' || kind == u't' || kind == u's' || kind == u'q' || kind == u'c') {
            const int points = kind == u'c' ? 3 : kind == u's' || kind == u'q' ? 2 : 1;
            // `s` y `t` no dicen su primer punto de control: es el reflejo del anterior.
            const bool follows = kind == u's' ? before == u'c' || before == u's'
                                              : kind == u't' && (before == u'q' || before == u't');
            const QPointF reflected = follows ? 2 * tracer.at() - control : tracer.at();
            if (kind == u's' || kind == u't')
                tracer.reach(reflected);
            control = reflected;
            bool ok = true;
            for (int i = 0; ok && i < points; ++i) {
                ok = point(&p);
                if (ok && i + 1 < points)
                    control = p;
                if (ok)
                    tracer.lineTo(p);
            }
            if (!ok)
                break;
        } else {
            break;  // como Qt: se dibuja hasta donde se entiende
        }
        before = kind;
    }
    return tracer.outline();
}

Outline outlineOfPoints(QStringView points, bool closed)
{
    Tracer tracer;
    Numbers in(points);
    double x = 0;
    double y = 0;
    for (bool first = true; in.next(&x) && in.next(&y); first = false) {
        if (first)
            tracer.moveTo({x, y});
        else
            tracer.lineTo({x, y});
    }
    if (closed)
        tracer.close();
    return tracer.outline();
}

// Con una unidad que Qt no conoce (`em`), nada: sigue con el tamaño que tenía.
double fontSizeOf(QStringView value)
{
    static const QRegularExpression size(
        QStringLiteral("^\\s*\\+?([0-9.]+(?:[eE][-+]?\\d+)?)\\s*(px|pt|pc|mm|cm|in|%)?\\s*$"));
    const QRegularExpressionMatch m = size.matchView(value);
    const double number = m.captured(1).toDouble();
    const QString unit = m.captured(2);
    return unit == QLatin1String("mm")   ? number * 3.543307
           : unit == QLatin1String("cm") ? number * 35.43307
           : unit == QLatin1String("in") ? number * 90
                                         : number;
}

// Con `worst` se queda con lo más caro de lo que había y esto. Sin `sure` no se sabe si Qt le hará
// caso, y lo que abarata un elemento no cuenta.
void setProperty(Pen *pen, QStringView name, QStringView value, bool worst, bool sure)
{
    value = value.trimmed();
    if (name == QLatin1String("font-size")) {
        if (const double size = fontSizeOf(value); size > 0)
            pen->fontSize = worst ? qMax(pen->fontSize, size) : size;
        return;
    }
    const bool mask = name == QLatin1String("mask");
    if (mask || name == QLatin1String("filter")) {
        static const QRegularExpression url(QStringLiteral("url\\(\\s*[\"']?#([^\"')\\s]+)"));
        const QString id = url.matchView(value).captured(1);
        if (mask)
            pen->masks << id;
        else if (sure)
            pen->filters = {id};
        else
            pen->filters << id;
    } else if (name == QLatin1String("display")) {
        if (value != QLatin1String("none"))
            pen->shown = true;
        else if (sure)
            pen->none = true;
    } else if (name == QLatin1String("stroke")) {
        const bool on = value != QLatin1String("none") && value != QLatin1String("transparent");
        pen->stroke = on || (worst && pen->stroke);
    } else if (name == QLatin1String("fill")) {
        const bool on = value != QLatin1String("none") && value != QLatin1String("transparent");
        pen->fill = on || (worst && pen->fill);
    } else if (name == QLatin1String("stroke-linecap")) {
        pen->round = value == QLatin1String("round") || (worst && pen->round);
    } else if (name == QLatin1String("stroke-width")) {
        double width = 0;
        if (Numbers(value).next(&width))
            pen->width = worst ? qMax(pen->width, width) : width;
    } else if (name == QLatin1String("stroke-dasharray")) {
        QString list = value.toString();
        list.remove(QLatin1String("px"));
        Numbers in(list);
        double period = 0;
        double dash = 0;
        int count = 0;
        for (; in.next(&dash); ++count)
            period += std::abs(dash);
        if (count % 2)
            period *= 2;
        if (!worst || pen->period <= 0)
            pen->period = period;
        else if (period > 0)
            pen->period = qMin(pen->period, period);
    }
}

// Dónde acaba cada una de las declaraciones del principio que están bien escritas. Detrás de algo mal
// escrito, de un comentario o de unas comillas sin cerrar, Qt no lee nada más.
QList<qsizetype> plainEnds(QStringView declarations)
{
    static const QRegularExpression plain(QStringLiteral(
        "\\G\\s*-?[A-Za-z_][\\w-]*\\s*:(?!\\s*;)"
        "(?:[\\w\\s.,%+!-]|#\\w|\"[^\"\\\\]*\"|'[^'\\\\]*'|\\([^\"'()\\\\/]*\\))*+;"));
    QList<qsizetype> ends = {0};
    auto it = plain.globalMatchView(declarations);
    while (it.hasNext())
        ends << it.next().capturedEnd();
    return ends;
}

bool isPlain(QStringView declarations)
{
    return plainEnds(declarations).constLast() == declarations.size();
}

// Las de una regla son para un elemento con esos atributos, `own`, que para Qt mandan sobre ella. Sin él,
// son las de un `style`.
void setDeclarations(Pen *pen, QStringView css, bool worst, const QXmlStreamAttributes *own)
{
    const QList<QStringView> declarations = css.split(QLatin1Char(';'));
    // De una pasada: un `style` puede llevar miles.
    const QList<qsizetype> ends = own ? QList<qsizetype>() : plainEnds(css);
    for (const QStringView d : declarations)
        if (const qsizetype colon = d.indexOf(QLatin1Char(':')); colon > 0)
            setProperty(pen, d.left(colon).trimmed(), d.mid(colon + 1),
                        worst || (own && own->hasAttribute(d.left(colon).trimmed().toString())),
                        std::binary_search(ends.cbegin(), ends.cend(), d.begin() - css.begin()));
}

}  // namespace

void Styles::add(const QString &css, QStringView type)
{
    static const QRegularExpression comment(QStringLiteral("/\\*.*?(?:\\*/|$)"),
                                            QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression rule(QStringLiteral("([^{}]*)\\{([^{}]*)(\\}?)"));
    // Lo último del selector es el elemento al que se aplica: `g .a` es `.a`.
    static const QRegularExpression subject(QStringLiteral("([.#]?[\\w-]+)$"));
    QString text = css;
    text.remove(comment);
    // Con otro `type`, Qt no la aplica; con una `@`, quizá esté dentro de un `@media`. Y de lo que va detrás
    // de una regla mal escrita no se sabe.
    static const QRegularExpression plainSelectors(
        QStringLiteral("^\\s*+(?:(?:[.#]?-?[A-Za-z_][\\w-]*|\\*)(?:\\s*[>,]\\s*|\\s+|$|(?=[.#])))+$"));
    bool clean = (type.isNull() || type.compare(QLatin1String("text/css"), Qt::CaseInsensitive) == 0)
                 && !text.contains(QLatin1Char('@'));
    auto it = rule.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        QString declarations = m.captured(2).trimmed();
        if (!declarations.isEmpty() && !declarations.endsWith(QLatin1Char(';')))
            declarations += QLatin1Char(';');
        clean = clean && !m.captured(3).isEmpty() && plainSelectors.match(m.captured(1)).hasMatch()
                && !m.captured(1).trimmed().endsWith(QLatin1Char(',')) && isPlain(declarations);
        const QStringList selectors = m.captured(1).split(QLatin1Char(','));
        for (const QString &selector : selectors) {
            ++m_count;
            // De `.a:first-child` o `.a[id]` no se sabe a cuáles.
            const QRegularExpressionMatch last = subject.match(
                selector.contains(QLatin1Char(':')) ? QString() : selector.trimmed());
            const bool sure = clean && last.hasMatch() && last.captured(1) == selector.trimmed();
            m_rules[last.hasMatch() ? last.captured(1) : QStringLiteral("*")] << Rule{m.captured(2), sure};
        }
    }
}

void Styles::apply(Pen *pen, const QString &tag, const QXmlStreamAttributes &attributes) const
{
    pen->filters.clear();
    pen->none = false;
    pen->shown = false;
    for (const QXmlStreamAttribute &a : attributes)
        if (a.qualifiedName() != QLatin1String("style"))
            setProperty(pen, a.qualifiedName(), a.value(), false, true);
    pen->masks.clear();  // los de los atributos ya los cuenta quien los copia
    if (!m_rules.isEmpty()) {
        QStringList keys = {QStringLiteral("*"), tag};
        keys << QLatin1Char('#') + attributes.value(QLatin1String("id")).toString();
        const QStringList classes = attributes.value(QLatin1String("class")).toString().split(
            QLatin1Char(' '), Qt::SkipEmptyParts);
        for (const QString &name : classes)
            keys << QLatin1Char('.') + name;
        bool worst = false;  // la primera regla manda sobre lo heredado
        for (const QString &key : std::as_const(keys)) {
            const QList<Rule> rules = m_rules.value(key);
            for (const Rule &rule : rules) {
                setDeclarations(pen, rule.declarations, worst || !rule.sure, &attributes);
                worst = true;
            }
        }
    }
    const QStringList masks = pen->masks;
    setDeclarations(pen, attributes.value(QLatin1String("style")), false, nullptr);
    pen->masks = masks;
}

QTransform transformOf(const QString &transform)
{
    static const QRegularExpression function(QStringLiteral("(\\w+)\\s*\\(([^)]*)\\)"));
    QTransform all;
    auto it = function.globalMatch(transform);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const QString name = m.captured(1);
        QList<double> n;
        double value = 0;
        for (Numbers in(m.capturedView(2)); n.size() < 6 && in.next(&value);)
            n << value;
        const double a = n.value(0);
        QTransform one;
        if (name == QLatin1String("scale") && !n.isEmpty())
            one.scale(a, n.value(1, a));
        else if (name == QLatin1String("translate"))
            one.translate(a, n.value(1));
        else if (name == QLatin1String("rotate"))
            one.translate(n.value(1), n.value(2)).rotate(a).translate(-n.value(1), -n.value(2));
        else if (name == QLatin1String("matrix") && n.size() == 6)
            one = QTransform(n[0], n[1], n[2], n[3], n[4], n[5]);
        else if (name == QLatin1String("skewX"))
            one.shear(std::tan(a * kPi / 180), 0);
        else if (name == QLatin1String("skewY"))
            one.shear(0, std::tan(a * kPi / 180));
        all = one * all;
    }
    return all;
}

bool isPlainTransform(QStringView transform)
{
    static const QRegularExpression plain([] {
        const QString number = QStringLiteral("[-+]?(?:\\d+\\.?\\d*|\\.\\d+)(?:e[-+]?\\d+)?");
        const QString next = QStringLiteral("(?:\\s*,\\s*|\\s+)") + number;
        return QStringLiteral("^(?:[\\s,]*(?:(?:translate|scale)\\(\\s*%1(?:%2)?|rotate\\(\\s*%1(?:%2%2)?"
                              "|skew[XY]\\(\\s*%1|matrix\\(\\s*%1(?:%2){5})\\s*\\))*+\\s*$")
            .arg(number, next);
    }());
    return plain.matchView(transform).hasMatch();
}

double sideOf(QStringView text)
{
    text = text.trimmed();
    double value = 0;
    if (!Numbers(text).next(&value))
        return 0;
    return text.endsWith(QLatin1String("in"))   ? value * 90
           : text.endsWith(QLatin1String("cm")) ? value * 35.43307
           : text.endsWith(QLatin1String("mm")) ? value * 3.543307
           : text.endsWith(QLatin1String("pt")) ? value * 1.25
                                                : value;
}

double scaleOf(const QTransform &t)
{
    return qMax(std::hypot(t.m11(), t.m12()), std::hypot(t.m21(), t.m22()));
}

Outline outlineOf(const QString &tag, const QXmlStreamAttributes &attributes)
{
    const auto number = [&attributes](const char *name) {
        double value = 0;
        const QStringView text = attributes.value(QLatin1String(name));
        return Numbers(text).next(&value) ? value : 0.0;
    };
    if (tag == QLatin1String("path"))
        return outlineOfPath(attributes.value(QLatin1String("d")));
    if (tag == QLatin1String("polyline") || tag == QLatin1String("polygon"))
        return outlineOfPoints(attributes.value(QLatin1String("points")),
                               tag == QLatin1String("polygon"));
    if (tag == QLatin1String("line")) {
        const double length = std::hypot(number("x2") - number("x1"), number("y2") - number("y1"));
        return {length, length, 2,
                QRectF(QPointF(number("x1"), number("y1")), QPointF(number("x2"), number("y2")))
                    .normalized()};
    }
    if (tag == QLatin1String("rect")) {
        const double w = sideOf(attributes.value(QLatin1String("width")));
        const double h = sideOf(attributes.value(QLatin1String("height")));
        return {2 * (w + h), std::hypot(w, h), 0, QRectF(number("x"), number("y"), w, h)};
    }
    if (tag == QLatin1String("image")) {
        const QRectF box(number("x"), number("y"), sideOf(attributes.value(QLatin1String("width"))),
                         sideOf(attributes.value(QLatin1String("height"))));
        return {0, 0, 0, box.isEmpty() ? QRectF() : box};  // sin tamaño, Qt no la dibuja
    }
    if (tag == QLatin1String("circle") || tag == QLatin1String("ellipse")) {
        const double r = qMax(number("r"), qMax(number("rx"), number("ry")));
        return {2 * kPi * r, 2 * std::sqrt(2.0) * r, 0,
                QRectF(number("cx") - r, number("cy") - r, 2 * r, 2 * r)};
    }
    return {};
}

Outline outlineOfText(qsizetype letters, double fontSize)
{
    // Medido con varias fuentes: unas cinco veces el tamaño por letra, y el doble en las densas.
    const double count = double(letters);
    return {6 * fontSize * count, std::hypot(0.7 * fontSize * count, fontSize), 0, {}};
}

Pen textPen(Pen pen)
{
    // Qt compone el texto a un tamaño fijo, 100, y luego lo escala con su trazo.
    pen.width *= pen.fontSize / 100;
    pen.period *= pen.fontSize / 100;
    pen.fill = false;  // las letras rellenas se dibujan por otra vía, sin este problema
    return pen;
}

double largestFont(const QString &css)
{
    static const QRegularExpression size(QStringLiteral("font-size\\s*:\\s*([^;}!]*)"));
    double largest = 0;
    auto it = size.globalMatch(css);
    while (it.hasNext())
        largest = qMax(largest, fontSizeOf(it.next().capturedView(1)));
    return largest;
}

double inkCost(const Outline &outline, const Pen &pen, double scale, double extent)
{
    double length = outline.length * scale;
    double span = outline.diagonal * scale;
    if (extent > 0 && span > extent) {
        length *= extent / span;  // lo demás queda fuera
        span = extent;
    }
    // Medido con Qt 6.8. Cada píxel que pisa el borde de lo pintado se busca en la lista de los que
    // ya hay en su fila, así que lo caro no es un trazo largo, sino uno que pasa muchas veces por
    // las mismas filas (y una fila no tiene más píxeles que el ancho, si se sabe cuál será).
    const auto costOf = [span, extent](double border) {
        const double passes = span > 0 ? border / span : 100;
        const double crowded = qMin(1.0, (extent > 0 ? qMin(passes, span) : passes) / 100);
        return border * (0.015 + 0.135 * crowded);
    };
    double cost = pen.fill ? costOf(length) : 0;
    const double width = pen.width * scale;
    if (pen.stroke && width > 1) {  // las más finas van por un camino rápido
        double border = 2 * length;
        if (pen.period > 0) {
            // A trazos, el borde es el contorno de cada guion.
            const double dashes = length / (pen.period * scale);
            border += dashes * 2 * width * (pen.round ? 1.5 : 1);
            cost += dashes * (pen.round ? 0.3 : 0.1);
        }
        cost += costOf(border);
    }
    return std::isfinite(cost) ? cost : 1e12;
}

Filter filterOf(const QXmlStreamAttributes &attributes)
{
    Filter filter;
    filter.userSpace = attributes.value(QLatin1String("filterUnits")) == QLatin1String("userSpaceOnUse");
    const auto side = [&attributes, userSpace = filter.userSpace](const char *name) {
        const QStringView text = attributes.value(QLatin1String(name)).trimmed();
        double value = 0;
        if (!Numbers(text).next(&value))
            return userSpace ? -1 : 1.2;
        return text.endsWith(QLatin1Char('%')) ? value / 100 : sideOf(text);
    };
    filter.zone = QSizeF(side("width"), side("height"));
    return filter;
}

double filterStepCost(const QString &tag)
{
    // Medido con Qt 6.8, que solo sabe dar estos pasos.
    static const QHash<QString, double> costs = {
        {QStringLiteral("feGaussianBlur"), 0.0045}, {QStringLiteral("feComposite"), 0.0012},
        {QStringLiteral("feColorMatrix"), 0.0008},  {QStringLiteral("feBlend"), 0.0012},
        {QStringLiteral("feOffset"), 0.0002},       {QStringLiteral("feFlood"), 0.0002},
        {QStringLiteral("feMergeNode"), 0.0002}};
    return costs.value(tag);
}

double filterCost(const Filter &filter, const QSizeF &box, const QSizeF &scale, bool exact)
{
    constexpr double kMaxPixels = 256.0 * 1024 * 1024 / 4;  // con más memoria, Qt no lo aplica
    const double pixels = filter.zone.width() * filter.zone.height()
                          * (filter.userSpace ? scale.width() * scale.height()
                                              : box.width() * box.height());
    if (!(pixels > 0) || pixels > kMaxPixels * (exact ? 1.1 : 100))  // con margen si es aproximada
        return 0;
    return filter.perPixel * qMin(pixels, kMaxPixels);
}

}  // namespace mdsvg
