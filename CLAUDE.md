# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Qué es

Editor/visor **WYSIWYG** de Markdown en **Qt6 + C++17**. Por defecto se edita sobre
el texto ya renderizado, sin ver la sintaxis; pero el código Markdown es visible
opcionalmente (vista de fuente a pantalla completa o vista dividida con render y
código en paralelo, ver «Modo fuente y vista dividida» abajo). Al guardar se
serializa con `QTextDocument::toMarkdown()` (con retoques para tablas, fórmulas y
notas al pie, ver abajo). La interfaz y todos los textos están en español (idioma
de origen) con traducciones a 9 idiomas más.

## Comandos

**Dependencias de compilación.** Qt6 (≥6.5) con sus cabeceras de desarrollo **y las
privadas**: la exportación ODF usa el QZip privado de Qt vía el target CMake
`Qt6::GuiPrivate`, que necesita las cabeceras privadas (`qzipwriter_p.h`, etc.). En
Debian/Ubuntu vienen en un paquete aparte de `qt6-base-dev`:

```bash
sudo apt-get install qt6-base-dev qt6-base-private-dev cmake g++
```

Sin `qt6-base-private-dev`, CMake falla en la configuración con «Imported target
"Qt6::GuiPrivate" includes non-existent path .../QtGui/<versión>» (el target existe
pero apunta a cabeceras que no están instaladas).

**Opcional:** el corrector ortográfico necesita **Hunspell** (`sudo apt-get
install libhunspell-dev`); sin él, el resto compila igual y el corrector queda
inactivo. Se enlaza estático por defecto (ver «Empaquetado»). Los diccionarios en
Linux son del sistema (`hunspell-es`, `hunspell-en-us`…).

```bash
# Compilar (configura + build en build/)
cmake -S . -B build && cmake --build build
./build.sh                 # equivalente; ./build.sh -x ejemplo.md compila y ejecuta

# Ejecutar
./build/md-editor [archivo.md]

# Tests (Qt Test, headless por CMake con QT_QPA_PLATFORM=offscreen)
ctest --test-dir build --output-on-failure
ctest --test-dir build -R tst_outline        # un solo test por nombre
./build/tst_outline                            # ejecutable de test directo

# Robustez (lo corre CI; en local, build aparte):
#   Sanitizers (ASan+UBSan): aborta ante errores de memoria / UB
cmake -S . -B build-san -DENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build-san
ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build-san --output-on-failure
#   clang-tidy (config en .clang-tidy; CI falla ante cualquier aviso)
clang-tidy -p build src/*.cpp

# Instalar (compila y copia a $PREFIX el binario + .desktop + iconos hicolor
# PNG/SVG en Linux; sudo solo si $PREFIX no es escribible). Ayuda: ./install.sh -h
sudo ./install.sh                              # build normal -> /usr/local
sudo ./install.sh --minimize                   # (-m) build de tamaño mínimo (build-min/)
PREFIX="$HOME/.local" ./install.sh             # de usuario, sin sudo
```

Tras tocar el código siempre `cmake --build build && ctest --test-dir build`. El
binario instalado (`/usr/local/bin/md-editor`) **no** se actualiza al recompilar
`build/`: hay que reinstalar para probar cambios en el ejecutable real del usuario.

## Arquitectura

Toda la lógica vive en una **biblioteca estática `md-editor-core`** que enlazan
tanto el ejecutable (`main.cpp`, solo arranque + i18n) como las pruebas. Añadir un
`.cpp/.h` nuevo = colocarlo en el subdirectorio de `src/` que le corresponda por
componente (ver abajo) y añadirlo a la lista de `md-editor-core` en `CMakeLists.txt`
(y, si trae lógica pura, su `tst_*` a la lista de tests del mismo archivo). Todos
los subdirectorios de `src/` están en `target_include_directories(... PUBLIC)`, así
que los `#include "foo.h"` no llevan prefijo de carpeta.

**Distribución de `src/` por componente** (el código no es plano; cada fichero vive
en su carpeta):

- `app/` — el *shell* de ventana: `MainWindow` y sus 5 unidades de traducción
  (`mainwindow`/`menus`/`input`/`zoom`/`session`), `main`, `appsettings`
  (persistencia), `chromezoom`, `langtag` (normalización de códigos de idioma).
- `editor/` — núcleo de edición: `EditorStack`, `FocusEditor`, `docclipboard` (`mdclip`: todo lo que se
  copia y se pega en el editor visual), los controladores de
  formato/inserción/tabla y los gestos puros (`autopair`, `listcontinuation`,
  `blockconstructs`, `typewriter`).
- `view/` — apariencia y modos de vista: `SplitViewController`,
  `DistractionFreeController`, `ThemeController`, `themespec`/`mdtheme`.
- `io/` — E/S y persistencia en disco: `docformat` (catálogo de formatos),
  `literaltext` (texto sin pérdidas), `DocumentIo`, `FileController`,
  `DiskWatcher`, `RecoveryManager`, `RecentFilesManager`, `savepath` (la extensión que falta
  al guardar, con su pregunta).
- `markdown/` — lógica Markdown pura compartida: `markdownrender` (pipeline de
  carga), `tableedit` (serialización canónica), y las extensiones ligeras
  (`footnotes`, `tasklist`, `shortcodes`, `admonitions`, `texttransform`,
  `markdowntidy`, `charformatfix`, `urldetect`, `richpaste`, `doctemplates`, `docstats`,
  `symbolcatalog`, `snippets`), y lo que rodea los fallos de Qt al guardar (`sentinels`,
  `fencescan`, `quotes`, `codeblock`, `codespanfix`, `blockseparators`, `nestedheadings`, `literalescapes`,
  `emphasis`, `rawhtml`, `hardbreaks`, `signs.h`, `linewrap`, `listprefix`, `linktargets`, `tablescan`, `htmlanchors`; ver «Rodeos al lector y al escritor de Qt»).
- `highlight/` — resaltado: `CodeBlockHighlighter`, `languageregistry`.
- `math/` — motor TeX (`mathblocks`/`texparser`/`mathlayout`/`mathobject`) +
  `FormulaController`.
- `diagram/` — Mermaid/PlantUML: `diagram`, `diagramdoc`, `DiagramRenderer`,
  `DiagramController`.
- `spell/` — corrector: `spellscan`, `SpellChecker`, `SpellController`.
- `export/` — `ExportController` (la orquestación con diálogos) y el namespace
  `mdexport`, cuya **API entera vive en `exporters.h`** pero está repartida en una
  unidad de traducción por formato, igual que `MainWindow`: `exporters.cpp` (lo
  común: catálogo de idiomas, front matter, `cloneForExport`, paginación del PDF),
  `exportlatex` (con el texto en `latextext`), `exportdocx`, `exportepub`, `exporthtml`, `exportodf`. Lo que
  comparten entre sí va en `exportutil.h`, cabecera **interna** que los
  consumidores no incluyen: `xmlEsc`, `localFileFor` y `imageData`, que es el único
  sitio donde se resuelve una imagen del documento a bytes (con la regla de
  conservar los originales o rasterizar a PNG, que antes estaba copiada en los
  cuatro formatos).
- `widgets/` — diálogos y widgets sueltos (`FindReplaceBar`, `GoToHeadingDialog`,
  `HelpDialog`, `SymbolPicker`, `SnippetsDialog`, `OutlinePanel`) + `formaticons`.
  Los dos diálogos de filtro rápido (la paleta de comandos y el salto a
  encabezado) comparten `FilterListDialog`, que pone el armazón «campo de filtro
  sobre lista» y **el comportamiento de teclado**: las flechas y AvPág/RePág mueven
  la selección sin sacar el foco del filtro. Esa parte estaba duplicada literalmente
  en ambos; la derivada solo llena la lista y responde a `filterChanged`.

`src/` conserva además `resources.qrc`, `icons/` y `help/` (recursos Qt, fuera de
las carpetas de código). El código está documentado con Doxygen (`Doxyfile` en la
raíz; `doxygen Doxyfile` → `docs/doxygen/html`).

**Edición por pestañas (`EditorStack`).** Cada documento abierto vive en un
`EditorStack` (un `QWidget`, una pestaña) que **posee** el editor WYSIWYG/fuente y
los ~14 colaboradores ligados a ESE documento (E/S, corrector, diagramas,
vista dividida, formato, tablas, fórmulas, inserción, exportación, autoguardado,
archivo, vigilancia de disco). `MainWindow` es el *shell*: un `QTabWidget` de
`EditorStack` más lo que es de ventana (menús, barra de formato, zoom, tema, panel de
esquema, barra de búsqueda, estado, modo sin distracciones, sesión). `m_stack`
apunta al documento **activo**; `setActiveStack()` re-vincula al activo la barra de
búsqueda, el esquema, el estado de las acciones, el título y el modo de vista al
cambiar de pestaña. Las acciones de menú/barra son **únicas** y compartidas: sus
*triggers* despachan a `m_stack` (el activo) con lambdas; su estado lo refresca el
documento activo (`configureStack()` les entrega las acciones a cada pestaña). El
esquema y la barra de búsqueda son de la ventana (compartidos): solo el documento
activo los alimenta. El modo sin distracciones se **traslada** a la pestaña activa
al cambiar de documento (`DistractionFreeController::retarget`), sin salir del modo.
El **control del tema** (`ThemeController`) es igualmente único de la ventana —la
paleta y el tinte cálido nocturno son globales de la aplicación—: `setActiveStack()`
lo reapunta al editor/resaltador activo (`ThemeController::retarget`) para recolorear
sus enlaces y fijar su resaltado, y un único `QTimer` lleva el tinte. Tenerlo por
pestaña era un error: varios temporizadores escribían la paleta global con estado
desfasado y el tinte parecía activarse/desactivarse solo.
El borrador de autoguardado/recuperación es **por pestaña**: cada `RecoveryManager`
usa un slot único (`recovery-draft-<uuid>.md`), así que un cierre anómalo conserva
TODOS los documentos con cambios; al arrancar, `RecoveryManager::leftoverDrafts()`
los enumera y se ofrecen para recuperar en sus pestañas. `addTab`/`closeTab`/
`openPathInTab` gestionan el ciclo de vida; la sesión (`AppSettings::openFiles`)
reabre todas las pestañas al arrancar y tras un cambio de idioma.

`MainWindow` delega en **colaboradores autocontenidos**, cada uno una clase
pequeña con su propia responsabilidad. Su implementación está repartida en cinco
unidades de traducción para no inflar un único fichero: `mainwindow.cpp` (el
*shell*: constructor, ciclo de vida, pestañas, idioma, glue), `mainwindowmenus.cpp`
(construcción de menús y barra de formato), `mainwindowinput.cpp` (el filtro de
eventos `eventFilter` y sus sub-manejadores de entrada), `mainwindowzoom.cpp`
(zoom/escalado de toda la interfaz) y `mainwindowsession.cpp` (arranque de sesión,
recuperación de borrador y recarga del archivo en disco) — todos son métodos de
`MainWindow`, solo en `.cpp` distintos. Los iconos monocromos de la barra viven
en el módulo puro `formaticons`. Los colaboradores temáticos (la mayoría miembros
de `EditorStack` o `MainWindow`):

- **Entrada/salida y sesión**: `DocumentIo` (abrir/guardar, UTF-8, baseUrl, front
  matter, estado «modificado»), `FileController` (nuevo/abrir/guardar/recuperar +
  autoguardado), `RecoveryManager` (borrador de autoguardado), `RecentFilesManager`,
  `DiskWatcher` (vigila cambios externos del archivo).
- **Vista y apariencia**: `SplitViewController` (los tres modos de vista
  WYSIWYG/fuente/dividida y su sincronización), `DistractionFreeController`
  (pantalla completa + columna), `ThemeController` (único de la ventana: tema, luz
  cálida nocturna y recoloreado de enlaces), `ThemeSpec`/`mdtheme` (catálogo declarativo de los 6
  temas), `ChromeZoom` (zoom de toda la interfaz), `OutlinePanel` (índice TOC),
  `GoToHeadingDialog` (quick open sobre los encabezados, Ctrl+G), `FindReplaceBar`,
  `HelpDialog` (manual integrado, F1).
- **Edición e inserción**: `FormatController` (marcas de carácter, encabezados,
  listas, sangrías + estado de acciones), `InsertController` (enlaces, imágenes,
  tablas, regla, notas al pie, símbolos), `TableController` (edición contextual de
  tablas), `TableToolbar` (los siete botones de tabla; es una **fila propia** encima
  del editor, no un overlay: flotando pegada a la tabla tapaba la última línea del
  párrafo anterior y sus iconos opacos la dejaban ilegible. Como fila ocupa su
  espacio y no tapa nada; a cambio, el documento se desplaza al aparecer. La
  muestra/oculta `EditorStack::updateTableToolbar` con el cursor y con el modo de
  vista —en modo fuente el `cursorPositionChanged` del WYSIWYG no llega, así que
  también escucha `tableActionsShouldUpdate`—), `FormulaController` (fórmulas TeX: insertar/editar/proteger; registra
  el pintor 2D `MathObject`), `BlockConstructs` (citas y bloques de código),
  `CodeBlockHighlighter` +
  `LanguageRegistry` (resaltado), `SymbolPicker` (diálogo no modal «mapa de
  caracteres»), `FocusEditor` (QTextEdit con columna centrada para el modo sin
  distracciones y un *handler* de pegado/soltado, `setMimeInsertHandler`).
- **Exportación**: `ExportController` + `mdexport` (`exporters`).
- **Persistencia**: `AppSettings` (fachada tipada sobre `QSettings`; **todas** las
  claves de persistencia viven aquí, nadie más toca `QSettings`).

Módulos de **lógica pura** (sin clase, solo funciones en un namespace, con su
`tst_*` aislado): `listcontinuation` (`mdlist`), `tableedit` (`mdtable`), `exporters`
(`mdexport`), `mathblocks` + `texparser` + `mathlayout` (los tres en `mdmath`;
parser de fuente / motor TeX→runs / maquetación 2D), `footnotes` (`mdfootnote`), `tasklist`
(`mdtask`), `shortcodes` (`mdshortcode`), `symbolcatalog` (`mdsymbols`), `urldetect`
(`mdurl`), `richpaste` (`mdrichpaste`), `doctemplates` (`mdtemplate`),
`admonitions` (`mdadmonition`), `texttransform` (`mdtext`), `docstats`
(`mdstats`), `langtag` (`mdlang::canonicalTag`; etiqueta canónica de idioma, ver
«Internacionalización»), `installcmd` (`mdinstall`; la orden de instalación de lo que
falta —Pandoc, PlantUML, el motor de Hunspell— según la distribución del
usuario, para que los avisos no manden `sudo apt` a un Fedora), `fileerrors`
(`mdfileerr`; convierte un fallo de abrir/guardar/exportar en causa y remedio
mirando el estado real del disco —carpeta desaparecida, sin permiso, disco lleno—
en vez de mostrar el `errorString()` del sistema a secas; `showError` es el aviso
común de todos esos fallos), `blockconstructs` (`mdblock`), `outline`
(`mdoutline::headingsOf`; vive aparte de `OutlinePanel` para que quien solo quiere
el índice —la exportación a EPUB, por ejemplo— no arrastre un `QDockWidget`; lo
mismo con `mdcommands` en `app/commands.h`), `spellscan` (`mdspell`; tokenización de palabras y
selección de diccionario para el corrector ortográfico, ver abajo), `diagram`
(`mddiagram`; clasifica el lenguaje de un bloque ```mermaid/plantuml para el
render de diagramas, ver abajo), `typewriter` (`mdtypewriter`; lógica pura del
**modo foco** —*Ver → Modo foco*—: `centeredScrollValue` calcula el scroll que
centra la línea del cursor y `dimRanges` los tramos a atenuar fuera del párrafo del
cursor; la integración es `EditorStack::centerCursorLine` y `applyLineFocus` —esta
última pinta con `QTextEdit::extraSelections`, sin tocar el documento—), `snippets`
(`mdsnippet`; modelo y
(de)serialización de los snippets de usuario para `AppSettings`, con el diálogo
`SnippetsDialog` y `EditorStack::insertSnippet` aparte), `autopair`
(`mdautopair::apply`; auto-emparejado de `()[]{}` y `` ` `` sobre un `QTextCursor`,
enganchado por `MainWindow::applyAutoPair` en ambos editores), `markdowntidy`
(`mdtidy::tidy`; normalización conservadora del Markdown fuente para *Editar →
Limpiar Markdown* —recorta espacios finales preservando el salto duro, colapsa
líneas en blanco, uniforma viñetas a `- ` y el espacio tras los `#`, sin tocar el
interior de los fences ni las reglas temáticas—, integrado en
`EditorStack::cleanMarkdown`).

Patrón recurrente para lógica comprobable: separar las **funciones puras** (sin
GUI) de la integración (qué texto y dónde reinsertarlo, que vive en `MainWindow` o
el controlador), en un namespace, para testearlas aisladas. Sigue ese patrón al
añadir lógica nueva: hay un `tst_*` por módulo.

### Conceptos transversales que cruzan varios archivos

- **Round-trip Markdown.** El formato se aplica con formatos de Qt que serializan
  limpiamente a Markdown. Las citas y bloques de código se gestionan reescribiendo
  el Markdown del bloque (no con formatos de carácter) en `BlockConstructs`. El
  test `tst_markdownroundtrip` vigila la ida y vuelta.
- **Serialización canónica (tablas).** `QTextDocument::toMarkdown()` de Qt **no
  emite la alineación de columnas** de las tablas (`:--`/`:-:`/`--:`): la lee al
  abrir pero la descarta al guardar. Por eso la serialización «de verdad» pasa por
  `mdtable::documentMarkdown()`, que reinyecta esos marcadores a partir de la
  alineación de las celdas. **Todo** lo que serializa el documento usa esa función
  (no `toMarkdown` directo): `DocumentIo` (línea base, `isModified`, `write`) y
  `MainWindow` (vista de fuente, `currentBody` de recuperación, recarga). Si añades
  otra ruta de serialización, usa `mdtable::documentMarkdown()`. Esta misma función
  es además la que reinyecta las fórmulas (ver «Fórmulas TeX»), deshace el escape
  `> \[!NOTE]` de las admoniciones (`mdadmonition::unescapeMarkers`, ver abajo) y pone lo
  que Qt escribe mal: casi todo salvo el orden de los bloques (abajo).
- **Rodeos al lector y al escritor de Qt.** `tst_savefidelity` guarda y reabre todas las parejas
  de 27 clases de bloque, el manual en los diez idiomas y cientos de documentos al azar: es lo que
  hay que ejecutar tras tocar cualquiera de estos. Lo que se marca se marca en el clon que se va a
  serializar, nunca en el documento.
  - Las marcas (`sentinels.h`, `mdsentinel`) son **no caracteres** de Unicode, U+FDD2–U+FDEF:
    ningún texto los lleva, y Qt no los escapa. No quedan libres; U+FDD0 y U+FDD1 los usa Qt.
  - `mdseparator`: Qt no termina bien un bloque de código o una cita si lo siguiente es una tabla u
    otro bloque de código. Se pone un párrafo marcado entre los dos y se quita del Markdown.
  - `FenceIdProperty` (`codeblock`): Qt no distingue dos vallas seguidas. `sameFence` es la única
    forma de saber si dos bloques son del mismo; no vale comparar el lenguaje. Quien cree un
    bloque de código le pone `nextFenceId()`.
  - `mdquote`: lo mismo para las citas (`splitLevel`). Solo llevan número las que tenían otra al
    lado; una sin número es parte de la que tenga pegada.
  - `MathIdProperty`: lo mismo para las fórmulas (`sameFormula`), que iguales y seguidas se unían.
  - `mdnestedheading`: `- # Título` y `> # Título` se leen y se escriben aparte.
  - `mdescape`: lo que venía escapado conserva su barra, y la gana lo que se tecleó como texto y al
    reabrir sería otra cosa (`` ` ``, `|` en una celda, una entidad, dos `*` que se emparejan).
    Las etiquetas de HTML **no** se escapan, y la barra que Qt le pone a cada `<` se quita
    (`unescapeTags`): con ella dejarían de ser HTML para los demás programas. `&lt;br&gt;` se carga
    como `\<br>`, que sí es texto.
  - `mdcodespan`: el código en línea entero va en una tabla aparte, con tantos acentos graves como
    haga falta. Qt no lo ve.
  - `mdwrap`: Qt parte a 80 columnas también donde no hay un espacio, y al partir una palabra larga
    se come una letra. Se marca cada espacio, se quitan todos los saltos y se vuelven a poner al
    final con sus mismas cuentas, para que un archivo ya guardado no cambie. El guardado de un
    documento de 90 000 caracteres tarda el doble que con Qt solo (unos 70 ms).
  - `mdlink::unifyFormats`: Qt empieza otro enlace donde cambia el formato. Antes de escribir, a cada
    enlace se le deja solo el destino y el título (el énfasis y el código ya son marcas).
  - La separadora de una tabla que solo tiene cabecera la escribe `padCells`: Qt no la pone.
  - `mdlink`: los destinos con espacios o paréntesis van entre `<>`, y el texto alternativo de una
    imagen se lee en una pieza (Qt insertaba una imagen por cada trozo).
  - `mdtablescan`: quien busque en el fuente parejas de signos (`$…$`, `^…^`) tiene que parar en
    cada celda. Va por `mdcodespan::outsideCode`, que ya las separa, o por `columns`/`bars`. El
    relleno de las celdas lo escribe `mdtable`: Qt lo medía con las marcas dentro.
  - `mdtablescan::protect`: Qt combina una celda sin texto con la anterior, aunque lleve
    espacios. Al cargar va una marca en cada una, que quita `clearItemFillers`. En la cabecera anota
    además la cita en la que está la tabla y, si no hay más filas, la alineación (`applyMarks`).
  - Tablas citadas: el nivel de cita lo llevan las **celdas** (`mdtable::setQuoteLevel`), y también el
    párrafo vacío que Qt deja detrás (`isTableFiller`). Al guardar se le quita a la copia y las `>` las
    pone `quoteRows`. Con tablas de por medio, el botón Cita cambia solo el formato (`toggleInPlace`).
  - `mdseparator::joinBlankLines`: con dos líneas en blanco en un elemento de lista, md4c (el lector
    que usa Qt) lee como cabecera de bloque lo que es una posición, y una de cada 256 veces acaba
    ahí la lista. No escribir nunca dos.
  - El código **sangrado** de una lista o una cita se guarda con valla (`fenceIndentedCode`): Qt no
    lo sabe escribir. Fuera de ellas se queda como estaba.
  - `mdlistprefix`: la sangría de las listas se escribe de nuevo a partir de lo que hay en el
    documento. Qt la calcula mal si una lista de viñetas y una numerada están una dentro de otra.
  - `mdfence` es el único reconocedor de vallas línea a línea (con citas y anchuras). Qué líneas son de
    código sangrado lo dice `indentedCode`, y a `Tracker::feed` hay que pasárselo: una valla o un `>`
    ahí dentro no lo son.
  - `signs.h` (`mdsigns`): al cargar, un signo que Qt no debe interpretar viaja como una letra detrás de
    una marca, y las **señales** (mismos dos caracteres) anotan lo que Qt olvida. Se buscan con
    `mdsigns::find`: `QTextDocument::find` no distingue mayúsculas y confunde unas con otras.
  - `mdhtml` (`rawhtml`): un bloque de HTML es un solo párrafo con `BlockProperty` y se guarda tal cual,
    como las etiquetas de un texto. Lo que se tenga que escribir sin que Qt lo toque se cambia por
    `mdhtml::placeholder`: así van también el código sangrado y las imágenes con enlace.
  - `mdhardbreak`: un salto forzado (dos espacios o una barra al final) es un U+2028 en el documento, el
    mismo de Mayús+Intro. Lo escribe `mdwrap::wrap`, que sabe con qué prefijo sigue la línea y escapa
    lo que al empezar línea sería otra cosa.
  - Lo que sigue al lenguaje de una valla va en `mdcodeblock::InfoProperty`, y que un elemento de lista
    lleve delante una línea en blanco, en `mdlistprefix::LooseProperty`.
  - Una celda se escribe en una línea: `joinCellBlocks` une con un espacio los párrafos que tenga, porque
    Qt abre otra columna por cada uno.
  - El formato de una fórmula no puede pasar a lo que se escriba a su lado. Lo evita
    `FormulaController::leaveFormulaFormat` al mover el cursor, y si aun así llega algo con él
    (`straysIn`), se guarda aparte. En el documento una fórmula ocupa una línea (`singleLine`).
  - `tst_realdocuments` tiene, en pequeño, lo que cambiaba al guardar 102 documentos públicos.
- **Deshacer.** Cargar y volver de la vista de código vacían el historial: Qt apunta la carga como
  una edición, y deshacerla dejaba el documento en blanco. Las órdenes que reescriben el documento
  entero (mover una sección, limpiar el Markdown) van por `EditorStack::replaceBody`, que es un solo
  paso de deshacer; `setBodyMarkdown` es para lo que no es una edición. Lo que dependa del tema va en
  el resaltador, no en el formato del texto: cambiarlo ahí entraría en el historial. Por eso el
  color de los enlaces es `SyntaxColors::link`, y `cloneForExport` les pone el del tema claro. Lo que sí
  toca el documento sin ser una edición, como las imágenes de los diagramas, se une al último paso
  del usuario (`DiagramController::editPreviews`) y no se hace mientras haya algo que rehacer.
- **Énfasis (`mdemphasis`).** Todas las marcas de negrita, cursiva, tachado y subrayado las escribe
  este módulo, no Qt: en un encabezado Qt no las escribe, y en lo demás las cruza (`**a *b** c*`) o
  las pega donde no valen. Va en dos mitades:
  - Al **cargar**, `markExplicitBold` anota con `ExplicitBoldProperty` los runs que
    venían en negrita del fuente en un encabezado. Hay que hacerlo **antes** de que
    `mdcharfix::repairHeadingRuns` ponga la negrita ESTRUCTURAL en todo el bloque
    (arriba), porque después las dos negritas son la misma; por eso lo llama esa
    función y no el pipeline, para que no dependa de que nadie reordene las pasadas.
    Se distinguen por el tamaño: Qt le pone `FontSizeAdjustment` al run del
    encabezado y no al span de énfasis (y lo pone en los seis niveles, también el
    paso 0 del h4). Además, `protect`/`render` le ponen al código el énfasis en el que está
    (`` **`x`** ``), que el lector de Qt olvida, y las fórmulas llevan el suyo en `StyleProperty`.
  - Al **guardar**, `replaceWithSentinels` pone las marcas (centinelas) bien anidadas y le quita el
    énfasis al formato, para que Qt no escriba las suyas. Corre **después** de las fórmulas: sus
    runs son cursiva. `Nesting` decide dónde pueden ir según las reglas de CommonMark (no junto a
    un espacio, ni un `*` que abre pegado a otro que cierra). Donde no se puede, dentro de una
    palabra, se quedan sin énfasis una o varias letras: nunca aparecen asteriscos en el texto.

  *Limitación:* la negrita que el usuario aplique a mano dentro de un encabezado, o de la primera
  fila de una tabla, no se guarda: ya están en negrita, y nada la distingue de la estructural.
- **Formatos de documento (`mdformat`) y documentos literales.** `io/docformat` es el
  ÚNICO sitio que relaciona extensiones con formatos: una tabla (Markdown, texto plano, HTML)
  de la que salen los filtros de los diálogos y qué se puede hacer con cada uno. El
  resto pregunta por la capacidad `literal`, **nunca por un formato concreto**: añadir
  otro (un lenguaje de programación) es añadir una fila y lo que tenga de propio
  (resaltado, vista previa), sin tocar los demás. Sin extensión es Markdown;
  una desconocida, `OtherText` (literal): como Markdown, guardar un `.java` lo estropearía.
  La capacidad `prose` dice si se corrige la ortografía (`LiteralHighlighter`, enganchado
  al editor de fuente solo en literales de prosa).
  - Un documento **literal** ES el texto del editor de fuente
    (`SplitViewController::primaryEditor`); el WYSIWYG se queda vacío y oculto y no hay
    volcado ni sincronización. `DocumentIo` emite `formatChanged` **antes** de poner el
    contenido, y `SplitViewController::setLiteral` cambia la vista. Cuenta como modo
    fuente (`sourceMode()` es cierto) para lo que ya se guiaba por eso, pero los
    conmutadores de vista no hacen nada. Las órdenes que solo valen para Markdown aunque
    funcionen en su vista de fuente van en `m_markdownActions` (`mainwindowmenus.cpp`).
  - **Ida y vuelta byte a byte** (`io/literaltext`, `mdliteral`): conserva BOM y final de
    línea. El texto se saca con `mdliteral::textOf`, **no con `toPlainText()`**, que
    cambia los espacios duros por normales. Lo que no es UTF-8 no se carga tal
    cual, tampoco un `.md`: se llenaría de U+FFFD y guardar lo haría definitivo.
  - **Codificaciones antiguas** (`io/legacytext`, `mdlegacy`): `FileController::loadFromDisk`
    —la única vía de abrir y recargar con diálogos— ofrece convertirlo
    (`LegacyEncodingDialog`). No se puede saber la codificación mirando los bytes, así que
    se proponen candidatas y decide el usuario viendo una muestra. El documento queda
    **modificado** (línea base vacía) y el disco intacto hasta guardar. Windows-1252 e
    ISO-8859-15 van con tabla propia; las demás dependen de que Qt traiga ICU y, si no, no se ofrecen. En HTML
    se cambia también el `charset` declarado, o el navegador leería mal lo convertido.
  - **Páginas web** (capacidad `webPage`): `SourceHighlighter` + `htmlsyntax` (léxico puro) en
    el editor de fuente y `HtmlPreview` al lado, que posee `EditorStack`. Su visibilidad la
    lleva `SplitViewController::setPreviewable`: en estos documentos «Vista dividida» es la
    vista previa (`hasSidePanel()`), y no `splitMode()`, que implica sincronizar con el
    WYSIWYG. La página puede ser de cualquiera, así que ni la vista previa ni la exportación
    **salen a la red** ni leen otra cosa que archivos corrientes, y un clic en ella no abre
    archivos locales ajenos al programa (`openPreviewLink`). Una imagen bloqueada es
    `blockedImage()` y no un recurso vacío: con él, Qt abre el archivo por su nombre. El filtro es único
    (`view/htmlpage`, `mdhtmlpage::isRegularLocalFile`): mirar solo el host no vale
    (`file:///%2Fservidor/x` no tiene, y en Windows es una ruta de red). También aplana las
    tablas muy anidadas (`withoutDeepTables`): Qt tarda el doble por nivel y con 20 no
    termina. Al exportar, `sourceDocument()` da la página renderizada
    (`mdhtmlpage::Document`). Al guardar, si hay algo no ASCII, `DocumentIo::declareUtf8`
    corrige el `charset` declarado. «Abrir en el navegador» va por `mdbrowser::open`, que en
    Linux evita abrirse a sí mismo si el programa es el predeterminado para HTML.
  - **Datos y código** (JSON, XML, DTD, CSS, YAML, TOML/INI, SVG): cada fila del catálogo dice
    con qué se colorea (`syntax`), qué se comprueba (`check`), qué vista previa tiene
    (`preview`) y dónde declara su codificación (`charset`). `SourceHighlighter` es único y
    reparte entre los analizadores puros, todos con el mismo contrato (`scanLine(línea,
    estado, tokens)`): `htmlsyntax` (HTML/XML/DTD) y `datasyntax` (el resto). Para un lenguaje
    nuevo: una fila, un valor de `Syntax` y su analizador. Las expresiones regulares van por
    `mdsyntax::matchAt`, que mira un trozo corto: con `QRegularExpression::match(línea, i)`
    Qt valida la línea entera cada vez, y un JSON de una línea y un mega tardaba 45 s.
  - **Ayudas al teclear** (`editor/codeedit`, `mdcode`): solo en literales que no son prosa
    (`EditorStack::isCode`), desde `handleCodeKey`. Con `Syntax::None` se hace lo que vale para
    cualquier archivo (sangría, pareja) y nada que suponga un lenguaje; el tabulador sigue siendo
    un tabulador si el documento no enseña otra cosa, porque podría ser un `.tsv`.
  - **Errores de JSON y XML** (`io/datacheck`, `mdcheck`): `EditorStack::checkSyntax` con
    debounce, una capa más de `rebuildExtraSelections` y el botón de la barra de estado. El
    JSON tiene analizador propio porque `QJsonDocument` señala mal el sitio;
    `agreesWithQt` vigila que ambos acepten lo mismo.
  - **Esquema** (`io/dataoutline`, `mddataoutline`): claves, secciones o elementos como
    `OutlineHeading`, para el mismo `OutlinePanel`. Lee con tolerancia (el archivo está a medias
    casi siempre), así que no usa `QXmlStreamReader` ni `mdcheck`. Todo refresco del panel pasa por
    `MainWindow::refreshOutline`. Lo desplegado se recuerda por ruta, no por texto: se repite.
  - **Dar formato y compactar** (`io/datalayout`, `mdlayout`): sobre el texto, copiando cada signo
    tal cual, y nunca reescribiendo desde los datos leídos (cambiarían números, orden y entidades).
    En XML el espacio puede ser contenido: `XmlToken::asIs` marca los elementos cuyo interior no se
    toca. Exige haber pasado antes `mdcheck::check`.
  - **Vista previa de SVG** (`view/svgimage`, `mdsvg`): Qt abriría los archivos que cite el
    dibujo y tarda sin límite con `<use>` encadenados. Por eso se **reescribe** desde el XML
    ya leído (filtrar el texto no vale: una entidad disfraza cualquier etiqueta), quitando las
    referencias externas y contando antes lo que se va a dibujar.
  - Un texto sin título no tiene extensión de la que deducir el formato: su borrador lo
    marca en el `.path` (`RecoveryManager::saveDraft(…, untitledText)`).
  - Guardar con la extensión de otro formato reabre el archivo como lo que ahora es
    (`FileController::writeToFile`). La exportación parte de
    `ExportController::sourceDocument()`, no de `m_editor->document()`.
- **Front matter.** Si el archivo empieza por `---…---` (o `---…...`)/`+++…+++`, `DocumentIo` lo
  separa antes de `setMarkdown` (para que no se tome por una regla horizontal), lo
  conserva verbatim y lo reescribe al guardar. No se renderiza ni se edita. Se
  expone con `frontMatter()`; la exportación lee de ahí el idioma (`lang`/`language`)
  y el `title` con `mdexport::frontMatterValue()`.
- **Modo fuente y vista dividida (doble editor).** Esta lógica vive en
  `SplitViewController` (`m_split`), no en `MainWindow`. El widget central es un
  `QSplitter` horizontal con el editor WYSIWYG (`m_editor`, izquierda) y un editor
  de texto plano (`m_sourceEditor`, derecha). Hay tres modos de vista, gestionados
  por `updateEditorVisibility()` mostrando/ocultando paneles: **WYSIWYG** (solo
  `m_editor`), **dividido** (`m_splitMode`, ambos visibles y editables) y **fuente
  a pantalla completa** (`m_sourceMode`, solo `m_sourceEditor`). Split y fuente-
  completo son excluyentes. El contenido del fuente vive como texto plano hasta
  `commitSourceToDocument()`; por eso `DocumentIo::isModified()` no ve sus cambios
  y hay que mirar también `m_sourceDirty` (las rutas de lectura/guardado keyean por
  `m_sourceDirty`, no por el modo). Las acciones WYSIWYG se deshabilitan cuando el
  fuente es el panel activo (lista `m_wysiwygActions`); las de tabla, por contexto
  (`updateTableActions`). En split, el panel activo lo decide el **foco**
  (`updateActionsForFocus`, vía `QApplication::focusChanged`).
- **Números de línea.** Los pinta un widget en el margen izquierdo de `FocusEditor`
  (`setLineNumbersShown`), que reparte con la columna de lectura los `viewportMargins`:
  todo cambio de márgenes pasa por `updateColumnMargins`. Son **dos ajustes**
  (`AppSettings::lineNumbers(prose)`), según la capacidad `prose` del formato, y la acción del
  menú refleja el del documento activo; por eso se conecta a `triggered` y no a `toggled`: al
  cambiar de pestaña la marca se mueve sola y eso no debe guardarse.
- **Sincronización de la vista dividida.** Regla: *solo se actualiza el panel SIN
  foco*, nunca el que el usuario está editando (evita saltos de cursor y que se le
  reescriba el texto). Dos `QTimer` de debounce (~250 ms): `m_syncToSourceTimer`
  (WYSIWYG→fuente, `syncSourceFromDocument`) y `m_syncToDocTimer` (fuente→WYSIWYG,
  `syncDocumentFromSource`/`commitSourceToDocument`). El flag `m_syncing` envuelve
  toda actualización programática para que los `contentsChanged`/`textChanged` que
  provoca no realimenten el bucle. `flushPendingSync()` (en `focusChanged`) vacía
  el timer pendiente al cambiar de panel para que el destino llegue al día. Se
  preserva el scroll del panel refrescado.
- **Colores de la búsqueda.** Cada tema declara en `ThemeSpec::search` el fondo y la tinta de
  las coincidencias y los de la actual, y `tst_themespec` exige su contraste con la página
  (también con la luz cálida), con los tintes de código, citas y admoniciones y entre sí. No se
  derivan del color de selección, que en algún tema casi no se distingue de la página. La
  actual **es la selección del editor**: `FindReplaceBar::searchAsYouType` selecciona al teclear
  la primera desde donde estaba el cursor; si solo se abre y se cierra la barra, el cursor vuelve a
  su sitio, o se escribiría encima. Contar, resaltar, navegar y reemplazar usan la misma lista
  (`mdfind::findAll`), nunca `QTextEdit::find()`. Qt pinta la selección encima de las
  `extraSelections` y con la paleta, así que sus colores se cambian en la paleta del editor
  (`FocusEditor::setSelectionColors`) mientras lo seleccionado sea una coincidencia. La capa de
  coincidencias solo lleva las visibles (`refreshVisibleMatches`): Qt las recorre todas en cada
  línea que pinta. Va la última en `rebuildExtraSelections`: Qt descarta una de solo tinta (la
  atenuación del foco) si en ese bloque ya se pintó otra que la fija. Las capas toman los
  colores de `QApplication::palette()`: al cambiar de tema, a la del editor aún no le ha llegado.
- **Temas y luz cálida nocturna.** `ThemeController` aplica uno de los 8 temas del
  catálogo declarativo `mdtheme`/`ThemeSpec` (Claro, Oscuro, GitHub Light, GitHub
  Dark, Monokai, Alto contraste, Solarized Light, Solarized Dark), persiste la
  clave `theme` (con migración del
  antiguo booleano `darkTheme`) y recolorea el resaltado (enlaces incluidos) al cambiar. Sobre
  cualquier tema se superpone, **ortogonalmente**, la **luz cálida nocturna**
  (toggle `warmLight`, **activo por defecto**): un tinte cálido **automático y
  gradual según la hora del reloj** del sistema. `warmthForTime` define la
  intensidad `w∈[0,1]` (día 07–19 → 0; rampa ascendente 19→23; noche 23–06 → 1;
  rampa descendente 06→07) y `applyWarmth` la aplica como filtro multiplicativo solo
  sobre `QPalette::Base`/`AlternateBase` (azul −16 %·w, verde −5 %·w, rojo intacto).
  Un `QTimer` refresca cada 60 s y solo repinta si `w` cambió ≥0.02. No afecta a
  enlaces ni resaltado. El controlador es **único de la ventana** (no uno por
  pestaña, que se pisarían sobre la paleta global): `setActiveStack` lo reapunta al
  editor activo (`retarget`); reaplicar el tema al activar una pestaña es barato porque
  `CodeBlockHighlighter::setSyntaxColors` es idempotente (no rehace el resaltado si
  los colores no cambian). El menú es *Ver → Tema → «Luz cálida nocturna»*.
- **«Modificado».** `DocumentIo::isModified()` compara la serialización canónica
  con una línea base, no usa `QTextDocument::isModified()` (que `QTextEdit` ensucia
  de forma espuria al trazar la primera vez).
- **Plantillas de documento.** `doctemplates` (`mdtemplate::all()`) es el catálogo
  de esqueletos Markdown de *Archivo → Nuevo desde plantilla*. Sus textos pasan por
  `tr()` (contexto "MainWindow") para traducirse con el resto; **no** van en `.qrc`.
  `FileController::newFromTemplate` los carga vía `DocumentIo::loadFromString`, que
  es como `load()` pero sin archivo y con línea base vacía (cuenta como modificado,
  para que no se pierdan sin avisar). El tamaño de fuente no es expresable en
  Markdown: lo «grande» (p. ej. `CERTIFICO`) se consigue con un encabezado.
- **Varias instancias coordinadas (`SingleInstance`).** Cada proceso escucha en su
  `QLocalServer` (`md-editor-<usuario>-<pid>`) y se anota, por orden de creación, en un
  fichero de registro (`<tmp>/md-editor-<usuario>.instances`, con `QLockFile`). Abrir
  un `.md` desde el explorador no crea otro proceso si hay alguna instancia: `main()`
  entrega las rutas **absolutas** (el directorio de trabajo del proceso nuevo no es el
  de quien las recibe) a **la última creada** (`sendToLatest`, que además retira del
  registro las entradas que ya no responden tras un cierre anómalo) y sale; si esa se
  cierra, la siguiente pasa a ser la última. `MainWindow::openExternalPaths` abre cada
  ruta en una pestaña y trae la ventana al frente; `main()` **encola** las peticiones
  hasta que la sesión de la ventana actual ha arrancado (y mientras se recrea por un
  cambio de idioma). El protocolo es un `Message{command, args}` (`kOpen`, `kAdopted`).
  *Pestaña → Abrir en una nueva ventana* (`MainWindow::openInNewWindow`, solo con más
  de una pestaña y documento con archivo) guarda/descarta los cambios con la pregunta
  de siempre y lanza `md-editor --new-window --cursor=N --handoff-from=<origen> -- ruta`.
  `--new-window` salta la entrega, así que la instancia nueva es la última; solo cuando
  ha cargado el documento (`hasOpenFile`) coloca el cursor y envía `kAdopted` al origen,
  que cierra la pestaña (`closeTabForPath`). Si la carga falla, la pestaña original se
  conserva. **Arrastrar una pestaña a otra ventana** (`mdtabdrag`, puro, + `MainWindow::
  handleTabBarEvent`/`startTabDrag`/`handleTabDropEvent`): al salir el ratón de la barra
  con la pestaña pulsada se termina el movimiento interno de `QTabBar` (un
  `MouseButtonRelease` sintético, si no pelea con el `QDrag`), se guarda/pregunta y se
  lanza un `QDrag` con un MIME propio (`path`, cursor, instancia de origen; **sin**
  `text/uri-list`, que el manejador de archivos del editor abriría sin cerrar la
  pestaña). El destino lo atiende el **filtro global**, no `dragEnterEvent`/`dropEvent`:
  Qt entrega el arrastre al primer widget con `acceptDrops` bajo el ratón (el
  `QTextEdit`) y, si lo rechaza, no sube al padre. Abre la ruta, coloca el cursor y envía
  `kAdopted` al origen, que cierra la pestaña; soltar en el vacío o cancelar no pierde
  nada (no hay «arrancar a ventana nueva» al soltar fuera: Qt no distingue soltar en el
  escritorio de pulsar Esc). Solo con documento con archivo. Funciona también con una
  única pestaña: al adoptarla (`closeTabForPath`), una ventana que se queda solo con un
  documento nuevo sin tocar **se cierra sola** —diferido a que termine el `QDrag`
  (`m_closeWhenDragEnds`), que si no se destruiría bajo su propio `exec()`—.
  **Sin duplicar archivos entre instancias:** `deliverPaths` pregunta a cada instancia
  (`kQueryOpen`, contestado por el mismo socket con `kReply` desde
  `setOpenFilesProvider`, que cuenta también lo encolado en arranque) cuáles de las
  rutas ya tiene abiertas; esas van a ELLA (que las trae al frente, deduplicando con
  `openPathInTab`) y solo el resto a la última creada. Lo que no se pudo entregar a nadie
  lo abre el propio proceso.
  **Mensajes y bloqueos:** los mensajes de otras instancias pasan por un buzón en
  `main()` que solo los atiende con la sesión arrancada y **sin diálogo modal** (un
  «¿guardar?» de `closeTab()` vive en su propio bucle: tocar las pestañas por debajo la
  dejaría con una que ya no es suya); si no, reintenta cada 150 ms. Los `timeout` de
  `SingleInstance` son un **presupuesto total** (conectar, escribir y cerrar comparten
  lo que queda; cada instancia tiene un tope de 500 ms), para que una instancia colgada
  no multiplique la espera; y lo que se hace con ventana ya abierta (soltar una pestaña,
  avisar al origen) va por `sendAsync`, sin bloquear.
  Detalles que salieron de la revisión: el registro vive en un directorio **privado del
  usuario** (`XDG_RUNTIME_DIR`, o una carpeta 0700 propia comprobando el dueño; sin
  garantías no hay registro, nunca una ruta ajena) y el socket es `UserAccessOption`;
  `startSession` no ofrece ni borra borradores ni reabre la sesión si hay **otra
  instancia viva** (`otherInstancesAlive`: serían los de esa ventana); lo traspasado
  se cierra con `closeTabImpl(…, false)` para que no entre en «reabrir pestaña
  cerrada»; la ventana vaciada por un traspaso **no escribe** `openFiles`
  (`m_skipSessionSave`); el cursor viaja como -1 si el panel activo es el de fuente
  (no es una posición del WYSIWYG); y el botón de cerrar no agarra la pestaña.
  El `.desktop` lleva `%F` (varios archivos). *Limitaciones:* en Wayland el
  compositor puede negar el `activateWindow()` (haría falta *xdg-activation*); macOS
  pasaría por `QFileOpenEvent`, aún sin manejar; la sesión de pestañas
  (`AppSettings::openFiles`) la escribe la última instancia que se cierra.
- **Arranque de sesión.** `main.cpp` difiere con `QTimer::singleShot(0, ...)` la
  llamada a `MainWindow::startSession()` (abrir en mitad del trazado inicial de
  `QTextEdit` provoca un diálogo espurio). Prioridad: archivo de línea de comandos
  › recuperar borrador › reabrir último documento. `lastFile` solo se persiste con
  rutas **no vacías** (el documento nuevo inicial no debe pisarlo).
- **Zoom de toda la interfaz.** `applyChromeZoom()` escala, partiendo de tamaños
  base, no solo el editor: menú **y cada `QMenu`** (los desplegables no heredan la
  fuente de la barra), barras, estado, fuente, panel de esquema, **rótulos de las
  pestañas** e iconos de la barra de formato (`updateToolBarIcons`). Las pestañas se
  escalan en la `QTabBar`, **no** en el `QTabWidget`: la fuente del contenedor se
  propagaría a los editores de cada pestaña, que llevan su propio tamaño.
- **Zoom de los diálogos.** Van aparte del resto del chrome porque son **ventanas
  propias**: Qt no les propaga la fuente del padre (solo con `WA_WindowPropagation`),
  así que tomaban la de `QApplication` y se quedaban al tamaño base. `applyDialogZoom`
  se la fija **explícitamente**; la base es siempre `QApplication::font()`, que el
  zoom no toca, así que reaplicarlo no acumula. Dos decisiones que parecen de más y
  no lo son:
  - **No sirve la fuente por clase** (`QApplication::setFont(f, "QDialog")`, como sí
    se hace con los menús): escala el marco del diálogo, pero **sus hijos no la
    heredan** —Qt solo hereda del padre si este la tiene puesta a mano o si el hijo
    no resuelve ninguna fuente de clase, y el tema de la plataforma pone unas
    cuantas—, así que los rótulos y botones de dentro se quedaban pequeños.
  - **Quién se la aplica a cada diálogo**: el `eventFilter`, instalado también en
    `QApplication`, al ver su `QEvent::Polish` (justo antes de mostrarse, y el primer
    momento en que Qt sabe de qué clase es el widget). Es lo único que los alcanza a
    todos sin escalarlos uno a uno: los abren `MainWindow`, `EditorStack` y sus
    controladores, y unos cuantos son de Qt (`QMessageBox`, `QInputDialog`). Los ya
    abiertos —el manual y el mapa de caracteres son no modales— los re-escala
    `applyChromeZoom` recorriendo `findChildren<QDialog *>()`. Los diálogos nativos
    del sistema (`QFileDialog` en Linux) los pinta el escritorio: van a su aire.

  Un diálogo que derive tamaños de su propia fuente **al construirse** no se entera
  (el Polish llega después): el mapa de caracteres (`SymbolPicker`, símbolos a ×1.4 y
  su celda) y el ancho del índice del manual lo recalculan en `changeEvent`
  (`QEvent::FontChange`), y el diálogo de fórmulas y «Acerca de» se adelantan con
  `ensurePolished()` antes de medir con esa fuente. Nada de esto puede ser un tamaño
  fijo en píxeles: con el zoom subido, el texto no cabe en la casilla.
- **Tamaño de las ventanas de texto con el zoom.** Escalar solo la fuente no basta en
  las ventanas que son texto corrido: en el mismo ancho en píxeles cabe menos y las
  líneas se parten de forma poco natural. La ventana tiene que crecer con la fuente:
  - **Manual** (`HelpDialog::updateWindowSize`, en cada `FontChange`): parte del
    tamaño cómodo con la fuente base (820×620) y lo escala por lo que haya crecido
    esta, sin pasar del 90 % de la pantalla. El cálculo puro es
    `chromezoom::scaledWindowSize`.
  - **«Acerca de»** es un `QMessageBox`, que decide él el ancho del texto y a la
    medida de la fuente base. Quitarle el ajuste de línea al rótulo **no vale** (se lo
    vuelve a poner al mostrarse); lo que sí respeta es el mínimo de su rejilla, así
    que se le mete un `QSpacerItem` del ancho que piden las frases medidas con la
    fuente real. Depende de cómo Qt maqueta el `QMessageBox`: lo vigila
    `aboutBoxWidensWithZoom` en `tst_chromezoom`.
- **`eventFilter` de `MainWindow`.** Está instalado en los editores de la pestaña
  activa **y en `QApplication`** (esto último solo para el `QEvent::Polish` de los
  diálogos, ver «Zoom de los diálogos»); por lo demás es un despachador: delega en
  tres sub-manejadores según el objeto vigilado (cada uno devuelve `bool`, el
  primero que consume gana): `handleViewportEvent` (zoom con Ctrl+rueda; abrir enlaces con
  Ctrl+clic/hover; arrastrar-soltar un archivo; clic sobre la casilla de una tarea
  `mdtask` y sobre una referencia de nota al pie `mdfootnote`), `handleEditorKeyPress`
  (protección de fórmulas, shortcodes `:nombre:` y **auto-emparejado** en `m_editor`)
  y `handleSourceKeyPress` (**continuación de listas** con Enter en `m_sourceEditor`
  vía `mdlist::analyze` —en WYSIWYG la hace `QTextEdit` de serie— y auto-emparejado).
  El auto-emparejado (`applyAutoPair` → `mdautopair`) corre el último, tras la
  protección de fórmulas, así que no interfiere dentro de una math.
- **Pegar/soltar imágenes y URLs.** El *handler* de `FocusEditor` desvía las
  imágenes del portapapeles a disco (PNG junto al `.md`, ruta relativa) e inserta
  `![](ruta)`, en vez de incrustarlas (que no round-trip-ean). También en *Insertar
  → Pegar imagen*; pregunta el texto alternativo. Al pegar una URL (`mdurl`) sobre
  una selección, se auto-enlaza el texto seleccionado. *Editar → Pegar como
  Markdown* (Ctrl+Alt+V) convierte el HTML del portapapeles a Markdown con
  `mdrichpaste::htmlToMarkdown` (`QTextDocument` auxiliar + `documentMarkdown`) en
  vez de incrustar el formato del origen.
- **Vigilancia del archivo en disco.** `QFileSystemWatcher` sobre el archivo
  abierto, con debounce (`QTimer`) e instantánea de bytes para distinguir el propio
  guardado de un cambio externo: si no hay cambios locales recarga solo; si los
  hay, pregunta. Un archivo borrado no se puede vigilar: mientras falta se mira cada segundo. Y
  como el aviso puede no haber llegado, `FileController::save` compara con el disco antes de
  escribir. Con un diálogo modal abierto, `onDiskExternalChange` lo deja para después.
- **Pipeline de carga (`mdrender`).** La secuencia «proteger el fuente →
  `setMarkdown` → pasadas de render (fórmulas, notas al pie, admoniciones)» vive en
  un único sitio: `mdrender::setMarkdownWithExtensions` (con `protect` y
  `renderPasses` separables). La usan `DocumentIo::load`, `DocumentIo::loadFromString`
  y `MainWindow::setBodyMarkdown`. **Añadir una extensión ligera nueva = tocar solo
  `mdrender`**, no esos tres sitios (antes estaba duplicado y era fácil olvidarse de
  uno). El dialecto Markdown único de carga **y** guardado es
  `mdrender::kMarkdownFeatures` = GitHub + **`MarkdownNoHTML`**: sin NoHTML, Qt trata
  `<algo>` como HTML en línea y se traga ese texto y el de alrededor al cargar
  (pérdida de datos); con NoHTML son texto literal y el round-trip converge. Lo usan
  `setMarkdownWithExtensions` (carga) y `mdtable::documentMarkdown` (`toMarkdown`).
- **Reparación del formato que deja el importador de Qt (`mdcharfix`).** Primera
  pasada de `renderPasses` (antes que las extensiones, que heredan de ella).
  `setMarkdown` deja dos defectos de PRESENTACIÓN —no tocan el Markdown, y el test
  `roundTripIsUnchanged` lo vigila— que se veían en pantalla y se arrastraban a las
  exportaciones:
  - **Un encabezado se corta a media línea.** Qt solo pone el tamaño y la negrita
    del encabezado al PRIMER fragmento del bloque: en cuanto aparece un span en
    línea (código, negrita, cursiva, un enlace), ese span **y todo lo que va
    detrás** se quedan con el formato del cuerpo. `## … los `module-info` las
    vigilan` salía con «module-info» pequeño y «las vigilan» ni grande ni en
    negrita. `repairHeadingRuns` repone en todos los fragmentos el paso relativo
    del nivel (`FontSizeAdjustment` = `4 - nivel`, el mismo que usa Qt) y la
    negrita. Se deriva del **nivel del bloque**, no de otro fragmento, porque un
    encabezado puede EMPEZAR por un span y entonces no queda ninguno bien.
  - **El código no sigue al zoom.** Qt clava en los runs de código un
    `FontPointSize` ABSOLUTO = el tamaño por defecto al importar; como el zoom
    cambia la fuente del documento (`editor->setFont`), el código se quedaba al
    tamaño de carga mientras la prosa crecía. `unpinCodeFontSize` lo retira para que
    herede. Ojo al reconocerlos: el span en línea lleva `fontFixedPitch`, pero los
    BLOQUES de código (vallados **e** indentados) no —solo la familia monospace—,
    así que se miran por `BlockCodeLanguage` del bloque. `cloneForExport` ya hacía
    esto mismo para la exportación; ahora sale bien desde la carga.
- **Tareas, notas al pie, shortcodes, tipografía y admoniciones (extensiones
  ligeras).** Módulos puros que Qt no entiende pero **tampoco estorba** al
  round-trip (sus pasadas de render las orquesta `mdrender`, arriba):
  - `mdtask` — casillas `- [ ]`/`- [x]`. Qt las renderiza y serializa solo
    (`QTextBlockFormat::marker()`); el módulo solo aporta el gesto de marcar/
    desmarcar con clic sobre la casilla.
  - `mdfootnote` — referencias `[^id]` y definiciones `[^id]:`. **Sí** toca la
    carga: `protectFootnotes` sustituye el `:` del rótulo por una marca
    antes de `setMarkdown` (si no, md4c se comería `[^1]: Ibíd.` por una
    definición de enlace de referencia), y `renderFootnotesInDocument` lo restaura
    y da estilo de superíndice a las referencias. No toca el guardado (el `[^id]`
    sobrevive como texto literal). Clic en una referencia salta a su definición.
  - `mdanchor` (`htmlanchors`) — anclas `<a id="x"></a>`. Tras `setMarkdown` cada una pasa a ser un
    carácter objeto (`AnchorObjectType`, lo dibuja `AnchorObject`) con su etiqueta en una propiedad;
    `documentMarkdown` y el portapapeles la reponen con `restoreSource`, y `cloneForExport` la
    convierte en un ancla de Qt. Se reconoce por el **tipo de objeto**, no por las propiedades, que
    las hereda lo tecleado detrás. `findTarget` resuelve los enlaces a `#x` (ancla › encabezado
    como lo enlaza GitHub › sin tildes), y `MainWindow::goToFragment` salta.
    Quien salte llama antes a `rememberPlace`: es la pila de *Ver → Volver* (`goBack`).
  - `mdshortcode` — expande `:nombre:` a símbolos (`:alpha:`→α) al teclear.
  - `mdadmonition` — «callouts» estilo GitHub: una cita cuya primera línea es
    `[!NOTE]`/`[!TIP]`/`[!IMPORTANT]`/`[!WARNING]`/`[!CAUTION]`.
    `renderAdmonitionsInDocument` les da fondo tintado y título en color (solo
    color: negrita/cursiva sí serializan y romperían el marcador). El round-trip
    necesita ayuda: Qt junta el marcador con la línea de debajo, une dos avisos seguidos en una cita y
    escapa el corchete. `protect` separa el marcador y anota en `LayoutProperty` cómo venía, y
    `restoreLines` y `unescapeMarkers` lo dejan igual en `mdtable::documentMarkdown`. Inserción
    desde *Insertar → Admonición*.
  - `mdtext` — transformaciones sobre la selección (mayúsculas/minúsculas, *title
    case*, ordenar líneas) y **tipografía inteligente** (`---`→—, `--`→–, `...`→…,
    comillas tipográficas según el contexto).
- **Símbolos especiales.** `mdsymbols` es el catálogo por categorías (datos puros)
  y `SymbolPicker` el diálogo no modal que los presenta en pestañas + rejilla y
  emite `symbolChosen()` para insertarlos sin cerrarse.
- **Estadísticas del documento.** `mdstats::analyze` (palabras, caracteres,
  párrafos, frases, tiempo de lectura) alimenta el contador de la barra de estado
  y el diálogo de estadísticas, sobre el texto plano del editor activo o la
  selección. **No parte por `\s+`**: el chino, el japonés y el coreano no separan
  las palabras con espacios, así que hacerlo contaba un párrafo entero como UNA
  palabra y daba un tiempo de lectura absurdo. Cada ideograma, kana o sílaba hangul
  cuenta como una palabra (y corta la palabra latina en la que aparezca: `混合
  español` son tres), su puntuación no cuenta, y el tiempo suma los dos ritmos
  porque no se leen igual de rápido (`wordsPerMinute * 2` para los ideogramas). Para
  un texto latino el resultado es idéntico al de antes. Dos cosas que la primera
  versión de esos rangos se dejó fuera y no contaba **nadie** (ni palabra latina ni
  palabra CJK, así que desaparecían del recuento): el bloque de ancho completo y
  medio, que no es homogéneo —las letras y cifras (`ＡＢＣ`) son texto latino escrito
  ancho, el katakana de ancho medio (`ｶﾀｶﾅ`) es japonés y solo su puntuación corta—,
  y los planos astrales 2 y 3, ideográficos enteros (`𠮷`, de uso corriente en
  nombres propios). Las frases se cuentan además por `。！？`: con los signos de la
  ASCII solamente, un documento en chino salía con «Frases: 0».
- **Diagramas (opcional, Mermaid/PlantUML).** Como Mermaid es JS y PlantUML es
  Java, no hay motor C++: se renderizan ejecutando la herramienta externa
  (`plantuml` / `mmdc`) si está instalada — degradación elegante, **sin
  dependencia enlazada** (solo `QProcess`). Piezas: `diagram` (`mddiagram`, puro:
  `kindForLanguage`), `DiagramRenderer` (async vía `QProcess`, cachea por fuente,
  emite `rendered`/`failed`), `diagramdoc` (bloque de preview marcado +
  `removePreviewBlocks`) y `DiagramController` (escanea los grupos de bloques de
  código ```mermaid/plantuml, pide el render con debounce y coloca la imagen en un
  bloque de presentación **bajo** el bloque, opción «imagen debajo»). El round-trip
  es transparente: `documentMarkdown` llama a `removePreviewBlocks` sobre el clon,
  así que la imagen nunca llega al Markdown ni cuenta para «modificado». Quitar una preview es siempre
  `mddiagram::removePreview`: conserva lo que el usuario haya escrito en su bloque y no se lleva la tabla
  de al lado. `handleKeyPress` hace que lo tecleado en ella vaya a un párrafo detrás. Si la
  herramienta falta, en vez de la imagen pone un **marcador inline** (mismo bloque
  de preview, `PreviewPlaceholderProperty`) con la orden de instalación de la
  plataforma (detectada con `QSysInfo::kernelType`, sin `#ifdef`): contextual,
  seleccionable para copiar la orden, y se reemplaza por la imagen en cuanto la
  herramienta aparece. La previsualización se puede apagar (*Ver → Previsualizar
  diagramas*, ajuste global `AppSettings::diagramPreview`, activado por defecto):
  `DiagramController::setEnabled(false)` retira todas las previews con
  `removeOrphanPreviews({})` (conjunto de regiones vacío = todas huérfanas) y
  `scheduleRefresh` corta en seco; el menú lo aplica a **todas** las pestañas. Útil
  cuando el autor ya inserta a mano una imagen pre-renderizada bajo el bloque (que
  si no, se vería por duplicado con la preview automática).
- **Corrección ortográfica (opcional, Hunspell).** Primera dependencia de
  terceros, **opcional** (`SPELL_CHECK`→`HAVE_HUNSPELL` en CMake): sin
  `libhunspell-dev` el build sigue verde. Piezas: `spellscan` (`mdspell`, puro:
  `tokenize` palabras + `pickDictionary`), `SpellChecker` (envuelve Hunspell tras
  un *pimpl*; **siempre se compila**, stub inerte sin soporte; carga perezosa de
  un idioma). El subrayado lo hace el **mismo** `CodeBlockHighlighter`
  (`highlightSpelling`, en la rama no-código, saltando código en línea, fórmulas
  y enlaces) con `SpellCheckUnderline` — presentación pura, no toca el Markdown.
  `SpellController` es el colaborador de `MainWindow` que **posee** el motor
  `SpellChecker` (se lo enchufa al highlighter), el interruptor activado/
  desactivado y el menú contextual de sugerencias. `applyLanguage()` elige el
  diccionario por el idioma del documento (front matter › ajuste › locale) en cada
  `documentLoaded` y al arrancar, y rehace el resaltado. La lista personal vive en
  `AppSettings::personalDictionary`.
  **Cuando falta el diccionario** no basta con degradar en silencio (el usuario no
  sabe por qué no se subraya nada): además del mensaje de la barra de estado, sale
  un aviso —**una vez por idioma y sesión**, con «No volver a avisar» persistido en
  `AppSettings::spellMissingWarning`— que dice qué falta y **cómo instalarlo**: en
  Linux la orden del gestor de paquetes de SU distribución
  (`mdspell::dictionaryInstallCommand`, por `QSysInfo::productType()`), y en
  Windows/macOS la carpeta donde copiarlo. El aviso distingue «falta el
  diccionario» de «esta build no trae corrector»
  (`SpellChecker::isEngineAvailable()`): mandar a instalar un diccionario cuando no
  hay motor es un callejón sin salida. El botón **«Descargar e instalar»**
  (`DictionaryInstaller`) lo baja del repositorio de LibreOffice a
  `SpellChecker::userDictionaryDir()` —la primera ruta de búsqueda y la única
  escribible: dentro de un AppImage o un `.app` no se puede escribir— y recarga el
  idioma. Es **el único sitio del programa que usa la red**, y solo al pulsar el
  botón; las URLs (`mdspell::dictionaryUrls`) son la misma tabla que
  `scripts/fetch-dictionaries.sh`, así que una ruta que cambie upstream hay que
  tocarla en los dos sitios.
  Hay un **tercer** caso, que es el mismo callejón sin salida por otra puerta:
  idiomas para los que **no existe** diccionario Hunspell en ninguna parte (chino,
  japonés y coreano: Hunspell corrige palabras separadas por espacios, y esas
  escrituras no lo están). `mdspell::hasHunspellDictionary` los distingue de «no
  está instalado», y con ellos `applyLanguage` se queda en el mensaje de la barra de
  estado: ni aviso, ni orden de instalación de un paquete que no existe
  (`hunspell-zh`), ni botón de descarga sin nada que descargar. Por lo mismo,
  `mdspell::tokenize` **no tokeniza** esas escrituras (para `isLetterOrNumber` son
  letras, así que una frase china entera salía como UNA palabra y el párrafo
  aparecía subrayado de punta a punta); las palabras latinas que haya entremedias sí
  se siguen corrigiendo. El menú *Ver → Idioma de corrección* no necesita nada de
  esto: lo llena `SpellChecker::availableLanguages()` con lo que hay en disco.

### Detalles por zona que no se ven en el código

- **Abrir y guardar archivos**
  - `diskfile` (`mdfile`): leer y escribir un archivo del usuario entero. Quien abra o guarde un
    archivo suyo va por ahí y no por `QFile::readAll()`, que devuelve lo que haya podido leer sin
    decir que falló. `mdfile::write` es atómico salvo en tres casos, en los que escribe en el propio
    archivo: tiene enlaces duros, su carpeta no admite archivos nuevos, o el sistema no deja renombrar
    encima (un archivo montado suelto). Sus pruebas de permisos se saltan como root, y la de montaje,
    si no se puede montar.
  - «Ida y vuelta byte a byte»: el BOM y el final de línea se conservan también en Markdown
    (`DocumentIo::fileBytes`), que se lee con `mdliteral::decode(bytes, true)`. El salto final único
    se pone al escribir y no en `documentMarkdown`, para que la línea base no cambie.
  - Un Markdown en UTF-16 con marca pasa por el diálogo de conversión, como los literales.
  - Front matter: `---` seguido de una línea en blanco es una regla horizontal, salvo que debajo haya
    una clave y el cierre vaya pegado al texto.
  - `mdlegacy`: la declaración de una página se busca recorriendo las etiquetas de la cabecera
    (`forEachHeadTag`), no con una expresión regular sobre el texto: comentarios, scripts y
    descripciones hablan de codificaciones sin declararlas. En XHTML un `<script/>` está cerrado, y el
    `<meta>` que se añade al convertir no puede ir fuera de la raíz. `Charset::Source` (`inputenc`,
    `coding:`) solo se corrige al convertir, nunca en un guardado normal.
  - `DocumentIo::folderChanged`: se ha guardado en otra carpeta. Lo que resuelva rutas relativas tiene
    que rehacerse.
- **Colores del código, datos y XML**
  - `codescan` (`mdcodescan`, puro) busca las cadenas y los comentarios de un bloque de código en una
    sola pasada; no volver a hacerlo con una regla por cada cosa, porque se pisan. Lo propio de cada
    lenguaje (si la `#` puede ir pegada, si `'…'` es un carácter, qué comillas valen, cuáles abren un
    texto de varias líneas, si hay expresiones regulares entre barras) va en `LangSpec`. Las comillas
    normales no se siguen de una línea a otra a propósito: un apóstrofo suelto colorearía el resto del
    bloque.
  - En `CodeBlockHighlighter`, lo que se superpone a otro formato (el fondo de `==`, el subrayado
    ortográfico) va por `addFormat`: `setFormat` sustituye el que hubiera.
  - Una lista de varias líneas abierta en INI/TOML la lleva el estado de `scanIni`, y el esquema la
    consulta con `iniListIndent`: no contar corchetes en otro sitio.
  - XHTML es `Syntax::Xhtml` (se colorea como XML), no `Syntax::Html`.
  - Quien lea un XML del usuario con `QXmlStreamReader` lo pasa antes por `mdxml::asVersion10`: Qt
    rechaza la 1.1.
  - `tst_themespec` exige 4,5:1 a los colores del código también sobre el panel de código y con la luz
    cálida al máximo, no solo sobre la página.
- **Exportar a ODF, DOCX, EPUB y HTML**
  - **ODF**: Qt escribe los párrafos y los estilos, y `OdfContent` (`exportodf.cpp`) rehace la
    estructura a partir del documento: listas, tablas, encabezados, casillas, anclas y enlaces de las
    imágenes. Empareja por orden el n-ésimo `text:p` de Qt con el n-ésimo bloque; si no cuadran, deja
    lo de Qt tal cual. Por eso `prepare()` quita antes los enlaces de las imágenes (con ellos Qt no
    cierra el párrafo) y anota las anclas de cada bloque. Dos imágenes seguidas con el mismo formato
    son un solo fragmento, y Qt no escribe ninguna: `prepare()` las alterna con una propiedad.
  - ODF, imágenes: cada `draw:frame` necesita un nombre propio (LibreOffice solo enseña una de las que
    se llaman igual). Su enlace va con `draw:a`, porque LibreOffice no hace caso de `text:a` en una
    imagen; a cambio, pandoc no lee esas imágenes.
  - Los tres paquetes ZIP se escriben con `mdexport::writePackage` (`exportutil`): en memoria y luego
    con `QSaveFile`. `QZipWriter::status()` no se entera de un disco lleno.
  - `imageData` decide el formato por el contenido, nunca por el nombre, que lo escribe el autor del
    documento. Los `src` del HTML de Qt se cambian con `replaceImageSources`, de una pasada y sin
    entidades.
  - HTML y EPUB parten de `mdexport::htmlOf` (`exportutil`), no de `toHtml()`: Qt deja el `<li` a
    medias si el elemento es una regla horizontal, y de los `anchorNames` de un texto solo escribe el
    primero.
  - DOCX: un `w:num` por lista numerada (`DocxNumbering`; el 3 es la primera), porque las que
    comparten numId siguen la misma cuenta. `blockProps` suma las propiedades en el orden de CT_PPr.
    Lo que sigue dentro de un elemento de lista lleva el estilo `ListContinueN`: con la sangría a
    mano, pandoc lo lee como una cita. Un enlace interno va a un marcador numerado (`marcaN`), porque
    Word no admite cualquier nombre.
  - EPUB: `htmlBodyToXhtml` vuelve a anidar las listas (Qt cierra los `<li>` antes de tiempo) y une
    los `style` repetidos. El índice se salta los encabezados de una lista, que Qt escribe como
    `<li>`: si se contaran, todos los siguientes saltarían al capítulo anterior.
  - `mdanchor::exportLinkTargets` (en `cloneForExport`, antes de `exportNames`) pone un ancla en cada
    encabezado al que lleve un enlace `#x`: en lo exportado no hay `findTarget`.
- **Corrector y diagramas**
  - Un resaltado entero se rehace con `rehighlightAll` (`highlight/rehighlight.h`), nunca con
    `rehighlight()` a secas: Qt recoloca el documento en cada párrafo que cambia y el coste es
    cuadrático.
  - `mdspell::wordsIn` (`spell/spellblock`) decide qué palabras de un párrafo se corrigen, para el
    subrayado y para el menú. Mira el texto entero y no los fragmentos, porque una palabra puede estar
    repartida entre varios. Lo que no se deba corregir se añade ahí.
  - `SpellController`: hay uno por pestaña, pero el diccionario personal, lo ignorado, los avisos
    dados y los diccionarios descargados son comunes (`s_all` y los demás estáticos).
  - `DictionaryInstaller` guarda con `mdspell::downloadName`, la variante que de verdad se baja, no
    con el idioma pedido: un en_US guardado como en_GB taparía al bueno.
  - Diagramas e historial: Qt no puede unir el cambio de una preview (`joinPreviousEditBlock`) a una
    letra tecleada, que no forma bloque de edición. `DiagramController::m_steps` apunta dónde quedan
    esos pasos sueltos y `followHistory` los salta al deshacer y rehacer. Con la previsualización
    apagada, lo que repone el historial se oculta (`QTextBlock::setVisible`) en vez de borrarse, que
    impediría rehacer.
  - Diagramas y documentos ajenos: ni PlantUML ni Mermaid salen a la red ni abren archivos.
    `mddiagram::opensOtherFiles` rechaza la fuente; en Mermaid deshace antes entidades y escapes, y
    mira también el texto sin deshacer. A Mermaid no se le puede cortar el acceso a los archivos: con
    las imágenes desactivadas en Chrome, mmdc se queda esperándolas.
  - PlantUML lleva `PLANTUML_SECURITY_PROFILE`, un proxy inexistente y `SERVER_NAME` (con él Graphviz
    no abre imágenes). El de Debian 13 (1.2020.02) ignora el perfil, así que en las versiones de 2020
    o anteriores las macros se expanden antes con `-preproc` (`expandPlantUml`) y se comprueba y se
    dibuja el resultado. Lo que sigue a `@startuml` se quita: es el nombre del archivo de salida, y
    puede llevar una ruta.
  - A la herramienta de un diagrama se le pide que acabe (`terminate`) sin ser hija de nadie: matada,
    mmdc deja su Chrome abierto, y el destructor de `QProcess` mata.
- **Bloques de Markdown: código, HTML, entidades y sangrías**
  - `mdadmonition::titleColor`: el color del título de un aviso en el documento es el de una página
    blanca (papel y exportación). En pantalla lo pone el resaltador a partir de `SyntaxColors::page`,
    que rellena `ThemeController`: si está vacío, se ve el del documento.
  - `mdentity` (`htmlentities`) decodifica las entidades **antes** de `setMarkdown`: Qt las inserta
    con `insertHtml`, que rompe el bloque y el formato. Un signo de Markdown decodificado viaja
    disfrazado (`mdsigns`). El rótulo de un enlace por referencia se decodifica igual en su definición
    y donde se usa: si no coinciden letra a letra, Qt descarta la dirección.
  - Tras un bloque de código sangrado, el escritor de Qt se queda en modo código hasta el final: no
    escapa y pierde los `>`. Por eso `replaceIndented` cambia el grupo entero por un trozo de
    `mdhtml::placeholder`, y `mdseparator::insert` tiene que ir antes.
  - `mdfence::insideList(lines)` es la versión lineal, para todas las líneas a la vez; la de una sola
    línea (`insideList(lines, i)`) retrocede, así que no se puede llamar en un bucle sobre todo el
    documento.
  - `joinContinuations`: Qt abre una valla o una cita aunque la línea esté a más de tres columnas
    dentro de un párrafo, donde CommonMark dice que es texto. Quién sigue a un párrafo lo decide
    `indentedCode`: una fila de tabla y un título subrayado no lo son, y lo de una nota al pie va
    cuatro columnas dentro. Equivocarse ahí pierde texto con solo abrir y guardar.
  - Las columnas de una sangría se miden con `mdfence::columnsOf`, nunca desde cero tras el prefijo de
    la cita: la parada de un tabulador depende de la columna real de la línea.
  - Un bloque de HTML de los que acaban en una línea en blanco (`<div>`, `<table>`…) puede llevar
    alguna si se ha escrito en el editor. Se guarda tal cual (`settled`), y al reabrirlo ya son varios
    bloques.
  - `FormatController::changeListIndent` mueve el elemento con lo que cuelga de él. Qué cuelga se saca
    de los niveles (`belongsTo`), porque Qt no anida las listas en el documento.
  - Quien inserte o quite muchos trozos en un documento lo hace dentro de `beginEditBlock` y
    recorriendo cada párrafo de atrás adelante, no con `QTextDocument::find` en bucle: este copia el
    párrafo entero en cada hallazgo, y uno largo cuesta un tiempo cuadrático.
- **Fórmulas**
  - `mdmath::releaseStrays`: lo escrito o soltado junto a una fórmula puede heredar su formato, y
    entonces se perdería con ella. Quien recorra los grupos de fórmulas de un documento para
    escribirlo en otro formato lo llama antes, en una copia; no cambia ninguna posición. Al insertar
    junto a una fórmula se usa `plainFormat`, y toda orden que cambie una selección pasa antes por
    `wholeFormulas`.
  - `findMath`: lo que hoy se guarda igual depende de qué se toma por fórmula, porque el texto se
    escapa y el TeX no. Por eso un `$` tras un espacio solo deja de cerrar si no hay órdenes de TeX
    por medio, y unos `$$` con líneas en blanco dentro se juzgan por su sitio y su contenido
    (`isFormulaApart`). Tras tocarlo, comparar el guardado de documentos reales antes y después.
  - `mdmath::escapeLooseDollars` va en `documentMarkdown` detrás de `mdemphasis` y `mdsupsub`: compone
    la línea con las marcas ya puestas, y sin ellas se equivoca en los dos sentidos.
  - Una señal (`mdsigns`) que se inserte junto a unos asteriscos va detrás del punto que precede al
    código, no delante: si no, para el lector de Markdown esas marcas ya no están junto a un signo de
    puntuación y dejan de valer.
  - `FocusEditor::createMimeDataFromSelection` amplía la selección real a las fórmulas enteras, no
    solo lo copiado, porque es lo que Qt borra después al cortar o arrastrar. Lo que llega por método
    de entrada no pasa por `handleMathKeyPress`: su tratamiento está en
    `FocusEditor::inputMethodEvent`.
  - `handleMathKeyPress`, además de impedir que se escriba dentro de una fórmula: en su borde solo
    limpia el formato y deja pasar la tecla; con una selección, la amplía a las fórmulas enteras; Intro
    o Tab dentro de una van detrás de ella; y el borrado por palabras se para en ella.
- **Diagramas y tablas**
  - Previews de diagramas: todo lo que inserte texto en el WYSIWYG sin pasar por las teclas debe
    llamar antes a `DiagramController::prepareInsertion` (`EditorStack::insertPlainText` ya lo hace;
    `InsertController` y `FormulaController` emiten `aboutToInsert`). Lo que reescriba la selección
    llama a `prepareRewrite` con el bloque de edición ya abierto: quita las previews, y tiene que
    deshacerse en el mismo paso. Deshacer y rehacer van por `DiagramController::stepHistory`. Lo que
    se escriba en una preview por otra vía se conserva al guardar (`removeContent`), pero queda en el
    bloque de la preview.
  - `QTextEdit` se queda con Ctrl+Z, Ctrl+X y Ctrl+V antes que las acciones del menú (acepta su
    `ShortcutOverride`): lo que cambie esas órdenes hay que ponerlo en la acción y en el manejador de
    teclas.
  - `mdhardbreak::isLoneSign`: un signo suelto antes de un salto forzado es texto si lo sigue una
    barra (`-\`). Con dos espacios es un elemento vacío o el subrayado de un título, salvo si sigue a
    un párrafo de su mismo elemento y no puede interrumpirlo (`staysInParagraph`: `*`, `+` o un número
    solos, o cualquier número que no sea el 1). Al cargar y al guardar se decide con las mismas
    funciones.
- **Sesión, instancias y archivos en disco**
  - Varias instancias: el nombre de una instancia es la ruta de su socket, en la carpeta del registro
    (en Windows, un nombre): con un nombre a secas Qt lo pone en la carpeta temporal, que puede ser
    otra en cada proceso. Las rutas de socket tienen un límite de unos 100 bytes; si no cabe se usa el
    nombre.
  - Varias instancias: `queryOpen` ya no existe. `deliverPaths` entrega a la última que CONTESTA, pero
    mientras quede una ruta sin dueño y una instancia callada la espera hasta 4,5 s: puede estar
    cargando ese mismo archivo, y dárselo a otra lo abriría dos veces. Si no contesta ninguna, a los 5
    s las rutas las abre quien llama. Lo que confirma es `kReply`: el sistema acepta los datos aunque
    el proceso esté colgado.
  - Varias instancias: `otherInstancesAlive` es ahora `earlierInstancesAlive`: solo cuentan las
    anteriores en el registro, para que de dos arrancadas a la vez una se quede la sesión.
    `m_skipSessionSave` es `m_keepSessionIfEmpty`: la sesión guardada es de otra ventana, y esta no la
    pisa con una lista vacía.
  - Cambio de idioma: las pestañas abiertas y `m_keepSessionIfEmpty` pasan a la ventana recreada en
    `languageChangeRequested` → `relaunchSession`. No leer ahí `AppSettings::openFiles`: puede ser la
    sesión de otra ventana.
  - Varias instancias: lo que quede en el buzón al volver de `app.exec()` se atiende relanzando el
    programa (`SingleInstance::stop`, `relaunchArguments` y el final de `main`), también si es una
    petición sin rutas.
  - Borradores: llevan el front matter delante del cuerpo, como el archivo. `loadRecoveredDraft`
    devuelve si lo recuperado ya tiene copia nueva; si no, no se puede borrar el viejo. Uno más viejo
    que su archivo (`Draft::outdated`) se abre sin título.
  - Vigilancia del disco: la instantánea son los bytes que `DocumentIo` leyó o escribió (`diskBytes`),
    nunca otra lectura. En `onDiskExternalChange`, `setSuspended(false)` va lo último: puede abrir
    otro aviso ahí mismo.
  - «Modificado»: `isModified()` cuenta también un archivo convertido y sin guardar y lo marcado con
    `markDifferentFromDisk`; para saber si recargar perdería algo está `hasUserChanges()`.
  - Textos de Qt: CMake empotra los `qtbase_*.qm` en `:/i18n` y los carga `mdlang::loadQtTranslation`.
    Qt no tiene rumano: los botones estándar están en `kStandardButtons` (`langtag.cpp`) para que
    lupdate los lleve a nuestros `.ts`, en inglés de origen; al añadir un botón estándar nuevo hay que
    ponerlo ahí. En Debian los `.qm` vienen en `qt6-translations-l10n`; sin ellos CMake avisa.
- **PDF e impresión**
  - Sustituye en «Exportación e impresión» lo que se dice de las dos ramas (`doc->print`,
    `drawContents`) y de `clampImagesToWidth`/`bakeImageResources` en `renderToPrinter`: PDF,
    impresión y vista previa van siempre por `mdexport::paintPaginated`, con y sin número; no volver a
    `QTextDocument::print()`, que numera siempre y pone sus propios márgenes. Modifica el documento
    para ajustarlo al papel: hay que darle un clon nuevo cada vez.
  - Qt lleva a la resolución de la impresora las letras, las listas, las imágenes y los márgenes de
    arriba y abajo de un bloque, pero no los de los lados: solo esos se escalan en `fitBlocksToPaper`.
    El pintor de un `QPrinter` parte ya de la esquina de la zona imprimible.
  - La vista previa graba cada hoja en un `QPicture` y la repite en un pintor con la tinta del tema.
    El lápiz negro, al ser el de partida, no se graba: por eso `paintPaginated` pone antes otro color
    en cada hoja.
  - `mdimagefit::availableWidth` (`editor/imagefit`) es la única regla de cuánto puede medir una
    imagen según esté en una lista, una cita o una celda. La usan `ImageObject` (pantalla) y
    `clampImagesToWidth` (papel). Qt la pregunta por cada imagen en cada maquetado, así que lo medido
    de cada tabla se guarda en `ColumnNeeds` mientras no cambien la revisión del documento, su letra
    ni el zoom: sin eso, una tabla de 300 filas con imágenes tardaba 27 s en abrirse.
  - No pedir `documentLayout()` a un clon de exportación antes de terminar de modificarlo: eso crea la
    maqueta, y cada cambio posterior la rehace entera (el PDF de una tabla de 300 filas con imágenes
    pasó de 0,2 a 49 s).
  - `cloneForExport` no copia los colores de pantalla: resalta el clon con los del tema claro
    (`mdtheme::highlighterColors`), y solo si el documento de origen tiene un `CodeBlockHighlighter`.
    En un `.txt` o una página web `==` no es una marca. (Sustituye a `bakeCodeHighlighting`.)
  - Para exportar una selección se pasa el cursor a `cloneForExport`, que recorta el clon ya coloreado
    (`keepOnly`); insertar el fragmento en un documento vacío pierde los números de las listas, los
    colores y el formato del primer bloque. Una selección dentro de un solo párrafo sale a propósito
    sin lista, cita ni bloque de código; para llevárselos tiene que incluir el final de la línea. Lo
    seleccionado se pide a `ExportController::selectionClone`, que mira el editor activo, el de fuente
    incluido.
  - `src/export/`: añadir `exporttext` (`mdexport::toPlainText`, texto plano con listas, casillas,
    imágenes y tablas); no usar `QTextDocument::toPlainText()` para exportar. `tst_exportcontroller`
    prueba la exportación desde la ventana real y contesta a los diálogos.
- **LaTeX**
  - LaTeX, fórmulas: el TeX se escribe con `latex::formula` (signos en órdenes) y `latex::mathMode`
    (delimitadores y entornos), nunca con `wrapTex` directo. En una celda o un encabezado no cabe una
    fórmula en su propia línea: va como `$\displaystyle …$`. `unicodeToLatexMath` es para dentro de
    una fórmula; `unicodeToLatex`, para la prosa.
  - LaTeX, imágenes: se preparan en una carpeta temporal y llegan a su sitio después de escribir el
    .tex (`writeLatex`). Un `<nombre>-imgN` que ya existe solo se sustituye si está, con la misma
    huella, en la lista que el .tex anterior lleva al final (`% md-editor: archivo sha256`). Que el
    .tex lo cite no basta: también cita imágenes del usuario. Si se cambia ese formato, las
    exportaciones anteriores dejan de reconocerse como propias.
  - LaTeX, tablas: `columnsOf` mide en «letras» de 11 puntos, y `sizes` y `kTableFonts` van en
    paralelo.
  - LaTeX, hebreo y árabe: XeTeX y LuaTeX no aplican el algoritmo de Unicode, solo obedecen a
    `\textRL` y `\textLR`, así que el sentido lo calcula `latex::directionLevels` sobre el párrafo
    entero y `escape` no sabe nada de él. El cambio de sentido va por fuera de los formatos y de los
    enlaces (`turnTo` en `inlineLatex`), y cada paréntesis se escribe reflejado y suelto
    (`kMirrored`). Un texto que no es de un párrafo va por `directedText`. El paquete `bidi` no está
    en todas las instalaciones.
  - `mddiagram::removePlaceholders` quita solo los avisos de diagrama. `toLatex` no pasa por
    `cloneForExport`, así que lo que se quite allí hay que quitarlo también en `latexOf`.
- **Listas, citas y separadores**
  - `mdfence::indentedCode` da además, por línea, dónde está dentro de sus listas (`Place`: `content`,
    `inner`, `host`, `afterText`, `deep`). Quien necesite saber en qué elemento va una línea del
    fuente lo toma de ahí y no lo calcula por su cuenta. Una línea con `deep` es texto del párrafo de
    antes, empiece como empiece (`#`, `***`, `- [ ]`): no se le pone ninguna marca.
  - `mdnestedheading` lee y escribe también las rayas (`---`) de dentro de una lista o una cita, y los
    encabezados que no son lo primero de un elemento. Un subrayado solo vale en la misma cita y el
    mismo elemento en los que empezó su párrafo.
  - La línea en blanco que se ponga delante de una cita que se abre va fuera de ella: Qt lee mal una
    cita que empieza por un `>` a secas.
  - `mdseparator::splitNestedItems` separa al cargar `- - a` en dos líneas, y una viñeta o una tarea
    vacías llevan `kItemFiller`: Qt no las lee. Nada de eso se hace en una línea que `indentedCode` dé
    por código.
  - `mdseparator::splitRules`: el texto escrito en el bloque de una raya se guarda como párrafo encima
    de ella. Qt lo perdía.
  - En una celda no entran bloques: lo que inserte contenido en el editor mira
    `mdrichpaste::hasBlocks` y, si los hay, usa `insertInline`; las órdenes de insertar bloques avisan
    con `InsertController::refusesBlock`.
  - La ruta de un archivo elegido en disco pasa por `mdrender::encodedPath` antes de escribirse como
    destino, y el texto alternativo de reserva se saca antes de codificarla. `imageMarkdown` no lo
    hace porque también recibe direcciones ya escritas (las de Pandoc, las URL).
  - `tst_blockediting` edita con las teclas y órdenes de verdad y comprueba lo que se guarda. Lo que
    se estropee al editar va ahí; lo que se estropee al abrir y guardar, en `tst_realdocuments`.
- **Diálogos, búsqueda y esquema**
  - Búsqueda (`mdfind`): recibe `QTextDocument::toRawText()`, no `toPlainText()`, que convierte en
    saltos los bordes de las celdas; `mdsentinel::isFrameMark` los reconoce, y ninguna coincidencia
    los cruza, porque reemplazarla borraría la tabla.
  - `EditorStack::m_searchMatches` guarda posiciones, no cursores: Qt recoloca en cada edición todos
    los cursores que un documento ha llegado a tener, aunque ya no existan. Las mueve `mdfind::shift`
    hasta que se recuenta.
  - `mdoutline::headingsOf` da el título para leerlo (con el texto alternativo de las imágenes y las
    fórmulas en texto). El fragmento de un enlace (`mdanchor`) sale del texto del bloque, sin eso.
  - Quien inserte como texto algo que puede llevar `<`, `$…$` o `^…^` tiene que ponerle a esos signos
    `mdescape::LiteralMarkerProperty` (como `mdoutline::tableOfContents`): al guardar no se escapan
    solos, a propósito, y al reabrir serían HTML, una fórmula o un superíndice.
- **Empaquetado y guiones**
  - `tst_help` compara las rutas en negrita del manual («**Ver → Tema**») y las órdenes que cita
    sueltas con los menús traducidos: al cambiar el texto de una acción o su traducción hay que
    cambiar también los diez manuales. Cada ruta se escribe entera y sin agrupar («**Formato →
    Aumentar sangría** y **Disminuir sangría**»).
  - `tst_scripts` (`tests/check-scripts.sh`) ejecuta build.sh, install.sh, fetch-dictionaries.sh,
    check-qt-plugins.sh y check-translations.sh con cmake, curl y lupdate de pega. En los guiones que
    corren en macOS (bash 3.2), un array que pueda estar vacío se expande como `${a[@]+"${a[@]}"}`.
  - `install.sh` y `build.sh` comparten `build/` y la configuran como Release; `cmake -S . -B build` a
    secas compila sin optimizar.
  - `install.sh` con sudo compila con el usuario (`runuser`) y solo copia como root, pero únicamente si la
    carpeta del código es suya: mirar si puede escribir en ella no vale, porque en un disco de Windows o
    en una carpeta de grupo puede, y luego falla. Sus pruebas usan órdenes de pega; para probarlo como
    root de verdad sirve un contenedor sin red con `SUDO_USER` puesto.
  - Los pasos de humo de release.yml arrancan con el plugin de plataforma real y sin las variables del
    Qt del runner. Los plugins que solo se cargan al usarse (SVG, JPEG) los comprueba
    `scripts/check-qt-plugins.sh`: si el programa pasa a necesitar otro, hay que añadirlo a su lista.
  - El código no usa QtSvg, solo su plugin. En macOS se enlaza de todos modos, y en Linux se pide con
    `EXTRA_QT_MODULES`, porque las herramientas de despliegue solo copian ese plugin si ven el módulo.
- **Enlaces, énfasis y saltos**
  - `mdlinkscan` (`markdown/linkscan`) es el único sitio que busca en el fuente enlaces, imágenes,
    definiciones y direcciones sueltas, con las reglas de CommonMark y GitHub. No volver a hacerlo con
    expresiones regulares ni contando corchetes. `masked` da el texto con el código tapado y las
    mismas posiciones.
  - Un rótulo sacado del fuente puede llevar dentro el `>` de la línea siguiente de una cita: se
    compara con `mdlinkscan::normalized` y se escribe con `singleLine`, no con `simplified()`.
  - Una dirección suelta llega hasta el primer espacio, también si lleva signos no ASCII, como en
    GitHub. Como se guarda entre `<>`, cortarla antes la deja llevando a otra página.
  - Todas las imágenes, y las direcciones que son su propio texto, las escribe `mdlink`
    (`replaceImages`, `replaceAddresses`) con `mdhtml::placeholder`. Qt no las ve.
  - Un enlace sin texto es un carácter objeto de `mdanchor` (`AnchorObjectType`) con su Markdown en
    `SourceProperty` y sin `NameProperty`: quien recorra las anclas tiene que contar con que el nombre
    puede estar vacío.
  - Quien sustituya un trozo del documento por otro (fórmulas, superíndices, marcas) le deja el enlace
    con `mdlink::linkOnly`, o el enlace se parte.
  - Qt lee `__` como subrayado. `mdemphasis::protectUnderscores` empareja los `_` antes de cargar, y
    `renderStrong`, que va antes de `mdlink::render`, pone la negrita.
  - Las definiciones de enlace sin usar van en un bloque con `mdhtml::BlockProperty`
    (`mdhtml::isDefinitions`), y la exportación las quita. Solo van juntas en un bloque las seguidas
    del mismo sitio: no las de otro elemento de lista u otro nivel de cita.
  - `mdsentinel::kNotFirst` (U+FFFE) va al guardar delante de un `-`, `+`, `*`, `#` o número que no
    empieza la línea. Qt escapa el primer signo de cada fragmento y de cada línea que parte. La quita
    `mdwrap::remove`.
  - `escapeLooseDollars` compone cada párrafo como quedará en el archivo y le pasa `findMath`: lo que
    salga como fórmula sin serlo se escapa.
  - Las `~` se emparejan con `mdsupsub::tildesIn`, al cargar y al guardar: el lector de Qt empareja
    más que GitHub.
- **Ventana y menús**
  - `editor/selectiontext` (`mdselection`): toda orden que cambie el texto seleccionado en el WYSIWYG
    va por `transform` o `sortLines`, nunca por `insertText(selectedText())`, que da a todo el formato
    de lo último (si es una fórmula, se guarda solo ella). Con `Code::Keep` no se tocan el código, las
    etiquetas de HTML ni las direcciones (`mdurl::addressesIn`), que en el documento son texto
    corriente y se buscan en el párrafo entero. `sortLines` escribe las líneas detrás y luego quita
    las de antes: una `QTextList` que se queda un momento sin elementos desaparece. `belongsTo` (qué
    cuelga de un elemento de lista) vive ahí, y lo usa también `FormatController`.
  - «¿Hay cambios sin guardar?» se pregunta con `EditorStack::hasChanges()`, que suma lo escrito en la
    vista de código sin volcar; `DocumentIo::isModified()` a secas no lo ve. `m_sourceDirty` se quita
    con `SplitViewController::clearSourceDirty()`, que avisa: los avisos del propio volcado salen con
    él todavía puesto, y la pestaña se quedaría marcada.
  - Archivo borrado por otro programa: `DocumentIo::setMissingOnDisk` lo hace contar como modificado,
    pero no entra en `hasUserChanges()`, para que si vuelve cambiado se recargue sin preguntar.
    `DiskWatcher::returned` avisa de que ha vuelto.
  - Comparar rutas de archivos abiertos: `mdfile::sameFile` (sigue los enlaces simbólicos), y
    `MainWindow::indexOfFile` para buscar su pestaña.
  - Una pestaña nueva toma los ajustes de las acciones del menú (`configureStack`), no de
    `AppSettings`, que otra ventana ha podido cambiar. `setEnabled(on, false)` en diagramas y
    corrector no guarda el ajuste.
  - Listas que se editan en un diálogo y se guardan enteras (snippets, plantillas): al aceptar,
    `mdsettings::merged` (`app/settingsmerge.h`) con lo que haya guardado en ese momento.
  - Atajos: las constantes de `QKeySequence` cambian con el escritorio y en algunos vienen vacías. Los
    que promete el manual se ponen con `shortcutsFor`; `tst_shortcuts` los comprueba con los esquemas
    de Windows, X11, KDE y GNOME. Nada puede usar Ctrl+Mayús con la tecla de `=` o `+`: es la del
    zoom.
  - Las letras de acceso repetidas se reparten solas al construir los menús
    (`mdcommands::makeMnemonicsUnique`), así que no hay que cuadrarlas en los .ts. Un texto que no sea
    del programa va a un menú o a una pestaña con `mdtext::escapeMnemonic`.
  - Lo que se guarde de una pestaña antes de abrir un menú o un diálogo va en un `QPointer`: con él
    abierto, la pestaña puede pasar a otra ventana. El buzón de `main()` espera también mientras haya
    un menú desplegado.
  - Lo que un menú ponga al día en `aboutToShow` hay que pedirlo también en `commandPalette()`, que no
    abre los menús.
- **Formato y listas**
  - `mdblock::admitsBlocks(bloque)` dice si un bloque puede ser encabezado, lista o código: no en el
    código ni en una celda. Toda orden o regla de entrada que cree un bloque lo consulta, y
    `updateActions` desactiva sus acciones con lo mismo. Las que solo dan formato en línea y no valen
    en el código van en `FormatController::Actions::inlineOnly`.
  - Las órdenes de `FormatController` sobre una selección van bloque a bloque y cambian solo lo suyo:
    un `setBlockFormat` o un `createList` sobre toda la selección copia a todos el formato y el nivel
    de uno. Los bloques salen de `changeableBlocksIn`, que se salta los párrafos vacíos que Qt deja
    junto a una tabla.
  - `QTextDocumentFragment` no lleva el formato del primer bloque si la selección es de un bloque
    entero, e `insertFragment` no une un primer bloque que sea elemento de lista. Lo arreglan
    `selectionToMarkdown` y `repairFirstBlock` en `blockconstructs.cpp`.
  - Poner o quitar un encabezado pasa por `setHeading` (`formatcontroller.cpp`), que lleva la cuenta
    de la negrita propia con `ExplicitBoldProperty`. Así que la limitación de la negrita a mano en un
    encabezado ya solo vale para la que se ponga cuando ya es encabezado. Después hay que llamar a
    `matchTypedFormat`, o lo que se escriba seguirá en negrita.
  - `QTextEdit::textCursor()` y sus copias responden en `charFormat()` con el formato de lo que se
    vaya a escribir. Para saber el del texto que hay, un `QTextCursor` nuevo sobre el documento.
  - Qt deja `marker()` (la casilla) en los párrafos que van detrás de una tarea aunque no sean de la
    lista. `mdtask::clearStrayMarkers` lo quita al cargar, pero editando puede volver a aparecer: un
    bloque es una tarea solo si además tiene `textList()`.
- **Vistas y vista previa**
  - `mdresource` (`view/localresource`): única vía para cargar lo que cita un documento (imágenes,
    CSS), en el editor, la vista previa y la exportación. Los clones no pasan por
    `FocusEditor::loadResource`, así que `cloneForExport` llama a `guardImages`, que deja lo peligroso
    ya resuelto como recurso explícito. Con un recurso nulo Qt abre el archivo por su cuenta, y con
    cualquier otra cosa lo guarda en su caché: lo prohibido es `blockedImage()`, y lo que falta, nulo,
    para que aparezca cuando se cree. Sin dirección base (documento sin guardar) las rutas llegan sin
    esquema, y Qt las lee como archivos igualmente: por eso todo pasa por `located`.
  - `mdsvg`: ningún SVG llega a Qt sin pasar por `render` o `image`. `svgcost` estima lo que tardará
    en pintarse; sus constantes están medidas con Qt 6.8. Tras tocarlo hay que comparar con muchos SVG
    reales (`/usr/share` tiene miles), porque es fácil rechazar mapas y gráficas legítimos. Las
    medidas de `width` y `height` siguen las rarezas de Qt (`pt` sin `viewBox` va a 1,25; `em` no
    cuenta): lo vigila `sizeUnits`. El contorno de un texto lo dibuja Qt a tamaño 100 y luego lo
    escala con su trazo (`textPen`).
  - `mdgzip` (`view/gunzip`): descompresor propio para los `.svgz`, porque Qt no ofrece ninguno con
    tope de tamaño.
  - Vista dividida: `m_syncedMarkdown` es el Markdown de la última vez que los paneles coincidieron.
    El documento avisa también de cambios de presentación, y sin esa comparación se rehace el panel de
    código. En dividida se vuelca con `replaceBody` (se puede deshacer, hasta `kMaxUndoableText`); en
    código a pantalla completa, con `setBodyMarkdown`.
  - El texto del panel de código se saca con `SplitViewController::sourceText()`, nunca con
    `toPlainText()`. Con el front matter delante, `sourceWithFrontMatter()`: el que se escribe en el
    panel está en él (`m_frontMatterInSource`), y el que traía el archivo no.
  - Lo que cambie el documento con un botón mientras el foco puede estar en el panel de código hace
    antes `m_editor->setFocus()`, que vuelca lo pendiente. `FocusEditor::dropEvent` hace lo mismo.
  - `mdhtmlpage::prepared` es lo que hay que aplicar a una página antes de `setHtml` (tablas y
    etiquetas muy anidadas). Las etiquetas que no se cierran nunca tienen su propio tope
    (`kMaxUnclosed`): si contaran con las demás, lo bien escrito que viene detrás perdería el formato.
- **Importar y transformar**
  - Importar con Pandoc: va siempre con `--sandbox` (el documento puede ser de cualquiera), así que
    las imágenes de fuera del paquete quedan con su ruta y `repairImages(md, mediaDir, baseDir,
    folders)` las resuelve, mirando el disco para las de LaTeX sin extensión. Con `--sandbox`, un
    archivo que falta es unas veces un aviso (`skippedIncludes`) y otras un error que impide convertir
    nada (`neededFile`). `htmlTablesToMarkdown` va **antes** que `repairImages`: deja el `<img>` de
    las celdas para que lo convierta ella, y aplicarla dos veces codificaría la ruta dos veces.
  - La carpeta de las imágenes importadas se pide con `mdimport::freeMediaDirFor`, nunca con
    `mediaDirFor` a secas: Pandoc llama igual a las imágenes de todos los documentos.
  - `mdescape::literalCell` es la forma de escribir un texto ajeno en una celda de Markdown hecha a
    mano (CSV, tablas de Pandoc).
  - EPUB: `Book` mira el tamaño declarado antes de descomprimir; todo lo que se lea del ZIP va por
    ella. No protege de un ZIP que declare un tamaño falso. `withKnownSystem` cambia antes el sistema
    de origen de cada entrada: de los que Qt no conoce, `QZipReader` no da ni el nombre.
  - EPUB, anclas: son `c<capítulo>-<id>`, porque los `id` de dos capítulos pueden coincidir. No se
    usan los `anchorNames` que pone Qt (olvida los de `<aside>`, `<table>`, `<ul>`… o los deja en el
    párrafo anterior), sino los que `readable` escribe en la página, con el prefijo `md-editor:`,
    antes de `setHtml`. Una imagen solo conserva su último `id`, y por eso van todos en uno.
  - HTML a Markdown (`mdrichpaste::markCode`): Qt solo marca las líneas de un `<pre>` con
    `nonBreakableLines`, y así su escritor las separa. Se les pone lo que lleva un bloque de código
    del editor: `BlockCodeFence`, `BlockCodeLanguage` (aunque esté vacío) y `FenceIdProperty`.
  - `mdtidy::tidy`: dos listas seguidas solo se distinguen por el signo, así que un grupo con signos
    distintos no se uniforma. Tras tocarlo, comparar la estructura del documento cargado antes y
    después con documentos al azar.
  - `EditorStack::insertMarkdown` carga con `mdrender` (`protect`, `kMarkdownFeatures`,
    `renderPasses`): `QTextDocumentFragment::fromMarkdown` a secas se traga las etiquetas HTML y lo
    que las sigue.
- **Teclado y ratón**
  - `mdheading` (`editor/headingedit`): el tamaño y la negrita de un encabezado van en su texto, y Qt
    no los quita al partir o unir bloques. Lo que borre o sustituya una selección que pueda cruzar un
    encabezado va por `removeSelection` (en `FocusEditor`, `removeAcrossHeadings`), e Intro, por
    `splitBlock`. Ojo al ampliar una selección con `NextCharacter`/`PreviousCharacter` junto a una
    tabla: Qt selecciona la tabla entera.
  - Cortar y Eliminar del menú contextual (`SpellController::showContextMenu`) mandan su tecla al
    editor visual en vez de usar la orden de Qt, para pasar por los mismos manejadores de fórmulas,
    diagramas y encabezados.
  - `mdlinksafety` (`app/linksafety`): todo enlace de un documento que se dé al sistema pasa por
    `needsConfirmation`. Un archivo de otro equipo no se toca, ni con `QFileInfo::exists`, antes de
    preguntar: en Windows solo con eso ya se le manda el usuario a ese servidor.
  - `mdhit::covers` (`editor/hittest`): para saber si un clic cae sobre algo no basta
    `cursorForPosition`, que da la posición más cercana aunque el punto esté en el hueco de la
    derecha.
  - `SplitViewController::activeEditor()` en vista dividida es el último panel que tuvo el foco, no
    solo el que lo tiene: las órdenes llegan también desde la paleta, los menús y la barra de
    búsqueda.
  - `EditorStack::contentRevision()`: un `QTextCursor` guardado deja de valer cuando el documento se
    reescribe entero (`setBodyMarkdown`, `replaceBody`, cargar). Quien guarde uno, que compare la
    revisión.
  - `mdtext::smartTypography` mira también el carácter siguiente, lo que hay delante de las marcas de
    énfasis y si hay una comilla abierta en el párrafo, y `mdselection::transform` la llama por
    trozos: en la frontera entre dos formatos no ve nada de eso, y detrás de una raya cierra.
- **Insertar y copiar**
  - `mdlink::setLink`, `wholeLink` y `withoutLink` (`linktargets`) son la única forma de poner, buscar
    y quitar un enlace en el documento. No basta con `setAnchorHref(QString())`: Qt mira si la
    propiedad está, y escribe `[texto]()`.
  - `InsertController::leaveLinkFormat` hace con los enlaces lo que `leaveFormulaFormat` con las
    fórmulas: lo que se escribe en su borde va fuera. Escucha también `currentCharFormatChanged`,
    porque borrar hacia delante o recolocar el cursor en el mismo sitio no emite
    `cursorPositionChanged`.
  - `mdhtml::isBlock(block)`: el párrafo se guardará como HTML, y solo su texto. Lo que inserte ahí
    objetos o formatos tiene que escribir su fuente como texto.
  - El texto alternativo de una imagen abierta de un archivo conserva sus entidades sin decodificar
    (`&copy;`), y así se guarda. Con `mdlink::LiteralAltProperty` es el texto que se lee, y al guardar
    se le ponen las barras. Quien inserte una imagen con un texto del usuario pone esa propiedad.
  - Todo HTML del portapapeles se lee con `mdclip::read` (o con `htmlToMarkdown` al importar), nunca
    con `QTextDocumentFragment::fromHtml` a secas.
  - Qt solo marca como cita el primer bloque de un `<blockquote>`. En `richpaste.cpp`, `prepareHtml`
    da a cada uno un margen de 10000, y a cada raya de dentro una anchura igual, y `markQuotes` saca
    de ahí el nivel y los quita.
  - En `htmlToMarkdown`, `markLiteralTags` va antes de `prepare`: la importación de EPUB añade ahí
    anclas `<a id>` que sí son HTML.
  - Lo que se inserte como bloque aparte busca su sitio con `containerOf` (`insertcontroller.cpp`),
    que da la lista, la cita o el código enteros. Dos listas de viñetas seguidas necesitan viñetas
    distintas: con la misma, al reabrir son una.
  - `QImage::save(ruta)` no se entera de un disco lleno: las imágenes se codifican en memoria y se
    escriben con `mdfile::write`.
- **Pestaña del documento**
  - `mdtypography::styleFormats`: el interlineado y el borde de las tablas son de todo el documento, y
    se cambian en la colección de formatos de Qt (API privada, `qtextformat_p.h`: revisar al
    actualizar Qt), no con un cursor. Así no entran en el historial ni impiden rehacer. `EditorStack`
    lo llama en cada `contentsChange`, que llega antes de que Qt coloque el texto: lo que se inserte
    por cualquier vía no tiene que hacer nada. Sustituye a `styleTables` y `applyLineSpacing`, que ya
    no existen, y a la señal `tableInserted`.
  - Borde de las tablas: `setBorderCollapse(true)` hace que Qt dibuje solo los bordes puestos celda a
    celda. Por eso en el editor van sin unir y con `cellSpacing` -1, que deja un solo trazo. Ese -1 no
    puede salir del programa: `fixTableBorders` lo arregla en el HTML (exportado y copiado) y
    `frameCells` lo cambia en la copia que se imprime.
  - Comparar con lo guardado (`DocumentIo::isModified`, `hasChanges`) escribe el documento entero: no
    llamarlo desde algo que pase con cada tecla. `EditorStack::scheduleModifiedCheck` lo hace en las
    pausas a partir de 4000 caracteres, así que en documentos grandes `windowModifiedChanged` llega
    tarde; quien necesite saberlo ya, que llame a `hasChanges`.
  - Al reutilizar un párrafo para otro bloque hay que ponerle un formato limpio con `setBlockFormat`:
    `mergeBlockFormat` se suma al título, la cita o la lista que tuviera.
  - `mdmoveline::movedPosition`: que una posición esté en el borde de lo que cambia no quiere decir
    que su párrafo no se haya movido. Se mira el párrafo entero.
  - `setKeepPositionOnInsert` no vale para el ancla de un `QTextCursor`: un `mergeBlockFormat`
    posterior con ese cursor alcanza todo lo insertado.
  - Para que Qt reponga el cursor al deshacer, el `beginEditBlock` tiene que hacerse con una copia de
    `textCursor()`, antes de mover nada, y no con un `QTextCursor(doc)` nuevo.
  - `EditorStack::setActive`: las acciones de formato y de tabla son de la ventana; una pestaña que no
    se ve no las toca (`refreshFormatActions`, `refreshTableActions`).
  - `FocusEditor::setRoomBelow` (modo foco) alarga el recorrido de la barra de desplazamiento, así que
    su máximo no es ahí el final del texto.
- **Editor y pegado**
  - `mdclip`: lo copiado lleva un formato propio con el Markdown de la selección (`documentMarkdown`)
    y, aparte, lo que Markdown no guarda: los blancos de los extremos, si empieza o acaba en un salto
    de línea y si el primer y el último bloque están enteros. El HTML de fuera pasa por
    `htmlToMarkdown` y sigue el mismo camino. Un elemento nuevo del documento que se guarde bien se
    copia bien sin tocar nada.
  - `mdclip::insert` inserta bloque a bloque y no con `insertFragment` (salvo las tablas): este quita
    el formato al primer bloque, no mete los demás en la cita o la lista del cursor y añade un párrafo
    vacío delante de una lista. Lo que inserte Markdown en el editor visual va por
    `mdclip::fromMarkdown` e `insert`.
  - Un bloque que esté en una lista no puede ser a la vez código, cita ni regla: Qt no lo sabe guardar
    y parte la lista. El elemento se deja vacío y eso va detrás, con la sangría del elemento
    (`goesInside` en `mdclip::insert`), que es como se lee `-` con un bloque debajo.
  - Un bloque sin texto no siempre sobra: puede ser una regla, un elemento de lista vacío o una línea
    de código. Y si se borra el salto entre dos bloques vacíos, Qt conserva el formato del segundo.
  - Si se corta desde el principio de un bloque hasta dentro de otro, Qt deja el hueco con el formato
    del último. Por eso cortar y pegar en el mismo sitio no siempre puede devolver lo que había. Los
    casos que sí están en `everyCutCanBeUndoneByPasting`.
  - En un bloque de código o de HTML (`mdclip::isLiteral`) solo se pega texto. La excepción es el
    documento entero recién vaciado, que puede quedarse en una línea de código vacía: lo dice
    `FocusEditor::justEmptied`, no que el documento esté vacío, porque ese bloque también puede ser
    uno que se acaba de crear.
  - `mdclip::Piece::ownBlock`: un título suelto insertado en medio de un párrafo (un snippet) va en su
    propio bloque; pegado de una página, es texto del párrafo.
  - Rodeos de Qt y tiempo: las pasadas de `mdrender` y `documentMarkdown` recorren cada párrafo una
    vez, de atrás adelante y dentro de un `beginEditBlock`. Qt repasa el fragmento entero en cada
    línea que escribe, y por eso `mdwrap::insert` parte los muy largos con `PieceProperty`.
- **Tablas de Markdown**
  - `mdtablescan`: el código en línea de una fila se busca celda a celda, salvo que la fila tenga más
    barras que columnas la tabla (alguna es de un código sin escapar): partirla perdería la última
    celda. Qt lee como tabla lo que tenga rayas debajo aunque no cuadren las columnas; si la cabecera
    tiene más, `protect` escapa las rayas.
  - `mdtablescan::columns`: una tabla acaba donde cambia la cita o el elemento de lista, y en un
    título pegado debajo (Qt lo leería como otra fila: `protect` pone una línea en blanco antes).
  - Énfasis: la negrita `**` de una cabecera de tabla viaja al cargar con las señales de `__`
    (`mdemphasis::protectMarks`), porque Qt pone toda la fila en negrita y no se distinguiría. Una
    señal acaba en letra: si al lado hay un `_`, lleva además un punto (`kStrongBefore`,
    `kStrongAfter`), o esa cursiva no valdría. `kBoldHeader` ya no existe.
  - `mdnestedheading` escribe también los encabezados sin texto, estén donde estén: Qt no acaba su
    línea. Y `QTextDocument::clone` le quita el nivel al primer bloque si está vacío
    (`restoreFirstItem`). Al cargar corre antes que `protectMath`, así que tiene que saltarse él las
    líneas de las fórmulas (`formulaLines`).
  - `documentMarkdown` divide las celdas de varias filas y aplana las tablas anidadas en la copia:
    quien entregue HTML no tiene que hacerlo antes.
  - Una fila nueva se inserta con `mdtable::insertRow`, nunca con `insertRows` o `appendRows`: la
    alineación se guarda a partir de la primera fila de datos.
  - En `documentMarkdown`, `restoreLoose` va antes que `joinBlankLines`: con su marca entre la viñeta
    y la valla no se reconoce el bloque de código.
- **Listas con citas y vista de código**
  - `mdseparator::splitItemBlocks` (al cargar, lo primero de todo) y `joinItems` (al guardar, lo
    último, con el texto ya partido en líneas) son pareja: Qt no lee una cita o una tabla en la línea
    de la viñeta. El elemento queda vacío con `kItemFiller`: uno si sigue una cita, dos si es una
    tabla (`TableItemProperty`). Esa marca la quita `joinItems`, no `mdwrap`. En un elemento sin texto
    no puede quedar una línea en blanco tras la viñeta: para CommonMark, lo de debajo ya no es suyo.
  - Una línea en blanco que se añada al cargar dentro de una cita se escribe con `mdfence::blankLine`
    sobre el prefijo de la línea, nunca con `trimmed()`: sin la sangría, la cita y lo que sigue salen
    de su elemento de lista.
  - Una tabla dentro de un elemento de lista queda fuera de la lista en el documento de Qt: si el
    elemento lleva algo más detrás, también sale.
  - `mdfence::Tracker::feed` recibe además la columna del elemento (`Place::content`): con ella, una
    valla sin cerrar acaba donde acaba su elemento. Quien recorra líneas de una lista tiene que
    pasársela.
  - `mdsource::syntaxIn` (`markdown/sourcesyntax`) dice qué partes de un Markdown sin renderizar no
    son prosa. Toda orden que cambie el texto en la vista de código sin querer tocar la sintaxis se lo
    pasa a `mdselection::transform`, con `SplitViewController::sourceSyntax()`, que descuenta el front
    matter.
  - `mdsigns::kLikeLetter` es una señal que para las marcas de énfasis de al lado cuenta como una
    letra (las demás cuentan como un punto): va entre una marca y el `<` o el `>` que se le añade a
    una dirección suelta.
  - Una dirección que lleva `>` no puede ir entre `<>`: `mdlink::replaceAddresses` la escribe como
    `[texto](dirección)`.
  - `mdurl::addressesIn` reconoce direcciones sin esquema. Sin ruta, solo en ASCII y con el final en
    minúsculas: «hola--adiós.Luego» es una frase a la que le falta un espacio.
- **Ventanas y «Volver»**
  - Varias instancias: el registro y los sockets van en la misma carpeta (`privateRegistryDir`), que
    tiene que salirles igual a todos los procesos: nunca sale de `QDir::tempPath()` en Linux o macOS
    si `/tmp` sirve. Si la de ejecución es inventada por Qt o no caben en ella los sockets
    (`fitsSockets`), es `/tmp/md-editor-<usuario>`. Sustituye a «si no cabe se usa el nombre»: eso ya
    solo pasa si no hay ninguna carpeta con garantías.
  - `MainWindow::isOpenElsewhere` pregunta también a las demás instancias
    (`SingleInstance::isOpenInAnother`) y puede esperar hasta 1,5 s si alguna está colgada: solo para
    órdenes sueltas como «Guardar como», no para algo que se llame a menudo.
  - Una preview de diagrama oculta (`QTextBlock::isVisible()` falso) no se exporta, y
    `QTextDocument::clone()` no copia esa marca: quien clone el documento para exportarlo llama antes
    de nada a `mddiagram::markHiddenPreviews(doc, clon)`, con los números de bloque aún iguales.
  - «Volver» (`MainWindow::Place`): el `QTextCursor` guardado solo vale si el documento no se ha
    reescrito; si no, el sitio se busca por el texto de entonces con `mdmoveline::movedPosition`, que
    recibe `toRawText()` (no `toPlainText()`) y cuenta cada celda de una tabla como un párrafo.
- **Diccionarios, EPUB y SVG**
  - EPUB (sustituye lo que se dice de `Book` y `withKnownSystem`): `Book` lee el directorio del ZIP
    por su cuenta y descomprime con `mdgzip::inflated`, que tiene tope. No usar `QZipReader` con un
    archivo ajeno: descomprime sin límite aunque el ZIP declare un tamaño pequeño, y de los sistemas
    que no conoce no da ni los nombres.
  - `mdgzip` sirve también para datos `deflate` a secas (`inflated`), no solo para `.svgz`.
  - `svgcost`, filtros: el coste es el de los píxeles de la zona que rehacen por el de sus pasos
    (`filterStepCost`, medido con Qt 6.8). Qt no recorta esa zona al dibujo, y no aplica el filtro si
    necesita más de 256 MB. `closeBox` (`svgimage.cpp`) lleva lo que ocupa cada elemento en
    `Level::box`; sin valor significa que no se sabe (texto, imagen, un `<use>` con trazo o de algo
    que viene después) y se cuenta el dibujo entero. Para Qt, un grupo ocupa también lo que tiene
    dentro sin dibujarse (`display:none`, `defs`). Tras tocarlo, comparar con los SVG de `/usr/share`
    que tengan `<filter`.
  - `svgcost`, hojas de estilo: que una regla coincida no quiere decir que Qt la aplique (`@media`,
    selector compuesto, `<style>` detrás del elemento, otro `type`). Por eso `display:none` solo vale
    en un atributo o en `style`, y una regla insegura puede encarecer un elemento pero no abaratarlo
    (`sure` en `setProperty`). En un `style`, Qt no lee nada de lo que va detrás de algo mal escrito.
  - `svgcost`, unidades: Qt solo hace caso a `in`, `cm`, `mm` y `pt` en el `width` y el `height` de un
    `<rect>`, en el `x` y el `y` de un `<use>` y en la zona de un filtro (`sideOf`); en las demás
    figuras y en el grosor del trazo toma el número a secas.
  - LaTeX, tablas: si no caben de pie sin partir palabras, `columnsOf` pone `landscape` y van en una
    página apaisada. `pdflscape` solo se carga si alguna lo necesita.
  - Importar con Pandoc: no envuelve ni codifica los paréntesis de un destino, así que `targetAt`
    decide dónde acaba mirando qué archivo existe. El archivo al que lleva un destino lo da `fileOf`
    (sin `?…` ni `#…`, y con un `%` suelto como tal), que tiene que coincidir con lo que carga el
    editor. Mirar el disco solo tras `isRemote`: en Windows, `//servidor/x` saldría a la red.
  - Diccionarios: `downloadFor` tiene las variantes por país que solo se descargan; las de cada idioma
    a secas son las que empaqueta `scripts/fetch-dictionaries.sh` y tienen que coincidir.
- **Énfasis, enlaces y entidades**
  - Un signo disfrazado (`mdsigns`) es para Qt una letra. `mdemphasis::separatedFromSigns` pone un
    punto entre él y las marcas de énfasis de al lado, porque para CommonMark lo que hay ahí es el `&`
    o el `;` de la entidad, aunque sea un espacio.
  - `mdemphasis::protectMarks`: si cambia el texto de un enlace que es su propio rótulo (`[_a_]`), hay
    que escribir el rótulo aparte, sin cambiar; si no, Qt no encuentra la definición. Dentro de las
    definiciones no se toca nada.
  - Entre las marcas de un super/subíndice no cabe un espacio: se escriben palabra a palabra con
    `mdsupsub::wordsIn`. Dos `~` de marcas distintas no pueden quedar pegadas: las `~~` de un tachado
    se apartan de un subíndice (`Nesting::touchesSub`), y un enlace en subíndice pegado a otro
    subíndice lleva las suyas por dentro.
  - Al guardar, una referencia `[^1]` es una sola pieza para el énfasis (`joinFootnotes`), salvo que
    el archivo trajera marcas en el nombre (`[^_a_]`, `mdfootnote::MarkedIdProperty`): son parte del
    identificador.
  - Las entidades del texto de una imagen se quedan escritas solo si `mdlinkscan` dice que es una
    imagen. Un `<` que al decodificarlas abriría una etiqueta nueva lleva barra (`withoutNewTags`).
- **Bloques y líneas partidas**
  - `mdfence::Place::quotes`: en una línea de código sangrado, o que sigue a un párrafo muy adentro
    (`continuations`), en cuántas citas está de verdad. Ahí no vale contar las `>` con
    `quotePrefixLen`: las de más son del código o del texto.
  - Las `>` con las que empieza una línea que ha partido Qt pueden ser del texto: se quitan con
    `mdlistprefix::withoutPrefix`, que sabe cuántas son de las citas, nunca todas.
  - `mdcodespan::markCode`, al guardar y antes que los demás pasos: las letras de un bloque de código
    unidas a un párrafo solo llevan la familia monospace, y Qt las escribe como código aunque no
    tengan `FontFixedPitch`. Los pasos que van detrás pueden mirar solo esa propiedad.
  - `mdseparator::trimLoneMarkers` va lo último al cargar, detrás de `mdhardbreak::protect`: antes se
    llevaría los dos espacios de un salto forzado.
  - `mdseparator::splitItemBlocks`, el primer paso al cargar, separa con un espacio la viñeta pegada a
    la `>` de su cita (`>- a`). Los pasos siguientes cuentan con ello: lo que pongan debajo de la
    viñeta se mide desde ese espacio.
  - Detrás de la casilla de una tarea no hay definiciones ni notas al pie, se trata como texto
    (`taskColons` en `linktargets`). Y `[^]:` o `[^a b]:` no son notas, sino definiciones de enlace.
  - El rótulo de una definición puede ocupar varias líneas: toda expresión regular que lo busque usa
    `mdlinkscan::kLabelPart` y comprueba en `masked` que no haya un borde de párrafo dentro.
  - `mdwrap` no parte detrás del rótulo de una nota al pie (`[^1]:`): con él solo en su línea, GitHub
    y pandoc sacan de la nota lo de debajo.
- **Edición junto a objetos y encabezados**
  - Un texto plano se inserta en el WYSIWYG con `mdclip::insertText`, nunca con
    `QTextEdit::insertPlainText` ni con el `insertFromMimeData` de Qt: el primero deja al texto el
    formato de la fórmula de al lado, y el segundo además el de una imagen o un ancla, y le quita el
    formato al primer bloque del documento. Hay que pasarle el cursor con su selección, sin quitarla
    antes: el texto toma el formato que tengan a la vez la primera y la última letra de lo que
    sustituye (`commonFormat`).
  - `EditorStack::prepareInsertion` es lo que se llama antes de insertar algo sin pasar por las
    teclas: suma a `DiagramController::prepareInsertion` ampliar el cursor a las fórmulas enteras.
    `InsertController::aboutToInsert` ya va a ella.
  - Al quitar una selección que empieza al principio de un bloque y acaba en otro, Qt se queda con el
    formato del último. Para saber si el sitio es código o HTML se pregunta con
    `mdclip::isLiteral(QTextCursor)`, no con el bloque en el que empieza la selección.
  - No hacer dos cambios seguidos en la misma posición dentro de un paso de deshacer (insertar y luego
    dar formato, o dar formato dos veces): al rehacer, Qt suma sus longitudes y manda el cursor más
    allá. El formato se pone al insertar.
  - `QTextCursor::insertFragment` no inserta un elemento de lista sin texto si es lo primero del
    fragmento; `EditorStack::replaceBody` le antepone una línea que luego quita.
  - Borradores: el `.path` acaba en un salto de línea si el borrador lleva el documento entero
    (`Draft::whole`). Sin él es de una versión anterior, y los metadatos se toman del archivo.
- **Exportación de listas y matrices**
  - `QTextDocument::clone()` no copia el formato del primer bloque si está vacío (una lista que
    empieza por otra, una raya). Quien clone un documento llama después a
    `mdseparator::restoreFirstItem(original, copia)`, también si lo que clona es ya una copia.
  - HTML exportado: `nestedLists` (`exporthtml.cpp`) vale para el EPUB y para el HTML. Decide qué
    sigue dentro de un `<li>` por `-qt-block-indent` y `-qt-list-indent`, porque Qt cierra la lista
    antes de tiempo. El `<br />` de un elemento que empieza por otra lista no se puede quitar: sin él,
    al importarlo Qt lo une al anterior.
  - Un elemento que empieza por una tabla es un elemento vacío con la tabla detrás. Qt no escribe en
    HTML un párrafo vacío que toca una tabla si es lo primero del documento: `htmlOf` le pone una
    marca en la copia. Un documento que no se haya cargado de Markdown puede llevar el número en la
    primera celda: `htmlOf` lo pone delante de la tabla, y en DOCX `numIdFor` empieza otra numeración
    cuando falta un elemento.
  - Importar HTML de Qt (`qrichtext`): con esa etiqueta los `<pre>` no traen `nonBreakableLines`, pero
    no se puede quitar, porque sin ella Qt pierde los espacios seguidos y toma por texto los saltos
    entre bloques. `prepareHtml` señala cada `<pre>` con un sangrado (`kCodeIndent`) que luego lee
    `restoreCodeLines`. Qt deja el nombre de un ancla solo en la primera letra de lo que sigue;
    `dropAnchorNames` lo quita para que no parta el formato.
  - Importar con Pandoc: el orden es `htmlTablesToMarkdown`, `repairImages` e `inlineTagsToMarkdown`.
  - Fórmulas: los entornos (`\begin{…}`) se leen con `mdmath::readEnvironment`, común al dibujo 2D y
    al texto en línea.
- **Citas, código y posiciones al cargar**
  - `mdseparator::joinBlankLines` es la última pasada de líneas de `mdrender::protect`: la que se
    añada detrás no puede poner líneas en blanco. El fallo de md4c salta con dos seguidas en un
    elemento de lista y también con UNA tras el cierre de una valla; esa solo se quita al cargar
    (`afterFences`). Depende de la posición módulo 256: `sameAtAnyPosition` (`tst_realdocuments`)
    prueba las 256.
  - `mdfence::Place`: en una línea de código sangrado o con `deep`, las citas son las de
    `Place::quotes`, no las de `quotePrefixLen(line)`, que cuenta también las `>` del contenido. Las
    `continuations` llevan `deep` pero no `afterText`: quien pregunte si una línea sigue a un párrafo
    tiene que mirar los dos. `Place::listed` dice si va en algún elemento de lista, aunque haya citas
    en medio.
  - `indentedCode`: que dos líneas lleven el mismo número de `>` no quiere decir que sean de la misma
    cita. Si la `>` queda a la izquierda del elemento de lista en el que está la cita abierta, es de
    otra (`reopensQuote`).
  - Antes de `joinContinuations`, a `Tracker::feed` hay que pasarle también las `continuations` de
    `indentedCode`: una línea tan sangrada que parece abrir una valla es texto del párrafo.
  - Quien aplique al fuente una lista de cambios ordenados por posición tiene que saltarse los que
    empiecen dentro del anterior; si no, se copia dos veces el texto que sigue.
- **Intro, objetos y código**
  - Recuento de palabras: va por `m_wordCountTimer`, al volver al bucle de eventos. Mientras Qt
    deshace, la selección puede ser de celdas que ya no existen, y `selectedText()` cierra el
    programa: no pedirlo desde `textChanged` ni `selectionChanged`.
  - Lo que recorra los fragmentos de un bloque para cambiarles el formato los recoge antes todos: dos
    que quedan iguales se unen, y el iterador deja de valer.
  - `mdhtml::replaceBlocks` parte al guardar un bloque de HTML en dos casos: varios seguidos (dos
    comentarios) y uno al que se le ha unido un párrafo con formato (`firstFormatted`), que va aparte
    detrás. `isBlock` no da por HTML este segundo.
  - `mdclip::goesAbove`: unas líneas enteras pegadas al principio de un bloque de HTML no son parte de
    él. Lo que inserte texto literal ahí lo consulta antes de `insertLiteral`.
  - Un U+2028 dentro de una etiqueta o un comentario en línea lo escribe `replaceTags` (`withLines`)
    como salto forzado, con cuatro espacios si la línea siguiente pudiera abrir un bloque: dentro de
    un comentario no se puede escapar nada.
  - `mdmath::writeAsText`, al principio de `mdcodeblock::markFences`: una fórmula que ha acabado
    dentro de un código pasa a ser líneas de ese código antes que todo lo demás.
  - Intro sobre una selección lo hace Qt, menos en los casos que atiende `handleHeadingKeys`.
    `QTextCursor::insertBlock()` a secas copia la raya, el nivel de encabezado y la casilla marcada,
    que el Intro de Qt quita: quien parta un párrafo por su cuenta tiene que quitarlos.
  - `markFences` quita de la copia los párrafos vacíos que siguen al código de una lista si van hasta
    el final o hasta otro código: con ellos, Qt le pone a la valla de cierre la sangría dos veces.
  - Después de `mdnestedheading::protect`, el encabezado de una lista o una cita es para todo lo demás
    (`indentedCode` incluido) un párrafo que empieza por `kNestedHeading`. Lo que vaya pegado debajo
    sin una línea en blanco pasa a ser texto suyo.
- **Listas citadas y tiempos de apertura**
  - De una cita cuya primera línea es una lista sangrada (`>   - a`), Qt olvida la sangría del primer elemento. `mdquote::protect` le
    pone delante una línea en blanco de la cita (`Place::opensQuote`). No mover las líneas de la
    lista: cambia lo que va alrededor.
  - `mdseparator::splitItemBlocks` separa también de su viñeta el código sangrado que va en su línea
    (`-     código`): tiene que ser el primer paso, o los demás lo toman por texto. Lo que mire el fuente
    antes de ese paso (`mdhtml::blockLines`, `findMath`) tiene que saltarse las líneas con
    `Place::startsCode`, que `indentedCode` no da por código porque llevan la viñeta.
    `protectItemCode` ya solo se ocupa de las vallas y de los elementos vacíos.
  - El relleno de un elemento vacío (`kItemFiller`) va a una columna de su viñeta, aunque esta lleve
    más blancos: si no, su sublista quedaría fuera. Con una línea en blanco debajo se deja donde
    estaba, porque acercarlo metería en el elemento lo que sigue.
  - `mdmath::formulaLines` dice qué líneas están dentro de una fórmula de varias: todo paso de la
    carga anterior a `protectMath` que añada o cambie líneas tiene que saltárselas.
  - `mdfence::markerLen` y `columnsOf` necesitan la línea entera y la posición, no la línea ya sin su
    prefijo de cita: con ella, un tabulador mide otra cosa.
  - En `mdlinkscan::masked` los saltos entre párrafos son U+0000, no `\n`, y un bloque de código son
    miles seguidos: una expresión regular con `[^\n]*` o `[^\s<>]*` lo recorre entero, y con dos tarda
    un tiempo cuadrático por cada signo. Ahí, cuantificadores posesivos o recorrer las líneas a mano
    (`tst_realdocuments::timeGrowsWithTheSize`).
- **Títulos, HTML y «Volver»**
  - `mdheading::splitBlock` hace Intro siempre que la selección abarca varios bloques, del tipo que
    sean: separa primero lo de detrás y luego quita la selección, para que cada lado conserve su
    formato. No dejárselo a Qt, que usa el formato del bloque del cursor y, si está vacío, cree que se
    sale de la lista o la cita y no borra nada. Si la selección acaba justo al principio de un bloque
    y empieza dentro de otro, ese bloque no se toca; si acaba dentro de un título, lo que queda de él
    es un párrafo.
  - `mdclip::besideHtml` (sustituye a `goesAbove`) decide si lo que se pega o inserta en el borde de
    un bloque de HTML va aparte. Dentro del bloque solo queda el texto: lo que tenga formato o bloques
    no puede ir por `insertLiteral`.
  - Cortar y pegar en el mismo sitio: al quitar una selección que empieza en un final de línea, lo de
    detrás toma el formato de lo de delante, y eso no está en lo copiado. `FocusEditor` lo guarda al
    copiar (`mdclip::Tail`) y `mdclip::insertBack` lo devuelve al pegar, solo si el último cambio del
    documento es ese corte (`m_justCut`) y el cursor sigue ahí. En otro sitio, lo pegado no cambia el
    formato de lo que tenga detrás.
  - Lo copiado que solo tiene saltos de línea no lleva HTML (`mdclip::addTo`): en el de Qt serían un
    título o un elemento vacíos.
  - Insertar → Tabla va por `mdclip::insert`, no por `insertFragment`.
  - Una fórmula en un encabezado o en una celda se escribe con `singleLine`: ahí no caben saltos de
    línea.
  - «Volver» en la vista de código: `Place::line` es la línea entera seleccionada. El cursor guardado
    vale si sigue en ella y es ella la que ha cambiado (`mdmoveline::paragraphChanged`); si la línea
    está igual en otro sitio, se ha movido y se busca por el texto.
  - Una expresión regular que salte las citas de una línea tiene que admitir sangría entre dos
    `>` (`>   > - a`): la cita de dentro de un elemento de lista va sangrada.
- **Tablas en listas, definiciones y orden de la carga**
  - Tablas en listas (sustituye a «una tabla dentro de un elemento de lista queda fuera de la lista» y
    a lo de `TableItemProperty`, que ya no existe): Qt sigue sin anidarlas, pero la tabla lleva en su
    formato en cuántos elementos está (`mdtable::listLevel`/`setListLevel`). Quien mueva, sangre o
    pegue elementos tiene que cambiarlo también; `mdselection::belongsTo` ya la cuenta.
    `documentMarkdown` lo recorta en la copia si la tabla se ha quedado sin su elemento, o si este
    está en una cita en la que la tabla no está. En LaTeX la tabla sigue saliendo fuera de la lista.
  - `mdfence::Place` es el único análisis de las líneas del fuente: qué es cada una (`kind`), si sigue
    al párrafo de antes aunque le falte la `>` o la sangría (`goesOn`), si es de una nota
    (`afterNote`), si es de un bloque de HTML (`html`) y en cuántos elementos va (`depth`). No
    recorrer las líneas con un `Tracker` propio. `indentedCode`, `mdtablescan::columns` y
    `mdcodespan::inlineCode` recuerdan sus tres últimos resultados (`markdown/memo.h`): llamarlos otra
    vez con el mismo texto no cuesta nada, y tras cambiar las líneas hay que volver a pedirlos.
  - Dentro de un bloque de HTML (`Place::html`) nada abre listas, citas ni vallas, y ahí no hay
    fórmulas. Las anclas solas en su línea (`mdhtml::isLoneAnchor`) no cuentan como HTML: lo de debajo
    es Markdown.
  - Orden de la carga: `mdseparator::splitItemBlocks` va el primero, con una pasada solo para las
    citas si alguna sigue a una viñeta. Detrás, `mdfootnote::separateEdges` y
    `mdlink::gatherDefinitions`, que lleva al principio las definiciones que se usan para que Qt no
    saque de su elemento lo que va detrás; si cambia algo, `splitItemBlocks` se repite.
  - `gatherDefinitions` quita del texto lo que `mdlinkscan::definitions` da por definición: un error
    ahí pierde texto con solo abrir y guardar. No lo es la línea que sigue a un párrafo
    (`Place::goesOn`), aunque empiece por un número que no sea el 1.
  - `mdcodespan::joinLines` junta en una línea el código en línea que Qt leería mal partido: el que se
    cierra al principio de una línea y el que lleva dentro una línea de rayas de tabla.
  - HTML sin cerrar (`<pre>`, `<!--`): es un bloque hasta el final de su elemento, su cita o el
    documento.
  - Una cita que empieza por una línea `>` a secas dentro de un elemento de lista la convierte Qt en
    otro elemento, también si no lleva nada más: `mdquote::protect` cambia esa línea por una en blanco
    de fuera de la cita, o la quita si va justo debajo de una viñeta vacía, porque una línea en blanco
    ahí acabaría el elemento.
  - `mdtablescan`: una tabla puede ir pegada a un párrafo (se pone una línea en blanco, también en las
    listas), pero la cabecera y las rayas tienen que estar en el mismo elemento y en la misma cita. `-
    |--` es una viñeta.
  - Una viñeta vacía seguida de una línea en blanco ya ha acabado, como dice CommonMark: lo que va
    debajo, aunque esté en su columna, no es suyo. El elemento que empieza por una cita o una tabla se
    escribe siempre `- > a`.
  - `mdfence::isBareBullet`: una raya (`* * *`) tiene la forma de tres viñetas vacías y no lo es.
- **Enlaces pegados y párrafos largos**
  - `mdlink::LinkIdProperty`: distingue dos enlaces al mismo sitio y pegados, como `FenceIdProperty`
    las vallas. Solo lo lleva el que tiene otro igual delante, y el número sale de un contador común a
    todos los documentos. Para comparar o copiar el enlace de un formato se usa `mdlink::linkOnly`,
    que lo conserva; comparar solo `anchorHref()` los uniría. El formato propio del portapapeles lleva
    el del primer y el último enlace, y `insertRuns` (`docclipboard.cpp`) le da a lo pegado en medio
    de un enlace el de ese enlace. `setLink` y `withoutLink` lo quitan.
  - `mdsigns::kImageStyle`: Qt no le pone a una imagen el énfasis en el que está. Al cargar va una
    señal a su lado, y `mdlink` se lo copia de ella. `kNextLink` marca un enlace pegado al anterior;
    tras un `]` lleva delante `kLikeLetter`, porque `[a][` sería una referencia.
  - `mdlinkscan`: una dirección suelta acaba en una barra que escapa un signo (GitHub la incluye, aquí
    no) y solo es un enlace si Qt también la lee así. Qué puede ir delante lo dice `startsAddress`.
    `mdescape` lo consulta (`touchesAddress`) antes de poner una barra al lado.
  - Una dirección con énfasis pegada a una letra no se puede escribir entre `<>`: las marcas dejarían
    de valer. `needsInnerMarks` (`linktargets.cpp`) lo decide, y entonces va como
    `[**dirección**](dirección)`.
  - Un espacio disfrazado (`&nbsp;`) junto a un correo o una dirección se repone antes de cargar
    (`spacesByAddresses` en `linktargets.cpp`): con el disfraz, Qt no ve ahí un espacio y no los
    enlaza.
  - `mdhardbreak::protect` pregunta a `mdlinkscan` si una línea acaba dentro de un enlace o una
    definición: un `[a](b` sin cerrar es texto, y su salto vale.
  - `\[^1]` y `[\^1]` son texto: quien busque referencias de nota en el documento tiene que mirar
    `mdescape::LiteralMarkerProperty`.
  - `findMath`, dos `$$` en un mismo párrafo: `isProse` decide si lo de dentro son palabras. Con menos
    de cinco, cualquier signo que no sea puntuación de frase (un menos, un paréntesis, una cifra) lo
    hace fórmula. Unos `$$` solos en su línea, o que ocupan todo su párrafo o su celda, son siempre
    una fórmula.
  - En un bucle que se repita por cada hallazgo de un párrafo no se puede usar
    `QTextCursor::movePosition(NextCharacter)`, `QTextBlock::text()`, `QTextFragment::length()` ni
    `position()`, ni `QRegularExpression::match(texto, desde)`: cada llamada recorre el párrafo
    entero. Se usa `setPosition(+1)` y `characterAt`, se anotan antes los trozos y se busca en una
    rebanada. Y todo cambio repetido va dentro de `beginEditBlock`, o Qt recompone el párrafo en cada
    uno. Lo vigila `longParagraphs` en `tst_realdocuments`.
- **Instancias, cortar y pegar, y exportación**
  - Varias instancias: `SingleInstance` tiene el `QLocalServer` en su propio hilo (`Server`). Si la
    ventana no atiende a `kQueryOpen` en 300 ms, el hilo contesta `kBusy` con lo último que se le dijo
    por `setOpenFiles()`: quien abra archivos lo hace dentro de un `MainWindow::Opening`, que los
    anuncia antes de leerlos. Sustituye a lo de los 4,5 s: a una ocupada solo se la espera si no hay
    otra libre, y a una que no dice nada, 1,5 s. Si solo hay ocupadas y no vuelven, las rutas las abre
    quien llama y no se dejan pedidas.
  - En `singleinstance.cpp`, lo que pasa de un hilo a otro va por `QTimer::singleShot(0, objeto, …)` o
    `runIn`: con la función `QMetaObject::invokeMethod` de Qt 6.8, clang-tidy da un aviso falso de
    memoria perdida.
  - `mdclip::Cut` (sustituye a `Tail`, `tailOf` e `insertBack`): al copiar se guarda cómo son los
    bloques, las listas, las tablas y las celdas del corte, y pegar en el mismo sitio sin haber
    cambiado nada lo repone con `restore`, sin pasar por Markdown. Solo vale si el cursor sigue en el
    sitio (`isWhereCut`) y el portapapeles lleva el mismo texto y el mismo Markdown (`contentOf`): el
    mismo texto puede venir de otra pestaña con un enlace.
  - `mdhtml::findOpenings`, `markOpenings` y `escapeOpenings`: lo que abre un bloque de HTML y se ha
    quedado sin cerrar al editarlo lleva una barra al guardar si tiene algo debajo, porque al reabrir
    se lo tragaría. Se decide con el Markdown ya escrito. `findOpenings` va antes de
    `mdhardbreak::normalize`, que parte el párrafo por sus líneas en blanco: después no se vería el
    cierre.
  - Un bloque con casilla no es nunca un bloque de HTML (`isTask` en `rawhtml.cpp`), aunque lleve
    `BlockProperty`.
  - `mdseparator::removeBlock` es la forma de quitar un párrafo de la copia que se guarda sin que el
    de al lado pierda su formato ni se junten dos tablas. Al borrar entre dos párrafos vacíos, Qt se
    queda con el formato del segundo.
  - LaTeX, tablas: `columnsOf` ya no mira la tabla, sino lo que pide cada columna (`needsOf`). Si no
    cabe ni apaisada, `partsOf` la reparte. Cada celda se serializa una sola vez en `tableLatex`,
    también la de la columna que se repite: escribirla dos veces duplicaría imágenes, avisos y
    etiquetas.
  - `svgcost`, hojas de estilo (sustituye a lo que se dice de `sure`): `Styles` se llena a medida que
    salen los `<style>`, porque Qt no aplica a un elemento los que van detrás. Una regla solo abarata
    si su hoja es CSS, está bien escrita hasta ella y el elemento no lleva esa propiedad como
    atributo, que para Qt manda sobre la regla.
  - `codescan`: cuando no se sabe si una barra o una comilla abre algo, se simula el resto de la línea
    de las dos maneras (`scanFrom`) y se queda la que no deja nada a medias.
- **Listas seguidas**
  - `mdlistprefix::separateLists`: dos listas seguidas con el mismo signo se leen como una, y a la
    segunda se le cambia (`1)`, `*`). Al cargar, a todas: Qt solo lee dos listas donde en el archivo
    había dos. Al guardar, solo a las numeradas que vuelven a empezar: dos de viñetas juntas en el
    editor se ven como una. Va antes de `mdquote::insertSeparators`, que pone párrafos entre medias.
  - `mdlistprefix::joinLists`: la orden que cree una lista numerada para un elemento suelto la llama
    después, dentro de su mismo bloque de edición. Si no, el elemento queda en una lista aparte y
    `separateLists` fija esa partición en el archivo. La lista de detrás solo se une si la ha creado
    el editor o si seguía la cuenta: si no, aplicar y quitar la misma orden le cambiaría los números.
  - `QTextListFormat::numberSuffix()` da una cadena vacía en una lista creada en el editor, aunque Qt
    escribe un punto: hay que mirar antes si tiene la propiedad (`suffixOf` en `listprefix.cpp`). Sin
    ella, la lista es del editor y no de un archivo.
  - `mdseparator::joinBlankLines`: de varias líneas en blanco seguidas se queda la de una cita vacía
    que esté fuera del elemento de antes, porque es la que separa las dos listas. Se decide por la
    columna de su `>` (`quoteColumn`), no por cuántas lleva.
  - `separateListsAt` (`linktargets.cpp`): Qt no ve las definiciones que se usan, así que al cargar se
    pone detrás una cita vacía si separaban dos listas numeradas y la segunda vuelve a otro número.
    Con las viñetas no se hace a propósito: cambiaría los signos de documentos corrientes.
- **Pares de `$$`, énfasis con etiquetas y marcas**
  - Sustituye, en «Fórmulas», lo que se dice de `escapeLooseDollars` sobre parejas entre párrafos: esa
    función solo decide dentro de cada párrafo. En los que queda algún `$$` señala todos sus `$` con
    `mdhtml::placeholder`, también los sueltos (al escapar el `$$`, un `$5` de antes se cerraría con
    lo que queda de él), y `mdmath::escapePairs` los escapa si hace falta con el Markdown ya escrito,
    antes de `mdwrap::wrap`. Si se emparejan o no depende de los bloques de en medio: no volver a
    decidirlo sobre el documento.
  - `escapePairs` tiene que mirar el texto como lo verá `protectMath` al abrir, que no es el del
    archivo: con los signos de las etiquetas tapados y las citas y tablas de un elemento de lista ya
    separadas de su viñeta (`splitItemBlocks`). Un paso nuevo de la carga que vaya antes de
    `protectMath` y cambie eso hay que imitarlo ahí.
  - `escapePairs` analiza el documento una vez (`sourceOf`) y repite solo la búsqueda (`formulasIn`):
    llamar a `findMath` en cada vuelta multiplicaba por cinco el tiempo de guardar.
  - Una marca que se inserte en un bloque vacío de la copia lleva un `QTextCharFormat()` explícito:
    `insertText` a secas toma el formato del bloque, que puede ser el de un título o una negrita, y Qt
    escribe sus asteriscos.
  - Énfasis: `Nesting::fitted` es la única forma de recortar un tramo. Si al recortarlo queda fuera
    una sola de las dos etiquetas HTML de un elemento, parte el tramo en la otra. Por eso
    `mdemphasis::replaceWithSentinels` recibe los trozos de `mdhtml::placeholder`, que es donde está
    el texto de las etiquetas.
  - `mdheading::joinsLevels` admite que el primer bloque sea de HTML, pero no el segundo.
- **Alineación al pegar, recortes de SVG y CSV**
  - `mdclip::insert`: el formato de cada bloque pegado sustituye al del sitio, así que lo que sea de
    la celda (la alineación) hay que volver a ponérselo.
  - `svgcost`, recortes: Qt no aplica `clip-path` (no cuesta nada), pero dibuja lo que lleva un
    `<clipPath>` que no esté en unas `<defs>`. Si una versión de Qt lo aplica, hay que cambiar
    `isIgnored` e `isHidden`.
  - `svgimage`, lo que no se ve: un relleno fuera del dibujo no cuesta nada, salvo dentro de un filtro
    o una máscara (`Level::buffered`), que Qt dibuja enteros. Solo se descuenta si es seguro dónde
    está: sin trazo, con los `transform` escritos como los entiende Qt (`isPlainTransform`) y sin
    animaciones ni `transform` en un estilo (`Header::moves`).
  - `svgcost`, filtros (sustituye a «texto, imagen» entre lo que no se sabe medir): la caja de un
    texto se calcula con su tamaño de letra (`textRun`), también si está vacío, que para Qt ocupa
    igual, y la de una imagen es la que declara. `Level::exact` dice si la caja es justa: solo
    entonces se da por hecho que Qt no aplicará un filtro o una máscara que pasa de 256 MB. Por debajo
    de ese tope lo aplica entero aunque no se vea, y uno solo puede tardar 20 s.
  - `svgcost`, máscaras: su coste (`kBufferCost`) es el de los píxeles de lo que ocupa el elemento que
    la lleva, no el de la máscara. Lo girado o inclinado ocupa el rectángulo sin girar que lo
    contiene, y eso vale también para un filtro, además de sus pasos.
  - `SvgPane::draw`, al abrir y al redimensionar, prueba con la mitad y con la cuarta parte del tamaño
    si `mdsvg::render` rechaza el del panel.
- **Avisos y bloques pegados a una tabla o una nota**
  - `mdadmonition::protect` va justo detrás del primer `splitItemBlocks`, antes de todo lo que mire
    dónde acaba un párrafo (definiciones, HTML, notas): el marcador es un bloque aparte y lo de debajo
    no lo sigue. Si lo de debajo va sin su `>`, `broughtInside` se la pone. Una etiqueta sola bajo el
    marcador lleva delante `kItemFiller`, para que no empiece un bloque de HTML.
  - Si un bloque es el marcador de un aviso se pregunta con `mdadmonition::isMarker`, no con
    `markerKeyword` a secas, que no sabe si es código o si lleva la barra que lo hace texto.
    `unescapeMarkers` trabaja sobre el Markdown entero, código incluido: por eso `protectCode` marca
    antes los `\[!` del código.
  - Lo que se inserte en la cabecera de una tabla va detrás de la sangría (`contentStart`): si no
    empieza por una barra, la posición de su primera celda es el principio de la línea, y una marca
    ahí la saca de su elemento de lista.
  - Una fila de tabla no es un párrafo: quien busque subrayados o continuaciones mira antes
    `mdtablescan::columns`. Una celda que se cierre a mano va por `closedCell`, porque un `\` final
    escaparía la barra.
  - `mdtablescan::columns` puede dar dos tablas seguidas sin un 0 en medio, si van pegadas y son de
    elementos o citas distintos: `goesOn`, en `protect`, dice dónde acaba cada una.
  - En `fencescan`, si una línea es una nota se mide desde la columna de su elemento (`ownNote`), no
    desde el principio de la línea.
  - El contenido de un número sin texto (`1.` con una lista debajo) empieza en la columna 3, aunque Qt
    escriba 4: `mdcodeblock::replaceIndented` lo descuenta (`isBareNumber`).
  - `mdemphasis::StyleProperty` en un enlace, aunque valga 0, dice que se sabe si va entre `_`. La
    pone `setLinksApart` al cargar; sin ella, `marksFor` supone que un enlace junto a un texto
    subrayado va en el mismo `_…_`, que es lo que pasa al editar. La quitan `mdlink::withoutLink` y la
    orden Subrayado (`mergeFormat`, en `formatcontroller.cpp`).
  - `QTextCharFormat::setFontUnderline` no pone `FontUnderline`, sino `TextUnderlineStyle`: para saber
    si un formato cambia el subrayado hay que mirar esa.
- **Números tecleados, tareas tras una cita y código unido**
  - Lista numerada tecleada («4. »): va por `FormatController::startNumberedList`, no por `applyList`.
    El número y el signo se ponen al crear la lista y antes de `mdlistprefix::joinLists(…, typed =
    true)`; cambiar después el formato de `currentList()` cambiaría la lista entera a la que se haya
    unido.
  - `forEachSiblings` (`listprefix.cpp`) da los vecinos según el nivel con el que se escribirán: una
    sublista sin su elemento va al nivel de fuera, y los elementos de una cita que ya ha acabado no
    cuentan. Al cargar, `separateLists` se salta las parejas de distinto nivel, o cambiaría los signos
    de archivos que ya estaban bien. Al guardar, si el cambio de signo empieza en medio de una lista,
    la parte en la copia.
  - `mdcodespan::replaceWithSentinels` devuelve el código en crudo; los acentos graves los pone
    `restoreFromSentinels`, que une los centinelas seguidos en un solo código.
  - `mdsupsub::dropUnreadable` decide qué no puede ir en un super/subíndice al guardar, y
    `scriptableIn` (`formatcontroller.cpp`), en pantalla: si se añade algo que no se lea entre `^…^`,
    va en los dos.
  - El lector de Qt olvida la casilla de una tarea que cierra una cita sin una línea en blanco antes.
    La pone `joinBlankLines` al cargar, salvo si lo que hay en medio es la `>` vacía que separa dos
    listas (`divided`): esa no se puede quitar. Las líneas en blanco pueden llevar sangría: no
    buscarlas con `\n\n\n`.
- **Obsidian, tabuladores y separadores al guardar**
  - `mdescape::markWikiSyntax` / `unescapeWikiSyntax`: `[[x]]`, `![[x]]` y el título de un aviso de
    Obsidian van sin barra con la marca `kNoEscape`. Se pone la última, con las demás marcas ya en el
    texto: así se ve si el usuario lo había escapado (`kBackslash` delante) y se deja. Con algo detrás
    que lo haría un enlace (`[[a]](b)`, o `[[a]][b]` con `b` definido) no se marca: lo dice `mayLink`,
    y ante la duda se queda la barra. Las definiciones sin usar las saca de los trozos de
    `mdhtml::placeholder`. `appendAmbiguous` tiene que decidir lo mismo con los paréntesis
    (`isPlainParenthesis`): si pone su barra, parece que era del usuario.
  - `mdhardbreak::TitleProperty`: el U+2028 que hay detrás del título de un aviso de Obsidian
    (`mdadmonition::isForeignTitle`) no es un salto forzado. Se escribe como un salto de línea a secas
    solo si el bloque sigue en una cita y fuera de una lista, que es cuando `protect` lo vuelve a leer
    así; si no, como un salto forzado. Ese título no se parte a 80 columnas: allí acaba con su línea.
  - `mdlinkscan::unusedDefinitions`: dar por usada una definición que no lo está la borra del archivo,
    y al revés rompe el enlace. Dónde un `[x]` no usa su definición lo dice `withoutLinks`; una
    sintaxis nueva que Qt no lea como enlace se añade ahí.
  - Una línea de código que solo lleva `>` no está en blanco: todo paso que busque líneas en blanco
    mira antes si es código. Y las `>` de una línea de código se cuentan con `Place::quotes`.
  - Un U+2029 del archivo no puede llegar a `setMarkdown`: Qt empieza otro bloque en él. Lo quita
    `withoutParagraphSeparators` (`markdownrender.cpp`), lo primero de todo. Para Markdown es una
    letra, y `trimmed()` e `isSpace()` lo toman por un blanco: qué es cada línea se decide con una
    letra puesta en su sitio, y la que al quitarlo sería otra cosa (`---`, `-`, `|-|`) lleva una
    barra.
- **Casillas tecleadas y listas con elementos vacíos**
  - Listas: una línea en blanco debajo de un elemento sin texto lo acaba, así que `markLoose` no la
    pone ahí aunque el de dentro lleve `LooseProperty` (`isInEmptyItem`).
  - Listas citadas: un párrafo vacío de fuera de la cita la acaba en el Markdown, y lo que siga con la
    sangría de un elemento de antes sería código. `keepListsWhole` (`blockseparators.cpp`, dentro de
    `removeEmptyQuoted`) quita ese párrafo de la copia, y `mdquote::joinQuotes` une dos citas si lo de
    la segunda está dentro de un elemento de la primera. Entre dos elementos del primer nivel, el
    párrafo vacío se queda y separa las citas.
  - `fillersFor`: lo que va detrás de un elemento vacío y está en menos citas que él no es suyo,
    aunque tenga sangría.
  - HTML: una etiqueta tecleada que llega hasta una línea en blanco (`<div>`) no lleva barra al
    guardar; lo que se hace es separar su sublista con `LooseProperty`, en `mdhtml::findOpenings`.
  - `mdtable::quoteLevel(tabla)` recorre todas las celdas: en un bucle sobre los bloques se pregunta una vez
    por tabla, no por celda. Lo vigila `longTables` en `tst_realdocuments`.
  - Casillas: en un elemento sin casilla, el texto `[ ]` se guarda con barra (`appendAmbiguous`).
    Quien quiera crear una tarea tiene que poner el `marker()` del bloque, no escribir los corchetes.
  - Casillas al cargar: entre la viñeta y `[ ]` no puede ir ninguna señal, y detrás de `]` tiene que
    haber un espacio aunque acabe la línea, o Qt no siempre la ve (`protectLoose`).
  - Sondas: al mirar un documento con `clone()` hay que llamar también a
    `mdseparator::restoreFirstItem`, o un primer bloque vacío (una raya en una lista) parece perder su
    formato.
- **Rayas citadas, hojas del PDF y colores del ODT**
  - Rayas citadas: Qt pinta una raya con el `BackgroundBrush` de su bloque, así que una de dentro de
    una cita no puede llevarlo. Su tinte va en `mdtypography::RuleTintProperty`; lo mueven `apply` y
    `styleFormats`, y quien quiera saber el tinte de un bloque usa `mdtypography::tint(format)`, no
    `background()`. Quien le quite el fondo a un bloque citado le quita también esa propiedad.
  - PDF: `paintPaginated` oculta (`setVisible(false)`, que no recoloca) los párrafos que vienen de la
    hoja anterior y los pinta él, porque `QTextLayout::draw` pinta siempre la última línea que queda
    por encima del recorte. Los de la cabecera de una tabla no, porque Qt la repite en cada hoja.
  - PDF: una hoja no empieza siempre en un múltiplo de su altura (`mdexport::pageTops`). Qt redondea
    la hoja al seguir con la maqueta y deja la primera línea de un párrafo a caballo entre dos. Solo
    se adelanta si no corta otra línea, y sin contar los párrafos vacíos: el que Qt deja tras una
    tabla está colocado encima de su última fila. No arreglarlo cambiando márgenes con la maqueta ya
    hecha. Y se pregunta después de `pageCount()`: hacerlo bloque a bloque antes maqueta a trozos y
    provoca más líneas partidas.
  - PDF: Qt parte una celda entre hojas antes de aplicarle la alineación vertical, y al bajarla corta
    líneas. `raiseCutCells` pone arriba solo las celdas a las que les pasa.
  - `blockBoundingRect` cierra el programa con un bloque sin maquetar (`lineCount() == 0`): los hay a
    partir de unas 690 hojas a 1200 ppp, donde Qt llega a su altura máxima y deja de maquetar. Mirarlo
    antes de preguntar.
    `fitResolution` baja la resolución antes de empezar para que no se llegue a esa altura.
  - ODF: Qt escribe los colores sin su transparencia; `flattenColors` los mezcla antes con el blanco
    en la colección de formatos de la copia (API privada, como `styleFormats`).
- **Fórmulas partidas, notas al pie y signos de Obsidian**
  - Fórmulas en línea de varias líneas (`wrappedEnd`, `isWrappedFormula`): solo se acepta lo que
    `inlineEnd` aceptaría con las líneas ya unidas. Si se ampliara por su cuenta, un texto pasaría a
    ser fórmula, o al revés, según dónde caiga el ajuste a 80 columnas. Se guardan en una línea, y
    `formulaLines` no las cuenta: ahí solo van las de bloque.
  - `mdfootnote::separateEdges`: lo que va pegado a una nota al pie (lista, tabla, título, raya, cita,
    valla) queda al cargar tras una línea en blanco, y para Qt es código sangrado, que se guarda letra
    a letra. `Place::ofNote` dice si una línea es del párrafo de una nota, la de su rótulo incluida.
  - Lo que va aparte en una nota no se convierte: sus enlaces por referencia siguen necesitando la
    definición. `gatherDefinitions` lleva arriba la que use también el texto y además la deja en su
    sitio (`labelsInNotes`); esa segunda copia, por repetida, cuenta como definición sin usar y se
    guarda tal cual.
  - Una valla pegada a una nota se abre en `mdfence` con la columna de la nota (la de su elemento más
    cuatro): con la del elemento a secas no se reconoce su cierre, y todo lo que sigue en el documento
    pasa por código.
  - `wikiSigns` (`literalescapes`) decide qué signos de un `[[…]]` son texto, y se usa al cargar y al
    guardar: si se cambia en un solo lado, el archivo deja de ser estable. Si lo que va detrás puede
    hacerlo un enlace lo dice `mayLink`, que necesita los rótulos con definición.
  - `markWikiSyntax` quita la barra que Qt pone a los `#` y los `[` que no abren nada. Por eso un `[`
    que venía escapado en el archivo lleva siempre `LiteralMarkerProperty`: ya no basta con que Qt lo
    escape.
- **Intro en párrafos vacíos, casillas y rayas**
  - Qt se salta al escribir una raya si el bloque siguiente tiene más sangría (lo que deja Retroceso
    al sacar un elemento de una lista): `mdnestedheading::replaceWithSentinels` la escribe aparte
    también entonces.
  - Intro en un párrafo vacío: Qt solo inserta otro si el formato del bloque es el de serie, y nunca
    lo es, porque `styleFormats` le pone el interlineado. Lo inserta `handleReturn`
    (`isEmptyParagraph`, en `mainwindowinput.cpp`): una propiedad de presentación que se ponga a todos
    los bloques tiene que descontarse ahí, o Intro volvería a no hacer nada. Lo que un párrafo lleve
    por estar en su celda (alineación, nivel de cita) va en `cellFormat`, que además pasa al párrafo
    nuevo.
  - `QTextEdit::setCurrentCharFormat` cambia el formato de lo seleccionado, y una selección de varias
    celdas sigue puesta después de escribir en ellas: antes hay que llamar a `setTextCursor` con el
    cursor ya sin selección.
  - Sustituye, en lo de las casillas tecleadas, a «donde ya hay una, es texto»: en un elemento que ya
    es una tarea, `[ ] ` o `[x] ` al principio cambia su estado.

### Fórmulas TeX (`mdmath`)

El editor soporta `$...$` y `$$...$$` sin dependencias externas. El módulo `mdmath`
lo orquesta todo y es **puro** (lo prueban `tst_mathblocks`). Vive en un header
único `mathblocks.h` pero el `.cpp` está partido en dos: `mathblocks.cpp` (scanning
del Markdown fuente — `findMath`/`protectMath` — e integración con `QTextDocument`)
y `texparser.cpp` (el motor de parseo TeX→runs/Unicode: `renderTexAsRuns`,
`texToUnicode`, `wrapTex` y sus tablas). Mismo namespace `mdmath`; los consumidores
solo incluyen `mathblocks.h`. **El parseo es recursivo por nivel de anidamiento**
(`renderTexAsRuns`/`parseFrac`/`parseScript`/`texToUnicode` se llaman entre sí, y
`mathlayout::buildHList` consigo mismo), así que ambos *hubs* llevan un **tope de
profundidad (256, guard RAII)**: como el TeX lo escribe/pega el usuario, sin tope
una fórmula muy anidada (`\frac{\frac{…}}`, `x^{y^{…}}`) desbordaba la pila
(SIGSEGV); al excederlo se devuelve el TeX restante como texto literal. Piezas clave:

- *Carga.* `DocumentIo::load` aplica `mdmath::protectMath` al texto fuente antes de
  `setMarkdown`: envuelve cada `$tex$`/`$$tex$$` en inline-code ``` ``$tex$`` ```
  para que Qt no reinterprete `_`/`*`/`\` dentro como cursiva o escape. Después
  `mdmath::renderMathInDocument` sustituye cada inline-code con forma `$tex$` por
  una **secuencia de fragmentos** del `QTextDocument`: cursiva + super/subíndice
  real de Qt (`QTextCharFormat::AlignSuperScript`/`AlignSubScript`, no solo el
  repertorio Unicode). Todos los fragmentos de una misma fórmula comparten tres
  propiedades custom — `IsMathProperty`, `MathTexProperty`, `MathBlockProperty` —
  que permiten reconocerlos como grupo.
- *Render TeX → runs.* `mdmath::renderTexAsRuns(tex, baseFmt)` es el parser que
  produce esa lista de `MathRun = {QString text, QTextCharFormat fmt}`. Maneja:
  letras griegas y operadores (tabla `singleCharCommands`: griego, relaciones,
  conjuntos, lógica, flechas, grandes operadores, delimitadores como `\langle`/
  `\lceil`, símbolos varios), `^`/`_` con argumento de carácter / grupo / comando,
  `\frac{a}{b}` (fraction slash `⁄` si num y den son de un solo carácter; si no,
  `(num)/(den)`), `\sqrt{x}`, `\mathbb{R}`. Además: `\left`/`\right` emiten su
  delimitador (sin escalarlo; `.` = delimitador nulo), `\not X` lo niega con el
  combinante U+0338, `\quad`/`\qquad` dan espacios em y `\mathcal`/`\mathscr`/
  `\mathfrak{X}` mapean cada letra a su variante matemática Unicode
  (`styledMathAlphabet`, con las sustituciones de «Letterlike Symbols» del bloque
  astral). `\left`/`\right`/`\not`/`\mathcal`/… se manejan igual en el motor 2D
  (`mathlayout`), reusando los helpers `readTokenAsUnicode`/`styledMathAlphabet` de
  `mathblocks.h`. `texToUnicode` es solo un thin-flatten encima para los exports
  sin formato rico.
- *Edición.* `Insertar → Fórmula…` (Ctrl+Shift+F) abre un diálogo con previsuali-
  zación en vivo e inserta los runs en el cursor. Doble clic sobre una fórmula
  reabre el diálogo precargado y la sustituye. Las fórmulas son **atómicas** frente
  al teclado: `MainWindow::handleMathKeyPress` (instalado como `eventFilter` en
  `m_editor`) descarta caracteres imprimibles dentro del grupo y convierte
  Backspace/Delete en el borde en borrado del grupo entero.
- *Accesibilidad.* Una fórmula 2D es un `ObjectReplacementCharacter` opaco para los
  lectores de pantalla (y las inline, glifos Unicode sin estructura), así que
  `EditorStack::announceFormulaUnderCursor` (en `cursorPositionChanged` del WYSIWYG)
  detecta la fórmula bajo el cursor por `IsMathProperty`/`MathTexProperty` y anuncia
  su TeX con `showStatusMessage` → `QAccessibleAnnouncementEvent`. Deduplica por el
  inicio del grupo (`formulaAtCursor`) para sonar una vez al entrar, no al moverse
  dentro.
- *Serialización fiel.* `mdtable::documentMarkdown` clona el documento, reemplaza
  cada grupo de fórmula por una **sentinela**
  (`mdsentinel::kMathOpen`…`kMathClose` envolviendo el índice en `MathSentinelTable`) — texto opaco que
  `QTextDocument::toMarkdown()` no escapa — y reinyecta `$tex$`/`$$tex$$` con
  `restoreMathFromSentinels`. Resultado: los `\sum`, `\frac`, `_`, `*` del TeX
  sobreviven íntegros al round-trip. `unprotectMath` sigue existiendo pero no se usa
  en producción (queda como inversa explícita de `protectMath` para los tests).
- *Maquetación 2D (Nivel 2).* Las fórmulas con `\frac`, `\sqrt`, `\binom`, una
  matriz (`\begin{matrix}`/`pmatrix`/`bmatrix`/`cases`…) o un gran operador
  (`\sum`/`\int`/`\prod`…) con límites se pintan en 2D real (fracciones y binomios
  apilados, límites encima/debajo, radical con vínculo, rejillas con
  delimitadores) en vez de aplanarse a runs. El motor puro es `mdmath` en
  `mathlayout.{h,cpp}`: parsea el TeX a un árbol de cajas (`HList`/`Glyph`/`Frac`/
  `Script`/`BigOp`/`Sqrt`/`Matrix`/`Binom`) y lo mide/pinta (`needsTwoDLayout`/
  `measureFormula`/`paintFormula`, reutilizando la tabla de glifos de texparser,
  `commandToUnicode`). Los **acentos** (`\hat`/`\bar`/`\vec`/`\tilde`/`\dot`/
  `\ddot`…) NO fuerzan 2D: se resuelven con caracteres combinantes Unicode
  (`accentCombiningChar`, p. ej. `x̂`) tanto en los runs inline como en el 2D, así
  que `$\hat{x}$` se queda en línea y exporta solo. `\underline` es un acento más
  (combinante U+0332). `\text{…}`/`\mathrm{…}` emiten su argumento literal;
  `\binom` inline (y en export) se aproxima como `C(n, k)`
  (en LaTeX se emite nativo). Una de esas fórmulas vive en
  el documento como **un carácter** `ObjectReplacementCharacter` con
  `setObjectType(MathObjectType)` + las propiedades de math; lo dibuja el
  `QTextObjectInterface` `MathObject` (`mathobject.{h,cpp}`), que lo mide con la
  fuente por defecto del documento (así **escala con el zoom**). `renderFormulaRuns`
  es el despachador único (objeto 2D vs runs inline según `needsTwoDLayout`) que
  usan la carga (`renderMathInDocument`), la inserción y el preview. Las demás
  fórmulas siguen como runs. Como el carácter objeto comparte `IsMath`/`MathTex`,
  la serialización (sentinelas), los bounds y la edición atómica lo tratan como un
  grupo de un fragmento, sin cambios. *Limitación:* el objeto se ancla por su borde
  inferior al baseline (modelo de Qt), así que una fórmula 2D **inline** queda algo
  alta; las de bloque (`$$`, solas en su línea) se ven centradas.
- *Resaltado.* El color vive en `SyntaxColors::math` y lo aplica
  `CodeBlockHighlighter::highlightMathFragments` recorriendo los fragmentos del
  bloque con `IsMathProperty` y haciendo `setFormat(...)` solo con el foreground.
  Se reaplica al cambiar de tema (`setSyntaxColors` invalida el resaltado). El
  carácter objeto 2D toma su color del lápiz que Qt fija antes de `drawObject`
  (que ya incluye ese overlay), así que también sigue al tema.
- *Exportación.* **LaTeX**: `inlineLatex` detecta fragmentos por `IsMathProperty`,
  agrupa los consecutivos con el mismo `MathTex` y emite **una** `$tex$`/`$$tex$$`
  por grupo (preámbulo con `amsmath`+`amssymb`); el carácter objeto 2D cuenta como
  un grupo de uno. Ojo con no confundir esos runs con el super/subíndice **que no
  es fórmula** (`x^2^`/`H~2~O` de `mdsupsub`, las referencias de nota al pie): ese
  solo lleva `verticalAlignment`, y hay que emitirlo como
  `\textsuperscript`/`\textsubscript` —mirar únicamente las propiedades de math lo
  dejaba caer a ras de línea («H2O»), y LaTeX era el único formato que lo perdía
  (DOCX lo emite como `w:vertAlign`, y HTML/ODF/PDF los serializa Qt).
  **HTML/PDF/ODF/DOCX**: pasan por `mdexport::cloneForExport`, que
  clona el documento, limpia las propiedades custom de los runs inline y
  **expande** cada carácter objeto 2D a esos runs inline (cursiva + super/sub),
  dejando que Qt serialice el vertical-align a CSS/ODF/PDF (la maquetación 2D es
  solo de pantalla). `cloneForExport` además **hornea el resaltado de sintaxis**
  (`bakeCodeHighlighting`): el color del código lo pinta el `QSyntaxHighlighter`
  como overlay de la maqueta (`block.layout()->formats()`), que `clone()` no copia;
  se copia como formato de carácter real **solo en los bloques de código**
  (`BlockCodeFence`), para no arrastrar el subrayado ortográfico de la prosa. Así el
  código exporta con color (no-op si no hay resaltador, p. ej. en tests).
- *Multilínea.* `$$...$$` de bloque puede cruzar varias líneas en la fuente
  (estilo Pandoc/Obsidian): `findMath` rastrea la apertura entre líneas y
  `protectMath` codifica los saltos internos en una marca
  (`mdsentinel::kMathNewline`) para que el inline-code quepa en una sola línea de
  Markdown; `renderMathInDocument` los restaura. Las inline (`$...$`) no cruzan
  líneas (regla habitual). Lo verifican `findFindsMultilineBlockMath` y
  `roundTripPreservesMultilineMath` (+ casos límite: contenido en las líneas
  delimitadoras, descarte si no cierra, ignorado dentro de un fence).
- *Limitaciones.* El motor 2D cubre fracciones, raíces, binomios, matrices,
  `cases`, acentos y grandes operadores con límites; lo no soportado (entornos
  multilínea con `&` como `align`/`aligned`, `\overbrace`/`\underbrace`,
  `\xrightarrow`, layout de límites de integral propios…) se aproxima inline o se
  ve pobre. Los delimitadores de `\left`/`\right` se emiten pero **no se escalan**
  al contenido (limitación asumida). `\mathcal`/`\mathfrak` dependen de que la
  fuente tenga los glifos matemáticos del plano astral. El alineado vertical de las fórmulas 2D
  **inline** queda alto: el `QTextObjectInterface` de Qt ancla el objeto por su
  borde inferior al baseline y su API (`intrinsicSize` da un `QSizeF`, sin
  separar ascenso/descenso) no permite descender bajo el baseline, así que no se
  puede centrar sobre el eje. Las de bloque (`$$`, solas en su línea) sí se ven
  bien. (`setBaselineOffset` no es fiable sobre objetos: se descartó.)

## Exportación e impresión

- **Formatos**: PDF (`QPrinter`), HTML (`toHtml`), **ODF (.odt)**, **LaTeX (.tex)**,
  **DOCX (.docx)** y **EPUB (.epub)** en `mdexport`, más **Imprimir**
  (`QPrintDialog`). Menú *Archivo → Exportar* / *Imprimir* (Ctrl+P).
- **PDF e impresión: dos trampas de imágenes** (ambas en `renderToPrinter`, que es
  el embudo de PDF/imprimir/selección/vista previa, y con test en `tst_exporters`):
  (1) una imagen más ancha que la página salía TRUNCADA — la maqueta recorta en el
  borde en vez de escalar—; `clampImagesToWidth` la encoge antes de maquetar, y el
  tope va en **unidades de formato** (`maxWidth/dpiScale`), porque la maqueta
  multiplica por el factor de dpi también los tamaños explícitos (fijar píxeles de
  dispositivo re-escala otra vez y la imagen sale gigante). (2) `doc->print()`
  clona por dentro y el clon copia los recursos explícitos pero NO la baseUrl ni
  la caché: las imágenes relativas desaparecían de la rama sin números de página;
  `bakeImageResources` fija lo resuelto como recurso explícito antes de imprimir.
- **PDF e impresión: la tinta es NEGRA, no la del tema.** El texto sin color propio
  se pinta con la paleta de la **aplicación**, así que el tema de pantalla se colaba
  en el papel: con Solarized Dark, el PDF entero salía en el crema del tema
  (#eee8d5) sobre blanco, ilegible de punta a punta. `QTextDocument::print()` fuerza
  el negro por su cuenta, pero la rama con números de página pagina a mano y usaba
  `drawContents`, que **no** lo hace (pinta con `QPalette()` = la de la app). Por eso
  cada página va por `mdexport::paintDocumentPage`, que arma el `PaintContext` con
  `QPalette::Text` en negro; el pie del número también fija su lápiz. Los colores
  explícitos del documento (enlaces, resaltado horneado del código, admoniciones)
  viven en los formatos de carácter y no los toca esto. Lo vigila
  `printedPageUsesBlackInkNotThemeColor` en `tst_exporters`, que pinta sobre un
  QImage con una paleta clara y exige tinta oscura.
- **PDF e impresión: la fuente del chino, el japonés y el coreano.** Aquí el texto se
  pinta con las fuentes del SISTEMA (a diferencia de HTML/DOCX/ODF/EPUB, donde las
  pone quien abre el archivo), y lo que ninguna sepa dibujar **no sale, y no deja
  hueco**: comprobado exportando sin ninguna fuente CJK instalada, del PDF
  desaparecen el encabezado, la prosa, las celdas de la tabla y el comentario del
  bloque de código, y el resto del documento sale como si tal cosa —la misma pérdida
  silenciosa que el LaTeX de antes—. Lo que **no** hace falta es un respaldo de
  familia al exportar: si hay alguna fuente CJK en el sistema, Qt recurre a ella sola
  aunque el documento use una latina, y el PDF sale bien y con esa fuente incrustada.
  Así que el arreglo es avisar: `mdexport::cjkScriptsIn` (pura) dice qué escrituras
  usa el documento —`han`/`kana`/`hangul` por separado, porque tener fuente china no
  salva al hangul de un documento coreano— y `ExportController::reportMissingCjkFont`
  se lo pregunta a `QFontDatabase::families(...)` y avisa **sin bloquear** la
  exportación, como `reportLatexIssues`. Los rangos que definen «esto es escritura
  CJK» viven en un solo sitio (`cjkKindOf`, en `exporters.cpp`, tras
  `isCjkScriptChar`/`isCjkCompanionChar` de `exportutil.h`): los comparten esta
  comprobación y el escape de LaTeX, que tienen que estar de acuerdo. Y la
  distinción **escritura / acompañante** es justo donde dejaron de estarlo: la
  puntuación CJK y las formas de ancho completo (`，。「」`) acompañan a las tres
  escrituras y no son ninguna, así que no marcan escritura para el aviso de fuentes
  —si lo hicieran, un solo «，» sacaría un aviso sobre fuentes chinas en un documento
  en español—, pero la tabla del exportador de LaTeX sí las trataba como escritura y
  a ese mismo documento le cambiaba el preámbulo entero (ctex, `\errmessage` en la
  rama de pdfTeX y la exigencia de xelatex) por un carácter pegado. Ahora **el
  acompañante solo es texto CJK si el documento trae la escritura**, cosa que
  `toLatex` decide de una vez antes de serializar nada (no carácter a carácter, que
  dependería de si el ideograma aparece antes o después); suelto, se pliega a su
  forma estrecha (`＆` → `\&`, escapado como el signo que ahora es) y el `.tex` se
  queda portable.
- **Orquestación dirigida por datos.** Los cinco formatos basados en archivo
  (HTML/ODF/LaTeX/DOCX/EPUB) comparten `ExportController::runExport(FileExporter)`:
  un descriptor declara título/filtro/extensión, mensajes, si pide idioma, si usa el
  clon plano (`cloneForExport`) o el documento original (LaTeX, que necesita las
  propiedades de math), y la función `write`. Los textos del descriptor van como
  `QT_TRANSLATE_NOOP("MainWindow", …)` para que `lupdate` los extraiga sin
  traducirlos ahí. PDF/impresión van aparte (usan `QPrinter`, no un *writer*).
- **Idioma del documento**: ODF y LaTeX lo incrustan. Se pregunta al exportar
  (`QInputDialog`), por defecto el `lang`/`language` del front matter › ajuste de la
  app › locale del sistema. Tabla código→{babel, fo:language} en `mdexport`. El
  código de cada fila es la **etiqueta canónica** (`mdlang::canonicalTag`), por eso
  el chino es `zh_CN` y no `zh`: simplificado y tradicional son filas distintas. Y su
  campo babel son **dos opciones**, `provide=*,chinese`: no existe `chinese.ldf`, así
  que `[chinese]{babel}` aborta con «Unknown option» y `provide=*` —lo que el propio
  error sugiere— carga el idioma de su `.ini`.
- **HTML**: el cuerpo lo escribe Qt (`toHtml`), pero `mdexport::toHtmlDocument` le
  añade lo que Qt no pone y el documento sí sabe: `lang` en `<html>` (sin él, ni el
  lector de pantalla ni la separación silábica saben el idioma), `<title>` (sin él
  la pestaña del navegador muestra el nombre del fichero) y, sobre todo, las
  **imágenes embebidas** como `data:` URI. Qt referencia la ruta relativa tal cual
  (`src="imagen.png"`), así que el .html se veía bien donde se exportó y perdía
  TODAS las imágenes al moverlo o enviarlo. Se embeben con los **bytes originales**
  cuando el navegador entiende el formato (png/jpg/gif/webp/svg): reencodear a PNG
  conserva el aspecto pero infla una foto JPEG y convierte un SVG vectorial en un
  mapa de bits. Lo que no se puede cargar (una URL remota) se deja como está. Lo
  mismo vale para *Copiar como HTML*, que si no pegaba el texto sin las imágenes.
- **ODF**: Qt escribe el `.odt` (`QTextDocumentWriter "ODF"`) pero **no** el idioma;
  se reempaqueta el zip con el **QZip privado de Qt** (`Qt6::GuiPrivate`,
  `private/qzipreader_p.h`/`qzipwriter_p.h`) para añadir `styles.xml` (con
  `fo:language`) y `meta.xml` (`dc:language`/`dc:title`). API privada de Qt: revisar
  al actualizar Qt.
- **LaTeX**: serializador propio (`mdexport::toLatex`). Preámbulo portable con
  `iftex` (pdfLaTeX usa inputenc/T1; Lua/XeLaTeX usan fontspec) + `babel`. La
  matemática Unicode escrita **literalmente en la prosa** (subíndices `₁ₙ`,
  superíndices `ⁿ`, griego `φΣ`, operadores `⊕∈≥`, `…`, conjuntos `ℝ`, alfabetos
  `𝒞`) rompía la compilación de pdfLaTeX (que con inputenc+T1 no compone esos
  glifos): `mdmath::unicodeToLatex` la traduce a modo matemático (`₁`→`$_{1}$`,
  `φ`→`$\varphi$`, `𝒞`→`$\mathcal{C}$`, `…`→`$\ldots$`) reutilizando las tablas
  TeX→Unicode del parser **invertidas** (`toSuperscript`/`toSubscript`/
  `singleCharCommands`), con las preferencias de alias donde varias órdenes comparten
  glifo; el latín-1 y la puntuación corriente (`× · — …`) se dejan pasar (T1 sí los
  compone). El resto de símbolos/emoji ≥ U+2190 se mapean con la tabla suelta del
  exportador o se omiten.
  **Un `.tex` que no compila no sirve de nada**, y esa es la clase de fallo que
  domina aquí: se descubren exportando y pasando `pdflatex`, no leyendo el código.
  Los que ya costaron un documento entero, todos con su caso en `tst_exporters`:
  - El texto se escribe en `latextext` (`mdexport::latex::escape`), que sabe si va en prosa, en
    `\texttt` o en un bloque. Dos `-`, `<`, `>`, `,` o `'` seguidos son otro signo en T1: van separados
    con `{}`. Qué compone pdflatex por debajo de U+2190 está en `pdflatexComposes`, una lista sacada
    compilando los caracteres uno a uno; una **letra** que no está en ella pide otro motor
    (`Scripts::other`), y un símbolo se descarta y se cuenta.
  - Los bloques de código van en **`Verbatim` de `fvextra` con `commandchars`**, que parte las líneas
    largas. `verbatim` a secas es interrumpible: bastaba que el código contuviera `\end{verbatim}`
    para tumbar la compilación. Ahí `$` y `^` son literales: las fórmulas van con `\ensuremath`.
  - Las tablas van en **`longtable`**: una `tabular` no se parte y lo que no cabía se perdía. Si no
    cabe a lo ancho, `columnsOf` reparte la línea entre las columnas (`p{…}`).
  - Una palabra larga lleva `\allowbreak{}`, o se sale de la página. Se mide en el párrafo
    (`neighboursOf`), no en el fragmento.
  - **`Containers`** lleva las listas y las citas abiertas. Qué contiene a un bloque se saca de su
    sangría y su nivel de cita, como en `mdlistprefix`. Nunca abre dos listas sin un `\item` en
    medio, que es un error, ni pasa de los límites de LaTeX, donde un `Verbatim` cuenta como lista.
  - babel va sin sus atajos (`shorthands=:;!?`): se comían las comillas del texto.
  - Un enlace a `#x` es un `\hyperref` a la `\label` del bloque, que solo llevan los que son destino.
  - Un `\item` cuyo contenido empieza por `[` (`- [1] Knuth`, una bibliografía) se
    lo come LaTeX como argumento opcional: se antepone un grupo vacío.
  - El destino de `\href` va por **`latexUrl`, no por `latexEscape`**: el
    `~` → `\textasciitilde{}` de este último dejaba las llaves DENTRO de la URL
    (`http://e.com/~{}manuel`). `latexUrl` deja `~` literal, pone barra a
    `# % & _ $` y codifica en porcentaje lo que no es válido en una URL.
  - Se conservan cosas que el documento sí sabe y el serializador tiraba: el
    arranque de una lista numerada (`5.` → `\setcounter{enumi}{4}`), el nivel de
    las citas anidadas, y que una lista o un bloque de código **dentro** de una
    cita siguen dentro de ella (`BlockQuoteLevel` los marca).
  - **Cada bloque se serializa una sola vez.** `inlineLatex` no es una función pura
    que se pueda llamar dos veces por si acaso: cuenta incidencias en `LatexIssues`
    y **escribe las imágenes** junto al `.tex`. Los encabezados pasaban dos veces
    (una para el texto y otra con `ignoreBold`), así que informaban del doble de
    símbolos descartados y dejaban dos copias de cada imagen, la segunda huérfana.
    Si el bloque es un encabezado se decide **antes** de escaparlo.
  - **Una escritura no es un símbolo suelto.** El descarte de todo lo que pasa de
    `kHighSymbolStart` (0x2190) está bien para un emoji, pero los ideogramas chinos
    empiezan en U+4E00: un documento en chino, japonés o coreano exportaba **a un
    `.tex` sin su texto, y en silencio**. `isCjkScriptChar` separa ambos casos: lo
    que es escritura (Han —planos astrales incluidos—, kana, hangul, bopomofo)
    **se emite siempre**; lo que es símbolo se sigue descartando, pero ahora **se
    cuenta**. Su puntuación va por `isCjkCompanionChar` y no es lo uno ni lo otro:
    ver arriba, en el aviso de fuentes del PDF. Las dos cosas salen por `LatexIssues` (parámetro de salida
    de `toLatex`), y quien traduce y avisa es `ExportController::reportLatexIssues`
    —el módulo es puro y no traduce—. **No se bloquea la exportación**: el chino en
    LaTeX funciona, solo que con otro motor, y bloquear castigaría a quien cita tres
    ideogramas en un documento en español. Con escritura presente, el preámbulo
    cambia: `ctex` en la rama Unicode de `iftex` (elige fuente del sistema él solo,
    y va **antes** que `babel` para que los rótulos los siga fijando el idioma del
    documento) y un `\errmessage` en la de pdfTeX, que no puede componerlas de
    ninguna manera —un fallo con motivo es mejor que el «Unicode character not set
    up for use with LaTeX»—. Ese `.tex` **ya solo compila con `xelatex`/`lualatex`**;
    lo dicen un comentario en su cabecera y el aviso al exportar.
  *Limitación:* una tabla dentro de un elemento de lista sale fuera de la lista,
  porque Qt tampoco la anida en el documento: no hay información que usar.
  **Imágenes: export autocontenido.** `toLatex` recibe la ruta del `.tex` y **trae
  toda imagen junto a él** (`<stem>-imgN.ext`), de modo que el `.tex` compila esté
  donde esté (no depende de exportarse junto al `.md`). Las de formato incluible por
  pdfLaTeX (pdf/png/jpg/jpeg) se **copian byte a byte** (conservan formato y calidad);
  las que no soporta (`.svg`, `.gif`, `.bmp`, `.tiff`…) —o una incluible ilegible/
  remota— se **rasterizan a PNG** vía `doc->resource()` (que resuelve la ruta relativa
  por `baseUrl` y rasteriza el SVG con el mismo plugin `qsvg` que ya lo muestra en el
  editor). Se referencia el fichero traído (ruta escapada). Si no se puede traer, un
  marcador `\texttt{[imagen: …]}` inocuo (nunca un `%`, que comentaría la línea). Sin
  ruta de salida (tests) se mantiene la conducta previa: referencia directa de las
  incluibles, marcador para el resto.
- **DOCX**: serializador OOXML propio (`mdexport::toDocxDocumentXml`) empaquetado
  con el QZip privado; idioma/título incrustados, imágenes embebidas. Tres
  detalles que no se pueden relajar (los tres nacieron de un fallo real, ver
  `tst_docx`): (1) `xmlEsc` **descarta** los caracteres que XML 1.0 no admite
  (control C0, U+FFFE/U+FFFF, suplentes sueltos) —uno solo deja el
  `word/document.xml` mal formado y Word rechaza el paquete entero—; (2) cada
  `<w:gridCol>` lleva su `w:w`: sin anchura hay consumidores (Pandoc) que leen la
  tabla como si no tuviera columnas y **pierden todas las celdas**; (3) los
  enlaces van por **relación** (`<w:hyperlink r:id>` + `TargetMode="External"`,
  como Word), no por campo `w:fldSimple HYPERLINK`, que otros consumidores
  descartan entero, rótulo visible incluido. Las imágenes y los enlaces comparten
  el contador de rId, que empieza en 3 (1 = styles.xml, 2 = numbering.xml).
- **EPUB**: `mdexport::writeEpub` arma un EPUB 3 (`mimetype` sin comprimir primero,
  `META-INF/container.xml`, OPF, `nav.xhtml`, `toc.ncx`, CSS, un XHTML) con el QZip
  privado. **Reutiliza el HTML de Qt** (`toHtml`) como cuerpo, saneado a XHTML con
  `htmlBodyToXhtml` (`&nbsp;`→`&#160;`, elementos vacíos cerrados). Las piezas XML
  son funciones puras (`epubContentOpf`, `epubNavXhtml`, etc.). Cuatro cosas que hay
  que mantener, las cuatro nacidas de un libro que salía mal:
  - El idioma va por **`Language::bcp47()`, no por `Language::code`**. El `code` es
    la etiqueta canónica del programa (`mdlang::canonicalTag`), que separa con `_`
    porque así se llaman sus recursos; XML no admite esa forma, así que un
    `xml:lang="zh_CN"`/`<dc:language>zh_CN</dc:language>` invalida el libro entero
    para epubcheck y deja al lector sin idioma (separación silábica y lectura en voz
    alta incluidas). El EPUB es el único formato que emite `code` tal cual —ODF y
    DOCX van por `odfLang`/`odfCountry`, y por eso no les pasó—, y no se vio hasta
    que hubo un idioma con región: los otros nueve son iguales en las dos formas.
  - **El índice se arma con los encabezados** (`mdoutline::headingsOf`), anidado por
    niveles, y `epubAnchorHeadings` pone un `id` a cada `<hN>` del cuerpo para que
    los enlaces salten a alguna parte. Antes el libro llegaba al lector con una sola
    entrada, sin manera de ir a un capítulo. Ojo con el anidamiento: un `<ol>` sin
    `<li>` dentro no es válido y **un nav mal formado invalida el libro entero**,
    así que `epubNavList` lleva una pila de niveles (un salto de h1 a h3 abre UN
    nivel; un h1 tras un h3 no sube por encima de la raíz).
  - Las **casillas de tarea** las marca Qt con `li.unchecked`/`li.checked` y deja la
    regla que las pinta en el `<style>` de su `<head>`… que es justo lo que
    `htmlBodyToXhtml` descarta. `epubStyleCss` las redefine con `::before` (mejor
    soportado que el `::marker` de Qt); sin eso, hecha y pendiente son dos viñetas
    iguales.
  - Las **imágenes** conservan sus bytes originales cuando el formato es de los que
    entienden los lectores (png/jpg/gif/svg) y solo se rasterizan si no; el
    `media-type` del manifiesto se deriva de la extensión, no se da por hecho que
    todo es PNG. Reencodearlo todo inflaba las fotos y convertía los SVG en mapas de
    bits.

**Importación de otros formatos (`mdimport`).** *Archivo → Importar → Otros formatos*
convierte DOCX/ODT/RTF/LaTeX/reST… ejecutando **Pandoc** por `QProcess` (mismo
enfoque que los diagramas: sin dependencia enlazada, con degradación elegante si
falta). La lógica pura vive en `pandocimport`; el proceso, en
`MainWindow::importWithPandoc`. Lo que hace usable el resultado —cada pieza nació de
una pérdida real de contenido, toda ella cubierta por `tst_docx` y `tst_pandocimport`:

- **Metadatos**: `--standalone`. Sin él Pandoc parsea el título del documento (el
  estilo «Title» de Word) y lo tira, porque solo emite el cuerpo. Con él sale como
  front matter YAML, que es justo lo que el editor conserva verbatim (`DocumentIo`)
  y de donde la exportación lee `title`/`lang`. Un documento sin metadatos no gana
  ningún bloque, y uno vacío sigue produciendo salida vacía (de lo que depende el
  aviso «no produjo ningún contenido»).
- **Imágenes**: `--extract-media`. Van dentro del paquete, así que sin extraerlas
  Pandoc emite una ruta que no existe fuera de él. Se sacan a `<nombre>-media`,
  junto al documento de origen (`mediaDirFor`; si esa carpeta no es escribible se
  cae a `AppLocalDataLocation` en vez de abortar la importación), y el Markdown las
  referencia por ruta **absoluta**: el documento importado aún no tiene ubicación en
  disco, así que una relativa no resolvería.
- **`repairImages`**: convierte a `![alt](ruta)` el `<img>` crudo que Pandoc emite
  cuando la imagen lleva tamaño (GFM no lo expresa) y rellena el texto alternativo
  vacío. Ambas cosas las arregla `mdrender::imageMarkdown`, que es donde vive esa
  regla porque **también** la necesita *Insertar → Imagen*: `setMarkdown` **descarta**
  `![](ruta)` sin insertar nada —ni la imagen ni un hueco—. Al abrir lo evita ya `mdlink::protect`,
  pero un rótulo sigue haciendo falta para quien no ve la imagen.
- **`htmlTablesToMarkdown`**: Pandoc cae a HTML crudo cuando GFM no expresa la
  tabla (celdas combinadas, celdas con varios párrafos, tablas anidadas), y con
  `MarkdownNoHTML` eso se vería como texto literal. Se convierte a tabla de tuberías
  aplanando lo que Markdown no tiene (los bloques de una celda quedan en una línea,
  el `colspan` se reparte en celdas vacías), conservando el formato en línea. Los
  bloques de código se saltan (un ` ``` ` con un `<table>` dentro es texto del
  usuario) y, si el fragmento no se puede parsear, se deja intacto.

## Empaquetado multiplataforma

El código es Qt6 puro y portable (sin `#ifdef Q_OS_*` ni APIs POSIX). En
`CMakeLists.txt`: `add_executable(... WIN32 MACOSX_BUNDLE ...)` (cada flag lo ignora
la plataforma que no toca, Linux igual que antes), reglas `install`, despliegue de
Qt (`qt_generate_deploy_app_script` → windeployqt/macdeployqt) solo en Win/macOS, e
**iconos de SO**: `src/icons/md-editor.ico` (Windows, vía recurso `md-editor.rc`) y
`md-editor.icns` (macOS, copiado al bundle + `MACOSX_BUNDLE_ICON_FILE`). El icono de
ventana en runtime ya lo fija `main.cpp` con `app.setWindowIcon`.

**Corrector: motor estático.** Hunspell se enlaza **estático** por defecto
(`SPELL_CHECK_STATIC`, busca el `.a`/`.lib` forzando el sufijo): el motor viaja
DENTRO del ejecutable, así que el paquete no depende de ninguna `.so/.dll/.dylib`
de Hunspell (`ldd` no lo muestra). Esto es lo que cierra el empaquetado en
Windows/macOS, donde `windeployqt`/`macdeployqt` solo despliegan Qt: al ir
estático **no hay biblioteca de terceros que desplegar**. Para esas builds se
necesita un Hunspell con su `.a`/`.lib` estático: Homebrew (`brew install
hunspell`) o vcpkg (`hunspell:x64-windows-static`). Con `-DSPELL_CHECK_STATIC=OFF`
vuelve al enlace dinámico.

**El motor tiene que ir en el paquete, y eso no se ve.** Hasta la 2.8.3 inclusive,
los tres binarios descargables salieron **sin corrector**: `release.yml` no
instalaba Hunspell en ningún sistema, CMake dejaba `HAVE_HUNSPELL` sin definir y
`SpellChecker` compilaba como stub inerte. Nada lo avisaba —«no encontrado» era un
simple `message(STATUS)`— y los tests del corrector pasan igual (se saltan solos
sin motor). Dos defensas contra que se repita: los jobs de release configuran con
**`SPELL_CHECK_REQUIRED=ON`**, que convierte «Hunspell no encontrado» en error de
configuración, y la detección tiene **respaldo sin `pkg-config`**
(`find_path`/`find_library`), que es lo que dejaba fuera a Windows. Cómo se obtiene
el motor en cada job: `libhunspell-dev` (Linux), vcpkg
`hunspell:x64-windows-static-md` —estático pero con CRT dinámico, como Qt— y, en
macOS, **compilado de fuente universal** (`-arch arm64 -arch x86_64`): `brew
install hunspell` solo da la arquitectura del runner y la mitad x86_64 no
enlazaría.

**Diccionarios del corrector.** Linux usa los del sistema (`/usr/share/hunspell`) y
**no los empaqueta** (duplicarían 5 MB de lo que el escritorio ya suele traer);
Windows y macOS no tienen ninguno, así que viajan los **9 idiomas de la interfaz
que tienen diccionario** (el chino no: ver el corrector, arriba)
dentro del paquete. No están en el repositorio (`.gitignore`: son de terceros,
pesan 24 MB sin comprimir y cambian por su cuenta): los trae al empaquetar
`scripts/fetch-dictionaries.sh <destino>` desde el repositorio de diccionarios de
LibreOffice, con las licencias de cada idioma en `licenses/<idioma>/` y un
`THIRDPARTY-DICTIONARIES.txt`. Ojo con los nombres: el destino se normaliza a
`<idioma>_<REGIÓN>` porque upstream el alemán es `de_DE_frami` y el francés
`fr_FR/dictionaries/fr`, y con esos nombres `mdspell::pickDictionary` no los
encontraría. El script no usa `python`/`jq` a propósito: corre también en el runner
de Windows (Git Bash). Sigue existiendo `scripts/bundle-dictionaries.sh`, que copia
los del sistema para una build local de Win/Mac, y el bloque `install` condicional
de `dictionaries/` para quien prefiera esa vía.

## Internacionalización (importante y con trampas)

Todos los textos visibles pasan por `tr()`. El idioma de origen es el **español**;
hay `.ts` para en, de, fr, it, pt, pl, nl, ro, zh_CN en `translations/`. El test
`tst_translations` (script `tests/check-translations.sh`) **falla** si algún `.ts`
tiene cadenas sin traducir (`type="unfinished"`) o se desincroniza del código.

Flujo al añadir/cambiar texto con `tr()`:

```bash
cmake --build build --target update_translations   # lupdate: refresca los .ts
# traducir las nuevas entradas en los 9 .ts objetivo, luego recompilar
```

- **`md-editor_es.ts` es parcial a propósito** (solo las formas de plural, que el
  texto de origen no puede expresar). En `CMakeLists.txt` se pasa como
  `PLURALS_TS_FILE`, no en `TS_FILES`, para que `update_translations` lo mantenga
  filtrado a `-pluralonly` y no lo infle con todas las cadenas.
- **Atajos en tooltips**: no se traducen a mano; se derivan del propio atajo con
  `QKeySequence::NativeText` para que se localicen solos y no se desincronicen.
- **Plurales**: usar `%n` (`tr(...)`/numerus). Polaco y rumano necesitan **3**
  formas; el resto, 2.
- Al editar `.ts` a mano, respetar exactamente la estructura
  `<source>…</source>` + `<translation>…</translation>` y no borrar el `<source>`.
- Cadenas que **no** deben traducirse: nombres de fichero generados (p. ej.
  `imagen-<fecha>.png`) usan `QStringLiteral`, no `tr()`. El test `tst_translations`
  solo corre con `bash`, así que en Windows ese test se omite (guard en CMake).
- **Etiqueta canónica de idioma (`mdlang::canonicalTag`).** Los códigos llegan de
  sitios muy distintos y escritos de todas las maneras —el ajuste del menú, el
  locale del sistema, el `lang:` del front matter de un documento ajeno (`es`,
  `es-ES`, `es_ES`, `zh-Hans`)— y todos tienen que acabar en el **mismo nombre** para
  encontrar el mismo recurso. Antes cada consumidor normalizaba por su cuenta
  (`code.left(2)`, `section('_', 0, 0)`, un `switch` sobre `QLocale::Language`), y
  las tres formas colapsan el chino simplificado y el tradicional en un solo `zh`
  aunque sean **dos recursos distintos** (manual y traducción propios). El módulo
  puro `langtag` lo centraliza: recorta la región (`es_ES` → `es`) y decide el chino
  por su **sistema de escritura**, no por el territorio —`zh_SG` es simplificado y
  `zh_HK` tradicional, y ninguno se llama `CN` ni `TW`—, así que `zh`/`zh_CN`/
  `zh-Hans`/`zh_SG` → `zh_CN` y `zh-Hant`/`zh_TW`/`zh_HK` → `zh_TW`. **Solo el chino
  se consulta a `QLocale`**: un código que Qt no reconoce devuelve el locale «C», y
  de ahí saldría un idioma que nadie pidió, así que para el resto vale el prefijo de
  la cadena. Lo usan `mdhelp::helpSuffixForLanguage` y `mdexport::languageForCode`.
  No lo usa `mdspell::pickDictionary`, y es deliberado: ahí el código no nombra un
  recurso del programa sino el **archivo de diccionario** que se busca en disco, donde
  colapsar la región (`es_MX` → `es`) es lo correcto.
- **Qué manual abre cada idioma** (`mdhelp::helpSuffixForLanguage`,
  `helpdialog.cpp`): el sufijo se compone con la etiqueta canónica (`de` → `_de`; el
  español es la base, sin sufijo) y **se comprueba que el recurso existe**; si no,
  cae al inglés. Así un idioma de la interfaz cuyo manual aún no esté traducido no
  abre un visor en blanco, y **estrenar un manual es soltar sus dos `.md` en el
  `.qrc`**, sin lista de `case` que ampliar. Lo vigila
  `suffixPicksTheManualOfTheLanguage` en `tst_help`, que además exige que el sufijo
  devuelto lleve a un archivo legible.
