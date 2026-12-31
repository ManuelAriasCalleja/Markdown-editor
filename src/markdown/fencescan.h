#ifndef FENCESCAN_H
#define FENCESCAN_H

/// \file
/// \brief Reconocer los bloques de código vallados al recorrer Markdown línea a línea.

#include <QChar>
#include <QString>
#include <QStringList>

namespace mdfence {

/// Longitud del prefijo de cita (`>` con un espacio opcional, quizá anidado) de la línea.
/// Lo que va dentro de una cita lo repite en cada línea, y hay que saltárselo.
int quotePrefixLen(const QString &line);

/// ¿Está la línea `i`, con más de tres espacios delante, dentro de una lista? Si no, es código.
bool insideList(const QStringList &lines, qsizetype i);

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
    enum class Line {
        Text,    ///< fuera de un bloque
        Opens,   ///< la valla de apertura
        Code,    ///< el código
        Closes,  ///< la valla de cierre
    };

    Line feed(const QString &line);
    /// \brief ¿Sigue abierto un bloque tras la última línea?
    bool inside() const { return m_inside; }

private:
    bool m_inside = false;
    int m_level = 0;  // nivel de cita en el que se abrió
    QChar m_ch;
    int m_len = 0;
};

}  // namespace mdfence

#endif  // FENCESCAN_H
