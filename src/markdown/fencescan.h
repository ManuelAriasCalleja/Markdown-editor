#ifndef FENCESCAN_H
#define FENCESCAN_H

/// \file
/// \brief Reconocer los bloques de código vallados al recorrer Markdown línea a línea.

#include <QChar>
#include <QList>
#include <QString>
#include <QStringList>

namespace mdfence {

/// Longitud del prefijo de cita (`>` con un espacio opcional, quizá anidado) de la línea.
/// Lo que va dentro de una cita lo repite en cada línea, y hay que saltárselo. Con `most`, de
/// tantas citas como mucho: en el código de una valla, las `>` de más son suyas.
int quotePrefixLen(const QString &line, int most = -1);

/// \brief Las columnas que ocupan los blancos `from`..`to` de la línea. Un tabulador llega hasta la
/// parada siguiente contando desde el principio de la línea, citas incluidas.
qsizetype columnsOf(const QString &line, qsizetype from, qsizetype to);

/// ¿Está la línea `i`, con más de tres espacios delante, dentro de una lista? Si no, es código.
/// Mira las líneas de antes: para preguntar por muchas, la de abajo.
bool insideList(const QStringList &lines, qsizetype i);

/// Lo mismo de cada línea, y contando las listas de dentro de la cita en la que esté.
QList<bool> insideList(const QStringList &lines);

/// Lo que es una línea para un bloque de código vallado.
enum class LineKind {
    Text,    ///< fuera de un bloque
    Opens,   ///< la valla de apertura
    Code,    ///< el código
    Closes,  ///< la valla de cierre
};

/// De cada línea, si es de un bloque de código sangrado (también dentro de una lista o una cita).
/// En `continuations`, las que parecen una valla, una cita o una etiqueta y siguen al párrafo de
/// antes: van más de tres columnas dentro.
/// En `places`, dónde está cada una (en las de una valla solo valen `kind` y `quotes`).
struct Place {
    LineKind kind = LineKind::Text;  ///< una valla en medio de un párrafo, o de código sangrado, es `Text`
    qsizetype content = 0;   ///< columna en la que empieza el elemento de lista en el que va; 0, fuera
    qsizetype inner = 0;     ///< lo mismo, contando las viñetas de la propia línea
    bool afterText = false;  ///< sigue a un párrafo de ese mismo sitio
    qsizetype host = 0;      ///< si va en una cita, `content` del elemento en el que está esta
    bool deep = false;       ///< y va tan adentro que es texto suyo, empiece como empiece
    int quotes = 0;          ///< en cuántas citas está; las demás `>` son de un código o del texto
    bool opensQuote = false; ///< es la primera de una cita
    bool startsCode = false; ///< el elemento que abre la línea empieza por código sangrado
    bool goesOn = false;     ///< es del mismo párrafo que la de antes, aunque le falte la `>` o la sangría
    bool afterNote = false;  ///< sigue al párrafo de una nota al pie, sin la sangría que llevaría lo suyo
    bool ofNote = false;     ///< es del párrafo de una nota al pie, la línea de su rótulo incluida
    bool html = false;       ///< es de un bloque de HTML
    int depth = 0;           ///< en cuántos elementos de lista va, aunque entre medias haya citas
};
QList<bool> indentedCode(const QStringList &lines, QList<bool> *continuations = nullptr,
                         QList<Place> *places = nullptr);

/// Una línea en blanco que no acaba la cita de `prefix`, ni el elemento en el que esté esa cita.
QString blankLine(QString prefix);

/// Lo que ocupa la viñeta que hay en `from`, con los blancos de detrás; 0 si no hay ninguna, o si es
/// una raya (`* * *`).
qsizetype markerLen(const QString &line, qsizetype from);

/// ¿Son solo viñetas, sin nada detrás (salvo la marca que ponen los rodeos)?
bool isBareBullet(const QString &line);

/// El principio de una línea con espacios en lugar de las viñetas: lo que llevan las siguientes del elemento.
QString withoutMarkers(QString item);

/// ¿Puede esa viñeta ir pegada a un párrafo? Una vacía, o un número que no es el 1, serían texto.
bool interruptsText(const QString &line, qsizetype from);

/// Análisis de una posible valla, ya sin el prefijo de cita.
struct Fence {
    bool ok = false;             ///< al menos tres `` ` `` o `~` tras una sangría opcional
    QChar ch;                    ///< carácter de la valla
    int len = 0;                 ///< cuántos lleva seguidos
    bool bare = false;           ///< detrás solo hay espacios (lo exige un cierre)
    bool backtickAfter = false;  ///< detrás hay más comillas invertidas
};

Fence fenceOf(const QString &line);

/// ¿Abre un bloque? Una valla de comillas invertidas no puede llevar más en su línea
/// (CommonMark): sería código en línea que empieza por tres.
bool opensFence(const Fence &f);

/// ¿Cierra el bloque abierto? (mismo carácter, al menos tan larga y sin nada detrás)
bool closesFence(const Fence &f, QChar openCh, int openLen);

/// \brief Dice, línea a línea y en orden, cuáles son de un bloque de código vallado. Entiende
/// las citas y la valla puesta en la línea de la viñeta.
class Tracker
{
public:
    using Line = LineKind;

    /// \param indented La línea es de código sangrado (`indentedCode`): una valla ahí no lo es.
    /// \param content La columna en la que empieza el elemento de lista en el que va (`Place`). Con
    /// ella, un bloque sin cerrar acaba donde acaba su elemento.
    Line feed(const QString &line, bool indented = false, qsizetype content = -1);
    /// \brief Da por acabado el bloque si `line` ya no está en la cita o el elemento en los que se abrió.
    void leave(const QString &line);
    /// \brief En cuántas citas está el último bloque abierto.
    int level() const { return m_level; }
    /// \brief ¿Sigue abierto un bloque tras la última línea?
    bool inside() const { return m_inside; }

private:
    bool m_inside = false;
    int m_level = 0;  // nivel de cita en el que se abrió
    QChar m_ch;
    int m_len = 0;
    qsizetype m_content = -1;  // columna del elemento en el que se abrió; -1, no se sabe
    qsizetype m_farthest = 0;  // la última en la que puede empezar el cierre
};

}  // namespace mdfence

#endif  // FENCESCAN_H
