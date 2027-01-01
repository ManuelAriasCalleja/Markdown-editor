# Registro de cambios

Todos los cambios relevantes de **md-editor** se documentan en este archivo.

El formato sigue, a grandes rasgos, [Keep a Changelog](https://keepachangelog.com/es/),
y el proyecto usa [versionado semántico](https://semver.org/lang/es/).

## [Sin publicar]

### Añadido

- `install.sh --minimize` (lo mismo que `-m`): instala la versión que menos ocupa en disco.

### Corregido

- `sudo ./install.sh` compilaba como root y dejaba en `build/` archivos suyos, con los que a veces ya
  no se podía compilar sin `sudo`. Ahora, si el código fuente es del usuario que lo llama, compila con él y
  le devuelve los que hubiera.
- `install.sh` rechaza lo que no entiende (`install.sh minimize`) en vez de instalar la versión normal.

## [2.14.0] — 2027-01-01

Más de 500 errores corregidos, casi todos salidos de una auditoría del programa entero y de abrir y
guardar miles de documentos reales. Lo que se sabe que queda está en `ERRORES-DETECTADOS.md`.

### Añadido
- **Anclas de HTML** (`<a id="x"></a>`): en vez de la etiqueta se ve una marca pequeña, con su
  nombre al pasar el ratón. Se conservan al guardar, al copiar y pegar, y al exportar a HTML y EPUB.
- **Seguir un enlace con el teclado** (*Ver → Seguir enlace*, Ctrl+Intro), también en la vista de
  fuente, y **volver** al sitio de partida (*Ver → Volver*, Alt+←), aunque sea otro documento.

### Corregido
- **El HTML de un documento se estropeaba al guardar:** a cada etiqueta (`<br>`, `<details>`,
  `<a id="x">`) se le ponía una barra delante, y en GitHub salía como texto.
- **Los enlaces a `#sección` no llevaban a ninguna parte**, y los de `otro.md#sección` abrían el
  archivo sin ir a ella. Ahora van al ancla o al encabezado.
- **Las celdas vacías de una tabla se combinaban con la de al lado**, y al guardar y reabrir los
  datos cambiaban de columna. Los archivos ya guardados se leen bien.
- **Una tabla con solo la cabecera** dejaba de ser una tabla al reabrir, y perdía la alineación.
- **Una tabla dentro de una cita o de un aviso** se salía de él al guardar. El botón *Cita* sirve
  también para las tablas.
- **Los avisos (`> [!NOTE]`) dejaban de serlo al guardar** si el texto iba en la línea de debajo,
  como se escriben en GitHub, o si había dos seguidos.
- **Dos citas seguidas** se unían en una al guardar, y una cita detrás de un aviso pasaba a ser
  parte de él.
- **Un enlace con código dentro** se guardaba partido en varios.
- **Las imágenes con enlace**, como las insignias de un README, perdían el enlace al guardar, y las
  que no tienen texto alternativo desaparecían al abrir el documento.
- **El HTML se guarda tal como estaba,** con sus líneas: los comentarios dejaban de cerrarse, y las
  direcciones con `&` cambiaban.
- **El código sangrado con líneas largas** se partía en dos, y con dos `$` ganaba acentos graves.
- **Los tabuladores de los bloques de código** y lo que sigue al lenguaje (`` ```python title="x" ``)
  se conservan.
- **Un front matter cerrado con `...`** escondía el documento hasta la siguiente raya.
- **`__negrita__`** se guardaba como cursiva, y se perdían la negrita del código en la cabecera de una
  tabla y el `_subrayado_` en un enlace.
- **Una lista con sus elementos separados por líneas en blanco** se guardaba sin ellas, y una tabla
  pegada al párrafo de arriba, como texto.
- **Un salto de línea dentro de un párrafo** (dos espacios o una barra al final de la línea, o
  Mayús+Intro en el editor) se guardaba como otro párrafo, y en una lista, como otra viñeta.
- **Un enlace llamado `[X]` en una lista** se tomaba por una tarea hecha.
- **Exportar a LaTeX**, probado con 102 documentos públicos, de los que 15 daban un archivo que no se
  podía compilar:
  - Las tablas largas o anchas se cortaban en el borde de la página. Ahora se parten y repiten la
    cabecera, y las líneas largas de código también se parten.
  - Un bloque de código o un segundo párrafo dentro de una lista la cerraban, y la numeración volvía a
    empezar. Las tablas de una cita se salían de ella.
  - En el código, `--opcion` salía con una raya, y las comillas rectas, tipográficas. En español
    `"a"` salía como `.a"`, y el `3.14` de una fórmula, como 3,14.
  - Los textos en cirílico, griego, hebreo o vietnamita no compilaban. Hay que usar `xelatex` o
    `lualatex`, y el programa avisa.
  - Los árboles de directorios (`├──`) y las flechas de los bloques de código ya no se pierden.
  - Las imágenes conservan su enlace, y los enlaces a otra sección del documento funcionan.
- **Una fórmula `$$` de varias líneas** se duplicaba en cada guardado.
- **Lo escrito junto a una fórmula:** tras pulsar Intro se perdía la primera letra, y lo que se pegaba
  o insertaba a su lado (la fecha, un símbolo, una letra con tilde) se veía pero no se guardaba.
- **Intro dentro de una celda,** o pegar varias líneas, abría otra columna al guardar, y al reabrir se
  perdía la última. Ahora se guardan en la misma celda, separadas por un espacio.
- **Las pestañas abiertas después de arrancar** no guardaban su borrador, y un cierre inesperado
  perdía su trabajo.
- **Diagramas:** una tabla justo detrás desaparecía al guardar, lo que se escribía junto a la imagen no
  se guardaba, y al llegar el dibujo el cursor saltaba a ella.
- **Varias líneas cortas seguidas** con salto forzado perdían letras en cada guardado.
- **Una clase como `[^a-z]` en el código de una lista** ganaba espacios en cada guardado.
- **La vista previa de una página web intentaba abrir las imágenes que no debe** (un dispositivo,
  una ruta de red), y con algunos complementos de Qt se quedaba colgada.
- **Los Markdown en UTF-16** (el «Unicode» del Bloc de notas) **se abrían con el texto destrozado**.
  Ahora se ofrece convertirlos a UTF-8, como los demás textos antiguos.
- **Los Markdown con saltos de línea de Mac antiguo** se abrían en una sola línea.
- **Un archivo que fallaba a mitad de la lectura** (un USB dañado, la red) se abría como si
  estuviera completo, y al guardar se perdía el resto. Ahora se avisa y no se abre.
- **Un binario o un UTF-16 sin marca** se abría como Markdown sin avisar y se estropeaba al guardar.
- **Un documento que empezaba por una raya (`---`)** escondía todo lo que hubiera hasta la
  siguiente. También con un front matter vacío.
- **Guardar un Markdown cambiaba sus finales de línea** (los de Windows, por ejemplo) y le quitaba
  la marca del principio, sin avisar. Ahora se conservan, y si el archivo mezcla varios se avisa al
  abrirlo.
- **Los Markdown guardados acababan con una línea en blanco de más**, y los que empiezan por una
  tabla ganaban otra al principio.
- **Las imágenes y los enlaces relativos de un documento recién guardado**, o guardado en otra
  carpeta, no se encontraban hasta cerrarlo y volver a abrirlo.
- **No se podía guardar un archivo** si su carpeta no admitía archivos nuevos, si su nombre era muy
  largo o si estaba montado suelto, como en los contenedores.
- **Guardar separaba los archivos unidos por un enlace duro:** el otro se quedaba con la versión
  vieja.
- **Abrir una tubería con nombre** bloqueaba el programa.
- **Las páginas web en griego, turco, ruso, japonés y otras codificaciones antiguas** se abren con
  la que ellas mismas declaran. Antes no estaba en la lista y salían ilegibles.
- **Al convertir una página web antigua** se le añade la declaración de UTF-8 si no tenía ninguna, y
  se corrige aunque haya un comentario delante. Los navegadores podían mostrar mal las tildes.
- **Guardar una página web** cambiaba el texto, los comentarios y los scripts que mencionaran otra
  codificación.
- **Al convertir un LaTeX o un programa antiguo** se corrige también la codificación que declara
  (`inputenc`, `coding:`): las tildes salían mal al compilarlo.
- **La muestra del diálogo de conversión** salía vacía si el texto no tenía tildes.
- **En los bloques de código**, un `//`, `#` o `/*` dentro de un texto entre comillas
  (`"https://…"`, `"src/*"`, `"#ff0000"`) se pintaba como comentario, a veces hasta el final del
  bloque y también al exportar. Los textos muy largos o de varias líneas (`"""…"""` en Python, las
  plantillas de JavaScript) se quedaban sin color, y en CSS los selectores `#id` salían como
  comentarios.
- **`==Resaltado==`** no se veía si dentro había negrita, cursiva o código.
- **Los colores del código** se leían mal sobre su fondo en los temas Claro, Oscuro, GitHub Light y
  Solarized, sobre todo con la luz cálida.
- **Dar formato o compactar un XML** quitaba o añadía espacios del texto si había un comentario
  entre dos elementos, o si llevaba XHTML escrito con prefijo.
- **Un XML 1.1 correcto** se marcaba como erróneo, no se le podía dar formato y, si era un SVG, no
  se veía.
- **El esquema de un YAML** omitía claves como `/users/{id}`, `c#` o las muy largas, y colgaba su
  contenido de la clave anterior. El de un INI omitía `Name[es]` y las claves que seguían a un valor
  como `[%H:%M`, y tomaba por nombre de la sección el comentario de detrás.
- **Un nombre largo con un emoji** podía salir en el esquema acabado en un carácter roto.
- **El color de los archivos XML** se descuadraba con un apóstrofo en un comentario del DOCTYPE o en
  una instrucción, y no se coloreaban los elementos que empiezan por `_`. En XHTML, tras un `<script
  src="…"/>` se perdía el color del resto.
- **En TOML**, la última fila de una lista de varias líneas se coloreaba como una sección.
- **Pulsar Intro** tras `#menu {` en CSS no sangraba, y tras `- |` en YAML añadía otro elemento en
  vez de entrar en el texto.
- **Una línea muy larga de CSS** podía dejar el programa parado varios segundos.
- **En JSON**, cualquier carácter de control se anunciaba como un tabulador. Ahora se dice cuál es.
- **Exportar a DOCX, EPUB u ODT con el disco lleno** anunciaba que había ido bien, dejaba un archivo
  roto y se perdía el que hubiera con ese nombre. Ahora avisa y el anterior sigue como estaba.
- **En el ODT, una tabla detrás de una lista desaparecía entera**, y con una imagen con enlace (una
  insignia) desaparecía todo lo que iba después.
- **El ODT perdía la estructura:** los encabezados eran párrafos en negrita, las tareas hechas y las
  pendientes salían iguales, una lista que empezaba en 5 lo hacía en 1, y las imágenes grandes se
  cortaban. Las reglas horizontales tampoco salían.
- **En el DOCX, cada lista numerada seguía la cuenta de la anterior** y no respetaba el número en el
  que empezaba.
- **En el DOCX, lo que iba dentro de una cita o de una lista se salía de ella** (listas, código,
  tablas, el segundo párrafo de un elemento), y los encabezados dejaban de serlo.
- **Imágenes en el DOCX:** las más altas que la página se cortaban, las que tenían enlace lo perdían
  y las que no se encontraban desaparecían sin rastro. Ahora queda su texto alternativo, que también
  llevan las demás.
- **El código del DOCX sale con sus colores**, como en los demás formatos.
- **Algunos EPUB no se podían abrir:** con ciertas listas anidadas, con una regla horizontal dentro
  de una lista, con un elemento de lista creado con Intro detrás de texto con formato, o con
  caracteres de control en el texto.
- **En el EPUB se intercambiaban las imágenes** si el documento ya las llamaba `images/image1.png`.
  Las líneas de código salían demasiado separadas, y el índice saltaba a otro sitio si había un
  ancla `sec1` o un encabezado dentro de una lista.
- **En lo exportado, los enlaces a una sección (`#titulo`) no llevaban a ningún sitio** en HTML,
  EPUB, DOCX y ODT.
- **Una imagen con `&` en el nombre** no se incluía en el HTML ni en el EPUB.
- **Al exportar un documento ajeno podía incluirse un archivo privado** que se hiciera pasar por una
  imagen (`![x](../clave?.png)`). Ahora solo se incluye lo que de verdad lo es.
- **Al exportar podía salir otra imagen con el mismo nombre**, la de la carpeta desde la que se
  abrió el programa, si faltaba la del documento.
- **Una página web exportada a HTML** llevaba dos títulos.
- **Diccionario personal**: añadir una palabra en una pestaña borraba las que se habían añadido en
  otra, y seguía subrayada en las demás. Lo añadido y lo ignorado vale ahora para todas.
- **Textos grandes**: abrir un texto de cientos de kilobytes, cambiar de tema o añadir una palabra
  al diccionario podía congelar la ventana muchos segundos.
- **Corrección ortográfica**: el aviso de que falta un diccionario salía una vez por cada pestaña, y
  al descargarlo solo se activaba en una.
- **Descargar un diccionario**: el de inglés británico o portugués de Portugal instalaba el
  americano o el brasileño como si fuera el pedido; con el disco lleno quedaba uno roto que lo
  subrayaba todo; y con una conexión que no contestaba, la descarga no acababa nunca.
- **Corrección ortográfica**: salían como faltas las palabras con las tildes separadas de la letra
  (textos de macOS o de un PDF) o con guiones opcionales, las que tienen solo una parte en negrita,
  los ordinales (1.º, 2.ª, nº), las etiquetas HTML, los rótulos de avisos y notas y los atajos como
  `:smile:`.
- **Diagramas**: abrir un documento con muchos lanzaba todos los dibujos a la vez; ahora se hacen de
  dos en dos y se descartan los que ya no hacen falta.
- **Diagramas**: abrir un documento ajeno podía conectar a Internet o meter en la imagen un archivo
  del equipo. La vista previa ya no abre lo que cite un diagrama (`!include` de un archivo o una
  dirección, imágenes): lo dice o, si es un grafo de Graphviz, lo dibuja sin la imagen.
- **Diagramas**: tras editar uno, el primer Ctrl+Z no deshacía nada.
- **Diagramas**: con «Previsualizar diagramas» desactivado, la imagen podía volver a aparecer.
- **Diagramas**: dos citas seguidas con un diagrama cada una se dibujaban como uno solo.
- **Diagramas**: cerrar la pestaña mientras se dibujaba un Mermaid dejaba un navegador abierto en
  segundo plano, y editar uno durante mucho rato gastaba memoria sin límite.
- **Diagramas**: se avisaba de un error que ya se había corregido, y el de PlantUML no decía cuál
  era ni en qué línea.
- **Una entidad HTML (`&copy;`, `&quot;`, `&rarr;`…) deshacía la lista, el encabezado o la cita**
  que empezaba por ella, y cortaba la negrita y los enlaces. Las menos corrientes (`&check;`,
  `&langle;`) se veían como texto.
- **Un `<` escrito como `&lt;` delante de un enlace o de una negrita** se guardaba como una
  etiqueta, y el texto desaparecía al reabrir, también en los títulos y en la cabecera de una tabla.
  Escapado (`\&lt;`), se convertía en otra cosa.
- **Las notas al pie definidas dentro de una lista o de una cita se borraban al abrir**, y dos
  definidas en líneas seguidas se guardaban como una sola.
- **Tab al principio de un elemento de lista** ponía un tabulador que, al guardar, convertía el
  elemento en código y pegaba los siguientes. Ahora lo sangra, y *Mayús+Tab* le quita la sangría.
- **Cambiar la sangría de un elemento de lista** dejaba atrás sus párrafos, su código y sus
  sublistas, que pasaban a ser del elemento de encima, y en una lista numerada la cuenta volvía a
  empezar.
- **Intro dentro de un bloque de HTML** lo partía en dos y llenaba su contenido de barras. Ahora
  añade una línea, también si se deja vacía.
- **El HTML de varias líneas en una lista dentro de una cita** ganaba dos espacios en cada guardado.
- **Detrás de un bloque de código sangrado**, una cita con una lista de varios párrafos se partía al
  guardar, y los signos escapados perdían su barra.
- **Un bloque de código sangrado con tabuladores y pegado al texto de una lista** se convertía en
  elementos de la lista. En otros casos, también dentro de una cita, los tabuladores del código se
  cambiaban por espacios.
- **Mayús+Intro dentro del código** dejaba un carácter invisible en el archivo o sacaba el código de
  su cita. Ahora es otra línea.
- **Al unir un párrafo a un bloque de código**, las marcas de la negrita y de los enlaces aparecían
  dentro del código.
- **Las líneas en blanco con las que empieza un bloque de código** se perdían al abrir, y uno vacío
  al principio del documento desaparecía.
- **El lenguaje de un bloque de código con tildes** se estropeaba más en cada guardado.
- **La segunda línea de un párrafo, muy sangrada y que empieza por `>` o por tres acentos graves**,
  se convertía en un bloque de código.
- **El código sangrado detrás de una línea horizontal** cambiaba en el segundo guardado.
- **Abrir un listado largo sangrado con espacios** podía tardar varios segundos, y abrir o guardar
  un párrafo larguísimo con mucho formato tarda ahora bastante menos.
- **El título de los avisos se leía mal** en casi todos los temas. Ahora su tono se ajusta al fondo.
- Un documento con dos `$$` sueltos (el PID de una shell, por ejemplo) ya no se toma entero por una
  fórmula ni se destroza al guardar, tampoco si el primero empieza un párrafo.
- Escribir, borrar, cortar o pegar sobre una fórmula seleccionada, o sobre una parte, ya no hace que
  reaparezca al guardar ni que se pierda lo escrito, tampoco con una letra con tilde.
- Ctrl+Retroceso y Ctrl+Supr sobre una palabra pegada a una fórmula ya no borran un trozo de ella.
- Pulsar Intro dentro de una fórmula ya no la parte en dos: el párrafo se divide detrás de ella.
- El diálogo de fórmulas avisa de lo que no se podría volver a leer del archivo y no deja aceptarlo;
  los `$` que se escriban en él se quitan solos.
- Una fórmula de varias líneas dentro de una lista se guarda con su sangría si alguna línea empieza
  por un signo: otros programas la tomaban por otro elemento.
- Las fórmulas vacías o que no dibujan nada ya no desaparecen del archivo: se ve su código hasta que
  se rellenan.
- Un precio (`$5`) delante de una fórmula ya no la estropea, y `$5-$10` o `US$5 y US$10` ya no se
  muestran como una fórmula.
- En una tabla dentro de una cita, un signo de dólar y la fórmula de la celda siguiente ya no se
  unen en una sola celda.
- Un acento grave escapado, o un código en línea que sigue en la línea siguiente, ya no estropean
  las fórmulas ni el código de su párrafo.
- El título de un enlace o de una imagen con signos de dólar ya no gana acentos graves al guardar.
- Las fórmulas de la cabecera de una tabla ya no pasan a negrita al guardar, y conservan la que
  tuvieran en el archivo.
- Una fórmula de varias líneas dentro de una cita ya no muestra ni exporta los `>` de la cita, y las
  que siguen a su cierre se reconocen.
- Un `$` escrito junto a una fórmula, aunque esté en negrita o en cursiva, ya no la rompe al reabrir
  el archivo.
- Resaltar una fórmula, o soltar un texto a su lado, ya no pierde texto al copiar, al cortar ni al
  exportar a LaTeX.
- La negrita puesta a una fórmula se guarda, y se conserva al copiarla y pegarla.
- Se dibujan las órdenes escritas sin llaves (`\hat x`, `\frac12`, `x_\text{max}`) y cualquier letra
  con `\mathbb`.
- Las matrices `array` ya no pintan la indicación de sus columnas y las alinean como dice; la norma
  y `Vmatrix` llevan su doble barra.
- El índice de una raíz ya no invade la línea de arriba, `\sqrt` admite un emoji sin llaves, y `\\`
  ya no pinta una barra en las fórmulas de dos alturas.
- `- `, `# ` y `> ` funcionan también delante de una fórmula, y los símbolos `:nombre:` detrás.
- Abrir una línea muy larga con muchos signos de dólar y código ya no deja el programa parado.
- El aviso de que falta Mermaid o PlantUML ya no pasa a ser texto del archivo al borrarle o
  cambiarle una palabra, ni con «Reemplazar todo»: buscar y reemplazar se saltan las
  previsualizaciones de los diagramas. Un párrafo que se uniera al aviso perdía además los enlaces y
  la negrita.
- Retroceso vuelve a funcionar en lo que sigue a un diagrama: borra una línea vacía, sale de una
  lista y quita la sangría.
- Al cambiar de idioma descartando los cambios, el arranque siguiente ya no ofrece recuperarlos.
- MAYÚSCULAS, minúsculas, Capitalizar y Tipografía inteligente con el cursor en la imagen de un
  diagrama ya no la cambian por un carácter extraño que acababa en el archivo.
- Lo que se empieza a escribir sobre la imagen de un diagrama con una tecla muerta, un método de
  entrada, una selección o pegando ya no queda partido en dos párrafos. Tampoco lo que se inserta
  desde los menús: texto plano, Markdown, símbolos, fragmentos, enlaces, fechas o fórmulas.
- Tras deshacer o rehacer mientras se escribe un diagrama, el cursor sigue en su código y no en la
  imagen.
- El tabulador sobre la imagen de un diagrama ya no añade una línea al archivo.
- Lo escrito detrás de un diagrama que está en una lista o una cita se queda dentro de ella, en vez
  de partirla en dos.
- En una tabla citada, la primera celda de la cabecera ya no pierde la negrita ni gana un «·» o un
  espacio.
- Una línea entre saltos forzados que es solo un signo (`-`, `#`, `1.`, `---`) ya no se convierte en
  una lista, un título o una raya al volver a abrir el archivo. Y un párrafo con una línea que es
  solo `*`, `+` o `1.` y acaba en dos espacios ya no se parte en una lista.
- Tras recuperar un documento de un cierre inesperado, no volvía a haber copia de seguridad hasta
  que se tecleaba algo: otro cierre lo perdía. Ahora se guarda en el momento.
- Al recuperar un documento sin título, o cuyo archivo ya no existía, se perdían los metadatos del
  principio (título, idioma…).
- Si el archivo se había guardado después del cierre inesperado, recuperar ponía encima la versión
  vieja y al guardar se perdía la nueva. Ahora se avisa y lo recuperado se abre aparte, sin título.
- Al abrir un archivo con la vista dividida y el cursor en el panel de código, ese panel se quedaba
  vacío, y lo que se escribiera en él sustituía al archivo entero al guardar.
- Guardar o exportar con un punto en el nombre («Informe v1.5») no añadía la extensión, y el
  documento pasaba a verse como texto plano.
- Un documento abierto por primera vez dejaba el cursor al final: lo tecleado iba a parar allí. Lo
  mismo pasaba con las plantillas y los documentos importados.
- Si la copia de recuperación no se podía escribir (disco lleno, sin permiso), no se avisaba ni se
  volvía a intentar.
- «Guardar como» encima de un archivo abierto en otra pestaña dejaba dos pestañas del mismo archivo,
  cada una pisando a la otra. Ahora avisa y no guarda.
- Si otro programa escribía en el archivo mientras se estaba abriendo, el cambio pasaba inadvertido
  y al guardar se borraba sin preguntar.
- Un archivo que dejaba de poder leerse un rato provocaba avisos falsos de que había cambiado en el
  disco.
- Si el archivo volvía a cambiar con el aviso de cambio en disco abierto, no se respetaba la última
  respuesta y se podían perder los cambios propios.
- Tras elegir «Conservar los míos» y deshacer, el documento salía como guardado aunque en el disco
  hubiera otra cosa.
- Cuando un archivo se recargaba por un cambio en disco, la vista saltaba a otro sitio, y en la
  vista dividida el otro panel volvía arriba.
- Un archivo antiguo recién convertido a UTF-8 se trataba como si tuviera cambios del usuario cada
  vez que cambiaba en el disco, y volvía a preguntar la codificación.
- Al cambiar de idioma quedaba activa la última pestaña y no la que se estaba viendo.
- Dos arranques a la vez podían abrir dos ventanas vacías y borrar la sesión guardada. También la
  borraba cambiar de idioma en una segunda ventana sin documentos.
- Si se cancelaba el cierre de una ventana que había pasado su documento a otra, esa ventana ya no
  guardaba la sesión.
- Con otra carpeta temporal (TMPDIR), una segunda ejecución no veía la ventana abierta y ofrecía
  recuperar, y borraba, sus copias de seguridad.
- Si la última ventana estaba bloqueada, los archivos que se abrían desde fuera no se abrían en
  ninguna.
- Una ventana podía no ver que ya había otra si las dos arrancaban o se cerraban a la vez.
- Al abrir de golpe miles de archivos con el programa en marcha, no se abría ninguno.
- Un archivo que se abría desde fuera mientras la ventana preguntaba si guardar antes de cerrarse se
  perdía sin aviso, y lanzar el programa en ese momento no abría nada. Ahora se abre una ventana
  nueva.
- Los botones de los diálogos (Guardar, Descartar, Cancelar…) salían en inglés en rumano, en
  portugués de Portugal y, en Windows y macOS, en todos los idiomas.
- En Flatpak con Wayland, la ventana podía salir sin su icono.
- **En el PDF y al imprimir:**
- - Las líneas largas de código se cortaban en el borde de la página. Ahora se parten.
- - Al pedir solo unas páginas se imprimía el documento entero.
- - Las citas y los avisos salían sin sangría, y el texto, a 8 mm del borde del papel. Ahora hay 2
  cm por cada lado, o los márgenes que se elijan si son mayores.
- - Sin *Números de página*, las hojas seguían numeradas y las imágenes anchas se cortaban. Ahora
  esa opción solo quita el número.
- - Una imagen más alta que la página se repartía entre varias hojas. Ahora se encoge para caber en
  una.
- - Con un tema oscuro, el código apenas se leía sobre el papel, y en la vista previa todo el texto
  salía casi blanco. El código se exporta siempre con los colores del tema claro, también a HTML,
  ODT y EPUB.
- - El resaltado `==texto==` perdía su fondo, también en HTML, ODT y EPUB.
- **Las imágenes anchas dentro de una lista, una cita o una tabla** se cortaban o tapaban la celda
  de al lado, en pantalla y en el papel.
- **Imprimir o exportar la selección** cambiaba los números de las listas, y dejaba el código sin
  colores y el primer párrafo sin su formato.
- **«Copiar como HTML»** copiaba el documento entero aunque hubiera algo seleccionado.
- **En la vista de código,** «Copiar como Markdown», «Selección a PDF» e «Imprimir selección» no
  usaban lo que se veía seleccionado.
- **Si fallaba la exportación a PDF** (un disco lleno, por ejemplo) se perdía el PDF que ya había.
- **Exportar a LaTeX un `.tex` abierto** proponía el mismo archivo y lo sustituía. Ya no deja
  exportar encima del documento abierto.
- **Exportar a texto plano** perdía los números, las viñetas y las casillas de las listas, ponía un
  signo extraño en el sitio de cada imagen y repartía cada tabla en una línea por celda.
- **El título y el idioma del front matter** se leían mal si había un comentario, comillas escapadas
  o triples, un texto en varias líneas o en la de debajo, o una clave igual dentro de otra
  (`author:` con su `title:`).
- **Las fórmulas escritas con signos como `α`, `≤` o `²` se exportan bien a LaTeX.** El archivo no
  compilaba con pdflatex o, con xelatex, perdía esos signos sin avisar.
- **Las fórmulas con `align`, `gather`, `split` o `\tag`, las que tienen una línea en blanco y las
  de bloque dentro de una tabla** daban un LaTeX que no compilaba.
- **Exportar a LaTeX ya no sobrescribe imágenes tuyas** que se llamen como las que crea la
  exportación (`informe-img1.png`), ni las de otro documento exportado en la misma carpeta.
- **Si la exportación a LaTeX falla, la anterior se queda entera**, y si falta alguna imagen se
  avisa al terminar.
- En las tablas exportadas a LaTeX, las palabras cortas ya no se parten por la mitad, una imagen
  ancha no empuja fuera de la página a la otra columna y, con muchas columnas, el texto de las
  celdas no se solapa.
- Una imagen muy alta se cortaba por abajo en el LaTeX.
- Los textos en hebreo y árabe salían en el LaTeX con las palabras en orden inverso.
- El aviso de que falta Mermaid o PlantUML ya no aparece en lo que se exporta, imprime o copia como
  HTML.
- Un párrafo que empieza por un salto de línea, o una salida de terminal pegada con sus colores,
  impedía compilar el LaTeX.
- `ℹ️` y los números en tecla (`1️⃣`) ya no obligan a compilar con xelatex.
- En el LaTeX en español, el `%` del código en línea cambiaba los espacios de alrededor.
- Las letras griegas de fórmula como `𝚨` daban un LaTeX que no compilaba, y `𝜛` salía como π.
- Signos como `−`, `√` o `⊄` se omitían en el LaTeX.
- Exportar a LaTeX un documento con miles de enlaces internos tardaba varios segundos, y con
  imágenes BMP descritas en ruso, griego o chino, el doble de lo necesario.
- Una sublista numerada que no empezaba en 1, o un subelemento todavía vacío, se convertía en texto
  o hacía un título del párrafo de encima al guardar y volver a abrir.
- Lo que iba detrás de una tabla dentro de una lista numerada, o la sublista de un elemento que se
  sacaba de la lista, se convertía en un bloque de código al reabrir el documento.
- Pulsar Retroceso al principio de un bloque de código que está en una lista lo rompía al guardar.
  Ahora la primera línea saca de la lista el bloque entero.
- Poner una viñeta al párrafo anterior a un código sangrado convertía el código en texto.
- Una lista escrita detrás de HTML dentro de un elemento de lista dejaba de ser lista al guardar.
- Las listas que empiezan en la misma línea que otra (`- - a`, `1. - a`) se leían mal detrás de un
  bloque de código o de otros elementos, y dos seguidas se unían en una.
- Con una lista dentro de una viñeta vacía, al guardar se separaban las dos o la lista se convertía
  en texto.
- El texto escrito en la línea de una regla horizontal se perdía al guardar. Ahora se guarda encima
  de ella.
- Un encabezado dentro de una lista, si no era lo primero del elemento, se salía de ella. Al
  aplicarlo desde la barra a un párrafo de una lista se guardaba como `##texto`.
- Un encabezado dentro de una cita o una lista se tragaba la lista numerada de debajo si no empezaba
  en 1.
- Una lista sangrada dentro de una cita se abría con cada elemento metido en el anterior.
- Las reglas horizontales dentro de una lista desaparecían, y dentro de una cita la partían en dos.
- Pulsar «Tarea» con el cursor en una regla horizontal la borraba al guardar. Ahora no hace nada.
- Un párrafo de una cita con alguna línea sin su `>` se partía en dos si la siguiente volvía a
  llevarlo.
- Las tareas todavía sin texto (`- [ ]`) desaparecían al abrir el documento o su casilla pasaba a
  otra línea. Le ocurría a la plantilla «Nota diaria».
- Las imágenes con `#`, `?` o `%` en el nombre del archivo no se veían al insertarlas.
- Pegar una tabla, unas filas o una lista dentro de la celda de una tabla estropeaba las dos al
  guardar. Ahora entra como texto en esa celda, y las órdenes que insertan una tabla, una regla, una
  admonición o un índice avisan de que ahí no caben.
- **Reemplazar saltos de línea con una expresión regular borraba las tablas** del documento y letras
  de otros párrafos. Lo que cruza el borde de una celda ya no cuenta como coincidencia.
- **Eliminar un snippet o una plantilla dejaba en los campos el texto de otro**, y lo que se
  escribía después sobrescribía el que no era.
- **«Reemplazar todo» con miles de coincidencias** dejaba el programa bloqueado mucho más tiempo del
  necesario.
- **En las expresiones regulares, las letras con tilde y la ñ no contaban como letras** (`\w`,
  `\b`), y «Reemplazar todo» partía palabras.
- **En el reemplazo con expresiones regulares, `$1` y `\1` se escribían tal cual.** Ahora ponen lo
  capturado por cada grupo, y `$0` toda la coincidencia.
- **«Palabra completa» no encontraba términos como `C++` o `C#`.**
- **Buscar un texto seleccionado que contenía un espacio duro** decía que no había coincidencias.
- **El índice insertado se cortaba o se deshacía**, al insertarlo o al reabrir el documento, si un
  título empezaba por un número o llevaba signos como `<`, `[`, `$` o `-`.
- **Un encabezado que solo tiene una fórmula o una imagen** salía en blanco en el esquema, en *Ir a
  encabezado* y en el índice.
- **Plegar una sección en el esquema** plegaba también las demás que se llamaban igual.
- **El recuento de palabras de una selección con una tabla** contaba toda la tabla como una sola.
- **En el manual, el código no crecía con el zoom** y los enlaces conservaban el color del tema
  anterior.
- **En Preferencias, tras marcar y desmarcar «Seguir el sistema»**, la lista mostraba un tema que no
  era el activo y no dejaba volver a elegirlo.
- **Un snippet o una plantilla sin nombre se borraba sin avisar** al aceptar el diálogo. Ahora se
  pide el nombre.
- **La paleta de comandos y los filtros de encabezados** no encontraban nada si se escribía sin
  tildes.
- En italiano y neerlandés, al recuperar documentos tras un cierre anómalo, el botón que borra los
  borradores decía «Ignorar» y parecía dejarlo para después; ahora dice «Descartar» («Scarta»,
  «Verwerpen»).
- F10 abre la barra de menús también en Linux, como decía el manual.
- El manual citaba menús y órdenes con nombres que no eran los del programa, en los diez idiomas, y
  situaba mal «Luz cálida nocturna», que está en *Ver → Tema*.
- El manual y el README describían la barra de tabla como flotante; es una fila de botones encima
  del editor.
- `install.sh` y `build.sh` compilaban sin optimizar, y el programa instalado abría y guardaba los
  documentos largos más despacio que los paquetes publicados.
- Instalado con `install.sh` en una carpeta con espacios, el programa no se abría desde el menú ni
  con doble clic.
- `./build.sh` sin opciones fallaba en macOS.
- El paquete de macOS podía llevar los diccionarios sin sus licencias.
- Los paquetes de macOS y Linux podían salir sin lo necesario para mostrar las imágenes SVG.
- El wiki decía que `install.sh` instala la versión de tamaño mínimo; eso solo ocurre con `-m`.
- Varias imágenes iguales seguidas, como las estrellas de una valoración, se guardaban como una
  sola.
- Una imagen con comillas en el título se perdía al volver a abrir el archivo.
- Una dirección con un signo escapado (`foo\_bar`) ganaba una barra al guardar, y el enlace o la
  imagen dejaban de funcionar.
- Una `|` en la dirección o el título de un enlace o de una imagen partía la celda de la tabla y se
  perdía la última de la fila.
- Los comentarios `[//]: # (…)` y las definiciones de enlace que no usa nadie se borraban del
  archivo al guardar. Ahora se conservan y se ven en el editor; no se exportan.
- Una imagen con enlace lo perdía si tenía delante código o un corchete suelto, o si estaba escrita
  por referencia (`[![T]][L]`).
- Una dirección o un correo dentro del texto de un enlace lo partía en dos, y el primer trozo
  llevaba a otro sitio.
- Un enlace sin texto (`## [](#inicio)Título`) desaparecía al guardar. También uno con solo un
  espacio, al principio de un elemento de lista.
- La cursiva con `_` se perdía dentro de un enlace que también tuviera código o corchetes, y en los
  enlaces en negrita y cursiva a la vez.
- El título de un enlace escrito en dos líneas juntaba las dos palabras.
- La negrita escrita con `__` pasaba a cursiva si dentro había código, una fórmula, un asterisco u
  otro formato.
- Un párrafo que empezaba con un tabulador o cuatro espacios se convertía en un bloque de código al
  reabrirlo. Ahora se guarda sin esa sangría, que Markdown no tiene.
- Un texto con dólares escrito en el editor (`$HOME y $PATH$`, `$\frac{1}{2}$`) se convertía al
  reabrirlo en una fórmula, a menudo rota.
- Las direcciones sueltas con `;`, `[`, `&` o `&amp;` se cortaban o ganaban una barra al guardar.
- Un enlace con una fórmula, un superíndice o un subíndice se partía en varios o desaparecía,
  también al exportar.
- Dos `~` con el sentido de «aproximadamente» tachaban lo que había entre ellas.
- Un corchete antes de un enlace, en el segundo párrafo de un elemento de lista, añadía espacios en
  cada guardado.
- El guardado añadía barras detrás de un código o de un enlace (`` `a`\- b ``) y dentro de las
  líneas largas de guiones.
- Dos saltos de línea forzados seguidos partían el párrafo en dos al guardar.
- La primera celda de la cabecera de una tabla no salía en negrita si la tabla iba detrás de un
  bloque de código.
- Los enlaces a un encabezado con emoji no lo encontraban.
- En la vista de código, los enlaces a encabezados subrayados, con formato, o dentro de listas y
  citas no llevaban a ningún sitio.
- Los enlaces a un `id` de cualquier etiqueta de HTML (`<div id="x">`, `<h2 id="x">`) o a un título
  escrito en HTML no encontraban su destino.
- En la vista de código, «Seguir el enlace» no entendía los enlaces por referencia, las direcciones
  con `www.` ni los correos, e incluía en la dirección el punto final de la frase.
- **MAYÚSCULAS, minúsculas, Capitalizar, Tipografía inteligente y Ordenar líneas borraban fórmulas,
  imágenes, enlaces y formatos** de lo seleccionado, y si la selección acababa en una fórmula se
  guardaba solo esa fórmula. Ahora cambian solo las letras, o el orden: cada línea se mueve entera,
  con su formato, su casilla y lo que cuelga de ella.
- **Tipografía inteligente estropeaba el código, las direcciones y las etiquetas HTML** del texto:
  un `--` dentro de una dirección la hacía llevar a otro sitio. En la vista normal ya no los toca.
- **Con varias celdas de una tabla elegidas, cambiar mayúsculas juntaba todo el texto en una sola.**
  Cada celda se cambia por separado. Ordenar líneas no toca las tablas, y lo dice.
- **Si otro programa borraba un archivo abierto, al cerrarlo se perdía la única copia sin
  preguntar.** Ahora cuenta como modificado, también en una pestaña que no se esté viendo. Si el
  archivo vuelve, todo sigue como antes.
- **Al pasar una pestaña a otra ventana respondiendo «Descartar», la pregunta salía dos veces**, y
  contestar «Guardar» a la segunda escribía lo descartado.
- **El programa podía cerrarse de golpe** si una pestaña pasaba a otra ventana con su menú
  desplegado.
- Lo escrito en la vista de código no marcaba la pestaña como modificada, y la marca del título
  desaparecía al ir a otra pestaña y volver.
- Abrir un archivo con un documento sin título escrito en la vista de código lo reemplazaba, en vez
  de usar otra pestaña.
- Al cerrar una pestaña que no se estaba viendo, o si un archivo no se podía abrir, el programa
  saltaba a otro documento.
- **Ctrl+H (Reemplazar) y Ctrl+Y (Rehacer) no hacían nada en algunos escritorios Linux**, aunque el
  manual los anunciaba.
- **El atajo de Superíndice no funcionaba en los teclados habituales**, porque chocaba con el de
  aumentar la letra. Ahora es Ctrl+Mayús+E.
- Aceptar el diálogo de snippets o el de plantillas borraba lo que otra ventana hubiera guardado
  mientras estaba abierto. Los menús enseñan ya lo que se añade desde otra ventana.
- Cambiar de idioma en el modo sin distracciones dejaba oculta la barra de formato.
- Al cerrar una pestaña no se recordaba la posición del cursor.
- El interlineado elegido no se aplicaba al documento vacío del arranque ni al que queda al cerrar
  la última pestaña.
- El indicador de línea y columna salía vacío al arrancar con un documento nuevo.
- Un archivo abierto a través de un enlace simbólico se duplicaba en otra pestaña.
- Un ajuste cambiado en otra ventana se aplicaba solo a las pestañas nuevas, que salían distintas de
  las demás.
- «Revertir a lo guardado» no siempre aparecía en la paleta de comandos aunque hubiera cambios.
- El signo & de un nombre de archivo, un snippet o una plantilla no se veía en las pestañas ni en
  los menús.
- En el menú Archivo, y en la barra de menús en francés, había letras de acceso repetidas.
- **Apagar la negrita justo después de escribir una palabra se la quitaba.** Con Ctrl+B, una palabra
  y Ctrl+B, la palabra se quedaba sin negrita. Pasaba igual con la cursiva, el código, el subrayado,
  el tachado y los super/subíndices.
- **Dar formato dentro de un bloque de código escribía signos en el código.** Un encabezado dejaba
  `##` delante de la línea, y una lista la sacaba del bloque. Esas órdenes están ahora desactivadas
  dentro del código, y al aplicarlas a una selección se lo saltan. Teclear `# ` o `> ` en el código
  deja lo que se escribe, y pegar una dirección sobre un trozo seleccionado lo sustituye en vez de
  ponerle corchetes.
- **Citar una línea de un bloque de código lo partía en tres.** Ahora se cita el bloque entero.
  Citar un encabezado, o quitarle la cita, ya no lo convierte en texto en negrita.
- **Convertir en bloque de código un texto con fórmulas o imágenes las perdía.** Ahora quedan su TeX
  y su ruta.
- **Encabezados, listas y bloques de código dentro de una celda** rompían la tabla o dejaban signos
  sueltos al reabrir. Ya no se pueden aplicar ahí, y teclear `> ` en una celda no convierte la tabla
  en cita.
- **Un encabezado o una lista sobre una selección con una tabla en medio** añadía un elemento vacío,
  o unas almohadillas de más que al reabrir eran texto del título.
- **Poner y quitar un encabezado borraba la negrita del texto.** Ahora se conserva, también la de un
  párrafo que se convierte en encabezado.
- **Promover o degradar varios encabezados les ponía a todos el mismo nivel**, y convertía en
  encabezado los párrafos de en medio.
- **Lista de tareas sobre varios bloques les copiaba a todos el formato del último**, y quitar una
  lista les quitaba el encabezado o la cita.
- **Convertir en lista un párrafo que iba detrás de una tarea hecha** lo dejaba como tarea ya hecha,
  o no le ponía la casilla.
- **Convertir una lista anidada en numerada, de viñetas o de tareas la dejaba en un solo nivel.**
  Disminuir la sangría de toda la lista también.
- **Un encabezado con casilla de tarea se guardaba con las almohadillas como texto.** Al poner la
  casilla deja de ser encabezado, y al revés.
- **Viñetas sobre una lista de tareas** quitaba la lista entera, o dejaba las casillas si estaba
  escrita con `*`, `+` o números. Ahora deja las viñetas sin casilla.
- **Aumentar la sangría del primer elemento de una lista, o más de un nivel de golpe**, mostraba
  algo que no se guardaba. Ahora no hace nada.
- **Un acento grave en el lenguaje de un bloque de código** hacía que al reabrir se tragara el resto
  del documento.
- **Deshacer un formato aplicado a una selección** pedía pulsar Ctrl+Z dos veces.
- **Citar un elemento de en medio de una lista** añadía una línea vacía a la cita.
- **Ordenar una tabla por una columna de fracciones o de imágenes** no hacía nada.
- **En la vista dividida, escribiendo en el código Markdown**, los botones de formato podían volver
  a activarse y actuar sobre el otro panel.
- Los metadatos (`---`) escritos en la vista de código se convertían en una raya y un encabezado al
  guardar.
- Editar en la vista de código cambiaba por espacios normales todos los espacios duros del
  documento. También pasaba en los snippets y en las plantillas propias.
- En la vista dividida se perdía el texto soltado en el panel que no tenía el foco, o lo que se
  escribía después. Arrastrar un texto de un panel al otro ahora lo copia.
- Al editar en el panel de código, el cursor del otro panel se iba al final y la vista saltaba.
- Los botones de la barra de tabla y el cambio de lenguaje de un bloque, usados con el cursor en el
  panel de código, se deshacían al seguir escribiendo en él.
- El panel de código se reescribía solo al cambiar el tema o el interlineado, y perdía las
  definiciones de enlace sin usar y el historial de deshacer.
- En la vista dividida, escribir en un panel borraba el historial de deshacer del otro.
- Al volver de la vista de código quedaban activas órdenes que no valen donde está el cursor, como
  la negrita en un encabezado.
- En el modo sin distracciones, Esc no hacía nada con la barra de búsqueda abierta. Ahora la cierra,
  y otro Esc sale del modo.
- Salir del modo sin distracciones mostraba la barra de formato aunque estuviera oculta.
- Un documento o una página con una imagen que apuntara a un archivo sin fin, como `/dev/zero`,
  agotaba la memoria al abrirlo.
- Una página con miles de etiquetas sin cerrar bloqueaba el programa varios segundos.
- Algunos SVG pequeños, con trazos o textos a puntos o que se cruzan mucho, bloqueaban la vista
  previa.
- Los SVG de menos de una unidad no se dibujaban, y los de una o dos salían deformados.
- Un documento que citara un SVG con `<use>` encadenados colgaba el programa al abrirlo.
- En Windows, una imagen SVG con la ruta entera (`C:/…`) se saltaba las comprobaciones de las demás.
- Con el equipo muy cargado, una ventana podía creer que no había otra abierta.
- En Windows, una imagen con la ruta entera y un `#` o un `%` en el nombre no se veía ni se exportaba, y
  un enlace a un archivo con la ruta entera no lo abría.
- Un tachado detrás de un enlace con una `~` en su texto se veía sin tachar.
- Las imágenes con una ruta de red (`//servidor/…`) se leían al abrir el documento, lo que en
  Windows envía las credenciales a ese equipo. Ahora solo se leen si el documento está en el mismo
  servidor.
- Al importar con Pandoc un documento de una carpeta con espacios o paréntesis, las imágenes ya no
  se pierden. Las de LaTeX escritas sin extensión, o que están en la carpeta de `\graphicspath`,
  también se ven.
- Al importar con Pandoc, las etiquetas `<img>` y `<table>` de un ejemplo de código se quedan como
  estaban.
- Una tabla de Word con una imagen y varios párrafos en una celda ya no se importa como HTML a la
  vista.
- Al importar tablas con celdas combinadas, cada dato queda en su columna, y los signos del texto
  (`*`, `<b>`, `[x](y)`) ya no se toman por formato.
- Importar con Pandoc un documento ajeno ya no se conecta a internet ni mete en él otros archivos
  del equipo. Si el documento incluía otros, se avisa de cuáles; si sin ellos no se puede convertir,
  o con un Pandoc anterior a la 2.15, que no permite impedirlo, se pregunta antes.
- Importar dos documentos con el mismo nombre ya no cambia las imágenes del primero: cada
  importación tiene su carpeta.
- Al importar un EPUB, sus imágenes se guardan en una carpeta junto al libro, también la portada, y
  los enlaces entre capítulos y a las notas funcionan. Al importar una página web, sus imágenes se
  ven.
- El código de una página web o de un EPUB se importa tal cual: salía con una línea en blanco entre
  cada dos y con asteriscos donde había negrita, y estropeaba la tabla que tuviera detrás. También
  al pegar como Markdown.
- Un EPUB cuyo texto ocupa una barbaridad al descomprimirlo se rechaza con un aviso, en vez de dejar
  el programa sin memoria.
- Al importar una página web con una codificación antigua, las tildes y el signo del euro se leen
  bien. Si la página no dice cuál usa, se pregunta, como al abrirla.
- «Limpiar Markdown» ya no toca las fórmulas de varias líneas, el código sangrado o dentro de una
  lista o una cita, ni el HTML: cambiaba un `+` de una fórmula por un `-`.
- «Limpiar Markdown» ya no une dos listas seguidas ni cambia lo que cuelga de una viñeta. En la
  vista de código tampoco cambia los espacios duros por normales.
- Ordenar una tabla por una columna entiende la coma decimal, los puntos de millar, las monedas, los
  porcentajes y las fechas.
- «Tabla desde el portapapeles» entiende los campos entre comillas, con comas o saltos de línea
  dentro, y los datos separados por punto y coma.
- «Tabla desde el portapapeles» deja los datos tal cual: `List<int>`, `1*2*3` o `C:\dir\|x` perdían
  trozos o salían con formato. Un snippet con una etiqueta HTML ya no pierde lo que la sigue, y sus
  fórmulas se ven al insertarlo.
- Escribir «> » dentro de una cita la quitaba entera y podía unir su texto con el siguiente. Ahora
  se queda como texto. Quitar una cita que acaba en un párrafo vacío tampoco se lleva ya ese
  párrafo.
- Seguir un enlace de un documento podía ejecutar un programa o un script del equipo sin preguntar.
  Ahora solo se abren directamente la web, el correo, las carpetas y los archivos que solo se leen,
  como un PDF o una imagen; para lo demás se pregunta, enseñando el destino completo.
- Un enlace a un archivo que no existe no hacía nada ni avisaba, y en un documento sin guardar se
  buscaba en una carpeta cualquiera. Ahora se dice en la barra de estado.
- Al empezar una lista tecleando «5. », «2024. » o «3) », el número pasaba a ser «1.». Ahora la
  lista empieza en el que se escribe y conserva su signo.
- Pulsar Intro al principio o en medio de un encabezado, o unirlo con otro párrafo al borrar,
  cortar, pegar o escribir encima, dejaba el texto en negrita, y el título podía dejar de serlo.
  Ahora Intro al principio abre un párrafo encima, y lo que sale del título es texto normal.
- Intro al principio de una tarea hecha pasaba la marca a la línea nueva y la dejaba como pendiente.
- Un clic a la derecha de una línea que acaba en una nota al pie saltaba a la nota, y un doble clic
  junto a una fórmula abría su diálogo.
- En la vista de código, Intro delante del texto de un elemento de lista repetía la viñeta («- -
  uno»). Tampoco se continúan ya las reglas horizontales (- - -) ni las líneas de un bloque de
  código.
- En la vista de código, al teclear ``` y el lenguaje sobraba un acento grave, y el bloque dejaba de
  ser código.
- Los atajos de símbolos, como :pi:, se sustituían también dentro del código.
- «Ir a encabezado» (Ctrl+G) no hacía nada en la vista de código y enseñaba los encabezados de antes
  de editar.
- En la vista dividida, las órdenes elegidas en la paleta, o en un menú con el cursor en la barra de
  búsqueda, actuaban siempre en el panel visual. Ahora van al panel en el que se estaba escribiendo.
- Soltar en el editor un enlace arrastrado desde el navegador no hacía nada, y al soltar varios
  archivos solo se abría el primero.
- «Volver» llevaba al final del documento si entre medias se había editado en el panel de código.
- «Capitalizar» escribía «Don'T», «3Rd», y una mayúscula detrás de cada tilde en los textos que las
  llevan separadas de su letra.
- «Tipografía inteligente» ponía comillas de cierre donde tocaba abrir, tras ¡, ¿, «, una raya u
  otra comilla.
- **Pegar una dirección sobre un texto seleccionado** escribía `[texto](dirección)` con los
  corchetes a la vista. Ahora el texto queda enlazado, con sus negritas, imágenes y fórmulas.
- **Editar un enlace con el cursor dentro** metía otro en medio, y **enlazar una selección** borraba
  las fórmulas, las imágenes y las negritas que tuviera.
- **Quitar un enlace** dejaba uno vacío. Ahora basta con borrar su dirección en el diálogo.
- **Lo que se escribía detrás de un enlace**, y los párrafos siguientes, pasaban a ser parte de él.
- **Una imagen o una fórmula insertada dentro de un bloque de HTML** se perdía al guardar. Ahora se
  escribe como texto, y el enlace, la negrita y demás marcas se deshabilitan ahí.
- **Pegar una imagen con el disco lleno** la daba por guardada y dejaba un archivo vacío.
- **Una imagen con corchetes, asteriscos o `<` en el texto alternativo** se insertaba varias veces,
  con una entidad (`&amp;`) cambiaba de texto al reabrir el documento, y una con los datos en la
  propia dirección (`data:`) quedaba ilegible.
- **Las celdas copiadas de una hoja de cálculo** se pegaban como una foto en vez de como una tabla.
- **El índice insertado en medio de un párrafo, un título, una lista o una cita** se pegaba a su
  texto o los partía en dos. Ahora va siempre aparte, detrás de la lista o la cita entera.
- **El código de una página web**, al pegarlo o importarlo, ganaba barras delante de los signos (``
  `a\*b` ``), y el que abría un elemento de lista dejaba de ser un bloque. También ganaba barras el
  código en línea copiado y pegado en el propio editor.
- **Una página que nombra etiquetas** (`<b>`, `<script>`) las convertía, al pegarla o importarla, en
  etiquetas de verdad, y en GitHub desaparecían.
- **Las citas de una página web** solo conservaban dentro el primer párrafo: los demás, las rayas y
  las tablas se quedaban fuera.
- **«Copiar como Markdown»** estropeaba lo primero de la selección si era una cita, un aviso, un
  encabezado, HTML o un bloque de código, y volvía a numerar las listas desde el principio.
- **Insertar una tabla o un aviso** se deshace con un solo Ctrl+Z, y cancelar el diálogo de enlace
  ya no deja su botón marcado.
- Escribir en documentos grandes iba a saltos: cada tecla volvía a escribir el documento entero para
  saber si había cambios. Ahora se mira en las pausas, y abrirlos tarda bastante menos.
- Un snippet, o lo que se pega con «Pegar como Markdown», que empezaba por un título, una cita, un
  aviso o un bloque de código perdía ese formato si el documento no estaba vacío, y al principio de
  un título, una cita o un elemento de lista se mezclaba con él. En una lista, su primer elemento se
  pegaba al que ya había, y las casillas de las tareas se perdían.
- Las tablas no tenían ningún borde, ni en pantalla ni en el PDF ni al imprimir. Además, su color
  sigue ahora al tema.
- En el modo foco, un clic normal podía seleccionar varios párrafos, y lo siguiente que se escribía
  los borraba.
- En el modo foco, la línea que se escribe queda en el centro también al final del documento, y
  sigue ahí al cambiar el zoom o el tamaño de la ventana.
- En el modo foco, al escribir en una tabla se atenuaba también la celda del cursor.
- Los iconos de la barra de tabla no cambiaban con el tema, y al pasar a uno oscuro no se veían.
- Cambiar el interlineado contaba como una edición: Ctrl+Z lo deshacía en vez de deshacer lo
  escrito, y ya no se podía rehacer.
- Con el interlineado a 1,5 o doble, lo que se insertaba o se pegaba salía con interlineado
  sencillo.
- Deshacer una orden de línea en la vista de código (mover, duplicar, borrar, unir) llevaba el
  cursor al final del documento.
- Mover una sección en el esquema y «Limpiar Markdown» dejaban el cursor al final del documento. Y
  limpiar uno que ya estaba limpio añadía un paso de deshacer que no hacía nada.
- Un cambio en una pestaña que no se estaba viendo, como apagar la previsualización de diagramas,
  alteraba los botones de formato y de tabla de la que sí se veía.
- **Copiar, cortar y pegar dentro del editor estropeaba lo que no fuera un párrafo.** Un bloque de
  código se pegaba como líneas sueltas entre acentos graves, sin su lenguaje; una cita o un aviso,
  como párrafos; un encabezado, como un párrafo en negrita; una lista copiada desde su primer
  elemento perdía las viñetas, y se perdían los superíndices y el título de los enlaces. Ahora lo
  pegado es lo mismo que se copió.
- **Pegar en un bloque de código lo partía o lo llenaba de asteriscos.** Con varias líneas, todas
  menos la primera salían del bloque, y un texto con negrita o enlaces escribía sus signos en el
  código. Ahora entra solo el texto.
- **Al pegar o importar una página web, 10⁶ se guardaba como 106.** Los superíndices y los
  subíndices se ven y se guardan como `^6^` y `~1~`, y el texto tachado con `<del>` o `<strike>` ya
  no pierde el tachado.
- **El texto pegado de una web traía sus colores, su fondo y su tamaño de letra,** y con un tema
  claro podía no leerse. Ahora toma el aspecto del documento, que es lo que se guarda.
- **Al pegar varios párrafos en una cita o en una lista solo entraba el primero,** y la cita o la
  lista quedaba partida en dos.
- **Pegar una lista en un elemento recién abierto dejaba delante una viñeta vacía.**
- **Copiar un trozo con un diagrama y pegarlo dejaba en el archivo una imagen que no existe**
  (`diagram://…`), o el aviso de que falta la herramienta.
- **Una imagen copiada en la vista visual llegaba como un carácter extraño** al pegarla en la vista
  de código, como texto plano o en otro programa. Ahora llega como `![texto](ruta)`.
- **Pegar una imagen dentro de un bloque de HTML dejaba un carácter extraño en el archivo** y la
  imagen se perdía. Ahora se escribe su enlace, como en un bloque de código.
- **Pegar una imagen en la vista de código no hacía nada.** Ahora la guarda junto al documento y
  escribe su enlace, como en la vista visual.
- **Pegar una página con muchas tablas, una dentro de otra, dejaba el programa sin responder.**
- **Pegar con el cursor en una línea horizontal podía borrarla.** Ahora lo pegado va detrás.
- **En una lista dentro de una cita, la barra de la cita se pintaba encima de las viñetas.**
- **Un título sin texto se quedaba con lo que tuviera debajo al guardar:** el párrafo, la lista o el
  título siguiente pasaban a ser ese título. Y si era lo primero del documento, desaparecía al
  abrirlo.
- **Un título pegado debajo de una tabla,** sin línea en blanco, se metía en ella como una fila más.
- **Una fórmula de varias líneas dentro de una cita o una lista** se partía al guardar si una de sus
  líneas empezaba por `#` o era solo `===`.
- **Un bloque de código en la misma línea que una viñeta** hacía que las tablas de detrás perdieran
  la alineación, y si dentro había una tabla de ejemplo, le cambiaba una línea. En una lista con
  líneas en blanco entre sus elementos, además, las que hubiera seguidas en el código se quedaban en
  una.
- **Las tablas pegadas o importadas con celdas de varias filas** se guardaban con los datos en otra
  columna, y las que tenían otra tabla dentro salían deshechas.
- **Insertar una fila junto a la cabecera, o borrar la única que había debajo,** quitaba la
  alineación de todas las columnas al guardar. Las filas nuevas salen ya alineadas como las demás.
- **Un acento grave suelto en dos celdas de la misma fila** las unía en una.
- **Una tabla mal escrita, con menos columnas en la línea de rayas que en la cabecera,** perdía al
  abrirla las que sobraban. Ahora se ve como texto, igual que en GitHub, y no se pierde nada.
- **La negrita de parte de una celda de cabecera** (`**Nota:** texto`) se perdía al guardar.
- Una cita, un aviso o una tabla al principio de un elemento de lista (`- > cita`) se guardaban
  fuera de él, y a veces se llevaban dentro los elementos siguientes. Ahora se quedan en su
  elemento, también con una cita dentro de otra.
- Un aviso o una cita justo debajo del título de un elemento de lista se guardaban fuera de él.
- El código sangrado detrás de un elemento de lista que acaba en una cita pasaba a ser un párrafo
  del elemento.
- **Tipografía inteligente**, en la vista de código, cambiaba también lo que es sintaxis: el código,
  las rayas `---`, las separadoras de las tablas, el título de un enlace o la cabecera del
  documento. Ahora solo cambia el texto.
- **Tipografía inteligente** cambiaba los guiones de las direcciones sin `http://` ni `www.`
  (`a--b.com/x`).
- Al crear una tabla desde el portapapeles, una dirección web pegada a corchetes u otros signos, o
  un corchete suelto, podían salir cambiados.
- Una dirección web con un `>` dentro se estropeaba al guardar.
- **Limpiar Markdown** tomaba por código, o dejaba de tomar, lo que seguía a una valla cerrada con
  demasiada sangría, y borraba las líneas en blanco del final de un bloque de código sin cerrar.
- En el índice insertado, un título como «[«[x]: b» se quedaba vacío al reabrir el documento, y
  otros con una referencia de nota o tildes `~` perdían signos.
- **Volver** (Alt+←) se quedaba corrido, en otro párrafo o fuera de la tabla, si entretanto se había
  escrito en la vista de código antes del sitio al que se vuelve.
- **Capitalizar** ponía una mayúscula en medio de palabras con apóstrofo que no son inglesas,
  «Aujourd'Hui», y detrás de una cifra, «1990'S». «L'Amour» y «O'Brien» siguen llevándola.
- **Con la previsualización de diagramas apagada**, al exportar o imprimir justo después de deshacer
  podía salir la imagen de un diagrama que no se veía.
- **Guardar como encima de un archivo abierto en otra ventana** del programa no avisaba, y cada una
  pisaba lo que guardaba la otra. Ahora avisa, como ya hacía con las pestañas de la misma ventana.
- **Sin carpeta de ejecución del usuario, o con una de ruta muy larga**, abrir el editor desde una
  terminal con otra carpeta temporal no encontraba la ventana abierta y ofrecía sus borradores como
  de una sesión anterior.
- Al descargar el diccionario del inglés británico, australiano, canadiense o sudafricano, del
  portugués de Portugal, del alemán de Austria o de Suiza, o del español de México o de Argentina,
  se instala el de ese país y no el de otro.
- Importar un EPUB preparado a propósito, que dice ocupar mucho menos de lo que ocupa, ya no puede
  dejar el equipo sin memoria: se rechaza con un aviso.
- En el LaTeX exportado, las tablas con muchas columnas ya no parten palabras como «Septiembre» si
  caben en una página apaisada: la tabla va en una.
- Algunos dibujos SVG con muchos filtros pequeños no se mostraban por «demasiado complejos» aunque
  se dibujan al momento. Y otros, con filtros muy grandes, dejaban la ventana parada desde varios
  segundos hasta más de medio minuto: ahora se avisa de que son demasiado complejos.
- Al importar con Pandoc, las imágenes y los enlaces con un paréntesis sin pareja en el nombre
  (`foto(1.png`) ya no quedan como texto, y si faltan imágenes que el documento cita, un aviso dice
  cuáles.
- La cursiva y la negrita escritas junto a una entidad (`_mot_&nbsp;:`, `&amp;_a_`) se guardaban
  como guiones bajos o asteriscos sueltos.
- Unos guiones bajos escritos como entidad detrás de un enlace (`[x](u)&#95;a&#95;`) se convertían
  en cursiva al guardar y reabrir.
- Un enlace con el texto en negrita y cursiva (`[___Título___](…)`) se rompía al guardar, y su texto
  salía dos veces.
- Un enlace por referencia con cursiva o negrita en el rótulo (`[_Guía_]`) dejaba de ser un enlace,
  y su dirección desaparecía del archivo.
- Una dirección entre dos pares de ángulos (`<<https://…>>`) se guardaba estropeada, y a una
  dirección suelta con un `>` dentro se le añadía otro.
- Un texto como `&lt;br&gt;` dentro de `![…]`, o `<b&gt;`, se guardaba como una etiqueta HTML de
  verdad y dejaba de verse. Una imagen por referencia con entidades en el rótulo perdía su
  dirección.
- Un texto en subíndice y tachado a la vez se guardaba como una valla de código y, al reabrir, se
  perdía con lo que tuviera detrás. Ahora se guarda el subíndice: en Markdown no se pueden escribir
  los dos juntos.
- Poner en subíndice un enlace y el texto pegado a él lo dejaba tachado al reabrir.
- Un enlace que empezaba por un superíndice o un subíndice y llevaba dentro negrita, cursiva o
  tachado (`[^1^ **dos**](…)`) se estropeaba con solo abrir y guardar.
- Poner en negrita o cursiva una referencia a una nota pegada a una palabra (`uno[^1]`) la partía, y
  dejaba de llevar a la nota.
- Un superíndice o un subíndice con espacios, al principio, al final o entre palabras, se guardaba
  como signos sueltos.
- Abrir un archivo con cierto carácter no válido de Unicode (U+FDE1) al final de un párrafo colgaba
  el programa.
- Guardar un párrafo con miles de imágenes, direcciones o anclas tardaba varios segundos.
- **Un `>` del texto desaparecía al guardar** si iba detrás de un enlace, un correo o un código y
  tocaba partir ahí la línea (`<<correo@ejemplo.com>>`).
- **Un párrafo que empieza por una etiqueta** (`<br>`, `<img …>`) y sigue con un enlace largo se
  partía justo detrás de ella, y en GitHub lo demás salía con sus signos a la vista.
- **Una nota al pie que empieza por un enlace o una dirección largos** se guardaba con su rótulo
  solo en una línea, y en otros programas la nota salía vacía y su texto fuera de ella.
- **Una viñeta o un número sin nada, pegados a un párrafo**, convertían en lista el párrafo y el
  siguiente.
- **Una cita con código sangrado** justo debajo del texto de un elemento deshacía la lista, y dos
  citas seguidas con código sangrado se unían en una.
- **Una lista escrita pegada al signo de su cita** (`>- a`) perdía el código o la lista que empezara
  en la misma línea: pasaban a ser texto, o salían del elemento.
- **Una celda que acaba en barra invertida** (`C:\`) se unía a la de al lado en otros programas.
- **Una celda con solo un espacio duro** y un aviso que empieza por un elemento de lista vacío
  cambiaban otra vez en el segundo guardado.
- **Una nota al pie o una definición de enlace convertidas en tarea** perdían su texto al reabrir, y
  también una nota a la que se le borraba el rótulo o se le ponía un espacio en él.
- **Una definición de enlace sin usar con el rótulo en dos líneas** desaparecía con solo abrir y
  guardar.
- **Un bloque de código unido al párrafo de antes** con Retroceso se guardaba con barras invertidas
  de más.
- Insertar un bloque de código al principio de un título que está en una lista guardaba la valla
  como texto del título, y al reabrir el documento la lista se deshacía. Lo mismo pasaba al hacer
  título un elemento que empieza por un bloque de código.
- Al pegar un texto sobre una selección que empezaba justo detrás de una imagen o un ancla, en el
  archivo aparecían varias copias de la imagen y el texto pegado se perdía.
- Pegar un texto sobre un enlace o una negrita de un párrafo los quitaba, mientras que en una lista
  o una cita se conservaban. Ahora se conservan siempre que lo seleccionado esté entero dentro de
  ellos.
- Pegar o insertar algo sobre una selección que solo cogía parte de un enlace o de un código podía
  dejar lo nuevo dentro de él.
- Pegar un texto al principio del primer título del documento, o sobre su primera palabra, lo
  convertía en un párrafo en negrita. Si se pegan varias líneas en un título, solo la primera es del
  título, y las demás ya no quedan en negrita.
- Insertar algo (un snippet, una tabla, la fecha, una nota, un símbolo o un texto pegado) con el
  cursor dentro de una fórmula la partía en dos o la guardaba repetida. Ahora va detrás de la
  fórmula.
- En la vista dividida, dejar sin texto el primer elemento de una lista desde el panel de código
  borraba todo el historial de deshacer. También podía pasar con «Limpiar Markdown».
- Pegar sobre una selección que iba de un bloque de código a mitad de un enlace dejaba el enlace
  convertido en código.
- Con todo el documento seleccionado, si acababa en una tabla, Intro la dejaba en su sitio sin
  imágenes, fórmulas ni enlaces. Ahora la borra, como las demás teclas.
- Al rehacer un enlace recién insertado, o un título con negrita, el cursor no iba al final de lo
  rehecho.
- Si se habían borrado los metadatos de un documento y el programa se cerraba de golpe, al
  recuperarlo volvían a aparecer.
- Exportar, imprimir o copiar como HTML una selección que acababa en un elemento de lista vacío
  cerraba el programa, y se perdía lo que hubiera sin guardar.
- Si el documento empezaba por una lista cuyo primer elemento empieza por otra lista o por una raya,
  al exportarlo esa lista perdía su primer número y los demás cambiaban, o la raya desaparecía. Por
  lo mismo, al mover una sección desde el esquema podían quedar líneas en blanco de más o de menos.
- Un EPUB o un HTML exportado por el programa, al importarlo, perdía texto y deshacía las listas que
  empiezan por otra lista, y el código dejaba de ser un bloque y ganaba acentos graves.
- Al pegar como Markdown lo copiado de un programa hecho con Qt, o importar su HTML, cada línea de
  un bloque de código quedaba como código en línea suelto. Ahora es un bloque.
- Al importar una página web o un EPUB, el código en línea que iba detrás de un ancla quedaba
  partido en dos.
- En el HTML exportado, los párrafos y el código de un elemento de lista quedaban fuera de él, y
  otros programas, como Pandoc, los perdían.
- El .tex no compilaba con pdflatex si un título de nivel 4 o 5 llevaba un % y el párrafo siguiente
  empezaba por un enlace.
- Las matrices y los sistemas (`cases`) salían como «\beginpmatrix1&2…» en PDF, HTML, DOCX, ODT,
  EPUB y texto. Ahora se leen: «(1, 2; 3, 4)».
- Al importar con Pandoc un DOCX, un ODT o un LaTeX, los subíndices, los superíndices, el subrayado
  y las anclas se veían como etiquetas (`<sub>2</sub>`, `<span id=…>`).
- Con un elemento de lista que empieza por una tabla, el EPUB no era válido y en DOCX, EPUB y HTML
  los números siguientes salían mal.
- Los enlaces a un ancla que está sola en un elemento de lista, en una celda o al final del
  documento no llevaban a ningún sitio en lo exportado.
- Un enlace con un espacio duro, un paréntesis o unas comillas delante de la dirección
  (`[a](<(https://…)>)`) hacía que al guardar se repitiera el resto del documento, cada vez más,
  hasta que el programa se quedaba colgado al abrirlo.
- Lo que iba detrás de un bloque de código dentro de una lista se salía a veces de ella, o pasaba a
  ser código, según en qué punto del archivo cayera.
- Un correo entre `<>` que empieza por una cifra o un signo (`<12345678a@uni.es>`) vuelve a ser un
  enlace, y dentro del texto de otro enlace ya no se ven los signos `<` y `>`.
- Un bloque de código situado debajo de una cita, dentro de un elemento de lista, se metía en la
  cita como texto seguido. Lo mismo pasaba con el código de otra cita puesta justo debajo de la
  lista.
- En el código sangrado de una cita, las líneas que empiezan por `>` cambiaban al guardar:
  entidades, superíndices y direcciones.
- Una cita con un bloque de HTML pegada al texto de un elemento de lista se llevaba dentro los
  elementos siguientes.
- Un `+` o un `-` al principio de un párrafo, seguido de `~`, cambiaba otra vez en el segundo
  guardado.
- Las fórmulas de un párrafo dejaban de serlo al guardar si la línea de antes empezaba por `#` o era
  una raya con cuatro espacios o más delante.
- Un párrafo con miles de referencias a notas al pie tardaba varios segundos en abrirse.
- **Exportar o copiar como HTML cerraba el programa** después de pegar texto o insertar un snippet
  en un bloque de código.
- **Deshacer una fila o una columna recién insertada cerraba el programa** si había celdas suyas
  seleccionadas.
- **Lo pegado en un bloque de código** no crecía con el zoom, y al unirlo a un párrafo se guardaba
  con acentos graves de más.
- **Dos comentarios HTML en líneas seguidas:** el segundo se guardaba como código y quedaba a la
  vista al publicar.
- **Al unir un párrafo con un comentario o un bloque de HTML** se perdían sus imágenes, enlaces,
  fórmulas y negritas al guardar. Ahora el HTML se guarda en su bloque y el párrafo detrás.
- **Una línea pegada delante de un bloque de HTML** se metía en él. Ahora queda en su propio
  párrafo.
- **Intro sobre una selección que acababa en un elemento de lista vacío** le quitaba el formato, las
  imágenes y las fórmulas en vez de borrarla.
- **Una fórmula unida a un bloque de código de una lista** estropeaba al guardar el código y lo que
  iba detrás.
- **Un bloque de código de una lista seguido solo de párrafos vacíos** se guardaba sin cerrar bien,
  y al reabrirlo tenía una línea de más. Si detrás de los párrafos vacíos venía otro bloque de
  código, los dos se unían.
- **El código sangrado que sigue a un título dentro de una cita o una lista** se metía en el título
  al guardar si empezaba por una viñeta o un número.
- **Un comentario HTML de varias líneas dentro de un texto** se guardaba con un carácter invisible
  en lugar del salto de línea y, en una cita, se le metían los `>` dentro.
- **Los saltos de línea forzados junto a una línea muy sangrada** se perdían o partían el párrafo al
  guardar.
- **Ver → Volver en la vista de código** iba al final del documento si entretanto se había limpiado
  el Markdown.
- Abrir un documento con una tabla que tenía dos enlaces en una fila podía tardar medio minuto o más
  si después había muchas tareas o corchetes.
- En una cita con una lista sangrada, el bloque de código que iba pegado debajo perdía al guardar la
  sangría de sus líneas.
- En una cita con una lista sangrada, la sublista o el párrafo que seguían a un texto de dos líneas
  salían de su elemento al guardar, y una cita, un título o un código que iban detrás de la lista se
  metían en el último.
- Un elemento de lista que empieza por código sangrado (`-     a &amp; b`) perdía al guardar las
  entidades, las fórmulas y los superíndices escritos en él, y a las direcciones les ponía `<` y
  `>`.
- Dentro de una cita, un texto como `- [ [x]:` ganaba barras invertidas cada vez que se guardaba.
- La sublista de un elemento vacío con varios espacios detrás de la viñeta salía de él al guardar.
- Una línea que, tras un salto forzado, empezaba por un signo de lista o de título y un tabulador
  pasaba a ser una lista o un título al reabrir el documento.
- Una fórmula `$$…$$` de varias líneas unida a un título, o convertida en título, dejaba de ser una
  fórmula al guardar y volver a abrir. Ahora se escribe en la misma línea que el título.
- Al pegar o insertar algo (una lista, un título, una tabla, un texto con enlaces o negrita) justo
  delante o detrás de un comentario o de un bloque de HTML, se convertía en texto y se perdían las
  direcciones y el formato. Ahora va aparte.
- Cortar desde el final de un párrafo hasta el principio o la mitad del siguiente y pegar en el
  mismo sitio no lo dejaba como estaba: un título, una tarea o una cita podían quedar como un
  párrafo, o aparecía una viñeta vacía.
- Un salto de línea copiado justo antes de un título no se pegaba, y antes de una lista se pegaba
  como una viñeta vacía.
- «Volver», en la vista de código, llevaba a otra línea si entretanto se había reemplazado una
  palabra en todo el documento.
- Intro con varios párrafos seleccionados cambiaba lo que quedaba a los lados: un título pasaba a
  ser un párrafo en negrita, una tarea hecha se desmarcaba, una línea horizontal desaparecía o un
  párrafo entraba en la lista de debajo. Ahora, lo que queda fuera de la selección sigue siendo lo
  que era.
- Intro con una selección que llegaba a una línea vacía de una cita, de un aviso o de un título no
  borraba lo seleccionado, y las imágenes y los enlaces se perdían.
- «Insertar → Tabla» con el cursor en un título lo convertía en un párrafo en negrita. Dentro de una
  lista o de una cita, lo que queda detrás de la tabla también conserva ahora su formato.
- Un bloque de código al principio de un elemento de lista, dentro de una cita que a su vez está en
  una lista citada, perdía la valla y sus líneas se unían con solo abrir y guardar. En el mismo
  sitio se perdían también los elementos de lista vacíos.
- Una lista con un tabulador y espacios detrás de la viñeta se guardaba con todos sus elementos, y lo
  que la sigue, pegados en una línea.
- Con una lista o una raya pegada debajo de una tabla, la línea siguiente ganaba barras de tabla al
  guardar.
- Lo que iba detrás de una tabla dentro de un elemento de lista se salía de él al guardar, y las
  listas numeradas podían cambiar de número. Ahora la tabla y lo que la sigue se quedan en su
  elemento, también al sangrarlo, sacarlo de la lista o copiarlo.
- Una tabla escrita justo debajo del texto de un elemento de lista, sin línea en blanco, se veía
  como texto con barras. Ahora se ve como tabla, igual que en GitHub.
- Una cita de un elemento de lista que empieza por una línea vacía (`>` a secas) se salía de la
  lista y ganaba una viñeta al guardar.
- Una cita vacía dentro de un elemento de lista se convertía en otra viñeta al guardar.
- Una definición de enlace dentro de un elemento de lista o de una cita podía perderse, guardarse
  como texto con barras o dejar fuera de su sitio lo que llevaba detrás.
- Un salto de línea forzado dentro de una cita partía el párrafo si a su línea le faltaba el `>`.
- El código en línea repartido entre dos líneas ganaba comillas invertidas si la segunda empezaba
  por su cierre, y podía tomarse por una tabla si contenía `|-|-|`.
- Una etiqueta `<pre>` o un comentario sin cerrar se mezclaba con el texto de al lado.
- Un código sangrado que empieza por una etiqueta, detrás de un bloque de HTML con una lista pegada,
  ganaba líneas en blanco cada vez que se guardaba.
- Una imagen dentro de un texto en cursiva, en negrita o tachado partía ese formato al guardar.
- Un bloque de código sin cerrar dentro de una lista se perdía o se unía con el siguiente, y uno
  sangrado dentro de una cita ganaba espacios.
- Dos bloques de código sangrados separados solo por una cita vacía se guardaban como uno.
- Dos `$$` sueltos en citas o elementos distintos, o a los dos lados de un bloque de HTML, se
  tomaban por una fórmula, con lo que hubiera en medio.
- Un título en una cita se unía al código de la línea de debajo, y con otra cita detrás podía perder
  su texto.
- Dos elementos de lista vacíos separados por una línea en blanco pasaban a estar uno dentro de
  otro.
- «Limpiar Markdown» podía convertir una viñeta en una raya o en el subrayado de un título en listas
  con elementos vacíos, y partía en varias una lista cuyos elementos fueran imágenes o etiquetas
  HTML.
- Abrir documentos largos es bastante más rápido: la preparación de uno de 160 KB baja de 0,9 s a
  0,1 s.
- Dos `$$` en una misma frase («Usa kill $$ para el proceso y echo $$ para verlo») se mostraban como
  una fórmula. Y una fórmula de bloque con líneas en blanco y varias palabras seguidas quedaba como
  texto.
- Dos enlaces iguales y pegados, también dos correos, se unían en uno al guardar y al exportar; si
  su texto era una fórmula, se estropeaba.
- Una dirección web en negrita, cursiva o subíndice pegada a una letra (`Ver**http://e.com**`)
  perdía ese formato al guardar.
- Un correo o una dirección junto a un espacio duro (`&nbsp;`) no era un enlace hasta la segunda vez
  que se abría el documento.
- Un salto de línea forzado detrás de un enlace sin cerrar (`[a](b`) se perdía y partía el párrafo
  en dos.
- Un código en línea que solo contenía una barra, entre líneas muy sangradas, desaparecía al
  guardar.
- `\[^1]`, escrito con la barra para que fuera texto, se mostraba como una nota al pie. Pasaba
  también al pegar una tabla con ese texto.
- Direcciones pegadas a un corchete escapado, a un asterisco o a una cita, títulos con corchetes
  sueltos, superíndices con una barra y lenguajes de un bloque de código con signos cambiaban al
  guardar, o la segunda vez que se guardaba.
- Abrir y guardar un párrafo muy largo con imágenes, etiquetas, anclas, énfasis, fórmulas o saltos
  de línea forzados tardaba cada vez más, sin proporción con su tamaño: uno de 4000 líneas con
  imágenes, 7 segundos; ahora, medio.
- Al pegar o importar una tabla separada por tabuladores, un tabulador dentro de una celda entre
  comillas ya no abre otra columna.
- El código de Perl, Go y JavaScript de los bloques se colorea bien con las cadenas de cada lenguaje
  (`qq{…}`, `s/…/…/`, acentos graves) y con las expresiones regulares; una comilla dentro de ellas
  ya no cambia el color de lo que sigue.
- Un SVG preparado con una hoja de estilo que no se le aplica ya no puede dejar el programa
  bloqueado al dibujarlo.
- Al exportar a LaTeX, una tabla que no cabe ni en una página apaisada se reparte en varias
  seguidas, todas con la primera columna y la cabecera, en vez de partir las palabras.
- Al exportar a LaTeX, las tablas que van detrás de una tabla citada ya no toman su margen.
- Abrir un archivo desde el explorador mientras otra ventana está cargando un documento grande ya no
  tarda varios segundos ni lo abre dos veces.
- Deshacer y Rehacer del menú contextual, en un diagrama, ya no dejan el cursor en el dibujo.
- Un comentario HTML (o un `<script>`, un `<pre>`…) que se quedaba sin cerrar al editarlo se llevaba
  al reabrir el texto que tuviera debajo.
- Mayús+Intro delante de un bloque de HTML (un comentario, un `<pre>`…) ya no añade espacios al
  final de sus líneas al guardar.
- Un bloque de HTML de varias líneas convertido en tarea conserva sus líneas al guardar.
- Un párrafo vacío en una cita, también entre dos tablas, ya no deja líneas `>` de más en el
  archivo.
- Cortar y pegar en el mismo sitio deja el documento como estaba también si el corte empieza a mitad
  de un comentario o abarca parte de una tabla.
- Dos listas numeradas seguidas, sin nada entre ellas, se unían en una al volver a abrir el
  documento, y la segunda cambiaba de número: pasaba al borrar el párrafo que las separaba. Ahora la
  segunda se guarda con otro signo (`1)` en vez de `1.`) y sigue empezando donde empezaba.
- Dos listas separadas en el archivo solo por una cita vacía (`>`) se guardaban como una. Ahora se
  distinguen por el signo, también las de viñetas (`*` en vez de `-`).
- Dos listas numeradas separadas solo por la definición de un enlace (`[1]: http://…`) se unían al
  guardar, y la segunda seguía la cuenta de la primera en vez de volver a empezar.
- Al numerar un párrafo que va junto a una lista numerada, o al quitar y volver a poner la
  numeración o la cita a uno de sus elementos, el editor lo dejaba en una lista aparte que empezaba
  otra vez en 1. Ahora sigue la cuenta de la lista.
- Un párrafo con una línea muy sangrada que empieza por dos viñetas seguidas (`    - - a`) se partía al
  guardar en una lista y un bloque de código, y volvía a cambiar en el siguiente guardado.
- En un bloque de código, una línea vacía que venía de un título o de un texto en negrita se
  guardaba como `****`.
- Al escribir `$$a$$` como texto con una imagen o un párrafo debajo y luego una fórmula `$$…$$`, al
  reabrir el documento lo que había en medio se tomaba por una fórmula y la imagen desaparecía.
  Tampoco se toma ya por una fórmula lo que va desde un precio hasta un `$$` del mismo párrafo
  (`Cuesta $5 y el PID es $$`).
- Dos `$$` sueltos en párrafos distintos ya no ganan una barra (`\$$`) al guardar si no hacía falta.
- La negrita o la cursiva que acababa en un ancla `<a id>` o en una etiqueta HTML pegada a una
  palabra se cerraba dentro de la etiqueta: el ancla se perdía al reabrir y los enlaces a ella
  dejaban de funcionar.
- Supr al final de un comentario o de un bloque de HTML seguido de un título (o Retroceso al
  principio del título) dejaba el título como un párrafo en negrita aparte.
- Al pegar en una celda vacía de una tabla, o sobre todo su contenido, la columna perdía la
  alineación al guardar.
- La vista previa de un SVG decía que no se podían dibujar gráficas corrientes, como las de
  matplotlib con cientos de barras, si el panel era grande. Pasaba también con diagramas de cajas
  con sombra y rótulo, y con iconos que llevan otros dibujos fuera de la página. Si un dibujo es
  demasiado complejo para el tamaño del panel, ahora se intenta mostrar uno más pequeño, estirado.
- Un SVG con muchas máscaras, o con filtros en figuras giradas, podía bloquear la ventana un minuto
  o más.
- Un SVG con un `style` de miles de declaraciones bloqueaba la ventana.
- Al crear una tabla desde un CSV de comas o de punto y coma, un tabulador dentro de un campo
  estropeaba las columnas.
- Una tabla escrita sin barras a los lados (`Nombre | Precio`) dentro de una lista se rompía al
  guardar: sus filas pasaban a ser un bloque de código, o lo que iba detrás salía de la lista.
- Un bloque de código pegado debajo de una tabla, sin una línea en blanco, se convertía en filas de
  la tabla, y el resto del documento podía quedar dentro de un bloque de código.
- Un texto, una imagen u otra tabla pegados debajo de la tabla de una sublista salían de la lista y
  la partían en dos.
- Una tabla dentro de una cita, un aviso o una lista, con una raya `---` pegada debajo, se convertía
  en un título.
- Una raya `---` pegada debajo de una nota al pie convertía la nota en un título, y su referencia
  quedaba suelta.
- Un aviso de GitHub (`> [!NOTE]`) dejaba de serlo al guardar si su contenido empezaba por un número
  distinto de 1, por código sangrado, por una raya o por una definición de enlace, o si su texto
  seguía en la línea de debajo sin el `>`.
- Un bloque de código dentro de una cita se partía en dos si una de sus líneas era `[!NOTE]` o el
  marcador de otro aviso, y un `\[!NOTE]` escrito en un código perdía la barra.
- En un aviso que empezaba por `<br>`, el código o la tabla de un elemento de una lista salía de la
  lista.
- Un correo en negrita dentro de una cursiva, las dos con guiones bajos, se guardaba con un `<` y un
  `>` que no estaban.
- Una fila de tabla escrita sin la barra del final y acabada en `\` (una ruta como `C:\`) cambiaba
  la barra invertida por una barra vertical.
- El segundo párrafo de una nota al pie, dentro de un elemento numerado que empieza por otra lista,
  ganaba un espacio cada vez que se guardaba.
- Una cursiva con guiones bajos pegada a un enlace (`_Ver_[guía](a.md)`) metía el enlace dentro de
  la cursiva.
- Al quitar el subrayado de un texto con un enlace, el enlace se quedaba en cursiva en el archivo.
- Al teclear «4. » debajo de una lista numerada, o un número en un párrafo junto a ella, cambiaban
  los números de toda la lista. Ahora el elemento sigue la lista si es el número que toca, y si no,
  empieza otra con el número escrito.
- Una tarea que iba justo detrás de una cita o un aviso del elemento anterior, sin una línea en
  blanco, perdía la casilla al abrir el documento, y si estaba hecha se guardaba como texto
  (`\[x]`).
- Un párrafo vacío dentro de un elemento de una lista podía hacer que, al reabrir el documento, lo
  de debajo apareciera fuera de la lista o como un bloque de código.
- Al aplicar Código a una frase que ya tenía una parte en código, los acentos graves aparecían
  dentro del texto al reabrir el documento.
- Al aplicar Superíndice o Subíndice a un texto con código, una imagen, una fórmula, una nota o un
  ancla, al reabrirlo se veían los signos `^` o `~`. Esas partes se quedan ahora como estaban.
- Al quitar el número a un elemento con una sublista numerada, o al ponerlo en una cita, la sublista
  y el resto de la lista se unían en una sola al reabrir el documento, con otros números.
- En el código de una lista o de una cita, una línea que solo llevaba `>` (el cierre de una etiqueta
  de JSX, por ejemplo) se guardaba en blanco.
- Un código sangrado con tabuladores dentro de una lista se convertía en texto al guardar, con sus
  líneas unidas.
- Un comentario, un `<pre>` u otro bloque de HTML sangrado con tabuladores dentro de una lista
  perdía sus saltos de línea, y a veces quedaba escapado como texto.
- Los enlaces y las imágenes de Obsidian (`[[Nota]]`, `![[foto.png]]`) se guardaban con una barra
  delante y dejaban de funcionar allí, también con una nota al pie pegada detrás. Tampoco se parten
  ya en dos líneas.
- Los avisos que GitHub no tiene (`> [!info]- Título`) se guardaban con una barra delante y con el
  título unido al texto de debajo.
- La definición de un enlace desaparecía si su nombre solo aparecía en un bloque de HTML, un
  comentario, una fórmula o la casilla `[x]` de una tarea.
- Un separador de párrafo invisible (U+2029), que a veces llega al copiar de otros programas, añadía
  una viñeta vacía o partía el párrafo.
- Una línea que seguía a un elemento de lista y acababa en dos espacios podía convertir lo de debajo
  en otro elemento.
- Un código en línea que solo tenía espacios se perdía si detrás iba un salto de línea forzado.
- En una lista con líneas en blanco entre sus elementos, al dejar uno vacío y sangrar el siguiente,
  la sublista se guardaba de forma que al reabrir era un bloque de código (o, con viñetas, volvía al
  primer nivel).
- En una lista dentro de una cita, al pulsar Intro dos veces al final de un elemento y guardar sin
  escribir nada más, la sublista, el párrafo o el código que seguían dejaban de estar en su elemento
  al reabrir, y a veces la sublista se convertía en un bloque de código.
- Lo mismo pasaba al sangrar el primer elemento de una cita que iba justo detrás de otra con una
  lista.
- Al poner en una cita un elemento de lista con un bloque de código detrás y pulsar Intro, el código
  se guardaba mal y el resto del documento quedaba dentro de él.
- Un elemento numerado de tercer nivel que se quedaba debajo de uno de primero, al insertar o cortar
  elementos, se unía a su texto al reabrir el documento.
- La sublista de un elemento que era solo una etiqueta HTML (`<div>`, `<details>`…) se convertía en
  parte del HTML al reabrir.
- Al teclear `- [ ] ` o `- [x] ` en el editor visual sale ya la casilla, también en las listas
  numeradas. Antes se veía el texto «[ ]» hasta reabrir el archivo, o «[x]» se quedaba como texto.
- Un «[ ]» que en pantalla era texto de una lista se guardaba como una tarea.
- Una tarea con la casilla sola en su línea y el texto en la siguiente se abría a veces como texto,
  y si estaba marcada dejaba de ser una tarea al guardar.
- Al exportar a ODF, los avisos, las citas y los bloques de código salían sobre un fondo liso y
  fuerte (azul, rojo, gris), y el título de los avisos no se leía. Ahora llevan el mismo tinte suave
  que en pantalla.
- Una raya (`---`) dentro de una cita o de un aviso casi no se veía en pantalla y desaparecía en el
  PDF.
- En el PDF y al imprimir con un tema oscuro, las rayas salían del color del texto del tema, casi
  blancas.
- En un PDF, al copiar, buscar o escuchar el texto, la última línea de una página aparecía otra vez
  al principio de la siguiente si el párrafo seguía en ella.
- En el PDF y al imprimir, la primera línea de un párrafo que empezaba justo al final de una página
  podía salir cortada, con media línea en cada hoja.
- Al exportar a PDF o imprimir una página web con una tabla de varias hojas y las celdas centradas
  en vertical, algunas líneas salían partidas entre dos hojas.
- Al exportar a PDF o imprimir un documento de más de unas 690 hojas se perdía el final, sin avisar.
- Una fórmula `$…$` partida en dos líneas por el ajuste del texto se veía como texto y ganaba una
  barra al guardar (`\$x_1 +`). Ahora se reconoce, también en listas, citas y notas al pie, y se
  guarda entera en una línea.
- Una lista o una tabla pegada a la primera línea de una nota al pie se juntaba con ella en un solo
  párrafo al guardar. Lo mismo pasaba con un título o una raya.
- Con un bloque de código pegado a la primera línea de una nota al pie, el resto del documento se
  estropeaba al guardar: las fórmulas y los superíndices ganaban barras, `__negrita__` pasaba a
  `_negrita_` y otra nota podía perder su rótulo.
- Un enlace por referencia dentro de una nota al pie (`[RFC]`) perdía su dirección al guardar si iba
  en una lista, una cita o un párrafo aparte de la nota y la misma definición se usaba también en el
  texto.
- Lo que iba debajo de una cita pegada a una nota al pie perdía al guardar los superíndices, las
  negritas con `__` y las definiciones de enlace.
- Las etiquetas (`#proyecto`), las casillas propias (`- [/]`), `[TOC]`, las notas `^[en línea]` y
  cualquier texto entre corchetes que no es un enlace ganaban una barra al guardar.
- Dentro de un enlace de Obsidian, `[[__init__]]` se guardaba como `[[**init**]]`, y `[[Nota#^id]]`
  ganaba una barra si había un superíndice en el mismo párrafo.
- Al quitarle la viñeta, el número o la casilla con Retroceso al primer elemento de una lista que
  iba debajo de una raya (`---`), la raya se seguía viendo pero desaparecía del archivo guardado.
- Intro en un párrafo vacío no hacía nada: por muchas veces que se pulsara, el cursor no bajaba de
  línea, tampoco en un documento nuevo.
- Intro en una celda vacía de una tabla no bajaba de línea y, si era de la primera fila de datos, la
  columna entera perdía en el archivo guardado su alineación al centro o a la derecha.
- Al teclear una lista de tareas como en Markdown (`- [ ] a`, Intro, `[ ] b`), desde el segundo
  elemento el `[ ]` o el `[x]` se quedaba escrito detrás de la casilla. Ahora la casilla toma el
  estado que se teclea.
- Insertar una fórmula con varias celdas de una tabla seleccionadas la dejaba como texto corriente y
  perdía su TeX.

## [2.13.1] — 2026-12-28

Lo que se guarda vuelve a abrirse igual, y se cierran los fallos que quedaban de las auditorías.

### Corregido
- **Bloques seguidos que se estropeaban al guardar:** un bloque de código o una cita justo antes
  de una tabla, y dos bloques de código seguidos, que se unían en uno.
- **Encabezados dentro de una lista o de una cita:** al reabrir, la lista se partía y la cita se
  perdía.
- **Superíndices y subíndices uno dentro de otro** borraban letras del texto de al lado cada vez
  que se guardaba.
- **Código con acentos graves, o con forma de fórmula** (`` `$x$` ``): se conserva tal cual, igual
  que los bloques de código que contienen otros.
- **Dos fórmulas iguales insertadas seguidas** se guardaban como una sola.
- **Un texto que empieza o termina por `---`**, un `> \[!NOTE]` escrito para que no sea un aviso
  y el subrayado de un título ya no se pierden.
- **Imágenes y enlaces con espacios o paréntesis en su dirección** se perdían al reabrir, y una
  imagen con cursiva en su texto alternativo salía repetida.
- **Las palabras de más de 80 letras** —una dirección larga, un párrafo en chino— perdían una
  letra al guardar, y en otras líneas largas aparecía un espacio de más.
- **Negrita y cursiva que se cruzan** ya no dejan asteriscos en el texto, y el código en línea
  conserva la negrita en la que está.
- **Lo que escribes tal cual se queda tal cual** aunque parezca Markdown: `&amp;`, `[x](y)`,
  `x^2`, un acento grave suelto. Y lo que venía escapado conserva su barra.
- **Dos precios en celdas contiguas** (`|5$|6$|`) no se toman por una fórmula.
- **Listas de viñetas dentro de numeradas, y al revés,** conservan su nivel. Los bloques de código
  y los elementos de lista vacíos ya no desaparecen.
- **El código sangrado con espacios dentro de una lista o de una cita** se convertía en texto al
  guardar. Ahora se guarda como un bloque entre acentos graves, que es lo mismo.
- **Copiar y pegar fórmulas** las conserva; en otro programa se pegan como `$x^2$`.
- **Al guardar se pregunta si otro programa ha cambiado el archivo**, y un archivo borrado y
  vuelto a crear se sigue vigilando.
- **«Guardar como» y exportar sin escribir la extensión** preguntan antes de reemplazar un
  archivo que ya existe.
- **Exportar a PDF con el disco lleno** avisa del error, en vez de dar por bueno un archivo
  cortado.
- **Deshacer:** Ctrl+Z nada más abrir un archivo ya no deja el documento en blanco, cambiar de
  tema no cuenta como un paso, y se puede deshacer el mover una sección desde el esquema. Con un
  diagrama en pantalla, Ctrl+Z metía líneas en blanco en su código.
- **Mover secciones desde el esquema** ya no se equivoca de sección si hay encabezados dentro de
  listas o citas.
- **Ordenar una tabla con celdas combinadas** ya no pierde celdas.
- **El mapa de caracteres** escribe en el documento que se está viendo, también en la vista de
  código.
- **Diagramas:** dos iguales muestran los dos su imagen, el aviso de que falta la herramienta ya
  no cae dentro del código, y una herramienta que no responde se detiene al minuto.
- **El corrector** entiende los diccionarios en codificaciones antiguas, como el polaco.
- **Matrices dentro de matrices** y emojis en las fórmulas se dibujan bien.
- **Los enlaces de lo exportado** llevan un color legible en papel, aunque el tema sea oscuro.
- Cancelar un cambio de idioma o una plantilla deja todo como estaba, y un tamaño absurdo en los
  ajustes ya no inutiliza la ventana.

## [2.13.0] — 2026-12-27

Escribir y recorrer datos y código es más cómodo, y la búsqueda se ve y se comporta mejor.

### Añadido
- **Números de línea** (*Ver → Números de línea*) en el editor de código. De entrada, activados
  en datos, código y HTML, y desactivados en Markdown y texto plano; cada grupo recuerda su
  elección.
- **Ayudas al escribir datos y código:** Intro conserva la sangría y la aumenta donde toca, Tab
  y Mayús+Tab sangran las líneas seleccionadas (en YAML, con espacios), los signos y las
  comillas se cierran solos y se marca la pareja del que toca el cursor.
- **Comentar o descomentar líneas** (Ctrl+/) en los formatos que tienen comentarios.
- **Dar formato a JSON y XML** (Ctrl+Shift+I) **y compactarlos**, también los SVG. Solo cambian
  los espacios entre elementos; en XML, donde se mezclan texto y etiquetas no se toca nada.
- **Esquema (F9) en JSON, XML, SVG, YAML, TOML e INI**, con sus claves, secciones o elementos:
  se filtra y al pulsar una entrada se va a ella. Los elementos de una lista se distinguen por
  su primer valor.

### Cambiado
- **Lo que encuentra la búsqueda se ve con claridad en todos los temas.** Cada tema tiene su
  color de fondo y de tinta para las coincidencias, y otros para la actual. Antes era un velo
  del color de selección, que en algunos temas casi no se notaba.
- **Al escribir en «Buscar» se selecciona ya la primera coincidencia** a partir del cursor;
  Intro pasa a la siguiente.

### Corregido
- **El resaltado de la búsqueda sigue al texto** al editar con la barra abierta, y en la vista
  dividida y en la de código aparece en el panel donde se busca.
- **En la vista dividida, los reemplazos se perdían** al escribir después en el otro panel.
- **Contar, resaltar, ir a la siguiente y reemplazar coinciden siempre.** Antes diferían en
  «Palabra completa», en `^` y `$` (que ahora valen para cada línea en todos los casos) y en las
  expresiones que miran lo que hay alrededor, con las que «Reemplazar» no hacía nada.
- **Las expresiones regulares no pasan de línea** salvo que nombren el salto (`\n`): «Reemplazar
  todo» con `\s+` ya no une párrafos.
- **Buscar y reemplazar miles de coincidencias** es bastante más rápido, sobre todo en archivos
  con todo en una sola línea.
- **La línea actual y la atenuación del modo foco** toman el color del tema nuevo nada más
  cambiarlo.

## [2.12.0] — 2026-12-25

El editor abre también archivos de datos y configuración, y dibujos SVG con vista previa.

### Añadido
- **Edición de JSON, XML (`.xml`, `.xsd`, `.xsl`), DTD, CSS, YAML, TOML e INI**, con colores
  y guardados tal cual.
- **Aviso de errores en JSON y XML** mientras se escribe: el sitio queda señalado y la barra
  de estado dice la línea y el motivo; al pulsarla se va a él.
- **Edición de dibujos SVG** con vista previa. No lee otros archivos ni sale a la red.
- **XHTML**, como las páginas HTML y con aviso de errores.
- **En Linux, «Abrir con» ofrece md-editor** para estos formatos.

### Corregido
- **Al convertir a UTF-8 un XML, una DTD o un CSS antiguos** se actualiza la codificación que
  declaran; si no, otros programas los leerían mal.
- **Abrir un HTML comprimido en una sola línea** ya no se atasca al colorearlo.

## [2.11.0] — 2026-12-24

El editor abre más que Markdown: texto plano, páginas HTML con vista previa y archivos
antiguos que no están en UTF-8.

### Añadido
- **Edición de texto plano (`.txt`).** Un `.txt` en UTF-8 o ASCII se abre en un editor
  de texto y se guarda tal cual: se conservan los espacios (también los duros), las
  líneas en blanco, el BOM y los finales de línea (LF, CRLF o CR). Las órdenes propias
  de Markdown quedan deshabilitadas en esas pestañas. *Guardar como* con extensión
  `.md` lo convierte en un documento Markdown.
- **Edición de páginas HTML** (`.html`, `.htm`): el código con resaltado y, al lado, una
  vista previa que se actualiza al escribir (*Ver → Vista dividida* la oculta). Usa el visor
  de Qt: HTML y CSS básicos, sin JavaScript ni acceso a la red. *Abrir en el navegador*
  muestra la página real. Exportar e imprimir sacan la página, no su código.
- **Conversión a UTF-8 de textos antiguos** (Windows-1252, MS-DOS, UTF-16…): al abrir uno se
  explica por qué hace falta, se elige la codificación viendo el resultado y el archivo no
  cambia hasta guardarlo. En una página HTML se actualiza también su `charset`.
- **Nuevo texto plano** (*Archivo*): crea un `.txt` desde cero.
- **Corrector ortográfico en los `.txt`**, con su menú de sugerencias.
- **Los enlaces a un `.txt` local** se abren en una pestaña, como los de un `.md`.
- **Ctrl+rueda y soltar un archivo** funcionan también en la vista de código.

### Corregido
- **Pegar texto con varias líneas ya no las junta en una** cuando el programa de origen lo
  ofrece también como HTML sin formato.
- **Los saltos de línea dentro de un párrafo** (Mayús+Intro, o pegados de una página) ya no
  se pierden al guardar: quedan como párrafos.
- **Abrir y guardar un `.txt` ya no lo altera.** Antes se trataba como Markdown: se
  unían líneas, se perdían espacios y se escapaban símbolos.
- **Los archivos de otras extensiones** (código, configuración…) se abren como texto
  literal, no como Markdown: guardarlos los estropeaba. Sin extensión, siguen siendo
  Markdown.
- **El corrector no funcionaba en una pestaña nueva** hasta guardar y reabrir el documento.
- **Un archivo que no está en UTF-8 ya no pierde los caracteres que no se entienden**: se
  ofrece convertirlo y, si no es texto, no se abre y se dice por qué.
- **Si un archivo cambia en disco y no se puede recargar**, ya no se anuncia como
  recargado: el documento queda marcado como modificado, para no pisar la otra versión.
- Al cambiar a una pestaña en modo fuente, las acciones de formato volvían a quedar
  habilitadas y actuaban sobre el editor oculto.
- Las órdenes de línea de la vista de código (mover, duplicar, borrar, unir) ya no
  cambian los espacios duros del documento por espacios normales.

## [2.10.0] — 2026-10-02

Varias ventanas que se coordinan: abrir un archivo desde el explorador ya no crea
un programa nuevo por cada uno, y las pestañas se pueden llevar de una ventana a
otra.

### Añadido
- **Abrir desde el explorador reutiliza la ventana existente.** Un `.md` abierto
  con el editor en marcha llega a la última ventana creada, en una pestaña nueva,
  en vez de arrancar otro proceso. Si algún editor ya tenía ese archivo abierto, se
  trae esa ventana al frente en lugar de duplicarlo. Se aceptan varios archivos a la
  vez.
- **Abrir en una nueva ventana.** El menú contextual de una pestaña (con más de una)
  lleva el documento a una ventana nueva, con el cursor en el mismo sitio, y cierra
  la pestaña de origen.
- **Arrastrar una pestaña a otra ventana.** Al sacarla de la barra y soltarla en
  otra ventana del editor, el documento se abre allí en la misma posición. Soltar
  fuera, o cancelar, no pierde nada. Si la ventana de origen se queda vacía, se
  cierra sola.

### Cambiado
- **Las ventanas se anotan en un registro propio del usuario**, en su directorio de
  ejecución (o una carpeta privada), y los sockets son solo del usuario.
- **Una ventana que arranca junto a otra ya viva** no ofrece ni borra los borradores
  de autoguardado de esa ventana, ni reabre su sesión.
- **Los mensajes entre ventanas esperan a que no haya un diálogo abierto**, y las
  esperas por una ventana que no contesta están acotadas.
- **El lanzador de escritorio acepta varios archivos** (`%F`).

### Limitaciones
- La sesión de pestañas se guarda al cerrar cada ventana: con varias abiertas, queda
  la de la última que se cierra.
- En Wayland el escritorio puede negarse a traer la ventana al frente.

## [2.9.2] — 2026-09-30

Versión de mantenimiento: el AppImage vuelve a arrancar en las distribuciones que
no son de este mismo año, y los mensajes de error dicen qué ha pasado y cómo
arreglarlo en vez de un «no se pudo» a secas.

### Corregido
- **El AppImage no arrancaba en sistemas con una glibc anterior a la 2.38**
  (Ubuntu 22.04, Debian 12 y sus derivadas): se compilaba en Ubuntu 24.04 y tanto
  el programa como las bibliotecas que lleva dentro exigían su glibc. Ahora se
  compila en la LTS más antigua con soporte (glibc 2.35), y la publicación falla
  si algo del paquete pide una más nueva.
- **Exportar a PDF a una carpeta sin permiso de escritura anunciaba «Exportado»
  sin crear nada.** Ahora se comprueba antes y se avisa.

### Cambiado
- **Los mensajes de error explican la causa y el remedio.** Al abrir, guardar,
  recargar, exportar o pegar una imagen se mira el estado real del disco (carpeta
  desaparecida, solo lectura, sin permiso, disco lleno) y se dice qué hacer; el
  motivo del sistema queda como detalle. Los avisos de Pandoc, diagramas y EPUB
  con DRM dan la orden de instalación de la distribución del usuario.
- **El corrector distingue «falta el motor» de «falta el diccionario».** En una
  build sin Hunspell ya no manda a instalar un diccionario que no arreglaría nada:
  explica que falta el motor y cómo recompilar con él. Una descarga de diccionario
  fallida ofrece «Reintentar».

## [2.9.1] — 2026-08-27

Versión de mantenimiento: dos regresiones que estropeaban lo impreso y lo
exportado, la revisión del soporte CJK que estrenó la 2.9.0, y una barra de tabla
que tapaba el texto en vez de dejarlo leer.

### Corregido
- **El PDF y la impresión salían con la tinta del tema de pantalla, no en negro.**
  Con un tema oscuro, el documento entero se imprimía en su color de texto claro
  sobre el blanco del papel —con Solarized Dark, ilegible de punta a punta—.
  Ocurría solo con los números de página activados, que es la rama que pagina a
  mano. Los colores propios del documento (enlaces, código resaltado,
  admoniciones) se siguen respetando.
- **El EPUB salía con un idioma que no es válido en XML** (`xml:lang="zh_CN"`):
  epubcheck rechazaba el libro y el lector se quedaba sin idioma —separación
  silábica y lectura en voz alta incluidas—. Solo afectaba al chino, el único
  idioma con región.
- **Un solo signo de puntuación chino cambiaba el `.tex` entero.** Bastaba un «，»
  pegado en un documento en español para que la exportación a LaTeX exigiera
  compilar con `xelatex` y avisara de una escritura que el documento no tenía.
  Ahora la puntuación de ancho completo solo cuenta como texto chino, japonés o
  coreano si el documento trae de verdad esa escritura; suelta se escapa como el
  signo que es y el `.tex` se queda portable.
- **La exportación a LaTeX dejaba una copia huérfana de cada imagen** que hubiera
  en un encabezado, y contaba el doble de símbolos descartados de los que había.
- **Las estadísticas no veían parte del texto chino, japonés y coreano.** Las
  formas de ancho completo y medio («ＡＢＣ», «ｶﾀｶﾅ») y los ideogramas de los
  planos astrales no los contaba nadie, y un documento entero en chino salía con
  «Frases: 0» porque no se reconocía «。！？» como fin de frase.

### Cambiado
- **La barra de herramientas de tabla es ahora una fila propia sobre el editor**,
  en vez de flotar pegada al borde superior de la tabla. Ahí caía casi siempre
  sobre la última línea del párrafo anterior y sus iconos opacos la dejaban
  ilegible. Como fila no tapa nada; a cambio, el documento se desplaza un poco al
  aparecer. De paso, se oculta también en el modo fuente y sus iconos siguen al
  tema y al zoom mientras está visible.

## [2.9.0] — 2026-08-06

El décimo idioma de la interfaz, **chino simplificado**, y sobre todo lo que hubo
que arreglar antes para que mereciera la pena: hasta ahora md-editor **maltrataba un
documento en chino, japonés o coreano** aunque la interfaz estuviera en español, y lo
hacía en silencio. De ahí que la mitad de esta versión sean correcciones que le
sirven también a quien solo cita tres ideogramas en un texto en español.

### Añadido
- **Interfaz en chino simplificado (简体中文)**, en *Ver → Idioma*: los menús, los
  diálogos y los mensajes, el **manual integrado** (F1) con sus dos páginas y las
  cinco páginas de la wiki. El chino tradicional no está: quien tenga el sistema en
  `zh_TW` seguirá viendo la interfaz en inglés.
- **Aviso al exportar a LaTeX cuando el documento lleva escritura china, japonesa o
  coreana.** El `.tex` sale ya con la configuración necesaria (`ctex`), pero hay que
  compilarlo con `xelatex` o `lualatex`: `pdflatex` no puede componer esas escrituras
  de ninguna manera, y ahora se detiene con un mensaje que lo dice en vez de con el
  error indescifrable de LaTeX.
- **Aviso, también al exportar a LaTeX, de los caracteres que se omiten** por no
  tener equivalente (emoji, dingbats…). Pasaba desde siempre y en silencio; no
  bloquea la exportación, solo dice cuántos han sido.
- **Aviso cuando el PDF va a salir sin el texto chino, japonés o coreano** porque el
  sistema no tiene ninguna fuente que sepa dibujarlo. Ahí el texto no sale como
  cuadraditos: **no sale**, y el resto del documento se imprime como si tal cosa.
  Vale igual para *Imprimir*.

### Corregido
- **La exportación a LaTeX borraba el texto chino, japonés y coreano, sin avisar.**
  Un documento entero en esas escrituras producía un `.tex` sin su texto: el
  descarte de caracteres «raros», puesto para que un emoji no tumbara la
  compilación, se llevaba por delante los ideogramas. Ahora se distingue una
  escritura de un símbolo suelto: la escritura se emite siempre.
- **El corrector ortográfico subrayaba de punta a punta los párrafos en chino,
  japonés y coreano** —para él, una frase sin espacios era una única palabra de
  cuarenta caracteres— y, encima, ofrecía instalar un diccionario Hunspell que **no
  existe** para esos idiomas, con su botón de descarga sin nada que descargar. Ahora
  no se tokenizan esas escrituras (las palabras latinas intercaladas se siguen
  corrigiendo) y el programa se limita a decir en la barra de estado que ahí no hay
  corrección posible.
- **El contador de palabras contaba un párrafo entero como una palabra** en esos
  idiomas, que no separan las palabras con espacios, y daba un tiempo de lectura
  absurdo. Ahora cada ideograma, kana o sílaba hangul cuenta como una palabra y el
  tiempo suma los dos ritmos de lectura. En un texto latino el recuento no cambia.
- **Los encabezados perdían la negrita, la cursiva y el tachado al guardar.**
  `## uno **negrita** y *cursiva* fin` volvía al disco como `## uno negrita y
  cursiva fin`: pérdida real de contenido, y solo en los encabezados (en párrafos,
  citas, listas y celdas de tabla se guardaban bien).
- **Un encabezado se quedaba a medias en cuanto llevaba algo en línea.** Con un
  fragmento de código, un enlace o una palabra en negrita dentro, ese fragmento y
  **todo lo que iba detrás** se veían con el tamaño y el peso del cuerpo, no los del
  encabezado. Se veía en pantalla y se arrastraba a las exportaciones.
- **El código no seguía al zoom**: los bloques y los fragmentos de código se
  quedaban al tamaño que tenían al abrir el documento mientras la prosa crecía o
  menguaba.

## [2.8.4] — 2026-07-31

Versión de mantenimiento, y con una corrección que valía por sí sola: **el
corrector ortográfico no estaba en ninguno de los binarios que se descargaban**.
El programa lo anunciaba en la página del proyecto y en su propio menú, y quien
instalaba el AppImage, el ZIP o el DMG no lo tenía. De ahí salen casi todos los
cambios de esta versión.

### Corregido
- **El corrector no funcionaba en ninguna descarga.** El empaquetado no instalaba
  Hunspell en ningún sistema, así que el motor se compilaba como un armazón inerte
  —el programa arrancaba igual, sin subrayar nada— y nada avisaba de ello: «no
  encontrado» era un simple mensaje de estado en la compilación, y las pruebas del
  corrector se saltan solas cuando no hay motor. Ahora viaja **dentro** del
  ejecutable en los tres sistemas (en macOS, compilado universal para Intel y
  Apple Silicon) y, para que no vuelva a pasar inadvertido, la compilación de
  publicación **falla** si Hunspell no aparece.
- **Windows y macOS se quedaban además sin diccionarios**, porque esos sistemas no
  traen ninguno. Ahora los nueve idiomas de la interfaz viajan dentro del paquete,
  con la licencia de cada uno. En Linux se siguen usando los del sistema.
- **No había dónde poner un diccionario propio.** Las rutas de búsqueda eran todas
  de solo lectura (dentro de un AppImage o de un `.app` no se puede escribir);
  ahora se mira primero una carpeta del usuario, que es donde se pueden copiar a
  mano y donde deja el suyo la descarga de abajo.

### Añadido
- **Aviso cuando falta el diccionario del documento**, en el idioma de la interfaz
  y diciendo qué hacer: en Linux, la orden del gestor de paquetes de tu
  distribución (apt, dnf, pacman, zypper o apk); en Windows y macOS, la carpeta
  exacta donde copiar el `.aff` y el `.dic`. Y un botón **«Descargar e instalar»**
  que lo baja y lo deja listo sin salir del programa ni pedir contraseña. Sale una
  vez por idioma y sesión, y se puede desactivar desde el propio aviso.
- **Los tres paquetes se arrancan antes de publicarse.** Hasta ahora nadie
  ejecutaba nunca el archivo que se descarga: se compilaba, se empaquetaba y se
  publicaba. Un empaquetado incompleto —una biblioteca que falta, un complemento
  de Qt que no se copió— pasaba las pruebas y llegaba igual, porque eso no es
  código, es el paquete. Ahora cada sistema arranca el suyo con un documento de
  prueba, y en macOS se comprueba además que ninguna dependencia salga del bundle.
- **Guía de instalación en la página del proyecto**, con una sección para Linux
  (que no tenía) y, en los tres sistemas, qué hacer si no arranca: FUSE ausente y
  el complemento `xcb` en Linux, el runtime de Visual C++ y el «Desbloquear» del
  ZIP en Windows, y el mensaje «is damaged» —que es la cuarentena, no corrupción—
  en macOS.

## [2.8.3] — 2026-07-31

Versión de mantenimiento. El zoom de la interfaz llegaba al editor pero se dejaba
fuera dos sitios que se ven tanto como él: los rótulos de las pestañas y todos los
diálogos.

### Corregido
- **El zoom no llegaba a las pestañas ni a los diálogos.** Con el zoom subido, los
  nombres de los documentos abiertos y las ventanas de Preferencias, el manual,
  «Acerca de», el mapa de caracteres, las fórmulas o cualquier aviso seguían con la
  letra del principio: justo la letra pequeña que uno amplía por no verla. Un
  diálogo es una ventana propia y Qt no le propaga la fuente de la ventana
  principal, así que ahora se la fija el editor a cada uno en cuanto se abre —los
  abra quien los abra, incluidos los diálogos del propio Qt—, y los que estén
  abiertos la siguen si se cambia el zoom.
- **El manual y «Acerca de» partían las líneas donde no tocaba.** Con la letra
  ampliada, en la misma anchura de ventana cabe menos texto. Ahora las dos ventanas
  crecen con la fuente (el manual, hasta lo que quepa en la pantalla).
- **Los símbolos del mapa de caracteres no cabían en su casilla** al ampliar, y la
  columna del índice del manual recortaba sus rótulos: ambos tamaños eran fijos en
  píxeles y ahora se miden con la fuente en uso.

## [2.8.2] — 2026-07-28

Versión de mantenimiento. Tres atajos que se anunciaban y no funcionaban, el
manual puesto al día con lo que hace de verdad el programa, y los iconos de lista
de la barra rediseñados para que se distingan al tamaño al que se ven.

### Corregido
- **Ctrl+W no cerraba la pestaña.** El atajo se registraba con la constante
  estándar de Qt, que en X11 tiene dos enlaces (Ctrl+F4 y Ctrl+W) de los que solo
  se aplicaba el primero. Ahora valen los dos.
- **F3 y Mayús+F3 no buscaban nada.** «Buscar siguiente» y «Buscar anterior»
  estaban documentados en el manual pero no existían: no había ni acción de menú
  ni atajo, solo los botones de la barra de búsqueda. Ahora repiten la última
  búsqueda aunque la barra esté cerrada, sin quitarle el foco al editor, y abren
  la barra si aún no se ha buscado nada.
- **Preferencias se quedaba sin atajo.** La constante estándar de Qt para
  «Preferencias» viene vacía fuera de macOS, así que Ctrl+, —anunciado en el
  manual— no hacía nada en Linux ni en Windows.
- **El manual describía cosas que no eran.** Decía que el diálogo de crear tabla
  está en el menú Tabla (está en Insertar), que «Ordenar líneas» vive dentro de
  «Transformar texto» (es una entrada aparte, y la única que exige selección) y
  que arrastrar un archivo de imagen la inserta en el documento —arrastrar un
  archivo lo abre en una pestaña, sea imagen o no; lo que guarda la imagen a
  disco es pegarla del portapapeles—.

### Cambiado
- **Iconos de lista de la barra: se distinguen de un vistazo.** Los tres
  compartían el 80 % del dibujo y se diferenciaban en un marcador de 5-6 px, con
  las cifras «1 2 3» dibujadas con la fuente a un tamaño al que el suavizado las
  deja en tres manchas grises. Pasan a dos renglones —que libera altura para el
  marcador—, con las cifras trazadas a mano con el mismo grosor que las líneas y
  las tareas como marcas de verificación sin recuadro. Los cuatro iconos de
  formato (N/C/S/T) se centran ahora por la mancha real de la letra, no por la
  caja de línea, que los dejaba altos dentro del botón.
- **Manual completo en los nueve idiomas.** Se documentan el menú contextual de
  las pestañas, «Insertar → Imagen…» y «Regla horizontal», Ctrl+H, los caracteres
  sin espacios de las estadísticas y una tabla de atajos con los que faltaban
  (Ctrl+E, Ctrl+K, Ctrl+Shift+X/Q/K/U/O/T, Ctrl+] y Ctrl+[, Ctrl+,). La guía de
  Markdown incorpora las cuatro extensiones que el editor admite y no explicaba
  —`==resaltado==`, `^super^`/`~sub~`, admoniciones y bloques mermaid/plantuml—
  y el front matter.
- **La página del proyecto (README) cuenta lo que hay**: reglas de entrada, barra
  flotante de tablas, overlay de los bloques de código, vista dividida, los ocho
  temas y una tabla de atajos de diecisiete filas en vez de ocho.

### Añadido
- Dos pruebas que vigilan lo que nadie compila: los atajos de la ventana
  (incluida la ausencia de atajos ambiguos, que es lo que rompe uno sin avisar) y
  los dieciocho archivos de ayuda —que cada enlace del índice caiga en un
  encabezado real y que ninguna traducción se quede corta de secciones—. La
  segunda encontró dos anclas rotas en el índice polaco.

## [2.8.1] — 2026-07-28

Versión de mantenimiento. Sin funciones nuevas: dos fallos que impedían usar el
programa —uno al abrir cierto documento en Windows, otro al compilarlo con un Qt
reciente— y el remate del portugués.

### Corregido
- **Windows: abrir un documento que cierre con `---` cerraba el programa.**
  Cualquier `.md` que empezara y acabara por una regla horizontal `---` y no
  terminara en salto de línea mataba el editor al abrirlo, sin mensaje. El fallo
  no era del editor sino de Qt (una escritura fuera de rango en el importador de
  Markdown, corregida por Qt en la 6.9); mientras se soporten las versiones
  afectadas, el editor lo rodea. El caso mínimo eran seis caracteres.
- **Portugués: una sola norma en toda la interfaz.** Se mezclaban vocabulario
  europeo y brasileño para los mismos conceptos, y se veía en la misma sesión: el
  menú decía «Salvar» mientras el resto hablaba de «ficheiro», y los diálogos de
  abrir y guardar ofrecían «Ficheiros Markdown» y «Arquivos Markdown». Se ha
  uniformado a la norma brasileña.

### Cambiado
- **Compila con Qt 6.11.** La configuración fallaba con las versiones recientes
  de Qt, que ya no definen solo el objetivo `Qt6::GuiPrivate` que usa la
  exportación a ODF; ahora se cubren las dos formas sin condicionar por número de
  versión. Quien tuviera un Qt reciente no podía compilar la 2.8.0.
- **Las pruebas se ejecutan también en Windows y macOS**, no solo en Linux: hasta
  ahora los binarios de esas dos plataformas se publicaban sin que se hubiera
  ejecutado ni una prueba sobre ellos. De ahí salió el fallo de Windows de arriba.

## [2.8.0] — 2026-07-25

Repaso a fondo de la exportación y la importación: cada corrección nació de un
documento que salía mal (un `.docx` que Word rechazaba, un `.tex` que no compilaba,
un `.html` que perdía las imágenes al moverlo, un EPUB con una sola entrada de
índice) y queda cubierta por su prueba. La reorganización interna que lo acompaña no
cambia la salida: los ficheros de referencia coinciden byte a byte.

### Añadido
- **Ver → Previsualizar diagramas**: interruptor para apagar la previsualización
  automática de los bloques ```` ```mermaid ````/```` ```plantuml ```` (activado por
  defecto, se recuerda). Útil cuando el documento ya trae debajo una imagen
  pre-renderizada a mano, que si no se veía por duplicado.

### Corregido
- **Exportación a DOCX**: un solo carácter que XML no admite (control, suplente
  suelto) dejaba el paquete mal formado y **Word lo rechazaba entero**; ahora se
  descartan. Las tablas llevan la anchura de cada columna y marcada la fila de
  encabezado —sin ellas, Pandoc las leía como si no tuvieran columnas y **perdía
  todas las celdas**—, y los enlaces van por relación, como los escribe Word, en vez
  del campo `HYPERLINK` que otros programas descartaban con rótulo incluido.
- **Importación con Pandoc**: las imágenes se extraen a una carpeta
  `<nombre>-media` junto al original (antes el Markdown apuntaba a rutas de dentro
  del paquete y **se perdían todas**); el título del documento llega como front
  matter en vez de descartarse; las imágenes con tamaño o sin texto alternativo ya
  no desaparecen al reabrir el documento; y las tablas que Markdown no sabe expresar
  (celdas combinadas, celdas de varios párrafos, tablas anidadas) se convierten a
  tabla de tuberías en vez de verse como texto literal.
- **Exportación a LaTeX**: un bloque de código que contuviera la línea
  `\end{verbatim}` —cualquier documento que hable de LaTeX— **tumbaba la
  compilación**; también las listas y citas muy anidadas («Too deeply nested»), un
  elemento de lista que empieza por `[` (una bibliografía) y el `~` de las URLs, que
  llegaba estropeado al enlace del PDF. Se conservan además cosas que se perdían: el
  arranque de una lista numerada, las citas anidadas, las listas y el código
  **dentro** de una cita, y el super/subíndice de la prosa (`H~2~O` salía «H2O»).
- **Exportación a HTML**: el `.html` **perdía todas las imágenes** al moverlo de
  carpeta o enviarlo, porque se referenciaban por ruta relativa; ahora se embeben en
  el propio archivo, con sus bytes originales cuando el navegador entiende el
  formato. Se añaden también el idioma y el título del documento. *Copiar como HTML*,
  igual.
- **Exportación a EPUB**: el libro llegaba al lector **con una sola entrada de
  índice**, sin manera de ir a un capítulo; ahora el índice se arma con los
  encabezados del documento. Las casillas de tarea hechas y pendientes se
  distinguen, y las imágenes conservan su formato en vez de rasterizarse todas.
- **PDF e impresión**: una imagen más ancha que la página salía **truncada** en vez
  de escalada; y al imprimir sin números de página desaparecían las imágenes
  referenciadas por ruta relativa.

### Cambiado
- **Los diálogos de abrir e importar** arrancan en la carpeta del documento activo
  (o del último abierto), en vez de siempre en la misma.

## [2.7.1] — 2026-07-24

### Corregido
- **Exportación a LaTeX**: la matemática Unicode escrita literalmente en la prosa
  (subíndices `₁ₙ`, superíndices `ⁿ`, griego `φΣ`, operadores `⊕∈≥`, conjuntos `ℝ`,
  alfabetos `𝒞`) rompía la compilación en pdfLaTeX, que con inputenc+T1 no compone
  esos glifos. Ahora se traducen a modo matemático (`$_{1}$`, `$\varphi$`,
  `$\mathcal{C}$`, `$\ldots$`) y el `.tex` compila.
- **Contador de palabras**: las cifras de cuatro dígitos no llevaban separador de
  miles cuando las de caracteres sí (`1234` frente a `12.345`). Palabras, caracteres
  y estadísticas agrupan ya de forma coherente.

### Cambiado
- **Exportación a LaTeX autocontenida**: el `.tex` se lleva consigo las imágenes
  —copiadas a su lado tal cual si pdfLaTeX admite el formato (pdf/png/jpg), o
  rasterizadas a PNG si no (`.svg`, `.gif`, `.bmp`…)—, así que compila esté donde
  esté y ya no depende de quedarse junto al `.md`.

## [2.7.0] — 2026-07-18

### Añadido
- **Menú contextual en las pestañas** (clic derecho sobre el nombre): abrir la
  carpeta contenedora en el gestor de archivos, copiar el nombre del archivo y
  copiar la ruta completa.
- **Los gráficos e imágenes escalan con el zoom**: los diagramas Mermaid/PlantUML
  y las imágenes `![]()` crecen y menguan con Ctrl++/Ctrl+− junto al texto.

### Cambiado
- **Contador y estadísticas**: las cifras se agrupan con el separador de miles del
  idioma; el tiempo de lectura se reparte en horas y minutos a partir de 60 min.

## [2.6.1] — 2026-07-02

Auditoría de robustez: 30 correcciones de estabilidad, round-trip y ciclo de vida
(ver `ERRORES-DETECTADOS.md`). Cada arreglo con su prueba de regresión donde
aplicaba; la suite pasa en build normal y bajo ASan+UBSan, y clang-tidy queda limpio.

### Corregido
- **Cuelgues y cierres inesperados**: doble `delete` del directorio temporal en el
  render de diagramas cuando el proceso falla; cuelgue O(n²) del parser TeX ante
  fórmulas hostiles muy anidadas (parser y motor 2D).
- **Guardado sin pérdida de datos**: escritura atómica y comprobada (`QSaveFile`) en
  el guardado de documentos, el borrador de recuperación y la exportación; un fallo
  de disco ya no se reporta como éxito ni deja el archivo truncado.
- **Fórmulas**: off-by-one al teclear en el borde de una fórmula y al editarla por
  doble clic; buscar/reemplazar ya no entra dentro de las fórmulas.
- **Round-trip Markdown**: código en línea con conciencia de fences, cita e
  indentado y del backtick escapado; cierre de fence por longitud de run al limpiar;
  las tablas de ejemplo dentro de un fence ya no reciben marcadores de alineación;
  fórmulas `$$…$$` multilínea y fórmulas dentro de una cita preservadas; corregido el
  desbordamiento del índice de sentinela.
- **Interfaz, pestañas y disco**: acciones WYSIWYG y corrector re-sincronizados al
  cambiar de pestaña; cambios en disco detectados también en pestañas de segundo
  plano y re-vigilancia tras guardar; el borrador de recuperación se conserva al
  cerrar; la última pestaña en modo fuente y la cancelación del guardado se respetan;
  ya no queda una pestaña huérfana si falla la apertura.
- **Otros**: `baseUrl` correcto en PDF, impresión, vista previa, ODF y exportación de
  la selección; tabla anidada dentro de tabla; nota al pie sobre una selección; Tab
  en celdas fusionadas; encabezado que abarca varios bloques; número de lista
  desbordado; recuento de caracteres UTF-16; escape LaTeX de URLs y rutas.

## [2.6.0] — 2026-07-02

### Añadido
- **Ventana de Preferencias** (*Editar → Preferencias…*, Ctrl+,): reúne en un diálogo
  con pestañas (Apariencia, Editor, Impresión) los ajustes más comunes —tema, luz
  cálida, seguir el sistema, interlineado, resaltar la línea actual, modo foco y
  números de página—, que hasta ahora solo estaban repartidos por el menú Ver.
- **Barra flotante de tabla y navegación por celdas**: cuando el cursor está dentro
  de una tabla aparece sobre ella una barra con botones para insertar/eliminar fila y
  columna y alinear la columna. Además, **Tab** salta a la celda siguiente y
  **Mayús+Tab** a la anterior; **Tab** en la última celda añade una fila.
- **Etiqueta de lenguaje y botón «Copiar» en los bloques de código**: al pasar el
  ratón por un bloque de código aparece, arriba a la derecha, su lenguaje (clic para
  cambiarlo) y un botón para copiar el código.
- **Documento de bienvenida** en el primer arranque (una sola vez), con una guía breve
  para empezar; se carga sin marcar como modificado. Y un **texto de ayuda sutil**
  (*placeholder*) en el documento vacío.
- **Nuevas plantillas de fábrica** en *Nuevo desde plantilla*: **Programación** —
  Registro de cambios (CHANGELOG), Decisión de arquitectura (ADR) e Informe de error;
  **Académico** — Artículo científico (IMRyD) e Informe de laboratorio. Traducidas a
  los 9 idiomas.
- **Plantillas de usuario**: *Archivo → Guardar como plantilla…* guarda el documento
  actual (con su front matter) como una plantilla propia, con nombre y categoría;
  reaparece en *Nuevo desde plantilla* junto a las de fábrica. *Gestionar plantillas…*
  (al final de ese submenú) permite editarlas o borrarlas. Se guardan en los ajustes.
- **Importar desde HTML, EPUB y otros formatos** (*Archivo → Importar*): convierte a
  Markdown y abre como documento nuevo sin título, sin tocar el original. **HTML**
  (respeta el juego de caracteres declarado: BOM › `<meta charset>` › UTF-8) y **EPUB**
  (lee sus capítulos en orden) son nativos; **Otros formatos (Pandoc)…** importa DOCX,
  ODT, RTF, LaTeX, reStructuredText… ejecutando Pandoc si está instalado (si no, indica
  cómo instalarlo).
- **Reglas de entrada** en el editor visual: al inicio de línea, teclear un marcador
  Markdown de bloque seguido de espacio lo transforma en el sitio (sin dejar el
  marcador): `#`…`######` → encabezado, `>` → cita, `-`/`*`/`+` → lista de viñetas,
  `1.`/`1)` → lista numerada.

### Cambiado
- **Aviso con la URL al pasar el ratón por un enlace**: además de la barra de estado,
  ahora aparece un *tooltip* con el destino junto al cursor.
- **Plantillas agrupadas por categoría** en *Archivo → Nuevo desde plantilla*: las
  plantillas se organizan ahora en submenús por categoría profesional (Personal,
  Programación, Docencia, Empresa, Escritura…) en vez de una lista plana. Una
  categoría sin plantillas no se muestra.
- **Tipografía del documento renderizado**: el editor ya no muestra el Markdown
  «plano». Los encabezados tienen ritmo vertical (más aire arriba cuanto mayor es el
  nivel), los párrafos se separan un poco, los bloques de código se ven como un panel
  con fondo tenue y sangría, y las citas llevan **barra lateral** (gris en una cita
  normal; del color del acento en una admonición, completando el aspecto de «callout»)
  y un fondo sutil. Es solo presentación (no cambia el Markdown ni el guardado) y se
  aplica automáticamente.
- **Botón H4 en la barra de formato** (antes solo H1–H3; H4–H6 seguían disponibles
  por el menú Formato y Ctrl+4–6).

### Corregido
- **Fórmulas con varios exponentes/subíndices seguidos** (p. ej.
  `$T^2 = \frac{4\pi^2}{GM}\,a^3$`): el super/subíndice de texto emparejaba por error
  dos `^`/`~` a través de la fórmula cuando no había espacio entre ellos, corrompiendo
  el TeX (el `a^3` se veía como `a` + un símbolo raro + `3`). Ahora el super/subíndice
  de texto respeta el código en línea y los bloques vallados, y por tanto las fórmulas.

## [2.5.0] — 2026-07-01

### Añadido
- **Paleta de comandos** (*Ver → Paleta de comandos*, Ctrl+Shift+P): busca y
  ejecuta cualquier acción de los menús escribiendo parte de su nombre, con
  filtrado difuso y navegación por teclado.
- **Resaltar la línea actual** (*Ver → Resaltar la línea actual*): marca con un
  fondo sutil la línea del cursor. Desactivado por defecto.
- **Promover/degradar encabezado** (*Formato*, Ctrl+Shift+[ / Ctrl+Shift+]): sube
  o baja un nivel el encabezado del cursor (acotado entre H1 y H6).
- **Ordenar filas de tabla por columna** (*Tabla → Ordenar filas por columna*,
  ascendente/descendente): reordena las filas por la columna del cursor dejando la
  cabecera fija; detecta si la columna es numérica o de texto.
- **Filtro y plegado del esquema**: el panel de esquema tiene un campo de filtro en
  vivo (muestra las coincidencias y sus ancestros) y botones «Expandir/Plegar
  todo»; el plegado se conserva ahora entre reconstrucciones (antes se reexpandía
  todo al editar).
- **Comandos de línea en la vista de código**: mover la línea arriba/abajo
  (Alt+↑/↓), duplicarla (Ctrl+D), borrarla (Ctrl+Shift+K) y unirla con la siguiente
  (Ctrl+J).
- **Resaltar texto** (*Formato → Resaltar*, Ctrl+Shift+H): marca el texto
  seleccionado con `==marca==`, mostrado con fondo de resaltado. Se guarda como
  texto literal (round-trip seguro).
- **Superíndice y subíndice** (*Formato*, Ctrl+Shift++ / Ctrl+Shift+-): eleva o baja
  el texto seleccionado, mostrándolo en su posición real; se guarda como `^texto^` y
  `~texto~` (estilo Pandoc), con round-trip fiel.
- **Números de página al imprimir** (*Ver*, activado por defecto): añade el número de
  página en el pie (`N / M`) al imprimir y al exportar a PDF.

### Cambiado
- **Buscar** resalta ahora **todas** las coincidencias en el documento y muestra
  un contador **«N de M»** en la barra. «Reemplazar todo» reusa el mismo motor de
  coincidencias.

### Corregido
- **El zoom de la interfaz ya no afecta al tamaño de letra al imprimir ni al
  exportar** (PDF, HTML, ODF, EPUB): la salida usa un cuerpo estándar,
  independiente del zoom de pantalla. Antes, con la interfaz ampliada, el texto
  impreso/exportado salía desproporcionadamente grande.

## [2.4.0] — 2026-07-01

### Añadido
- **Ir a línea** (*Ver → Ir a línea*, Ctrl+L): lleva el cursor a un número de
  línea del editor activo (en la vista de fuente, a la línea del Markdown).
- **Indicador de línea y columna** en la barra de estado (*Ver → Mostrar línea y
  columna*): muestra la posición del cursor; desactivado por defecto.
- **Insertar tabla desde el portapapeles** (*Insertar → Tabla desde el
  portapapeles*): convierte datos TSV/CSV en texto plano en una tabla Markdown.
- **Reabrir pestaña cerrada** (*Archivo → Reabrir pestaña cerrada*, Ctrl+Shift+R):
  vuelve a abrir la última pestaña cerrada que tenía archivo en disco.
- **Copiar como Markdown** (*Editar*): copia al portapapeles la selección o el
  documento entero como texto Markdown, por la serialización canónica.
- **Exportación a texto plano** (*Archivo → Exportar → A texto plano*).
- **Revertir a lo guardado** (*Archivo*): descarta los cambios sin guardar y
  recarga el archivo del disco, con confirmación.

### Cambiado
- **El PDF incrusta el título y el autor** del front matter (`title`, `author`)
  al exportar e imprimir a PDF.

## [2.3.0] — 2026-06-29

### Añadido
- **Interlineado configurable** (*Ver → Interlineado*): elige entre Sencillo, Medio
  y Amplio. Se aplica solo en pantalla (no se serializa, no afecta al round-trip) y
  se recuerda entre sesiones.
- **Temas Solarized**: dos temas nuevos, Solarized Light y Solarized Dark, que se
  suman al catálogo existente.

### Cambiado
- **El modo sin distracciones ya no se sale al cambiar de pestaña**: se traslada al
  documento activo en vez de desactivarse, y escala correctamente con el zoom de la
  interfaz.
- **La exportación conserva el resaltado de sintaxis** de los bloques de código:
  HTML, PDF, ODF y DOCX salen con el código coloreado como en pantalla.
- **Recuperación por pestaña**: el borrador de autoguardado pasa a indexarse por
  documento (un slot único por pestaña), así que un cierre inesperado conserva
  TODOS los documentos con cambios, no solo el último; al arrancar se ofrecen todos
  para recuperar en sus pestañas.
- **Atajos**: el modo foco pasa a **F12** y el foco al panel de esquema a **F6**
  (antes Ctrl+Shift+O, que era ambiguo). El manual integrado documenta los atajos
  de pestaña y de foco del esquema en los 8 idiomas, con anclas navegables.

## [2.2.0] — 2026-06-24

### Añadido
- **Modo foco** (*Ver → Modo foco*): un interruptor que (a) mantiene la línea del
  cursor centrada en vertical mientras escribes («máquina de escribir») y (b)
  atenúa todo el documento salvo el párrafo del cursor, para concentrar la vista.
  Independiente del modo sin distracciones; desactivado por defecto y recordado
  entre sesiones.
- **Snippets de usuario** (*Insertar → Snippet*): fragmentos de Markdown
  reutilizables que defines una vez (con *Gestionar snippets…*) e insertas por
  nombre desde el menú. A diferencia de las plantillas (de archivo entero), se
  insertan en el punto del cursor; en la vista WYSIWYG se renderizan y en la de
  fuente se pegan como Markdown. Se recuerdan entre sesiones.
- **Auto-emparejado** de paréntesis, corchetes, llaves y comillas invertidas: al
  teclear `(`, `[`, `{` o `` ` `` se inserta también su cierre con el cursor en
  medio; si hay texto seleccionado, se envuelve; y al teclear el cierre justo
  delante del automático, se salta en vez de duplicarlo.
- **Limpiar Markdown** (*Editar → Limpiar Markdown*): normaliza el documento de una
  pasada (viñetas a `-`, espacios finales, líneas en blanco de más, espacio tras
  los `#`), sin tocar el interior de los bloques de código.
- **Aviso de fallos de diagrama**: cuando un diagrama Mermaid/PlantUML no se puede
  renderizar (sintaxis inválida, error de la herramienta…), se avisa en la barra de
  estado con el error. El aviso espera a que el diagrama se asiente, para no
  molestar mientras se teclea.

### Cambiado
- **Menos parpadeo** al cargar un documento, cambiar de tema y sincronizar la vista
  dividida: las operaciones que reconstruían el documento ahora se agrupan en un
  único trazado.
- La carga y el guardado usan el dialecto Markdown con `MarkdownNoHTML`: un `<algo>`
  se trata como texto literal (lo correcto en un editor WYSIWYG) en vez de como HTML.

### Arreglado
- **Fórmulas TeX**: una fórmula con anidamiento extremo (`\frac{\frac{…}}`,
  `x^{y^{…}}`) ya no desborda la pila ni cierra la aplicación (tope de profundidad
  del parser).
- **Round-trip de Markdown**: un *code span* con `\` o `&` (p. ej. `` `C:\ruta` ``)
  ya no duplica esos caracteres en cada guardado; y un `<algo>` ya no se traga ese
  texto y el de alrededor al cargar (antes era pérdida de datos).

### Interno
- Reorganizado `src/` en subdirectorios por componente (app, editor, view, io,
  markdown, math, diagram, spell, export, widgets…), sin cambios de comportamiento.
- Documentado el código con **Doxygen** (`Doxyfile`), sin warnings de generación.
- `mainwindow.cpp` repartido en más unidades de traducción (zoom, sesión); eliminado
  código muerto; nuevas redes de pruebas: **fuzzing del round-trip** (bajo
  ASan/UBSan) y **golden tests** de los exportadores.

## [2.1.0] — 2026-06-23

### Añadido
- **Accesibilidad**: nombres y descripciones accesibles en los controles que no
  los derivaban solos (editor WYSIWYG, vista de fuente, panel de esquema, campos
  de Buscar/Reemplazar, contador de palabras y el diálogo «Ir a encabezado»); los
  mensajes de estado importantes y la fórmula bajo el cursor se **anuncian** a los
  lectores de pantalla (`QAccessibleAnnouncementEvent`); nueva sección
  «Accesibilidad» en la ayuda (F1) y el README, en los 9 idiomas; orden de
  tabulación y nombres revisados en los diálogos.
- **Más comandos en las fórmulas TeX**: delimitadores (`\langle`, `\lceil`,
  `\lfloor`, `\Vert`…), `\left`/`\right`, negación `\not`, subrayado `\underline`,
  espaciado `\quad`/`\qquad`, alfabetos `\mathcal`/`\mathscr`/`\mathfrak` y más
  operadores, relaciones, flechas y símbolos.

### Cambiado
- Los enlaces a archivos `.md` locales se abren en una pestaña nueva de la misma
  ventana, en vez de lanzar otra instancia.

### Arreglado
- Los iconos de la barra de formato (negrita, cursiva, listas…) recuperan el
  contraste al cambiar de tema y dejan de verse borrosos en pantallas HiDPI al
  arrancar: se regeneran a la densidad de pantalla y la paleta vigentes.

## [2.0.0] — 2026-06-22

### Añadido
- **Diagramas Mermaid y PlantUML** (opcional): un bloque de código ` ```mermaid `
  o ` ```plantuml ` se previsualiza como imagen justo debajo, sin tocar el código
  (que sigue editable) ni el Markdown guardado. Requiere tener instalada la
  herramienta correspondiente (`plantuml` con Java, o `mmdc` con Node); si falta,
  bajo el bloque aparece un aviso discreto con la orden de instalación de tu
  sistema operativo (y el código se mantiene como tal).
- **Corrección ortográfica** (opcional, basada en Hunspell): subraya las palabras
  mal escritas según el idioma del documento (deducido del front matter, el ajuste
  de idioma o el sistema). Clic derecho sobre una errata para ver sugerencias,
  añadirla al diccionario personal o ignorarla. Se activa/desactiva en
  *Ver → Corrección ortográfica*. En Linux usa los diccionarios del sistema; si no
  hay biblioteca Hunspell, el programa funciona igual sin corrector.
- **Fórmulas en 2D real («Nivel 2»)**: las fracciones se apilan con barra real,
  los grandes operadores (`\sum`, `\int`, `\prod`…) muestran sus límites encima y
  debajo, las raíces (`\sqrt`, `\sqrt[n]`) llevan vínculo sobre el radicando y las
  matrices (`pmatrix`, `bmatrix`…) se maquetan como rejilla con paréntesis o
  corchetes, en vez de aproximarse en línea. Se pintan vectorialmente, escalan con
  el zoom y siguen al tema. Las fórmulas más simples se siguen componiendo en
  línea. La exportación a HTML/ODF/PDF/DOCX y el round-trip Markdown no cambian.
  Además, los nombres de función (`\lim`, `\sin`, `\cos`, `\log`…) se componen
  como texto y los comandos de espaciado (`\,`, `\;`, `\!`) se respetan. También
  hay coeficientes binomiales (`\binom`), sistemas a trozos (`\begin{cases}`),
  acentos (`\hat`, `\bar`, `\vec`, `\tilde`, `\dot`…) y texto literal (`\text`).

### Interno
- El motor de fórmulas se divide en módulos: `texparser` (TeX→runs) y `mathlayout`
  (maquetación 2D), además del `mathblocks` existente; el `QTextObjectInterface`
  `MathObject` pinta las fórmulas 2D en el documento.

## [1.3.0] — 2026-06-21

### Añadido
- **Insertar → Símbolos especiales…**: diálogo con símbolos no habituales
  (matemáticos, griego, flechas, moneda, puntuación, astronomía, marcas y
  fracciones) organizados por categorías; un clic inserta el símbolo en el
  cursor y el diálogo permanece abierto para insertar varios.
- **Insertar → Fecha / Fecha y hora**: inserta la fecha (y hora) actual en
  formato localizado.
- **Exportar/Imprimir solo la selección**: *Archivo → Imprimir selección* y
  *Exportar → Selección a PDF*.
- **Auto-enlazar al pegar una URL**: pegar una URL sobre texto seleccionado
  inserta `[texto](url)`.
- **Ir a encabezado** (Ctrl+G): «quick open» con filtro sobre los encabezados
  del documento.
- **Tipografía inteligente** (en *Transformar texto*): `--`→—, `...`→…, y
  comillas rectas → tipográficas.
- **Shortcodes `:nombre:`**: al teclear, `:alpha:`→α, `:check:`→✓, etc.
- **Editar → Pegar como Markdown** (Ctrl+Alt+V): convierte el texto enriquecido
  del portapapeles (HTML) a Markdown en vez de incrustar su formato.
- **Archivo → Nuevo desde plantilla**: 10 plantillas de documento (acta de
  reunión, nota diaria, artículo de blog, README, carta, informe, lista de tareas,
  certificado, práctica de asignatura y examen), traducidas a los 9 idiomas.
- **Admoniciones / callouts** estilo GitHub (`> [!NOTE]`, `[!TIP]`, `[!IMPORTANT]`,
  `[!WARNING]`, `[!CAUTION]`): se muestran con fondo de color y título destacado;
  *Insertar → Admonición*. Round-trip compatible con GitHub.
- **Exportar a EPUB** (`.epub`): *Archivo → Exportar → A EPUB*, con idioma y título
  incrustados e imágenes embebidas. Sin dependencias externas.

## [1.2.0] — 2026-06-18

### Añadido
- **Cambio de idioma de la interfaz sin reiniciar**: *Ver → Idioma* aplica el
  idioma al instante recreando la ventana (antes pedía reiniciar).
- **Casillas de tarea interactivas**: un clic sobre la casilla de un ítem
  `- [ ]`/`- [x]` la marca o desmarca, con pista al pasar por encima.
- **Notas al pie**: *Insertar → Nota al pie* (Ctrl+Mayús+N) inserta una
  referencia `[^n]` autonumerada y su definición; las referencias se muestran
  como superíndice y un clic salta a su definición.
- **Reordenar secciones desde el esquema**: arrastrar un encabezado en el panel
  de índice mueve su sección entera (con su contenido y subsecciones).

### Corregido
- El panel de esquema (F9) podía aparecer ocupando casi toda la anchura al
  restaurar un estado guardado desproporcionado; ahora se normaliza.
- El tamaño de la fuente de los menús ya no se acumulaba al cambiar de idioma.
- Unificadas a portugués de Brasil unas cadenas que habían quedado en portugués
  europeo (mezcla de registros).

### Documentación
- Manual de la app y página de sintaxis Markdown actualizados en los 9 idiomas
  con las notas al pie, las casillas interactivas y la reordenación de secciones.
- Nuevo `CHANGELOG.md` y ejemplo completo `ejemplos/prueba-completa.md` que
  ejercita todas las construcciones.

## [1.1.1] — 2026-06-18

### Corregido
- La tabla de contenidos (panel de esquema) aparecía demasiado ancha.

### Cambios internos
- `install.sh`: modo `-m` (build de tamaño mínimo) / normal y ayuda `-h`.
- CI: GitHub Actions actualizadas a Node.js 24 (v5).

## [1.1.0] — 2026-06-16

### Añadido
- **Exportación a DOCX (Word)** con serializador OOXML propio (sin dependencias).
- **Estadísticas del documento**, inserción de **índice (TOC)** y **seguir el
  tema del sistema** (claro/oscuro).
- Funciones baratas de Qt puro: vista previa de impresión, búsqueda con regex y
  palabra completa, transformar texto y ordenar líneas, copiar como HTML, pegar
  como texto plano, recordar la posición del cursor por archivo y abrir la
  carpeta contenedora.
- Especificación del producto y wiki bilingüe (9 idiomas).

## [1.0.2] — 2026-05-30

### Añadido
- Traducción de la interfaz a 7 idiomas más (total: 9).

### Corregido
- Varios fallos menores reportados; refactor de arquitectura y mejora del
  sistema de ayuda.

## [1.0.1] — 2026-05-29

### Corregido
- Fallos reportados tras el lanzamiento inicial.

## [1.0.0] — 2026-05-28

### Añadido
- Primera versión pública: editor/visor **WYSIWYG** de Markdown en Qt6 + C++17,
  con round-trip por `QTextDocument`, fórmulas TeX, temas, modo sin
  distracciones, vista dividida, exportación a PDF/HTML/ODT/LaTeX e
  internacionalización a 9 idiomas.
- CI/CD multiplataforma (Linux AppImage, Windows ZIP, macOS DMG) y publicación
  de releases por tag.

[Sin publicar]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.14.0...HEAD
[2.14.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.13.1...v2.14.0
[2.13.1]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.13.0...v2.13.1
[2.13.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.12.0...v2.13.0
[2.12.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.11.0...v2.12.0
[2.11.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.10.0...v2.11.0
[2.10.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.9.2...v2.10.0
[2.9.2]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.9.1...v2.9.2
[2.9.1]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.9.0...v2.9.1
[2.9.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.8.4...v2.9.0
[2.8.4]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.8.3...v2.8.4
[2.8.3]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.8.2...v2.8.3
[2.8.2]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.8.1...v2.8.2
[2.8.1]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v2.8.0...v2.8.1
[1.2.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v1.1.1...v1.2.0
[1.1.1]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v1.0.2...v1.1.0
[1.0.2]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v1.0.1...v1.0.2
[1.0.1]: https://github.com/ManuelAriasCalleja/Markdown-editor/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/ManuelAriasCalleja/Markdown-editor/releases/tag/v1.0.0
