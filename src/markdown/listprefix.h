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
    bool closed = false;  ///< detrás de algo ajeno a la lista: lo que hubiera abierto ya no lo está
    QString checkbox;   ///< `[ ] ` o `[x] `, si es una tarea
};

/// En la copia que se guarda, en cuántas citas está una tabla de un elemento: sus celdas ya no lo dicen.
constexpr int TableQuotesProperty = QTextFormat::UserProperty + 78;

/// Lo que hay en el documento, en el orden en el que se va a escribir.
struct Blocks {
    QList<Block> texts;   ///< los que llevan su número en una marca
    QList<Block> fences;  ///< los bloques de código vallados, todos (nivel 0: fuera de una lista)
};

/// \brief Quita de `clone` los blancos con los que empiece un texto (un tabulador tecleado ahí): serían
/// código, y detrás de una viñeta deshacían además la lista entera. Markdown no sabe decirlos.
void trimItems(QTextDocument *clone);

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

    /// \brief Una fila de una tabla, con la raya de detrás de la cabecera si la lleva pegada. La de fuera
    /// de las listas se queda como está.
    QString row(const QString &line);
    /// \brief ¿Es de una de esas tablas la última línea que ha escrito?
    bool inTable() const { return m_inTable; }
    /// \brief Un bloque de código, vallas incluidas.
    QStringList fence(const QStringList &lines);

    /// \brief Lo último empieza la lista de dentro de un elemento que no tiene nada en su línea: no
    /// puede haber una en blanco entre los dos, o el elemento acabaría ahí.
    bool joined() const { return m_joined; }

private:
    struct Level {
        QString prefix;  // lo que va delante del contenido del elemento
        int quotes = 0;
        int level = 0;  // el que tiene en el documento
    };

    QString prefixInside(const Block &block);

    Blocks m_blocks;
    QList<Level> m_levels;  // los elementos abiertos; el primero es fuera de la lista
    bool m_emptyItem = false;  // lo último escrito es un elemento sin texto
    bool m_joined = false;
    bool m_inTable = false;
    QString m_rowPrefix;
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

/// \brief Dos listas seguidas y con el mismo signo, sin nada entre medias, se leen como una sola: a la
/// segunda le pone otro (`1)` en vez de `1.`, `*` en vez de `-`). Con `always`, a todas, que es lo que
/// hay que hacer al cargar: si Qt las ha leído aparte, es que en el archivo lo estaban. Sin él, solo a
/// las numeradas que vuelven a empezar: dos de viñetas juntas en el editor se ven como una, y pueden serlo.
void separateLists(QTextDocument *doc, bool always);

/// \brief Une las listas numeradas que se han quedado juntas porque una orden ha puesto en una lista suya
/// un elemento de entre `from` y `to`. No las une si la segunda sigue por un número más alto, o si llevan
/// signos distintos. Con `typed`, el número del elemento lo ha escrito el usuario: a la lista de encima
/// solo se une si sigue su cuenta.
void joinLists(QTextDocument *doc, int from, int to, bool typed = false);

/// \brief Una línea que no es la primera de su párrafo, sin lo que ha puesto el escritor delante. Son
/// `quotes` citas: las `>` de más son del texto.
QString withoutPrefix(const QString &line, int quotes);

/// \brief ¿Es `text`, con la marca de `markLoose` o sin ella, una viñeta sin nada detrás?
bool isEmptyItem(const QString &text);

}  // namespace mdlistprefix

#endif  // LISTPREFIX_H
