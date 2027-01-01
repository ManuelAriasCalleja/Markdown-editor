#ifndef LINKSAFETY_H
#define LINKSAFETY_H

/// \file
/// \brief Qué enlaces de un documento se pueden abrir sin preguntar.

#include <QString>

class QUrl;

/// El documento puede ser de cualquiera, y el sistema ejecuta lo que se le da a abrir si es un programa.
namespace mdlinksafety {

/// \brief ¿Es de otro equipo? Solo con mirar si existe ya se le manda el usuario a ese servidor.
bool isNetworkFile(const QUrl &url);

/// \brief ¿Hay que preguntar antes de dar `url`, ya completa, al sistema? No hace falta con la web y el
/// correo, ni con una carpeta o un archivo de los que solo se leen (un PDF, una imagen). Un archivo
/// de otro equipo, solo si es del mismo en el que está el documento (`base`).
bool needsConfirmation(const QUrl &url, const QUrl &base);

/// \brief El destino, para enseñarlo entero: sin los caracteres que no se ven o que cambian el orden de los
/// demás, con los que `x.exe` puede parecer `exe.pdf`.
QString displayed(const QUrl &url);

}  // namespace mdlinksafety

#endif  // LINKSAFETY_H
