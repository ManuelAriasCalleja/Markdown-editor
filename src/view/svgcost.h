#ifndef SVGCOST_H
#define SVGCOST_H

/// \file
/// \brief Cuánto cuesta dibujar cada trazo de un SVG, sin dibujarlo.

#include <QHash>
#include <QList>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QTransform>
#include <QXmlStreamAttributes>

namespace mdsvg {

/// \brief Lo que cambia el coste de un trazo. Se hereda del grupo que lo contiene.
struct Pen {
    bool stroke = false;
    bool fill = true;
    bool round = false;
    double width = 1;
    double period = 0;  ///< Lo que miden juntos un guion y su hueco; 0 si la línea es continua.
    double fontSize = 16;
    // Estos no se heredan:
    QStringList filters; ///< El id del suyo, o los que pueda tener si lo dicen las hojas de estilo.
    QStringList masks;   ///< Los de las máscaras que le ponen las hojas de estilo.
    bool none = false;   ///< ¿Lleva algún `display:none`? Los de las hojas de estilo no se miran.
    bool shown = false;  ///< ¿Y algún otro `display`? Con los dos, no se sabe cuál vale.
};

/// \brief Las reglas de las hojas de estilo del dibujo que afectan al coste.
///
/// No aplica la precedencia de CSS: de las reglas que puedan tocar a un elemento se queda con lo
/// más caro de cada una. Y una regla que no es seguro que Qt aplique puede encarecer un elemento, pero no
/// abaratarlo.
class Styles
{
public:
    /// \brief Añade una hoja, con el `type` que lleva. Qt solo la aplica a los elementos que van detrás.
    void add(const QString &css, QStringView type);
    /// \brief Aplica a `pen` los atributos y las reglas del elemento `tag`.
    void apply(Pen *pen, const QString &tag, const QXmlStreamAttributes &attributes) const;
    /// \brief Cuántos selectores hay: Qt los prueba todos con cada elemento.
    qsizetype count() const { return m_count; }

private:
    struct Rule {
        QString declarations;
        bool sure;  // ¿la aplica Qt con que coincida la clave?
    };
    QHash<QString, QList<Rule>> m_rules;  // por `.clase`, `#id`, `etiqueta` o `*`
    qsizetype m_count = 0;
};

/// \brief Lo que dice un atributo `transform`.
QTransform transformOf(const QString &transform);

/// \brief ¿Está escrito de forma que Qt entiende lo mismo que `transformOf`?
bool isPlainTransform(QStringView transform);

/// \brief El `width` o el `height` de un `<rect>` o de un `<image>`, o el `x` o el `y` de un `<use>`: de las figuras, son
/// los únicos en los que Qt hace caso a la unidad (y en la zona de un filtro). El porcentaje lo toma como un número.
double sideOf(QStringView text);

/// \brief Por cuánto agranda como mucho un `transform`.
double scaleOf(const QTransform &transform);

/// \brief Las medidas de una figura que deciden cuánto cuesta.
struct Outline {
    double length = 0;    ///< Lo que mide el trazo (en las curvas, el polígono que las contiene).
    double diagonal = 0;  ///< La de la caja que ocupa.
    double vertices = 0;  ///< Cuántos tiene el trazo, contando los puntos de control.
    QRectF box = {};      ///< La caja que ocupa.
};

/// \brief Medidas de la figura `tag`; vacías si el elemento no dibuja líneas.
Outline outlineOf(const QString &tag, const QXmlStreamAttributes &attributes);

/// \brief Medidas aproximadas de `letters` letras de `fontSize`. El trazo es mucho más largo que el
/// renglón.
Outline outlineOfText(qsizetype letters, double fontSize);

/// \brief El trazo con el que Qt dibuja ese texto: el grosor y los guiones los agranda con la letra.
Pen textPen(Pen pen);

/// \brief El mayor tamaño de letra que pone un estilo; 0 si no pone ninguno.
double largestFont(const QString &css);

/// \brief Coste de la figura al dibujarla a `scale` píxeles por unidad, en «elementos sencillos».
/// `extent` es la diagonal del lienzo: no cuenta lo que queda fuera. Con 0 no se sabe a qué tamaño
/// se acabará dibujando, y el coste es proporcional a `scale`.
double inkCost(const Outline &outline, const Pen &pen, double scale, double extent = 0);

/// \brief Un filtro, que rehace píxel a píxel la zona en la que actúa.
struct Filter {
    double perPixel = 0;     ///< Lo que cuesta cada píxel, sumando todos sus pasos.
    bool userSpace = false;  ///< ¿`zone` va en unidades del dibujo, o en veces lo que mide el elemento?
    QSizeF zone = {1.2, 1.2};  ///< Negativo, el dibujo entero.
};

/// \brief El filtro que empieza en la etiqueta con esos atributos, aún sin pasos.
Filter filterOf(const QXmlStreamAttributes &attributes);

/// \brief Lo que cuesta rehacer cada píxel de lo que lleva una máscara, o un filtro si está girado.
constexpr double kBufferCost = 0.0003;

/// \brief Lo que cuesta por píxel el paso `tag` de un filtro; 0 si no es ninguno.
double filterStepCost(const QString &tag);

/// \brief Coste de aplicarlo a algo de `box` píxeles, a `scale` píxeles por unidad. Con `exact`, mide justo eso.
double filterCost(const Filter &filter, const QSizeF &box, const QSizeF &scale, bool exact);

}  // namespace mdsvg

#endif // SVGCOST_H
