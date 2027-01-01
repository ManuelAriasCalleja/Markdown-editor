# Errores detectados

> **Estado a 2027-01-01 (2.14.0).** Está corregido lo de las auditorías, también la del 2026-12-31
> (`AUDITORIA-2026-12-31.md`, 405 errores, de los que 4 quedan en parte), y lo que salió en las ocho
> revisiones siguientes. Lo que se sabe que sigue pasando está en «Lo que queda abierto».
> Cada entrada lleva su estado al final del título:
>
> - **[CORREGIDO]** — ya no ocurre. La mayoría se arregló en el commit `6334a20`
>   (2026-07-02); las posteriores lo indican.
> - **[PENDIENTE]** — sigue ocurriendo.
>
> En las entradas antiguas, las líneas citadas son las de la 2.6.0.

## 00. Encontrados el 2026-12-31 con documentos reales

102 `.md` públicos de GitHub (5,6 MB: README, guías, la especificación de CommonMark), abiertos y
guardados con `DocumentIo`, y comparados antes y después con markdown-it, un lector que no tiene
nada que ver con Qt. Ninguno falla ni se cuelga; el más lento tarda 1,7 s en abrirse. Solo 12 salían
con la misma estructura; tras corregir lo de abajo son 75, ninguno cambia al guardarlo por segunda
vez y sus 3951 bloques de código salen idénticos. Todo está
reducido a un caso mínimo (**V**), salvo donde se dice, y ya ocurría en la 2.13.1, salvo donde se
dice. El número es el de documentos afectados, sin contar la especificación.

### Se pierde o se estropea contenido

- **Una imagen con enlace pierde el enlace. (V, 47 documentos, 215 imágenes)** **[CORREGIDO]**
  `[![Build](a.svg)](https://x)` se guarda como `![Build](a.svg)`. Son las insignias de casi
  cualquier README. También con enlaces por referencia (`[![T][]][L]`).
- **Un comentario HTML con líneas en blanco deja de cerrarse. (V, 3)** **[CORREGIDO]**
  La línea `-->` se guarda como `\-->`: en GitHub desaparece todo lo que va detrás, hasta el
  siguiente cierre.
- **`&lt;br&gt;` se convierte en la etiqueta `<br>`. (V, 1)** **[CORREGIDO]**
  **Regresión de `f83314f`**, sin publicar: antes se guardaba `\<br>`. El texto que habla de una
  etiqueta pasa a ser la etiqueta.
- **Código sangrado con una línea larga: se parte en dos. (V)** **[CORREGIDO]**
  `    pip install … git+https://…` acaba en dos órdenes. En CppCoreGuidelines, la mayoría de los
  190 bloques que cambian.
- **Código sangrado con dos `$`: se le añaden acentos graves. (V)** **[CORREGIDO]**
  `    $if(x)$` se guarda como ``    ``$if(x)$`` ``. En el CONTRIBUTING de PyTorch pasa también en un
  bloque vallado; era por un acento grave suelto.
- **Una imagen sin texto alternativo desaparece. (V, 4)** **[CORREGIDO]**
  `![](a.png)`: Qt no la inserta. Al insertar e importar ya se evita; al abrir, no.
- **`&` dentro de una etiqueta HTML se guarda como `\&`. (V, 19)** **[CORREGIDO]**
  `<a href="…?a=1&b=2">` y también `&amp;`. Dentro de una etiqueta la barra no es un escape: la
  dirección cambia.
- **Una dirección dentro de un comentario HTML gana `<>`. (V)** **[CORREGIDO]**
  `<!-- https://x -->` pasa a `<!-- <https://x> -->`. En la documentación de Node, que lee esos
  comentarios como YAML, cambian todos los que llevan una.
- **El HTML de varias líneas se junta en una. (V)** **[CORREGIDO]**
  Con `<pre>` se pierden los saltos y la sangría, que ahí se ven. Si las líneas de HTML van tras un
  texto, el corte a 80 columnas puede además caer en medio de un atributo. Queda sin conservar el
  salto de una etiqueta partida en dos líneas dentro de un párrafo: es la misma etiqueta.
- **Lo que sigue al lenguaje de un bloque de código se pierde. (V, 2)** **[CORREGIDO]**
  ` ```Python hl_lines="7 12" ` se queda en ` ```Python `.
- **El tabulador del código pasa a cuatro espacios. (V)** **[CORREGIDO]**
  Un Makefile dentro de un bloque deja de valer al copiarlo.
- **`_a [b](c)_` se parte y `__[a](b)__` pierde la negrita. (V)** **[CORREGIDO]**
  Solo con guiones bajos; con asteriscos va bien. Quedan `_` sueltos a la vista.
- **La negrita de la cabecera de una tabla no se guarda si la lleva el código. (V)** **[CORREGIDO]**
  `| **`A`** |` pasa a `` |`A`| ``.
- **Una tabla pegada al párrafo de arriba se guarda como una sola línea de texto. (V, 1)** **[CORREGIDO]**
  Para GitHub es una tabla; el lector de Qt exige una línea en blanco.

Salieron al corregir lo anterior:

- **Un front matter cerrado con `...` escondía el principio del documento. (V, 1)** **[CORREGIDO]**
  Se tomaba por metadatos todo lo que hubiera hasta el siguiente `---`: 884 líneas de la
  especificación de CommonMark, que no se veían ni se podían editar.
- **`- [X](https://x.com)` se tomaba por una tarea hecha** y perdía el texto del enlace. (V, 1) **[CORREGIDO]**
- **Un bloque de código que contiene una valla del otro signo, o citada, cambiaba por dentro. (V, 1)** **[CORREGIDO]**
- **Dos líneas en blanco de más entre algunos elementos de lista, que se iban al guardar otra vez. (V)** **[CORREGIDO]**
- **Dos espacios seguidos en un encabezado desaparecían los dos. (V, 1)** **[CORREGIDO]**
- **Un `>` dentro de código sangrado se tomaba por una cita** y ganaba líneas en blanco. (V, 2) **[CORREGIDO]**
- **Un salto de línea forzado dentro de un elemento de lista se convertía en otra viñeta. (V)** **[CORREGIDO]**
  `- a··` y `b` debajo (con dos espacios, o una barra, al final) se guardaba como dos elementos, y
  fuera de las listas como dos párrafos.

### Cambia la forma, no lo que dice

- **Una lista con líneas en blanco entre sus elementos se guarda sin ellas. (V)** **[CORREGIDO]**
  En GitHub se ve más apretada.
- **`&nbsp;` se guarda como el carácter. (V, 3)** **[PENDIENTE]** Se ve igual, pero no se distingue
  de un espacio.
- **Una dirección suelta se guarda entre `<>`. (V, 24)** **[PENDIENTE]** Se ve igual en GitHub.
- **Algunos archivos cambian otra vez al guardarlos por segunda vez (8 de 102).** **[CORREGIDO]**
  Espacios que se acumulan antes de una coma tras un enlace, y HTML que se vuelve a escapar.
- Diferencias que se dan por buenas: `[**a**](b)` como `**[a](b)**`, una línea en blanco entre un
  texto y el bloque de código que lleva debajo en una lista, `__a__` como `**a**`, enlaces por referencia escritos en su sitio, `:--` como `---`,
  títulos subrayados con `#`, y párrafos cortados a 80 columnas.

### Al exportar a LaTeX

Los mismos 102 documentos, exportados y compilados, comparando el texto del PDF con el del editor.
Quince no compilaban, faltaban 183 000 letras en los demás y 33 000 caían fuera de la página. Ahora
compilan todos, no falta ninguna y ninguna queda fuera. Pruebas: las `latex…` de `tst_exporters`.

- **Una tabla de más de una página se cortaba, y una ancha se salía por la derecha. (V)** **[CORREGIDO]**
- **Una línea larga de código o una dirección se salía de la página. (V)** **[CORREGIDO]**
- **La numeración volvía a empezar detrás de un bloque de código o de un segundo párrafo. (V)** **[CORREGIDO]**
- **Dos listas abiertas sin un elemento entre ellas no compilan. (V)** **[CORREGIDO]**
- **Cirílico, griego, hebreo, vietnamita o fonética no compilaban. (V)** **[CORREGIDO]**
- **En español, `"a"` salía `.a"`, y `$3.14$`, 3,14. (V)** **[CORREGIDO]** Lo hacían los atajos de babel.
- **`--opcion`, `<<` y las comillas del código salían cambiados. (V)** **[CORREGIDO]**
- **Una imagen con enlace lo perdía, y los enlaces a `#sección` no llevaban a ella. (V)** **[CORREGIDO]**
- **Los marcos (`├──`), las flechas y las letras griegas del código se perdían o no compilaban. (V)** **[CORREGIDO]**

Sin comprobar: el chino con `ctex`, que no está instalado en este equipo (se probó con un sustituto
vacío), y los idiomas distintos del español y el inglés, cuyos paquetes de babel tampoco están.

## Lo que queda abierto

Ninguno cierra el programa ni borra texto en un uso corriente.

- **Una cita que es lo primero de un elemento de lista (`- > a`) se guarda del revés (`> - a`). (V)** **[CORREGIDO]** en la 2.14.0.
  Qt no sabe representarla. El texto es el mismo, pero si la cita empieza por código, este deja
  de serlo, y con código sangrado (`- >     a`) el elemento siguiente se une a él. Poco habitual.
- **La negrita puesta a mano en un encabezado, o en la primera fila de una tabla, no se guarda. (V)** **[PENDIENTE]**
  Ya están en negrita, y nada distingue la del usuario. La que venía en el archivo sí se conserva.
- **Un formato que cambia a mitad de palabra puede perderse en alguna letra. (V)** **[PENDIENTE]**
  Con ciertas combinaciones (negrita y cursiva que se cruzan dentro de una palabra) Markdown no
  tiene cómo escribirlo. Se quita el formato de esas letras; antes aparecían asteriscos en el texto.
- **Al pegar una lista copiada desde la primera línea del documento, se pierden sus viñetas. (V)** **[CORREGIDO]** en la 2.14.0.
  Lo hace Qt al copiar.
- **Una tabla dentro de un elemento de lista sale fuera de la lista al abrir. (V)** **[CORREGIDO]** en la 2.14.0.
  Qt no la anida en el documento.

### Apuntado para la 2.14.1

Vistos en las revisiones de la 2.14.0. Casi todos piden una mezcla poco corriente.

Al editar:

- **Escribir encima de una raya.** Al reabrir, el texto queda en un párrafo sobre ella. **[PENDIENTE]**
- **Insertar una fórmula dentro de un bloque de código.** Se ve dibujada y se guarda como `$…$`. **[PENDIENTE]**
- **`$x$` tecleado como texto y pegado a una fórmula.** Al reabrir, la fórmula es texto. **[PENDIENTE]**
- **Mayús+Intro al principio de un párrafo o de una celda**, e Intro al principio de un código sangrado: la
  línea vacía no se guarda. **[PENDIENTE]**
- **Código sobre un texto con un salto forzado.** El salto pasa a ser un espacio o parte el párrafo. **[PENDIENTE]**
- **Una sublista que se queda sin su elemento** sube de nivel al reabrir, y dos listas numeradas separadas por
  un párrafo que se ha vaciado se unen. **[PENDIENTE]**
- **Un elemento vacío con una raya o un título debajo** pasa a empezar por ellos al reabrir. **[PENDIENTE]**
- **Una etiqueta `<div>` unida a una nota al pie con Retroceso**, o varias líneas pegadas dentro de un bloque de
  HTML: el bloque se parte. **[PENDIENTE]**

Al abrir y guardar:

- **Una cita vacía (`>` sola)** desaparece. **[PENDIENTE]**
- **Dos `$$` en una frase (`Usa $$ y $$ aquí`)** se toman por una fórmula. **[PENDIENTE]**
- **`[[x]]` seguido de un paréntesis con formato o con una dirección** gana una barra, y `[[__i__]](a\. b)` pasa
  a negrita. **[PENDIENTE]**
- **Una lista o un párrafo con una fila de rayas `|-|` debajo**, y una cita con una nota y otra cita con código
  dentro: cambian en el segundo guardado. **[PENDIENTE]**
- **Una tabla o una lista pegada a la primera línea de una nota al pie** se ve en el editor como código, aunque se
  guarda como estaba. **[PENDIENTE]**
- **Un código que solo lleva un BOM (U+FEFF)** se pierde. **[PENDIENTE]**

Tiempos y exportación:

- **Una sola lista de miles de elementos** tarda un tiempo cuadrático, como en la 2.13.1: unas 6000 tareas, 1 s al
  abrir y 2 s al guardar. Es de Qt. **[PENDIENTE]**
- **Abrir y guardar cuesta entre un 10 y un 60 % más que en la 2.13.1** en documentos corrientes (con miles de notas
  al pie, hasta 2,5 veces), y al dejar de teclear en uno grande hay una pausa de 55 a 370 ms. **[PENDIENTE]**
- **En un PDF, la cabecera de una tabla que cruza de hoja** puede salir repetida en el texto copiado. Visto en hojas
  de 90 mm. **[PENDIENTE]**

---

## Método

Auditoría del 2026-07-02 sobre la versión 2.6.0; el 2026-12-28 se repasó cada entrada sobre la
2.13.0 y se corrigió lo que seguía ocurriendo. La de julio fue una revisión sistemática de todo `src/` por subsistemas buscando fallos de segmento, corrupción de datos y
comportamientos extraños de la interfaz, más build y suite completa bajo
ASan+UBSan (64/64 tests verdes, en build normal y con sanitizers: lo de abajo son
huecos que las pruebas no cubrían).

Cada entrada indica cómo se comprobó:

- (V) verificado en ejecución con una sonda real compilada contra Qt 6.8 o el propio código del proyecto.
- (C) confirmado por lectura directa del código citado.
- (P) plausible: derivado del código, sin reproducción ejecutada.

---

## 0. Encontrados el 2026-12-28

Los cinco primeros salieron al repetir la auditoría sobre la 2.13.0. Son de Qt: se reproducen
con Qt 6.8.2 a solas, sin código del proyecto. Los cuatro primeros los causa
`QTextDocument::toMarkdown()`, que no termina bien un bloque cuando el siguiente es una tabla
u otro bloque de código. El quinto ocurre al leer. Los demás aparecieron al arreglarlos, con
las pruebas que guardan y reabren todas las parejas de bloques, los manuales y miles de documentos
al azar (`tst_savefidelity`, `tst_roundtripfuzz`).

- **`mdtable::documentMarkdown` — un bloque de código seguido de una tabla se guarda roto. (V)** **[CORREGIDO]**
  El cierre de la valla cae DENTRO de la tabla: `` ``` ``, `x`, `` ``` `` y luego `|x|y|` se
  guardan como `` ``` ``, `x`, línea vacía, `` |``` `` y ` |x|y|`. Al reabrirlo la tabla ya no
  existe: ella y todo lo que venga detrás son código. Basta con abrir, tocar algo y guardar.
  Con un párrafo entre ambos no pasa.
  *Arreglado el 2026-12-28:* `mdseparator` pone un párrafo con una marca entre los dos antes de
  llamar a Qt y lo quita del Markdown. Prueba: `tst_savefidelity`, que guarda y reabre todas las
  parejas de 27 clases de bloque.

- **`mdtable::documentMarkdown` — una cita seguida de una tabla pierde una columna en cada guardado. (V)** **[CORREGIDO]**
  `> x` y detrás `|x|y|` se guarda con una celda vacía de más en la cabecera (`| |x|y|` sobre
  un separador de dos columnas). Al reabrir y guardar se recorta: `| | |x|`, y al tercer
  guardado los títulos de las columnas han desaparecido.
  *Arreglado el 2026-12-28:* lo mismo, y al abrir se retira el párrafo vacío que Qt mete en la
  primera celda.

- **`mdtable::documentMarkdown` — lo mismo con un bloque de código indentado (4 espacios) seguido de una tabla. (V)** **[CORREGIDO]**
  *Arreglado el 2026-12-28:* lo mismo.

- **`mdtable::documentMarkdown` — dos bloques de código seguidos se funden en uno. (V)** **[CORREGIDO]**
  También con lenguajes distintos: `` ```py `` + `` ```c `` queda como un solo bloque
  `` ```py `` con el código de los dos. No se pierden líneas, pero sí la separación y el
  segundo lenguaje.
  *Arreglado el 2026-12-28:* cada valla lleva su identidad (`FenceIdProperty`), también para
  colorear, copiar, cambiar el lenguaje y exportar a LaTeX.

- **`QTextDocument::setMarkdown` — tras un encabezado dentro de una lista (`- # Título`), el texto que sigue pasa a ser otra lista. (V)** **[CORREGIDO]**
  `- # Lista`, `# A`, `texto a` se guarda con `- texto a`. Poco habitual.
  *Arreglado el 2026-12-28:* `mdnestedheading` aparta el encabezado antes de que lo lea Qt y lo
  repone en su sitio; lo mismo dentro de una cita, donde se perdía la cita.

- **Un documento cuyo texto empieza por `---` perdía el principio al reabrirlo. (V)** **[CORREGIDO]**
  Se tomaba por el front matter. Y una regla `---` al final del archivo desaparecía.

- **Un bloque de código que contiene una valla (de cuatro acentos graves o más) se guardaba roto. (V)** **[CORREGIDO]**
  Qt escribe siempre tres, así que la de dentro cerraba el bloque.

- **Código en línea con acentos graves dentro, mal escrito al guardar. (V)** **[CORREGIDO]**

- **Una línea en blanco más en cada bloque de código por cada guardado. (V)** **[CORREGIDO]**
  Cuando antes, en el documento, había uno indentado con espacios.

- **Un bloque de código como primer contenido de un elemento de lista (`` - ```c ``) salía de la lista. (V)** **[CORREGIDO]**

- **El subrayado (`_x_`) dentro de un encabezado se perdía al guardar. (V)** **[CORREGIDO]**
  Era el que faltaba junto a la negrita, la cursiva y el tachado.

- **Copiar y pegar fórmulas dentro del editor las perdía. (V)** **[CORREGIDO]**
  Una en línea se pegaba como texto en cursiva y una de dos alturas no se pegaba. Lo copiado
  lleva ahora además un formato propio con su TeX, y en otro programa se pega como `$x^2$`.
  Prueba: `tst_mathclipboard`.

- **Un bloque de código vacío, o un elemento de lista vacío, desaparecía al abrir. (V)** **[CORREGIDO]**

- **En una línea de más de 80 caracteres sin espacios se perdía una letra al guardar. (V)** **[CORREGIDO]**
  Una dirección larga o un párrafo en chino: Qt parte la línea ahí y se come el carácter en el
  que corta. También partía donde no hay espacio y al reabrir aparecía uno, a veces dentro del
  código en línea. *Arreglado el 2026-12-28:* `mdwrap`. Prueba: `tst_linewrap`.

- **Un enlace o una imagen con espacios o paréntesis en su dirección se perdía al reabrir. (V)** **[CORREGIDO]**
  `![foto](<mi foto.png>)` se guardaba sin los `<>`, y eso ya no es una imagen. Lo mismo con
  corchetes en el texto del enlace. *Arreglado el 2026-12-28:* `mdlink`. Prueba:
  `tst_linktargets`.

- **Una imagen con cursiva o un salto de línea en su texto alternativo salía repetida. (V)** **[CORREGIDO]**

- **Dos celdas de una tabla se unían si las dos llevaban un `$`, un `^` o un `~`. (V)** **[CORREGIDO]**
  `|5$|6$|` se leía como una fórmula. *Arreglado el 2026-12-28:* `mdtablescan`. Prueba:
  `tst_tablescan`.

- **Negrita y cursiva cruzadas, o pegadas a un espacio, dejaban asteriscos en el texto. (V)** **[CORREGIDO]**
  Y el código en línea dentro de una negrita la perdía. *Arreglado el 2026-12-28:* las marcas las
  escribe `mdemphasis`, no Qt.

- **Lo tecleado que parece Markdown cambiaba al reabrir. (V)** **[CORREGIDO]**
  Una entidad (`&amp;`), `[x](y)`, `<b>`, `x^2-x^2` o un acento grave suelto. Y lo que el autor
  había escapado (`\_`, `\>`, `\|`) perdía la barra. *Arreglado el 2026-12-28:* `mdescape`.

- **Listas de viñetas y numeradas una dentro de otra se guardaban con la sangría mal. (V)** **[CORREGIDO]**
  Al reabrir cambiaban de nivel. También las tareas numeradas y las citas dentro de un elemento.
  *Arreglado el 2026-12-28:* `mdlistprefix`.

- **El código sangrado dentro de una lista o de una cita se estropeaba al guardar. (V)** **[CORREGIDO]**
  Pasaba a ser código en línea, y el elemento siguiente se unía a él; en una cita, texto
  corriente. *Arreglado el 2026-12-28:* ahí se guarda con una valla, que es lo mismo.

- **Con dos líneas en blanco dentro de un elemento de lista, lo de detrás podía salir de la lista. (V)** **[CORREGIDO]**
  Lo causa el lector de Qt (la biblioteca md4c 0.5.2) más o menos una vez de cada 256, según la
  posición en el archivo. *Arreglado el 2026-12-28:* se juntan en una al abrir y al guardar.
  Prueba: `blankLinesInAListItem`.

- **Un `*` en la dirección de un enlace borraba otro del texto. (V)** **[CORREGIDO]**
  En `a*b [x](http://e.com/a*b)`, el lector de Qt los emparejaba.

- **Un enlace con un trozo en negrita se exportaba a LaTeX como varios enlaces. (V)** **[CORREGIDO]**

- **Un título que acaba en `#` escrito a propósito (`\#`) la perdía al reabrirlo. (V)** **[CORREGIDO]**

- **Ctrl+Z nada más abrir un archivo dejaba el documento en blanco. (V)** **[CORREGIDO]**
  Cargar contaba como una edición. Igual al volver de la vista de código.

- **Con un diagrama en pantalla, Ctrl+Z metía líneas en blanco en su código y no deshacía lo escrito. (V)** **[CORREGIDO]**
  Poner la imagen contaba como una edición; al deshacerla se volvía a poner, y así cada vez.
  Ahora va en el mismo paso que lo último que se escribió. Prueba: `undoWithDiagrams`.

## 1. Crashes y cuelgues

- **src/diagram/diagramrenderer.cpp:138 — doble `delete` del `QTemporaryDir` si mmdc muere de forma anómala. (C)** **[CORREGIDO]**
  En `startMermaid`, la lambda `cleanup` (`proc->deleteLater(); delete dir;`) está
  conectada a `errorOccurred` Y a `finished`. Cuando el proceso crashea (mmdc usa
  puppeteer/Chromium, propenso a abortar), Qt emite ambas señales:
  `errorOccurred(Crashed)` y `finished(CrashExit)`. El `deleteLater` duplicado es
  inocuo, pero el `delete dir` se ejecuta dos veces → doble free → corrupción de
  heap / abort del editor. El branch PlantUML no tiene el problema (solo duplica
  `deleteLater`).

- **src/math/texparser.cpp:717 — parseo O(n²) con TeX hostil congela la interfaz. (V, medido)** **[CORREGIDO]**
  Cada comando desconocido con llave (`\a{`) dispara `readGroup` sobre TODO el
  resto de la cadena (con copia) antes de descartar la sonda. Medido:
  6 KB → 4 ms, 24 KB → 53 ms, 96 KB → 1,4 s (cuadrático). El mismo patrón está
  duplicado en `mathlayout.cpp:436`. Agravantes: el diálogo de fórmula re-parsea
  en cada pulsación (`updatePreview` síncrono) y `MathObject::intrinsicSize`/
  `drawObject` re-parsean el TeX completo en cada pase de layout/pintado sin
  caché, así que una fórmula 2D grande pegada por el usuario congela el editor en
  cada repintado.
  *Hoy:* 93 KB en 32 ms.

- **`DiagramRenderer::startPlantUml` y `startMermaid` — sin timeout ni kill para los procesos de render. (C)** **[CORREGIDO]**
  Si mmdc/plantuml se cuelga, ni `finished` ni `errorOccurred` llegan: el proceso
  queda vivo indefinidamente y la clave nunca sale de `m_inFlight`, así que ese
  diagrama no vuelve a renderizarse en toda la sesión.
  *Arreglado el 2026-12-28:* a los 60 s se mata el proceso, se avisa y se puede volver a
  intentar. Prueba: `hungToolIsStopped`.

- **constructor de `MainWindow` y `applyZoom` — zoom y lineSpacing leídos de QSettings sin validar rango. (V)** **[CORREGIDO]**
  `zoomLevel` corrupto o editado a mano (p. ej. 10^9) produce
  `setPointSizeF(~1e9)` en editor, menús y barra; `updateToolBarIcons` desborda
  `int` calculando el tamaño de icono. La app queda inutilizable sin Ctrl+0
  alcanzable. `applyZoom` solo acota el límite inferior. `lineSpacing` 0 o
  negativo colapsa todas las líneas.
  *Arreglado el 2026-12-28:* `AppSettings` acota lo que lee, y `applyZoom` también por arriba.
  Prueba: `absurdSizesAreNotUsed`.

---

## 2. Pérdida / corrupción de datos — guardado y disco

- **src/io/documentio.cpp:142 — `write()` ignora los errores de escritura. (C)** **[CORREGIDO]**
  Nunca comprueba el estado de `QTextStream`/`QFile` tras el volcado y devuelve
  `true`. Además abre con `WriteOnly` (trunca el original in situ, sin
  temporal+rename). Con disco lleno: archivo truncado en disco, línea base
  actualizada, `isModified()` a false, barra diciendo «Guardado», y el usuario
  cierra sin aviso. Pérdida silenciosa e irreversible.

- **src/app/mainwindow.cpp:332 — los cambios externos en disco de pestañas en segundo plano se descartan para siempre. (C)** **[CORREGIDO]**
  La lambda de `diskExternalChange` solo reenvía si `stack == m_stack`. El
  DiskWatcher emite una sola vez (la instantánea queda actualizada) y nada
  re-comprueba al activar la pestaña: el usuario edita y guarda machacando la
  versión externa sin ningún diálogo de conflicto. Igual con `diskVanished`.
  *Hoy:* Se vuelve a mirar el disco al activar la pestaña.

- **src/io/diskwatcher.cpp:58 — evento descartado durante la suspensión, sin re-añadir el path. (P)** **[CORREGIDO]**
  Con el diálogo de conflicto abierto, un guardado externo con
  temporal+rename hace que `QFileSystemWatcher` pierda el path; `checkChange`
  retorna en el guard de `m_suspended` antes del re-add. Al cerrar el diálogo
  nadie re-vigila: los cambios externos posteriores pasan inadvertidos.

- **`DiskWatcher::checkChange` — tras `vanished()` el archivo no se vuelve a vigilar si reaparece. (V)** **[CORREGIDO]**
  Borrado/renombrado externo (p. ej. git al cambiar de rama) → si el archivo se
  recrea, no hay path vigilado ni timer: Guardar sobrescribe la versión nueva del
  disco sin preguntar.
  *Arreglado el 2026-12-28:* mientras falta se mira cada segundo si ha vuelto. Además, «Guardar»
  comprueba el disco en ese momento y pregunta si otro programa ha escrito en el archivo.
  Pruebas: `recreatedFileIsWatchedAgain` y `savingAsksBeforeOverwritingAnotherProgram`.

- **src/io/recoverymanager.cpp:37 — una segunda instancia se ofrece a «recuperar» y borra los borradores vivos de la primera. (P)** **[CORREGIDO]**
  `leftoverDrafts()` no distingue borradores de una instancia en ejecución.
  La instancia B los enumera como huérfanos y, elija lo que elija el usuario,
  `startSession` los borra del disco: la red de seguridad de la instancia A
  desaparece.
  *Hoy:* Con la coordinación entre instancias (`otherInstancesAlive`).

- **src/io/recoverymanager.cpp:130 — `writeFile()` devuelve `true` incondicionalmente y reescribe el borrador in situ. (C)** **[CORREGIDO]**
  Disco lleno o apagón a mitad de la reescritura de 5 s → borrador truncado o
  vacío, pero la meta se escribe igual y `hasDraft()` sigue cierto: tras el
  cierre anómalo la «recuperación» ofrece un documento vacío/parcial.

- **`FileController::saveAs` y `ExportController::promptSavePath` — añadir la extensión tras el diálogo esquiva la confirmación de sobrescritura. (C)** **[CORREGIDO]**
  «Guardar como» con «informe» (sin extensión): el diálogo confirma sobre
  «informe», el código añade «.md» y sobrescribe «informe.md» existente sin
  preguntar. Lo mismo en las exportaciones vía
  `ExportController::promptSavePath` (exportcontroller.cpp:109).
  *Arreglado el 2026-12-28:* `mdsavepath::withExtension` pregunta por el nombre completo si ya
  existe. Prueba: `missingExtensionAsksBeforeReplacing`.

- **src/io/documentio.cpp:116 — UTF-8 forzado sin detectar fallos de decodificación. (C)** **[CORREGIDO]**
  Un .md en Latin-1/CP1252 se carga con U+FFFD sin aviso; un guardado posterior
  consolida el mojibake destruyendo los bytes originales.
  *Hoy:* Después de julio: lo que no es UTF-8 no se carga sin más y se ofrece convertirlo
  (`LegacyEncodingDialog`).

- **src/app/mainwindow.cpp:830 — cerrar con «Descartar» no borra el borrador de recuperación. (C)** **[CORREGIDO]**
  `closeTab` (y el bucle de `setLanguage`) hace `removeTab` + `deleteLater` sin
  `clearDraft()`: en un arranque posterior se ofrece «recuperar» contenido que el
  usuario descartó explícitamente en una sesión limpia.

## 3. Pérdida / corrupción de datos — round-trip Markdown

- **src/editor/blockconstructs.cpp:136 — alternar cita destruye las fórmulas TeX de la selección. (V)** **[CORREGIDO]**
  `selectionToMarkdown()` usa `tmp.toMarkdown()` crudo en vez de la ruta
  canónica: los runs de fórmula se aplanan a glifos («Antes $E=mc^2$ después» →
  `> Antes *E=mc2* después`) y el TeX se pierde definitivamente. También pierde
  alineación de tablas y el des-escape de code spans del texto citado.

- **src/math/formulacontroller.cpp:181 — off-by-one en `fmtAt` rompe toda la protección de teclado de las fórmulas. (V)** **[CORREGIDO]**
  `QTextCursor::charFormat()` devuelve el formato del carácter en p−1, no en p,
  así que toda la lógica de bordes está corrida una posición. Efectos
  verificados: no se puede teclear justo después de una fórmula inline (la tecla
  se traga); Delete en el borde izquierdo borra solo el primer carácter y al
  guardar la fórmula «resucita» completa (edición deshecha en silencio); Delete
  dentro borra media fórmula más el carácter siguiente; teclear dentro parte el
  grupo en dos y al guardar la fórmula se duplica (`$x^2$z$x^2$`).

- **src/math/formulacontroller.cpp:277 — el mismo off-by-one en `editFormulaAt` desplaza el rango a sustituir. (V)** **[CORREGIDO]**
  La edición por doble clic deja el primer carácter viejo huérfano (con su
  `MathTex` → fórmula duplicada al guardar) y se come el carácter siguiente a la
  fórmula; en el borde izquierdo no detecta nada y el diálogo no se abre.

- **`mdmath::renderMathInDocument` — `renderMathInDocument` secuestra code spans legítimos con forma `$...$`. (V)** **[CORREGIDO]**
  El Markdown ``Usa `$x^2$` para formulas`` (código documentando sintaxis TeX)
  se convierte en fórmula: al guardar, los backticks desaparecen del archivo.
  Solo se comprueba fontFixedPitch + forma `$...$`; no se distinguen los spans
  creados por `protectMath` del código genuino del usuario.
  *Arreglado el 2026-12-28:* los tramos que crea `protectMath` llevan una marca dentro; el
  código del usuario no la tiene y se queda como código.

- **`mdmath::replaceMathWithSentinels` — dos fórmulas idénticas adyacentes se fusionan y al guardar se emite una sola. (V)** **[CORREGIDO]**
  Insertar → Fórmula dos veces seguidas sin mover el cursor: en pantalla hay dos,
  `replaceMathWithSentinels` produce una sola entrada; al reabrir se ha perdido
  una.
  *Arreglado el 2026-12-28:* cada fórmula insertada lleva su identidad (`MathIdProperty`).

- **src/math/mathblocks.cpp:68 — `inlineCodeRanges` no avanza `i` tras encontrar un cierre: rangos fantasma. (V)** **[CORREGIDO]**
  Falta `i = j` tras `ranges.append(...)`. Con `` `a` $x_1$ `b` `` el re-escaneo
  empareja el cierre de `a` con la apertura de `b` y el `$x_1$` intermedio queda
  cubierto por un rango fantasma: no se protege ni se renderiza, y sus `_`/`*`
  quedan expuestos al re-parseo de `setMarkdown`.

- **src/math/mathblocks.cpp:223 — `$$$$` (o `$$` sin cierre en su línea) engulle los párrafos siguientes. (V)** **[CORREGIDO]**
  `matchAt` lo rechaza como fórmula vacía pero el fallback multilínea lo re-trata
  como apertura: `$$$$\nhola mundo\n$$x$$` produce una pseudo-fórmula que
  contiene la prosa y hace desaparecer la fórmula real.

- **`mdsupsub`, render de sup/sub — sup/sub anidados corrompen texto adyacente y dejan tofu PUA visible. (V)** **[CORREGIDO]**
  Con `antes ~x^2^~ despues`: los reemplazos anidados usan longitudes desfasadas;
  resultado verificado: el editor muestra sentinelas PUA sin resolver y al
  guardar se ha comido « d» de « despues». Pérdida permanente al cargar.
  *Arreglado el 2026-12-28:* se reconocen en una sola pasada: manda el de fuera y lo de dentro
  es texto.

- **src/markdown/tableedit.cpp:96 — `injectAlignments()` no distingue los fences: reescribe código y desincroniza alineaciones. (V)** **[CORREGIDO]**
  Un ejemplo de tabla Markdown dentro de un bloque de código consume la entrada
  de alineación de la tabla real: el contenido del bloque de código se modifica
  en silencio en cada guardado y la tabla real pierde su alineación. Con varias
  tablas, las alineaciones se corren a las tablas equivocadas.
  *Hoy:* No confundir con el bloque de código pegado a una tabla (sección 0).

- **src/markdown/codespanfix.cpp:50 — falta el backtick en la lista de escapes: una barra se acumula en cada guardado. (V)** **[CORREGIDO]**
  Qt también escapa `` ` `` dentro de spans multi-backtick; `unescapeContent`
  («\\&<*[!») no lo revierte. Verificado en 3 ciclos: ``` ``a`b`` ``` →
  ``` ``a\`b`` ``` → ``` ``a\\`b`` ``` — corrupción acumulativa.

- **src/markdown/codespanfix.cpp:136 — una línea de párrafo que empieza por ≥3 backticks se toma por apertura de fence y desactiva el des-escape para el resto del documento. (V)** **[CORREGIDO]**
  Tras ese punto, todos los code spans acumulan escapes en cada guardado
  (`` `c*d` `` → `` `c\*d` `` → `` `c\\\*d` ``…).

- **src/markdown/codespanfix.cpp:142 — los bloques de código indentados (4 espacios) no se saltan: se les borra la barra invertida en el primer guardado. (V)** **[CORREGIDO]**

- **src/markdown/codespanfix.cpp:24 — los fences dentro de citas (`> ```) no se reconocen: su contenido verbatim se des-escapa. (V)** **[CORREGIDO]**

- **src/markdown/markdowntidy.cpp:61 — tidy cierra un fence con cualquier línea de fence del mismo carácter, sin comparar longitudes. (V)** **[CORREGIDO]**
  CommonMark exige cierre con run ≥ apertura. Un fence de 4 backticks que embebe
  un ejemplo de 3 se cierra antes de tiempo y Limpiar Markdown reescribe el
  contenido del código (viñetas, espacios finales).

- **src/editor/insertcontroller.cpp:299 — Insertar → Tabla con el cursor dentro de una celda crea una tabla anidada que corrompe ambas al guardar. (V)** **[CORREGIDO]**
  La acción no está deshabilitada dentro de tablas. `toMarkdown()` emite Markdown
  malformado para las dos y tras guardar+recargar quedan destruidas.

- **`TableController::sortByColumn` — ordenar por columna corrompe tablas con celdas fusionadas. (V)** **[CORREGIDO]**
  Con celdas con span (pegadas como HTML rico), `cellAt(r,c)` devuelve la misma
  celda para todas las coordenadas cubiertas (verificado): la instantánea captura
  duplicados y la reescritura machaca la misma celda física con contenidos de
  filas distintas.
  *Arreglado el 2026-12-28:* las celdas combinadas se dividen antes de reordenar; lo que
  abarcaba varias filas se repite en cada una. Prueba: `mergedCellsKeepTheirContent`.

- **src/widgets/findreplacebar.cpp:275 — Reemplazar (y Reemplazar todo) edita dentro de fórmulas atómicas y el cambio se revierte en silencio al guardar. (C)** **[CORREGIDO]**
  No hay guarda `IsMathProperty` (la protección solo existe en el filtro de
  teclado). El texto insertado hereda las propiedades math y la serialización
  reinyecta el TeX original: en pantalla «y²», en el archivo `$x^2$`.

- **src/view/splitviewcontroller.cpp:140 — ediciones del panel de fuente hechas sin foco en él se pierden. (C)** **[CORREGIDO]**
  Reemplazar-todo desde la barra de búsqueda apuntando al fuente marca
  `m_sourceDirty` pero no arranca el timer (guard `hasFocus()`); la siguiente
  sincronización WYSIWYG→fuente hace `setPlainText` y pone `m_sourceDirty=false`:
  los reemplazos desaparecen.
  *Hoy:* Después de julio; lo vigila `replacingReachesTheOtherPanel`.

- **src/view/splitviewcontroller.cpp:65 — la sincronización pendiente se descarta (no se repone) si el foco saltó al fuente. (C)** **[CORREGIDO]**
  El fuente queda desactualizado sin marca alguna; la siguiente edición del
  fuente comete el texto viejo y revierte los cambios hechos en el WYSIWYG.
  *Hoy:* `flushPendingSync` vacía lo pendiente al cambiar el foco, venga de donde venga.

- **`mdoutline::scanHeadings` y `sectionMoveRequested` en `MainWindow` — arrastrar en el esquema puede mover la sección equivocada, sin deshacer posible. (V)** **[CORREGIDO]**
  `scanHeadings` solo ve encabezados ATX a columna 0, pero el árbol cuenta
  también `- # Título` (válido en CommonMark, verificado que Qt lo produce): los
  ordinales se desalinean y `moveSection` opera sobre otro encabezado. El drop
  usa `setBodyMarkdown`, que limpia la pila de deshacer.
  *Arreglado el 2026-12-28:* la línea de cada encabezado se busca con una marca puesta en el
  documento (`mdoutline::headingLines`), y los de dentro de una lista o una cita no son
  secciones. Mover una sección (y *Limpiar Markdown*) se deshace con un Ctrl+Z, y abrir un
  archivo ya no es algo que se pueda deshacer. Pruebas: `headingsInsideOtherBlocksDoNotMove`,
  `movedSectionCanBeUndone` y `undoAfterOpeningKeepsTheDocument`.

- **src/export/exportcontroller.cpp:314 — el clon de exportación pierde la `baseUrl`: las imágenes relativas desaparecen de PDF, imprimir y vista previa. (V)** **[CORREGIDO]**
  `QTextDocument::clone` no copia la baseUrl (verificado en Qt 6.8.2) y limpia la
  caché de recursos. Afecta justo a las imágenes que crea el propio pegado
  (PNG con ruta relativa). También `exportOdf` declara `needsBaseUrl=false`
  (exportcontroller.cpp:346) y el .odt sale sin esas imágenes (DOCX/EPUB sí las
  llevan).

- **`mathblocks`, `supsub` y `footnotes` — colisiones de sentinelas PUA. (V, probabilidad baja)** **[CORREGIDO]**
  Texto del usuario que contenga literalmente U+F8FE/U+F8FF (math),
  U+F8F0–U+F8F3 (sup/sub), U+F8FD (salto en math multilínea) o U+F8FB (dos
  puntos de nota al pie) se transforma o sustituye por contenido interno al
  cargar/guardar. Además el índice de sentinela usa `toInt` sin comprobar `ok`:
  un índice enorme desborda a 0 y sustituye por la entrada 0 de la tabla.
  *Arreglado el 2026-12-28:* las marcas son ahora «no caracteres» de Unicode (U+FDD2–U+FDEF),
  reunidas en `sentinels.h`: ningún texto los usa, a diferencia de los de uso privado, que
  tienen algunas fuentes de iconos.

## 4. Interfaz — estado inconsistente entre pestañas

- **src/app/mainwindow.cpp:625 — el estado habilitado de las acciones WYSIWYG se filtra entre pestañas con modos de vista distintos. (C)** **[CORREGIDO]**
  Pestaña A en modo fuente (acciones deshabilitadas) → cambiar a pestaña B
  (WYSIWYG): `toggleSourceMode(false)` retorna temprano y nadie re-habilita.
  Enlace, Cita, H1–H6, listas, todo el menú Insertar y sus atajos quedan grises
  hasta alternar el modo fuente a mano. En el sentido inverso quedan habilitadas
  y, p. ej., Ctrl+B edita el documento WYSIWYG oculto; si el fuente está sucio,
  esa edición se descarta en el siguiente commit.

- **src/app/mainwindowmenus.cpp:934 — el interruptor del corrector y el idioma solo se aplican a la pestaña activa. (C)** **[CORREGIDO]**
  Cada EditorStack tiene su SpellController y `setActiveStack` no re-sincroniza:
  desactivar «Corrección ortográfica» deja a las demás pestañas subrayando (y
  ofreciendo sugerencias) el resto de la sesión.

- **src/app/mainwindow.cpp:827 — cerrar la última pestaña en modo fuente deja visible (y resucitable) el documento cerrado. (C)** **[CORREGIDO]**
  La rama de última pestaña solo hace `documentIo()->reset()`: ni sale del modo
  fuente ni refresca el panel. Si el usuario edita ese texto huérfano, el commit
  re-renderiza el documento supuestamente cerrado dentro del nuevo.

- **`InsertController::insertSymbol` — el SymbolPicker no modal sigue insertando en la pestaña de origen aunque esté oculta. (V)** **[CORREGIDO]**
  Cambiar de pestaña o de modo de vista con el diálogo abierto: los símbolos van
  al documento invisible (y en modo fuente se pierden en el siguiente commit).
  *Arreglado el 2026-12-28:* hay uno por ventana y escribe en el editor que se esté viendo.
  Pruebas: `symbolsGoToTheVisibleTab` y `symbolsGoToTheSourcePanel`.

- **`MainWindow::setLanguage` — cancelar el aviso de cambios al cambiar de idioma deja la marca del menú en el idioma no aplicado. (C)** **[CORREGIDO]**
  *Arreglado el 2026-12-28:* la marca vuelve al idioma vigente. Prueba:
  `cancelledLanguageChangeKeepsTheMark`.

## 5. Interfaz — otros fallos

- **`DiagramController::refresh` — con dos diagramas y la herramienta ausente, el aviso se inserta DENTRO del segundo fence. (V)** **[CORREGIDO]**
  `refresh()` itera con números de bloque capturados antes de editar: cada
  inserción corre la numeración y el segundo placeholder cae en medio del código
  del diagrama; `removeOrphanPreviews` lo detecta como huérfano en el siguiente
  refresh y el ciclo repite con parpadeo.
  *Arreglado el 2026-12-28:* los avisos se ponen de abajo arriba, contando los bloques en ese
  momento. Prueba: `missingToolNoticeStaysOutOfTheCode`.

- **`DiagramController::onRendered` — con dos diagramas idénticos, solo el primero recibe la imagen. (V)** **[CORREGIDO]**
  `onRendered` hace `return` tras la primera región cuya fuente coincide; la
  segunda copia se queda sin preview permanentemente.
  *Arreglado el 2026-12-28:* la imagen se pone bajo todos los que tienen esa fuente. Prueba:
  `equalDiagramsAllGetTheImage`.

- **src/editor/insertcontroller.cpp:335 — insertar nota al pie con selección activa aplica el superíndice al texto equivocado. (V)** **[CORREGIDO]**
  `refStart` toma el fin de la selección pero la referencia se inserta en el
  inicio: el formato (y el clic-para-saltar) cae sobre los caracteres siguientes
  y la referencia queda sin formato.

- **src/editor/formatcontroller.cpp:72 — H1–H6 con selección multibloque: headingLevel en todos, tamaño/negrita solo en el bloque del cursor. (V)** **[CORREGIDO]**
  Los demás se ven como texto normal hasta recargar (al guardar sí serializan
  como `# …`).

- **src/editor/editorstack.cpp:361 — Tab no avanza nunca en tablas con celdas fusionadas. (V sobre cellAt)** **[CORREGIDO]**
  Con colspan (pegado de HTML), `cellAt(index/cols, index%cols)` devuelve la
  misma celda y cada Tab la reselecciona para siempre.

- **src/widgets/findreplacebar.cpp:184 — buscar un término inexistente mueve el cursor al inicio del documento. (C)** **[CORREGIDO]**
  `findWithWrap` hace `setTextCursor(Start)` incondicionalmente antes del
  segundo intento: posición y selección del usuario perdidas aunque no haya
  resultado.

- **`FileController::newFromTemplate` — abrir archivo/plantilla sale del modo fuente ANTES de `maybeSave`: cancelar deja al usuario expulsado de su vista. (C)** **[CORREGIDO]**
  *Arreglado el 2026-12-28:* al crear desde plantilla también se pregunta primero. Prueba:
  `cancelledTemplateKeepsTheView`.

- **`MainWindow::onDiskExternalChange` — un aviso de cambio en disco puede apilarse sobre el diálogo de «¿guardar cambios?» y cambiar el documento por debajo. (P)** **[CORREGIDO]**
  *Arreglado el 2026-12-28:* con un diálogo abierto se deja para después. Prueba:
  `diskChangeWaitsForTheDialog`.

- **src/app/mainwindow.cpp:809 — si abrir falla, queda una pestaña vacía huérfana (se crea antes de intentar la carga). (C)** **[CORREGIDO]**

- **`makeMatrix` (`mathlayout`) — matrices anidadas del mismo entorno se renderizan como basura. (C)** **[CORREGIDO]**
  `makeMatrix` corta en el PRIMER `\end{env}` sin contar anidamiento, y el split
  por `&`/`\\` ignora llaves (`\text{a & b}` se parte por dentro).
  *Arreglado el 2026-12-28:* se cuentan los entornos y las llaves, también para `&` y `\\`.
  Prueba: `nestedMatrices`.

- **`ThemeController::recolorLinks` — `recolorLinks` añade una entrada espuria a la pila de deshacer en cada retarget/cambio de tema. (V)** **[CORREGIDO]**
  El primer Ctrl+Z tras activar una pestaña deshace el recoloreado, no la última
  edición.
  *Arreglado el 2026-12-28:* el color de los enlaces lo pinta el resaltador, sin tocar el
  documento. Al exportar llevan un color que se lee en papel, sea cual sea el tema. Pruebas:
  `themeChangeIsNotAnUndoStep` y `linksAreReadableOnPaper`.

- **`EditorStack::updateCodeBlockOverlay` — el overlay de bloque de código solo se invalida con scroll, no al cambiar el texto. (V)** **[CORREGIDO]**
  Si el documento cambia sin scroll (preview de diagrama, commit del split), los
  números de bloque se corren y «Copiar»/«Lenguaje» actúan sobre otro bloque.
  *Arreglado el 2026-12-28:* se oculta con cualquier cambio del texto. Prueba:
  `codeOverlayHidesWhenTheTextChanges`.

## 6. Menores

- **`mdmath::renderTexAsRuns` y `mdspell::tokenize` — pares subrogados UTF-16 partidos.** **[CORREGIDO]** En fórmulas, `x^😀` produce subrogados sueltos (UTF-16 inválido en el documento, tofu en 2D); en el corrector, una letra astral parte la palabra en dos tokens que se subrayan como erratas falsas.
  *Arreglado el 2026-12-28:* se leen caracteres enteros; las palabras con letras matemáticas no
  se corrigen. Pruebas: `charactersOutsideTheBasicPlane` y `lettersOutsideTheBasicPlane`.
- **src/markdown/docstats.cpp:22 — el contador de caracteres cuenta unidades UTF-16.** **[CORREGIDO]** Un emoji cuenta como 2 caracteres en la barra de estado y estadísticas.
- **`mdadmonition::unescapeMarkers` — un `> \[!NOTE]` escapado a propósito se convierte en admonición activa en el round-trip.** **[CORREGIDO]** El escape del usuario se elimina permanentemente.
  *Arreglado el 2026-12-28:* `mdescape` recuerda qué marcadores venían escapados.
- **src/editor/listcontinuation.cpp:30 — `toInt()` sin comprobar desbordamiento.** **[CORREGIDO]** Un ítem `99999999999.` continúa la lista con «1.».
- **`FocusEditor::paintEvent` — `paintEvent` recorre TODOS los bloques restantes si no hay citas tras el viewport.** **[CORREGIDO]** El chequeo de parada solo se ejecuta en bloques de cita: coste O(documento) por repintado al teclear en documentos muy grandes.
  *Arreglado el 2026-12-28:* para en el primer bloque que queda por debajo de lo visible, sea o
  no una cita.
- **`ExportController::exportPdf` — `writeUtf8File` no comprueba el resultado.** **[CORREGIDO]** Disco lleno → export truncado con mensaje de éxito. Igual en PDF/imprimir (exportcontroller.cpp:316): si `QPainter::begin` falla no se escribe nada pero se anuncia «Exportado a PDF».
  *Arreglado el 2026-12-28:* el PDF se comprueba al terminar (`mdexport::isCompletePdf`): si
  está cortado, sale el error. Prueba: `truncatedPdfIsNoticed`.
- **src/export/exporters.cpp:223 — `\href{...}` y `\includegraphics{...}` con URL/ruta sin escapar.** **[CORREGIDO]** Un `%` (URLs codificadas, muy habitual) rompe el .tex; un destino malicioso puede inyectar comandos LaTeX.
- **`encodingFromName` (`spellchecker`) — `encodingFromName` solo distingue Latin1 y UTF-8.** **[CORREGIDO]** Diccionarios en ISO8859-2/KOI8-R/CP1251 producen erratas falsas y sugerencias mojibake; «ISO8859-15» cae en Latin1 por el `contains("8859-1")`.
  *Arreglado el 2026-12-28:* `mdlegacy::alphabet` da los caracteres de cualquier codificación de
  un byte; con una desconocida no se subraya nada. Prueba: `dictionariesInOldEncodings`.
