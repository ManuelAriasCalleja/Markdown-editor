#ifndef LATEXTEXT_H
#define LATEXTEXT_H

/// \file
/// \brief El texto de un documento, escrito para LaTeX. Cabecera interna de la exportación.

#include <QList>
#include <QString>

#include "exporters.h"

namespace mdexport::latex {

/// \brief Lo que hay que saber del documento entero antes de escribir su primera letra.
struct Scripts {
    bool cjk = false;    ///< trae chino, japonés o coreano
    bool other = false;  ///< trae letras que pdflatex no compone: cirílico, griego, hebreo…
    bool rightToLeft = false;  ///< trae hebreo, árabe…
    bool any() const { return cjk || other; }
};

/// \brief Qué escrituras hay en \p text.
Scripts scriptsIn(const QString &text);

/// \brief Dónde va el texto.
enum class Place {
    Prose,
    Code,      ///< dentro de `\texttt`
    CodeBlock  ///< dentro de un entorno `Verbatim` con `commandchars=\\\{\}`
};

/// \brief A partir de cuántas letras puede partirse una palabra por cualquier sitio; detrás de un
/// signo, con algunas menos. LaTeX no parte una dirección ni una ruta, y se salían de la página.
constexpr int kLongWord = 30;

/// \brief Lo que hay pegado al texto, sin espacios: con otro formato, pero es la misma palabra.
struct Neighbours {
    uint previous = 0;  ///< el carácter de delante
    int before = 0;     ///< letras de delante
    int after = 0;      ///< letras de detrás
};

/// \brief Escapa \p text. En \p issues se cuentan los símbolos que no tienen equivalente.
QString escape(const QString &text, Place place, const Scripts &scripts, LatexIssues *issues,
               int longWord = kLongWord, const Neighbours &around = {});

/// \brief El TeX de una fórmula, con los signos escritos directamente (`α`, `≤`, `²`) en órdenes:
/// las fuentes de las fórmulas no los tienen, y el editor sí los muestra.
QString formula(const QString &tex, const Scripts &scripts, LatexIssues *issues);

/// \brief La fórmula con sus delimitadores. Con \p displayed falso (una celda, un encabezado) no
/// cabe una fórmula en su propia línea, y una de bloque va en el texto con el mismo tamaño.
QString mathMode(const QString &formula, bool block, bool displayed);

/// \brief Un signo con pareja (`(`, `«`) en un tramo de derecha a izquierda: se escribe el de la
/// otra forma, suelto. XeTeX y LuaTeX no los reflejan igual.
constexpr int kMirrored = 3;

/// \brief En qué sentido se lee cada carácter de un párrafo: 0, de izquierda a derecha; 1, al revés;
/// 2, lo que dentro de eso vuelve a ir de izquierda a derecha (los números, las palabras latinas); o
/// kMirrored. Es el algoritmo de Unicode, sin las marcas explícitas. Los motores de LaTeX no lo
/// aplican entero: solo obedecen a `\textRL` y `\textLR`.
QList<int> directionLevels(const QString &text, bool rightToLeft);

/// \brief Dónde acaba, sin pasar de \p limit, el tramo de un solo sentido que empieza en \p from.
qsizetype directionEnd(const QList<int> &levels, qsizetype from, qsizetype limit);

/// \brief Ese tramo, tal como hay que escribirlo.
QString directionPiece(const QString &text, const QList<int> &levels, qsizetype from, qsizetype end);

/// \brief Abre y cierra `\textRL` y `\textLR` en \p out según el sentido de lo que se va a escribir.
class DirectionGroups
{
public:
    explicit DirectionGroups(QString &out)
        : m_out(out)
    {
    }

    /// ¿Hay que abrir o cerrar algo para escribir lo que va en \p level?
    bool changesAt(int level) const { return m_alone || level == kMirrored || level != m_open; }
    void moveTo(int level);

private:
    QString &m_out;
    int m_open = 0;
    bool m_alone = false;  // lo abierto es para un solo signo
};

/// \brief Un texto suelto, que no es parte de un párrafo: `escape`, con sus sentidos marcados.
QString directedText(const QString &text, Place place, const Scripts &scripts, LatexIssues *issues,
                     int longWord = kLongWord);

/// \brief Las órdenes con las que se marca lo que se lee en el otro sentido.
QString directionCommands();

/// \brief El destino de un `\href`.
QString url(const QString &url);

}  // namespace mdexport::latex

#endif  // LATEXTEXT_H
