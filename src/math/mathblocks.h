#ifndef MATHBLOCKS_H
#define MATHBLOCKS_H

/// \file
/// \brief Soporte de fórmulas TeX en el documento: protección, render a runs/objeto 2D y serialización fiel.

#include <QList>
#include <QString>
#include <QTextCharFormat>
#include <QTextFormat>

class QTextCursor;
class QTextDocument;

/// \brief Soporte de fórmulas TeX en el documento. El problema raíz es que
/// QTextDocument::setMarkdown() no entiende `$...$`/`$$...$$` y reinterpreta los
/// caracteres especiales (p. ej. `_` como cursiva) dentro de la fórmula, lo que
/// rompe el round-trip. La solución sin dependencias externas es envolver cada
/// fórmula en una valla de inline-code antes de pasársela a Qt (`$x_1$` →
/// `` `$x_1$` ``) y desenvolverla al serializar.
///
/// El módulo es puro (sin GUI ni estado): solo manipula cadenas.
///
/// Las fórmulas inline (`$...$`) pueden cruzar un salto de línea simple de su párrafo, y
/// quedan en una sola línea; las de
/// bloque (`$$...$$`) sí pueden cruzar varias líneas (estilo Pandoc/Obsidian):
/// `findMath` las rastrea con un estado de apertura y `protectMath` codifica sus
/// saltos internos en un centinela para que quepan en el inline-code.
namespace mdmath {

/// \brief Una fórmula encontrada en el Markdown fuente.
struct Span {
    int start;        ///< índice del primer '$' en el texto
    int length;       ///< longitud total, delimitadores incluidos
    bool block;       ///< true si era $$...$$, false si $...$
    QString content;  ///< TeX sin delimitadores (puede ir vacío)
};

/// \brief Encuentra todas las fórmulas inline ($...$) y bloque ($$...$$) en `text`,
/// saltando regiones donde Markdown no las interpretaría (bloques de código con
/// vallas ``` y spans de código en línea con `).
QList<Span> findMath(const QString &text);

/// \brief De cada línea de `markdown`, si empieza dentro de una fórmula de varias: lo que lleve es TeX.
QList<bool> formulaLines(const QString &markdown, const QStringList &lines);

/// \brief Envuelve cada fórmula de `markdown` en una valla de inline-code de dobles
/// comillas invertidas: `$x$` → `` ``$x$`` ``. Así setMarkdown() la conserva
/// verbatim como código en línea, sin reinterpretar `_`/`*`/`[`. Tras las comillas va una
/// marca (mdsentinel::kMathSpan): es lo que distingue una fórmula del código `` `$x$` ``.
QString protectMath(const QString &markdown);

/// \brief Inversa de protectMath: en la salida de toMarkdown(), quita las comillas
/// invertidas (y la marca) a los spans que puso protectMath. El resto del Markdown se
/// respeta tal cual.
/// \note Sigue exportada por compatibilidad con el primer diseño; la
/// serialización canónica de documentos usa centinelas
/// (replaceMathWithSentinels/restoreMathFromSentinels) porque
/// QTextDocument::toMarkdown() escapa los `\` dentro del inline-code.
QString unprotectMath(const QString &markdown);

/// \brief Traduce una expresión TeX a una aproximación en Unicode legible. Cubre lo
/// más común con tablas estáticas: letras griegas, símbolos/operadores
/// frecuentes, super/subíndices (los caracteres que el repertorio Unicode sí
/// tiene) y `\frac{a}{b}` → "(a)/(b)". Lo que no sepa traducir lo deja literal.
/// \note No es un render TeX: para fórmulas complicadas el resultado será aproximado.
QString texToUnicode(const QString &tex);

/// \brief Sustituye en `markdown` cada fórmula encontrada por su versión Unicode (los
/// delimitadores `$` no se emiten). Se usa al exportar a HTML/ODF, formatos que
/// no tienen un equivalente a TeX. LaTeX, en cambio, emite las fórmulas tal
/// cual (no usa esta función).
QString replaceMathWithUnicode(const QString &markdown);

/// \brief Marca «esto es una fórmula» en el QTextCharFormat de un fragmento renderizado.
constexpr int IsMathProperty    = QTextFormat::UserProperty + 1;
/// \brief Guarda el TeX original del fragmento de fórmula (para serializar y reeditar).
constexpr int MathTexProperty   = QTextFormat::UserProperty + 2;
/// \brief Marca si la fórmula del fragmento era de bloque ($$...$$).
constexpr int MathBlockProperty = QTextFormat::UserProperty + 3;
/// \brief Número de la fórmula, distinto en cada una: separa dos iguales y pegadas.
constexpr int MathIdProperty    = QTextFormat::UserProperty + 4;

/// \brief ¿Son dos formatos de carácter de la MISMA fórmula? Es la única forma de saber
/// dónde acaba una y empieza la siguiente; comparar solo el TeX fundía dos iguales.
bool sameFormula(const QTextCharFormat &a, const QTextCharFormat &b);

/// \brief Tipo de objeto de texto custom para las fórmulas que se pintan en 2D real
/// (fracciones apiladas, grandes operadores con límites). Una de esas fórmulas
/// vive como UN carácter ObjectReplacementCharacter cuyo char-format lleva las
/// propiedades de math de arriba + `setObjectType(MathObjectType)`. Lo dibuja un
/// QTextObjectInterface registrado en la GUI (MathObject); en mdmath solo se
/// inserta el carácter (sin GUI). Las fórmulas que NO necesitan 2D siguen como
/// secuencia de runs (mathCharFormat + renderTexAsRuns).
constexpr int MathObjectType = QTextFormat::UserObject + 1;

/// \brief Comando TeX (sin la `\`) a su carácter Unicode, o `\cmd` si no está en la
/// tabla. Lo implementa texparser.cpp; lo expone para que mathlayout reutilice
/// la tabla de glifos (griego, operadores) sin duplicarla.
QString commandToUnicode(const QString &cmd);

/// \brief Traducción a LaTeX (en modo matemático, `$...$`) de un carácter Unicode
/// «técnico» que pdfLaTeX con `inputenc`+`T1` no sabe componer: super/subíndices
/// (`₁`→`$_{1}$`, `ⁿ`→`$^{n}$`), letras griegas (`φ`→`$\varphi$`), operadores y
/// relaciones (`⊕`,`∈`,`≥`,`…`→`$\ldots$`), conjuntos «blackboard»/script/fraktur
/// (`ℝ`→`$\mathbb{R}$`, `𝒞`→`$\mathcal{C}$`) y las letras/dígitos matemáticos del
/// plano astral. Devuelve vacío para lo que el motor sí compone (latín, puntuación
/// corriente): esos caracteres se dejan pasar tal cual. Reutiliza las tablas del
/// parser TeX (invertidas) para no duplicarlas. Pensado para el exportador LaTeX.
QString unicodeToLatex(char32_t cp);

/// \brief Lo mismo para un carácter que ya está dentro de una fórmula: sin los `$`, y también
/// con lo que en la prosa se deja como está (`×`, `°`, una `Α` griega).
QString unicodeToLatexMath(char32_t cp);

/// \brief Carácter Unicode combinante del acento `cmd` (`hat`→◌̂, `bar`→◌̄, `vec`→◌⃗,
/// `tilde`/`dot`/`ddot`/`acute`/`grave`/`check`/`breve`), o QChar nulo si no es
/// un acento. Se pone DETRÁS del carácter base para que se superponga. Compartido
/// por el render inline (texparser) y el 2D (mathlayout).
QChar accentCombiningChar(const QString &cmd);

/// \brief Lee un único token TeX desde `i` (un comando `\x` o un carácter) y lo devuelve
/// como Unicode; `i` avanza tras el token. Lo usan `\left`/`\right` (su
/// delimitador) y `\not` (el operando negado). Compartido inline/2D.
/// \brief El carácter que empieza en `i`, y avanza tras él. Los de fuera del plano básico
/// (𝒞, un emoji) ocupan dos posiciones: partirlos deja texto inválido.
QString takeCharacter(const QString &tex, int &i);
QString readTokenAsUnicode(const QString &tex, int &i);

/// \brief Lee el argumento de una orden o de un `^`/`_` como TeX: salta los espacios, y es lo de
/// dentro de un grupo `{…}`, un carácter o una orden con sus propios argumentos (`\frac12`,
/// `\hat x`, `x_\text{max}`). Vacío, sin avanzar, si no hay ninguno. Compartido inline/2D.
QString readArgument(const QString &tex, int &i);

/// \brief Avanza `i`, que está tras un `\\`, más allá de su `*` y su `[4pt]`.
void skipRowOptions(const QString &tex, int &i);

/// \brief Un entorno (`\begin{pmatrix}…\end{pmatrix}`): su nombre y el TeX de sus celdas, por filas.
struct TexEnvironment {
    QString name;
    QString columns;  ///< las de un `array`: `l|cc`
    QList<QStringList> rows;
};

/// \brief Lee un entorno. `i` entra en el `{nombre}` que sigue a `\begin` y sale tras su
/// `\end{…}`; sin cerrar, llega hasta el final. Compartido inline/2D.
TexEnvironment readEnvironment(const QString &tex, int &i);

/// \brief ¿Es un comando de fuente con argumento (`\text`, `\mathrm`, `\mathbf`…)?
bool isFontCommand(const QString &cmd);

/// \brief El texto de su argumento: el de `\text` es literal, y el de los demás, matemático.
QString fontCommandText(const QString &cmd, const QString &arg);

/// \brief ¿Es un comando de alfabeto matemático con argumento (`\mathcal`/`\mathscr`/
/// `\mathfrak`/`\mathbb`)? El render lo trata como el bloque `\text` pero mapeando cada letra.
bool isStyledAlphabetCommand(const QString &cmd);

/// \brief Convierte cada letra latina de `arg` a su variante matemática Unicode según
/// `cmd` (script para `\mathcal`/`\mathscr`, fraktur para `\mathfrak`, hueca para `\mathbb`); el resto de
/// caracteres pasa sin cambios. Compartido por el render inline y el 2D.
QString styledMathAlphabet(const QString &cmd, const QString &arg);

/// \brief Char-format del carácter ObjectReplacementCharacter de una fórmula 2D: las
/// tres propiedades de math + objectType = MathObjectType.
QTextCharFormat mathObjectFormat(const QString &tex, bool block);

/// \brief Char-format base para los fragmentos de una fórmula: cursiva (señal
/// visual) + las tres propiedades de math. Cada «run» de la fórmula (texto
/// normal, súper, subíndice) lo extiende añadiendo su alineación vertical.
QTextCharFormat mathCharFormat(const QString &tex, bool block);

/// \brief Un trozo (run) de la renderización de una fórmula en el QTextDocument.
/// Una fórmula es una secuencia consecutiva de runs que comparten el mismo
/// MathTex; los runs de súper/subíndice llevan AlignSuperScript/AlignSubScript
/// para que Qt los pinte elevados/bajados y a menor tamaño, igual que un
/// editor tipográfico hace con «x²». Esto rinde cualquier carácter, incluidos
/// los que no tienen forma en el repertorio Unicode de scripts (∞, letras
/// griegas, comandos compuestos...).
struct MathRun {
    QString text;
    QTextCharFormat fmt;
};

/// \brief Convierte una expresión TeX en una secuencia de runs, partiendo del
/// `baseFmt` (que debe traer IsMath/MathTex/MathBlock). Los argumentos de
/// `^`/`_` se aplanan internamente con `texToUnicode` antes de envolverse en un
/// único run con vertical-align — bastante para super/sub a un nivel; los
/// scripts anidados se aproximan combinando glifos Unicode dentro del run
/// elevado.
QList<MathRun> renderTexAsRuns(const QString &tex, const QTextCharFormat &baseFmt);

/// \brief Representación de una fórmula para insertar en el documento: punto único que
/// elige entre 2D y runs. Si `needsTwoDLayout(tex)` (fracciones, grandes
/// operadores con límites), devuelve UN run con el carácter objeto
/// (`mathObjectFormat`, lo pinta el QTextObjectInterface MathObject); si no, los
/// runs inline de `renderTexAsRuns`. Lo usan la carga (`renderMathInDocument`) y
/// la inserción/edición interactiva (FormulaController).
QList<MathRun> renderFormulaRuns(const QString &tex, bool block);

/// \brief Prepara lo tecleado como fórmula: le quita los `$` que lo envuelvan (`$$` la hace de
/// bloque) y, en línea, los saltos.
/// \return ¿Se volvería a leer la misma fórmula del archivo?
bool normalizeInput(QString &tex, bool &block);

/// \brief El TeX de una fórmula de varias líneas, en una: para TeX un salto es un espacio, y en el
/// documento partiría la fórmula en varios párrafos (y se guardaba una copia por cada uno).
QString singleLine(const QString &tex);

/// \brief Envuelve una expresión TeX en sus delimitadores: `$tex$` (inline) o `$$tex$$`
/// (bloque). Centraliza la convención de delimitadores del editor.
QString wrapTex(const QString &tex, bool block);

/// \brief Busca en el documento los fragmentos de inline-code que dejó `protectMath` +
/// `setMarkdown` al cargar y los sustituye por fragmentos «renderizados»: texto Unicode visible
/// + mathCharFormat con el TeX en propiedad. Es idempotente: si vuelve a
/// llamarse no toca los que ya están renderizados.
void renderMathInDocument(QTextDocument *doc);

/// \brief Inversa de renderMathInDocument: encuentra los fragmentos marcados con
/// IsMathProperty y los reemplaza por inline-code de texto `$tex$`/`$$tex$$`.
/// Se usa sobre un clon del documento antes de serializar (toMarkdown no sabe
/// nada de las propiedades custom; sí sabe emitir inline-code).
void unrenderMathInDocument(QTextDocument *doc);

/// \brief Devuelve los límites [start, end) de cada grupo de fragmentos consecutivos
/// con IsMathProperty del documento (una fórmula completa = un grupo, aunque
/// se haya renderizado como varios runs). Útil para que la UI pueda expandir
/// una selección al grupo entero antes de operaciones destructivas (paste,
/// delete) y no romper la fórmula a mitad.
QList<QPair<int, int>> mathGroupBounds(const QTextDocument *doc);

/// \brief El cursor, sin partir ninguna fórmula: la selección se amplía a las que toque, y sin
/// selección, dentro de una, va detrás de ella.
QTextCursor wholeFormulas(const QTextCursor &cursor);

/// \brief ¿Hay alguna fórmula, entera o en parte, en la selección?
bool touchesFormula(const QTextCursor &cursor);

/// \brief `format`, o uno limpio si es el de una fórmula o un objeto: lo que se escribiera con él
/// pasaría a ser parte de ella.
QTextCharFormat plainFormat(const QTextCharFormat &format);

/// \brief ¿Hay texto con el formato de una fórmula sin ser de ella? (lo soltado o escrito al lado)
bool hasStrays(const QTextDocument *doc);
/// \brief Convierte ese texto en texto corriente. No cambia la longitud del documento.
void releaseStrays(QTextDocument *doc);

/// \brief Tabla de fórmulas extraídas en el orden en el que aparecen en el documento:
/// cada entrada lleva el TeX y si es bloque ($$...$$) o inline ($...$).
struct MathSentinelTable {
    QList<QPair<QString, bool>> entries;
};

/// \brief En la copia que se va a guardar, las fórmulas que han acabado dentro de un bloque de código
/// pasan a ser su TeX, con una línea (U+2028) por cada una de las suyas: son líneas del código.
void writeAsText(QTextDocument *clone);

/// \brief En `doc` (que el llamador clonó), sustituye cada fragmento de fórmula por un
/// par de caracteres centinela (mdsentinel) + el índice
/// de la entrada en decimal. Los centinelas son texto plano sin formato: Qt no
/// los escapa al pasar por toMarkdown(), a diferencia de los `\` dentro de
/// inline-code.
/// \return La tabla que permite reconstruir luego los `$tex$`.
/// \param escapeCells Escapa las `|` de las que están en una tabla, que la partirían.
MathSentinelTable replaceMathWithSentinels(QTextDocument *doc, bool escapeCells = false);

/// \brief En `clone`, con las fórmulas, el código y el énfasis ya cambiados por centinelas, pone una
/// barra a los `$` del texto que al reabrir se emparejarían con los de una fórmula (`US$$x$`) o harían
/// una entre ellos (`$x_1$` tecleado). Los demás se quedan como están.
/// En los párrafos con algún `$$`, que puede emparejarse con otro de otro párrafo, solo señala todos sus `$`,
/// con un trozo de `pieces`
/// (`mdhtml::placeholder`): eso depende de los bloques que haya en medio, y lo decide `escapePairs`.
void escapeLooseDollars(QTextDocument *clone, const MathSentinelTable &table, QStringList &pieces);

/// \brief Con el Markdown ya escrito, pone una barra a los `$$` señalados que al reabrir abrirían una
/// fórmula, y quita las señales.
QString escapePairs(const QString &markdown);

/// \brief Sustituye en `markdown` cada centinela `<apertura><n><cierre>` por la
/// fórmula original `$tex$` o `$$tex$$` que indique la tabla.
QString restoreMathFromSentinels(const QString &markdown,
                                 const MathSentinelTable &table);

} // namespace mdmath

#endif // MATHBLOCKS_H
