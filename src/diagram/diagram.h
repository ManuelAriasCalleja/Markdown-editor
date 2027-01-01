#ifndef DIAGRAM_H
#define DIAGRAM_H

/// \file
/// \brief Lógica pura de clasificación de diagramas (Mermaid/PlantUML) por su lenguaje.

#include <QString>

/// Lógica PURA de los diagramas (Mermaid/PlantUML): identificar qué bloques de
/// código son diagramas a partir de su lenguaje. El render real (ejecutar la
/// herramienta externa) vive en `DiagramRenderer`; aquí solo hay clasificación,
/// para poder probarlo aislado (`tst_diagram`).
namespace mddiagram {

/// Motor de diagrama de un bloque de código, según su etiqueta de lenguaje.
enum class Kind {
    None,      // no es un diagrama
    Mermaid,   // ```mermaid
    PlantUml,  // ```plantuml / ```puml / ```uml
};

/// Tipo de diagrama para la etiqueta de lenguaje de un bloque de código cercado
/// (sin distinguir mayúsculas; se ignoran espacios). `None` si no es un diagrama.
Kind kindForLanguage(const QString &lang);

/// ¿Esta etiqueta de lenguaje corresponde a un diagrama renderizable?
inline bool isDiagramLanguage(const QString &lang)
{
    return kindForLanguage(lang) != Kind::None;
}

/// ¿Cita esta fuente otros archivos o direcciones que la herramienta abriría al dibujarla? El
/// documento puede ser de cualquiera, y abrirlo no debe conectarse a ninguna parte ni meter un
/// archivo del equipo en la imagen. Las bibliotecas que trae PlantUML (`!include <C4/…>`) valen.
/// En Mermaid, las imágenes de Internet no cuentan: se dibuja sin ellas (ver DiagramRenderer).
/// Mira lo que está escrito; lo que PlantUML monte con sus macros, ver `usesPreprocessor`.
bool opensOtherFiles(Kind kind, const QString &source);

/// ¿Hay macros, variables o funciones de PlantUML? Con ellas se puede montar a trozos lo que
/// `opensOtherFiles` busca entero.
bool usesPreprocessor(const QString &plantUml);

/// Por qué ha fallado la herramienta, según lo que escribe por la salida de errores.
struct Failure {
    QString reason;  ///< una línea; vacío si no lo dice
    int line = 0;    ///< línea de la fuente que le llega a la herramienta, o 0 si no lo dice
};
Failure failureIn(Kind kind, const QString &errors);

} // namespace mddiagram

#endif // DIAGRAM_H
