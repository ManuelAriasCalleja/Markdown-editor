#ifndef DISKFILE_H
#define DISKFILE_H

/// \file
/// \brief Lectura y escritura de un archivo entero, sin dar por bueno lo que se queda a medias.

#include <QByteArray>
#include <QString>

/// \brief Por aquí pasan los archivos del usuario (abrir, vigilar, guardar y exportar texto).
namespace mdfile {

/// \brief ¿Es algo que no se lee como un archivo: una tubería con nombre, un dispositivo?
/// Abrirlo puede no terminar nunca. La sustitución de procesos (`md-editor <(orden)`) sí vale.
bool isSpecial(const QString &path);

/// \brief ¿Son la misma ruta, o llevan al mismo archivo a través de un enlace simbólico?
bool sameFile(const QString &a, const QString &b);

/// \brief Lee `path` entero. Un fallo a mitad es un fallo: lo leído hasta ahí no se devuelve,
/// porque guardarlo después borraría el resto. *error queda vacío si es `isSpecial`.
bool read(const QString &path, QByteArray *bytes, QString *error = nullptr);

/// \brief Sustituye el contenido de `path` de una vez (temporal y renombrado): si algo falla,
/// el archivo anterior queda intacto. Solo se escribe en el propio archivo cuando no hay otra
/// forma: su carpeta no admite archivos nuevos, el sistema no deja sustituirlo (un archivo montado
/// suelto) o tiene enlaces duros, que un renombrado separaría.
bool write(const QString &path, const QByteArray &bytes, QString *error = nullptr);

}  // namespace mdfile

#endif // DISKFILE_H
