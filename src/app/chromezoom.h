#ifndef CHROMEZOOM_H
#define CHROMEZOOM_H

/// \file
/// \brief Funciones puras de apoyo al zoom de la interfaz (escalado de fuentes, ancho de menús).

#include <QSize>
#include <QtGlobal>  // qreal

class QMenu;

/// \brief Funciones puras de apoyo al zoom de la interfaz (escalado de fuentes de menús,
/// barras, etc.).
///
/// La orquestación —qué widgets escalar y en qué orden— vive en MainWindow
/// (irreduciblemente atada a su conjunto de widgets); aquí solo lo comprobable
/// de forma aislada.
namespace chromezoom {

/// \brief Tamaño de fuente (en puntos) resultante de aplicar el desfase de zoom `delta` a
/// un tamaño `base`, con un mínimo de 1 punto.
/// \return <= 0 si `base` no es válido (la fuente no usa puntos), para que quien
/// llame no escale ese widget.
qreal scaledPointSize(qreal base, int delta);

/// \brief Lo más que se puede ampliar (en puntos). El ajuste sale de un archivo que se puede
/// editar a mano, y Qt no comprueba que una letra de un millón de puntos quepa en algún sitio.
constexpr int kMaxDelta = 72;

/// \brief Tamaño que debe tener una ventana de lectura cuya fuente ha crecido en el
/// factor `scale`, partiendo del tamaño `base` (el cómodo con la fuente sin zoom) y
/// sin pasar de `limit` (la pantalla disponible; si no es válido, no hay tope).
///
/// Con la fuente ampliada, en el mismo ancho en píxeles cabe menos texto y las líneas
/// se parten de forma poco natural: la ventana tiene que crecer con ella.
/// \return `base` tal cual si `scale` no es válido (<= 0).
QSize scaledWindowSize(const QSize &base, qreal scale, const QSize &limit = QSize());

/// \brief Ancho mínimo (px) que un QMenu necesita para mostrar todas sus acciones —texto
/// (sin el mnemonic `&`) + columnas de atajo, indicador de check y flecha de
/// submenú— sin elidir, medido con la QFontMetrics actual del menú.
///
/// Workaround para un bug de Qt 6.8 + gtk3 que cachea las anchuras de las QAction
/// al construirlas y no las recalcula al re-escalar la fuente.
/// \return 0 si el menú no tiene ninguna acción con texto (no conviene fijarle un mínimo).
int menuMinimumWidth(const QMenu &menu);

}  // namespace chromezoom

#endif // CHROMEZOOM_H
