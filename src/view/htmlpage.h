#ifndef HTMLPAGE_H
#define HTMLPAGE_H

/// \file
/// \brief Carga de una página web ajena en un documento de Qt sin que pueda hacer daño.

#include <QImage>
#include <QString>
#include <QTextDocument>
#include <QUrl>

/// \brief Lo que comparten la vista previa de una página HTML y su exportación.
///
/// La página puede ser de cualquiera: no puede sacar al programa a la red, ni bloquearlo.
namespace mdhtmlpage {

/// \brief ¿Es un archivo corriente de este equipo? No lo son las rutas de red, tampoco las
/// disfrazadas (`file:///%2Fservidor/x`, que en Windows es `\\servidor\x`), ni los
/// dispositivos (`/dev/zero` no se acaba nunca).
bool isRegularLocalFile(const QUrl &url);

/// \brief Lo que se enseña en el sitio de una imagen que no se debe leer. Tiene que ser una imagen
/// de verdad: si el recurso no lo es, Qt abre por su cuenta el archivo que nombra la página.
QImage blockedImage();

/// \brief `html` sin las tablas anidadas a más de `kMaxTableDepth` niveles: su contenido
/// queda en la celda que las contenía.
///
/// Qt tarda el doble por cada nivel: con 15 se nota y con 20 no termina.
QString withoutDeepTables(const QString &html);

inline constexpr int kMaxTableDepth = 10;

/// \brief Documento con la página ya cargada, para exportarla o imprimirla. Las imágenes
/// que no se deben leer quedan sin ruta, también en sus clones.
class Document : public QTextDocument
{
public:
    Document(const QString &html, const QUrl &baseUrl, const QFont &font);

protected:
    QVariant loadResource(int type, const QUrl &name) override;
};

}  // namespace mdhtmlpage

#endif // HTMLPAGE_H
