#ifndef CODESPANFIX_H
#define CODESPANFIX_H

/// \file
/// \brief Escribe el código en línea, que `toMarkdown` escribe mal.

#include <QList>
#include <QString>
#include <QStringList>

class QTextDocument;

/// Qt antepone una barra a `\ & < * [ !` dentro del código en línea, donde no es un escape sino
/// texto: al reabrir se quedaba, y se duplicaba en cada guardado (`` `C:\x` `` → `` `C:\\x` ``).
/// Tampoco sabe escribir uno que lleve comillas invertidas. Por eso no lo escribe él.
namespace mdcodespan {

/// \brief Un trozo de un texto: de `start` al carácter anterior a `end`.
struct Range {
    qsizetype start = 0;
    qsizetype end = 0;
};

/// \brief Los trozos de `markdown` que son código en línea, comillas incluidas y en orden.
QList<Range> inlineCode(const QString &markdown);

/// \brief Antes de `setMarkdown`: si el código empieza por un espacio o un salto de línea y su cierre va al
/// principio de otra, Qt lo cierra pero deja además las comillas en el texto. Y unas rayas dentro de él
/// (`|-|-|`) le parecen las de una tabla. En los dos casos, las dos líneas en una.
QString joinLines(const QString &markdown);

/// Al guardar, en la copia y antes que nada: las letras de un bloque de código que se ha unido a un
/// párrafo solo llevan la familia. Qt las escribe como código, y lo han de ser también para las demás.
void markCode(QTextDocument *clone);

/// \brief Los trozos de `markdown` en los que hay texto: ni bloques de código ni código en línea.
QList<Range> outsideCode(const QString &markdown);

/// \brief Tras `setMarkdown`: en una tabla, la barra que separa celdas se escribe escapada
/// también dentro del código, y ahí Qt no quita el escape.
void unescapeCellPipes(QTextDocument *doc);

/// \brief El código en línea `code` en Markdown, con las comillas invertidas que haga falta
/// para que las de dentro no lo cierren.
QString spanMarkdown(const QString &code);

/// \brief En `clone`, la copia que se va a serializar, sustituye por centinelas los code spans.
/// \return El código de cada uno, en orden.
QStringList replaceWithSentinels(QTextDocument *clone);

/// \brief Vuelve a poner en el Markdown ya escrito los code spans de `codes`. Los seguidos, en uno solo.
QString restoreFromSentinels(const QString &markdown, const QStringList &codes);

}  // namespace mdcodespan

#endif  // CODESPANFIX_H
