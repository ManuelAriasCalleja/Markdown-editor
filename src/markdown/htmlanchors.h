#ifndef HTMLANCHORS_H
#define HTMLANCHORS_H

/// \file
/// \brief Anclas de HTML (`<a id="x"></a>`) y adónde llevan los enlaces a `#x`.

#include <QHash>
#include <QString>
#include <QStringList>
#include <QTextFormat>

#include "outline.h"

class QTextDocument;

/// Un `<a id="x"></a>` es el sitio al que salta un enlace a `#x`, y en una página no se ve. Aquí
/// el HTML es texto, y un documento con muchas anclas no había quien lo leyera. Cada una pasa a ser
/// un solo carácter, que dibuja `AnchorObject` como una marca pequeña: se ve que está, y no se
/// borra sin querer al tocar el título de al lado. Al guardar vuelve a ser la etiqueta tal cual.
namespace mdanchor {

/// \brief La etiqueta como venía en el archivo.
constexpr int SourceProperty = QTextFormat::UserProperty + 60;
/// \brief El nombre del ancla.
constexpr int NameProperty = QTextFormat::UserProperty + 61;
/// \brief Tipo de objeto del carácter. Es lo que distingue a un ancla: lo que se teclea detrás
/// hereda las propiedades, pero no el tipo.
constexpr int AnchorObjectType = QTextFormat::UserObject + 2;

/// \brief Tras `setMarkdown`: cambia por su marca las etiquetas que haya entre \p from y \p to
/// (-1, hasta el final). No toca el código ni lo que venía escapado.
void renderInDocument(QTextDocument *doc, int from = 0, int to = -1);

/// \brief Vuelve a poner las etiquetas en \p doc, una copia. Si se le dan, mueve \p start y
/// \p end (los extremos de una selección) a donde quedan.
void restoreSource(QTextDocument *doc, int *start = nullptr, int *end = nullptr);

/// \brief Para exportar, antes que `exportNames`: a cada encabezado al que lleve un enlace a `#x` le
/// pone el ancla, y deja en el enlace el nombre tal cual. En el editor lo busca `findTarget`, pero
/// lo exportado solo salta a un ancla con ese nombre.
void exportLinkTargets(QTextDocument *doc);

/// \brief Para exportar: quita las marcas de \p doc y pone el nombre como ancla de Qt en el texto
/// que sigue.
void exportNames(QTextDocument *doc);

/// \brief Nombre del ancla que ocupa la posición \p position; vacío si ahí no hay ninguna.
QString nameAt(const QTextDocument *doc, int position);

/// \brief El fragmento con el que GitHub enlaza un encabezado (`Qué es` → `qué-es`).
QString headingSlug(const QString &heading);

/// \brief Posición a la que lleva `#fragment` en el documento: el ancla con ese nombre o, si no la
/// hay, el encabezado. -1 si no hay ni lo uno ni lo otro.
int findTarget(const QTextDocument *doc, const QString &fragment);

/// \brief Lo mismo para muchos a la vez: buscarlos de uno en uno recorre el documento cada vez.
QHash<QString, int> findTargets(const QTextDocument *doc, const QStringList &fragments);

/// \brief Lo mismo que `findTarget`, en el código Markdown.
int findTargetInSource(const QString &markdown, const QString &fragment);

/// \brief Los encabezados del código Markdown, con su línea en `blockNumber`.
QList<OutlineHeading> headingsInSource(const QString &markdown);

}  // namespace mdanchor

#endif  // HTMLANCHORS_H
