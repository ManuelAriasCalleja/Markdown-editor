#ifndef SUPSUB_H
#define SUPSUB_H

/// \file
/// \brief Super/subíndice de texto `^x^` / `~x~` (carga, render y serialización fiel).

#include <QList>
#include <QString>
#include <QStringList>
#include <QTextFormat>

class QTextDocument;

namespace mdsupsub {

/// Propiedad PROPIA (R9) para distinguir el super/subíndice de TEXTO del de las
/// fórmulas (que usan AlignSuperScript con IsMathProperty). Su valor booleano `true`
/// marca un fragmento que `documentMarkdown` reinyecta como `^x^` / `~x~`. Un `false`
/// (tras quitar el super/sub) lo excluye, sin tener que borrar la propiedad.
constexpr int SupSubProperty = QTextFormat::UserProperty + 20;

/// Un trozo de un super/subíndice: una palabra, o los espacios entre dos.
struct Word {
    qsizetype start = 0;
    qsizetype length = 0;
    bool space = false;
};

/// \brief Los trozos de `text`. Las marcas van en cada palabra, porque con un espacio dentro no se leen.
QList<Word> wordsIn(const QString &text);

/// Carga: envuelve `^x^` (superíndice) y `~x~` (subíndice, una sola `~`, no `~~`; si uno
/// va dentro de otro manda el de fuera) en
/// centinelas para que md4c no los toque (`~` es tachado en GFM). Pura, sobre el
/// markdown fuente.
QString protect(const QString &markdown);

/// Tras `setMarkdown`: convierte los centinelas en fragmentos con
/// AlignSuperScript/AlignSubScript + SupSubProperty, quitando los centinelas. En
/// bloques o spans de código (y fórmulas) los restaura como texto literal `^x^`/`~x~`
/// en vez de aplicar el formato. Idempotente (no quedan centinelas al terminar).
void renderInDocument(QTextDocument *doc);

/// Serialización (sobre un clon): a lo que no se leería como super/subíndice (el código, una
/// fórmula, una referencia a una nota o un trozo con espacios de `pieces`, ya con sus centinelas) le quita el formato. Las marcas a su
/// lado volverían como texto.
void dropUnreadable(QTextDocument *doc, const QStringList &pieces);

/// Serialización (sobre un clon): reemplaza cada fragmento con SupSubProperty por un
/// par de centinelas opacos a `toMarkdown` envolviendo su texto.
void replaceWithSentinels(QTextDocument *doc);

/// Restaura en el markdown ya serializado los centinelas a `^x^` / `~x~`.
QString restoreFromSentinels(const QString &markdown);

/// Dónde están las `^` y las `~` de \p text que se leerían como un super/subíndice: si son
/// texto, hay que escaparlas al guardar.
QList<qsizetype> marksIn(const QString &text);

/// Una o dos `~` seguidas de un texto.
struct Tildes {
    qsizetype start = 0;
    qsizetype end = 0;
    bool paired = false;  ///< abre o cierra un tachado, según las reglas de GitHub
    bool risky = false;   ///< hay más en su párrafo, y a Qt le podrían valer de pareja
};

/// Las de \p text. En él, un carácter nulo separa un párrafo de otro. \p links son los textos de los
/// enlaces (principio y longitud), por orden: lo de dentro de uno no se empareja con lo de fuera.
QList<Tildes> tildesIn(const QString &text, const QList<QPair<int, int>> &links = {});

}  // namespace mdsupsub

#endif  // SUPSUB_H
