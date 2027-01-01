#ifndef CODEBLOCK_H
#define CODEBLOCK_H

/// \file
/// \brief Qué líneas del documento forman un mismo bloque de código vallado: localizarlo
///        (etiqueta de lenguaje, botón copiar, exportar…) y distinguirlo del siguiente.

#include <QString>
#include <QStringList>
#include <QTextFormat>

class QTextBlock;
class QTextDocument;

namespace mdcodeblock {

/// \brief Número del bloque de código al que pertenece una línea. Qt da el mismo formato a
/// las líneas de dos bloques seguidos, y sin esto se fundían en uno al guardar. Es un número
/// y no una marca de «aquí empieza» porque Intro copia el formato a la línea nueva.
constexpr int FenceIdProperty = QTextFormat::UserProperty + 50;

/// \brief Lo que lleva la valla además del lenguaje, con él delante (`python hl_lines="2"`).
constexpr int InfoProperty = QTextFormat::UserProperty + 73;

/// \brief Un número que no lleva todavía ningún bloque de código.
int nextFenceId();

/// \brief ¿Es de un bloque de código, vallado o sangrado?
bool isCode(const QTextBlockFormat &format);

/// \brief ¿Son dos líneas del MISMO bloque de código, si están seguidas? Tienen que coincidir
/// el lenguaje, el número y la cita en la que están.
bool sameFence(const QTextBlockFormat &a, const QTextBlockFormat &b);

/// \brief ¿Empieza en `block` un bloque de código pegado a otro anterior?
bool startsNextFence(const QTextBlock &block);

/// \brief Carga: una línea que sigue a un párrafo y empieza muy adentro por una valla o una `>` es
/// texto de ese párrafo. La une a la de antes, para que nadie la tome por otra cosa.
QString joinContinuations(const QString &markdown);

/// \brief Carga: marca en el Markdown la apertura de cada bloque de código que va detrás de
/// otro sin nada en medio (solo líneas en blanco), también dentro de citas y listas.
QString protectAdjacentFences(const QString &markdown);

/// \brief Tras `setMarkdown`: quita las marcas y da a cada bloque de código su número.
void numberFences(QTextDocument *doc);

/// \brief En `clone`, la copia que se va a serializar, señala lo que Qt escribe mal: los
/// bloques con líneas que parecen vallas (siempre pone tres signos, y un ejemplo de Markdown,
/// ` ```` ` con ` ``` ` dentro, se cerraba a la mitad) y dónde acaba el código (si antes hay
/// un bloque sangrado, añade una línea en blanco a todos los vallados, otra en cada guardado).
void markFences(QTextDocument *clone);

/// \brief En la copia: Qt parte a 80 columnas las líneas del código sangrado, y a partir de él
/// separa mal todo lo que siga. Cada bloque pasa a ser un párrafo con una marca (ver
/// `mdhtml::placeholder`). Después de `mdseparator::insert`, que necesita saber que es código.
void replaceIndented(QTextDocument *clone, QStringList &pieces);

/// \brief Corrige las vallas en el Markdown ya escrito. Antes que nada más, para que lo que
/// venga detrás distinga bien qué es código.
QString restoreFences(const QString &markdown);

/// Grupo de bloques contiguos que forman un mismo bloque de código (fence). Los
/// bloques de un fence comparten la propiedad QTextFormat::BlockCodeFence, el
/// lenguaje (BlockCodeLanguage) y el número (FenceIdProperty).
struct Group {
    int firstBlock = -1;  ///< número del primer bloque del fence
    int lastBlock = -1;   ///< número del último bloque del fence
    QString language;     ///< lenguaje declarado (vacío = ninguno)
    bool valid = false;   ///< false si `blockNumber` no cae en un fence
};

/// Grupo de fence que contiene al bloque `blockNumber`, o un Group inválido si ese
/// bloque no es de código. Función pura (sobre el documento, sin GUI).
Group groupAt(const QTextDocument *doc, int blockNumber);

/// Texto de código del grupo (los bloques de `first`..`last` unidos por saltos de
/// línea), tal cual para copiar al portapapeles. Función pura.
QString groupText(const QTextDocument *doc, const Group &group);

}  // namespace mdcodeblock

#endif  // CODEBLOCK_H
