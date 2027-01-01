#ifndef TABLESORT_H
#define TABLESORT_H

/// \file
/// \brief Lógica pura para ordenar las filas de una tabla por una columna.

#include <QList>
#include <QLocale>
#include <QStringList>

namespace mdtablesort {

/// ¿La columna es de números, o de fechas? True si algún valor lo es y **todos** los
/// no vacíos (ni una raya sola) también. Vale la coma decimal, los grupos de millar, una
/// moneda o un `%`, y las fechas 31/12/2024 y 2024-12-31. Lo ambiguo (`1.000`, 01/02/2024)
/// lo aclara el resto de la columna y, si no, `locale`. Para autodetectar el modo.
bool looksNumeric(const QStringList &keys, const QLocale &locale = QLocale());

/// Orden (permutación de índices 0..n-1) que ordena `keys` de forma **estable**:
/// - `numeric`: compara como números (o fechas); los no numéricos van juntos al final del
///   orden ascendente (y su posición se invierte en descendente).
/// - si no, alfabético sin distinguir mayúsculas (`localeAwareCompare`).
/// `ascending` invierte el sentido. Los empates conservan el orden original.
/// Función pura (sin GUI), probada aislada.
QList<int> sortedOrder(const QStringList &keys, bool numeric, bool ascending,
                       const QLocale &locale = QLocale());

}  // namespace mdtablesort

#endif  // TABLESORT_H
