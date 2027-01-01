#ifndef NESTEDHEADINGS_H
#define NESTEDHEADINGS_H

/// \file
/// \brief Encabezados y rayas (`---`) dentro de una lista o de una cita, que Qt lee y escribe mal.

#include <QString>

class QTextDocument;

/// Con un encabezado, el importador de Qt se olvida de la lista o de la cita en la que va:
/// `> # Título` sale de la cita, y tras `- # Título` es el párrafo siguiente, ajeno a la
/// lista, el que acaba con viñeta. Y así se guardaba. Los párrafos sí los lee bien, de modo
/// que se le dan como párrafos con una marca y después se les devuelve su nivel. Al escribir
/// le pasa lo mismo con las citas, y se hace el camino inverso. Las rayas, igual: en una lista
/// desaparecían, y una cita quedaba partida en dos. También van así, al escribir, los que no tienen
/// texto, estén donde estén.
namespace mdnestedheading {

/// \brief Convierte en párrafos marcados los encabezados que van en una lista o en una cita.
QString protect(const QString &markdown);

/// \brief Tras `setMarkdown`: quita las marcas y hace encabezados de esos párrafos. Tiene que
/// ir antes que `mdcharfix`, que da a los encabezados su tamaño y su negrita.
void render(QTextDocument *doc);

/// \brief Convierte en párrafos marcados los encabezados y las rayas de las citas de `clone`, la copia que
/// se va a serializar. Después de `mdemphasis`, que los reconoce por su nivel.
void replaceWithSentinels(QTextDocument *clone);

/// \brief Devuelve sus almohadillas, en el Markdown ya escrito, a esos encabezados.
QString restoreFromSentinels(const QString &markdown);

}  // namespace mdnestedheading

#endif  // NESTEDHEADINGS_H
