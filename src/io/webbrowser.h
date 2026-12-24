#ifndef WEBBROWSER_H
#define WEBBROWSER_H

/// \file
/// \brief Apertura de una página local en el navegador del usuario.

#include <QString>

namespace mdbrowser {

/// \brief Abre `file` en el navegador; false si no se pudo.
///
/// Normalmente basta con la aplicación predeterminada del sistema para HTML. Pero en
/// Linux puede ser este mismo programa (el `.desktop` se anuncia para esos archivos):
/// entonces se busca el navegador, o el botón se limitaría a traer aquí la página.
bool open(const QString &file);

}  // namespace mdbrowser

#endif // WEBBROWSER_H
