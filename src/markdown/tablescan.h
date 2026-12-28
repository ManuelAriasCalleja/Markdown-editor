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

/// \brief Las barras que separan celdas en una fila: las que no están escapadas.
QList<qsizetype> bars(QStringView row);

/// \brief Las celdas que hay en `row` según sus barras.
int cellCount(QStringView row);

}  // namespace mdtablescan

#endif  // TABLESCAN_H
