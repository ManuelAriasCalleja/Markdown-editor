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

/// \brief ¿Es una ruta que Windows manda a la red (`\\servidor\x`, `\??\UNC\servidor\x`)?
bool isNetworkPath(QString path);

/// \brief Lo que se enseña en el sitio de una imagen que no se debe leer. Tiene que ser una imagen
/// de verdad: si el recurso no lo es, Qt abre por su cuenta el archivo que nombra la página.
QImage blockedImage();

/// \brief `html` sin las tablas anidadas a más de `kMaxTableDepth` niveles: su contenido
/// queda en la celda que las contenía.
///
/// Qt tarda el doble por cada nivel: con 15 se nota y con 20 no termina.
QString withoutDeepTables(const QString &html);

inline constexpr int kMaxTableDepth = 10;

/// \brief `html` sin las etiquetas anidadas a más de `kMaxDepth` niveles, o de `kMaxUnclosed` las que no se
/// cierran: queda su contenido.
///
/// Lo que tarda Qt crece con el cuadrado de la profundidad, y basta con no cerrar las etiquetas.
QString withoutDeepTags(const QString &html);

inline constexpr int kMaxDepth = 500;
inline constexpr int kMaxUnclosed = 1000;

/// \brief La página lista para dársela a Qt: las dos cosas anteriores.
QString prepared(const QString &html);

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
