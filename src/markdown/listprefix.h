#ifndef LISTPREFIX_H
#define LISTPREFIX_H

/// \file
/// \brief Vuelve a escribir la sangría y las citas de cada bloque de una lista.

#include <QList>
#include <QString>
#include <QStringList>
#include <QTextFormat>

class QTextDocument;

/// El escritor de Qt calcula la sangría como si todos los niveles de una lista fueran del mismo
/// tipo: dos espacios si es de viñetas y cuatro si es numerada. Una lista de viñetas dentro de
/// una numerada dejaba de estar dentro, y al revés se convertía en texto del elemento de encima.
/// Una cita dentro de un elemento se salía de él, y a las tareas de una lista numerada les quitaba
/// la casilla.
namespace mdlistprefix {

/// Un bloque de una lista: un elemento o algo más de lo que hay dentro de él.
struct Block {
    int level = 0;      ///< nivel de lista, desde 1
    bool item = false;  ///< ¿es el elemento, con su viñeta o su número?
    int quotes = 0;     ///< en cuántas citas está
    QString checkbox;   ///< `[ ] ` o `[x] `, si es una tarea
};

/// Lo que hay en el documento, en el orden en el que se va a escribir.
struct Blocks {
    QList<Block> texts;   ///< los que llevan su número en una marca
    QList<Block> fences;  ///< los bloques de código vallados, todos (nivel 0: fuera de una lista)
};

/// \brief Pone al final de cada bloque de lista de `clone` una marca con su número.
Blocks insert(QTextDocument *clone);

/// \brief Pone a las líneas ya escritas de cada bloque, que hay que darle en orden, el prefijo que
/// les toca.
class Writer
{
public:
    explicit Writer(const Blocks &blocks);

    /// \brief Un párrafo, en las líneas en que lo haya partido el escritor. Quita la marca. Si no
    /// lleva ninguna, no es de una lista y se queda como está.
    QStringList text(const QStringList &lines);

    /// \brief Un bloque de código, vallas incluidas.
    QStringList fence(const QStringList &lines);

private:
    struct Level {
        QString prefix;  // lo que va delante del contenido del elemento
        int quotes = 0;
    };

    QString prefixInside(const Block &block) const;

    Blocks m_blocks;
    QList<Level> m_levels;  // del 0, que es fuera de la lista
    qsizetype m_nextFence = 0;
};

/// \brief El elemento va detrás de una línea en blanco. Qt no lo distingue, y escribía juntos los de
/// una lista que tiene los elementos separados.
constexpr int LooseProperty = QTextFormat::UserProperty + 74;

/// Al cargar: señala esos elementos, y luego lo anota en su bloque.
QString protectLoose(const QString &markdown);
void renderLoose(QTextDocument *doc);

/// Al guardar: una marca en cada uno, que luego pone la línea en blanco.
void markLoose(QTextDocument *clone);
QString restoreLoose(const QString &markdown);

}  // namespace mdlistprefix

#endif  // LISTPREFIX_H
