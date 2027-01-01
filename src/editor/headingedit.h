#ifndef HEADINGEDIT_H
#define HEADINGEDIT_H

/// \file
/// \brief Poner y quitar encabezados, y lo que pasa con su formato al partirlos o unirlos a otro párrafo.

class QTextBlock;
class QTextCursor;

/// El tamaño y la negrita de un encabezado van en su texto. Qt, al partir o unir bloques, cambia el
/// nivel del bloque y deja el texto como estaba: el que salía de un encabezado se guardaba en negrita.
namespace mdheading {

/// \brief Hace del bloque un encabezado de `level`, o un párrafo (0). El nivel es lo que se guarda; el
/// tamaño y la negrita, lo que se ve, iguales a los que pone Qt al cargar.
void setLevel(const QTextBlock &b, int level);

/// \brief ¿Quedaría unido, al borrar la selección, texto de dos bloques de distinto nivel?
bool joinsLevels(const QTextCursor &cursor);

/// \brief Borra la selección. Si une dos bloques, lo que queda del segundo toma el nivel del primero.
void removeSelection(QTextCursor &cursor);

/// \brief Intro. Al principio de un encabezado o de una tarea hecha abre una línea encima, y ellos
/// siguen siendo lo que eran; en medio de un encabezado, lo de detrás es un párrafo. Con varios bloques
/// seleccionados, lo hace en lo que queda al quitarlos.
/// \return false si no hay nada de eso y basta con lo que hace el editor.
bool splitBlock(QTextCursor &cursor);

}  // namespace mdheading

#endif  // HEADINGEDIT_H
