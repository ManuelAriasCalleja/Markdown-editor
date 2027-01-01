#ifndef TABLESCAN_H
#define TABLESCAN_H

/// \file
/// \brief Reconocer las tablas al recorrer Markdown línea a línea.

#include <QList>
#include <QString>
#include <QStringList>

/// Dos signos que se emparejan (`$…$`, `^…^`) no pueden ser de celdas distintas: `|5$|6$|` son
/// dos precios. Quien los busque en el fuente tiene que saber dónde acaba cada celda.
namespace mdtablescan {

/// \brief Por cada línea, las columnas de la tabla de la que es una fila; 0 si no es de ninguna.
QList<int> columns(const QStringList &lines);

/// \brief ¿Empieza una tabla con la cabecera `header` y, debajo, las rayas `separator`?
bool startsTable(QStringView header, QStringView separator);

/// \brief Las barras que separan celdas en una fila: las que no están escapadas.
QList<qsizetype> bars(QStringView row);

/// \brief Las celdas que hay en `row` según sus barras.
int cellCount(QStringView row);

/// \brief Carga: pone una marca en cada celda vacía, también en las que le faltan a una fila
/// corta. Qt toma una celda sin texto por la continuación de la anterior y las combina: al guardar
/// y reabrir, los datos cambiaban de columna. La quita `mdseparator::clearItemFillers`. Escapa además
/// las comillas invertidas que se cerrarían en otra celda, y las rayas con menos columnas que su
/// cabecera: eso no es una tabla. Y separa lo que acaba una tabla sin una línea en blanco delante.
/// En la cabecera anota además lo que Qt no lee: la cita en la que está la tabla y, si no tiene
/// más filas, la alineación. Lo recoge `mdtable::applyMarks`.
QString protect(const QString &markdown);

}  // namespace mdtablescan

#endif  // TABLESCAN_H
