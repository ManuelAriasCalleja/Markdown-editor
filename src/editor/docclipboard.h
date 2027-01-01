#ifndef DOCCLIPBOARD_H
#define DOCCLIPBOARD_H

/// \file
/// \brief Copiar y pegar trozos del documento sin que dejen de ser lo que eran.

#include <QList>
#include <QPair>
#include <QPointer>
#include <QString>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextDocumentFragment>
#include <QTextList>
#include <QTextTable>

#include <memory>

class QMimeData;
class QTextBlock;
class QTextCursor;
class QTextDocument;

/// Qt copia el texto como HTML, donde no cabe lo que distingue a un bloque de código, una cita, una
/// fórmula, un superíndice o el título de un enlace: al pegarlo en el propio editor se perdía. Lo
/// copiado lleva además su Markdown, el mismo que se guardaría, y al pegar se lee como un archivo. Lo
/// que viene de otros programas pasa por el mismo camino, así que lo que se ve es lo que se guarda.
namespace mdclip {

/// Un trozo de documento listo para pegar.
struct Piece {
    std::shared_ptr<QTextDocument> doc;
    bool copied = false;       ///< de este editor: un solo párrafo se une al texto en el que se pegue
    bool wholeStart = true;    ///< el primer bloque se copió desde su principio
    bool wholeEnd = true;      ///< y el último, hasta su final
    bool breakBefore = false;  ///< empieza por un salto de línea
    bool breakAfter = false;   ///< acaba en un salto de línea
    bool ownBlock = false;     ///< un título solo sigue siéndolo en medio de un párrafo (un snippet)
};

/// Lo que se va a cortar, tal como está en el documento. Lo copiado es Markdown, y no dice a qué lista o a
/// qué tabla pertenecía un trozo, ni cómo era el párrafo del que solo se lleva una parte: con esto, pegar
/// en el mismo sitio lo deja todo como estaba.
struct Cut {
    struct Block {
        QTextBlockFormat format;
        QTextCharFormat charFormat;
        QPointer<QTextList> list;
        QTextListFormat listFormat;
        int listId = -1;  ///< para saber cuáles eran de la misma, si ya no existe
        QList<QPair<QString, QTextCharFormat>> runs;
        QTextDocumentFragment table;  ///< si no está vacío, es una tabla entera
    };
    struct Cell {
        int row;
        int column;
        QList<Block> blocks;
    };
    bool valid = false;
    int start = 0;
    int length = 0;       ///< lo que mengua el documento al cortarlo
    bool partial = false;  ///< un trozo de un solo párrafo
    QList<Block> blocks;  ///< desde el principio del corte hasta el final del último bloque
    QList<Cell> cells;    ///< o las celdas que se vacían
    QPointer<QTextTable> table;  ///< la de esas celdas
    QList<QPair<int, int>> places;  ///< la primera y aquella en la que queda el cursor
};

/// \brief Lo que se perderá de \p selection si se corta.
Cut cutOf(const QTextCursor &selection);

/// \brief Repone \p cut, con el cursor donde quedó al cortar.
void restore(QTextCursor &cursor, const Cut &cut);

/// \brief ¿Está \p cursor en el sitio del que se ha quitado \p cut?
bool isWhereCut(const QTextCursor &cursor, const Cut &cut);

/// \brief Lo que identifica a \p data: su texto y, si se ha copiado de este editor, su Markdown. El mismo
/// texto puede haberse copiado de otro sitio con un enlace o en negrita.
QPair<QString, QByteArray> contentOf(const QMimeData *data);

/// \brief El Markdown de la selección, sin salto de línea al final. De un trozo de un párrafo, solo el
/// texto; de un bloque entero, también lo que es (`## Uno`).
QString markdownOf(const QTextCursor &selection);

/// \brief Añade a \p data, lo que ha copiado Qt de \p selection, su Markdown y un texto plano en el que
/// las fórmulas y las imágenes se lean (`$tex$`, `![alt](ruta)`).
void addTo(QMimeData *data, const QTextCursor &selection);

/// \brief Lo que trae \p data copiado de este editor o, si no, su HTML. Sin `doc` si no hay ninguna de
/// las dos cosas: que se pegue como texto.
Piece read(const QMimeData *data);

/// \brief El Markdown \p markdown, leído como al abrir un archivo.
Piece fromMarkdown(const QString &markdown);

/// \brief ¿Es `block` un texto literal (código o un bloque de HTML)? Ahí solo se pega texto.
bool isLiteral(const QTextBlock &block);

/// \brief ¿Y lo es el sitio de la selección, también cuando se quite? De una línea de código a mitad de un
/// párrafo, lo que queda es el párrafo.
bool isLiteral(const QTextCursor &cursor);

/// \brief Lo que se pega de \p data delante o detrás de un bloque de HTML (o en su lugar) sin ser parte de
/// él: listas, títulos, texto con formato, líneas enteras… Ahí dentro solo quedaría el texto. Sin `doc`
/// si va dentro: texto sin más, otro trozo de HTML, o el cursor en medio del bloque.
Piece besideHtml(const QTextCursor &cursor, const QMimeData *data);

/// \brief Lo mismo, con el Markdown \p markdown.
Piece besideHtml(const QTextCursor &cursor, const QString &markdown);

/// \brief ¿Hay que pegar \p text párrafo a párrafo, con `insert`? Varias líneas en un título, del que solo
/// es la primera, y lo que se pegue en una regla.
bool needsBlocks(const QTextCursor &cursor, const QString &text);

/// \brief Un texto sin formato, con un párrafo por línea.
Piece fromText(const QString &text);

/// \brief Inserta \p text como texto corriente en lugar de la selección, con el formato que tenga todo
/// lo que sustituye. Junto a una fórmula, una imagen o un ancla, sin el de ellas: sería parte de ellas,
/// y se perdería al guardar.
void insertText(QTextCursor &cursor, const QString &text);

/// \brief Inserta \p text en el bloque de código o de HTML en el que está el cursor, sin salir de él.
void insertLiteral(QTextCursor &cursor, const QString &text);

/// \brief Inserta \p piece en lugar de la selección, en un paso de deshacer. Lo pegado entra en la cita
/// o en el elemento de lista en el que esté el cursor, salvo con \p emptied: el documento se acaba de
/// vaciar y su único párrafo solo conserva el formato de lo que había.
void insert(QTextCursor &cursor, const Piece &piece, bool emptied = false);

}  // namespace mdclip

#endif  // DOCCLIPBOARD_H
