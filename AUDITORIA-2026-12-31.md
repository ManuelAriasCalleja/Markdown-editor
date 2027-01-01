# Auditoría del 2026-12-31

405 errores distintos, reunidos a partir de 496 informes: 9 críticos, 100 altos, 172 medios, 124 bajos. Se hizo sobre el árbol de trabajo de ese día (2.13.1 más los commits posteriores y la exportación a LaTeX sin confirmar). Cada uno lleva delante su estado.

Cada informe lo comprobó un segundo agente con su propia prueba. Los marcados «sin reproducir» solo se han deducido del código. La gravedad es la que puso ese segundo agente: **crítico**, se pierden datos en uso normal; **alto**, lo mismo en casos menos habituales, o una función rota; **medio**, resultado incorrecto a la vista; **bajo**, un detalle. El arreglo es una propuesta, sin probar.

Las rutas que empiezan por `/tmp` son de las pruebas temporales y desaparecerán.

## Índice

### Críticos (9)

1. **[CORREGIDO]** Una fórmula de bloque escrita en varias líneas se duplica cada vez que se guarda
2. **[CORREGIDO]** Junto a una fórmula se pierde lo que se escribe tras Intro (la primera letra) y lo que se pega o inserta, y la fórmula puede duplicarse
3. **[CORREGIDO]** Pulsar Intro o pegar varias líneas en una celda descoloca la fila y se pierde la última columna al reabrir
4. **[CORREGIDO]** Las pestañas abiertas después de arrancar no se autoguardan: un cierre inesperado pierde su trabajo
5. **[CORREGIDO]** Una tabla justo detrás de un diagrama desaparece al guardar
6. **[CORREGIDO]** Lo que se escribe a continuación de la imagen de un diagrama no se guarda
7. **[CORREGIDO]** Al dibujarse un diagrama, el cursor salta a la imagen y se pierde lo que se teclea
8. **[CORREGIDO]** Un párrafo de líneas cortas con saltos forzados pierde letras y junta líneas en cada guardado
9. **[CORREGIDO]** En el código dentro de una lista, los trozos como [^a-z] ganan espacios en cada guardado

### Altos (100)

10. **[CORREGIDO]** Las letras griegas matemáticas (𝛼, 𝛽) dejan un archivo LaTeX que no compila
11. **[CORREGIDO]** Una fórmula escrita directamente con signos como α o ≤ no compila en LaTeX o pierde letras
12. **[CORREGIDO]** Las fórmulas de bloque con align o con una línea en blanco dentro dan un LaTeX que no compila
13. **[CORREGIDO]** El EPUB no se puede leer si un elemento de lista se creó con Intro detrás de texto con formato
14. **[CORREGIDO]** En el ODT desaparece entera una tabla que va justo detrás de una lista
15. **[CORREGIDO]** En el EPUB se intercambian o repiten imágenes si el documento ya usa nombres como image1.png
16. **[CORREGIDO]** Al exportar a DOCX, EPUB u ODT con el disco lleno se anuncia éxito y se pierde el archivo que había
17. **[CORREGIDO]** En el PDF y al imprimir, las líneas largas de código se cortan en el borde de la página
18. **[CORREGIDO]** Al imprimir solo unas páginas se imprime el documento entero
19. **[CORREGIDO]** El EPUB no es válido si el texto lleva un carácter de control
20. **[CORREGIDO]** Un encabezado que no es lo primero de un elemento de lista se sale de ella y se pega al texto siguiente
21. **[CORREGIDO]** Una línea horizontal dentro de una lista desaparece al guardar, y dentro de una cita la parte en dos
22. **[CORREGIDO]** Un bloque de código que abre un elemento de lista estropea la alineación de las tablas siguientes o cambia el código
23. **[CORREGIDO]** Un subelemento de lista vacío o que empieza en un número distinto de 1 se convierte en texto, o el de encima en encabezado, tras guardar
24. **[CORREGIDO]** Los elementos de lista cuyo contenido es otra lista se funden, desaparecen o acaban dentro del código anterior
25. **[CORREGIDO]** Un encabezado en una cita o lista absorbe la lista numerada que le sigue si no empieza en 1
26. **[CORREGIDO]** Una cita con una lista de varios párrafos se parte si antes hay código sangrado
27. **[CORREGIDO]** Un encabezado vacío se queda con el párrafo siguiente como título al guardar
28. **[CORREGIDO]** Los signos escritos como &, " o → deshacen la lista, el encabezado o la cita y cortan la negrita y los enlaces
29. **[CORREGIDO]** Un párrafo que empieza con un tabulador o cuatro espacios se convierte en código al reabrir
30. **[CORREGIDO]** Varias imágenes iguales seguidas se guardan como una sola
31. **[CORREGIDO]** Una imagen cuyo título lleva comillas se pierde al reabrir
32. **[CORREGIDO]** Una dirección con un signo escapado gana una barra al guardar y el enlace se rompe
33. **[CORREGIDO]** Una fórmula, un superíndice o un subíndice dentro de un enlace lo parte o lo elimina al guardar
34. **[CORREGIDO]** Una nota al pie definida dentro de una lista o una cita se borra al abrir
35. **[CORREGIDO]** Una fórmula de bloque vacía desaparece, y un precio delante de fórmulas $$ les quita los signos
36. **[CORREGIDO]** Una barra vertical en un enlace o imagen dentro de una tabla parte la celda al guardar
37. **[CORREGIDO]** La negrita escrita con __ que contiene código, fórmulas u otros formatos se convierte en cursiva
38. **[CORREGIDO]** Los comentarios y las definiciones de enlace sin usar se borran del archivo al guardar
39. **[CORREGIDO]** Una imagen con enlace pierde el enlace según los corchetes o enlaces que tenga delante
40. **[CORREGIDO]** Al borrar o escribir sobre una fórmula seleccionada, la fórmula reaparece al guardar y se pierde lo escrito
41. **[CORREGIDO]** Pulsar Intro dentro de una fórmula la parte y al guardar sale dos veces
42. **[CORREGIDO]** Escribir un paréntesis, un corchete o un acento grave sobre una selección borra sus fórmulas, imágenes, enlaces y formatos
43. **[CORREGIDO]** Cambiar mayúsculas, aplicar la tipografía u ordenar líneas borra fórmulas, imágenes, enlaces y formatos de la selección
44. **[CORREGIDO]** Convertir en bloque de código un texto con fórmulas o imágenes las pierde
45. **[CORREGIDO]** Aplicar código, encabezados, listas, citas o líneas horizontales dentro de una celda rompe la tabla o deja signos sueltos
46. **[CORREGIDO]** Escribir «- », «> », «1. » o «# » dentro de un bloque de código aplica formato y estropea el código
47. **[CORREGIDO]** Dar formato dentro de un bloque de código escribe signos de Markdown en el código
48. **[CORREGIDO]** Pegar varias líneas o texto con formato en un bloque de código lo parte o le añade signos de Markdown
49. **[CORREGIDO]** Pegar una dirección sobre un texto seleccionado escribe corchetes en vez de crear el enlace
50. **[CORREGIDO]** Editar un enlace con el cursor dentro inserta otro en medio en vez de cambiarlo
51. **[CORREGIDO]** Al apagar la negrita, la cursiva o el código tras escribir una palabra, la palabra pierde el formato
52. **[CORREGIDO]** Lo que se escribe en la línea de una regla horizontal se pierde al guardar
53. **[CORREGIDO]** Los snippets y «Pegar como Markdown» pierden el texto que sigue a un \<algo> y estropean fórmulas, avisos y formatos
54. **[CORREGIDO]** El código en línea pegado gana barras al guardar
55. **[CORREGIDO]** Teclear «> » dentro de una cita la quita entera y puede unir su texto con el siguiente
56. **[CORREGIDO]** Pegar una tabla o crearla desde el portapapeles dentro de una celda estropea las dos tablas al guardar
57. **[CORREGIDO]** En una tabla citada, un signo de dólar y una fórmula en la celda siguiente se unen en una sola celda
58. **[CORREGIDO]** Un acento grave escapado delante de una fórmula hace que esta se guarde estropeada
59. **[CORREGIDO]** Una tabla pegada o importada con celdas combinadas o tablas anidadas se guarda con los datos en otra columna
60. **[CORREGIDO]** Al crear una tabla desde el portapapeles, los signos de los datos se toman por formato y se pierden trozos
61. **[CORREGIDO]** Un acento grave suelto en dos celdas de la misma fila las une
62. **[EN PARTE]** Dos $$ sueltos en párrafos o código distintos se toman por una fórmula y destrozan el documento al guardar
63. **[CORREGIDO]** Una fórmula escrita o pegada como texto se guarda con barras de más y al reabrir sale rota
64. **[CORREGIDO]** El diálogo de fórmulas acepta fórmulas que luego no se pueden volver a leer
65. **[CORREGIDO]** Un borrador recién recuperado no se vuelve a guardar hasta que se teclea: otro cierre inesperado lo pierde
66. **[CORREGIDO]** Al recuperar un borrador se pierden los metadatos del principio del documento
67. **[CORREGIDO]** Los metadatos escritos en la vista de código se convierten en una raya y un encabezado al guardar
68. **[CORREGIDO]** Los Markdown en UTF-16 o con saltos de línea antiguos se abren corrompidos o en una sola línea
69. **[CORREGIDO]** Editar en la vista de código cambia todos los espacios duros del documento por espacios normales
70. **[CORREGIDO]** Se puede recuperar un borrador más viejo que el archivo sin saberlo y borrar la versión nueva
71. **[CORREGIDO]** Si el archivo vuelve a cambiar con el aviso de cambio en disco abierto, no se respeta la última respuesta
72. **[CORREGIDO]** Si otro programa escribe mientras se carga el archivo, guardar borra ese cambio sin preguntar
73. **[CORREGIDO]** Abrir un archivo en vista dividida puede dejar vacío el panel de código, y al escribir en él se sobrescribe todo
74. **[CORREGIDO]** En la vista dividida, el texto arrastrado al panel de código se pierde o hace perder lo que se escriba después
75. **[CORREGIDO]** Un documento con una imagen que apunta a un archivo sin fin agota la memoria y cierra el programa
76. **[CORREGIDO]** Al eliminar un snippet o una plantilla, lo que se escribe después sobrescribe otro distinto
77. **[CORREGIDO]** Una tarea vacía desaparece al abrir o su casilla salta a otro párrafo
78. **[CORREGIDO]** Reemplazar saltos de línea en un documento con una tabla borra la tabla y letras de otros párrafos
79. **[CORREGIDO]** El código de una página web se estropea al importarlo o pegarlo
80. **[CORREGIDO]** «Limpiar Markdown» cambia signos de las fórmulas y reescribe código y comentarios
81. **[CORREGIDO]** Los superíndices y subíndices pegados o importados se pierden al guardar: 10⁶ pasa a 106
82. **[CORREGIDO]** Al importar o pegar un texto que nombra etiquetas HTML, estas se convierten en etiquetas de verdad
83. **[CORREGIDO]** Añadir una palabra al diccionario en una pestaña borra las añadidas en otra
84. **[CORREGIDO]** Escribir va a saltos en documentos de más de 50 KB
85. **[CORREGIDO]** Abrir textos grandes, cambiar de tema o añadir una palabra al diccionario congela la ventana muchos segundos
86. **[CORREGIDO]** Un bloque de código sangrado con tabulador y pegado al texto de una lista se convierte en elementos de lista
87. **[CORREGIDO]** Dos notas al pie definidas en líneas seguidas se guardan como una sola
88. **[CORREGIDO]** Una tabla cuya línea separadora tiene menos columnas que la cabecera pierde las que sobran al abrirla
89. **[CORREGIDO]** Una insignia escrita por referencia pierde el enlace al guardar
90. **[CORREGIDO]** Un \< seguido de un enlace o una negrita se guarda como etiqueta y el texto desaparece
91. **[CORREGIDO]** Un código en línea partido en dos líneas y con signos de dólar se estropea al guardar
92. **[CORREGIDO]** El signo ~ usado como «aproximadamente» tacha el texto
93. **[CORREGIDO]** Lo que sigue a una tabla dentro de una lista numerada se guarda como bloque de código
94. **[CORREGIDO]** Una dirección o un correo dentro del texto de un enlace sustituye al enlace
95. **[CORREGIDO]** En una cita, una lista algo sangrada cambia de forma: el segundo elemento queda dentro del primero
96. **[CORREGIDO]** El EPUB sale mal formado con ciertas listas anidadas y con caracteres de control
97. **[CORREGIDO]** Pulsar Tab al principio de un elemento de lista destruye la lista tras guardar
98. **[CORREGIDO]** Pulsar Retroceso al principio del código de una lista convierte en código el resto del documento
99. **[CORREGIDO]** Copiar y pegar un bloque de código, una cita o un aviso dentro del editor los deshace
100. **[CORREGIDO]** Pulsar Intro dentro de un bloque de HTML estropea su contenido al guardar
101. **[CORREGIDO]** Poner una viñeta al párrafo que precede a un código sangrado convierte el código en texto
102. **[CORREGIDO]** Insertar una imagen o una fórmula dentro de un bloque de HTML la pierde al guardar
103. **[CORREGIDO]** Insertar un enlace sobre una selección borra sus fórmulas, imágenes y formatos
104. **[CORREGIDO]** Exportar a LaTeX puede sobrescribir sin preguntar imágenes del usuario
105. **[CORREGIDO]** Pegar una imagen con el disco lleno la da por guardada y deja un archivo vacío
106. **[CORREGIDO]** Un archivo que falla a mitad de la lectura se abre como si estuviera completo, y al guardar se pierde el resto
107. **[CORREGIDO]** Un documento con cierto dibujo SVG malicioso cuelga el programa al abrirlo
108. **[CORREGIDO]** Seguir un enlace de un documento puede ejecutar programas del equipo sin preguntar
109. **[CORREGIDO]** En el modo foco, un clic normal selecciona párrafos enteros y lo que se teclea los borra

### Medios (172)

110. **[CORREGIDO]** Al exportar a LaTeX, las fórmulas con acentos o con texto en otro alfabeto no compilan con pdflatex o cambian el motor sin necesidad
111. **[CORREGIDO]** El texto alternativo en cirílico, griego o chino de una imagen que no se encuentra impide compilar el LaTeX sin avisar
112. **[CORREGIDO]** Un párrafo que empieza por un salto de línea forzado impide compilar el LaTeX
113. **[CORREGIDO]** Los caracteres de control de una salida de terminal pegada impiden compilar el LaTeX
114. **[CORREGIDO]** En el LaTeX, las tablas anchas parten por la mitad palabras cortas de las columnas estrechas
115. **[CORREGIDO]** En el LaTeX, una imagen ancha en una tabla empuja la otra columna fuera de la página
116. **[CORREGIDO]** En el LaTeX, una imagen muy alta se corta por abajo
117. **[CORREGIDO]** En el LaTeX, los textos en árabe y hebreo salen con las palabras en orden inverso
118. **[CORREGIDO]** El aviso de que falta la herramienta de diagramas aparece dentro del documento exportado
119. **[CORREGIDO]** En el DOCX, las listas numeradas siguen la cuenta de la anterior y no respetan el número inicial
120. **[CORREGIDO]** En el ODT, una lista que empieza en otro número vuelve a empezar en 1
121. **[CORREGIDO]** En el ODT, las tareas hechas y las pendientes salen iguales, sin casilla
122. **[CORREGIDO]** En el ODT, los encabezados salen como simples párrafos en negrita
123. **[CORREGIDO]** En el ODT, las imágenes más anchas que la página se cortan por la derecha
124. **[CORREGIDO]** En el DOCX, una imagen más alta que la página se corta por abajo
125. **[CORREGIDO]** En el DOCX, una imagen con enlace pierde el enlace
126. **[CORREGIDO]** En el DOCX, las imágenes que no se encuentran desaparecen sin aviso y ninguna lleva texto alternativo
127. **[CORREGIDO]** En el DOCX, las listas, el código y las tablas de una cita salen fuera de ella, y los encabezados en citas o listas dejan de serlo
128. **[CORREGIDO]** Con un tema oscuro, el código exportado apenas se lee sobre el papel blanco
129. **[CORREGIDO]** En los archivos exportados, los enlaces a una sección no llevan a ningún sitio
130. **[CORREGIDO]** En HTML y EPUB no se incrusta una imagen cuyo nombre lleva el signo &
131. **[CORREGIDO]** Al exportar a texto plano, las imágenes salen como un signo extraño y las listas pierden números, viñetas y casillas
132. **[CORREGIDO]** Al exportar una página web, la primera letra de algunos elementos sale en azul, como un enlace
133. **[CORREGIDO]** En un elemento de lista, la sublista que sigue a un trozo de HTML deja de ser lista al guardar
134. **[CORREGIDO]** El HTML de varias líneas en una lista dentro de una cita gana dos espacios en cada guardado
135. **[CORREGIDO]** Un elemento que contiene una sublista con líneas en blanco deja de ser una lista al guardar
136. **[CORREGIDO]** Al reabrir, una viñeta vacía seguida de una lista que no empieza en 1 se convierte en texto
137. **[CORREGIDO]** El código sangrado que va detrás de una línea horizontal cambia en el segundo guardado
138. **[CORREGIDO]** El código que abre un elemento de lista pierde una línea en blanco inicial en cada guardado
139. **[CORREGIDO]** El código de una cita que parece una tabla gana un espacio al guardar
140. **[CORREGIDO]** Abrir un documento con un bloque largo de código sangrado tarda muchísimo
141. **[CORREGIDO]** El nombre del lenguaje de un bloque de código con tildes se estropea más en cada guardado
142. **[CORREGIDO]** Un \< escrito como texto se convierte en otra cosa al reabrir
143. **[CORREGIDO]** Un corchete antes de un enlace mete espacios nuevos en cada guardado en el segundo párrafo de un elemento de lista
144. **[CORREGIDO]** El título de un enlace o imagen con signos de dólar gana acentos graves al guardar
145. **[CORREGIDO]** Las fórmulas de la cabecera de una tabla se guardan en negrita sin haber tocado nada
146. **[CORREGIDO]** Un enlace sin texto desaparece al guardar
147. **[CORREGIDO]** La cursiva con _ dentro de un enlace se pierde si el enlace lleva además código o corchetes
148. **[CORREGIDO]** Los precios en dólares se toman por fórmulas y las fórmulas de detrás quedan como texto
149. **[CORREGIDO]** No se puede quitar un enlace: al vaciar la dirección queda un enlace vacío
150. **[CORREGIDO]** Lo que se escribe detrás de un enlace, y los párrafos siguientes, pasan a formar parte de él
151. **[CORREGIDO]** Al empezar una lista tecleando «5. » o «2024. », el número se cambia por 1
152. **[CORREGIDO]** El botón de tareas sobre varios bloques copia a todos el formato del último
153. **[CORREGIDO]** Sangrar o convertir varias líneas de lista a la vez deja todas al mismo nivel
154. **[CORREGIDO]** Aplicar una lista o una cita a una línea de código la saca del bloque y lo parte
155. **[CORREGIDO]** Poner o quitar un encabezado borra la negrita que tenía el texto
156. **[CORREGIDO]** Pulsar Intro, Retroceso o Supr en un encabezado hace que el título deje de serlo y se guarde en negrita
157. **[CORREGIDO]** Subir o bajar de nivel varios encabezados les pone a todos el mismo, y también a los párrafos
158. **[CORREGIDO]** Hacer clic a la derecha de una línea que acaba en nota o fórmula salta a la nota o abre el diálogo
159. **[CORREGIDO]** En la vista de código, Intro al principio de un elemento de lista repite la viñeta
160. **[CORREGIDO]** Insertar una fila junto a la cabecera borra la alineación de todas las columnas
161. **[CORREGIDO]** Cambiar mayúsculas u ordenar líneas con varias celdas elegidas junta todo el texto en una sola
162. **[EN PARTE]** Al crear una tabla desde el portapapeles se parten los campos entre comillas con comas o saltos
163. **[CORREGIDO]** Ordenar una tabla por una columna coloca mal los decimales con coma, los millares, los importes y las fechas
164. **[CORREGIDO]** Las fórmulas que no dibujan nada desaparecen del archivo al guardar
165. **[CORREGIDO]** Una fórmula de varias líneas dentro de una cita muestra y exporta los signos > de la cita
166. **[CORREGIDO]** Muchas órdenes corrientes de fórmulas escritas sin llaves se ven tal cual en vez de dibujarse
167. **[CORREGIDO]** Las matrices con columnas indicadas (array) pintan esa indicación dentro de la primera celda
168. **[CORREGIDO]** La norma y las matrices de doble barra se dibujan con una sola barra
169. **[CORREGIDO]** Las fórmulas que siguen al cierre de una fórmula de varias líneas se quedan como texto
170. **[CORREGIDO]** Un documento que empieza por una raya «---» esconde todo hasta la siguiente raya
171. **[CORREGIDO]** Un archivo binario o en UTF-16 sin marca se abre como Markdown sin avisar y se destroza al guardar
172. **[CORREGIDO]** Guardar un Markdown creado en Windows cambia sus finales de línea sin avisar
173. **[CORREGIDO]** Tras guardar un documento en otra carpeta, sus imágenes se siguen buscando en el sitio anterior
174. **[CORREGIDO]** Guardar con un punto en el nombre («Informe v1.5») no añade .md y convierte el documento en texto plano
175. **[CORREGIDO]** Al cambiar de idioma, lo que se descartó se ofrece para recuperar en el siguiente arranque
176. **[CORREGIDO]** Si otro programa borra un archivo abierto, al cerrarlo se pierde la única copia sin preguntar
177. **[CORREGIDO]** Al pasar una pestaña a otra ventana tras «Descartar», se vuelve a preguntar si guardar
178. **[CORREGIDO]** En los bloques de código, un // o # dentro de un texto entre comillas se pinta como comentario
179. **[CORREGIDO]** El esquema de un YAML omite claves con llaves, corchetes o muy largas y descoloca lo que contienen
180. **[CORREGIDO]** En CSS, Intro tras una regla que empieza por # no sangra ni baja la llave de cierre
181. **[CORREGIDO]** En YAML, Intro tras «- |» añade otro elemento en vez de entrar en el texto
182. **[CORREGIDO]** Compactar o dar formato a un XML quita espacios del texto si hay un comentario entre dos elementos
183. **[CORREGIDO]** Un apóstrofo en un comentario al principio de un XML descuadra el color de todo el documento
184. **[CORREGIDO]** Los atajos de símbolos como :pi: se sustituyen también dentro del código
185. **[CORREGIDO]** Al abrir un documento por primera vez el cursor está al final y lo tecleado se añade allí
186. **[CORREGIDO]** «Ir a encabezado» no funciona en la vista de código y enseña una lista desfasada
187. **[CORREGIDO]** Lo escrito en la vista de código no marca la pestaña como modificada, y la marca del título desaparece al volver a ella
188. **[CORREGIDO]** Abrir un archivo reemplaza un documento sin título escrito en la vista de código en vez de usar otra pestaña
189. **[CORREGIDO]** En la vista dividida, las órdenes lanzadas desde la paleta o la barra de búsqueda actúan en el panel equivocado
190. **[CORREGIDO]** Al cerrarse una pestaña que no se está viendo, el programa salta a otro documento
191. **[CORREGIDO]** Con otra carpeta temporal, una segunda ejecución no ve la ventana abierta y ofrece borrar sus borradores
192. **[CORREGIDO]** Un archivo que se abre desde fuera mientras la ventana se está cerrando se pierde sin aviso
193. **[CORREGIDO]** El programa puede fallar si una pestaña pasa a otra ventana con su menú abierto
194. **[CORREGIDO]** En el modo sin distracciones con la búsqueda abierta, Esc no hace nada
195. **[EN PARTE]** Algunos dibujos SVG pequeños congelan la ventana al mostrarlos
196. **[CORREGIDO]** Al editar en el panel de código, la vista visual pierde la posición y el cursor acaba al final
197. **[CORREGIDO]** El índice insertado se corta o se deshace si algún título lleva \<algo> o empieza por un número
198. **[CORREGIDO]** En la búsqueda con expresiones regulares, las letras con tilde y la ñ no cuentan como letras
199. **[CORREGIDO]** «Palabra completa» no encuentra términos como C++ o C#
200. **[CORREGIDO]** El recuento de palabras de una selección con una tabla cuenta toda la tabla como una sola
201. **[CORREGIDO]** «Reemplazar todo» con miles de coincidencias deja el programa bloqueado
202. **[CORREGIDO]** Al importar una página web con codificación antigua, todas las tildes salen como signos rotos
203. **[CORREGIDO]** Al importar con Pandoc desde una carpeta con espacios se pierden todas las imágenes
204. **[CORREGIDO]** Al importar con Pandoc se convierten etiquetas que formaban parte de un ejemplo de código
205. **[CORREGIDO]** Una tabla de Word con una imagen y varios párrafos en una celda se importa como HTML a la vista
206. **[CORREGIDO]** Al importar tablas complejas, el texto de las celdas se toma por formato y los datos se descolocan
207. **[CORREGIDO]** Al importar un EPUB o una página web se pierden las imágenes sin avisar
208. **[CORREGIDO]** Las celdas copiadas de una hoja de cálculo se pegan como una foto en vez de como tabla
209. **[CORREGIDO]** Insertar una imagen cuyo nombre lleva #, ? o % deja una imagen que no se ve
210. **[CORREGIDO]** El segundo párrafo de una cita importada o pegada de una web sale fuera de la cita
211. **[CORREGIDO]** Copiar y pegar un trozo con un diagrama deja en el archivo una imagen que no existe
212. **[CORREGIDO]** Cerrar la pestaña mientras se dibuja un diagrama Mermaid deja un navegador abierto en segundo plano
213. **[CORREGIDO]** Abrir un documento con muchos diagramas lanza todos los dibujos a la vez y satura el equipo
214. **[CORREGIDO]** Abrir un documento ajeno con diagramas puede conectar a internet y leer archivos del equipo
215. **[CORREGIDO]** El primer Ctrl+Z tras editar un diagrama no deshace nada
216. **[CORREGIDO]** La imagen de un diagrama reaparece aunque se haya desactivado la previsualización
217. **[CORREGIDO]** Dos citas seguidas con un diagrama cada una se dibujan como uno solo
218. **[CORREGIDO]** El aviso de que falta el diccionario se repite en cada pestaña
219. **[CORREGIDO]** Al descargar el diccionario británico o el portugués de Portugal se instala el americano o el brasileño
220. **[CORREGIDO]** Una descarga de diccionario que falla deja uno roto que se usa después
221. **[CORREGIDO]** Los textos con las tildes separadas de la letra salen subrayados casi enteros como faltas
222. **[CORREGIDO]** En algunos escritorios Linux, Ctrl+H y Ctrl+Y no hacen nada aunque el manual los anuncia
223. **[CORREGIDO]** El atajo de superíndice no funciona en los teclados habituales
224. **[CORREGIDO]** En rumano y portugués de Portugal, los botones de los diálogos salen en inglés
225. **[CORREGIDO]** En Windows y macOS, los botones de los diálogos salen en inglés en todos los idiomas *(sin reproducir)*
226. **[CORREGIDO]** En italiano y neerlandés, el botón que borra los borradores dice «Ignorar»
227. **[CORREGIDO]** Abrir o guardar un párrafo larguísimo con mucho formato tarda varios segundos
228. **[CORREGIDO]** La segunda línea de un párrafo muy sangrada que empieza por > o ``` se convierte en código
229. **[CORREGIDO]** En algunos bloques de código, el tabulador se cambia por cuatro espacios al guardar
230. **[CORREGIDO]** Algunos signos escritos con su nombre en HTML se ven y se guardan como texto
231. **[CORREGIDO]** Las direcciones sueltas con ;, [ o & se cortan o ganan una barra al guardar
232. **[CORREGIDO]** Pulsar Mayús+Intro en el código de una cita o lista lo parte o deja un carácter invisible en el archivo
233. **[CORREGIDO]** Un encabezado aplicado al segundo párrafo de un elemento de lista se guarda como texto con almohadillas
234. **[CORREGIDO]** Un encabezado con casilla de tarea se guarda con las almohadillas como texto
235. **[CORREGIDO]** Unir texto a un bloque de código mete en él signos o espacios que no se ven
236. **[CORREGIDO]** En la vista dividida, los atajos de formato pulsados en el código cambian el otro panel y se llevan el cursor allí
237. **[CORREGIDO]** En la vista dividida, los cambios hechos con la barra de tabla o el lenguaje se pierden al seguir escribiendo en el código
238. **[CORREGIDO]** En la vista dividida, el panel de código se reescribe solo al cambiar de tema o de interlineado y pierde texto
239. **[CORREGIDO]** En la vista dividida, escribir en un panel impide deshacer lo hecho en el otro
240. **[CORREGIDO]** En la vista de código, al teclear ``` y el lenguaje sobra un acento grave y el bloque no vale
241. **[CORREGIDO]** Deshacer una orden de línea en la vista de código lleva el cursor al final del documento
242. **[CORREGIDO]** Copiar un encabezado entero y pegarlo lo convierte en un párrafo en negrita
243. **[CORREGIDO]** El título de un enlace se pierde al copiarlo o arrastrarlo dentro del editor
244. **[CORREGIDO]** «Copiar como Markdown» estropea el primer bloque de la selección
245. **[CORREGIDO]** «Copiar como HTML» copia siempre el documento entero aunque haya una selección
246. **[CORREGIDO]** En la vista de código, copiar como Markdown o imprimir la selección no usa lo que está seleccionado
247. **[CORREGIDO]** Las imágenes copiadas se pegan como un carácter extraño en la vista de código o en otro programa
248. **[CORREGIDO]** Insertar o pegar una imagen con ciertos signos en el texto alternativo la repite varias veces o no la inserta bien
249. **[CORREGIDO]** El texto pegado de una web conserva sus colores y tamaño, y puede quedar ilegible
250. **[CORREGIDO]** Al pegar varios párrafos en una cita o una lista solo entra el primero
251. **[CORREGIDO]** Soltar en el editor un enlace o una imagen del navegador no hace nada
252. **[CORREGIDO]** Insertar el índice en medio de un párrafo lo pega al texto, y sobre un encabezado lo destruye
253. **[CORREGIDO]** Un acento grave en el lenguaje de un bloque de código hace que este se trague el resto del documento
254. **[CORREGIDO]** Aceptar el diálogo de snippets o plantillas borra lo guardado desde otra ventana
255. **[CORREGIDO]** Insertar una imagen con los datos en la propia dirección la estropea
256. **[CORREGIDO]** Al volver de la vista de código, quedan activos botones que no corresponden
257. **[CORREGIDO]** Exportar una página web a HTML propone el mismo archivo y puede sustituir el original
258. **[CORREGIDO]** Si falla la exportación a PDF, se destruye el PDF que ya había
259. **[CORREGIDO]** Si el autoguardado falla, no se avisa ni se vuelve a intentar
260. **[CORREGIDO]** Una página web antigua convertida puede verse con las tildes rotas en el navegador
261. **[CORREGIDO]** Guardar una página web cambia el texto del usuario que mencione «charset=»
262. **[CORREGIDO]** Las páginas en griego, turco, ruso o japonés con codificación antigua se abren ilegibles
263. **[CORREGIDO]** Si una imagen no se puede escribir al exportar a LaTeX, se anuncia éxito y falta la imagen
264. **[CORREGIDO]** Exportar un documento ajeno puede incluir un archivo privado disfrazado de imagen
265. **[CORREGIDO]** Importar un documento ajeno con Pandoc puede conectar a internet e incluir archivos privados
266. **[CORREGIDO]** Importar dos documentos con el mismo nombre cambia las imágenes del primero
267. **[CORREGIDO]** En Windows, abrir un Markdown con una imagen en una ruta de red conecta con ese servidor sin preguntar
268. **[CORREGIDO]** Los enlaces a un encabezado con emoji no lo encuentran
269. **[CORREGIDO]** «Volver» lleva al final del documento si entretanto se ha editado en el panel de código
270. **[CORREGIDO]** Con un tema oscuro, la vista previa de impresión muestra el texto casi blanco sobre blanco
271. **[CORREGIDO]** Las tablas no tienen ningún borde, ni en pantalla ni en el papel
272. **[CORREGIDO]** Con los números de página desactivados, el PDF los sigue llevando y corta las imágenes anchas
273. **[CORREGIDO]** En el modo foco, la línea no se centra al escribir al final del documento
274. **[CORREGIDO]** En el modo foco se atenúa también la celda de la tabla en la que se escribe
275. **[CORREGIDO]** Los iconos de la barra de tabla no cambian con el tema y quedan negros sobre negro
276. **[CORREGIDO]** En el PDF y al imprimir, las citas pierden la sangría y los párrafos su separación
277. **[CORREGIDO]** Al imprimir o exportar una selección, el código sale sin colores
278. **[CORREGIDO]** Al imprimir o exportar una selección, las listas cambian de número y el primer bloque pierde su formato
279. **[CORREGIDO]** Las imágenes anchas dentro de listas, citas o tablas se cortan y tapan la celda de al lado
280. **[CORREGIDO]** En el PDF y al imprimir, una imagen más alta que la página se trocea en varias hojas
281. **[CORREGIDO]** En el manual, el código no crece con el zoom y los enlaces conservan el color del tema anterior

### Bajos (124)

282. **[CORREGIDO]** El símbolo ℹ️ y los números en tecla obligan a compilar con xelatex un documento corriente
283. **[CORREGIDO]** En el LaTeX en español, el signo % del código en línea pierde o gana espacios
284. **[EN PARTE]** En el LaTeX, el texto de las celdas se solapa en las tablas con muchas columnas
285. **[CORREGIDO]** En el DOCX, el segundo párrafo y el código de un elemento de lista salen sin sangría
286. **[CORREGIDO]** En el DOCX, el código sale sin colores
287. **[CORREGIDO]** En el EPUB, las líneas de los bloques de código salen demasiado separadas
288. **[CORREGIDO]** El título y el idioma se leen mal de unos metadatos corrientes al principio del documento
289. **[CORREGIDO]** En el EPUB hay identificadores repetidos y el índice salta a otro sitio si el documento tiene anclas como «sec1»
290. **[CORREGIDO]** Una página web exportada a HTML lleva dos títulos
291. **[CORREGIDO]** Un bloque de código que empieza por líneas en blanco las pierde al abrir, o desaparece si no tiene más
292. **[CORREGIDO]** Dos saltos de línea forzados seguidos parten el párrafo en dos
293. **[CORREGIDO]** El título de un enlace partido en dos líneas junta las dos palabras
294. **[CORREGIDO]** Al guardar se añade una barra a un signo que va detrás de código o de un enlace al principio del párrafo
295. **[CORREGIDO]** Deshacer un formato aplicado a una selección exige pulsar Ctrl+Z dos veces
296. **[CORREGIDO]** Deshacer la inserción de una tabla o un aviso exige pulsar Ctrl+Z dos veces
297. **[CORREGIDO]** Pulsar viñetas sobre una lista de tareas quita la lista en vez de dejarla con viñetas
298. **[CORREGIDO]** Citar un elemento de en medio de una lista añade una línea vacía a la cita
299. **[CORREGIDO]** Capitalizar pone mayúsculas tras un apóstrofo, una cifra o una tilde separada
300. **[CORREGIDO]** Ordenar una tabla por una columna de fórmulas en dos alturas no hace nada
301. **[CORREGIDO]** La negrita de parte de una celda de cabecera se pierde al abrir y guardar
302. **[CORREGIDO]** Una raíz sin llaves seguida de un emoji o una letra especial muestra un carácter roto
303. **[CORREGIDO]** Un salto de línea en una fórmula de dos alturas pinta una barra invertida
304. **[CORREGIDO]** El índice de una raíz se sale por arriba e invade la línea anterior
305. **[CORREGIDO]** La negrita aplicada a una fórmula, o la que llevaba al copiarla, se pierde
306. **[CORREGIDO]** Teclear «- », «# » o «> » delante de una fórmula no crea la lista, el encabezado o la cita
307. **[CORREGIDO]** Una línea con muchos signos de dólar y código en línea deja el programa parado varios segundos
308. **[CORREGIDO]** Abrir una tubería con nombre deja el programa bloqueado para siempre
309. **[CORREGIDO]** Tras elegir «Conservar los míos» y deshacer, el documento sale como guardado aunque el disco tenga otra cosa
310. **[CORREGIDO]** Todo Markdown guardado acaba con una línea en blanco de más
311. **[CORREGIDO]** No se puede guardar un archivo con permiso de escritura si su carpeta no lo tiene
312. **[CORREGIDO]** Guardar separa los archivos unidos por un enlace duro y el otro se queda con la versión vieja
313. **[CORREGIDO]** En XHTML, tras un script vacío el resto del documento se queda sin colores
314. **[CORREGIDO]** En XML no se colorean los elementos cuyo nombre empieza por guion bajo
315. **[CORREGIDO]** El esquema de un INI omite claves con corchetes o las que siguen a un valor con un corchete sin cerrar
316. **[CORREGIDO]** En un INI, el nombre de la sección incluye el comentario que lleva detrás
317. **[CORREGIDO]** En TOML, la última fila de una lista de varias líneas se colorea como si fuera una sección
318. **[CORREGIDO]** El esquema de un archivo de datos puede cortar un emoji y mostrar un carácter roto
319. **[CORREGIDO]** Un XML 1.1 correcto se marca como erróneo y no se le puede dar formato
320. **[CORREGIDO]** En JSON, cualquier carácter de control se anuncia como si fuera un tabulador
321. **[CORREGIDO]** Una línea muy larga de CSS tarda muchísimo en colorearse
322. **[CORREGIDO]** En los bloques de código, los textos entre comillas muy largos se quedan sin color
323. **[CORREGIDO]** Dar formato a un XML que contiene XHTML con prefijo mete espacios visibles entre las palabras
324. **[CORREGIDO]** Cambiar de idioma en el modo sin distracciones deja oculta la barra de formato para siempre
325. **[CORREGIDO]** Al cerrar una pestaña no se recuerda la posición del cursor
326. **[CORREGIDO]** El interlineado elegido no se aplica al documento vacío inicial
327. **[CORREGIDO]** Tras cambiar el interlineado, Ctrl+Z deshace el interlineado en vez de lo escrito
328. **[CORREGIDO]** Al cambiar de idioma queda activa la última pestaña y no la que se estaba viendo
329. **[CORREGIDO]** Al soltar varios archivos sobre la ventana solo se abre el primero
330. **[CORREGIDO]** «Revertir a lo guardado» no siempre aparece en la paleta de órdenes aunque haya cambios
331. **[CORREGIDO]** El indicador de línea y columna sale vacío al arrancar
332. **[CORREGIDO]** Lanzar el programa dos veces seguidas abre dos ventanas vacías y borra la sesión guardada
333. **[CORREGIDO]** Si la última ventana está bloqueada, los archivos que se abren desde fuera no se abren en ninguna
334. **[CORREGIDO]** Si se cancela el cierre automático tras pasar una pestaña, esa ventana ya no guarda la sesión
335. **[CORREGIDO]** Un archivo que deja de poder leerse provoca avisos falsos y repetidos de cambio en disco
336. **[CORREGIDO]** A veces una ventana no detecta que ya hay otra abierta si las dos arrancan o se cierran a la vez
337. **[CORREGIDO]** Un archivo abierto a través de un enlace simbólico se duplica en otra pestaña
338. **[CORREGIDO]** Al abrir de golpe miles de archivos con el programa ya en marcha, no se abre ninguno
339. **[CORREGIDO]** Al cambiar de tema, las tablas conservan el color de borde del tema anterior
340. **[CORREGIDO]** Una página web con miles de etiquetas sin cerrar bloquea la ventana muchos segundos
341. **[CORREGIDO]** Salir del modo sin distracciones vuelve a mostrar la barra de formato aunque estuviera oculta
342. **[CORREGIDO]** Un SVG con medidas menores que uno no se dibuja
343. **[CORREGIDO]** Buscar un texto seleccionado que contiene un espacio duro no da coincidencias
344. **[CORREGIDO]** Al reemplazar con expresiones regulares, los grupos ($1) se escriben tal cual
345. **[CORREGIDO]** Tras mover una sección en el esquema, el cursor salta al final del documento
346. **[CORREGIDO]** Un encabezado que solo tiene una fórmula o una imagen sale en blanco en el esquema
347. **[CORREGIDO]** Plegar una sección en el esquema pliega también las que se llaman igual
348. **[CORREGIDO]** Aceptar el diálogo con un snippet o una plantilla sin nombre lo borra sin avisar
349. **[CORREGIDO]** El signo & de los nombres no se ve en las pestañas ni en los menús
350. **[CORREGIDO]** «Limpiar Markdown» junta listas distintas y convierte en código, o al revés, lo que sigue a algunas viñetas
351. **[CORREGIDO]** Pegar una página con muchas tablas anidadas congela la ventana
352. **[CORREGIDO]** La tipografía inteligente pone comillas de cierre donde toca abrir tras ¡, ¿ o una raya
353. **[CORREGIDO]** Se avisa de un error en un diagrama que ya está corregido
354. **[CORREGIDO]** La memoria crece sin límite mientras se edita un diagrama
355. **[CORREGIDO]** La descarga del diccionario puede quedarse esperando para siempre
356. **[CORREGIDO]** Una palabra con una parte en negrita se subraya como falta y no ofrece sugerencias
357. **[CORREGIDO]** El corrector subraya como faltas las etiquetas, los avisos, los atajos de símbolos y los ordinales
358. **[CORREGIDO]** El manual nombra menús y órdenes que en el programa se llaman de otra manera
359. **[CORREGIDO]** El paquete de macOS lleva los diccionarios sin sus licencias *(sin reproducir)*
360. **[CORREGIDO]** El guion de compilación falla en macOS si se ejecuta sin opciones *(sin reproducir)*
361. **[CORREGIDO]** La prueba de traducciones da por bueno un fallo de la herramienta y no comprueba nada
362. **[CORREGIDO]** En el menú Archivo, y en la barra de menús en francés, hay letras de acceso repetidas
363. **[CORREGIDO]** El manual dice que F10 abre la barra de menús, y en Linux no lo hace
364. **[CORREGIDO]** El manual sigue diciendo que la barra de tabla flota sobre la tabla
365. **[CORREGIDO]** Al instalar en una carpeta con espacios, el lanzador no funciona
366. **[CORREGIDO]** El programa instalado con el guion de instalación va más lento porque se compila sin optimizar
367. **[CORREGIDO]** El wiki dice que se instala la versión de tamaño mínimo, y solo ocurre con una opción
368. **[CORREGIDO]** Las pruebas de los paquetes publicados no detectan que falte una pieza de Qt
369. **[CORREGIDO]** En Flatpak con Wayland, la ventana saldría sin su icono ni su lanzador *(sin reproducir)*
370. **[CORREGIDO]** Exportar a LaTeX un documento con miles de enlaces internos tarda demasiado
371. **[CORREGIDO]** Un enlace con negrita y cursiva a la vez pierde una de las dos al guardar
372. **[CORREGIDO]** Una línea muy larga de guiones gana barras en cada guardado
373. **[CORREGIDO]** Pulsar Intro al principio de una tarea hecha la deja como pendiente
374. **[CORREGIDO]** Aumentar la sangría del primer elemento, o dos veces seguidas, muestra un nivel que no se guarda
375. **[CORREGIDO]** Cuando el archivo se recarga por un cambio en disco, la vista salta a otro sitio
376. **[CORREGIDO]** «Copiar como Markdown» de parte de una lista cambia su numeración o sus niveles
377. **[CORREGIDO]** Pegar una lista en un elemento recién abierto deja una viñeta vacía delante
378. **[CORREGIDO]** Un bloque de HTML copiado y pegado gana dos espacios al final de cada línea
379. **[CORREGIDO]** Pegar una imagen en la vista de código no hace nada y no avisa
380. **[CORREGIDO]** Una pestaña que no se está viendo cambia el estado de los botones de la activa
381. **[CORREGIDO]** En Preferencias, tras marcar y desmarcar «Seguir el sistema», la lista muestra un tema que no es el activo
382. **[CORREGIDO]** Cancelar el diálogo de enlace deja su botón marcado
383. **[CORREGIDO]** Con interlineado amplio, lo que se inserta sale con interlineado sencillo
384. **[CORREGIDO]** Un ajuste cambiado en otra ventana se aplica solo a las pestañas nuevas
385. **[CORREGIDO]** La paleta de órdenes no encuentra nada si se escribe sin tildes
386. **[CORREGIDO]** Un comentario al principio de una página web convertida impide corregir la codificación que declara
387. **[CORREGIDO]** Un archivo con un nombre muy largo se abre pero no se puede guardar, y el aviso da una causa falsa
388. **[CORREGIDO]** Un archivo antiguo recién convertido se trata como si el usuario lo hubiera modificado
389. **[CORREGIDO]** La muestra del diálogo de conversión sale vacía si el texto no lleva tildes
390. **[CORREGIDO]** Guardar encima de un archivo abierto en otra pestaña no avisa y deja dos pestañas del mismo archivo
391. **[CORREGIDO]** Al convertir un LaTeX antiguo a UTF-8, sus tildes salen mal al compilarlo
392. **[CORREGIDO]** En la vista de código, muchos enlaces a encabezados no llevan a ningún sitio
393. **[CORREGIDO]** En la vista de código no se pueden seguir los enlaces por referencia y algunas direcciones se abren mal
394. **[CORREGIDO]** Un enlace a un archivo que no existe no hace nada ni avisa
395. **[CORREGIDO]** Los enlaces a muchas anclas escritas en HTML no encuentran su destino
396. **[CORREGIDO]** Al exportar puede incrustarse otra imagen con el mismo nombre que no es la del documento
397. **[CORREGIDO]** Importar un EPUB pequeño que se descomprime en gigas cierra el programa y se pierde lo no guardado
398. **[CORREGIDO]** En el modo foco, al cambiar el zoom o la ventana la línea activa sale del centro o de la vista
399. **[CORREGIDO]** El título de los avisos se lee mal por falta de contraste en todos los temas
400. **[CORREGIDO]** Varios colores del código tienen poco contraste con su fondo en algunos temas
401. **[CORREGIDO]** El resaltado no se ve si dentro hay negrita, cursiva o código
402. **[CORREGIDO]** El resaltado desaparece en el PDF y al imprimir, y quedan los signos ==
403. **[CORREGIDO]** El texto del PDF empieza demasiado cerca del borde del papel con los ajustes de fábrica
404. **[CORREGIDO]** La primera celda de la cabecera de una tabla no sale en negrita si va detrás de un bloque de código
405. **[CORREGIDO]** En una lista dentro de una cita, la barra lateral se pinta encima de la viñeta

## Detalle

### 1. [CORREGIDO] Una fórmula de bloque escrita en varias líneas se duplica cada vez que se guarda

**Gravedad:** critica · **Dónde:** `src/math/mathblocks.cpp:447`, `src/math/mathblocks.cpp:491`

**Caso.** Abrir un .md con «$$\na=b\n+c\n$$» (contenido en dos o más líneas, sin fracciones ni nada que fuerce el objeto 2D) y guardarlo. Obtenido: la fórmula aparece dos veces; al reabrir y guardar, cuatro. Esperado: una. También ocurre con una sola línea de contenido dentro de una lista o de una cita («- x\n\n  $$\n  a+b\n  $$»).

**Comprobación.** Reproducido por la vía real (DocumentIo::load + write). «Hola / $$ / a=b / +c / $$ / Fin» se guarda con 2 copias; al reabrir y guardar, 4. Igual con una sola línea de contenido en lista («- x\n\n  $$\n  a+b\n  $$») y en cita («> $$\n> a+b\n> $$»). Causa: applyReplacements inserta con insertText los runs con '\n', que abren bloques nuevos (6 bloques en vez de 3 en el caso mínimo); forEachMathGroup llama a flush() al final de cada bloque y exige gEnd == fs, así que da un grupo, y una copia de la fórmula, por bloque. Con el contenido en una sola línea fuera de lista o cita, o con fórmula 2D (\frac, aligned), no pasa. LaTeX: el cuerpo lleva dos `$$…$$` y el PDF enseña la fórmula dos veces, porque lastMath es local a inlineLatex. El fallo está también en HEAD: no es del cambio sin confirmar. Corrupción del archivo en uso normal, y crece con cada guardado; no está en ERRORES-DETECTADOS.md. Precisión: para arreglarlo no basta con quitar el flush() de fin de bloque, hay que cambiar también la condición gEnd == fs (entre bloques hay un separador). Aparte: en una cita, el TeX conserva los «> » de las líneas interiores, y en LaTeX salen como signos «>» dentro de la fórmula.

**Arreglo propuesto.** Al insertar los runs, cambiar los saltos de línea por espacios (o U+2028), porque el TeX original ya va en MathTexProperty; o que forEachMathGroup una bloques contiguos con el mismo MathIdProperty, y toLatex conserve lastMath entre bloques.

**También visto como:** Una fórmula $$ de varias líneas sin fracción ni otro elemento 2D se duplica en cada guardado (2, 4, 8 copias); Una fórmula de bloque de varias líneas se duplica cada vez que se abre y se guarda; Un bloque $$ de varias líneas sin fracciones ni matrices se duplica cada vez que se guarda (crece exponencialmente); Una fórmula $$ de varias líneas de texto se duplica en cada guardado, y crece de forma exponencial.

### 2. [CORREGIDO] Junto a una fórmula se pierde lo que se escribe tras Intro (la primera letra) y lo que se pega o inserta, y la fórmula puede duplicarse

**Gravedad:** critica · **Dónde:** `src/app/mainwindow.cpp:457`, `src/editor/focuseditor.cpp:217`, `src/math/formulacontroller.cpp:248`

**Caso.** Con `a $x^2$` (o un `$$\frac{a}{b}$$` en su línea), Fin, Intro y teclear `hola`. En pantalla se ve `hola`. Se guarda `a $x^2$` y debajo `$x^2$ola`: la h desaparece y sale una fórmula que nadie puso. En una lista pasa igual (`- $x^2$ola`).

**Comprobación.** Reproducido con teclas reales sobre el editor y Guardar. `a $x^2$`, Fin, Intro, `hola` guarda `a $x^2$` y debajo `$x^2$ola`. Igual con `$$\frac{a}{b}$$` (`$$\frac{a}{b}$$ola`) y en lista (`- $x^2$ola`). En pantalla se ve bien, así que la pérdida es silenciosa. Causa: el bloque nuevo hereda el formato con IsMath/MathTex. handleMathKeyPress ya no ve una fórmula contigua, devuelve false y la primera letra entra con ese formato; al guardar se toma por otro grupo. Control: si hay texto normal tras la fórmula, no ocurre. No anotado como conocido.

**Arreglo propuesto.** Tratar Intro en el borde de una fórmula: insertar el bloque con QTextCharFormat limpio y dejar limpio el formato actual. Como red de seguridad, limpiar currentCharFormat/blockCharFormat si llevan IsMathProperty y el cursor no está en una fórmula.

**También visto como:** Intro detrás de una fórmula: se pierde la primera letra tecleada y la fórmula se duplica al guardar; Lo pegado, la fecha, una nota al pie o una letra con tilde muerta junto a una fórmula no se guardan; Texto pegado (o la fecha insertada) justo detrás de una fórmula se ve en pantalla pero no se guarda; Lo que se inserta junto a una fórmula sin pasar por el teclado (pegar, letras con tilde muerta/IME, símbolo, fecha, nota al pie, tabulador) no se guarda; Un símbolo, una fecha o un texto pegado como texto plano justo detrás de una fórmula se ve en pantalla pero no se guarda.

### 3. [CORREGIDO] Pulsar Intro o pegar varias líneas en una celda descoloca la fila y se pierde la última columna al reabrir

**Gravedad:** critica · **Dónde:** `src/markdown/tableedit.cpp:458`, `src/markdown/tableedit.cpp:508`, `src/markdown/tableedit.cpp:551`

**Caso.** Tabla `| a | b |` / `| c | d |`: cursor tras `c`, Intro y `x`. Se guarda `|c  |x|d|`, una fila con tres celdas; al reabrir, `x` está en la columna de `d` y `d` ha desaparecido. Basta con Intro sin escribir nada: `|c ||d|`. En la cabecera, `b` se pierde. Pegar en la celda un texto de dos líneas o insertar en ella una admonición hace lo mismo.

**Comprobación.** Reproducido con teclado real. Intro + `x` tras `c` guarda `|c  |x|d|`, y al reabrir la fila es `c | x`, sin `d`. Con Intro solo queda `|c ||d|` y también desaparece `d`. En la cabecera desaparece `b`; en la última celda se pierde lo escrito en la segunda línea; pegar `uno\ndos` hace lo mismo. Causa: el escritor de Qt abre una columna por cada bloque de la celda, y markCellEnds/padCells solo marcan el final de la celda. Precisiones: tras el primer guardado el texto sobrante sigue en el .md como celda de más, que GFM ignora; se pierde del todo al reabrir y volver a guardar. Mayús+Intro en una celda no rompe nada (`|c x|d|`). La admonición en celda no la he probado.

**Arreglo propuesto.** En el clon que se serializa, unir los bloques de cada celda en uno con un espacio (o `<br>`) antes de toMarkdown. En el editor, que Intro en una celda pase a la de abajo o inserte U+2028, y que el pegado una las líneas.

**También visto como:** Intro (o pegar texto de varias líneas) en una celda: al guardar, la fila gana una celda y al reabrir se pierde la última columna; Intro o pegar varias líneas dentro de una celda: al guardar se crea una columna de más y al reabrir se pierde el contenido de la derecha.

### 4. [CORREGIDO] Las pestañas abiertas después de arrancar no se autoguardan: un cierre inesperado pierde su trabajo

**Gravedad:** critica · **Dónde:** `src/app/mainwindow.cpp:690`

**Caso.** Arrancar con a.md, abrir b.md en otra pestaña y crear un documento nuevo con Ctrl+N (o importar, usar una plantilla o recibir un archivo del explorador). Escribir en los tres y esperar más de 5 s. Obtenido: solo hay borrador de la primera pestaña. Esperado: un borrador por cada documento con cambios, como promete el manual («Recuperación automática»).

**Comprobación.** Sonda propia con MainWindow real (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-archivos-0/p.cpp): startSession(a.md), openPathInTab(b.md), Ctrl+N, tecleo simulado en las tres pestañas. Las 3 quedan modificadas y, tras 6,5 s, solo hay un borrador, el de a.md. Causa: m_autosaveTimer solo se arranca en startAutosave(), llamado únicamente desde startSession y relaunchSession para las pestañas que existen entonces; addTab() no lo hace. Afecta a toda pestaña creada después (nuevo, plantilla, abrir, importar, archivo recibido del explorador). Matiz: la pestaña inicial sí se guarda, también si se reutiliza para abrir un archivo. Contradice el manual («Recuperación automática») y CLAUDE.md («un cierre anómalo conserva TODOS los documentos con cambios»). Solo se pierde con un cierre anómalo, pero la función está rota en el uso normal con pestañas. No figura en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Arrancar el autoguardado en addTab() cuando la sesión ya haya empezado (un indicador que ponen startSession y relaunchSession). Otra opción es que markDirty() arranque el temporizador si está parado.

**También visto como:** Las pestañas abiertas después de arrancar no tienen autoguardado: un cierre anómalo pierde sus cambios.

### 5. [CORREGIDO] Una tabla justo detrás de un diagrama desaparece al guardar

**Gravedad:** critica · **Dónde:** `src/diagram/diagramdoc.cpp:31`

**Caso.** Archivo con un bloque ```plantuml o ```mermaid seguido (tras la línea en blanco normal) de una tabla. Basta abrirlo, cambiar una palabra en otro sitio y guardar: la tabla entera falta en el disco. Pasa también si la herramienta no está instalada, porque el marcador de texto es el mismo tipo de bloque. Además, el documento queda «modificado» nada más abrirlo, y al editar el código del diagrama la tabla se borra también de la pantalla. Esperado: la tabla se conserva, como ocurre con la vista previa apagada.

**Comprobación.** Sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-corrector-diagramas-0/v.cpp) con MainWindow, openPathInTab, teclas y FileController::save. Caso mínimo: «hola», ```plantuml, tabla, «fin»; escribir una X en «hola» y guardar. En disco queda el diagrama y «fin», sin la tabla, que sigue en pantalla. El documento sale modificado nada más abrirlo. Al editar el diagrama, la tabla desaparece también de la pantalla. Pasa igual sin la herramienta instalada (marcador); con la vista previa apagada se guarda bien. Causa: en removePreviewBlocks (diagramdoc.cpp:31) y en removeOrphanPreviews (diagramcontroller.cpp, mismo código) la selección llega hasta block.next().position(), que es la primera celda; Qt extiende la selección a la tabla entera y removeSelectedText la borra. No figura en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En los dos sitios, si el bloque siguiente está en otro marco (tabla), no seleccionar hasta él: borrar el bloque de preview con el separador ANTERIOR, reponiendo el formato del último bloque de código. Una sola función compartida para removePreviewBlocks y removeOrphanPreviews. Añadir a tst_savefidelity las parejas de diagrama con preview y cada clase de bloque.

### 6. [CORREGIDO] Lo que se escribe a continuación de la imagen de un diagrama no se guarda

**Gravedad:** critica · **Dónde:** `src/diagram/diagramdoc.cpp:18`

**Caso.** Documento que acaba en un diagrama: Ctrl+Fin, Intro y escribir párrafos. Los bloques nuevos heredan PreviewBlockProperty, así que el guardado los descarta, isModified() da falso (se cierra sin preguntar) y a los 600 ms el refresco los borra también de la pantalla. Con lo mismo se pierde: escribir con el cursor junto a la imagen (basta pulsar Abajo desde la última línea del código), Retroceso al principio del párrafo de detrás, o Supr al final de la imagen: el párrafo existente se une a la preview y deja de guardarse. Esperado: el texto del usuario se conserva.

**Comprobación.** Reproducido por teclado y guardando a disco. Ctrl+Fin, Intro y «mi texto» tras un diagrama final: el bloque nuevo hereda PreviewBlockProperty, isModified()=false, el texto no llega al disco y el refresco lo borra de la pantalla. Abajo desde la última línea del código y escribir «nota»: tampoco se guarda y mod=false. Retroceso al principio del párrafo siguiente: «parrafo» desaparece del archivo. Pasa igual con el marcador de herramienta ausente. Matiz: en el caso del Retroceso isModified() sí da verdadero (el contenido cambió respecto al disco), así que «sin aviso de cambios» solo vale para el texto nuevo; además, en ese caso y en el de «nota» el texto sigue en pantalla tras el refresco, solo falta en el archivo. El caso de Supr al final de la imagen no lo ejecuté; es el mismo mecanismo de unión de bloques.

**Arreglo propuesto.** Hacer la preview atómica para el teclado, como las fórmulas: Intro en ella crea un bloque normal (sin las propiedades Preview*), escribir en ella pasa a un párrafo nuevo detrás, y Retroceso o Supr en sus bordes no une bloques. Como red de seguridad, removePreviewBlocks y removeOrphanPreviews deben quitar solo la imagen o el marcador (por ejemplo, con una propiedad de carácter) y conservar como párrafo cualquier otro texto del bloque.

### 7. [CORREGIDO] Al dibujarse un diagrama, el cursor salta a la imagen y se pierde lo que se teclea

**Gravedad:** critica · **Dónde:** `src/diagram/diagramcontroller.cpp:322`

**Caso.** Escribir la última línea de un diagrama, parar un segundo (llega la imagen) y seguir escribiendo en la misma línea. El cursor ha pasado al bloque de la imagen: lo tecleado aparece junto a ella, no entra en el diagrama y no se guarda. Esperado: el cursor sigue al final del código.

**Comprobación.** Cursor al final del código, teclear « : uno», esperar 1,2 s: el cursor está en el bloque 2 (la preview). Al teclear « dos» queda «<OBJ> dos» en la preview y en disco solo «A -> B : uno». También con el marcador de herramienta ausente. Con la vista previa apagada se guarda «A -> B : uno dos». Causa: insertBlock() de setPreviewBlock inserta justo en la posición del cursor del usuario y Qt lo desplaza. Precisión: solo ocurre con el cursor al FINAL de la última línea del código; a mitad de línea no se mueve (comprobado). Es la posición habitual al escribir un diagrama, así que se mantiene la gravedad.

**Arreglo propuesto.** En editPreviews o setPreviewBlock, guardar posición y ancla del cursor del editor (en relación con el bloque) y restaurarlas tras insertar, o activar setKeepPositionOnInsert en ese cursor mientras se inserta la preview.

### 8. [CORREGIDO] Un párrafo de líneas cortas con saltos forzados pierde letras y junta líneas en cada guardado

**Gravedad:** critica · **Dónde:** `src/markdown/linewrap.cpp:47`

**Caso.** Párrafo con dos espacios (o `\`) al final de cada línea, con algún espacio en el texto y más de unas 80 columnas en total. Caso: `Días de apertura:··/Lunes··/Martes··/Miércoles··/Jueves··/Viernes··/Sábado··/Domingo··/Enero··/Febrero··/Marzo`. Obtenido: `Enero` pasa a `nero`, y al guardar otra vez a `ero`. Con fechas, `2020/03/02` pasa a `202/03/02` y luego a `20203/02`. Con palabras, `Lunes··/MartessJueves` (dos líneas unidas por una letra de la marca). Esperado: el mismo texto.

**Comprobación.** Reproducido con sonda propia por DocumentIo::load/write: 'Enero' -> 'nero' -> 'ero' -> 'ro' en tres guardados; con fechas y barra final, '2020/03/07' -> '2020/0/07' -> '2020/007' -> '2020/07'. También sin archivo previo: tecleando en un documento nuevo líneas separadas por U+2028 (Mayús+Intro), 111 de 160 combinaciones pierden texto y en 44 se unen dos líneas ('EnerosFebrero'). El texto en el editor es correcto: se pierde al guardar, sin aviso. Causa coherente con el código: mdhardbreak::replaceWithSentinels (tableedit.cpp:541) sustituye el salto por una marca sin espacio antes de mdwrap::insert (548), y splitsAt (linewrap.cpp:40) prohíbe partir a menos de 8 caracteres de una marca; con líneas cortas withBreaks no encuentra sitio y Qt corta la palabra y se come una letra. Matices: hace falta un tramo largo de líneas de una sola palabra corta y algún espacio real en el párrafo. Si no hay ningún espacio, o si cada línea lleva los suyos ('Ana Ruiz', 'Lunes por la tarde'), sale bien. Mínimo: 'Días de apertura:··/Lunes··/…/Enero··/Febrero··/Marzo'.

**Arreglo propuesto.** Rodear la marca del salto forzado de un sitio donde Qt pueda partir (kFalseSpace antes o después de ella), o permitir en splitsAt partir justo delante de una marca de apertura o detrás de la de cierre, y medir `withBreaks` por bloque y no por fragmento.

### 9. [CORREGIDO] En el código dentro de una lista, los trozos como [^a-z] ganan espacios en cada guardado

**Gravedad:** critica · **Dónde:** `src/markdown/footnotes.cpp:122`

**Caso.** `- a`, línea en blanco, `  ```js`, `  x.replace(/[^a-z]+/g, '')`, `  ```​`. Obtenido: `x.replace(/  [^a-z]  +/g, '')`; al guardar de nuevo, cuatro espacios a cada lado, y así sucesivamente (en una lista numerada, de cuatro en cuatro). La expresión regular deja de ser la misma. Esperado: código intacto. Pasa igual con código sangrado en una lista.

**Comprobación.** Reproducido: en '- a' con un bloque ```js que contiene x.replace(/[^a-z]+/g, ''), se guarda '/  [^a-z]  +/g', luego 4 y 6 espacios a cada lado; en lista numerada, 4, 8 y 12. También con código sangrado en la lista. Fuera de la lista el mismo bloque sale igual. Causa: renderFootnotesInDocument (footnotes.cpp:122) solo salta fontFixedPitch, que los bloques de código no llevan; aplica el formato de nota a '[^a-z]' y el escritor de Qt repite la sangría en cada cambio de formato. Corrupción silenciosa y acumulativa de código con un contenido corriente (una clase negada de expresión regular en un ejemplo dentro de una lista). Además, en el editor el tramo recibe el formato de superíndice aunque no esté en una lista.

**Arreglo propuesto.** Saltar los bloques con BlockCodeLanguage/BlockCodeFence en renderFootnotesInDocument (y en references/definitions sobre el documento).

### 10. [CORREGIDO] Las letras griegas matemáticas (𝛼, 𝛽) dejan un archivo LaTeX que no compila

**Gravedad:** alta · **Dónde:** `src/export/latextext.cpp:326`

**Caso.** Exportar «El valor de 𝛼 y 𝛽 es 𝑥 = 2.» (es lo que se pega desde Word o un PDF). Obtenido: pdflatex falla y el programa no avisa. Esperado: $\alpha$, $\beta$.

**Comprobación.** «El valor de 𝛼 y 𝛽 es 𝑥 = 2.» escribe «α y β» crudos; pdflatex: «Unicode character α (U+03B1) not set up»; uni=0 y droppedSymbols=0, es decir, sin aviso. Con xelatex compila, pero faltan las dos letras (2 Missing character). Causa: en escape(), plainForm(cp) se añade tal cual sin volver a pasar por unicodeToLatex, y needsOtherFont da el carácter por resuelto porque plainForm no está vacío. Las letras latinas (𝐀, 𝑥) y la α corriente salen bien. Corrección: HEAD compilaba, pero DESCARTANDO las letras («El valor de  y  es»), contadas en droppedSymbols=2 y por tanto avisadas; no salía correcto antes. La regresión es pasar de pérdida avisada a un .tex que no compila sin aviso.

**Arreglo propuesto.** Resolver plainForm antes y seguir el camino normal con el carácter resultante (unicodeToLatex, símbolos…).

### 11. [CORREGIDO] Una fórmula escrita directamente con signos como α o ≤ no compila en LaTeX o pierde letras

**Gravedad:** alta · **Dónde:** `src/export/exportlatex.cpp:239`

**Caso.** (1) «La fórmula $α ≤ β$ aquí»: el editor la muestra bien, pero pdflatex aborta sin que el programa haya avisado. (2) En un documento ruso o griego, «La derivada $v_{ср}$ hola» o «$α ≤ 3$»: compila con xelatex, pero en el PDF falta el subíndice o la α.

**Comprobación.** «La fórmula $α ≤ β$ aquí» y «Con $π$ vale»: uni=0, pdflatex aborta con U+03B1 / U+03C0 y no hay aviso; con xelatex también se pierden los signos (3 y 1 Missing character). «Привет. La derivada $v_{ср}$ hola y $α ≤ 3$ fin» compila con xelatex, pero el PDF dice «La derivada v hola y ≤3 fin» (3 Missing character). Causa: inlineLatex emite wrapTex(tex) tal cual, mientras que la prosa sí pasa por unicodeToLatex; needsOtherFont no avisa porque α tiene traducción, pero dentro de la fórmula nadie se la aplica. Corrección: la pérdida silenciosa no es del todo nueva: con HEAD y xelatex ya faltaban (10 Missing character); lo nuevo es que ahora el programa manda expresamente a xelatex.

**Arreglo propuesto.** Al escribir el TeX, traducir los signos con unicodeToLatex sin los `$` (α → \alpha{}), y meter en \text{…} las letras de otras escrituras que no estén ya en uno.

### 12. [CORREGIDO] Las fórmulas de bloque con align o con una línea en blanco dentro dan un LaTeX que no compila

**Gravedad:** alta · **Dónde:** `src/export/exportlatex.cpp:239`

**Caso.** «$$\n\begin{align}\na &= b \\\nc &= d\n\end{align}\n$$», forma corriente en Markdown (GitHub, Obsidian, Jupyter). Obtenido: se escribe `$$\begin{align}…$$` y la compilación aborta. Otro caso: un bloque $$ con una línea en blanco. Esperado: un .tex que compile.

**Comprobación.** «$$\n\begin{align}…\end{align}\n$$» se escribe como $$\begin{align}…$$ y falla con pdflatex y con xelatex: «Package amsmath Error: Erroneous nesting of equation structures». «$$\n\frac{a}{b}\n\n+c\n$$» falla en ambos con «Missing $ inserted» por la línea en blanco. El control con aligned compila. HEAD hace lo mismo: no es regresión. No está en ERRORES-DETECTADOS.md, y la limitación de align en CLAUDE.md se refiere al dibujo en pantalla, no a la exportación. Subo la gravedad a alta: es una forma corriente en Markdown (Jupyter, Obsidian), el .tex no compila con ningún motor y no se avisa. Matiz: `$$\begin{align}` no es LaTeX válido en origen, pero MathJax/KaTeX lo aceptan, y el exportador debe dar un .tex compilable. El caso de la línea en blanco, por sí solo, sería medio.

**Arreglo propuesto.** Si el TeX empieza por \begin{align|equation|gather|multline|alignat|eqnarray…}, escribirlo sin los `$$`; quitar las líneas en blanco del interior de la fórmula.

### 13. [CORREGIDO] El EPUB no se puede leer si un elemento de lista se creó con Intro detrás de texto con formato

**Gravedad:** alta · **Dónde:** `src/export/exportepub.cpp:232`

**Caso.** Abrir `- **hola**`, cursor al final, Intro, teclear `dos`, exportar a EPUB. Igual tras código, cursiva, tachado o un enlace. Obtenido: content.xhtml no es XML válido y el lector deja de mostrar el libro en ese punto. Esperado: libro válido.

**Comprobación.** Sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-export-paquetes-0/p.cpp): carga con mdrender, Intro y texto con QTest::keyClick, cloneForExport y writeEpub. Con `- **hola**`, código, enlace, `1. **hola**` y `- [ ] **hola**`, content.xhtml da 'duplicate attribute'. Con `- hola` es válido. Con `- *cur*` más otro elemento normal también es válido, porque el Intro va detrás del texto normal. Causa: Qt emite `<li style=" font-weight:700;" style=" margin-top:6px;...">` porque el bloque nuevo hereda el blockCharFormat, y htmlBodyToXhtml no une los dos atributos. HTML lo tolera; XHTML no. Corrección: al guardar y reabrir el documento, el mismo EPUB sale válido (comprobado), así que solo afecta a lo tecleado en la sesión. El documento no se pierde: es una función rota sin aviso, alta y no crítica. No figura en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En htmlBodyToXhtml, unir los dos atributos style de cada `<li>`, o limpiar en el clon el blockCharFormat de los bloques de lista.

### 14. [CORREGIDO] En el ODT desaparece entera una tabla que va justo detrás de una lista

**Gravedad:** alta · **Dónde:** `src/export/exportodf.cpp:91`

**Caso.** `- uno\n- dos\n\n| A | B |\n|---|---|\n| c1 | c2 |\n| c3 | c4 |\n\nDespués` exportado a ODF. Obtenido: al abrir el .odt no hay tabla, y el programa anuncia «Exportado a ODF». Esperado: la tabla. Ocurre también con listas numeradas y con una tabla dentro de un elemento de lista.

**Comprobación.** Caso mínimo `- uno\n- dos\n\n| A | B |...`: la tabla no aparece ni en LibreOffice (PDF) ni en pandoc, y writeOdf devuelve true. Lo mismo con lista numerada y con tabla dentro de un elemento. Con un párrafo entre la lista y la tabla sale bien. Causa: QTextDocumentWriter no cierra text:list antes de table:table y descoloca filas y celdas (table-cell vacía seguida de text:p dentro de table-row, y filas fuera de la tabla). El XML está bien formado, pero no es ODF válido. Es un fallo de Qt que writeOdf reempaqueta sin tocar. Estructura muy corriente y pérdida silenciosa en el archivo exportado; el .md queda intacto, por eso alta y no crítica. No es conocido.

**Arreglo propuesto.** Antes de QTextDocumentWriter, insertar en una copia un párrafo que no sea de lista entre la lista y la tabla, o escribir el content.xml con un serializador propio.

### 15. [CORREGIDO] En el EPUB se intercambian o repiten imágenes si el documento ya usa nombres como image1.png

**Gravedad:** alta · **Dónde:** `src/export/exportepub.cpp:266`

**Caso.** Documento con `![dos](images/image2.png)` y después `![uno](images/image1.png)` (nombres habituales al convertir desde Google Docs o Word). Obtenido: las dos muestran la misma imagen. Esperado: cada una la suya.

**Comprobación.** Con image2.png primero e image1.png después, las dos <img> del content.xhtml apuntan al mismo archivo (en mi ejecución images/image2.png; en el informe image1.png: depende del orden de QHash, que es aleatorio por proceso). Con las imágenes en orden 1, 2 sale bien. Causa: los replace() globales encadenados sobre `remap` en writeEpub; el resultado de uno coincide con la clave del siguiente. Hace falta que el documento use rutas `images/imageN.ext` en un orden distinto del de aparición: poco habitual, pero la imagen equivocada sale sin aviso.

**Arreglo propuesto.** Reescribir los src en una sola pasada sobre las coincidencias, sin encadenar replace().

### 16. [CORREGIDO] Al exportar a DOCX, EPUB u ODT con el disco lleno se anuncia éxito y se pierde el archivo que había

**Gravedad:** alta · **Dónde:** `src/export/exportdocx.cpp:566`

**Caso.** Exportar encima de un .docx, .epub o .odt que ya existe sin espacio para el nuevo. Obtenido: la función devuelve true («Exportado a…»), el archivo no es un zip y el anterior se ha perdido. Esperado: error, y el anterior intacto.

**Comprobación.** Con RLIMIT_FSIZE=4096 y archivos buenos previos de unos 50 kB, writeDocx, writeEpub y writeOdf devuelven true con error vacío. Queda un archivo de 4096 bytes que no es un zip, y el anterior se ha perdido. Los tres abren QFile con WriteOnly (trunca el destino) y solo miran QZipWriter::status(), sin comprobar file.error() ni flush/close. runExport, con ese true, muestra «Exportado a…». La entrada de ERRORES-DETECTADOS.md (línea 601) solo cubre PDF y writeUtf8File, así que no es ya conocido. El límite de tamaño simula el disco lleno; no se ha probado con un disco lleno de verdad.

**Arreglo propuesto.** Escribir el zip en un QSaveFile (o en un QBuffer volcado a QSaveFile) y dar error si falla la escritura o commit().

### 17. [CORREGIDO] En el PDF y al imprimir, las líneas largas de código se cortan en el borde de la página

**Gravedad:** alta · **Dónde:** `src/export/exporters.cpp:447`

**Caso.** Bloque vallado con una línea de unos 200 caracteres, exportado a PDF o impreso. Obtenido: el final de la línea no aparece, y nada lo avisa. Esperado: que se parta, como ya se hace en LaTeX.

**Comprobación.** Bloque ```cpp con una línea de 25 «palabraN» y FINLINEA, exportado por las dos ramas de renderToPrinter (doc->print y paintPaginated). pdftotext solo da hasta «palabr»/«pa» de la séptima u octava palabra, y FINLINEA no está en ninguno de los dos PDF. Causa: los bloques vallados llevan BlockNonBreakableLines y nada lo quita para el papel. En pantalla se puede desplazar; en el PDF el texto se pierde sin aviso. En LaTeX el proyecto ya lo consideró error y lo corrigió (CHANGELOG línea 49); para PDF no consta ni como limitación ni como pendiente. Con la fuente por defecto se corta a unos 80-90 caracteres, muy habitual en código.

**Arreglo propuesto.** Antes de paginar, quitar nonBreakableLines en el clon y permitir partir en cualquier sitio (WrapAtWordBoundaryOrAnywhere).

### 18. [CORREGIDO] Al imprimir solo unas páginas se imprime el documento entero

**Gravedad:** alta · **Dónde:** `src/export/exporters.cpp:467`

**Caso.** Imprimir, páginas 2 a 3, con «Números de página al imprimir» activado (es el valor por defecto). Obtenido: todas las páginas. Esperado: solo la 2 y la 3.

**Comprobación.** Comprobado además con el QPrintDialog real (q.cpp, destino PDF, sin CUPS): al marcar «printRange» 2-3 el diálogo deja printRange()=PageRange y 2-3 en el QPrinter. Con doc->print salen 2 páginas; con paintPaginated salen 8, todo el documento. Los números de página están activos por defecto (AppSettings::printPageNumbers, true). Causa: el bucle de paintPaginated va de 0 a pages sin consultar printRange/fromPage/toPage/pageRanges. Matiz no comprobado: con una impresora CUPS, el otro campo de Qt («Páginas» con lista, deshabilitado sin CUPS) podría filtrarlo el servidor y no verse afectado; el intervalo desde-hasta sí lo está. Lo de pageOrder y las copias no se ha comprobado, solo que el código no los mira.

**Arreglo propuesto.** En paintPaginated, recorrer solo las páginas de printer->pageRanges()/fromPage()-toPage(), respetando el orden y las copias que no haga el driver.

### 19. [CORREGIDO] El EPUB no es válido si el texto lleva un carácter de control

**Gravedad:** alta · **Dónde:** `src/export/exportepub.cpp:232`

**Caso.** Un .md con un salto de página (U+000C, corriente en textos antiguos o copiados de un PDF) o un ESC de una terminal, abierto y exportado a EPUB. Obtenido: el XHTML no es XML válido y el lector no lo abre. Si está en un encabezado, tampoco valen nav.xhtml ni toc.ncx. Esperado: que se descarte, como en DOCX.

**Comprobación.** Comprobado abriendo por openPathInTab un .md con U+000C en el encabezado y U+000C y ESC en el párrafo: los caracteres llegan al documento y writeEpub termina sin error. Un analizador XML rechaza content.xhtml (línea 10), nav.xhtml y toc.ncx por «invalid token». DOCX y ODT del mismo documento son XML válido. Causa: el cuerpo sale de toHtml() y los títulos de toHtmlEscaped(), que no quitan los controles, mientras que xmlEsc sí. Con el carácter solo en el cuerpo falla únicamente content.xhtml, que es el libro entero. La entrada es poco habitual, pero el archivo queda inservible y se anuncia como exportado; el documento original no se toca.

**Arreglo propuesto.** Quitar del cuerpo los caracteres que XML no admite y usar xmlEsc en vez de toHtmlEscaped en título, nav, ncx y opf.

### 20. [CORREGIDO] Un encabezado que no es lo primero de un elemento de lista se sale de ella y se pega al texto siguiente

**Gravedad:** alta · **Dónde:** `src/markdown/nestedheadings.cpp:78`

**Caso.** (a) `- dos` / `  ## Título` / `  texto`. Obtenido al abrir y guardar: `- dos`, `## Títulotexto` (se funden en una palabra dentro del encabezado). (b) `1. Paso uno` / en blanco / `   ### Detalle` / en blanco / `   Texto del detalle.` / `2. Paso dos`. Obtenido: `1.  Paso uno`, `### Detalle` en la columna 0 y `    Texto del detalle.` con cuatro espacios, que ya fuera de la lista es un bloque de código; igual con un bloque ```sh que hubiera debajo, que queda como texto de un código sangrado. Esperado: el encabezado sigue dentro del elemento.

**Comprobación.** Reproducido con DocumentIo. `- dos / ## Título / texto` (sangrados) se guarda como `- dos` y `## Títulotexto`. `1. Paso uno / ### Detalle / Texto / ```sh / 2. Paso dos` se guarda con el encabezado en la columna 0; lo que sigue queda con 4 espacios fuera de la lista, y markdown-it lo lee como un único <pre> con las vallas dentro. Causa: Qt carga el encabezado sin lista ni sangría, y mdnestedheading::protect devuelve la línea tal cual si `line.level == 0 && markers == 0`. El arreglo del 2026-12-28 solo cubre `- # Título`. Gravedad de critica a alta: no se borran letras, pero se unen palabras y la prosa pasa a ser código en una estructura solo medianamente habitual (pasos con subtítulo).

**Arreglo propuesto.** Proteger también los encabezados que caen dentro del contenido de un elemento abierto (llevar la pila de elementos, como en indentedCode/joinBlankLines), con líneas en blanco alrededor, y al guardar marcar los que tienen sangría y no lista, igual que se hace ya con los de una cita.

### 21. [CORREGIDO] Una línea horizontal dentro de una lista desaparece al guardar, y dentro de una cita la parte en dos

**Gravedad:** alta · **Dónde:** `src/markdown/blockseparators.cpp:32`, `src/markdown/markdownrender.cpp:78`

**Caso.** (a) `- uno` / en blanco / `  ---` / en blanco / `  dos` / `- tres`. Obtenido: `- uno`, `  dos`, `- tres`: la regla ya no está. Si es lo último del elemento (`- uno` / `  ***` / `- dos`), sale fuera y parte la lista en dos. (b) `> antes` / `>` / `> ---` / `>` / `> después`. Obtenido: `> antes`, `- - -`, `> después`: dos citas y la regla fuera. En un aviso (`> [!NOTE]`), lo que va detrás de la regla deja de ser del aviso. Esperado: la regla sigue en su sitio.

**Comprobación.** Reproducido con DocumentIo. `- uno / --- / dos / - tres` pierde la regla del todo. `- uno / *** / - dos` la saca y parte la lista en dos. `> antes / > --- / > después` queda como cita, regla fuera y otra cita; en `> [!NOTE]`, «después» sale del aviso. El bloque HR llega con ind=0 y q=0 y ningún paso de protect() lo aparta. No está documentado como límite. Alta por la pérdida de la regla en (a); el caso de la cita, por sí solo, sería media.

**Arreglo propuesto.** Tratarla como los encabezados anidados: al cargar, cambiar la regla que está en una lista o una cita por un párrafo marcado que lleve el indent/BlockQuoteLevel; al guardar, escribirla desde esa marca.

**También visto como:** Una regla dentro de una cita se guarda fuera de ella.

### 22. [CORREGIDO] Un bloque de código que abre un elemento de lista estropea la alineación de las tablas siguientes o cambia el código

**Gravedad:** alta · **Dónde:** `src/markdown/tableedit.cpp:164`

**Caso.** (a) `- ```` / `  x` / `  ```` / en blanco / tabla con `|:-:|--:|`. Obtenido: la separadora sale `|--|--|`; se pierde el centrado y la derecha de todas las tablas que haya después. (b) Si el código es un ejemplo de tabla: `- ```` / `  |a|b|` / `  |:-:|--:|` / `  ````, y más abajo hay una tabla `|--:|:-:|`. Obtenido: `- ```` / `  |a|b|` / `|--:|:-:|` / `  ````: el contenido del código cambia por la alineación de la otra tabla y, al quedar en la columna 0, rompe el elemento de lista. La tabla real se queda en `|--|--|`.

**Comprobación.** Reproducido con DocumentIo. (a) La tabla `|:-:|--:|` tras un elemento `- ```` se guarda como `|--|--|`: se pierde la alineación. (b) La segunda línea del ejemplo de tabla dentro del código pasa a `|--:|:-:|` en la columna 0. Peor de lo informado: en el 2.º guardado el código pierde esa línea y la tabla real queda encerrada en un bloque de código, de forma permanente. Causa: injectAlignments usa su fenceOf local, que no ve la valla detrás de la viñeta y toma el cierre por apertura; además escribe la separadora sin sangría.

**Arreglo propuesto.** Borrar la copia local FenceLine/fenceOf y usar mdfence::Tracker, que CLAUDE.md define como único reconocedor de vallas y sí entiende la viñeta en la misma línea. Conservar además la sangría de la línea al reescribir la separadora.

**También visto como:** Una lista cuyo elemento empieza por ``` descoloca las alineaciones de las tablas siguientes y modifica el código de la lista.

### 23. [CORREGIDO] Un subelemento de lista vacío o que empieza en un número distinto de 1 se convierte en texto, o el de encima en encabezado, tras guardar

**Gravedad:** alta · **Dónde:** `src/markdown/listprefix.cpp:100`, `src/markdown/listprefix.cpp:124`

**Caso.** `- Pasos` / en blanco / `  3. tercero` / `  4. cuarto`. Al guardar se pierde la línea en blanco: `- Pasos` / `  3.  tercero` / `  4.  cuarto`. Un número distinto de 1 no puede interrumpir un párrafo, así que GitHub y el propio editor al reabrir lo leen como texto; el segundo guardado escribe `- Pasos 3.  tercero 4.  cuarto`. Pasa lo mismo con un subelemento vacío (`1. texto` / en blanco / `   *`), que acaba como `1.  texto *`. Esperado: sigue siendo una sublista.

**Comprobación.** Reproducido con DocumentIo. `- Pasos / (en blanco) / 3. tercero / 4. cuarto` se carga bien (lista de nivel 2) pero se guarda sin la línea en blanco. En CommonMark un número distinto de 1 no interrumpe un párrafo, así que markdown-it lo lee como un solo <li> de texto, y el 2.º guardado escribe `- Pasos 3.  tercero 4.  cuarto`. Igual con el subelemento vacío: `1.  texto *`. Falla la escritura: nadie repone la línea en blanco obligatoria (la sitúo en la escritura de listas; listprefix solo rehace los prefijos). Caso poco habitual, pero destruye la lista.

**Arreglo propuesto.** Al escribir el primer elemento de una lista, si es numerada y no empieza en 1, o está vacío, y lo anterior es un párrafo, dejar delante una línea en blanco (también cuenta para listas creadas en el editor con otro número inicial).

**También visto como:** Un subelemento de lista vacío convierte en encabezado el elemento de encima, y mete en la lista el párrafo siguiente.

### 24. [CORREGIDO] Los elementos de lista cuyo contenido es otra lista se funden, desaparecen o acaban dentro del código anterior

**Gravedad:** alta · **Dónde:** `src/markdown/blockseparators.cpp:197`, `src/markdown/blockseparators.cpp:261`

**Caso.** (a) ```` ``` ```` / `x` / ```` ``` ```` / en blanco / `- - a` / `  - b`. Obtenido: la viñeta entra en el código: ```` ``` ```` / `x` / `- ` / ```` ``` ```` / `- a` / `  - b` (con `1. - a`, el código gana la línea `1.  `). (b) `1. a` / `2. - b` / `   - c` / `3. d` pierde el elemento 2: b y c cuelgan del 1 y d pasa a ser el 2. (c) `- [x] hecha` / `  - - sub` gana un `[x]` inventado: `  - [x] ` / `    - sub`. (d) `> 1. - a` / `>    - b` sale como `1.` / en blanco / `    > - a`, que otros programas leen como una lista vacía y código.

**Comprobación.** Reproducidos los cuatro casos con DocumentIo. (a) Tras un bloque de código, `- - a / - b` mete una línea `- ` dentro del código (`1.  ` con `1. - a`) y la lista cambia de forma. (b) `1. a / 2. - b / - c / 3. d` pierde el elemento 2: b y c cuelgan del 1 y d pasa a ser el 2. (c) Aparece un `[x]` inventado en el elemento vacío. (d) `> 1. - a / >    - b` se guarda como `1.` fuera de la cita y `    > - a`, que markdown-it lee como lista vacía más código. Causa: Qt da al elemento vacío el formato del bloque anterior (code=1, la casilla o q=0) o, en (b), ni lo crea; protectItemCode solo rellena los vacíos y los que empiezan por código. Sintaxis poco habitual, pero altera el contenido de un bloque de código y la estructura.

**Arreglo propuesto.** En protectItemCode, tratar también `viñeta viñeta ...`: escribir el relleno en la primera viñeta y el resto en su propia línea, tras una en blanco. Así Qt crea el elemento con su propio formato.

**También visto como:** Una lista cuyos elementos son listas se funde en un solo elemento.

### 25. [CORREGIDO] Un encabezado en una cita o lista absorbe la lista numerada que le sigue si no empieza en 1

**Gravedad:** alta · **Dónde:** `src/markdown/nestedheadings.cpp:126`

**Caso.** `> ## Pasos` / `> 2. segundo` / `> 3. tercero`. Obtenido: `> ## Pasos 2. segundo 3. tercero`, todo dentro del título. Igual con `- ## Pasos` / `  2. segundo` -> `- ## Pasos 2. segundo`. Esperado: encabezado y lista, como con `1.`.

**Comprobación.** Reproducido con DocumentIo a la primera carga. `> ## Pasos` / `> 2. segundo` / `> 3. tercero` se carga como un solo bloque, «Pasos 2. segundo 3. tercero», y se guarda como `> ## Pasos 2. segundo 3. tercero`. Igual con `- ## Pasos` / `  2. segundo`, y con `### Pasos` / `> 3) tercero`. Se ve mal ya en pantalla, y al guardar es definitivo. markdown-it da h2 más `<ol start=2>` para el original, así que el esperado es correcto. Con `1.`, o con una línea en blanco (`>`) en medio, va bien.
Causa: la citada. En nestedheadings.cpp, protect() convierte el encabezado en un párrafo marcado y solo pone la línea en blanco si `markersLength(next.body) == 0`. Es Markdown válido y la lista se pierde sin aviso, aunque el caso es poco habitual.

**Arreglo propuesto.** Poner la línea en blanco siempre que la siguiente no lo esté, o exceptuar solo `[-*+]` y `1.`/`1)` con contenido.

### 26. [CORREGIDO] Una cita con una lista de varios párrafos se parte si antes hay código sangrado

**Gravedad:** alta · **Dónde:** `src/markdown/codeblock.cpp:315`

**Caso.** `    make install` / en blanco / `> - uno` / `>` / `>   dos` / `> - tres`. 1.er guardado: `> - uno` / línea en blanco sin `>` / `>   dos` / en blanco / `> - tres`: tres citas distintas. 2.o guardado: `> dos` ya fuera de la lista. Con código en la cita (`> 1) a` / `>` / `>        cod`), la segunda vez las vallas se vuelven texto dentro de otro bloque de código.

**Comprobación.** Reproducido con DocumentIo, y el código sangrado no tiene que estar pegado: `Compila:` / `    make install` / `Texto normal.` / `> - uno` / `>` / `>   dos` / `> - tres` guarda la línea en blanco sin `>`. Quedan tres citas según markdown-it. El segundo guardado deja `> dos` fuera de la lista. toMarkdown() de Qt a solas ya escribe `> - uno`, dos líneas en blanco y `>   dos`, así que el origen es el escritor de Qt y nadie lo repone.
Caso peor: con el mismo código delante y `> 1. uno` con una valla dentro, el primer guardado separa la valla de su elemento y el segundo la envuelve en otra de cuatro acentos, con las vallas interiores como texto.
Límites: hace falta código sangrado de primer nivel antes y, en la cita, un elemento de lista con más de un bloque. Con código vallado delante, con una cita de párrafos sueltos o con una lista de una línea por elemento va bien. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En la copia que se serializa, quitar a los bloques sangrados la propiedad de código al sustituirlos por su marcador (replaceIndented) y reponer la sangría al restaurar; o hacer que fitBlankLines rehaga las `>` de toda línea en blanco situada entre dos líneas citadas, no solo cuando se movió el prefijo.

### 27. [CORREGIDO] Un encabezado vacío se queda con el párrafo siguiente como título al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/markdownrender.cpp:78`, `src/markdown/tableedit.cpp:1`

**Caso.** Con '# T' y 'párrafo', poner el cursor al final del título, pulsar Intro y teclear '## ' (o borrar el texto de un encabezado) y guardar. El archivo queda '# T\n\n## párrafo': el párrafo pasa a ser un título. Con una lista detrás se guarda '## - a' y con otro encabezado '## ## Dos'. Al abrir '# T\n\n## \n\npárrafo\n' ocurre igual. Esperado: '##' en su línea y el párrafo aparte.

**Comprobación.** Reproducido con teclas: '# T' + párrafo, Intro tras el título y '## '. El documento tiene bien el bloque vacío h2, pero se serializa '# T\n\n## párrafo'. Lo mismo al borrar con Retroceso el texto de '## Dos', y al abrir '# T\n\n##\n\npárrafo' (cargado como [T h1][ '' h2][párrafo]). Con una lista detrás sale '## - a', que al reabrir ya no es lista. Un '##' vacío es un encabezado válido en CommonMark. Causa: al GUARDAR, el escritor de Qt no termina la línea de un encabezado sin texto, y ninguna pasada de mdtable::documentMarkdown lo compensa. Matices: '##' al final del documento se pierde al guardar; '##' al principio, seguido de '## Dos', se pierde ya al CARGAR (el documento queda solo con 'Dos'), así que hay que proteger también la carga. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En el clon que serializa documentMarkdown, poner una marca (mdsentinel) en los encabezados sin texto y quitarla del Markdown final. Comprobar también la carga de '## ' vacío.

**También visto como:** Un encabezado vacío se queda con el párrafo siguiente como título.

### 28. [CORREGIDO] Los signos escritos como &, " o → deshacen la lista, el encabezado o la cita y cortan la negrita y los enlaces

**Gravedad:** alta · **Dónde:** `src/markdown/rawhtml.cpp:205`, `src/markdown/rawhtml.cpp:225`

**Caso.** Abrir y guardar un .md con `- &rarr; uno` / `- &rarr; dos`, `1. &quot;hola&quot;`, `## &#10003; Hecho`, `> &quot;hola&quot; dijo`, `**a &amp; b** y sigue` o `[a &amp; b](u) x`. Obtenido: la lista, el encabezado y la cita pasan a párrafos corrientes; la negrita termina en la entidad y el enlace pierde la mitad de su texto. Esperado: la misma estructura con el carácter dentro.

**Comprobación.** Reproducido con DocumentIo::load/write (la vía real de abrir y guardar) en /tmp/claude-1000/s/035853897578/scratchpad/work/ver-roundtrip-linea-0/io.cpp con cases.txt. '- &rarr; uno / - &rarr; dos' queda como dos párrafos sin lista (Qt avisa 'attempted to insert into a list that no longer exists'). También pierden su estructura '1. &quot;hola&quot;' (y con él el elemento 2), '## &#10003; Hecho', '> &quot;hola&quot; dijo' y '- [ ] &amp; x'. '**a &amp; b** y sigue' se guarda '**a** & b y sigue', y '[a &amp; b](u) x' se guarda '[a ](u)& b x'. Causa: el lector de Qt trata mal las entidades, y protectTags/withKnownEntities solo desvían `&lt;` ante letra y una lista corta de nombres. No está en ERRORES-DETECTADOS.md: lo pendiente de `&nbsp;` es que se guarde como carácter, no esto. CORRECCIONES: la lista solo se destruye si la entidad abre su PRIMER elemento; en '- a / - &copy; dos / - c' sale bien, y también con la entidad en mitad de un elemento o un párrafo sin formato. En celdas la estructura se conserva, pero la negrita se corta igual. No se pierden letras, sino estructura, formato y parte del texto del enlace: por eso alta y no crítica, aunque `&amp;` dentro de negrita o de un enlace es bastante corriente. El daño es definitivo desde el primer guardado.

**Arreglo propuesto.** Descifrar en protectTags/withKnownEntities todas las entidades con nombre y numéricas antes de setMarkdown: el carácter tal cual si no es ASCII, y con barra o disfrazado (mdsigns) si es puntuación ASCII. Así Qt nunca llega a recibir una entidad.

**También visto como:** Una entidad dentro de una negrita o cursiva le quita el formato a ella y a lo que sigue.

### 29. [CORREGIDO] Un párrafo que empieza con un tabulador o cuatro espacios se convierte en código al reabrir

**Gravedad:** alta · **Dónde:** `src/markdown/literalescapes.cpp:115`, `src/markdown/literalescapes.cpp:26`

**Caso.** En el editor, escribir «Uno», Intro, Tab (sangría de primera línea), «Hola », cursiva «mundo», « 2*3*4 y <b>». Guardar y reabrir. Obtenido: el segundo párrafo es un bloque de código que muestra `Hola *mundo* 2\*3\*4 y <b>`, y así queda en el segundo guardado. Esperado: un párrafo con «mundo» en cursiva.

**Comprobación.** Reproducido con una MainWindow completa y pulsaciones reales: 'Uno', Intro, Tab, 'Hola 2*3*4 mundo y <b>'. Se guarda 'Uno\n\n<TAB>Hola 2\*3\*4 mundo y <b>'; al reabrir, el segundo párrafo es un bloque de código con las barras a la vista, y así se queda. Lo mismo con cuatro espacios. Tab llega al editor WYSIWYG y mete un tabulador literal. Causa: ni appendAmbiguous (src/markdown/literalescapes.cpp, startRe) ni ninguna otra pasada trata la sangría inicial de un bloque que no es código. No figura como conocido. El texto no se pierde, pero el párrafo pasa a código y se le ven las barras; el informe añade que la cursiva queda en asteriscos, cosa que no probé pero se sigue de lo mismo. Alta y no crítica: solo afecta a quien sangra con Tab o espacios.

**Arreglo propuesto.** En el clon de guardado, quitar o sustituir el espacio inicial de los bloques que no son código (Markdown no lo puede expresar), o escribirlo como `&nbsp;`/`&emsp;`, que no abre código sangrado.

**También visto como:** Un párrafo que empieza con tabulador o cuatro espacios se guarda como código sangrado.

### 30. [CORREGIDO] Varias imágenes iguales seguidas se guardan como una sola

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:325`

**Caso.** `![a](i.png)![a](i.png)![a](i.png) texto` (estrellas de valoración, iconos repetidos), también en una celda de tabla. Obtenido: `![a](i.png) texto`. Esperado: las tres.

**Comprobación.** Reproducido con DocumentIo: '![a](i.png)![a](i.png)![a](i.png) texto' se carga bien, como un fragmento de tres caracteres objeto, y se guarda '![a](i.png) texto'. En una celda de tabla, dos quedan en una. Con un espacio entre ellas se conservan, así que solo afecta a las idénticas y pegadas. Causa: Qt escribe una imagen por fragmento, y replaceLinkedImages (src/markdown/linktargets.cpp), que sí recorre f.length(), solo entra con enlace o sin texto alternativo. Pérdida de contenido en un caso poco habitual: alta.

**Arreglo propuesto.** Pasar todas las imágenes por replaceLinkedImages (o al menos los fragmentos con f.length() > 1). Eso arregla además los títulos con comillas.

### 31. [CORREGIDO] Una imagen cuyo título lleva comillas se pierde al reabrir

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:293`

**Caso.** `![a](u 'di "b" c')` o `![a](u "di \"b\" c")`. Primer guardado: `![a](u "di "b" c")`, que ya no es una imagen. Segundo guardado: `!\[a](u "di "b" c")`, texto. Esperado: comillas escapadas. En los enlaces sale bien.

**Comprobación.** Reproducido con las dos formas, u 'di "b" c' y u "di \"b\" c". Primer guardado: ![a](u "di "b" c"), que no es una imagen válida en CommonMark. Al reabrir es texto, y el segundo guardado escribe !\[a](u ...). En un enlace el mismo título se escribe bien escapado. Causa: escapeTargets (src/markdown/linktargets.cpp) trata ImageName e ImageAltText pero no ImageTitle, y Qt no lo escapa; replaceLinkedImages sí escapa las comillas, pero esa imagen no pasa por ahí. Se pierde la imagen en un caso poco habitual: alta.

**Arreglo propuesto.** En escapeTargets, escapar también `\` y `"` de ImageTitle, o llevar todas las imágenes por replaceLinkedImages, que ya escapa las comillas.

### 32. [CORREGIDO] Una dirección con un signo escapado gana una barra al guardar y el enlace se rompe

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:56`

**Caso.** `[a](http://e.com/foo\_bar) x` (muchos conversores escapan así los `_`). Obtenido: `[a](http://e.com/foo\\_bar) x`, es decir, la dirección pasa de foo_bar a foo\_bar. Esperado: `foo_bar`. Igual con `\*`, `\~`, `\$`, `\^` y en `![a](foo\_bar.png)`, que deja de encontrarse.

**Comprobación.** Reproducido: '[a](http://e.com/foo\_bar) x' se carga con destino 'http://e.com/foo\_bar' (barra incluida) y se guarda con doble barra; '![a](foo\_bar.png)' busca el archivo 'foo\_bar.png'. El enlace ya está roto al abrir, no solo al guardar. Según CommonMark el destino es foo_bar. Con '\&' y '\#' sale bien. Causa: protectTarget (src/markdown/linktargets.cpp) disfraza `$^~*_` sin quitar la barra que los escapa, cosa que protectAlt sí hace. El segundo guardado ya es estable: no se acumulan barras. Enlace o imagen rotos en el archivo: alta.

**Arreglo propuesto.** En protectTarget, como en protectAlt: si hay `\` seguida de puntuación ASCII que se va a disfrazar, saltar la barra y disfrazar solo el signo.

### 33. [CORREGIDO] Una fórmula, un superíndice o un subíndice dentro de un enlace lo parte o lo elimina al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/supsub.cpp:100`, `src/markdown/supsub.cpp:191`, `src/math/mathblocks.cpp:517`

**Caso.** `[$E$](u)` -> `$E$`: el enlace desaparece del archivo. `[H~2~O](u)` -> `[H](u)~2~[O](u)`; `[1^er^ premio](u)` queda partido en dos enlaces; `x^[1](#r)^` -> `x^1^`, sin el enlace.

**Comprobación.** Reproducido: '[$E$](u)' se guarda '$E$', y la dirección desaparece del archivo; '[ver $x$ aquí](u) a' se guarda '[ver ](u)$x$[ aquí](u) a'; '[H~2~O](u)' se guarda '[H](u)~2~[O](u)'; '[1^er^ premio](u)' queda partido en dos enlaces; 'x^[1](#r)^ y' se guarda 'x^1^ y'. Con las fórmulas el ancla se pierde ya al cargar (renderMathInDocument solo pasa el estilo a los runs) y también al guardar (`plain` en replaceMathWithSentinels). Con super/subíndices el documento cargado conserva el ancla, y se pierde solo al guardar: insertText(..., QTextCharFormat()) en mdsupsub::replaceWithSentinels. No figura como conocido. Pérdida total del destino cuando todo el texto del enlace es la fórmula; en los demás casos el enlace queda partido.

**Arreglo propuesto.** Conservar isAnchor/anchorHref/toolTip del fragmento original: en supsub::replaceWithSentinels, y en renderMathInDocument y replaceMathWithSentinels.

**También visto como:** Una fórmula dentro de un enlace pierde el enlace con solo abrir y guardar; Un super/subíndice o una fórmula dentro de un enlace lo parte o lo elimina.

### 34. [CORREGIDO] Una nota al pie definida dentro de una lista o una cita se borra al abrir

**Gravedad:** alta · **Dónde:** `src/markdown/footnotes.cpp:49`

**Caso.** `- [^1]: Smith`, `> [^1]: Autor` o `- [^nota]: https://e.com`. Obtenido: `-` vacío, o nada: el texto de la nota desaparece del documento y del archivo. En `1. a` + `   [^1]: https://e.com` el primer guardado la sangra a 4 espacios y al segundo se pierde. También al teclear `[^1]: x` en un elemento de lista.

**Comprobación.** Reproducido con sonda propia por DocumentIo::load/write sobre archivos reales. `- [^nota]: https://e.com` -> `-`. `1. a` + `   [^1]: https://e.com` -> el primer guardado sangra a 4 espacios y el segundo borra la nota. Tecleado `[^1]: Smith` con keyClicks en un elemento de lista: se guarda bien y al reabrir ha desaparecido.
Causa: defRe (footnotes.cpp:49) solo admite de 0 a 3 espacios al principio de línea, así que tras `- ` o `> ` el `:` no se protege y md4c lo lee como definición de enlace.
Corrección al informe: si además hay una referencia `[^1]` en el texto, que es lo normal, esta se convierte en un enlace. `Texto con nota[^1].` + `> [^1]: https://e.com/doc` -> `Texto con nota[^1](https://e.com/doc).`. Con `Texto[^1]` + `- [^1]: Smith` + `- [^2]: Pérez` queda solo `- Texto[^1](Smith)`.
Límite: solo ocurre si la nota es una palabra o URL (con título opcional). `- [^1]: Smith y otros autores` se conserva, y fuera de listas y citas va bien. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Admitir en defRe para protectFootnotes los prefijos de cita y de lista (`(?:[ >]|[-*+] |\d+[.)] )*`), sin el tope de 3 espacios, y fuera de código.

### 35. [CORREGIDO] Una fórmula de bloque vacía desaparece, y un precio delante de fórmulas $$ les quita los signos

**Gravedad:** alta · **Dónde:** `src/math/mathblocks.cpp:145`

**Caso.** (1) `Antes`, `$$`, línea vacía, `$$`, `Después` (una fórmula aún sin rellenar): al guardar desaparece entera. (2) `Precio $5 y $$x$$` y debajo `$$y$$` -> `Precio $5 y $$x`, párrafo nuevo, `y$$`. Dentro de una lista o una cita crecen elementos o líneas `$$` en cada guardado.

**Comprobación.** Reproducidas las tres partes con DocumentIo.
(1) `$$`, línea vacía, `$$` (y también `$$` y `$$` en líneas seguidas) desaparece al guardar; `Hay $\!$ a` -> `Hay  a`. Por sí sola esta parte sería media: se pierde una fórmula vacía. La rama multilínea de findMath no comprueba que haya contenido.
(2) `Precio $5 y $$x$$` + `$$y$$` pierde los delimitadores. En una lista con salto forzado los elementos `$$` se duplican en cada guardado: 1, 3, 7, 15.
Corrección de la causa: el span en línea no es `$5 y $$x$`, sino `$5 y $` (contenido `5 y $`, visto con findMath). matchAt cierra en el segundo `$` del `$$` de apertura, porque el carácter anterior es otro `$` y no un espacio, y el `$$` que queda tras la x abre un bloque multilínea.
Es peor de lo descrito y justifica alta: ese bloque se traga todo hasta el siguiente `$$`. `Precio $5 y $$x$$`, un párrafo normal y `$$y$$` se guarda como `$$x`, `$$`, el párrafo, `$$`, `y$$`, con las dos fórmulas rotas. Requiere un `$` suelto delante de un `$$…$$` en la misma línea y otro `$$` más abajo; sin ese otro `$$` no cambia. El caso `$$$$` corregido antes sigue bien.

**Arreglo propuesto.** Descartar en findMath los bloques cuyo contenido es solo espacios. En las fórmulas en línea, no pasar por encima de un `$$` al buscar el cierre. Si renderFormulaRuns no da ningún texto, dejar el TeX literal.

### 36. [CORREGIDO] Una barra vertical en un enlace o imagen dentro de una tabla parte la celda al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:282`, `src/markdown/linktargets.cpp:293`

**Caso.** En una celda, `[x](u "a \| b")`. Obtenido: `[x](u "a | b")`; al reabrir, la celda se parte, el enlace se convierte en texto y se pierde la última celda de la fila. Esperado: se conserva `\|`.

**Comprobación.** Reproducido con DocumentIo: `|[x](u "a \| b")|fin|` -> `|[x](u "a | b")|fin|`. Al segundo guardado queda `|\[x](u "a|b")|`: el enlace es texto y la celda `fin` se ha perdido. Igual con el título de una imagen.
Causa: escapeTargets (linktargets.cpp) no escapa `|` en ninguna propiedad.
Ampliación: también pasa con el DESTINO, más probable que el título. `|[x](http://e.com/a\|b)|fin|` -> `[x](http://e.com/a|b)` y al segundo guardado se pierde `fin`. En el texto alternativo de una imagen la barra también sale sin escapar (`![x | y](i.png)`): este programa lo relee igual, pero en GFM parte la celda.
Es pérdida de datos en un caso poco habitual (`|` dentro de un título o URL en una tabla).

**Arreglo propuesto.** En escapeTargets, si el bloque está en una tabla, poner `\|` en toolTip, anchorHref, ImageName, ImageTitle e ImageAltText.

**También visto como:** Un | en la dirección, el título o el texto alternativo de un enlace o imagen dentro de una celda se guarda sin escapar y rompe la fila.

### 37. [CORREGIDO] La negrita escrita con __ que contiene código, fórmulas u otros formatos se convierte en cursiva

**Gravedad:** alta · **Dónde:** `src/markdown/emphasis.cpp:528`

**Caso.** `__a* b__` se guarda como `*a b*\*`: la negrita pasa a cursiva, y el asterisco se va al final. Es habitual en documentación de C: `__void sendData(const char*, int)__` → `*void sendData(const char, int)*\*`, con la firma cambiada. Esperado: `**a\* b**`.

**Comprobación.** Reproducido: «__a* b__» se guarda «*a b*\*», y «__void sendData(const char*, int)__» se guarda «*void sendData(const char, int)*\*». La causa es del programa: withStrongStars (emphasis.cpp) cambia `__` por `**` y su expresión solo descarta `**` y `__` dentro. mdrender::protect entrega «**a* b**», que en CommonMark ya no es negrita. Qt con el fuente original sí conserva el texto. El esperado es correcto: «__a* b__» es <strong>a* b</strong>. Subo la gravedad a alta: además de negrita a cursiva, el asterisco se quita de su sitio y aparece al final, así que cambia el contenido (una firma de C queda sin el puntero). La equivalencia `__a__` → `**a**` que se da por buena no cubre esto.

**Arreglo propuesto.** Escapar con mdsigns los `*` sueltos que haya dentro al hacer el cambio, o no hacerlo si hay alguno sin pareja.

**También visto como:** `__…__` con código, fórmula, asterisco o negrita dentro, y `___texto___`, pierden la negrita y quedan en cursiva.

### 38. [CORREGIDO] Los comentarios y las definiciones de enlace sin usar se borran del archivo al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:199`

**Caso.** `[//]: # (nota)` y `[pendiente]: http://e.com`, con texto debajo. Obtenido al guardar: solo el texto. Esperado: que se conserven, o al menos que se avise; es la forma habitual de poner un comentario oculto en Markdown.

**Comprobación.** Reproducido con DocumentIo: `[//]: # (nota)`, `[pendiente]: http://e.com` y `Texto` -> solo `Texto`. También se borran `[comment]: <> (Esto es un comentario)` y `[//]: # "otro"`. El documento no figura como modificado al abrir y nada avisa.
Causa: md4c consume las definiciones sin emitir nada y ninguna pasada de protección las recoge. Las que sí se usan se escriben en su sitio.
No está como pendiente ni dado por bueno: ERRORES-DETECTADOS.md solo acepta «enlaces por referencia escritos en su sitio», y CLAUDE.md no lo menciona como limitación.
Se sube a alta: es texto escrito por el usuario que se pierde del archivo, de forma definitiva, al guardar cualquier otro cambio, y `[//]: # (…)` es la forma conocida de poner comentarios en Markdown. No afecta a lo que se ve del documento, por lo que no llega a crítica.

**Arreglo propuesto.** Antes de setMarkdown, reconocer las definiciones a las que no apunta ninguna referencia y llevarlas como bloque verbatim (mdhtml ya tiene el mecanismo de kRawBlock).

### 39. [CORREGIDO] Una imagen con enlace pierde el enlace según los corchetes o enlaces que tenga delante

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:230`

**Caso.** [`r`](e) [![I](b)](r) se guarda como [`r`](e) ![I](b): el enlace de la imagen desaparece. Esperado: sin cambios. Caso real, README de got: «the popular [`request`](https://github.com/request/request) package is bloated: [![Install size](…)](…)».

**Comprobación.** Reproducido: [`r`](e) [![I](b)](r) se guarda como [`r`](e) ![I](b). Sin las comillas invertidas, o con el código fuera del enlace ([r](e) `c` [![I](b)](r)), se conserva. Pasa también si el código va entre corchetes que no son enlace: [`r`] y [![I](b)](r). Causa verificada en linktargets.cpp: los corchetes se cuentan desde texts.at(next).start, que empieza detrás del último código en línea; el ']' suelto compensa el '[' de la imagen y no se pone kLinkedImage. Se pierde el destino del enlace en silencio. ERRORES-DETECTADOS.md da la imagen con enlace por corregida, pero este caso sigue fallando.

**Arreglo propuesto.** Contar los corchetes desde el principio del párrafo, saltando el código, o llevar una pila y no dejar que el saldo baje de cero.

**También visto como:** Una imagen con enlace pierde el enlace si antes hay un `]` suelto en la línea.

### 40. [CORREGIDO] Al borrar o escribir sobre una fórmula seleccionada, la fórmula reaparece al guardar y se pierde lo escrito

**Gravedad:** alta · **Dónde:** `src/math/formulacontroller.cpp:180`

**Caso.** `ab $x^2+y$ b`: seleccionar desde `ab` hasta la mitad de la fórmula y teclear `z`. Pantalla: `z2+y b`; guardado: `$x^2+y$ b` (la z no está). Seleccionar `2+` dentro de la fórmula y pulsar Supr, Ctrl+X o una letra: en pantalla cambia y al guardar vuelve la fórmula original.

**Comprobación.** Reproducido con `ab $x^2+y$ b`. Seleccionar desde `ab` hasta media fórmula y teclear `z` muestra `z2+y b` y guarda `$x^2+y$ b`: la z se pierde. Seleccionar parte de la fórmula y pulsar Supr, Retroceso, Ctrl+X o una letra cambia la pantalla, y al guardar vuelve la fórmula original. Causa: handleMathKeyPress sale con hasSelection(), y guardPasteAgainstMath solo se llama al pegar. Contradice la atomicidad documentada en CLAUDE.md y en el manual. Lo anotado como corregido en ERRORES-DETECTADOS.md trata el caso sin selección.

**Arreglo propuesto.** Llamar a la misma ampliación de la selección (guardPasteAgainstMath) antes de cualquier tecla que vaya a sustituir o borrar, y también al cortar.

**También visto como:** Seleccionar una fórmula, o parte de ella, y teclear o borrar: la fórmula reaparece al guardar y se pierde lo escrito.

### 41. [CORREGIDO] Pulsar Intro dentro de una fórmula la parte y al guardar sale dos veces

**Gravedad:** alta · **Dónde:** `src/math/formulacontroller.cpp:235`

**Caso.** `a $x^2+y$ b`, cursor entre `x` y `2` (se llega con las flechas) e Intro. Guardado: `a $x^2+y$` y debajo `$x^2+y$ b`. Con Tab o Mayús+Intro lo escrito dentro se ve pero no se guarda.

**Comprobación.** Reproducido con `ab $x^2+y$ b` y el cursor entre x y 2. Intro guarda `ab $x^2+y$` y debajo `$x^2+y$ b`, con la fórmula duplicada. Con Mayús+Intro y Tab se ve el salto o el tabulador en pantalla, pero el archivo no cambia (sin daño real). Causa: la protección de insideMath exige isPrint(), y `\r` y `\t` no lo son. Poco habitual, porque hay que dejar el cursor dentro de la fórmula.

**Arreglo propuesto.** Con insideMath, descartar también Intro, Mayús+Intro y Tab, o sacar antes el cursor al final del grupo.

### 42. [CORREGIDO] Escribir un paréntesis, un corchete o un acento grave sobre una selección borra sus fórmulas, imágenes, enlaces y formatos

**Gravedad:** alta · **Dónde:** `src/editor/autopair.cpp:57`, `src/editor/autopair.cpp:60`

**Caso.** Seleccionar `uno ![a](b.png) fin` y teclear `[`: se guarda `\[uno ￼ fin]`, sin la imagen y con un U+FFFC en el archivo. Con `$\frac{a}{b}$` queda `(uno ￼ fin)`; con `$x^2$`, `(uno x2 fin)`. Un enlace pierde su destino, y la negrita y la cursiva se mezclan. Con dos bloques, el encabezado pasa a ser un elemento de lista.

**Comprobación.** Reproducido seleccionando todo y tecleando el signo. Con imagen se guarda `\[uno \uFFFC fin]`; con `\frac`, `(uno \uFFFC fin)`; con `$x^2$`, `(uno x2 fin)`. El enlace pierde su destino, y la negrita y la cursiva desaparecen. `# uno` más una lista acaba todo como lista. Causa: mdautopair::apply hace insertText(open + selectedText() + close), que aplana la selección. Bajo la gravedad de crítica a alta porque el cambio se ve en pantalla en el momento y se puede deshacer; no es una pérdida silenciosa al guardar. En mi caso la negrita y la cursiva se pierden sin más, no se mezclan. Con texto liso funciona bien.

**Arreglo propuesto.** Insertar solo los signos, primero el del final y luego el del principio, sin reemplazar la selección, como ya hace FormatController::insertHighlight.

**También visto como:** Teclear «(», «[», «{» o un acento grave con texto seleccionado que acaba en fórmula borra el texto; con otro contenido quita el formato.

### 43. [CORREGIDO] Cambiar mayúsculas, aplicar la tipografía u ordenar líneas borra fórmulas, imágenes, enlaces y formatos de la selección

**Gravedad:** alta · **Dónde:** `src/app/mainwindowmenus.cpp:343`, `src/app/mainwindowmenus.cpp:372`

**Caso.** Seleccionar todo y Editar > Transformar texto > MAYÚSCULAS. `uno ![a](b.png) [e](http://x.y) fin` queda `UNO ￼ E FIN`; `uno **dos** *tres* $x^2$ fin`, `UNO DOS TRES X2 FIN`; `# uno`, una lista y una cita quedan como párrafos; una tabla se convierte en líneas sueltas. Tipografía inteligente cambia además lo que hay en código en línea y le quita el formato (`a -- b`).

**Comprobación.** Reproducido con las acciones del menú. MAYÚSCULAS sobre `uno ![a](b.png) [e](http://x.y) fin` guarda `UNO \uFFFC E FIN`; negrita, cursiva y fórmula se quedan en texto plano (`X2`). Minúsculas y Capitalizar pierden la negrita. Una tabla dentro de la selección se convierte en párrafos sueltos. Tipografía inteligente cambia también el código en línea y le quita el formato (`a – b`). Causa: c.insertText(fn(c.selectedText())). Corrección al informe: los bloques toman el formato del último, así que encabezado + lista + cita acaban en mi prueba todos como cita, no como párrafos. Sobre una sola palabra en negrita el formato se conserva. Bajo de crítica a alta porque el daño se ve al instante y se puede deshacer. «Ordenar líneas» usa el mismo patrón insertText(selectedText()) (visto en el código, no ejecutado).

**Arreglo propuesto.** Recorrer los fragmentos de la selección y sustituir el texto de cada uno con su propio formato, saltando objetos (U+FFFC), fórmulas y, en la tipografía, el código. Todo en un beginEditBlock.

**También visto como:** «Ordenar líneas» en el WYSIWYG sustituye las líneas por la fórmula de una de ellas y desmarca las tareas; Transformar texto y Ordenar líneas destruyen las fórmulas y, si la selección acaba en una, se pierde todo el texto seleccionado; Transformar texto y Ordenar líneas borran el texto si la selección acaba en una fórmula, y siempre pierden formato, enlaces, imágenes y encabezados; Transformar texto y Ordenar líneas borran imágenes, fórmulas, enlaces, negritas, encabezados y tablas de la selección.

### 44. [CORREGIDO] Convertir en bloque de código un texto con fórmulas o imágenes las pierde

**Gravedad:** alta · **Dónde:** `src/editor/blockconstructs.cpp:152`, `src/editor/blockconstructs.cpp:258`

**Caso.** `dos **n** $x^2$ y` y Formato > Bloque (Ctrl+Mayús+K): el código queda `dos n x2 y`. Con `$\frac{a}{b}$` o `![alt](x.png)` queda `dos ￼ y`, con un U+FFFC en el archivo. Quitar el bloque no las recupera. Se esperaba el TeX y el Markdown de la imagen.

**Comprobación.** Reproducido con la acción «Bloque»: `dos **n** $x^2$ y` se guarda como código `dos n x2 y`; `$\frac{a}{b}$` y `![alt](x.png)` dejan `dos ￼ y`, con U+FFFC en el archivo. Quitar el bloque no los recupera (`dos n x2 y`, `dos ￼ y`). Causa: CodeBlock::buildReplacement (blockconstructs.cpp) usa selection.selectedText(). La cita va por mdtable::documentMarkdown y su comentario dice que es justo para no destruir fórmulas. Perder la negrita al pasar a código es aceptable; perder el TeX y la ruta de la imagen, no. No figura en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Sacar el texto de una copia en la que las fórmulas se hayan cambiado por `$tex$` y las imágenes por `![alt](ruta)`.

**También visto como:** Convertir en bloque de código una selección con fórmulas pierde el TeX.

### 45. [CORREGIDO] Aplicar código, encabezados, listas, citas o líneas horizontales dentro de una celda rompe la tabla o deja signos sueltos

**Gravedad:** alta · **Dónde:** `src/app/mainwindowinput.cpp:420`, `src/editor/blockconstructs.cpp:111`, `src/editor/formatcontroller.h:75`

**Caso.** Tabla de 2x2, cursor en `c`, Formato > Bloque. Se guarda `|```` / `c|```` / `d|`; al reabrir, la tabla tiene tres filas de datos con los acentos graves como texto y las celdas descolocadas.

**Comprobación.** Reproducido: tabla 2x2, cursor en `c`, acción «Bloque» (habilitada). Se guarda `|```` / `c|```` / `d|`, es decir, la fila partida en varias líneas con los acentos graves dentro. No reabrí este archivo, pero la fila ya no es una fila GFM válida. BlockConstruct::toggle no mira currentTable(), y CodeBlock no redefine toggleInPlace, que es lo que protege a la cita en este caso. Markdown no admite un bloque de código en una celda, así que la acción debe desactivarse.

**Arreglo propuesto.** Desactivar la acción (y no hacer nada en CodeBlock::toggle) si el cursor está en una tabla.

**También visto como:** Órdenes de bloque dentro de una celda: el bloque de código, la regla y los avisos rompen la tabla; encabezados y listas dejan el marcador como texto; Encabezados, listas y reglas se aplican dentro de una celda y se guardan como texto suelto; Las reglas de entrada también actúan dentro de las celdas de una tabla: «> » convierte la tabla entera en cita.

### 46. [CORREGIDO] Escribir «- », «> », «1. » o «# » dentro de un bloque de código aplica formato y estropea el código

**Gravedad:** alta · **Dónde:** `src/app/mainwindowinput.cpp:420`

**Caso.** En un bloque ```sh, teclear `> ` delante de `cd`: la línea sale del código y queda como cita (`> `cd``), con la valla cerrada antes. Escribir `- x`, Intro, `> y`, Intro, `1. z` guarda `- x`, `- > y`, `- 1. z`: las viñetas de la primera línea se añaden a las siguientes. `# comentario` se ve como un título H1 en medio del código.

**Comprobación.** Reproducido con teclas reales en un bloque ```sh. `> ` delante de `cd dos`: el bloque se parte en dos con una cita `> `cd dos`` en medio. `- ` y `1. ` guardan la línea con una línea en blanco añadida detrás, dentro del código. Tecleando `- x`, Intro, `> y`, Intro, `1. z` se guarda `- x`, `- > y`, `- 1. z`. `# ` aplica H1 al bloque: el `#` desaparece de la pantalla, aunque el archivo guarda `# cd dos` correctamente. Causa: applyInputRule solo excluye los encabezados y las listas y no mira BlockCodeFence. Escribir comentarios `# ` en shell o Python, o listas YAML, es uso corriente.

**Arreglo propuesto.** En applyInputRule, devolver false si el bloque tiene BlockCodeFence, BlockCodeLanguage o es de HTML.

**También visto como:** Dentro de un bloque de código, escribir «- », «> », «1. » o «# » aplica formato de Markdown y estropea el código guardado.

### 47. [CORREGIDO] Dar formato dentro de un bloque de código escribe signos de Markdown en el código

**Gravedad:** alta · **Dónde:** `src/editor/formatcontroller.cpp:329`

**Caso.** Seleccionar `cod` dentro de un bloque de código y pulsar Ctrl+B: se guarda `**cod**` dentro del bloque. H2 escribe `## cod`, un enlace `[uno](http://e.com)` y Superíndice `x^2^`. Pasa también sin querer: con Retroceso al principio del párrafo `par **n** fin` que sigue a un bloque, o al pegar HTML dentro, los asteriscos entran en el código (`dospar **n** fin`).

**Comprobación.** Reproducido: Negrita sobre `dos` guarda `cd **dos**` dentro de la valla; H2 (habilitada) guarda `## cd dos`; Superíndice, `cd ^dos^`; pegar HTML `<b>neg</b> x` guarda `dos**neg** x`. Retroceso al principio de `par **n** fin` tras un bloque guarda `dospar **n** fin` en el código. No repetí el caso del enlace; no cambia el veredicto. En una valla esas marcas son texto literal, así que el contenido del código cambia de verdad. Causa: FormatController::updateActions solo desactiva en los encabezados, y la serialización escribe el énfasis también en bloques con BlockCodeFence. El arreglo en la serialización es el que cubre los casos involuntarios (Retroceso y pegar).

**Arreglo propuesto.** Desactivar esas acciones cuando el bloque tiene BlockCodeFence y saltarlo en las selecciones múltiples. Al serializar, quitar el énfasis, los enlaces y el nivel de encabezado de los bloques de código del clon.

### 48. [CORREGIDO] Pegar varias líneas o texto con formato en un bloque de código lo parte o le añade signos de Markdown

**Gravedad:** alta · **Dónde:** `src/editor/focuseditor.cpp:217`

**Caso.** Bloque de código con `uno` y `dos`; cursor tras `uno` y pegar el texto plano `a⏎b`. Se guarda un bloque con `unoa`, un párrafo `` `b` `` y otro bloque con `dos`. Copiar dos líneas del propio código y pegarlas en el mismo bloque también lo parte.

**Comprobación.** Reproducido con Ctrl+V: pegar el texto plano `a⏎b` tras `cd dos` guarda la valla con `cd dosa`, un párrafo `` `b` `` y otra valla con `tres`. Copiar dos líneas del propio código y pegarlas al final del bloque deja la segunda fuera, como `` `cd dos` ``. Pegar una sola línea va bien. «Pegar como texto plano» (Ctrl+Mayús+V) conserva el bloque: sirve de rodeo y apoya el arreglo propuesto. Causa: FocusEditor::insertFromMimeData cae en QTextEdit::insertFromMimeData, y los bloques que este crea no llevan la valla. Pegar varias líneas en un bloque de código es uso muy normal; el texto no se pierde, pero el bloque queda roto.

**Arreglo propuesto.** En insertFromMimeData, si el cursor está en un bloque de código, insertar source->text() con cursor.insertText, que conserva el formato de bloque y de carácter.

**También visto como:** Pegar texto con formato, enlaces o imágenes dentro de un bloque de código escribe la sintaxis de Markdown en el código.

### 49. [CORREGIDO] Pegar una dirección sobre un texto seleccionado escribe corchetes en vez de crear el enlace

**Gravedad:** alta · **Dónde:** `src/editor/insertcontroller.cpp:430`

**Caso.** Seleccionar `dos` y pegar `http://e.com`. El manual dice que el texto queda enlazado. Se guarda `uno \[dos](http://e.com) tres`, texto literal que al reabrir tampoco es un enlace. Si la selección lleva una imagen o una fórmula, además se pierden (`\[uno ￼ tres](...)`).

**Comprobación.** Reproducido con Ctrl+V: seleccionar `dos` y pegar `http://e.com` muestra `[dos](http://e.com)` como texto y guarda `uno \[dos](http://e.com) tres`, que al reabrir tampoco es un enlace (comprobado con rt.cpp). help-app.md:170 y CLAUDE.md prometen que el texto queda enlazado: la función está rota. Con imagen o fórmula en la selección, estas se pierden: `\[uno ￼ tres](...)` y `\[uno x2 tres](...)`. Causa: InsertController::handlePastedUrl inserta el Markdown como texto literal en el WYSIWYG y al guardar se escapa ese corchete. El arreglo propuesto (mergeCharFormat con anchor y anchorHref) es adecuado.

**Arreglo propuesto.** Aplicar a la selección un QTextCharFormat con anchor y anchorHref (mergeCharFormat), sin reinsertar el texto.

**También visto como:** Pegar una URL sobre una selección no crea el enlace: se guarda \[sitio](https://...) escapado; Pegar una URL sobre una selección escribe `[texto](url)` como texto y no crea el enlace.

### 50. [CORREGIDO] Editar un enlace con el cursor dentro inserta otro en medio en vez de cambiarlo

**Gravedad:** alta · **Dónde:** `src/editor/insertcontroller.cpp:117`

**Caso.** `uno [dos](http://a.b) tres`, cursor dentro de `dos`, Ctrl+K. El diálogo sale con el texto vacío y la URL puesta. Aceptar sin tocar nada guarda `[dohttp://a.bs](http://a.b)`; cambiar la URL guarda `[do](http://a.b)<http://e.com>[s](http://a.b)`.

**Comprobación.** Reproducido con la acción real y el cursor dentro de `dos`, sin selección. El diálogo sale con Texto vacío y URL `http://a.b`. Aceptar sin tocar nada guarda `uno [dohttp://a.bs](http://a.b) tres`; cambiar la URL deja `[do](http://a.b)<http://e.com>[s](http://a.b)`. Causa: insertLink lee la URL de currentCharFormat() pero el texto solo de la selección, y con el texto vacío inserta la URL en el cursor. El tooltip de la acción es «Insertar o editar enlace», así que la edición sin seleccionar está rota y estropea el texto. Matiz: si antes se selecciona el enlace entero, sí se edita bien (`[dos](http://e.com)`), y el daño se ve y se puede deshacer.

**Arreglo propuesto.** Sin selección y con current.isAnchor(), ampliar el cursor a todos los fragmentos contiguos con ese destino antes de leer el texto y mostrar el diálogo.

### 51. [CORREGIDO] Al apagar la negrita, la cursiva o el código tras escribir una palabra, la palabra pierde el formato

**Gravedad:** alta · **Dónde:** `src/editor/formatcontroller.cpp:39`

**Caso.** El gesto habitual: `hola `, Ctrl+B, `mundo`, Ctrl+B, ` fin`. Se guarda `hola mundo fin`, sin negrita. Con dos palabras, `hola **mundo** feliz fin`: la última la pierde. Igual con Cursiva, Código y Superíndice, y con el botón o el atajo.

**Comprobación.** Reproducido con teclas y acciones reales: `hola `, Ctrl+B, `mundo`, Ctrl+B, ` fin` guarda `hola mundo fin`. Igual con Ctrl+I, Ctrl+E, Ctrl+U y Ctrl+Shift+X (Subrayado y Tachado también, que el informe no citaba; Superíndice no lo ejecuté, pero usa la misma función). Con `mundo feliz` queda `hola **mundo** feliz fin`. Causa: mergeCharFormatOnSelection hace select(WordUnderCursor) sin selección, y con el cursor al final de la palabra la coge entera y le quita el formato. El comentario habla de «la palabra bajo el cursor», pero también de fijar el formato de lo que se escriba después; el resultado anula el gesto más corriente. Matiz: si se teclea el espacio antes de apagar el formato, funciona (`hola **mundo** fin`), y con selección también.

**Arreglo propuesto.** Aplicarlo a la palabra solo si el cursor está estrictamente dentro de ella. En un borde, cambiar solo el formato de inserción con mergeCurrentCharFormat.

### 52. [CORREGIDO] Lo que se escribe en la línea de una regla horizontal se pierde al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/blockseparators.cpp:32`

**Caso.** `par`, `---`, `fin`: con el cursor en `par`, flecha abajo (queda en la regla) y teclear `hola`. En pantalla se ve `hola` con la raya; se guarda `- - -` y el texto desaparece.

**Comprobación.** Reproducido: archivo `par / --- / fin`, cursor en `par`, flecha abajo (queda en el bloque 1, el de la regla) y teclear `hola`. El documento tiene `par/hola/fin`, pero en disco queda `par`, `- - -`, `fin`: el texto se pierde sin aviso. Un clic a la altura de la regla también deja el cursor en ella. Agravante que el informe no cita: isModified() sigue en false y el título no se marca, porque la serialización no cambia, así que cerrar tampoco pregunta. Causa: el escritor de Qt, ante BlockTrailingHorizontalRulerWidth, escribe solo la regla, y ni el teclado ni la serialización del proyecto miran si ese bloque tiene texto. blockseparators.cpp:32 es solo donde se reconoce el bloque, no el origen. Pulsar Intro en la regla antes de escribir sí conserva el texto. Pérdida de datos, pero en un gesto poco habitual: alta.

**Arreglo propuesto.** Al teclear en un bloque con esa propiedad, abrir antes un párrafo normal. Como red, en el clon que se guarda, separar en dos bloques la regla que tenga texto.

### 53. [CORREGIDO] Los snippets y «Pegar como Markdown» pierden el texto que sigue a un \<algo> y estropean fórmulas, avisos y formatos

**Gravedad:** alta · **Dónde:** `src/app/mainwindowmenus.cpp:315`, `src/editor/editorstack.cpp:1154`, `src/editor/editorstack.cpp:1164`

**Caso.** Snippet ``Sea $x_1$: `a<b>` <c> [^1]``: se inserta hasta `<c>` y lo demás desaparece. Snippet `## a`: queda `**a**`; snippet `> a` / `> b`: la primera línea sale de la cita; snippet de código de dos líneas: la primera queda fuera como `` `a` ``. Pegar como Markdown el HTML `<p>vale &lt;int&gt; y mas</p>` deja solo `vale `.

**Comprobación.** Reproducido con MainWindow real (insertSnippet y la acción «Pegar como Markdown»). Snippet «Usa vector<int> y luego sigue el texto.» deja «Usa vector»; «a <T> b» + dos párrafos deja solo «a » (se pierden también los párrafos siguientes); «uno<br>dos» deja «uno». Pegar como Markdown de <p>vale &lt;int&gt; y mas</p><p>otro</p> deja «vale ». Causa: QTextDocumentFragment::fromMarkdown sin MarkdownNoHTML ni mdrender::protect/renderPasses (editorstack.cpp:1164 y mainwindowmenus.cpp:315). Segundo defecto, confirmado: insertFragment descarta el formato del primer bloque: «## a» queda **a**, la primera línea de una cita sale de ella y la primera de un código queda como `a` fuera de la valla. Matices: con el documento vacío el encabezado sí se conserva; la lista sale bien; las fórmulas quedan como texto $x_1$ en pantalla, pero se guardan bien. El pegado normal de Qt (Ctrl+V) también convierte un <h2> inicial en **Tit**. ALCANCE MAYOR que el del informe: «Insertar > Tabla desde el portapapeles» usa el mismo insertMarkdown (mainwindowmenus.cpp:657); llamando a insertMarkdown con la tabla de tipo,n / vector<int>,1 / map,2, la tabla pierde «<int>», «1», «map» y «2». No está en ERRORES-DETECTADOS.md. Se deshace en un paso.

**Arreglo propuesto.** Una función común que cargue con mdrender::protect, kMarkdownFeatures y renderPasses, y que tras insertar reponga el formato del primer bloque, como hace EditorStack::replaceBody.

**También visto como:** Snippets, «Pegar como Markdown» y «Tabla desde el portapapeles» pierden el texto que sigue a <algo> y no entienden notas, avisos ni fórmulas; Insertar un snippet, o una tabla desde el portapapeles, en la vista visual pierde todo lo que va detrás de un <algo> y estropea ~ y los avisos; Pegar como Markdown, los snippets, el índice y la tabla desde el portapapeles pierden texto si hay algo entre `<` y `>`; Los snippets y «Pegar como Markdown» no interpretan las fórmulas y las estropean al guardar; El código y los encabezados de un snippet insertado no siguen al zoom ni tienen el aspecto del resto.

### 54. [CORREGIDO] El código en línea pegado gana barras al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/codespanfix.cpp:186`

**Caso.** Cortar o copiar `` `a*b` `` en el editor y pegarlo en otro sitio, o pegar HTML con `<code>a*b_c</code>`: se guarda `` `a\*b` ``, y al reabrir la barra forma parte del código.

**Comprobación.** Reproducido con copy/cut/paste reales del editor y con HTML ajeno: `a*b_c` copiado y pegado se guarda `a\*b_c`; <code>a*b_c</code> de una página, igual. En un code span la barra es literal (CommonMark), así que el contenido cambia. Causa: el HTML del portapapeles vuelve sin FontFixedPitch, mdcodespan::replaceWithSentinels (codespanfix.cpp:186) se salta el fragmento y lo escribe Qt, que escapa. Acotación: solo ocurre si el código lleva algo que Qt escape: `*`, `\` (`C:\\x\n` duplica todas sus barras), `[` (`a[0]*2` -> `a\[0]*2`), `#` inicial (`\#include`). foo_bar, a_b_c, std::vector<int>, $HOME y x salen bien. En pantalla se ve correcto, así que la alteración es silenciosa hasta reabrir.

**Arreglo propuesto.** Al pegar, poner fontFixedPitch a los fragmentos cuya familia sea monoespaciada, o reconocer también la familia en el guardado con un mismo criterio para todos los módulos.

### 55. [CORREGIDO] Teclear «> » dentro de una cita la quita entera y puede unir su texto con el siguiente

**Gravedad:** alta · **Dónde:** `src/app/mainwindowinput.cpp:439`

**Caso.** En `> uno`, Intro y `> dos`: la cita desaparece y se guarda `unodos` en un solo párrafo. Con `> uno` / `> dos`, teclear `> ` delante de `dos` quita la cita de los dos. Se esperaba una cita anidada, o al menos que no se quitara.

**Comprobación.** Reproducido tecleando con eventos reales. `> uno`, Intro, `> `: la cita desaparece y el párrafo recién creado se funde con el anterior (queda 1 bloque, cursor tras «uno»); al seguir con «dos» se guarda «unodos». Se da también de forma muy natural en un documento vacío: teclear «> uno⏎> dos⏎> tres» da «unodos» y «> tres». Con `> uno`/`> dos`(/`> tres`), `> ` delante del último quita la cita a todos. Causa: applyInputRule solo excluye encabezados y listas; toggleBlockquote alterna y abarca toda la cita, y la rama que reescribe el fragmento pasa por Markdown recortado (trimmed), con lo que pierde el párrafo vacío final. La unión es por tanto también un defecto de BlockConstruct::toggle al quitar una cita que termina en un párrafo vacío. El comentario del código declara que se quiere evitar justo este «toggle no deseado». No se pierden letras y un Ctrl+Z inmediato recupera la cita (con `>` literal).

**Arreglo propuesto.** En la regla de entrada, no aplicar Quote si el bloque ya tiene BlockQuoteLevel, o subir el nivel en lugar de alternar.

### 56. [CORREGIDO] Pegar una tabla o crearla desde el portapapeles dentro de una celda estropea las dos tablas al guardar

**Gravedad:** alta · **Dónde:** `src/app/mainwindowmenus.cpp:650`, `src/editor/editorstack.cpp:1164`, `src/editor/focuseditor.cpp:217`

**Caso.** Seleccionar una fila (uno|x|p), Ctrl+C, poner el cursor en una celda de otra tabla (o de la misma) y Ctrl+V. También al pegar una tabla de una hoja de cálculo o de una web con el cursor en una celda. Esperado: repartir las celdas o pegar el texto plano; Insertar > Tabla ya avisa y no lo permite.

**Comprobación.** Copiar con Ctrl+C la fila uno|x|p y pegarla con Ctrl+V en la celda «1» de otra tabla guarda «|1  |\n|uno|x|p|\n|---|---|---|\n\n  |2 |»; al reabrir, la separadora pasa a ser una fila de datos (\---|\---), «p» y «2» quedan como párrafos sueltos fuera y la tabla está rota. Con una <table> HTML en el portapapeles (web u hoja de cálculo) pasa lo mismo, y además el texto de la celda vecina sale partido con espacios («imp  orta         nte») y la fila siguiente queda fuera de la tabla. Causa: insertFromMimeData deja que Qt inserte una QTextTable anidada, lo que Insertar > Tabla evita a propósito. Gravedad rebajada a alta: el destrozo es visible al reabrir y el texto sobrevive casi todo, aunque descolocado; es menos corriente que el index 0.

**Arreglo propuesto.** En insertFromMimeData, si textCursor().currentTable() y el contenido trae una tabla (o cualquier bloque), repartirlo por las celdas a partir de la actual o insertarlo como texto en línea.

**También visto como:** Insertar > Tabla desde el portapapeles con el cursor en una celda anida la tabla y corrompe las dos; «Tabla desde el portapapeles» y pegar una tabla dentro de una celda crean una tabla anidada que se guarda rota.

### 57. [CORREGIDO] En una tabla citada, un signo de dólar y una fórmula en la celda siguiente se unen en una sola celda

**Gravedad:** alta · **Dónde:** `src/math/mathblocks.cpp:217`

**Caso.** Abrir y guardar «> |A|B|\n> |---|---|\n> |$5|$x$|». Resultado: «> |$5\|$x$| |». Esperado: sin cambios, que es lo que pasa sin la cita. Con tres columnas (|$5|$x$|$y$|) las tres acaban en la primera celda.

**Comprobación.** Abrir y guardar «> |A|B| / > |---|---| / > |$5|$x$|» da «> |$5\|$x$| |»; sin cita queda bien. Con tres columnas las tres celdas acaban en la primera. Causa: findMath llama a mdtablescan::cellCount(line) con el «> » delante, que cuenta como una celda más; 3 > 2 deja la lista de barras vacía y la fórmula cruza celdas. mdtablescan::columns y protect sí quitan el prefijo. El alcance es mayor que el del informe: no hace falta ninguna fórmula, bastan dos precios: «> |$5|$6|» se guarda «> |$5\|$6| |», y «> |5$|6$|» igual. Es el caso [CORREGIDO] de «Dos celdas de una tabla se unían si las dos llevaban un $», que sigue ocurriendo en tablas citadas (y previsiblemente en las de los avisos, que son citas).

**Arreglo propuesto.** Contar las celdas sin el prefijo de cita (mdfence::quotePrefixLen), como hacen mdtablescan::columns y protect.

### 58. [CORREGIDO] Un acento grave escapado delante de una fórmula hace que esta se guarde estropeada

**Gravedad:** alta · **Dónde:** `src/math/mathblocks.cpp:31`

**Caso.** Abrir y guardar «usa \` y $\frac{a}{b}$ con `c`». Resultado: «$\\frac{a}{b}$», otra fórmula (salto de línea y «frac»). También entre celdas (|\`|$\frac{a}{b}$|`c`|) y con «\`$\alpha$\`».

**Comprobación.** Reproducido con archivos propios y la vía de carga y guardado del programa (setMarkdownWithExtensions + documentMarkdown). «usa \` y $\frac{a}{b}$ con `c`» se guarda como «$\\frac{a}{b}$». También ocurre entre celdas («|\`|$\frac{a}{b}$|`c`|») y con «\` y $\alpha$ y \`». Controles: sin el \` inicial, o sin otro acento grave detrás, la fórmula se conserva. Causa: inlineCodeRanges (mathblocks.cpp:31) no mira si el acento grave que abre está escapado, ni separa celdas, así que da la fórmula por código y no la protege. En CommonMark un \` no abre código. Caso mínimo: \` + fórmula con barra + otro acento grave en la misma línea. El daño ocurre en el primer guardado y luego queda estable. No está en ERRORES-DETECTADOS.md. Es alta y no crítica porque hace falta un acento escapado.

**Arreglo propuesto.** En inlineCodeRanges, saltar el ` precedido de un número impar de barras y no cruzar celdas; o usar los mismos rangos que mdcodespan.

### 59. [CORREGIDO] Una tabla pegada o importada con celdas combinadas o tablas anidadas se guarda con los datos en otra columna

**Gravedad:** alta · **Dónde:** `src/markdown/richpaste.cpp:29`, `src/markdown/tableedit.cpp:508`

**Caso.** Pegar de una web o de una hoja de cálculo una tabla con rowspan (1 abarca dos filas; 2|3 y 5|6 al lado) y guardar. La segunda fila sale |5|6|: al reabrir, 5 está en la primera columna, 6 en la segunda y la tercera vacía. Esperado: | |5|6| o repetir el 1, como al ordenar.

**Comprobación.** Reproducido con QTextEdit::paste() en la ventana real y un HTML con <td rowspan=2>. En pantalla se ve bien (la segunda fila es ^|5|6), pero se guarda «|5|6|» y al reabrir queda [5][6][]: datos bajo otra cabecera, sin aviso. Causa: Qt no escribe la celda cubierta por un rowspan y documentMarkdown no divide las combinadas. El colspan sí sale bien («|1||3|»), así que solo falla el vertical. «Editar > Pegar como Markdown» falla igual, porque pasa por la misma función, aunque ahí el desplazamiento ya se ve al pegar. No es lo mismo que el error corregido de sortByColumn (línea 443), que solo arregló la ordenación. No se pierde texto, pero sí a qué columna pertenece.

**Arreglo propuesto.** En el clon de documentMarkdown, dividir las celdas combinadas (splitCell) antes de serializar, como ya hace TableController::sortByColumn.

**También visto como:** Las tablas HTML con celdas combinadas mueven los datos a otra columna, y las anidadas salen deshechas.

### 60. [CORREGIDO] Al crear una tabla desde el portapapeles, los signos de los datos se toman por formato y se pierden trozos

**Gravedad:** alta · **Dónde:** `src/editor/editorstack.cpp:1164`, `src/markdown/csvtable.cpp:16`

**Caso.** Portapapeles «a\tb\n<b>x</b>\tList<int>»: la segunda celda queda «List» (se pierde «<int>») y la primera, x en negrita. «1*2*3» queda «123» con el 2 en cursiva; «H~2~O», tachado (H~~2~~O). Las fórmulas pegadas quedan como texto hasta reabrir. Esperado: los datos tal cual.

**Comprobación.** Reproducido con la acción real del menú: «List<int>» queda «List», «<b>x</b>» queda x en negrita, «1*2*3» queda 123 con cursiva, «H~2~O» queda tachado y «$x^2$» se ve como texto hasta reabrir (INESTABLE). snake_case y mi_var_x salen bien. Causa: insertMarkdown usa QTextDocumentFragment::fromMarkdown(markdown) con las opciones por defecto, sin MarkdownNoHTML ni el pipeline mdrender, justo lo que CLAUDE.md señala como pérdida de datos. Con los snippets, que comparten la función, es peor de lo que dice el informe: «Pulsa <kbd>Ctrl</kbd> y List<int> con $x^2$» inserta solo «Pulsa `Ctrl` y List», es decir, pierde también TODO lo que va detrás de <int>. Matiz: en un snippet interpretar el Markdown es lo correcto; en los datos del portapapeles, no.

**Arreglo propuesto.** Insertar los datos del CSV como texto (crear la QTextTable y rellenar las celdas con insertText), y que insertMarkdown pase por mdrender::protect + kMarkdownFeatures + renderPasses.

**También visto como:** Tabla desde el portapapeles inserta como formato lo que es texto de la celda, y una barra invertida antes de `|` descoloca la fila; Tabla desde el portapapeles: una barra invertida delante de | parte la celda y se pierde el resto.

### 61. [CORREGIDO] Un acento grave suelto en dos celdas de la misma fila las une

**Gravedad:** alta · **Dónde:** `src/markdown/tablescan.cpp:113`

**Caso.** Abrir y guardar «|A|B|\n|---|---|\n|tecla `|otra `|\n|uno|dos|». Para GitHub son dos celdas (primero se parten las celdas). Se guarda «|tecla `\|otra `|   |»: las dos juntas y la segunda vacía. Con tres columnas, |`|`$x$`|z| pasa a «|`\|`$x$\`|z| |».

**Comprobación.** Reproducido por la vía real (DocumentIo load/write). '|tecla `|otra `|' se guarda '|tecla `\|otra `|   |', y ya en pantalla la celda 0 es 'tecla |otra ' (en código) y la 1 está vacía. El esperado es correcto: en GFM las celdas se parten antes que el código; markdown-it y pandoc (commonmark_x) dan dos celdas, 'tecla `' y 'otra `'. Pasa también con '|`a|b`|', '|``|dos|``|' y '|`|x|`|' (las tres celdas quedan en una). Casos sanos: con los acentos escapados (\`), o con uno solo en la fila aunque haya otro en la fila siguiente, sale bien. Correcciones: el texto no desaparece, pero las celdas se funden y al guardar queda definitivo en el archivo. La inestabilidad es solo de relleno ('||' pasa a '| |' en el segundo guardado); el tercero ya no cambia. Con $x$ en medio mi salida es '`\|$x$\|`', no la que cita el informe. El arreglo propuesto es razonable: escapar en mdtablescan::protect los grupos de acentos que no cierran, con la misma longitud, dentro de su celda. La entrada corregida de ERRORES-DETECTADOS.md solo cubre $, ^ y ~.

**Arreglo propuesto.** En protect, escapar en cada celda los acentos graves que no se cierran dentro de ella.

### 62. [EN PARTE] Dos $$ sueltos en párrafos o código distintos se toman por una fórmula y destrozan el documento al guardar

**Lo que queda.** `Usa $$ y $$ aquí` sigue siendo una fórmula, tanto si «y» es la conjunción como si es la variable; lo mismo con una o dos letras a cada lado de una línea en blanco. Al revés, en mitad de una frase y separadas por espacios, siguen como texto las palabras sin ningún signo o solo con puntuación corriente: `$$ area total $$`, `$$ velocidad $$`, `$$ alfa, beta $$`. Tienen la misma forma que `echo $$ para verlo $$`. El archivo se guarda igual en todos los casos.

**Gravedad:** alta · **Dónde:** `src/math/mathblocks.cpp:254`

**Caso.** Documento sobre shell: «El PID es $$ en bash.», línea en blanco, una valla sh con `kill $$`, y «fin». Al abrirlo desaparecen los `$$` y todo lo de en medio, valla incluida, se toma por una fórmula. Al guardar, el texto queda triplicado, el código sin cerrar y «fin» dentro de una valla. Igual con dos `$$` en párrafos distintos de prosa.

**Comprobación.** Reproducido con apertura, una tecla y guardado. «El PID es $$ en bash.» + valla sh con `kill $$` + «fin»: los `$$` desaparecen de pantalla, el texto intermedio se triplica en el archivo, la valla queda rota y «fin» acaba dentro de código; al segundo guardado crece otra vez. Dos `$$` en párrafos distintos de prosa: duplicado. Controles: un solo `$$` en prosa, `$$` solo dentro de código, o prosa más `$$` en código en línea se conservan. Causa: en findMath un `$$` sin cierre en su línea, aunque esté en mitad de la prosa, fija openStart, y desde ahí no se consideran líneas en blanco ni vallas hasta el siguiente `$$`. Una fórmula no puede cruzar bloques, así que el esperado es correcto. La entrada [CORREGIDO] de ERRORES-DETECTADOS.md:402 menciona «`$$` sin cierre en su línea», pero solo se arregló `$$$$`: este caso sigue ocurriendo. La multiplicación se debe al index 0; la fusión de párrafos es un fallo propio.

**Arreglo propuesto.** Admitir la apertura multilínea solo si `$$` es lo primero de la línea (tras la sangría, el marcador de lista o el de cita) o si lo que le sigue no es prosa, y abandonarla al llegar a una línea en blanco seguida de otro bloque, a una valla o a un cambio de nivel de cita, reanudando la búsqueda tras el `$$` descartado.

### 63. [CORREGIDO] Una fórmula escrita o pegada como texto se guarda con barras de más y al reabrir sale rota

**Gravedad:** alta · **Dónde:** `src/markdown/literalescapes.cpp:211`

**Caso.** En la vista WYSIWYG escribir `$\frac{1}{2}$` o `$a \alpha b$` (o pegarlo como texto). Se guarda `$\\frac{1}{2}$`. Al reabrir ya no es el texto que se tecleó ni la fórmula: se ve « frac12» y «a  alpha b». Esperado: escapar también los `$` para que siga siendo texto, o guardar el TeX sin duplicar las barras. `$x_1$` tecleado pasa a fórmula al reabrir.

**Comprobación.** Reproducido tecleando con QTest y pegando texto con paste(). `$\frac{1}{2}$` tecleado queda en disco como `$\\frac{1}{2}$` y al reabrir es una fórmula con TeX `\\frac{1}{2}` que se ve ` frac12`. `$a \alpha b$` se ve `a  alpha b`. También sin TeX: `Vale $5 y luego 6$ fin` y `$HOME y $PATH$` tecleados se reabren como fórmula y pierden dólares en la vista. Causa: mdescape::replaceWithSentinels/appendAmbiguous no escapa los `$` del texto que findMath tomaría por delimitadores, y Qt duplica las barras. Contradice la intención documentada de mdescape (gana la barra lo tecleado que al reabrir sería otra cosa). El archivo queda mal también para GitHub o Pandoc. Es la forma natural de escribir una fórmula, y hay que corregirla a mano; alta es correcta. No está en la lista de conocidos.

**Arreglo propuesto.** Incluir en mdescape los `$` del texto que findMath tomaría por delimitadores, escribiéndolos como `\$`. Mejor aún, convertir en fórmula lo tecleado al cerrar el `$`, y dejar el escape para el resto.

### 64. [CORREGIDO] El diálogo de fórmulas acepta fórmulas que luego no se pueden volver a leer

**Gravedad:** alta · **Dónde:** `src/math/formulacontroller.cpp:97`

**Caso.** Insertar > Fórmula, tipo «En línea»: escribir `\frac{a}{b} +`, Intro, `b` y Aceptar (el campo es multilínea). Se ve bien, pero se guarda `$` … salto … `$`. Al reabrir ya no es fórmula, y el siguiente guardado la deja en `$\\frac{a}{b} + b$`. Escribir `$x^2$` con sus dólares, en tipo bloque, guarda `$$$$x^2$$$$`, que no es fórmula. Una barra al final (`x\`) guarda `$x\$`, que no cierra.

**Comprobación.** Reproducido con el diálogo real, tecleando (Intro incluido) y pulsando Aceptar. En línea `\frac{a}{b} +⏎b`: disco `$\frac{a}{b} +⏎b$`, reabre como texto y el segundo guardado da `$\\frac{a}{b} + b$`. En línea `a +⏎b` (sin 2D): además se guarda DOS veces. `$$x^2$$` en tipo bloque: disco `$$$$x^2$$$$`, sin fórmula al reabrir. `x\`: disco `$x\$`, reabre como el texto `$x$`. Correcciones: `$x^2$` (un dólar) en tipo bloque guarda `$$$x^2$$$` y no `$$$$…`; reabre como fórmula `$x^2`, también mal. `$x^2$` en línea guarda `$$x^2$$` y pasa a bloque. El manual dice que `$...$` debe cerrar en la misma línea, pero el diálogo no lo impide ni avisa. Causa: askFormula solo hace trimmed(). HALLAZGO APARTE, más grave (critica) y no incluido en estos informes: una fórmula de bloque multilínea sin 2D se duplica en CADA guardado. Mínimo: `$$⏎a + b⏎= c⏎$$`, abrir y guardar da 2 copias y otra vez, 4. También en una lista: `- a`, `  $$`, `  x + 1`, `  $$`. Causa: el salto del run crea otro bloque al insertarse y forEachMathGroup hace flush() en cada cambio de bloque, así que salen varios grupos con el TeX entero. No está en ERRORES-DETECTADOS.md (líneas 201-405 tratan otros casos).

**Arreglo propuesto.** Al aceptar, quitar los delimitadores `$`/`$$` que envuelvan el texto, cambiar los saltos por espacios si es en línea y comprobar con findMath(wrapTex(tex, block)) que se obtiene un único span con ese mismo contenido. Si no, avisar sin cerrar el diálogo.

### 65. [CORREGIDO] Un borrador recién recuperado no se vuelve a guardar hasta que se teclea: otro cierre inesperado lo pierde

**Gravedad:** alta · **Dónde:** `src/io/filecontroller.cpp:55`

**Caso.** La aplicación se cae con cambios sin guardar. Se reabre y se pulsa «Recuperar». El usuario lo lee sin teclear y hay otra caída o un corte de luz. Obtenido: no queda ningún borrador y el trabajo se pierde. Esperado: lo recuperado sigue respaldado; el comentario de startSession dice que los recuperados «se re-autoguardan ya bajo el slot nuevo».

**Comprobación.** Reproducido por la vía real: borrador en disco, startSession("") y pulsar «Recuperar» en el diálogo. El documento queda recuperado y modificado=1, pero tras 6,5 s sin teclear hay 0 borradores; al teclear una letra vuelve a haber 1. Causa: startSession borra los borradores viejos con removeDraft y luego startAutosave() pone m_autosaveDirty=false, así que autosaveDraft() no hace nada hasta el siguiente textChanged. El comentario del código afirma lo contrario («se re-autoguardan ya bajo el slot nuevo»). Hacen falta dos cierres anómalos sin teclear entre medias: poco habitual, por eso alta. Corrección: basta con m_autosaveDirty = isModified(), aunque quedaría una ventana de 5 s; mejor guardar antes de borrar el viejo.

**Arreglo propuesto.** Guardar el borrador en el slot nuevo dentro de loadRecoveredDraft, antes de borrar el viejo. En startAutosave(), dejar m_autosaveDirty = isModified() en vez de false.

### 66. [CORREGIDO] Al recuperar un borrador se pierden los metadatos del principio del documento

**Gravedad:** alta · **Dónde:** `src/io/filecontroller.cpp:293`, `src/io/filecontroller.cpp:59`

**Caso.** Documento nuevo desde una plantilla propia con front matter, o importado con Pandoc (que genera uno con title y lang). Se autoguarda, hay una caída, se recupera y se guarda. Obtenido: solo el cuerpo. Esperado: el front matter y el cuerpo. Ocurre también si el archivo original se ha borrado o movido.

**Comprobación.** Reproducido de dos formas. (a) loadFromString con front matter en la pestaña inicial, autoguardado, recuperación con el diálogo real y guardado: el disco queda solo con «CuerpoZ». (b) d.md con front matter abierto al arrancar, editado, archivo borrado, recuperación y guardado: se pierde «title: T»; si el archivo sigue existiendo se conserva. Causa: currentBody()/autosaveDraft no incluyen frontMatter() y loadUntitledBody hace reset(), que lo vacía. Corrección al informe: plantilla e importación siempre abren pestaña con addTab(), que hoy no se autoguarda (index 0), así que esos dos ejemplos no llegan a tener borrador; aflorarán al corregir el 0. Hoy es alcanzable con el archivo original borrado, movido o en un medio desmontado. Poco habitual y solo se pierden los metadatos: es el límite inferior de alta.

**Arreglo propuesto.** Guardar en el borrador el front matter delante del cuerpo, como hace saveAsTemplate, y separarlo al recuperar (loadFromString en los documentos sin archivo; en los que tienen archivo, quitarlo antes de restoreBody).

**También visto como:** El borrador de un documento sin título pierde el front matter al recuperarlo.

### 67. [CORREGIDO] Los metadatos escritos en la vista de código se convierten en una raya y un encabezado al guardar

**Gravedad:** alta · **Dónde:** `src/view/splitviewcontroller.cpp:310`

**Caso.** Abrir a.md con «# Hola», pasar a la vista de fuente, escribir al principio «---», «title: Mi informe», «---» y una línea en blanco, y guardar. Obtenido en disco: «- - -\n## title: Mi informe\n\n# Hola». Con varias claves, además, se juntan en una línea («## title: Informe lang: es»). Esperado: el front matter tal como se escribió. La vista de fuente es la única forma de añadirlo desde el programa.

**Comprobación.** Reproducido tecleando en el editor de fuente de h.md («# Hola») «---», «title: Mi informe», «lang: es», «---» y línea en blanco, y llamando a FileController::save(). En disco: «- - -\n## title: Mi informe lang: es\n\n# Hola». Causa: commitSourceToDocument pasa el texto entero a setBodyMarkdown sin takeFrontMatter; «título + ---» se lee como regla y encabezado setext. El manual (help-markdown.md) explica cómo escribir un front matter y dice que se conserva tal cual, y la vista de fuente es la única vía para añadirlo a mano. No es la limitación documentada («no se edita ni se ve»), que habla del que ya existe. El YAML queda destruido al guardar. Mismo código en la vista dividida (no ejecutado allí).

**Arreglo propuesto.** Al volcar la fuente, si el documento no tiene front matter y el texto empieza por uno, separarlo con takeFrontMatter y dárselo a DocumentIo. Tiene que contar también para isModified().

**También visto como:** El front matter escrito en la vista de fuente se estropea al guardar.

### 68. [CORREGIDO] Los Markdown en UTF-16 o con saltos de línea antiguos se abren corrompidos o en una sola línea

**Gravedad:** alta · **Dónde:** `src/io/documentio.cpp:191`

**Caso.** Abrir un .md guardado en «Unicode» (UTF-16 LE con BOM y CRLF, lo que escribe el Bloc de notas de Windows). Cada salto de línea se convierte en U+0A00 y a veces en U+FFFD, y se unen líneas. Al guardar, el archivo queda así. También se corrompe sin CRLF si hay un carácter con un byte 0x0D, como «č» (U+010D): todo lo que sigue sale en otra escritura. Esperado: «# Titulo\n\nespaña», o el diálogo de conversión, como hace un .txt.

**Comprobación.** Reproducido con openPathInTab y save(): UTF-16LE con BOM y CRLF se abre sin aviso como «Titulo<U+0A00><U+FFFD>», con «ñ» intacta pero las líneas siguientes convertidas en otra escritura («fin» sale como ideogramas), y al guardar esa corrupción queda en disco. Sin CRLF, «abc č def» (U+010D, byte 0x0D) también se corrompe desde ese carácter; UTF-16 con LF y sin bytes 0x0D se abre bien. Causa exacta: QFile con QIODevice::Text elimina los bytes 0x0D antes de decodificar y desalinea las unidades de 16 bits; isUnicodeText da por bueno cualquier BOM UTF-16. literaltext.h dice expresamente que UTF-16/32 con BOM se acepta, luego la intención es leerlo bien. Al abrir el documento ya se ve mal, pero no hay aviso y no aparece como modificado. UTF-16 en .md es poco habitual: alta es correcta.

**Arreglo propuesto.** Leer sin QIODevice::Text, decodificar y normalizar los saltos sobre el texto ya decodificado. Conviene pasar el UTF-16 por el mismo aviso de conversión que los literales, porque hoy se convierte a UTF-8 sin avisar.

**También visto como:** Un Markdown con finales de línea CR pierde todos los saltos: el documento queda en una sola línea; Un .md en UTF-16 sin CRLF también se corrompe si contiene «č» (U+010D) u otro carácter con el byte 0x0D.

### 69. [CORREGIDO] Editar en la vista de código cambia todos los espacios duros del documento por espacios normales

**Gravedad:** alta · **Dónde:** `src/view/splitviewcontroller.cpp:310`

**Caso.** Un .md con «10 km» y « oui » escritos con U+00A0 (lo normal en francés). Pasar a la vista de fuente o a la dividida, teclear una letra en cualquier sitio y guardar. Obtenido: se pierden todos los U+00A0 del archivo, no solo los de la línea tocada. Editando en WYSIWYG se conservan. Esperado: que se conserven igual.

**Comprobación.** Reproducido con «Son 10[NBSP]km y «[NBSP]oui[NBSP]».» y un segundo párrafo: editando en WYSIWYG se conservan todos los U+00A0; tecleando una sola «x» al final en la vista de fuente, y también en la dividida, los tres pasan a espacio normal al guardar, aunque su línea no se tocó. Causa: commitSourceToDocument usa QTextEdit::toPlainText(), que convierte U+00A0 en espacio; CLAUDE.md ya advierte de ello y para los literales se usa mdliteral::textOf. currentBody() hace lo mismo para el borrador en modo fuente (leído, no ejecutado). No es el pendiente de «&nbsp;» de ERRORES-DETECTADOS.md, que trata de la entidad guardada como carácter. Es pérdida silenciosa en todo el documento, pero solo de espacios duros: alta en su límite inferior.

**Arreglo propuesto.** Usar mdliteral::textOf(m_sourceEditor->document()) en vez de toPlainText() en commitSourceToDocument y en FileController::currentBody.

**También visto como:** Editar en la vista de fuente o dividida cambia todos los espacios duros del documento por espacios normales; Al editar en la vista de fuente, o al usar Limpiar Markdown en ella, los espacios duros del documento pasan a ser normales.

### 70. [CORREGIDO] Se puede recuperar un borrador más viejo que el archivo sin saberlo y borrar la versión nueva

**Gravedad:** alta · **Dónde:** `src/io/filecontroller.cpp:347`

**Caso.** El programa se cae con cambios en o.md. El usuario abre o.md desde el explorador: con archivo en la línea de comandos no se ofrecen borradores. Trabaja en él y lo guarda, aquí o con otro editor. Al siguiente arranque sin archivo se ofrece «recuperar» o.md y acepta. Obtenido: el texto viejo tapa el nuevo, y Guardar lo sobrescribe sin ninguna pregunta. Esperado: avisar de que el archivo es posterior al borrador.

**Comprobación.** Reproducido por la vía completa, no llamando a loadRecoveredDraft. Ventana con borrador autoguardado y sin cerrar; segunda ventana con startSession(o.md), que no ofrece el borrador, edita y guarda «trabajo nuevo largo»; tercera con startSession(""). El diálogo solo da el nombre del archivo, sin fechas ni aviso de que o.md es posterior. Al aceptar, el editor muestra la versión vieja, sin nada que deshacer, y save() la escribe con 0 preguntas: el disco queda con el texto viejo y el borrador ya está borrado. Causa: startSession no usa Draft::timestamp, y loadRecoveredDraft (filecontroller.cpp:347) abre el original, con lo que la instantánea de DiskWatcher ya es la versión nueva y la comprobación de save() no salta. Subo a alta porque se pierde trabajo guardado sin aviso, aunque en una secuencia poco habitual y tras aceptar «Recuperar».

**Arreglo propuesto.** En startSession comparar d.timestamp con lastModified() del original. Si el archivo es posterior, decirlo en el diálogo o abrir el borrador como documento aparte sin título.

### 71. [CORREGIDO] Si el archivo vuelve a cambiar con el aviso de cambio en disco abierto, no se respeta la última respuesta

**Gravedad:** alta · **Dónde:** `src/app/mainwindowsession.cpp:270`

**Caso.** Hay cambios sin guardar en c.md y otro programa lo cambia (v2): sale el aviso. Con él abierto, el archivo cambia otra vez (v3). Se pulsa «Recargar» y, antes de aplicarse, aparece un segundo aviso igual. Se pulsa «Conservar los míos». Resultado: se recarga y se pierden los cambios propios. Esperado: que valga la última respuesta.

**Comprobación.** Reproducido con sonda propia sobre el main.cpp real. Se teclea «MIO », el disco pasa a v2 y sale el aviso; con él abierto pasa a v3. Se pulsa Recargar, aparece el segundo aviso, se pulsa «Conservar los míos» y el texto final es «v3»: lo propio se pierde contra la última respuesta. Causa: en onDiskExternalChange, setSuspended(false) (línea 270) ejecuta en el acto checkChange(), que abre el segundo diálogo dentro de la llamada, antes de evaluar clickedButton() del primero; y la recarga vacía el historial de deshacer. Orden contrario, también comprobado (el informe solo lo deducía): Conservar y luego Recargar deja el texto en v3 pero la instantánea en v2 (differsFromDisk=1), así que el siguiente guardado avisará en falso de un cambio ajeno. Poco habitual (dos cambios externos con el diálogo abierto), pero destruye trabajo que se pidió conservar. No está en ERRORES-DETECTADOS.md; lo corregido en onDiskExternalChange es otro caso.

**Arreglo propuesto.** Aplicar la decisión (recargar o setSnapshot) antes de reanudar la vigilancia, o hacer que setSuspended(false) lance la comprobación pendiente en diferido.

**También visto como:** Si el archivo vuelve a cambiar con el aviso «modificado en disco» abierto, sale otro aviso dentro del primero y la última respuesta no se respeta.

### 72. [CORREGIDO] Si otro programa escribe mientras se carga el archivo, guardar borra ese cambio sin preguntar

**Gravedad:** alta · **Dónde:** `src/io/diskwatcher.cpp:47`

**Caso.** Se abre g.md (300 párrafos, 12 KB) y otro programa le añade una línea después de que el editor lo haya leído, pero antes de que termine de interpretarlo. El editor enseña la versión vieja, no avisa ni recarga, y al guardar desaparece lo que escribió el otro. Esperado: recarga o aviso, como con un cambio posterior. La ventana dura lo que la interpretación. Con el binario real, abrir 4000 párrafos (175 KB) tarda unos 1,2 s más que abrir un archivo de una línea.

**Comprobación.** Sonda propia con el main.cpp real y la biblioteca de build/. Un hilo espera con inotify a que el editor cierre su lectura y añade una línea a los N ms. Con 100 párrafos (4 KB) a los 5 ms, 300 (12,8 KB) a los 20 y 50 ms, y 4000 (175 KB) a los 300 ms: el editor no enseña la línea, differsFromDisk()=0, save()=1 sin aviso y la línea desaparece del disco. Con 300 párrafos a los 100 ms ya se detecta, así que la ventana es de decenas de ms en un archivo corriente. Causa: DocumentIo::load lee los bytes y los interpreta; después setCurrentFile emite currentFileChanged y DiskWatcher::watch vuelve a leer el disco en updateSnapshot(), con lo que la referencia no es lo que se cargó. CORRECCIÓN AL INFORME: también ocurre en la recarga automática, que el informe no logró provocar. Otro programa escribe una vez, el editor recarga, y una segunda escritura durante esa recarga se pierde igual (300 párrafos a 20 ms y 1000 a 50 ms: editor sin la línea, difiere=0, guardado sin aviso y línea borrada). Basta con que el otro programa escriba dos veces seguidas. Hace falta coincidencia, por eso no es crítica. No figura en ERRORES-DETECTADOS.md. El arreglo propuesto es válido: usar como instantánea los bytes leídos y volver a comprobar tras empezar a vigilar.

**Arreglo propuesto.** Tomar como instantánea los bytes que DocumentIo leyó o escribió de verdad (pasarlos en la señal o a watch()) y comprobar el disco una vez justo después de empezar a vigilar.

### 73. [CORREGIDO] Abrir un archivo en vista dividida puede dejar vacío el panel de código, y al escribir en él se sobrescribe todo

**Gravedad:** alta · **Dónde:** `src/io/filecontroller.cpp:87`

**Caso.** Documento nuevo vacío, activar Vista dividida, clic en el panel de código y abrir un archivo con Abrir recientes (o soltándolo sobre la ventana). El visual muestra el archivo y el panel de código sigue vacío. Se teclea «hola» en él y se guarda. Obtenido: el archivo en disco contiene solo «hola». Esperado: el panel de código muestra el archivo abierto. Con Nuevo desde plantilla el panel también queda vacío.

**Comprobación.** Reproducido en MainWindow por tres vías reales: openExternalPaths (archivo entregado desde el explorador), la acción de Abrir recientes y soltar el archivo sobre el editor. Documento nuevo vacío, Vista dividida, clic en el panel de código, abrir b.md: el visual muestra el archivo y el código queda ''. Al teclear 'hola' y pulsar Ctrl+S el disco contiene solo 'hola'. Causa: openPathInTab reutiliza la pestaña nueva; onDocumentContentsChanged no arranca el temporizador si el fuente tiene el foco, y nadie llama a refreshSourceFromDocument tras openFile. CORRECCIÓN: lo de 'Nuevo desde plantilla' no ocurre en el programa: la acción llama antes a addTab() y la pestaña nueva sale en WYSIWYG (comprobado: otra pestaña, dividida=false); la sonda del informe llamaba a FileController::newFromTemplate directamente. Gravedad alta y no crítica: exige pestaña vacía sin tocar, vista dividida y foco en el código, el visual enseña enseguida que el contenido ha desaparecido, y hay que guardar.

**Arreglo propuesto.** Llamar a m_split->refreshSourceFromDocument() tras cargar, por ejemplo al recibir DocumentIo::documentLoaded en EditorStack, para que valga para cualquier vía de carga.

### 74. [CORREGIDO] En la vista dividida, el texto arrastrado al panel de código se pierde o hace perder lo que se escriba después

**Gravedad:** alta · **Dónde:** `src/view/splitviewcontroller.cpp:279`

**Caso.** Vista dividida con el foco en el visual. (1) Arrastrar una palabra del visual al panel de código: a los 250 ms la palabra ha desaparecido de los dos paneles. (2) Soltar texto de otro programa en el panel de código, seguir escribiendo en el visual y esperar: se pierde lo soltado. (3) Lo mismo, pero guardando antes de 250 ms: se pierde lo escrito en el visual. Esperado: se conservan las dos cosas.

**Comprobación.** Reproducido con eventos DragEnter/Move/Drop sobre el viewport del fuente con el foco en el visual. El foco no cambia al soltar. (1) Mover 'uno ' del visual al código: a los 250 ms doc y fuente quedan 'dos final' y así se guarda. (2) Soltar 'SOLTADO', escribir 'ESCRITO' en el visual y esperar: disco 'uno dos finalESCRITO', sin SOLTADO. (3) Igual, pero guardando antes de 250 ms: disco 'uno dos SOLTADO final', sin ESCRITO. Control: si solo se suelta y se guarda, se conserva. Causa: onSourceTextChanged pone m_sourceDirty pero no arranca m_syncToDocTimer si m_editor tiene el foco; luego syncSourceFromDocument pisa el fuente, o commitSourceToDocument pisa el documento. Matiz: en (1) el borrado en el origen se simuló con removeSelectedText, que es lo que hace Qt al terminar un arrastre de mover hacia otro widget; (2) y (3) no dependen de esa simulación. Gesto poco habitual, de ahí alta y no crítica.

**Arreglo propuesto.** Si el fuente cambia mientras el foco está en el visual, volcarlo enseguida (commitSourceToDocument conservando el desplazamiento y el cursor) o dar el foco al panel de código al soltar en él.

### 75. [CORREGIDO] Un documento con una imagen que apunta a un archivo sin fin agota la memoria y cierra el programa

**Gravedad:** alta · **Dónde:** `src/view/htmlpage.cpp:44`

**Caso.** Abrir un .html con <img src="/proc/self/pagemap"> (también con @import o background-image), o un .md con ![z](/dev/zero) o ![z](/proc/self/pagemap). Obtenido: la memoria crece sin límite hasta que el proceso aborta. Esperado: la imagen sale como bloqueada o ausente. En HTML, /dev/zero ya está bloqueado; en Markdown no hay ningún filtro.

**Comprobación.** Sonda propia con tope de 3 GB, abriendo con MainWindow::openPathInTab: x.md con ![z](/dev/zero), x.md con ![z](/proc/self/pagemap) y x.html con <img src="/proc/self/pagemap"> acaban en std::bad_alloc y abort (rc 134). Controles: x.html con /dev/zero y x.md con una imagen inexistente abren bien. Causa: isRegularLocalFile solo mira QFileInfo::isFile(), cierto para pagemap (tamaño 0, lectura enorme), y el documento Markdown carga la imagen con QTextDocument::resource() (imageobject.cpp) sin ningún filtro. No probé @import ni background-image. Contradice la intención de CLAUDE.md de leer solo archivos corrientes, que ahí se enuncia para las páginas web; para Markdown no hay protección alguna. Solo pasa con un documento malicioso o muy raro y en sistemas con /dev y /proc; aun así tumba el proceso con todas sus pestañas (el borrador de autoguardado limita la pérdida), y sin tope agotaría la memoria del equipo. Entre media y alta.

**Arreglo propuesto.** Leer con un tope de tamaño (read(límite) en vez de readAll) o rechazar rutas de /proc, /sys y /dev, y aplicar el mismo filtro al documento del editor Markdown.

### 76. [CORREGIDO] Al eliminar un snippet o una plantilla, lo que se escribe después sobrescribe otro distinto

**Gravedad:** alta · **Dónde:** `src/widgets/snippetsdialog.cpp:125`

**Caso.** Insertar > Snippet > Gestionar snippets, con A, B, C y D. Seleccionar A y pulsar Eliminar. La lista marca B, pero los campos enseñan el nombre y el cuerpo de C. Al escribir en el cuerpo y aceptar, B queda con el contenido de C. Si se borra el penúltimo, los campos quedan vacíos y deshabilitados con una entrada seleccionada. En Plantillas de usuario (usertemplatesdialog.cpp:161) pasa lo mismo. Esperado: los campos muestran la entrada seleccionada.

**Comprobación.** Reproducido con SnippetsDialog y UserTemplatesDialog reales, clic en Eliminar y tecleo en el cuerpo. Con A,B,C,D: al borrar A la lista marca B y los campos enseñan C/cC; al teclear X queda B=XcC y se pierde cB. Al borrar B pasa lo mismo con C y D. Al borrar el penúltimo (C), queda D marcado con los campos vacíos y deshabilitados. Al borrar el último va bien. En plantillas ocurre igual. Causa: removeSelected() hace m_snippets.removeAt(i) y después takeItem(i), que emite currentRowChanged con la fila aún sin quitar (i+1); loadSelectionIntoEditors lee m_snippets[i+1] del modelo ya recortado y nada vuelve a cargarlo. El comentario del código («currentRowChanged ya recoloca la selección y refresca los editores») es falso. En snippetsdialog.cpp y usertemplatesdialog.cpp. Caso mínimo: dos entradas o más, y borrar una que no sea la última. Gravedad: bajo de critica a alta, porque exige editar tras borrar, los campos enseñan el nombre equivocado y no afecta a documentos.

**Arreglo propuesto.** En los dos removeSelected(), bloquear las señales de la lista durante removeAt+takeItem y llamar después a loadSelectionIntoEditors().

### 77. [CORREGIDO] Una tarea vacía desaparece al abrir o su casilla salta a otro párrafo

**Gravedad:** alta · **Dónde:** `src/markdown/markdownrender.cpp:1`

**Caso.** 1) Con '- [ ] pan', Intro y guardar: se escribe '- [ ] ', y al reabrir esa tarea ya no está. 2) Abrir '- [ ] \n\ntexto normal\n' da '- [ ] texto normal': el párrafo se convierte en tarea. 3) Abrir '## Hoy\n\n- [ ] \n\n## Notas\n\nx' da '- ## Hoy\n\n## Notas\n\n- [ ] x'. 4) Archivo > Nuevo desde plantilla > Nota diaria: «Pendiente» sale como elemento de lista y sin casilla, en todos los idiomas. Esperado: la tarea vacía se conserva y no afecta a lo demás. El elemento vacío sin casilla ya figura como [CORREGIDO]; con casilla sigue fallando.

**Comprobación.** Reproducidos los cuatro casos. '- [ ] \n\ntexto' se carga como un solo bloque 'texto' en lista y con casilla, y se guarda '- [ ] texto'. '## Hoy / - [ ] / ## Notas / x' da '- ## Hoy\n\n## Notas\n\n- [ ] x'. '- [ ] pan', Intro y guardar escribe bien '- [ ] ', pero al reabrir la tarea vacía ha desaparecido; '- [ ] \n- [ ] dos' pierde la primera. Plantilla Nota diaria (la de español): «Pendiente» queda como h2 dentro de una lista, sin casilla, y se guarda '- ## Pendiente'. El fallo está en la CARGA: el elemento vacío sin casilla ya va bien ('- a\n- \n\ntexto' se conserva) por el relleno de mdseparator::protectItemCode (src/markdown/blockseparators.cpp:228, llamado desde markdownrender.cpp:87), que no contempla '[ ]' o '[x]' sin texto. En GFM estricto '- [ ]' sin contenido es el texto literal '[ ]' en un elemento de lista, no una casilla, pero en ningún caso debe desaparecer ni afectar a otros párrafos; además el propio programa lo escribe. No es una repetición del [CORREGIDO] de los elementos vacíos, sino su variante con casilla. Los demás idiomas de la plantilla no se han ejecutado.

**Arreglo propuesto.** En la carga, poner tras '[ ] ' o '[x] ' sin texto la misma marca de relleno que ya se use para el elemento de lista vacío, y quitarla en renderPasses. En la plantilla, dejar un texto entre corchetes como en las demás.

### 78. [CORREGIDO] Reemplazar saltos de línea en un documento con una tabla borra la tabla y letras de otros párrafos

**Gravedad:** alta · **Dónde:** `src/widgets/findreplacebar.cpp:391`

**Caso.** Vista visual, documento 'Lista:', tabla a/b/c/d, 'fin uno', 'fin dos'. Con Regex, buscar '\n' y reemplazar todo por un espacio: queda 'Lista:   i   no fin dos'; se pierden a, b, c, d y las letras 'f', 'n' y 'u'. Buscar ':\na' y poner ': A' borra la tabla entera (b, c y d incluidas). Esperado: no tocar lo que cruza el borde de una tabla o de una celda. Se puede deshacer.

**Comprobación.** Reproducido en FindReplaceBar sobre la vista visual. Regex '\n' por un espacio con Reemplazar todo da 'Lista:   i   no fin dos' (se pierde la tabla y letras de 'fin uno'). ':\na' por ': A' borra la tabla entera, con b, c y d. 'b\nc' por 'Z' vacía además la celda b y pone Z en la de c. Entre párrafos corrientes ('uno\nfin') funciona bien, así que buscar \n es un uso admitido. Causa: findAll trata como '\n' los límites de celda y de tabla, y replaceAll (findreplacebar.cpp:391) hace un insertText sobre una selección que los cruza: Qt amplía lo que borra y las demás posiciones dejan de valer. Matices: solo con regex que lleve \n explícito y con tabla ('\s+' y '\W+' no cruzaron ni dañaron nada), y Deshacer lo recupera entero. Corrección: replaceOne NO borra la tabla; en mis pruebas (':\na', 'b\nc', 'd\nfin') no cambió nada, porque la selección que devuelve Qt no coincide con la coincidencia; con '\n' solo insertó el reemplazo delante de 'fin uno' sin unir nada. Ahí es un defecto menor. Es alta por los pelos, por ser un caso raro y reversible.

**Arreglo propuesto.** Descartar en replaceAll y replaceOne, igual que las que tocan una fórmula, las coincidencias cuyos extremos estén en distinta celda o tabla (comparar currentTable()/cellAt() de ambos extremos).

### 79. [CORREGIDO] El código de una página web se estropea al importarlo o pegarlo

**Gravedad:** alta · **Dónde:** `src/markdown/richpaste.cpp:29`

**Caso.** Importar, pegar con Ctrl+V o pegar como Markdown `<pre><code>def f():\n    return *a*\n\n    # x\n</code></pre>`. Obtenido: una línea vacía entre cada dos de código y `return \*a\*`, `\# x`. Dentro de un `<li>`, además se añaden números al código: `cod  3`, `igo  4`. En línea, `<code>*.txt</code>` da `` `\*.txt` `` y `<code>C:\dir</code>` da `` `C:\\dir` ``. Esperado: el código tal cual.

**Comprobación.** Reproducido con mdrichpaste::htmlToMarkdown y con Ctrl+V real en la ventana seguido de guardar. El <pre> sale con una línea vacía entre cada dos, `return \*a\*` y `\# x`; en un <li>, `cod  1` / `igo  2`; en línea, `` `\*.txt` `` y `` `C:\\dir` ``. Dentro de código, las barras son literales, así que el código queda cambiado. Causa: el lector de HTML de Qt deja un bloque por línea sin BlockCodeFence (y numerado dentro de una lista), y documentMarkdown los trata como texto. Precisión: los números añadidos cuentan las líneas de ese bloque o lista, no son fijos. Afecta por igual a importar HTML y EPUB (misma función) y a Pegar como Markdown.

**Arreglo propuesto.** En htmlToMarkdown, y al pegar en FocusEditor, normalizar el documento tras setHtml: a cada serie de bloques con nonBreakableLines, ponerle BlockCodeFence y nextFenceId() y sacarla de la lista de numeración; y tratar como código en línea (mdcodespan) los fragmentos de ancho fijo.

### 80. [CORREGIDO] «Limpiar Markdown» cambia signos de las fórmulas y reescribe código y comentarios

**Gravedad:** alta · **Dónde:** `src/markdown/markdowntidy.cpp:108`

**Caso.** Una fórmula `$$`, `x = a`, `+ b`, `$$` pasa a `- b`: cambia el resultado, también desde el WYSIWYG. Un bloque sangrado con `*  x`, varias líneas en blanco y espacios finales queda con `- x` y sin esas líneas. Una valla que empieza en la línea de una viñeta (```- ``` ```) no se reconoce, y su contenido se reescribe. Lo mismo dentro de `<pre>` y `<!-- -->`; en `> ```` se recortan los espacios finales. La ayuda promete que «no toca el interior de los bloques de código».

**Comprobación.** Comprobado con mdtidy::tidy y con la acción Limpiar Markdown en la ventana. Fórmula `$$ / x = a / + b / $$` -> `- b`, también en el WYSIWYG y también con \frac (2D): cambia el signo. Código sangrado `* a` / `+ b` -> `- a` / `- b` y se colapsan sus líneas en blanco. Valla en la línea de la viñeta (`` - ``` ``): su contenido se reescribe, también desde el WYSIWYG. <pre>: `* a` -> `- a`. Valla citada: los espacios finales pasan de 4 a 2. No probé `<!-- -->`, pero el código no distingue HTML. Consecuencia adicional: al no reconocer la apertura `` - ``` ``, el cierre se toma por una apertura y desde ahí se invierte qué es código (en mi prueba, lo siguiente quedó sin limpiar; una valla posterior quedaría como texto). Corrección: los espacios finales de un bloque sangrado no se borran del todo, se recortan a dos. El manual dice que no toca el interior de los bloques de código. La entrada [CORREGIDO] de markdowntidy.cpp:61 es otro caso (longitud de la valla).

**Arreglo propuesto.** Reconocer las vallas con mdfence::Tracker y el código sangrado con mdfence::indentedCode, y dejar intactas las líneas de fórmulas de bloque (mdmath::findMath) y de HTML (mdhtml). Al final, comprobar que el documento cargado es el mismo antes y después.

### 81. [CORREGIDO] Los superíndices y subíndices pegados o importados se pierden al guardar: 10⁶ pasa a 106

**Gravedad:** alta · **Dónde:** `src/editor/focuseditor.cpp:217`, `src/markdown/richpaste.cpp:29`

**Caso.** Documento con `x^2^ y H~2~O`. Copiar el párrafo y pegarlo, o arrastrar «x²» a otro sitio de la línea. Esperado: `x^2^ y H~2~O`. Obtenido en el archivo: `x2 y H2O`. En pantalla el 2 sigue elevado, así que el usuario no ve la pérdida.

**Comprobación.** Visto: `hola x^2^ y H~2~O fin` copiado y pegado, o cortado y pegado en su sitio, se serializa como `x2 y H2O`. mdsupsub::replaceWithSentinels solo mira SupSubProperty (supsub.cpp:176), que el HTML no lleva. El contenido cambia de significado al guardar sin avisar. «Copiar como Markdown» sí lo conserva (`x^2^ y H~2~O`). No comprobé por mi cuenta que en pantalla siga elevado; es coherente con que el HTML de Qt lleve vertical-align.

**Arreglo propuesto.** Al pegar contenido propio, volver a poner SupSubProperty a los fragmentos con verticalAlignment super o sub que no sean fórmula ni nota, o usar el formato propio con Markdown.

**También visto como:** Importar o pegar HTML convierte 10⁶ en 106: se pierden superíndices, subíndices y `<del>`.

### 82. [CORREGIDO] Al importar o pegar un texto que nombra etiquetas HTML, estas se convierten en etiquetas de verdad

**Gravedad:** alta · **Dónde:** `src/markdown/richpaste.cpp:29`

**Caso.** `<p>Usa &lt;b&gt; ... &lt;!-- abre un comentario y &lt;script&gt; un programa</p>` se importa como `Usa <b> ... <!-- abre un comentario y <script> un programa`. El documento guardado, visto en GitHub o con Pandoc, pierde esas palabras, y un `<div>` al empezar el párrafo abre un bloque de HTML. En la página de origen eran texto.

**Comprobación.** Reproducido con sonda propia y con MainWindow real. (a) Lo que dice el informe: htmlToMarkdown (richpaste.cpp:29) da `Usa <b> para negrita y <script> un programa` y `<div> al empezar`. Causa: mdescape::unescapeTags (literalescapes.cpp:280, llamada en tableedit.cpp:552) quita la barra que Qt pone a cada `<` salvo si va marcada con kBackslash. En el documento auxiliar de setHtml nadie la marca, aunque el `<` venía de `&lt;` y es texto seguro. Pandoc (gfm) pierde `<b>` y `<script>`. Dentro del programa la importación se ve bien, porque la carga usa MarkdownNoHTML; el daño aparece en GitHub, Pandoc, etc. No está en ERRORES-DETECTADOS.md; el `&lt;br&gt;` [CORREGIDO] solo cubre la carga de un .md. (b) PEOR, y no está en el informe: «Pegar como Markdown» (Ctrl+Alt+V) en el WYSIWYG PIERDE TEXTO en silencio. mainwindowmenus.cpp:315 inserta con QTextDocumentFragment::fromMarkdown(md) sin MarkdownNoHTML, así que Qt interpreta la etiqueta y se traga lo que sigue. Caso mínimo, disparando la acción real: portapapeles `<p>Usa la etiqueta &lt;b&gt; para la negrita.</p><p>Segundo.</p>` deja solo `Usa la etiqueta `; faltan el resto de la frase y el segundo párrafo. Con `<div> al empezar` + dos párrafos no se pega nada. El pegado normal (insertHtml) lo conserva. Por eso subo la gravedad a alta. EditorStack::insertMarkdown (editorstack.cpp:1164) usa la misma llamada sin NoHTML (visto en el código, sin ejecutar). Corrección: marcar esos `<` como escapados en htmlToMarkdown Y pegar con mdrender::kMarkdownFeatures o el pipeline de mdrender. Matiz: un `<!--` sin cerrar en mitad de un párrafo es texto literal en CommonMark; solo hace daño al empezar línea. Aparte, visto de paso: un .md con `\&lt;b>` (texto literal `&lt;b>`) se guarda como `\\<b>`; cambia el contenido al abrir y guardar.

**Arreglo propuesto.** En htmlToMarkdown, marcar como escapado (la señal de mdescape) cada `<` del documento auxiliar que abra una etiqueta o un comentario, para que se escriba `\<`.

### 83. [CORREGIDO] Añadir una palabra al diccionario en una pestaña borra las añadidas en otra

**Gravedad:** alta · **Dónde:** `src/spell/spellcontroller.cpp:387`

**Caso.** Con dos pestañas abiertas, «Añadir al diccionario» «foobar» en la primera y luego «quxqux» en la segunda. El ajuste guardado queda solo con «quxqux»: «foobar» se pierde y vuelve a subrayarse al reabrir. Además, la palabra añadida (o ignorada) en una pestaña sigue subrayada en las demás. Esperado: el diccionario personal es uno y acumula.

**Comprobación.** Reproducido con el menú contextual real sobre la palabra, en dos pestañas ya abiertas («lang: es»). «Añadir «foobar» al diccionario» en la primera deja el ajuste en «foobar». En la segunda, «foobar» sigue subrayada, y añadir «quxqux» deja el ajuste solo en «quxqux». En una ventana nueva «foobar» vuelve a salir subrayada. Causa: la acción (spellcontroller.cpp, addAct) guarda m_checker.personalWords() de su propio SpellChecker, que solo se carga del ajuste en applyLanguage() (al cargar el documento o cambiar el idioma o el interruptor), y sobrescribe la clave entera. Matiz: solo se pierden las palabras añadidas en otras pestañas (o en otras instancias) después de cargarse la actual; las anteriores se conservan. Es pérdida silenciosa y persistente de datos del usuario, pero no del documento. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Al añadir, leer AppSettings::personalDictionary(), sumar la palabra y guardarla; y avisar a las demás pestañas para que hagan setPersonalWords y rehagan el resaltado (o compartir un solo SpellChecker personal entre pestañas).

### 84. [CORREGIDO] Escribir va a saltos en documentos de más de 50 KB

**Gravedad:** alta · **Dónde:** `src/editor/editorstack.cpp:334`

**Caso.** Abrir un .md corriente de 47 KB (500 secciones con título, párrafo, lista, cita, tabla y código) y escribir una letra. Obtenido: unos 310 ms de interfaz congelada por pulsación (también Enter, deshacer y cada tecla en modo fuente, 157 ms) y 5,8 s para abrirlo. Con 95 KB, 650 ms por tecla; con 1 MB de prosa sencilla, 1,3 s por tecla. Esperado: respuesta inmediata; sin esa conexión, la misma tecla cuesta de 4 a 24 ms.

**Comprobación.** Sonda propia: MainWindow real, openPathInTab, teclas con QTest y TODA la biblioteca con -O2. Medido: README.md 12K = 15 ms por tecla; help-app.md 28K = 31 ms; CLAUDE.md 94K = 84 ms (isModified = 40); documento sintético denso de 500 secciones, 56K = 317 ms (isModified = 157). Con la biblioteca sin optimizar (así compila build.sh/install.sh por defecto, sin CMAKE_BUILD_TYPE): CLAUDE.md 138 ms y el sintético 385 ms. Al desconectar contentsChanged de EditorStack, la misma tecla cuesta 2-6 ms. Causa exacta: editorstack.cpp:334 llama a isModified() (serializa todo con documentMarkdown) y, al llegar la señal, MainWindow::updateTabLabel (mainwindow.cpp:1207) vuelve a llamarlo; por eso la tecla cuesta justo 2 x isModified. En modo fuente también: 43 ms por tecla en CLAUDE.md y 148 en el sintético, una serialización del WYSIWYG que no ha cambiado. En la carga se emiten 7 contentsChanged (contados). Correcciones: «desde 50 KB» solo vale para documentos muy densos en tablas, listas y bloques; con uno real de 94 KB son 85-140 ms, perceptible pero usable, y con uno de 28 KB no se nota. La conexión no explica toda la apertura: sin ella, CLAUDE.md baja de 1204 a 689 ms y el sintético de 5707 a 3897. Gravedad alta solo por los documentos grandes o densos; en los corrientes sería media. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** No comparar en cada contentsChanged: marcar «modificado» al momento y hacer la comparación de verdad con un QTimer de espera (como el esquema), con un intervalo proporcional a lo que tardó. updateTabLabel debe usar el valor que ya trae la señal, no volver a calcularlo. Silenciar la conexión durante load/loadFromString/setBodyMarkdown y emitir una sola vez al final.

### 85. [CORREGIDO] Abrir textos grandes, cambiar de tema o añadir una palabra al diccionario congela la ventana muchos segundos

**Gravedad:** alta · **Dónde:** `src/spell/spellcontroller.cpp:60`

**Caso.** Abrir un .txt de 671 KB con 10000 líneas (un registro): la ventana se congela 23 s. Con 334 KB son 5,5 s y con 879 KB, 38 s. En un .md de 1 MB de prosa, solo esta pasada cuesta 20 s, y se repite al cambiar de tema, activar o desactivar el corrector, cambiar su idioma o usar «Añadir al diccionario» e «Ignorar». Esperado: décimas de segundo.

**Comprobación.** Sonda propia en MainWindow con -O2. Un .txt de registro: 166K abre en 1383 ms, 334K en 5534, 671K en 21757; applyLanguage solo cuesta 1376, 5565 y 22231 ms y se repite en cada llamada. Con la maqueta apagada durante rehighlight(): 11 y 23 ms (166K y 334K), más 2 ms de markContentsDirty. En .md con un enlace por párrafo: 116K = 445 ms, 236K = 1513, 474K = 5338, igual al cambiar de tema; sin maqueta, 115, 237 y 483. La pila de gdb se queda en documentLoaded -> SpellController::applyLanguage -> QSyntaxHighlighter::rehighlight -> markContentsDirty. Correcciones: (1) en Markdown solo es cuadrático si los párrafos llevan formato del resaltador (enlaces, erratas, código); con prosa sin él es lineal: 219K = 232 ms, igual con maqueta que sin ella. CLAUDE.md, 94K, solo 142 ms. (2) En un .txt cambiar de tema NO lo repite (10-17 ms): LiteralHighlighter no depende del tema; sí al abrir, activar el corrector, cambiar su idioma o añadir una palabra. El arreglo propuesto funciona en tiempo; no he comprobado la altura final del documento.

**Arreglo propuesto.** Envolver rehighlight() en los resaltadores: doc->setLayoutEnabled(false); rehighlight(); doc->setLayoutEnabled(true); doc->markContentsDirty(0, doc->characterCount()). Medido: de 4300 a 103 ms con 4000 párrafos. Además, al abrir, fijar el idioma del corrector antes de poner el contenido, para que el resaltado se haga una sola vez.

### 86. [CORREGIDO] Un bloque de código sangrado con tabulador y pegado al texto de una lista se convierte en elementos de lista

**Gravedad:** alta · **Dónde:** `src/markdown/codeblock.cpp:174`

**Caso.** `- a:` y debajo, sin línea en blanco, `<TAB>```ts`, `<TAB>x`, `<TAB>y`, `<TAB>```​`. Obtenido al guardar: `- a:`, `- `x``, `- `y``: el bloque desaparece y cada línea es un elemento con código en línea. En una lista numerada (`2. b:` + código + `**Note:** b`) queda `3.  `x`4.`y`5.**Note:** b`, todo en una línea. Esperado: el bloque de código dentro del elemento. Con espacios en vez de tabulador va bien.

**Comprobación.** Reproducido: '- a:' seguido de '<TAB>```ts', '<TAB>x', '<TAB>y', '<TAB>```' se guarda como '- a:', '- `x`', '- `y`'. Con '2. b:' y un texto detrás queda '3.  `x`4.`y`5.**Note:** b' en una sola línea. Igual dentro de una cita con '~~~'. pandoc -f gfm ve un bloque de código dentro del elemento. Con dos espacios, o con una línea en blanco antes, sale bien. Ya se carga mal (el editor muestra los elementos). Causa: en codeblock.cpp, 'code' exige body.startsWith(' '), así que con tabulador no se pone la línea en blanco que rodea el fallo de Qt. Gravedad: las letras del código se conservan, pero se pierden el bloque, su lenguaje y la estructura; requiere tabulador y valla pegada al texto, poco habitual. Alta y no crítica.

**Arreglo propuesto.** En `protectAdjacentFences`, aceptar también el tabulador en la sangría (`body.at(0).isSpace()`) al decidir `code`.

### 87. [CORREGIDO] Dos notas al pie definidas en líneas seguidas se guardan como una sola

**Gravedad:** alta · **Dónde:** `src/markdown/footnotes.cpp:71`

**Caso.** `a[^1] b[^2]`, línea en blanco, `[^1]: Uno.` y en la línea siguiente `[^2]: Dos.`. Obtenido: `[^1]: Uno. [^2]: Dos.`. La segunda nota deja de existir y su referencia queda como texto. Con notas largas, `[^2]:` cae a final de línea. Esperado: cada definición en su línea. Es la forma habitual de escribirlas.

**Comprobación.** Reproducido: '[^1]: Uno.' y '[^2]: Dos.' en líneas seguidas se cargan ya en un solo párrafo y se guardan como '[^1]: Uno. [^2]: Dos.'. Separadas por una línea en blanco salen bien. pandoc -f gfm reconoce dos notas en el original, y ejemplos/prueba-completa.md (líneas 167-168) las escribe así. protectFootnotes (footnotes.cpp:71) solo cambia el ':' y no separa las líneas. No está en ERRORES-DETECTADOS.md. Gravedad: el texto no se pierde, pero la segunda nota deja de existir como tal y su referencia queda huérfana, y es la forma habitual de escribirlas. Alta: función rota en uso normal, sin pérdida de letras.

**Arreglo propuesto.** En protectFootnotes, dejar una línea en blanco delante de toda definición que siga a una línea de texto (y anotarlo, si se quiere conservar que iban pegadas).

### 88. [CORREGIDO] Una tabla cuya línea separadora tiene menos columnas que la cabecera pierde las que sobran al abrirla

**Gravedad:** alta · **Dónde:** `src/markdown/tablescan.cpp:61`

**Caso.** `| Opción | Qué hace`, `|-----------`, `| -v | Más detalle`. En el editor solo aparecen `Opción` y `-v`, y al guardar queda `|Opción|`, `|---|`, `|\-v    |`: «Qué hace» y «Más detalle» se han perdido. En GitHub es texto normal y se lee todo. Lo mismo con `|a|b|c|` sobre `|---|---|`.

**Comprobación.** Reproducido: '| Opción | Qué hace' / '|-----------' / '| -v | Más detalle' se carga solo con 'Opción' y '-v', y se guarda así: 'Qué hace' y 'Más detalle' desaparecen del archivo. '|a|b|c|' sobre '|---|---|' con '|1|2|3|' pierde 'c' y '3'. La tabla bien formada sale igual. GFM exige el mismo número de celdas en cabecera y separadora; pandoc -f gfm lo da como párrafo con todo el texto. mdtablescan::columns lo sabe (cellCount(header)==cellCount(line)), pero protect no impide que Qt lea una tabla. Pérdida real de texto, con una entrada mal formada y poco habitual: alta es correcta.

**Arreglo propuesto.** En `mdtablescan::protect`, cuando la separadora no tenga las mismas celdas que la cabecera, impedir que Qt la lea como tabla (escapar con mdsigns la separadora o sus barras), o completar la separadora.

### 89. [CORREGIDO] Una insignia escrita por referencia pierde el enlace al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:209`

**Caso.** `[![T]][L]` con `[T]: https://e.com/a.svg` y `[L]: https://e.com`. Obtenido: `![T](https://e.com/a.svg)`, sin enlace. Si además el texto alternativo ocupa dos líneas (`[![Build` / `Status]][L]`), salen tres imágenes: `![Build](a.svg)![ ](a.svg)![Status](a.svg)`. Esperado: `[![T](https://e.com/a.svg)](https://e.com)`.

**Comprobación.** Reproducido: '[![T]][L]' con sus dos definiciones se guarda como '![T](https://e.com/a.svg)', sin enlace; con el texto alternativo en dos líneas salen tres imágenes ('![Build](…)![ ](…)![Status](…)'). '[![T][]][L]' sí se conserva, así que la corrección anterior no cubre la forma abreviada. pandoc -f gfm da una imagen dentro de un enlace. Causa: la expresión de mdlink::protect exige (?=[(\[]) tras el ']' de la imagen, y aquí sigue otro ']'. Se pierde el destino del enlace al guardar.

**Arreglo propuesto.** Aceptar también la imagen abreviada (`![T]` seguida de `]` u otra cosa) cuando `T` esté definida, y ponerle la señal kLinkedImage y el texto alternativo en una pieza.

### 90. [CORREGIDO] Un \< seguido de un enlace o una negrita se guarda como etiqueta y el texto desaparece

**Gravedad:** alta · **Dónde:** `src/markdown/rawhtml.cpp:229`

**Caso.** `Returns: Promise&lt;[Response](#c)&gt; and` se guarda como `Returns: Promise<Response> and`: se pierde el enlace y, en GitHub y en cualquier navegador, también la palabra, porque es una etiqueta. Igual `List&lt;**T**&gt;` → `List<T>`, `<_any_ at m.de>` → `<any at m.de>` y `if a <*b* and c> d` → `if a <b and c> d`. Esperado: `\<` y conservar el formato.

**Comprobación.** Reproducido: 'Promise&lt;[Response](#c)&gt;' se guarda 'Promise<Response>' (el enlace se pierde y la palabra pasa a ser una etiqueta HTML, invisible en un navegador); 'List&lt;**T**&gt;' -> 'List<T>'; 'if a <*b* and c> d' -> 'if a <b and c> d'; 'a <br **b** c> d' -> 'a <br b c> d'. Sin formato por dentro, '&lt;b&gt;' y 'List&lt;T&gt;' se guardan bien con '\<'. Causa: entityRe (rawhtml.cpp:229) solo protege la entidad si le sigue una letra, '/', '!' o '?', y al guardar replaceTags sustituye el tramo por su texto plano porque isPlain no mira enlaces ni énfasis. Corrección al arreglo propuesto: con comillas invertidas ('&lt;`c`&gt;') el resultado es '<`c`>', que se ve igual y no pierde nada; ese caso no hace falta protegerlo.

**Arreglo propuesto.** En isPlain, no dar por etiqueta un tramo que cambia de formato (enlace, negrita, cursiva) por dentro, y escribir entonces `\<`. Proteger también `&lt;` seguido de `[`, `*`, `_` o comillas invertidas.

### 91. [CORREGIDO] Un código en línea partido en dos líneas y con signos de dólar se estropea al guardar

**Gravedad:** alta · **Dónde:** `src/math/mathblocks.cpp:213`

**Caso.** Un párrafo con un código en línea que empieza en una línea y sigue en la siguiente: a `b⏎$c` y `$d` e. Obtenido: a `b ``$c` y `$``d` e, con acentos graves dentro del código. Esperado: el código sin cambios. Caso real: «`lxc restart⏎$NAME` or `lxc restart --project=$PROJECT $NAME`».

**Comprobación.** Reproducido con sonda propia por DocumentIo::load/write, la vía real. Con «a `b⏎$c` y `$d` e» el documento muestra ya al abrir {b ``$c} y {$``d}, y se guarda «a `b ``$c` y `$``d` e». Igual con el caso real de `lxc restart⏎$NAME`. Sin `$` en el código partido («`b⏎c` y `$d`») va bien. Causa: mdmath::findMath llama a inlineCodeRanges(line) línea a línea. El `$c` de la segunda línea del código parece texto, y se empareja con el `$` del otro código. protectMath mete entonces comillas invertidas dentro de los dos códigos. En CommonMark un código en línea cruza líneas, así que el esperado es correcto. Queda estable tras el primer guardado, con el archivo ya dañado. No está en ERRORES-DETECTADOS.md. Caso mínimo: `a⏎$c` solo, y coste `$d`.

**Arreglo propuesto.** Usar mdcodespan::inlineCode sobre el texto entero (que ya cruza líneas) en vez de inlineCodeRanges por línea.

### 92. [CORREGIDO] El signo ~ usado como «aproximadamente» tacha el texto

**Gravedad:** alta · **Dónde:** `src/markdown/supsub.cpp:1`

**Caso.** `- a (~35 FPS) b (~35 FPS).` se abre con «35 FPS) b» tachado y se guarda como `- a (~~35 FPS) b~~ (35 FPS).`: aparece un tachado y se pierden los dos `~`. En GitHub no hay tachado, porque un `~` entre `(` y una cifra puede abrir pero no cerrar. Esperado: texto sin cambios.

**Comprobación.** Reproducido: «- a (~35 FPS) b (~35 FPS).» se abre con «35 FPS) b (» tachado y se guarda «- a (~~35 FPS) b~~ (35 FPS).». Qt puro ya lee ese tachado, y mdrender::protect no lo toca. Según GFM, un `~` entre puntuación y una cifra solo puede abrir, así que no hay tachado. Correcciones al informe: 1) hace falta que el SEGUNDO `~` vaya pegado a puntuación por delante. «~28M weekly y ~27M weekly» con espacio delante no falla; el documento 2428 falla porque son «(~28M weekly)» y «(~27M weekly)». 2) También pasa sin paréntesis: «10%~20% y 30%~40%» se guarda «10%~~20% y 30~~%40%», con el texto reordenado. 3) supsub.cpp:1 no es la causa, es solo el módulo donde iría el arreglo. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Al cargar, cambiar por mdsigns los `~` sueltos que según CommonMark solo pueden abrir (o solo cerrar) y no tienen pareja.

### 93. [CORREGIDO] Lo que sigue a una tabla dentro de una lista numerada se guarda como bloque de código

**Gravedad:** alta · **Dónde:** `src/markdown/listprefix.cpp:100`, `src/markdown/listprefix.cpp:73`

**Caso.** `1. Instala:`, una tabla sangrada, `   Y después **reinicia**.` y `2. Fin`. La tabla sale de la lista (limitación ya documentada), pero el párrafo de detrás se escribe con cuatro espacios y sin lista a la que pertenecer: `    Y después **reinicia**.`. Al reabrirlo es código, con los asteriscos a la vista. En una lista de viñetas, el segundo guardado le quita además la sangría. Esperado: que siga siendo un párrafo.

**Comprobación.** Reproducido con «1. Instala:» + tabla sangrada + párrafo + «2. Fin». El párrafo queda en el documento como bloque con indent 1 y sin lista. Se escribe «    Y después **reinicia**.» detrás de una tabla a nivel cero, y al reabrirlo es código sangrado con los asteriscos a la vista. Lo mismo con una sublista tras la tabla («    - sub» pasa a código). Con viñetas se escriben dos espacios: sigue siendo párrafo, pero el segundo guardado quita la sangría (inestable). Que la tabla salga de la lista es [PENDIENTE], pero este efecto no está recogido, y ERRORES-DETECTADOS.md afirma que esas limitaciones no cambian el texto. No se pierden letras: se pierden el formato y la estructura del párrafo. Aparece en README corrientes. Causa: el prefijo de sangría se calcula como si el elemento siguiera abierto después de la tabla.

**Arreglo propuesto.** En mdlistprefix::Writer, cerrar los elementos abiertos cuando haya una tabla sin sangrar de por medio, para que el párrafo se escriba sin prefijo.

**También visto como:** Quitar de una lista numerada un elemento con sublista convierte la sublista en un bloque de código.

### 94. [CORREGIDO] Una dirección o un correo dentro del texto de un enlace sustituye al enlace

**Gravedad:** alta · **Dónde:** `src/markdown/linktargets.cpp:197`

**Caso.** `the [sudo-workers@sudo.ws list](https://e.com) x` se guarda como `the [sudo-workers@sudo.ws](mailto:sudo-workers@sudo.ws)[ list](https://e.com) x`: el enlace se parte en dos y el primer trozo lleva a otro sitio. Con una dirección, `[https://x.com/a b](https://e.com)` → `<https://x.com/a>[ b](https://e.com)`. Esperado: un solo enlace.

**Comprobación.** Reproducido: «the [sudo-workers@sudo.ws list](https://e.com) x» se guarda «[sudo-workers@sudo.ws](mailto:sudo-workers@sudo.ws)[ list](https://e.com)». «[https://x.com/a b](https://e.com)» se guarda «<https://x.com/a>[ b](https://e.com)». También con «[www.x.com aqui](https://e.com)». Qt puro da lo mismo y mdlink::protect no lo evita. Límite: si el texto del enlace es SOLO la dirección o el correo, el destino se conserva («[https://x.com/a](https://e.com)» y «[juan@x.org](mailto:…)» van bien). Falla cuando hay más texto. En CommonMark/GFM un enlace no contiene otro, así que el esperado es correcto. No es el pendiente de «una dirección suelta se guarda entre <>»: aquí parte del enlace pasa a llevar a otro sitio.

**Arreglo propuesto.** En mdlink::protect, pasar por mdsigns el `@` y el `:` del texto de un enlace, para que Qt no los reconozca ahí.

### 95. [CORREGIDO] En una cita, una lista algo sangrada cambia de forma: el segundo elemento queda dentro del primero

**Gravedad:** alta · **Dónde:** `src/markdown/quotes.cpp:1`

**Caso.** `>    - a b` y `>    - b` se guarda como `> - a b` y `>   - b`: de dos elementos hermanos se pasa a uno dentro de otro. También con `>   - a` / `>   - b`. Esperado: dos elementos al mismo nivel. Fuera de una cita, o si hay antes un párrafo en la misma cita, va bien.

**Comprobación.** Reproducido con «>    - a b / >    - b» y «>   - a / >   - b». Los elementos salen en listas de indent 1 y 2, y se guarda «> - a / >   - b». Va bien con dos espacios tras el `>`, con un párrafo delante en la misma cita y fuera de cita. El origen es el lector de Qt (Qt puro da lo mismo) y ninguna pasada de protect lo previene; quotes.cpp:1 no es la causa. El informe se queda corto: con lista NUMERADA es peor. «>    1. a / >    2. b / >    3. c» se abre como un solo elemento y se guarda «> 1.  a 2. b 3. c», con los tres elementos unidos en una línea. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Al cargar, quitar en mdquote::protect la sangría común sobrante (hasta tres espacios) de las líneas de una cita que empiezan una lista.

### 96. [CORREGIDO] El EPUB sale mal formado con ciertas listas anidadas y con caracteres de control

**Gravedad:** alta · **Dónde:** `src/export/exporthtml.cpp:18`

**Caso.** 1) `- a` / `  - b` / `    - c`, un párrafo o un bloque de código dentro de `b`, `    - d` y `  - e`: content.xhtml sale con etiquetas mal cerradas. 2) Un carácter ESC en un encabezado (`# <ESC>[1mhola`): content.xhtml, nav.xhtml y toc.ncx no son XML válido. Un lector estricto no abre el libro. Esperado: XHTML válido.

**Comprobación.** Reproducido con sonda propia (DocumentIo::load -> cloneForExport -> writeEpub, la misma cadena que ExportController::exportEpub) y leyendo con un analizador XML todas las piezas del paquete. No figura en ERRORES-DETECTADOS.md.

1) Listas. Caso mínimo: `- a` / `  - b` / `    - c` / vacía / `    parrafo de b` / vacía / `    - d` / `  - e`. content.xhtml da «mismatched tag: line 18». Lo mismo con un bloque de código vallado en lugar del párrafo. Causa: QTextDocument::toHtml() cierra el <li> de b tras la sublista de c, escribe el <p> o <pre> suelto dentro del <ul>, abre otro <ul> para d directamente en el <ul> (sin <li>) y después cierra un </li> que ya no está abierto: `<li>d</li></ul></li></ul><li>e</li></ul>`. htmlBodyToXhtml (exporthtml.cpp:18) solo cambia &nbsp;, <br> y <hr>, y da el resto por bueno. Hacen falta las tres cosas: sublista antes del bloque suelto, otra sublista detrás y un elemento posterior de nivel superior. Sin la segunda sublista (c, párrafo, e) el XML queda bien formado, aunque inválido.

2) Caracteres de control. Con `# <ESC>[1mhola` son inválidos content.xhtml, nav.xhtml y toc.ncx; con ESC o salto de página en un párrafo, solo content.xhtml. Causa: toHtml() y toHtmlEscaped() los dejan pasar; exportepub.cpp usa toHtmlEscaped en el índice, el NCX, el OPF y el título, en vez de xmlEsc (exportutil.cpp:115), que sí los descarta. Los DOCX y ODT de los mismos casos salieron bien formados.

3) Documentos reales: 0613.md y 2935.md dan «mismatched tag»; 0417.md, «invalid token» por sus secuencias ANSI en las tres piezas.

También cierto, pero menor: un simple `1. uno` / párrafo / `2. dos` deja <p> como hijo directo de <ol> (también <pre> y <ul> dentro de <ul>). Es XML bien formado pero no válido en EPUB 3: lo rechazaría un validador y el párrafo pierde su elemento, pero no impide leerlo. Por sí solo sería de gravedad media o baja.

Correcciones al informe: epd/a1.md ya no existe en la carpeta citada, pero el caso descrito se reproduce igual. No se probó ningún lector ni epubcheck (no está instalado), así que «no abre el libro» se deduce de que XHTML mal formado es error fatal de XML; un lector tolerante puede mostrarlo. Gravedad alta y no crítica: el .md no se toca y son casos poco habituales (3 de 2955 según el informe, cifra que no se ha recontado), pero la exportación anuncia éxito con todo el contenido en un único XHTML ilegible para un analizador estricto. CLAUDE.md ya da por hecho que una pieza mal formada invalida el libro entero.

**Arreglo propuesto.** Usar xmlEsc para los textos y quitar los caracteres no admitidos del cuerpo; reequilibrar las listas del HTML de Qt al sanearlo, metiendo en el `<li>` anterior lo que quede suelto.

### 97. [CORREGIDO] Pulsar Tab al principio de un elemento de lista destruye la lista tras guardar

**Gravedad:** alta · **Dónde:** `src/markdown/codeblock.cpp:87`

**Caso.** Lista `1. aa / 2. bb / 3. cc` y párrafo «fin» (o una sublista de viñetas). Cursor al principio de «bb», Tab (el gesto habitual para sangrar) y guardar. Se escribe `2.  <TAB>bb`. Al reabrir, «bb» y «cc» son código, y el siguiente guardado escribe `2.  ` bb`3.ccfin`: desaparecen los saltos entre los elementos y con el párrafo siguiente. La sublista `- aa / - bb / - cc / - dd` acaba en `- `bb`- cc- dd`. Se esperaba que la lista se conservara. También pasa al abrir y guardar un archivo ajeno que contenga `2.  <TAB>bb`. No es solo el caso ya conocido del párrafo que empieza con tabulador: aquí se pierde la estructura de todo lo que sigue.

**Comprobación.** Tab al principio de «bb» en `1. aa/2. bb/3. cc`, enviado al editor real, inserta un tabulador: ningún manejador lo trata fuera de las tablas. Se guarda `2.  <TAB>bb`. Al reabrir, «bb» y «cc» son código, y el siguiente guardado escribe `2.  ` bb`3.ccfin`. La sublista `- bb / - cc / - dd` acaba en `- `bb`- cc- dd`. Lo mismo pasa al abrir un archivo ajeno con `2.  <TAB>bb` y modificar cualquier otra cosa. Además, no hace falta reabrir: basta pasar a la vista de código, editar algo y volver (v2.out, caso 1g), y el guardado siguiente ya sale `` ` bb`3.ccfin ``. Causa: indentedRe de protectItemCode (blockseparators.cpp:234) solo admite cuatro espacios y no el tabulador. Con espacios (`2.      bb`) sale bien, con valla. Qt deja entonces el código como el propio elemento de lista, extiende el código al siguiente, y fenceIndentedCode (codeblock.cpp:87) les pone la misma valla sin contar con que son elementos. Corrección: en una lista de viñetas de primer nivel (`- <TAB>bb`) no pasa, solo se pierde el tabulador; afecta a las numeradas y a las sublistas. Gravedad: alta, porque las letras siguen ahí, pero la estructura se destruye sin remedio con un gesto muy corriente. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Que Tab y Mayús+Tab al principio de un elemento sangren la lista, y que al guardar se quite o proteja el tabulador inicial. En fenceIndentedCode, empezar número nuevo en cada elemento de lista y sacar el código a un bloque propio detrás de la viñeta. En protectItemCode, tratar el tabulador como los cuatro espacios.

### 98. [CORREGIDO] Pulsar Retroceso al principio del código de una lista convierte en código el resto del documento

**Gravedad:** alta · **Dónde:** `src/markdown/listprefix.cpp:136`

**Caso.** `- uno\n\n  segundo\n\n  ```c\n  cod\n\n  dos\n  ```\n\n- dos\n\n  > cita\n\nfin`. Cursor al principio de «cod», una vez Retroceso y guardar. Qt solo quita la sangría de esa línea. Se guarda la valla con sangría y `cod` en la columna 0; al reabrir, «cod» y «dos» son párrafos y todo lo que sigue («- dos», «> cita», «fin») es un bloque de código. El segundo guardado lo deja así. Se esperaba que el código siguiera entero, dentro o fuera de la lista.

**Comprobación.** Retroceso al principio de «cod» deja esa línea con indent 0 y las demás con 1. Se guarda `  ```c\ncod\n  dos\n  ``` `. Al reabrir, «cod» y «dos» son párrafos, y desde el cierre de la valla hasta el final del documento todo es código; el siguiente guardado lo fija así. Es correcto según CommonMark: una línea en la columna 0 cierra el elemento y su valla, y el cierre pasa a abrir otra. Condición que el informe no precisa: hace falta un párrafo del elemento justo antes del código. Caso mínimo: `- uno\n\n  seg\n\n  ```c\n  cod\n  dos\n  ```\n\n- tres\n\nfin`. Si el código va detrás del texto del elemento (`- uno\n\n  ```c…`), sale entero de la lista sin romperse, haya o no líneas en blanco dentro. Retroceso en la segunda línea no estropea nada, porque la sangría se toma de la primera. Causa: Writer::fence usa el bloque de la primera línea (nivel 0, así que devuelve las líneas sin tocar), mientras que la apertura y el resto conservan la sangría que escribió Qt. Tampoco está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Interceptar Retroceso al principio de una línea de código con sangría y aplicar el cambio a todo el grupo (mdcodeblock::groupAt). Al serializar, usar para todas las líneas de una valla la sangría y el nivel de la primera.

### 99. [CORREGIDO] Copiar y pegar un bloque de código, una cita o un aviso dentro del editor los deshace

**Gravedad:** alta · **Dónde:** `src/editor/focuseditor.cpp:199`, `src/editor/focuseditor.cpp:217`

**Caso.** Seleccionar un bloque de código entero, cortarlo y pegarlo en un párrafo vacío: cada línea pasa a ser un párrafo con código en línea (`uno`, `  dos`), y se pierden la valla y el lenguaje. Aunque se pegue en el mismo sitio, solo la primera línea sigue en el bloque. Una cita pegada queda como párrafos normales. Un aviso queda como el texto `\[!NOTE]`. Un `<pre>` de HTML se guarda con dos espacios en cada línea, sin su sangría y con barras (`a \*b\* c`), que al reabrir ya son contenido. Los superíndices y subíndices (`H~2~O`, `x^2^`) quedan como `H2O` y `x2`, y los enlaces pierden su título. Se esperaba que mover un trozo del documento lo dejara igual. No es el caso pendiente de las viñetas de una lista copiada desde la primera línea.

**Comprobación.** Comprobado con cut(), copy() y paste() del editor real. Un bloque de código entero cortado y pegado en un párrafo vacío queda como `` `uno` ``, `` `  dos` ``, `` `tres` ``, sin valla ni lenguaje. Pegado en el mismo sitio, solo la primera línea sigue en el bloque. Con la selección empezando y acabando en párrafos también se pierde. La cita queda como párrafos, el aviso como `\\[!NOTE]`, y `H~2~O y x^2^` como `H2O y x2`. El enlace pierde el título. El `<pre>` se guarda `<pre>  \na \\*b\\* c  \nd  `, sin su sangría y con barras que al reabrir son contenido. Causa: FocusEditor::createMimeDataFromSelection solo añade formato propio si hay fórmulas; el resto viaja en el HTML de Qt, que no lleva BlockCodeFence, BlockQuoteLevel ni las propiedades propias. No es lo pendiente, que habla solo de las viñetas de una lista copiada desde la primera línea del documento. Las fórmulas en el portapapeles se dieron por error y se corrigieron, así que se espera que mover contenido lo conserve. No se comprobó aquí el caso de la imagen con enlace. Gravedad: alta por cortar y pegar código o HTML; lo de la cita, el aviso y el título sería media por separado.

**Arreglo propuesto.** Añadir siempre al portapapeles un formato propio con el Markdown canónico de la selección (como ya hace mathclipboard con el TeX), y al pegar en el editor visual usarlo con mdrender, cuidando el primer bloque del fragmento.

**También visto como:** Copiar, cortar o arrastrar un bloque de código y pegarlo lo destruye: cada línea queda como un párrafo de código en línea; Copiar y pegar (o arrastrar) una cita o un aviso de GitHub dentro del editor les quita la cita.

### 100. [CORREGIDO] Pulsar Intro dentro de un bloque de HTML estropea su contenido al guardar

**Gravedad:** alta · **Dónde:** `src/markdown/rawhtml.cpp:342`

**Caso.** `<pre>\na *b* c\nd *e* f\n</pre>`. Cursor al principio de la segunda línea del contenido e Intro para abrir otra línea. El párrafo se parte en dos y ninguna mitad es ya un bloque de HTML completo. Se guarda `<pre>  \na \*b\* c\n\nd \*e\* f  \n</pre>`. Al reabrir vuelve a ser un bloque de HTML, pero con las barras y los espacios como contenido real. También ocurre con `<div>` y `<!-- -->`, al escribir delante de la etiqueta y con Retroceso para unir el párrafo de arriba: se pierde la sangría de cada línea y en el segundo guardado `</div>` o `</p>` queda separado por una línea en blanco. Se esperaba una línea más en el HTML.

**Comprobación.** Intro al principio de la segunda línea de `<pre>\na *b* c\nd *e* f\n</pre>` parte el párrafo y se guarda `<pre>  \na \\*b\\* c\n\nd \\*e\\* f  \n</pre>`. Al reabrir es de nuevo un bloque de HTML, ya con las barras y los espacios como contenido, y se queda así. Causa: replaceBlocks solo protege los párrafos que son un bloque completo (isWholeBlock), y las mitades van por la vía del texto normal, que escapa los `*` y pone saltos forzados. Escribir «x» delante de `<p align=…>` o unirlo con Retroceso al párrafo de arriba quita la sangría, añade dos espacios al final, y en el segundo guardado separa `</p>` con una línea en blanco (v2.out, 6c y 6d). Matices: con `<div>` e Intro en medio el primer guardado conserva el HTML, salvo dos espacios finales, y solo gana una línea en blanco ante `</div>`; lo grave es `<pre>` y todo contenido con signos de Markdown. Con Mayús+Intro se guarda bien. En los dos casos de escribir o unir delante es lógico que deje de ser un bloque de HTML, así que ahí el fallo es menor.

**Arreglo propuesto.** Que Intro en un bloque con BlockProperty inserte un U+2028 (que ya se guarda bien). En replaceBlocks, reunir los bloques seguidos que lleven BlockProperty cuando juntos formen un bloque completo.

### 101. [CORREGIDO] Poner una viñeta al párrafo que precede a un código sangrado convierte el código en texto

**Gravedad:** alta · **Dónde:** `src/markdown/listprefix.cpp:69`

**Caso.** `par\n\n    sangrado **a**\n    dos\n\nfin`. Cursor en «par» y pulsar «Lista con viñetas». Se guarda `- par\n\n    sangrado **a**\n    dos`: los cuatro espacios son ahora la sangría del elemento. Al reabrir, el código es un párrafo del elemento, sus saltos de línea se pierden y `**a**` pasa a negrita. El segundo guardado deja `  sangrado **a** dos`. Se esperaba que siguiera siendo código.

**Comprobación.** Reproducido con la acción de viñeta: se guarda `- par\n\n    sangrado **a**\n    dos`, que en CommonMark es un segundo párrafo del elemento. Al reabrir es un solo párrafo, «sangrado a dos», con `a` en negrita, y el guardado siguiente fija la pérdida de los saltos de línea. Ocurre igual con la lista numerada, al teclear `- ` delante del párrafo y al borrar el párrafo que separaba una lista del código sangrado, sin usar ninguna orden de lista. No es daño inmediato: el primer archivo conserva las líneas. Alta por perderse la estructura del código sin aviso, en un caso poco habitual. Causa exacta: fenceIndentedCode (src/markdown/codeblock.cpp:66-88) se salta el código con indent()==0, sin lista ni cita, aunque vaya justo detrás de un elemento de lista; listprefix.cpp:69 (la línea citada) solo se salta el bloque y no es la causa. Un código sangrado leído del archivo no puede llegar en ese estado (sin nada entre medias sería del elemento): hace falta editar. El arreglo propuesto es válido. El [CORREGIDO] de ERRORES (código sangrado DENTRO de lista o cita) no cubre este caso.

**Arreglo propuesto.** En fenceIndentedCode, poner valla también al código sangrado cuando el bloque de texto anterior es un elemento de lista o un párrafo de uno.

### 102. [CORREGIDO] Insertar una imagen o una fórmula dentro de un bloque de HTML la pierde al guardar

**Gravedad:** alta · **Dónde:** `src/editor/insertcontroller.cpp:177`

**Caso.** Documento con «<div>\nhola mundo\n</div>». Cursor delante de «mundo», Insertar > Imagen (foto.png, alt «foto») y guardar. En pantalla se ve la imagen. En el archivo queda un carácter objeto suelto: ni ruta ni texto alternativo. Esperado: `![foto](foto.png)` o `<img>`, o la orden deshabilitada ahí. En el mismo sitio, Enlace escribe solo el texto (`bhttp://e.com/aloque html`), Fórmula deja `x2` en vez de `$x^2$`, y Negrita, Cursiva y demás se ven en pantalla pero no se guardan.

**Comprobación.** Sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-r2-matriz-acciones-0/v.cpp): archivo real abierto en MainWindow, acción del menú, guardar y leer el disco. Con «<div>\nhola mundo\n</div>» y el cursor ante «mundo», Imagen deja en disco «hola <U+FFFC>mundo», sin ruta ni texto alternativo, aunque en pantalla está el objeto. Fórmula `\frac{1}{2}` deja también U+FFFC (peor que el caso del informe) y `x^2` deja «x2». Enlace deja solo el texto y Negrita se ve en pantalla (peso 700) y no se guarda. Las acciones están habilitadas ahí. Causa: el bloque HTML se guarda como texto plano y ni InsertController ni FormatController miran mdhtml::BlockProperty. Se pierde en silencio lo recién insertado, no lo que ya había. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Con el cursor en un bloque con mdhtml::BlockProperty, insertar el fuente como texto (`![alt](ruta)`, `$tex$`) y deshabilitar las marcas de carácter en FormatController::updateActions.

### 103. [CORREGIDO] Insertar un enlace sobre una selección borra sus fórmulas, imágenes y formatos

**Gravedad:** alta · **Dónde:** `src/editor/insertcontroller.cpp:144`

**Caso.** «intro **fuerte** $\frac{1}{2}$ y `cod` fin»: seleccionar desde «fuerte» hasta «cod», Formato > Enlace, escribir solo la URL y aceptar. Resultado: `[fuerte <U+FFFC> y cod](http://e.com)`: la fórmula se pierde, y también la negrita y el código. Con una imagen dentro de la selección pasa lo mismo. Esperado: conservar el contenido y añadirle el enlace. Es la misma clase de fallo ya conocida en el auto-emparejado y en Transformar texto, por otra orden.

**Comprobación.** Reproducido con la acción del menú, dejando sin tocar el texto propuesto: «intro **fuerte** $\frac{1}{2}$ y `cod` fin» se guarda como «intro [fuerte <U+FFFC> y cod](http://e.com) fin». Con una imagen en la selección: «[ini <U+FFFC> fi](http://e.com)n». Caso mínimo habitual: enlazar solo «**fuerte**» le quita la negrita. Causa: insertLink toma selectedText() y hace insertText(text, fmt), que reemplaza la selección por texto plano. Se ve al momento y se puede deshacer, pero la fórmula o la imagen desaparecen del documento. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Si el usuario no ha cambiado el texto propuesto, usar cursor.mergeCharFormat con el ancla y el href en vez de reemplazar la selección. Reemplazar solo si el texto cambió.

### 104. [CORREGIDO] Exportar a LaTeX puede sobrescribir sin preguntar imágenes del usuario

**Gravedad:** alta · **Dónde:** `src/export/exportlatex.cpp:66`

**Caso.** informe.md contiene `![azul](informe-img2.png)` y `![roja](informe-img1.png)`, dos archivos del usuario en la misma carpeta. Archivo > Exportar > LaTeX, aceptando el nombre propuesto (informe.tex). Obtenido: informe-img1.png pasa a contener la imagen azul y la roja original se pierde del disco; el .tex, y también el .md, muestran dos veces la azul. Se anuncia «Exportado a LaTeX». Esperado: no tocar archivos ajenos (usar un nombre libre, o la propia imagen si ya está en la carpeta). Basta con que exista cualquier archivo con ese nombre; el diálogo solo pregunta por el .tex.

**Comprobación.** Reproducido con sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-r2-fallos-disco-0/p1.cpp) a través de la acción real de menú «A LaTeX...», aceptando el nombre propuesto. inf.md usa inf-img2.png y después inf-img1.png. Tras exportar, inf-img1.png tiene los bytes de la otra imagen y el original se ha perdido, sin ningún aviso. Causa: writeSidecar (exportlatex.cpp, ~l. 62-71) abre outDir/stem-imgN.ext con WriteOnly sin comprobar si existe ni si el documento la usa. Hace falta que el usuario tenga archivos con el patrón `<nombre>-imgN.ext`: poco habitual, pero natural. No consta en ERRORES-DETECTADOS.md. Matiz para el arreglo: volver a exportar debe poder reemplazar los sidecars propios, así que saltar siempre los nombres existentes acumularía copias.

**Arreglo propuesto.** En writeSidecar: si la imagen de origen ya está en la carpeta del .tex y es incluible, referenciarla tal cual. En otro caso, saltar los nombres que ya existan (o preguntar) y no escribir nunca sobre una imagen que use el documento.

### 105. [CORREGIDO] Pegar una imagen con el disco lleno la da por guardada y deja un archivo vacío

**Gravedad:** alta · **Dónde:** `src/editor/insertcontroller.cpp:245`

**Caso.** Documento guardado en una unidad llena; pegar una captura cuyo PNG ocupa menos de unos 16 KB. Obtenido: se inserta `![imagen pegada](imagen-….png)` sin ningún error y el archivo tiene 0 bytes: la captura se ha perdido. Esperado: el aviso «No se pudo guardar la imagen pegada… así que no se ha insertado». Con una imagen grande sí sale el aviso, pero queda en la carpeta el PNG a medias.

**Comprobación.** Reproducido por la vía real (portapapeles y editor->paste()) en un tmpfs lleno: el documento queda con `![imagen pegada](imagen-….png)`, el PNG tiene 0 bytes y no sale ningún aviso. Causa: insertcontroller.cpp ~l. 245 se fía de QImage::save(ruta), que devuelve true con los datos aún en el búfer de QFile y no comprueba el volcado al cerrar. La comprobación existente solo detecta fallos cuando el PNG desborda el búfer. No reproduje la variante de imagen grande (aviso más PNG a medias). No es conocido.

**Arreglo propuesto.** Guardar en un QSaveFile (`image.save(&file, "PNG") && file.commit()`): detecta el fallo del volcado y no deja restos.

### 106. [CORREGIDO] Un archivo que falla a mitad de la lectura se abre como si estuviera completo, y al guardar se pierde el resto

**Gravedad:** alta · **Dónde:** `src/io/documentio.cpp:197`

**Caso.** Abrir un .md o un .txt de 34 890 bytes desde un USB dañado o una unidad de red que da EIO a los 16 KB. Obtenido: se abre sin aviso, con menos de la mitad del texto y como no modificado. Si el error persiste, Guardar escribe 16 387 bytes sin preguntar y lo demás desaparece. Si la lectura se recupera, avisa de que «Otro programa ha cambiado» el archivo, que es una causa falsa. Esperado: «No se pudo abrir», con el motivo.

**Comprobación.** Reproducido con interposición propia de read() (EIO desde el byte 16384; el fallo de disco es simulado), abriendo con openPathInTab. Tanto .md como .txt se abren sin aviso, truncados y con isModified()=false. Tras editar y guardar, 33890 -> 16386 bytes (.md) y 16385 (.txt), sin preguntar. Causa: DocumentIo::load y loadLiteral no miran file.error() tras readAll(); DiskWatcher::readDisk tiene la misma omisión, así que la instantánea también sale truncada y la comprobación previa al guardado no nota nada. Requiere un soporte dañado o una red inestable: caso raro, pero con pérdida silenciosa. No comprobé la variante en la que la lectura se recupera.

**Arreglo propuesto.** Tras readAll(), si `file.error() != QFileDevice::NoError`, devolver false con errorString(). Lo mismo en loadLiteral, en FileController::loadFromDisk (línea 124) y en DiskWatcher::readDisk.

### 107. [CORREGIDO] Un documento con cierto dibujo SVG malicioso cuelga el programa al abrirlo

**Gravedad:** alta · **Dónde:** `src/editor/imageobject.cpp:33`

**Caso.** Abrir un .md con `![x](u9.svg)`, donde u9.svg (menos de 5 KB) tiene 9 niveles de grupos con 10 `<use>` cada uno. La ventana queda bloqueada sin fin. Pasa igual con una página HTML que lleve `<img src="data:image/svg+xml;base64,...">` en la vista previa. Esperado: que se rechace, como ya hace mdsvg con los .svg abiertos directamente.

**Comprobación.** Reproducido con MainWindow::openPathInTab y SVG propios (N niveles de grupos con 10 <use> cada uno). .md: u4 18 ms, u5 53 ms, u6 472 ms, y u9 (2389 bytes) sigue bloqueado al cortarlo a los 60 s. HTML con <img src=data:image/svg+xml;base64,...> en la vista previa: p5 61 ms, p6 489 ms, y p9 también cortado a los 60 s. Causa: las imágenes van por QTextDocument::resource y el plugin SVG de Qt; mdsvg solo se usa en SvgPane, y LocalBrowser::loadResource y mdhtmlpage::Document::loadResource dejan pasar cualquier data: y los .svg locales. Correcciones: no es estrictamente 'sin fin', sino unas 10 veces más por nivel (minutos con 9, inviable con más). Lo de que el SVG lee otros archivos también es cierto, pero solo lo vi con ruta absoluta en xlink:href (píxel #ffff0000 del PNG citado); con ruta relativa Qt dice 'Could not create image'. No está en ERRORES-DETECTADOS.md. Requiere un SVG malicioso, por eso alta y no crítica.

**Arreglo propuesto.** Resolver las imágenes en un único loadResource propio (editor, vista previa y clon de exportación) que, si los bytes son SVG, también en data:, los pase por mdsvg::sanitized/render y devuelva una QImage.

### 108. [CORREGIDO] Seguir un enlace de un documento puede ejecutar programas del equipo sin preguntar

**Gravedad:** alta · **Dónde:** `src/app/mainwindowinput.cpp:581`

**Caso.** Un .md descargado con `[Ver la guía](./x.desktop)`, `(x.sh)`, `(//servidor/r/x.exe)`, `(search-ms:q)`, `(vbscript:x)` o `(smb://s/x)`: Ctrl+clic, o «Seguir el enlace» con el teclado, lo entrega tal cual al sistema. En Windows abrir un .exe, .bat o .lnk lo ejecuta. Esperado: abrir sin más solo http, https, mailto y documentos, y pedir confirmación para lo demás enseñando el destino.

**Comprobación.** Reproducido con MainWindow::followLink sobre un .md abierto, con QDesktopServices::setUrlHandler interceptando. x.desktop, x.sh, //servidor/r/x.exe, search-ms:q, smb://s/x y javascript:alert se entregan tal cual y sin ningún diálogo. Causa: openLink acaba en QDesktopServices::openUrl(url) sin filtrar esquema ni tipo de archivo. openPreviewLink sí filtra, y su comentario da el motivo ('podría ser un ejecutable'), así que la omisión contradice el criterio del propio programa. Matices: exige Ctrl+clic o la orden de teclado. No se ha comprobado qué hace cada sistema con la petición: en Windows, ShellExecute ejecuta un .exe/.bat/.lnk (quizá con aviso de SmartScreen); en Linux depende del escritorio y muchos abren un .sh en un editor. No consta en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En openLink, una lista de esquemas permitidos (http, https, mailto) y, para archivos locales que no sean de los formatos conocidos y para otros esquemas, una pregunta con la ruta completa, o abrir la carpeta que lo contiene.

### 109. [CORREGIDO] En el modo foco, un clic normal selecciona párrafos enteros y lo que se teclea los borra

**Gravedad:** alta · **Dónde:** `src/editor/editorstack.cpp:1175`

**Caso.** Documento largo, Ver > Modo foco. Se hace clic en una línea que no está a media altura y el ratón se mueve 1 px antes de soltar (lo habitual). Al pulsar, centerCursorLine desplaza el texto bajo el puntero; el siguiente movimiento, con el botón pulsado, extiende la selección hasta lo que ahora hay debajo. Obtenido: una decena de párrafos seleccionados, y teclear una letra los sustituye. Esperado: cursor colocado y nada seleccionado. Por lo mismo, el doble clic selecciona una palabra de otro párrafo, y no se puede arrastrar para seleccionar sin que la vista salte.

**Comprobación.** Sonda propia (foco.cpp) con MainWindow real y m_typewriterAction. Sin modo foco, pulsar, mover 1 px y soltar sobre 'Linea numero 28' no selecciona nada. Con modo foco, el mismo gesto sobre 'Linea numero 40' pasa el scroll de 413 a 873, deja 270 caracteres seleccionados y el cursor en la línea 50; al teclear X los bloques bajan de 80 a 70. El doble clic sobre la línea 40 selecciona la palabra de la línea 50. Causa: cursorPositionChanged llama a centerCursorLine en plena pulsación (editorstack.cpp:190 y 331); el siguiente mouseMove con el botón pulsado extiende la selección, porque Qt no exige distancia mínima. Correcciones al informe: si el ratón no se mueve nada entre pulsar y soltar, no se selecciona nada (comprobado), solo salta la vista. La selección se ve y el borrado se puede deshacer, y el modo es opcional; por eso alta y no crítica.

**Arreglo propuesto.** No centrar mientras haya un botón del ratón pulsado (QApplication::mouseButtons() != Qt::NoButton): hacerlo al soltar, y no centrar si el movimiento viene del ratón y hay selección.

### 110. [CORREGIDO] Al exportar a LaTeX, las fórmulas con acentos o con texto en otro alfabeto no compilan con pdflatex o cambian el motor sin necesidad

**Gravedad:** media · **Dónde:** `src/export/exportlatex.cpp:742`

**Caso.** Exportar «El estimador $\hat{x}$ y el vector $\vec{v}$ y $\bar{x}$.» Obtenido: preámbulo con \errmessage en pdfTeX y aviso de que «tiene letras que pdflatex no puede componer»; solo sirve xelatex. Esperado: un .tex portable, como en HEAD.

**Comprobación.** «El estimador $\hat{x}$ y el vector $\vec{v}$ y $\bar{x}$.» da needsUnicodeEngine=true y pdflatex aborta con el \errmessage del preámbulo; con el exportlatex.cpp de HEAD, uni=0 y compila. Un control sin acentos ($x_1$, $\alpha$) compila en los dos. Causa: scriptsIn recibe doc->toPlainText(), que trae la fórmula dibujada con marcas combinantes (U+0302…), e isLetter cuenta las marcas; en el .tex solo se escribe \hat{x}. Regresión real del trabajo sin confirmar y con entrada muy corriente. Bajo la gravedad de alta a media: el .tex compila bien con xelatex y el programa avisa, así que no se pierde contenido; lo que falla es la portabilidad y el aviso es falso.

**Arreglo propuesto.** Reunir el texto para scriptsIn recorriendo los fragmentos: de los de fórmula, el TeX original (MathTexProperty) y no lo que se ve.

**También visto como:** Una fórmula 2D con \text en otro alfabeto no se detecta: el .tex no compila y no se avisa.

### 111. [CORREGIDO] El texto alternativo en cirílico, griego o chino de una imagen que no se encuentra impide compilar el LaTeX sin avisar

**Gravedad:** media · **Dónde:** `src/export/exportlatex.cpp:742`

**Caso.** Documento en español con «![Привет мир](http://x.y/no.png)» o «![图片](no.png)» (imagen remota o inexistente). Obtenido: .tex que no compila con pdflatex y ningún aviso. Con «![](http://x.y/картинка.png)» pasa igual con el nombre del archivo. Esperado: avisar y preparar el preámbulo, como con el resto del texto.

**Comprobación.** «Hola ![Привет мир](http://x.y/no.png) fin» y «Hola ![图片](no.png) fin» escriben \texttt{[Привет мир]} / el alt chino, con uni=0: pdflatex falla con U+041F y U+56FE sin aviso, y con xelatex compila perdiendo las letras (9 y 2 Missing character). Causa: toPlainText() solo trae U+FFFC por la imagen, así que scriptsIn no ve el alt, e imageLatex sí lo escribe; el escape del alt lleva además issues=nullptr. Correcciones: es regresión solo para el alt, porque HEAD ponía siempre «[imagen: no.png]» y compilaba; el caso del nombre de archivo («картинка.png») ya fallaba igual en HEAD (U+043A). Gravedad media: hacen falta a la vez una imagen que no se puede traer y un alt en otra escritura que no aparezca en el resto del texto.

**Arreglo propuesto.** Añadir a lo que examina scriptsIn los textos alternativos (y los nombres de archivo) de las imágenes.

### 112. [CORREGIDO] Un párrafo que empieza por un salto de línea forzado impide compilar el LaTeX

**Gravedad:** media · **Dónde:** `src/export/latextext.cpp:182`

**Caso.** «\\\nfoo» (barra y salto al principio del párrafo), Mayús+Intro al principio de un párrafo en el editor, o `<p><br>uno</p>` en una página web. Esperado: que compile.

**Comprobación.** Sonda propia con DocumentIo::load -> toLatex -> pdflatex. «\\\nfoo» da «\begin{document}\n\newline\nfoo» y «! LaTeX Error: There's no line here to end». Lo mismo en un elemento de lista («- \\\n  foo»), en una celda, en una página web con `<p><br>uno</p>` y en el editor pulsando de verdad Mayús+Intro al principio de un párrafo o de una celda (QTest::keyClick), caso que el informe no ejecutó. Causa: special() devuelve siempre `\newline` para U+2028 (latextext.cpp) y nadie mira si es lo primero del bloque. En medio del párrafo compila bien. Matiz: es un error recuperable; con nonstopmode sale un PDF con el texto y sin el salto. Con la ejecución normal se detiene. HEAD escribe el mismo `\newline`. Basta con anteponer `\leavevmode`.

**Arreglo propuesto.** Si `\newline` es lo primero del bloque (o de un \item, o de una celda), anteponer `\leavevmode` o `\mbox{}`.

### 113. [CORREGIDO] Los caracteres de control de una salida de terminal pegada impiden compilar el LaTeX

**Gravedad:** media · **Dónde:** `src/export/latextext.cpp:285`

**Caso.** Un bloque de código o un párrafo con una salida de terminal pegada con sus colores («\x1b[31mrojo\x1b[0m»), o un U+007F. Obtenido: el .tex no compila y no hay aviso. Esperado: descartarlos, como ya hace xmlEsc en DOCX y EPUB.

**Comprobación.** DocumentIo::load acepta el archivo y toLatex copia el byte: `if (cp < 0x80) raw(cp)` no distingue los controles. Con pdflatex: ESC en bloque y en prosa, BEL y U+0008 dan «Unicode character ... not set up for use with LaTeX»; U+007F da «Text line contains an invalid character». No hay aviso (droppedSymbols=0). Un U+000C no da error, pero parte el párrafo en dos, así que también conviene quitarlo. Caso mínimo: un bloque de código con «\x1b[31mrojo\x1b[0m». Matiz: el error es recuperable y en nonstopmode sale el PDF sin el carácter. xmlEsc ya los descarta en los otros formatos.

**Arreglo propuesto.** Saltar cp < 0x20 (salvo tabulador y salto) y 0x7F antes de esa línea.

### 114. [CORREGIDO] En el LaTeX, las tablas anchas parten por la mitad palabras cortas de las columnas estrechas

**Gravedad:** media · **Dónde:** `src/export/exportlatex.cpp:395`

**Caso.** Tabla «| Método | Ruta | Descripción |» con filas **DELETE**, `/api/users`… y una descripción larga, o «| ID | NOMBRE | ESTADO | Descripción |». Obtenido: la palabra se corta sin guion en dos líneas, y con mayúsculas o negrita además invade la columna de al lado. Esperado: que la columna mida al menos su palabra más larga, habiendo sitio de sobra en la de descripción.

**Comprobación.** Reproducido con tres tablas corrientes. «Método/DELETE» sale «Méto|do», «DELE|TE»; «ESTADO/ACTIVO/MARGARITA» sale «ESTA|DO», «ACTI|VO», «MARGARI|TA»; y con minúsculas, «| Nombre | Tipo | Descripción |» sale «Nomb|re» y «nomb|re», sin guion y con mucho sitio en la descripción. Causa en columnsOf: a la columna corta se le da exactamente su número de letras y longWord = qBound(3, int(given*0.8), ...), de modo que su palabra más larga siempre supera el umbral y lleva `\allowbreak{}` (si acaba usándose depende del ancho: «string» e «integer» lo llevan y no se parten). Con mayúsculas o negrita hay además Overfull de 3 a 8 pt; «invade la columna de al lado» es exagerado en mi caso, porque casi todo se queda en la separación entre columnas. Es de los cambios sin confirmar: HEAD usa tabular sin partir. Afecta a casi cualquier tabla de API o de parámetros con una descripción larga.

**Arreglo propuesto.** Dar a cada columna un mínimo según su palabra más larga, con margen para mayúsculas y negrita (≈ ×1,5), y no permitir partir una palabra que quepa en ese mínimo; longWord nunca por debajo de unas 12 letras si la tabla tiene columnas largas que puedan ceder.

### 115. [CORREGIDO] En el LaTeX, una imagen ancha en una tabla empuja la otra columna fuera de la página

**Gravedad:** media · **Dónde:** `src/export/exportlatex.cpp:357`

**Caso.** «| Figura | Texto |\n|---|---|\n| ![](wide.png) | Descripción de la figura |», con una imagen más ancha que la línea. Obtenido: columnas `l`, la imagen ocupa toda la línea y el texto va detrás, saliéndose de la hoja. Esperado: repartir el ancho.

**Comprobación.** Imagen de 2000x400 con «Descripción de la figura»: columnas `ll`, Overfull de 136,7 pt, y la última palabra acaba en x=614,7 en una página de 612. Causa: kImage=30 letras; 30+24+2*2,3=58,6 no pasa de kLine=66 y se devuelven columnas sin ancho, donde `max width=\linewidth` es la línea entera. Límite comprobado: con un texto de 33 letras ya reparte (`p{...}`) y sale bien. Corrección: en esa tabla de dos columnas un texto más largo no se pierde del todo, porque pasa a repartirse; lo que cae fuera de la hoja son unas pocas letras, y casi todo queda en el margen. Con dos imágenes en una fila (64,6) también quedaría por debajo del límite, según la cuenta (no ejecutado).

**Arreglo propuesto.** Si una celda tiene una imagen, usar siempre columnas con ancho, o contar la imagen por su ancho real (hasta la línea entera).

### 116. [CORREGIDO] En el LaTeX, una imagen muy alta se corta por abajo

**Gravedad:** media · **Dónde:** `src/export/exportlatex.cpp:104`

**Caso.** «![captura](tall.png)» con un PNG de 300×1500. Obtenido: solo se limita el ancho, así que la imagen sobrepasa la página y se pierde la parte de abajo. Esperado: que quepa entera, como en el PDF del propio programa a lo ancho.

**Comprobación.** PNG de 300x1500: Overfull \vbox de 964 pt; de una captura real de móvil (1080x2340), 238,6 pt. imageLatex solo pone `max width=\linewidth`, sin límite de alto, y la parte de abajo queda fuera de la hoja; además la primera página sale en blanco. HEAD escribe la misma orden, así que no es nuevo. No está en ERRORES-DETECTADOS.md. El arreglo propuesto (max height con \textheight, de adjustbox, que ya se carga) es adecuado.

**Arreglo propuesto.** `\includegraphics[max width=\linewidth,max height=0.9\textheight,keepaspectratio]`.

### 117. [CORREGIDO] En el LaTeX, los textos en árabe y hebreo salen con las palabras en orden inverso

**Gravedad:** media · **Dónde:** `src/export/exportlatex.cpp:686`

**Caso.** Exportar «שלום עולם אחד» y compilar con xelatex, que es lo que pide el aviso. Obtenido: cada palabra se dibuja bien, pero la primera queda a la izquierda, así que la frase se lee al revés. Esperado: de derecha a izquierda.

**Comprobación.** Compilado con xelatex sin errores y medido con -bbox: שלום en x=142, עולם en 166, אחד en 190; el árabe igual (مرحبا 142, بالعالم 171, اليوم 211). La primera palabra queda a la izquierda, cuando debería ir a la derecha. Causa: el preámbulo con scripts.other solo elige la fuente (FreeSerif) y no activa ninguna escritura bidireccional. El programa manda compilar con xelatex y no advierte de esto. ERRORES-DETECTADOS.md da el hebreo por corregido en cuanto a compilar, y no recoge el orden como pendiente. HEAD ni compilaba, así que no es una regresión. Matiz: bidi.sty no está instalado en este equipo; un arreglo que lo exija haría que dejara de compilar en instalaciones como esta.

**Arreglo propuesto.** Si hay letras de derecha a izquierda, añadir `\usepackage{bidi}` (o `babel` con bidi=default / polyglossia) y marcar esos párrafos con `\begin{RTL}`.

### 118. [CORREGIDO] El aviso de que falta la herramienta de diagramas aparece dentro del documento exportado

**Gravedad:** media · **Dónde:** `src/export/exporters.cpp:240`, `src/export/exporters.cpp:262`, `src/export/exportlatex.cpp:726`

**Caso.** Documento con un bloque ```mermaid en un equipo sin mmdc; exportar. Obtenido: bajo el código sale en cursiva «(!) Mermaid (mmdc) no está instalado, así que este diagrama no se puede previsualizar. Instálalo con «npm install -g …»». Esperado: que el aviso, que es de la pantalla, no se exporte. El guardado en Markdown sí lo quita.

**Comprobación.** DiagramController::refresh() con un PATH sin mmdc y un bloque ```mermaid: toLatex escribe «\textit{(!) Mermaid (mmdc) no está instalado, ... desactiva «Ver $\rightarrow$ Previsualizar diagramas».}» y se ve en el PDF compilado. El clon de cloneForExport también contiene el aviso, así que alcanza a PDF, HTML, ODF, DOCX, EPUB y texto plano (visto en el clon, no en cada archivo). La vía real es esa: ExportController::sourceDocument() devuelve m_editor->document() con los bloques de previsualización dentro. removePreviewBlocks solo lo llama mdtable::documentMarkdown, y nada en src/export mira PreviewPlaceholderProperty. La previsualización viene activada de serie, y no tener mmdc o PlantUML es lo corriente. No está en ERRORES-DETECTADOS.md. El sitio principal del arreglo es cloneForExport además de toLatex, no solo exportlatex.cpp:726.

**Arreglo propuesto.** Saltar en toLatex los bloques con PreviewPlaceholderProperty, y quitarlos en cloneForExport (las imágenes de los diagramas sí deben quedarse).

**También visto como:** El aviso de «no está instalado» de un diagrama se exporta como si fuera texto del documento; El aviso «Mermaid no está instalado…» sale dentro del documento exportado.

### 119. [CORREGIDO] En el DOCX, las listas numeradas siguen la cuenta de la anterior y no respetan el número inicial

**Gravedad:** media · **Dónde:** `src/export/exportdocx.cpp:341`

**Caso.** `1. uno 2. dos`, un párrafo, `1. otra uno 2. otra dos`. Obtenido: la segunda lista sale 3 y 4. Una que empieza en `5.` no lo respeta si es la primera. Y en `- a` con `1. x 2. y`, `- b` con `1. z`, la z sale con 3. Esperado: cada lista con sus números.

**Comprobación.** LibreOffice sobre el .docx: `1. uno 2. dos / Parrafo / 3. otra uno 4. otra dos`, y la sublista del segundo elemento sale `3. z`. Con `5. cinco 6. seis` sale 1 y 2, y la lista siguiente sigue en 3. Causa: todas las listas numeradas usan w:numId=2, y docxNumberingXml solo define un w:num sin lvlOverride/startOverride. Corrección al informe: el número inicial distinto de 1 se ignora siempre, no solo en la primera lista. No es conocido: la entrada de ERRORES-DETECTADOS.md línea 99 trata de otra exportación (LaTeX).

**Arreglo propuesto.** Un `w:num` por cada QTextList numerada, con `w:lvlOverride/w:startOverride` igual a su start().

**También visto como:** DOCX: todas las listas numeradas comparten numeración y se pierde el número inicial.

### 120. [CORREGIDO] En el ODT, una lista que empieza en otro número vuelve a empezar en 1

**Gravedad:** media · **Dónde:** `src/export/exportodf.cpp:91`

**Caso.** `5. cinco\n6. seis` exportado a ODF. Obtenido: 1 y 2. Esperado: 5 y 6.

**Comprobación.** `5. cinco\n6. seis` a .odt: LibreOffice muestra 1 y 2, y el content.xml no lleva text:start-value. Es una carencia de QTextDocumentWriter que writeOdf no suple. La segunda lista sí empieza en 1 correctamente (no se encadenan, a diferencia de DOCX). El proyecto conserva el arranque a propósito en LaTeX (setcounter), así que el esperado es correcto. No consta como limitación.

**Arreglo propuesto.** Retocar el content.xml al reempaquetar y añadir text:start-value al primer text:list-item de cada lista con start() distinto de 1.

### 121. [CORREGIDO] En el ODT, las tareas hechas y las pendientes salen iguales, sin casilla

**Gravedad:** media · **Dónde:** `src/export/exportodf.cpp:91`

**Caso.** `- [ ] pendiente\n- [x] hecha` exportado a ODF. Obtenido: dos viñetas idénticas. Esperado: que se distingan, como en DOCX (☐/☒) y EPUB.

**Comprobación.** Sonda propia (setMarkdownWithExtensions + cloneForExport + writeOdf, la misma vía que runExport). `- [ ] pendiente / - [x] hecha`: LibreOffice muestra «●pendiente ●hecha» y pandoc dos viñetas iguales, mientras que el DOCX lleva ☐/☒ y el HTML class unchecked/checked. Causa: QTextDocumentWriter no escribe BlockMarker y writeOdf no lo compensa. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En el documento que se pasa a QTextDocumentWriter, anteponer ☐/☒ a los bloques con marker(), como hace DocxWriter.

### 122. [CORREGIDO] En el ODT, los encabezados salen como simples párrafos en negrita

**Gravedad:** media · **Dónde:** `src/export/exportodf.cpp:91`

**Caso.** Documento con `# Índice` y `## Sección dos` exportado a ODF. Obtenido: ningún encabezado, así que en LibreOffice no hay navegador ni índice automático. Esperado: `text:h` con su nivel, como en DOCX, EPUB y HTML.

**Comprobación.** `# Uno` y `## Dos` salen como `<text:p>` con negrita, sin ningún `text:h`; pandoc lee `**Uno**` y `**Dos**`. En el mismo documento el DOCX da Heading1/2 y el HTML h1/h2. Agravante visible: en LibreOffice los dos niveles salen al tamaño del cuerpo, porque tampoco pasa el FontSizeAdjustment, así que un título solo se distingue por la negrita. Es una carencia del escritor ODF de Qt, no documentada como limitación en CLAUDE.md.

**Arreglo propuesto.** Al reempaquetar, convertir en `text:h text:outline-level=N` los párrafos que correspondan a bloques con headingLevel().

### 123. [CORREGIDO] En el ODT, las imágenes más anchas que la página se cortan por la derecha

**Gravedad:** media · **Dónde:** `src/export/exportodf.cpp:91`

**Caso.** Imagen de 1500×500 píxeles con la franja derecha roja, exportada a ODF. Obtenido: la franja no se ve. Esperado: imagen reducida al ancho útil, como en PDF y DOCX.

**Comprobación.** Imagen de 1500×500 con franja derecha roja: el ODT lleva svg:width=1125pt y, al pasarlo a PDF con LibreOffice, no hay ni un píxel rojo y la imagen llega al borde de la hoja; en el DOCX se ve entera. exportOdf no llama a clampImagesToWidth. Matiz: la imagen completa sigue dentro del .odt y se puede reducir a mano. A lo alto también se corta (600×2600: 1950pt de alto, la franja azul del final no aparece). No comprobé la comparación con el PDF que hace el informe.

**Arreglo propuesto.** Llamar a clampImagesToWidth sobre una copia del documento, y limitar también el alto, antes de escribir el ODF.

### 124. [CORREGIDO] En el DOCX, una imagen más alta que la página se corta por abajo

**Gravedad:** media · **Dónde:** `src/export/exportdocx.cpp:149`

**Caso.** Captura de 600×2600 píxeles (o de móvil, 1080×2400) exportada a DOCX. Obtenido: el final de la imagen no se ve. Esperado: que quepa en la página.

**Comprobación.** Imagen de 600×2600 con franja azul al final: en el DOCX pasado a PDF con LibreOffice ocupa una página y el azul no aparece en ninguna. imageRun solo limita cx (kMaxImageCx) y nunca cy. La imagen entera sigue dentro del paquete. No se pudo probar en Word, ni comprobé lo que dice del PDF. El ODT tiene el mismo defecto.

**Arreglo propuesto.** Limitar también `cy` al alto útil (16838 − 2×1440 twips) con el mismo factor para ambos lados.

### 125. [CORREGIDO] En el DOCX, una imagen con enlace pierde el enlace

**Gravedad:** media · **Dónde:** `src/export/exportdocx.cpp:196`

**Caso.** `[![insignia](images/image1.png)](https://x.com)` exportado a DOCX. Obtenido: la imagen sin enlace, y https://x.com no está en el archivo. Esperado: imagen enlazada, como en HTML, EPUB y ODT.

**Comprobación.** `[![ins](peq.png)](https://x.com/a)`: document.xml.rels no tiene ninguna relación hacia x.com y pandoc lee la imagen sin enlace. Causa: runsForBlock hace `out += imageRun(cf); continue;` antes de mirar isAnchor(). CORRECCIÓN IMPORTANTE: el informe pone el ODT como referencia correcta y no lo es, allí es PEOR. Qt escribe el `<text:a>` de la imagen pero no cierra el `<text:p>`, y todos los párrafos siguientes quedan anidados dentro. Caso mínimo: `antes`, la imagen enlazada, `texto despues`, `## Titulo`, `final`. LibreOffice y pandoc muestran solo «antes» y la imagen: TODO el texto posterior desaparece. Con la misma imagen sin enlace sale todo. Es un error aparte en writeOdf (gravedad alta: una insignia al principio de un README deja el ODT sin contenido). No está en ERRORES-DETECTADOS.md; lo corregido allí sobre imágenes con enlace es del guardado y de otras vías.

**Arreglo propuesto.** Envolver también el run de la imagen en `w:hyperlink` cuando el fragmento es un enlace.

### 126. [CORREGIDO] En el DOCX, las imágenes que no se encuentran desaparecen sin aviso y ninguna lleva texto alternativo

**Gravedad:** media · **Dónde:** `src/export/exportdocx.cpp:134`

**Caso.** `![remota](https://e.com/x.png) y ![rota](noexiste.png)` exportado a DOCX. Obtenido: un párrafo que solo dice «y», sin aviso. Esperado: al menos el texto alternativo, como el marcador de LaTeX. Las imágenes que sí se incrustan tampoco llevan `descr`, así que un lector de pantalla no dice nada.

**Comprobación.** `![remota](https://e.com/x.png) y ![rota](noexiste.png)` da en DOCX un párrafo que solo contiene «y», sin aviso: imageRun devuelve cadena vacía si imageData no resuelve. En las imágenes que sí se incrustan, `<wp:docPr id=.. name=..>` no lleva descr y el texto alternativo («Mi alt») no aparece en document.xml. El comentario del código dice que la imagen que no se obtiene «se omite», pero no justifica perder el texto alternativo; LaTeX pone un marcador. Omitir la imagen remota es correcto (no se sale a la red); lo que falta es el rastro. La falta de descr por sí sola sería baja.

**Arreglo propuesto.** Si no hay imagen, escribir un run con el texto alternativo o el nombre; si la hay, `descr=xmlEsc(alt)` en `wp:docPr`.

### 127. [CORREGIDO] En el DOCX, las listas, el código y las tablas de una cita salen fuera de ella, y los encabezados en citas o listas dejan de serlo

**Gravedad:** media · **Dónde:** `src/export/exportdocx.cpp:354`

**Caso.** `> - cita lista`, `> # Encabezado citado`, `- # Encabezado en lista`, un bloque de código citado. Obtenido: la lista y el código, sin marca de cita; los encabezados, texto en negrita sin estilo, que no salen en la navegación de Word; la cita anidada, con la misma sangría que la simple. Esperado: que se conserven la cita y el nivel.

**Comprobación.** Visto en el XML, con pandoc y en el render de LibreOffice. Lista citada: solo ListParagraph+numPr, sin sangría ni borde de cita. Código citado: solo el sombreado. Tabla citada: a ras de margen, y detrás queda un párrafo vacío con la barra de cita. `> # Enc` y `- # Enc`: negrita sin pStyle HeadingN. `> > dos`: misma sangría de 720 que `> uno`. Causa: ramas excluyentes en DocxWriter::document(). No se pierde texto, solo estructura; CLAUDE.md solo documenta como límite la tabla dentro de una lista. El remedio propuesto debe incluir las tablas (tblInd) y no escribir el párrafo vacío de detrás.

**Arreglo propuesto.** Componer el pPr sumando propiedades: estilo de encabezado, numPr, borde y sangría según BlockQuoteLevel.

### 128. [CORREGIDO] Con un tema oscuro, el código exportado apenas se lee sobre el papel blanco

**Gravedad:** media · **Dónde:** `src/export/exporters.cpp:202`

**Caso.** Tema Monokai (u Oscuro), documento con un bloque `cpp` con una cadena, exportar a PDF, HTML, ODT o EPUB, o imprimir. Obtenido: cadenas en amarillo claro sobre papel blanco. Esperado: los colores del tema claro, como ya se hace con los enlaces.

**Comprobación.** Comprobado con MainWindow y ThemeController::applyTheme. Clon de exportación en Monokai: int=#ff6188, 1=#ae81ff, comentario=#9d9b86, cadena=#e6db74. En Oscuro: 1=#b5cea8, cadena=#ce9178. El PDF generado y rasterizado muestra la cadena casi invisible sobre el fondo gris claro: contraste aproximado con #f0f0f0 de 1,25 (cadena de Monokai) y 1,49 (número de Oscuro); el resto ronda 2,3-2,5. Causa: bakeCodeHighlighting (exporters.cpp:202) copia la capa del tema activo. El CHANGELOG dice «coloreado como en pantalla», pero el comentario de bakeLinkColor, justo debajo, reconoce que el color de un tema oscuro es «ilegible sobre papel» y lo corrige solo para los enlaces, así que el esperado es razonable. No afecta a DOCX (sin color) ni a LaTeX. El texto sin color propio sale negro.

**Arreglo propuesto.** Al hornear, traducir cada color del tema activo al equivalente de specFor(Light).syntax, o resaltar el clon con un resaltador de colores claros.

### 129. [CORREGIDO] En los archivos exportados, los enlaces a una sección no llevan a ningún sitio

**Gravedad:** media · **Dónde:** `src/export/exporthtml.cpp:62`

**Caso.** Un índice hecho a mano, `[Ir a sección](#sección-dos)`, con `## Sección dos`. En el editor funciona. En el HTML, el EPUB, el DOCX y el ODT el enlace está pero no hay destino. Esperado: que salte al encabezado. Para LaTeX consta como corregido; en estos formatos sigue.

**Comprobación.** Comprobado con `[Ir](#sección-dos) y [ancla](#marca)`, un `## Sección dos` y un `<a id="marca">`. HTML: el <h2> no lleva id, y el enlace al encabezado queda muerto. EPUB: el encabezado es id="sec2" y el enlace sigue en #sección-dos. DOCX: relación externa Target="#sección-dos" TargetMode="External", 0 bookmarkStart y 0 w:anchor. ODT: text:a a #sección-dos sin ningún text:bookmark ni text:h. En el mismo documento, LaTeX sí resuelve los dos. Matiz al informe: en HTML y EPUB los enlaces a un `<a id>` explícito SÍ funcionan (sale <a name>/<a id>); lo que falla ahí son los encabezados. En DOCX y ODT fallan ambos. En ERRORES-DETECTADOS.md solo consta corregido para LaTeX.

**Arreglo propuesto.** En cloneForExport, resolver los `#x` con mdanchor::findTarget y poner un ancla en el destino; en DOCX, `w:bookmarkStart` y `w:hyperlink w:anchor`.

### 130. [CORREGIDO] En HTML y EPUB no se incrusta una imagen cuyo nombre lleva el signo &

**Gravedad:** media · **Dónde:** `src/export/exporthtml.cpp:91`

**Caso.** `![amp](a&b.png)` con el archivo junto al documento. Obtenido: el HTML y el EPUB conservan `src="a&amp;b.png"`, sin la imagen dentro, y se ve rota al mover el archivo; en el EPUB, siempre. Esperado: incrustada, como las demás.

**Comprobación.** Comprobado con `![amp](a&b.png)` junto al .md, abierto en MainWindow. El HTML conserva src="a&amp;b.png" mientras la otra imagen sale como data:. El EPUB conserva src="a&amp;b.png" y solo empaqueta images/image1.png (la otra); en Chromium se ve rota. En PDF, DOCX y LaTeX la misma imagen sale bien. Causa: el src capturado de toHtml() (exporthtml.cpp:91 y exportepub.cpp:252) se usa como nombre sin deshacer las entidades. Afecta también a Copiar como HTML, que usa toHtmlDocument. En el HTML la imagen se ve mientras el archivo siga junto a ella. Es poco habitual (exige & en el nombre) y sin aviso.

**Arreglo propuesto.** Deshacer las entidades del src capturado antes de buscar la imagen, y reemplazar por la forma escapada.

### 131. [CORREGIDO] Al exportar a texto plano, las imágenes salen como un signo extraño y las listas pierden números, viñetas y casillas

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:489`

**Caso.** `AAA ![dos](x.png)`, una lista numerada y unas tareas, exportados a texto plano. Obtenido: `AAA ￼` (U+FFFC) sin el texto alternativo; `uno / dos`; `pendiente / hecha` sin distinguirse; las celdas de las tablas, una por línea. Esperado: texto alternativo, `1. uno`, `[x] hecha`.

**Comprobación.** Comprobado con el clon real y toPlainText(), que es exactamente lo que escribe exportPlainText. Resultado: `￼ y ￼` (U+FFFC sin texto alternativo), `uno\ndos` sin números, `pendiente\nhecha` sin casilla y la tabla como `A\nB\nc1\nc2`. Se pierde información visible: qué tarea está hecha, el orden numerado, las filas y el texto de las imágenes. Causa: toPlainText() solo da el texto de los bloques; el clon se pensó solo para las fórmulas. La parte de texto de copyHtmlToClipboard usa la misma llamada. Lo indiscutible es el U+FFFC y la pérdida de casillas y números; el formato exacto de las tablas es una decisión de diseño. No está documentado como limitación.

**Arreglo propuesto.** Generar el texto recorriendo los bloques: prefijo de la lista (QTextList::itemText), casilla, texto alternativo y las celdas de cada fila en una línea.

### 132. [CORREGIDO] Al exportar una página web, la primera letra de algunos elementos sale en azul, como un enlace

**Gravedad:** media · **Dónde:** `src/export/exporters.cpp:215`

**Caso.** HTML con `<p id="z">hola</p>`, exportado a PDF, HTML, EPUB u ODT. Obtenido: la «h» en color de enlace. Esperado: el color del texto.

**Comprobación.** Sonda propia con mdhtmlpage::Document (lo que usa sourceDocument()) y cloneForExport(doc, true). En el HTML, `<p id="z">hola` da `<a name="z"></a><span style="color:#0a66c2;">h</span>ola`. Lo mismo pasa con `<a name="n">nombre</a>` y con `<h2 id="s">Cabecera</h2>`. Pintado el clon en una imagen, se ven en azul la «h», la «n» y la «C». Causa: bakeLinkColor (exporters.cpp:215) filtra por isAnchor(), que Qt también activa en las anclas con nombre y sin destino; falta exigir anchorHref() no vacío. Subo la gravedad de baja a media: es visible en PDF, impresión, HTML, EPUB y ODT, y los encabezados con `id` son muy corrientes en páginas web, así que casi cualquier página con índice sale con la inicial de cada título en azul. En Markdown no ocurre: el ancla `<a id>` de la sonda del EPUB no colorea nada.

**Arreglo propuesto.** Exigir además `!anchorHref().isEmpty()`.

### 133. [CORREGIDO] En un elemento de lista, la sublista que sigue a un trozo de HTML deja de ser lista al guardar

**Gravedad:** media · **Dónde:** `src/markdown/listprefix.cpp:100`

**Caso.** `1. <details>` / `   <summary>Ver</summary>` / en blanco / `   - uno` / `   - dos` / en blanco / `   </details>`. Obtenido: `1.  <details>` / `    <summary>Ver</summary>` / `    - uno` / `    - dos` / en blanco / `    </details>`. Sin la línea en blanco el bloque HTML no se cierra, y en GitHub se ve «- uno - dos» como texto literal. Igual con `- <div>` + `  1. uno`, o con `<img ...>`. Fuera de una lista funciona.

**Comprobación.** Reproducido con DocumentIo. `1. <details>…</summary> / (en blanco) / - uno / - dos` se guarda sin la línea en blanco, y markdown-it lee «- uno / - dos» como parte del bloque HTML. Igual con `- <div>` + `1. uno`. El resultado es estable en la 2.ª pasada. Baja a media: el texto se conserva íntegro; es un resultado incorrecto visible (la lista deja de verse como lista) en una combinación poco habitual (HTML que abre un elemento, seguido de una sublista).

**Arreglo propuesto.** Tras un bloque con mdhtml::BlockProperty que acaba en línea en blanco, dejar siempre una línea en blanco delante de lo siguiente, también si es un elemento de lista.

### 134. [CORREGIDO] El HTML de varias líneas en una lista dentro de una cita gana dos espacios en cada guardado

**Gravedad:** media · **Dónde:** `src/markdown/rawhtml.cpp:167`

**Caso.** `> - texto` / `>   <div>` / `>   hola` / `>   </div>`. 1.er guardado: `>   <div>` / `>     hola` / `>     </div>`; 2.o: `>       hola` / `>       </div>`, y crece sin fin (dentro de un <pre> o un comentario cambia lo que se ve). A veces se lleva consigo al elemento siguiente: `> - <details>` / `>` / `>   </details>` / `> -   ## x` pasa a `>   -   ## x` y luego a `>     -   ## x`. Esperado: estable.

**Comprobación.** Reproducido con DocumentIo. `> - texto / >   <div> / >   hola / >   </div>` gana 2 espacios por guardado (2, 4, 6) y no se estabiliza. En `> - <details> / > / >   </details> / > -   ## x`, el elemento siguiente queda absorbido en el bloque HTML ya al cargar (un solo bloque «</details> -   ## x») y también crece. Causa correcta: insideList busca la viñeta con `^ {0,3}` sin quitar el `>`, así que indent=0. Matiz: solo falla cuando el HTML no va en la línea de la viñeta; `> - <details> / >   <summary>…` con todo en su sitio sale igual. Baja a media: requiere HTML de varias líneas en una lista dentro de una cita, y el texto no se pierde; los espacios solo se ven dentro de <pre>.

**Arreglo propuesto.** Que insideList quite a cada línea su prefijo de cita (y pare si cambia el nivel) antes de buscar la viñeta y de mirar si empieza por espacio.

### 135. [CORREGIDO] Un elemento que contiene una sublista con líneas en blanco deja de ser una lista al guardar

**Gravedad:** media · **Dónde:** `src/markdown/listprefix.cpp:100`

**Caso.** `1. - a` / en blanco / `     más` / `   - b`. Obtenido: `1.` / línea en blanco / `    - a` / en blanco / `      más` / en blanco / `    - b`. En CommonMark un elemento no puede empezar por una línea en blanco: GitHub muestra «1.» vacío y todo lo demás como bloque de código. Con viñetas (`- - a` / `    más`), las sublistas suben un nivel. Vale para cualquier sitio del documento.

**Comprobación.** Reproducido con DocumentIo::load/write. `1. - a` / en blanco / `     más` / `   - b` se guarda como `1.` / en blanco / `    - a` / en blanco / `      más` / en blanco / `    - b`. pandoc (gfm) y markdown-it lo leen como `<ol><li></li></ol>` más un bloque de código. Con viñetas (`- - a` / en blanco / `    más` / `  - b` / `- c`), las sublistas suben de nivel.
Correcciones: (1) La línea en blanco ya la escribe Qt: toMarkdown() a solas da `1. ` / en blanco / `  - a`. listprefix.cpp:100 solo pone la sangría; lo que falta es que alguien la quite. (2) El título generaliza de más: solo pasa si un elemento de la sublista tiene un segundo párrafo. Con líneas en blanco solo entre los subelementos (`- - a` / en blanco / `  - b`, o `1.` / `   - a` / en blanco / `   - b`), o con una valla dentro, se guarda bien. (3) Bajo de alta a media: no se pierde texto, el editor lo reabre igual y es estable, y un elemento que empieza por una sublista es poco habitual. En otros programas sí se ve mal.

**Arreglo propuesto.** No dejar línea en blanco entre un elemento vacío y su primera sublista: quitarla al rehacer los prefijos o en joinBlankLines.

### 136. [CORREGIDO] Al reabrir, una viñeta vacía seguida de una lista que no empieza en 1 se convierte en texto

**Gravedad:** media · **Dónde:** `src/markdown/blockseparators.cpp:263`

**Caso.** Abrir `9. 3. p1`: se guarda como `9.` / `    3.  p1`, que es correcto. Al reabrir y guardar sale `9.   3\.  p1`: la sublista ya es texto. Un archivo que traiga `- ` / `  2. x` da `-  2\. x` a la primera. Con código detrás (`+ 9. ```c`) la segunda vez el bloque entero, con sus vallas, pasa a ser texto de otro bloque de código.

**Comprobación.** Reproducido con DocumentIo. `- ` / `  2. x` se protege como `- <relleno>` / `  2. x`. Qt lee un solo bloque «2. x», que se guarda como `-  2\. x`. `9. 3. p1` se guarda bien la primera vez (`9.` / `    3.  p1`) y al reabrir y guardar pasa a `9.   3\.  p1`. Con `1.` o con una viñeta en la sublista no ocurre. `+ 9. ```c` también se confirma: el segundo guardado deja `9\.` y las vallas como texto dentro de otra valla de cuatro acentos.
Causa: la citada. isEmptyItem (blockseparators.cpp:82) admite que la línea siguiente sea otra viñeta, y el relleno se convierte en un párrafo que una numerada que no empieza en 1 no puede interrumpir.
Caso más visible: `- uno` / `- 3. x` / `  4. y` / `- dos`. El primer guardado cuelga la numerada de «uno» y el segundo da `- uno 3.  x 4.  y`, con la lista fundida en el texto. Media: no se pierde texto y la construcción es rara.

**Arreglo propuesto.** Cuando la línea siguiente es una viñeta más sangrada, añadir una línea en blanco detrás del relleno (o al menos si su número no es 1).

### 137. [CORREGIDO] El código sangrado que va detrás de una línea horizontal cambia en el segundo guardado

**Gravedad:** media · **Dónde:** `src/markdown/fencescan.cpp:116`

**Caso.** `---` / en blanco / `    codigo  ` / `    otro \` / `    <div>` / dos líneas en blanco / `    x`. Al guardar, la regla se escribe `- - -`. En el siguiente guardado el código pierde los espacios finales, gana una línea en blanco delante de `<div>` y otras más detrás. También se pierden tabuladores. Esperado: el código no cambia.

**Comprobación.** Reproducido. Tras `---`, el primer guardado conserva el código y escribe la regla como `- - -`. El segundo quita los espacios finales, mete una línea en blanco delante de `<div>` y añade otras más detrás. También cambia tabuladores por espacios: `---` / `    all:` / `    <tab>gcc` pierde el tabulador en el segundo guardado, lo que estropea un Makefile. En otra variante `<div>` y la línea siguiente quedaron unidas (`<div> c`). Si el archivo ya trae `- - -`, falla a la primera.
Causa: la itemRe de indentedCode (fencescan.cpp) casa `- - -` como un elemento con el contenido en la columna 2, y el código de detrás deja de contar como sangrado.
Límites: solo si el código sangrado va justo detrás de la regla (un párrafo sin sangrar en medio lo evita) y contiene espacios finales, tabuladores, una barra final o etiquetas. El código corriente, con líneas en blanco incluidas, no cambia.

**Arreglo propuesto.** En indentedCode, no abrir un elemento si la línea es una regla (`(?:[-*_][ \t]*){3,}$`), como ya hacen joinBlankLines a través de ruleRe en protectItemCode y protectLoose.

### 138. [CORREGIDO] El código que abre un elemento de lista pierde una línea en blanco inicial en cada guardado

**Gravedad:** media · **Dónde:** `src/markdown/tableedit.cpp:564`

**Caso.** `- a` / en blanco / `  b` / en blanco / `- ```` / dos líneas en blanco / `  x` / `  ````. Obtenido: el bloque de código queda con una sola línea en blanco antes de `x`. Si el elemento venía pegado al anterior, el primer guardado va bien y el segundo la quita. Esperado: el código no cambia.

**Comprobación.** Reproducido: `- a` / en blanco / `  b` / en blanco / `- ```` / dos en blanco / `  x` se guarda con una sola. Si el elemento venía pegado a uno con párrafos (`  b` / `- ````), el primer guardado va bien y el segundo la quita.
Correcciones: (1) No se pierde una por guardado: toda serie de líneas en blanco se reduce a una de golpe (con cuatro queda una) y después es estable. (2) No son solo las iniciales, y esto es lo más importante: afecta a cualquier serie de dos o más dentro del bloque. `- a` / en blanco / `- ```python` con dos funciones separadas por dos líneas en blanco sale con una. (3) No hace falta el segundo párrafo: basta `- a` / en blanco / `- ````. En una lista compacta (`- a` / `- ````) no pasa, ni si la valla va debajo del texto del elemento.
Causa coherente con el código: joinBlankLines corre antes que restoreLoose en tableedit.cpp, y la marca de elemento separado entre la viñeta y la valla impide que Tracker::feed la reconozca. No probé el arreglo.

**Arreglo propuesto.** Llamar a restoreLoose antes que a joinBlankLines, o que esta ignore la marca al alimentar el Tracker.

### 139. [CORREGIDO] El código de una cita que parece una tabla gana un espacio al guardar

**Gravedad:** media · **Dónde:** `src/markdown/tablescan.cpp:133`

**Caso.** `>     |a|b|` / `>     |-|-|` (código sangrado en una cita). Obtenido: `> ```` / `> | a|b|` / `> |-|-|` / `> ````: el contenido del código ha cambiado. Esperado: `> |a|b|`.

**Comprobación.** Reproducido: `>     |a|b|` / `>     |-|-|` se guarda con vallas y `| a|b|`. El código de una cita con valla no cambia.
Causa: la citada. En mdtablescan::columns, tracker.feed(línea, indented) devuelve Line::Text para el código sangrado, y la línea se da por tabla.
El alcance es mayor que el informado: (1) Sin barras exteriores, `>     a | b` / `>     --|--` / `>     1 | 2` deja de ser código: las dos primeras líneas pasan a ser una tabla de verdad y `1 | 2` queda en un bloque de código aparte. (2) También afecta al código sangrado fuera de citas: en `    |a|b|` / `    |:-|-|` / `    | |2|` / `    |1|`, las celdas se retocan y se guarda `||2|` y `|1||`. El arreglo propuesto (saltar en columns() las líneas con indented.at(i)) cubriría los tres casos. Media: cambia el contenido del código, pero exige código sangrado con forma de tabla.

**Arreglo propuesto.** En columns(), tratar como fuera de tabla las líneas con indented.at(i) (poner current = 0 y previousIsText = false).

### 140. [CORREGIDO] Abrir un documento con un bloque largo de código sangrado tarda muchísimo

**Gravedad:** media · **Dónde:** `src/markdown/codeblock.cpp:168`, `src/markdown/fencescan.cpp:45`

**Caso.** Un .md con un volcado o un listado sangrado con cuatro espacios (código sangrado) de 16000 líneas, 234 KB. Abrirlo, o volver de la vista de código, cuesta 10 s solo en esta pasada; con 8000 líneas, 2,3 s. También con una línea en blanco entre cada una (4000 líneas, 1,1 s). Esperado: tiempo lineal, unos milisegundos.

**Comprobación.** Sonda propia: protectAdjacentFences con código sangrado seguido: 4000 líneas = 588 ms, 8000 = 2367, 16000 = 9412. El bucle de mdfence::insideList por sí solo da lo mismo (592, 2344, 9406), así que es toda la causa; indentedCode tarda 0 ms. codeblock.cpp:168 lo llama por cada línea sangrada, y fencescan.cpp:45-56 retrocede con una expresión regular por línea hasta una que no empiece por espacio. Se llega por la vía real (gdb: DocumentIo::load -> mdrender::protect -> protectAdjacentFences -> insideList). Matiz: con 8000 líneas (117K) abrir en la ventana tarda 21,8 s, y solo unos 2,4 s son de esto; casi todo lo demás es el defecto del index 1 (rehighlight), también con contentsChanged desconectado. Con menos de 2000 líneas sangradas seguidas no se nota. Entrada poco habitual: media.

**Arreglo propuesto.** Calcular «dentro de una lista» en una sola pasada hacia delante (guardar si la última línea sin sangrar era un elemento de lista) o recordar el resultado de la línea anterior: si también empezaba por un espacio y no era un elemento, el valor es el mismo.

**También visto como:** Abrir un bloque largo de código sangrado cuesta un tiempo cuadrático.

### 141. [CORREGIDO] El nombre del lenguaje de un bloque de código con tildes se estropea más en cada guardado

**Gravedad:** media · **Dónde:** `src/markdown/codeblock.cpp:239`

**Caso.** Abrir y guardar un archivo con ```` ```código ````. Obtenido: ```` ```cÃ³digo ````; al segundo guardado ```` ```cÃ\u0083Â³digo ````. Esperado: ```` ```código ````.

**Comprobación.** Reproducido con DocumentIo: '```código' queda con lenguaje 'cÃ³digo' ya al abrir, se guarda así y crece en el segundo guardado; '```中 foo' da '```ä¸­ foo'. Causa: Qt lee el lenguaje como Latin-1. numberFences (src/markdown/codeblock.cpp) lo compensa para sus marcas y para lo que sigue al lenguaje (en hexadecimal), pero no para el propio lenguaje. No está recogido como conocido. Bajo la gravedad: solo se estropea la etiqueta de la valla, el código queda intacto, y un lenguaje no ASCII es raro. Aun así es corrupción acumulativa.

**Arreglo propuesto.** En numberFences, cuando el lenguaje tenga algún carácter >= U+0080: `language = QString::fromUtf8(language.toLatin1())`, y fijar la propiedad.

### 142. [CORREGIDO] Un \< escrito como texto se convierte en otra cosa al reabrir

**Gravedad:** media · **Dónde:** `src/markdown/rawhtml.cpp:229`

**Caso.** Escribir en el editor `&lt;div&gt;` (un texto que explica HTML) y guardar: se escribe bien, `\&lt;div...`. Al reabrir se ve `\<div...` y al guardar queda `\\<div`. Lo mismo con un archivo que ya traía `\&lt;div\&gt;`.

**Comprobación.** Reproducido con un archivo y tecleando en MainWindow 'escribe &lt;div&gt; aqui': se guarda bien, 'escribe \&lt;div\&gt; aqui', pero al reabrir se ve 'escribe \<div&gt; aqui' y al guardar queda '\\<div\&gt;'. Causa: en protectTags (src/markdown/rawhtml.cpp) entityRe sustituye `&lt;` por `\<` sin mirar si el `&` está escapado, y la barra previa pasa a escapar a la nueva. withKnownEntities hace lo mismo: '\&quest; x' queda '\\? x'. isEscaped ya existe en ese archivo y no se usa ahí. Se estabiliza tras el primer ciclo, no se acumula. Gravedad media: texto alterado y visible, pero solo en documentos que escriben entidades como texto fuera del código.

**Arreglo propuesto.** No sustituir cuando isEscaped(texto, posición del `&`). Hacer lo mismo en withKnownEntities.

### 143. [CORREGIDO] Un corchete antes de un enlace mete espacios nuevos en cada guardado en el segundo párrafo de un elemento de lista

**Gravedad:** media · **Dónde:** `src/markdown/linewrap.cpp:134`

**Caso.** `- uno`, línea en blanco, `  Texto [ver [doc](http://e.com)] fin`. 1.er guardado: `\[ver   [doc](…)`; 2.º: `\[ver     [doc](…)`; crece siempre (cuatro cada vez en listas numeradas). Esperado: estable. Es un caso que sigue vivo de «Espacios que se acumulan», marcado [CORREGIDO].

**Comprobación.** Reproducido con DocumentIo en 4 guardados seguidos: crece 2 espacios por guardado en listas de viñetas y 4 en numeradas, sin parar. Caso natural: `- uno`, línea en blanco, `  Véase [Knuth, [vol. 1](http://e.com), p. 3].`.
Causa: en withoutPadding (linewrap.cpp:134) la alternativa `\[[^\]\n]*\]\(…\)` casa desde el `\[` escapado hasta el final del enlace y se salta el relleno que hay dentro.
Controles estables: con paréntesis en vez de corchete, en un párrafo fuera de lista, y con el corchete cerrado antes del enlace (`Ver [1] y … [doc](…)`).
Se baja a media: solo se acumulan espacios, que Markdown colapsa al mostrarse; no se pierde texto. Es un resto vivo de «Espacios que se acumulan antes de una coma tras un enlace», marcado [CORREGIDO].

**Arreglo propuesto.** No empezar en un corchete escapado ni admitir otro `[` sin escapar dentro: `(?<!\\)\[(?:\\.|[^\]\[\\\n])*\]\(…\)`.

### 144. [CORREGIDO] El título de un enlace o imagen con signos de dólar gana acentos graves al guardar

**Gravedad:** media · **Dónde:** `src/math/mathblocks.cpp:283`

**Caso.** `[a](u "de $5-$10")` -> `` [a](u "de ``$5-$``10") ``; `![a](u "$x$")` -> `` ![a](u "``$x$``") ``. También en una definición por referencia, donde además cambia la URL.

**Comprobación.** Reproducido con DocumentIo: `[a](u "de $5-$10")` -> ``[a](u "de ``$5-$``10")``; `![a](u "$x$")` -> ``![a](u "``$x$``")``; `[a]: http://e.com/$x$ "t $y$"` -> ``[a](http://e.com/``$x$`` "t ``$y$``")``, con la URL cambiada y el enlace roto.
Causa: protectMath envuelve en acentos graves cualquier `$…$` fuera de código, y mdlink::protect solo disfraza el destino en línea (`](…`), no el título ni las líneas de definición.
Estable al segundo guardado. Control: `"de $5 a $10"` no cambia, porque el segundo `$` va tras un espacio. Caso poco frecuente, pero el contenido cambia y se ve.

**Arreglo propuesto.** En mdlink::protect, disfrazar también el `$` del título (y el de las líneas de definición `[x]: url "título"`) con mdsigns, y descifrar TextToolTip en render().

### 145. [CORREGIDO] Las fórmulas de la cabecera de una tabla se guardan en negrita sin haber tocado nada

**Gravedad:** media · **Dónde:** `src/math/mathblocks.cpp:517`, `src/math/mathblocks.cpp:519`

**Caso.** Tabla con cabecera `| $x$ | $f(x)$ | c |`, sin tocar nada. Obtenido: `|**$x$**|**$f(x)$**|c|`. Esperado: igual que estaba.

**Comprobación.** Reproducido con DocumentIo: `| $x$ | $f(x)$ | c |` -> `|**$x$**|**$f(x)$**|c|` sin tocar nada. También con columnas alineadas.
Causa: renderMathInDocument llama a styleOf(cf, headingLevel() > 0) sin contar la primera fila de una tabla, cuya negrita estructural se anota en StyleProperty como si fuera explícita.
Control: `| **$x$** |` se conserva, así que el arreglo tiene que distinguir los dos casos. Con el arreglo propuesto, la negrita explícita depende de que ExplicitBoldProperty esté puesta en ese run; no lo he comprobado.
Es estable y en GitHub apenas se nota (la cabecera ya va en negrita), por lo que roza baja. Se deja en media porque las tablas con fórmulas en la cabecera son corrientes y el archivo gana marcas que nadie escribió. No es la limitación documentada, que trata de la negrita puesta a mano y que NO se guarda.

**Arreglo propuesto.** Pasar `heading || es la primera fila de una tabla`, como hace itemsOf en emphasis.cpp.

**También visto como:** Una fórmula en la cabecera de una tabla gana ** al guardar; Las fórmulas de la cabecera de una tabla se guardan en negrita.

### 146. [CORREGIDO] Un enlace sin texto desaparece al guardar

**Gravedad:** media · **Dónde:** `src/markdown/linktargets.cpp:199`

**Caso.** `## [](#header-1)Header 1`, el patrón de las plantillas de GitHub Pages, o `a [](u) b`. Obtenido: `## Header 1` y `a  b`. Se pierde el destino.

**Comprobación.** Reproducido con sonda propia por la vía real (DocumentIo::load y write sobre un archivo). `## [](#header-1)Header 1` -> `## Header 1`; `a [](u) b` -> `a  b`; `[](u)` solo deja el archivo vacío y `- [](u)` deja `-`. También con título o con `<u>`. `[ ](u) b` se conserva. Pandoc (commonmark y gfm) los lee como enlaces válidos con texto vacío. Causa: Qt no inserta ningún carácter para un enlace sin texto, y mdlink::protect solo pone relleno (kNoAltText) en las imágenes. isModified() es falso al abrir, así que se pierde sin aviso al primer guardado. No está en ERRORES-DETECTADOS.md. Media: se pierde un destino, pero de un enlace que no se ve.

**Arreglo propuesto.** Como kNoAltText: al cargar, sustituir `[](destino)` por un objeto atómico con su fuente (como las anclas de mdanchor) y reponerlo al guardar.

### 147. [CORREGIDO] La cursiva con _ dentro de un enlace se pierde si el enlace lleva además código o corchetes

**Gravedad:** media · **Dónde:** `src/markdown/linktargets.cpp:96`

**Caso.** `` [_a_ y `b`](u) `` -> `` [a y `b`](u) ``; `[ver _esto_ y [x]](u)` -> `[ver esto y \[x\]](u)`. Con `*a*` va bien.

**Comprobación.** Reproducido con DocumentIo: `` [_a_ y `b`](u) `` -> `` [a y `b`](u) ``; `` [`b` y _a_](u) `` -> `` [`b` y a](u) ``; `[ver _esto_ y [x]](u)` -> `[ver esto y \[x\]](u)`. Con `*` se conserva, y `[_a_ b](u)` también. Causa: Qt lee `_a_` como subrayado, que en un enlace no se distingue del propio, y las marcas kUnderlineStart/End que lo evitan dependen de linkRe en protectUnderlined. Esa expresión se busca dentro de cada tramo de outsideCode (el código parte el enlace) y no admite `[` ni `]` en el texto. La barra de `\[x\]` es inocua. No está en la lista de conocidos. Se pierde énfasis, no texto.

**Arreglo propuesto.** Buscar los enlaces sobre el párrafo entero con el código tapado por caracteres de relleno, y admitir corchetes por parejas en el texto.

### 148. [CORREGIDO] Los precios en dólares se toman por fórmulas y las fórmulas de detrás quedan como texto

**Gravedad:** media · **Dónde:** `src/math/mathblocks.cpp:137`, `src/math/mathblocks.cpp:145`

**Caso.** Abrir `De $5-$10 euros` o escribirlo, guardar y reabrir: se ve «De 5-10 euros», sin los `$` y con «5-» en cursiva. El archivo no cambia.

**Comprobación.** Reproducido por carga real: `De $5-$10 euros` queda como {De }{5- en cursiva, fórmula}{10 euros}; `US$5 y US$10` da la fórmula `5 y US`; `$5/$10` también. Tecleado en el editor se guarda sin barra y al reabrir es fórmula. `cuesta $5 y $10` (espacio antes del segundo `$`) y `\$5-\$10` van bien. El archivo no cambia. El esperado es correcto: matchAt dice seguir la regla de Pandoc para evitar «falsos positivos con precios», pero le falta la otra mitad (el `$` de cierre no puede ir seguido de una cifra); `pandoc -f markdown` deja el texto literal, aunque `pandoc -f gfm` sí lo lee como fórmula. No he comprobado lo que se dice de GitHub. Subo la gravedad a media: cloneForExport, del que salen HTML, PDF, ODF y DOCX, da «De 5-10 euros, US5 y US10», es decir, los signos de dólar desaparecen de lo exportado.

**Arreglo propuesto.** En matchAt y opensInlineMath, no aceptar como cierre en línea un `$` seguido de un dígito.

**También visto como:** Un precio delante de una fórmula hace que la prosa se tome por fórmula y la fórmula quede como texto.

### 149. [CORREGIDO] No se puede quitar un enlace: al vaciar la dirección queda un enlace vacío

**Gravedad:** media · **Dónde:** `src/editor/insertcontroller.cpp:133`

**Caso.** Seleccionar un enlace, Ctrl+K, vaciar la URL y aceptar: se guarda `uno [dos]() tres`. Ctrl+K con texto y sin URL también escribe `[plano]()`, cuando el comentario del código dice que se inserta texto plano.

**Comprobación.** Sonda propia con MainWindow, archivo abierto en pestaña, acción Ctrl+K y diálogo real. `uno [dos](http://a.b) tres`, seleccionar `dos`, vaciar la URL y aceptar: en disco queda `uno [dos]() tres`. Con el cursor tras `uno ` y texto `plano` sin URL: `uno[plano]()`. Causa: insertLink (insertcontroller.cpp, rama url.isEmpty()) hace setAnchorHref(QString()), que deja puesta la propiedad AnchorHref, y al guardar sale como enlace. Contradice el comentario de esa misma rama («no se crea ningún enlace: se inserta texto plano»). No está en ERRORES-DETECTADOS.md. Se baja a media: no se pierde texto y puede arreglarse en la vista de código. Al reabrir, `[dos]()` sigue siendo un ancla. Basta con no fijar AnchorHref ni Anchor en el formato.

**Arreglo propuesto.** No fijar setAnchorHref(QString()) en el formato: partir del formato actual y quitarle IsAnchor, AnchorHref y el color con clearProperty.

### 150. [CORREGIDO] Lo que se escribe detrás de un enlace, y los párrafos siguientes, pasan a formar parte de él

**Gravedad:** media · **Dónde:** `src/editor/insertcontroller.cpp:144`

**Caso.** Insertar un enlace `aqui` con Ctrl+K y seguir escribiendo ` y mas`, Intro, `otro`: se guarda `[aqui y mas](http://e.com)` y `[otro](http://e.com)`. Pasa igual al escribir al final de un párrafo que acaba en enlace. Las fórmulas sí restauran el formato tras insertarse.

**Comprobación.** Reproducido: Ctrl+K con `aqui`/`http://e.com`, teclear ` y mas`, Intro, `otro` guarda `[aqui y mas](http://e.com)` y `[otro](http://e.com)`. En un archivo que acaba en enlace, `ver [dos](http://a.b)` + ` y` da `[dos y](http://a.b)`; también al teclear justo tras un enlace en medio de un párrafo (`[dosX](http://a.b) fin`). Causa: QTextEdit hereda el formato del carácter anterior, ancla incluida, y ni insertLink ni el manejo de teclas lo limpian. Extender el enlace en su borde derecho podría discutirse, pero que lo haga el texto que sigue a un enlace recién insertado y el párrafo siguiente es incorrecto, y no hay orden para quitarlo (index 0). Se ve en pantalla, por eso media.

**Arreglo propuesto.** Tras insertar el enlace, poner en el editor un formato actual sin ancla. Al teclear en el borde derecho de un enlace, o en un bloque nuevo, usar un formato sin IsAnchor/AnchorHref.

### 151. [CORREGIDO] Al empezar una lista tecleando «5. » o «2024. », el número se cambia por 1

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:439`

**Caso.** Teclear `2024. fue un gran año` en un párrafo: queda `1.  fue un gran año`. `5. uno` empieza en 1 y `3) uno` pasa a `1.`.

**Comprobación.** Reproducido: «2024. fue un gran año» -> «1.  fue un gran año»; «5. uno⏎dos» -> 1. y 2.; «3) uno» -> «1.  uno». inputrules.cpp acepta ^[0-9]+[.)]$ y devuelve la regla sin número; applyList no pone setStart ni sufijo. El número tecleado se borra. El manual solo promete «1. (o 1)) → lista numerada»; en CommonMark `5.` empieza en 5 y el programa conserva ese arranque al abrir. Se ve en pantalla y se puede deshacer.

**Arreglo propuesto.** Devolver el número y el signo en Rule y ponerlos con setStart y setNumberSuffix, o activar la regla solo con 1.

### 152. [CORREGIDO] El botón de tareas sobre varios bloques copia a todos el formato del último

**Gravedad:** media · **Dónde:** `src/editor/formatcontroller.cpp:220`

**Caso.** Seleccionar un párrafo, `## Tit` y `> cita` y pulsar Lista de tareas: los tres quedan dentro de la cita y el encabezado pasa a `**Tit**`.

**Comprobación.** Reproducido con la acción de formato «Lista de tareas» (ojo: hay otra acción homónima, la plantilla de documento). par + `## Tit` + `> cita`: resultado `> - [ ] par`, `> - [ ] **Tit**`, `> - [ ] cita`. Con par/H/par el encabezado pasa a **Tit**; con la selección hecha hacia arriba y el cursor en el encabezado, el párrafo se convierte en encabezado. Causa: setBlockFormat con el formato completo de un bloque sobre toda la selección (formatcontroller.cpp:215-220). «Quitar lista» (línea 183) también: `## H`, `> cita`, `- uno` con Viñetas da **H**, cita y uno, sin encabezado ni cita. Viñetas y Numerada al poner sí conservan encabezado y cita. Baja de alta a media: el texto se conserva, se ve al momento y se deshace en un paso.

**Arreglo propuesto.** Usar mergeBlockFormat con un formato que lleve solo el marcador. Lo mismo al quitar una lista (línea 183), que copia el formato de un bloque a los demás.

### 153. [CORREGIDO] Sangrar o convertir varias líneas de lista a la vez deja todas al mismo nivel

**Gravedad:** media · **Dónde:** `src/editor/formatcontroller.cpp:248`

**Caso.** `- uno`, `- dos`, `  - tres`, `- cuatro`: seleccionar de `dos` a `cuatro` y Aumentar sangría deja los tres al mismo nivel, y `tres` ya no cuelga de `dos`. Lista de tareas, Viñetas o Numerada sobre una lista anidada también la dejan en un nivel.

**Comprobación.** Reproducido: seleccionar de «dos» a «cuatro» y Aumentar sangría deja dos, tres y cuatro al mismo nivel bajo «uno»; Disminuir sangría aplana igual (uno, dos, tres, cuatro al nivel 1). Numerada sobre la lista anidada da 1..4 en un nivel, y también aplana si la sublista ya era numerada. Seleccionar solo hermanos funciona bien. Correcciones: la causa de createList vale para sangrar y para cambiar de estilo; con «Lista de tareas» sobre lo que ya es lista no se llama a createList, sino que setBlockFormat copia a todos el objectIndex de la lista del cursor (la misma causa que el informe 4). «Viñetas» sobre una lista que ya es de viñetas la quita entera (cuatro párrafos), lo cual es el alternado normal. Se deshace en un paso.

**Arreglo propuesto.** Agrupar los bloques por la lista en la que están y crear una lista nueva para cada grupo, con su sangría más o menos uno (o con el estilo nuevo).

### 154. [CORREGIDO] Aplicar una lista o una cita a una línea de código la saca del bloque y lo parte

**Gravedad:** media · **Dónde:** `src/editor/formatcontroller.cpp:187`

**Caso.** Cursor en la primera línea de un bloque de código y Lista de viñetas: se guarda `` - `cod` `` y otro bloque con el resto. Cita sobre una línea del medio de un bloque lo parte en tres (código, cita con `` `mas` ``, código).

**Comprobación.** Reproducido: cursor en la primera línea de un bloque ```py de tres líneas y Viñetas, Numerada o Tareas da «- `cod`» y otro bloque con el resto; seleccionando todo el bloque, cada línea pasa a ser un elemento con código en línea y se pierden la valla y el lenguaje. Las acciones siguen activas dentro del código. Cita en la línea del medio: código / `> `mas`` / código, partido en tres. Causa: applyList y toggleTaskItem no miran BlockCodeFence, y BlockConstruct::toggle solo se amplía al constructo entero al quitar, no al poner. El texto se conserva y se deshace en un paso.

**Arreglo propuesto.** Desactivar las listas dentro de un bloque de código, y al citar ampliar la selección al bloque de código entero (mdcodeblock::groupAt).

### 155. [CORREGIDO] Poner o quitar un encabezado borra la negrita que tenía el texto

**Gravedad:** media · **Dónde:** `src/editor/formatcontroller.cpp:71`

**Caso.** `par **neg** *cur* fin`, pulsar H2 y volver a pulsarlo: queda `par neg *cur* fin`. `## par **neg** fin`, con negrita que venía en el archivo, pierde la negrita al quitar el H2. Es distinto de la limitación documentada, que habla de la negrita puesta a mano en un encabezado.

**Comprobación.** Sonda propia con MainWindow, guardando a disco y reabriendo. `par **neg** *cur* fin` con H2 aplicado dos veces queda `par neg *cur* fin`. `## par **neg** fin`, al quitar el H2, queda `par neg fin`, aunque la negrita venía en el archivo. Causa: setHeadingLevel hace mergeCharFormat con peso Normal o Bold sobre el bloque entero, sin mirar ni poner ExplicitBoldProperty. Matices: cambiar de H2 a H3 sí conserva `**neg**`. Poner el H2 una sola vez sobre un párrafo con negrita (`## par neg fin`) roza la limitación [PENDIENTE] de la negrita puesta a mano en un encabezado. La pérdida al quitar el encabezado y al pulsarlo dos veces no está documentada.

**Arreglo propuesto.** Al poner el encabezado, marcar con ExplicitBoldProperty los tramos que ya estaban en negrita; al quitarlo, dejar en negrita los que lleven esa marca.

### 156. [CORREGIDO] Pulsar Intro, Retroceso o Supr en un encabezado hace que el título deje de serlo y se guarde en negrita

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:365`

**Caso.** `# Tit`, cursor al principio e Intro (para abrir una línea encima): se guarda `**Tit**`, ya no es un encabezado. Intro en medio de `# Tit ulo` deja `**ulo**` debajo. Retroceso al principio de `# Tit` tras `par`, o Supr al final de `par`, dan `par**Tit**`.

**Comprobación.** Reproducido con teclas reales sobre MainWindow. `# Tit` con Intro al principio se guarda como `**Tit**` y deja de ser encabezado. Intro en `# Tit |ulo` da `# Tit` y `**ulo**`. Retroceso al principio del encabezado, o Supr al final del párrafo anterior, dan `par**Tit**`. Causa: Qt quita el headingLevel del bloque nuevo o unido, pero los caracteres conservan la negrita y el FontSizeAdjustment estructurales. Al no ser ya un encabezado, mdemphasis los escribe como negrita del usuario. handleEditorKeyPress no trata esas teclas. Intro al final del encabezado y seguir escribiendo sale bien. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Interceptar esas teclas: con Intro al principio de un encabezado, insertar el párrafo vacío encima; al partirlo o unirlo a otro bloque, quitar FontSizeAdjustment y la negrita que no lleve ExplicitBoldProperty.

**También visto como:** Intro al principio de un encabezado traslada el título a la línea vacía y el texto deja de serlo.

### 157. [CORREGIDO] Subir o bajar de nivel varios encabezados les pone a todos el mismo, y también a los párrafos

**Gravedad:** media · **Dónde:** `src/editor/formatcontroller.cpp:104`

**Caso.** `## a`, `par`, `### b`: seleccionar todo y Promover encabezado (Ctrl+Mayús+[). Resultado: `## a`, `## par`, `## b`. Se esperaba `# a`, `par`, `## b`.

**Comprobación.** `## a`, `par`, `### b`, seleccionar todo y promoteHeading da `## a`, `## par`, `## b`: el párrafo pasa a encabezado y se pierde la jerarquía. Con `## a`, `### b` y Degradar salen los dos `####`. Causa: shiftHeading calcula un único nivel desde el bloque del cursor y setHeadingLevel lo aplica a toda la selección. El manual solo promete mover «el encabezado del cursor», así que tocar los demás bloques es incorrecto también según la documentación. Del código se deduce que, si el cursor acaba en un párrafo normal, la orden no hace nada.

**Arreglo propuesto.** Recorrer los bloques de la selección y desplazar solo los que son encabezado, cada uno desde su nivel, en un solo bloque de edición.

### 158. [CORREGIDO] Hacer clic a la derecha de una línea que acaba en nota o fórmula salta a la nota o abre el diálogo

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:819`

**Caso.** `texto con nota[^1]`: hacer clic 250 px a la derecha del final para seguir escribiendo. El cursor se va a la definición de la nota, así que no se puede poner con el ratón al final de esa línea. Un doble clic en el hueco a la derecha de una línea que acaba en fórmula abre «Insertar fórmula».

**Comprobación.** Con clic real 250 px a la derecha del final de `texto con nota[^1]`, el cursor acaba en el bloque 2, la definición. Un clic sobre el texto normal de esa línea coloca bien el cursor. Doble clic a 250 px a la derecha de `texto $x^2$` abre el diálogo «Insertar fórmula». Causa: footnoteRefIdAt y FormulaController::editFormulaAt usan cursorForPosition, que da la posición más cercana, y prueban también pos-1 sin comprobar que el punto caiga sobre el carácter. Se puede esquivar con el teclado (Fin) o con Ver > Volver.

**Arreglo propuesto.** Comprobar, como anchorNameAt, que el punto cae en el rectángulo de los caracteres de la referencia o de la fórmula.

### 159. [CORREGIDO] En la vista de código, Intro al principio de un elemento de lista repite la viñeta

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:526`, `src/app/mainwindowinput.cpp:540`

**Caso.** Fuente `- uno`, cursor en la columna 0 e Intro: queda una línea vacía y `- - uno`, una lista dentro de otra. Intro al final de `- - -` (la forma en la que el programa guarda las reglas) añade `- `. Dentro de una valla, `- x` también se continúa.

**Comprobación.** En modo fuente con tecla Intro real: `- uno` con el cursor en la columna 0 da una línea vacía y `- - uno`, una lista anidada que nadie pidió. Con el cursor entre el guion y el texto da `-` y `-  uno`. Al final de `- - -` añade `- ` en la línea siguiente. Dentro de una valla yaml, `- x` se continúa con `- `. Causa: continueSourceList analiza cursor.block().text() entero sin mirar la posición del cursor, y mdlist::analyze no descarta reglas temáticas ni mira vallas. Lo grave es el caso de la columna 0. La regla y la valla son detalles de gravedad baja, y continuar dentro de una valla yaml es incluso discutible. La sonda no llegó a probar `* * *`, porque el programa muestra las reglas como `- - -`.

**Arreglo propuesto.** Continuar la lista solo si el cursor está detrás del marcador; descartar las reglas temáticas y las líneas dentro de una valla (mdfence).

**También visto como:** En la vista de fuente, Intro con el cursor al principio de un elemento de lista duplica el marcador.

### 160. [CORREGIDO] Insertar una fila junto a la cabecera borra la alineación de todas las columnas

**Gravedad:** media · **Dónde:** `src/markdown/tableedit.cpp:139`

**Caso.** Tabla con |:-:|--:|---|; cursor en la cabecera, Insertar fila debajo (o en la primera fila de datos, Insertar fila encima; o en la cabecera, Insertar fila encima) y guardar: la separadora pasa a |---|---|---|. También al borrar la única fila de datos que queda, y al abrir una tabla cuya primera fila de datos es una línea sin barras. Esperado: |:-:|--:|---|.

**Comprobación.** Con |:-:|--:|---| y las órdenes reales del menú: fila debajo de la cabecera, fila encima de la primera de datos, fila encima de la cabecera y eliminar la única fila de datos guardan |---|---|---|. Control: insertar debajo de la fila de datos conserva la alineación. Causa: columnAlignments mira solo la fila 1 (o la 0 si no hay más) y las celdas nuevas de insertRows no llevan alineación; la cabecera cargada tampoco. Gravedad rebajada a media: se pierde formato, no contenido. Corrección al informe: abrir una tabla cuya primera fila de datos es una línea sin barras también altera la separadora, pero no a |---|---|---|: en mi prueba |:-:|--:|---| pasó a |:-:|:-:|:-:|, o sea, que se copia la alineación de la primera columna.

**Arreglo propuesto.** En TableController::insertRow, y en el Tab que añade una fila, copiar a las celdas nuevas el formato de bloque de la columna; y en columnAlignments tomar la primera fila de datos con alineación. Al cargar, alinear también la cabecera, para no perderla al borrar los datos.

### 161. [CORREGIDO] Cambiar mayúsculas u ordenar líneas con varias celdas elegidas junta todo el texto en una sola

**Gravedad:** media · **Dónde:** `src/app/mainwindowmenus.cpp:343`

**Caso.** Seleccionar cuatro celdas (uno, x, dos, y) y Editar > Transformar texto > MAYÚSCULAS. Las cuatro se vacían y la última queda «UNOXDOSY». Con Editar > Ordenar líneas, «unoxdosy». Esperado: transformar cada celda, como hace Negrita. Se puede deshacer.

**Comprobación.** Reproducido con las acciones reales del menú y cuatro celdas elegidas (uno, x, dos, y). MAYÚSCULAS deja tres vacías y la última «UNOXDOSY»; Ordenar líneas y Tipografía inteligente, «unoxdosy». Causa: insertText(fn(selectedText())) en applyToSelection y en sortAction, sin mirar hasComplexSelection(); minúsculas y Capitalizar usan el mismo código. Bajo la gravedad a media: el destrozo se ve al momento y un solo Deshacer lo revierte entero (comprobado).

**Arreglo propuesto.** Si cursor.hasComplexSelection(), aplicar la función celda a celda (selectedTableCells) en un solo bloque de edición, y no hacer nada en Ordenar líneas.

### 162. [EN PARTE] Al crear una tabla desde el portapapeles se parten los campos entre comillas con comas o saltos

**Lo que queda.** un texto de dos columnas con tabuladores dentro de las comillas puede leerse de dos maneras igual de regulares, y el mismo texto pediría resultados distintos. Se mantiene la lectura corriente.

**Gravedad:** media · **Dónde:** `src/markdown/csvtable.cpp:74`

**Caso.** Pegar «nombre,ciudad\n"Perez, Ana",Leon\n"di ""hola""",x». Salen tres columnas: «"Perez», «Ana"» y «Leon», con las comillas a la vista. Con «a,b\n"uno\ndos",x» dice que no hay datos de tabla. Tampoco reconoce el punto y coma, que es lo que exporta Excel en español («1,5;2,5»).

**Comprobación.** Reproducido con la acción real: «"Perez, Ana",Leon» sale en tres columnas con las comillas a la vista, «""» no se reduce y un campo CSV con salto dentro da «no contiene datos de tabla». Añadido: también falla con tabuladores, que es lo que copian las hojas de cálculo; «a\tb\n"uno\ndos"\tx» sale partido en dos filas (["uno][] y [dos"][x]). Causa: detectDelimited hace split por línea y por delimitador sin tratar comillas. Corrección: el punto y coma no es un error sino una mejora, porque la ayuda y csvtable.h dicen que solo se admiten tabuladores y comas. El manual sí promete «un archivo CSV», así que las comillas son un fallo real.

**Arreglo propuesto.** Un lector de CSV según RFC 4180 (comillas, "" y saltos dentro del campo) que recorra el texto entero, y el punto y coma como tercer separador.

**También visto como:** Tabla desde el portapapeles no entiende las comillas de CSV ni las celdas de varias líneas.

### 163. [CORREGIDO] Ordenar una tabla por una columna coloca mal los decimales con coma, los millares, los importes y las fechas

**Gravedad:** media · **Dónde:** `src/markdown/tablesort.cpp:15`

**Caso.** Ascendente: 10,5 / 9,5 / 100 / 2,25 queda «10,5 ; 100 ; 2,25 ; 9,5». 1.000 / 200 / 1.500 / 900 queda «1.000 ; 1.500 ; 200 ; 900» (lee 1.000 como 1). «10 €, 9 €, 100 €» queda «10 € ; 100 € ; 9 €»; igual con % y con el menos tipográfico (−1 antes que −5). Basta un «-» en una columna numérica para que 100 vaya antes que 9. Las fechas dd/mm/aaaa se ordenan por el día. La interfaz es en español y nada avisa.

**Comprobación.** Reproducido con TableController::sortByColumn(true). Coma: 10,5; 100; 2,25; 9,5. Miles: 1.000; 1.500; 200; 900. Euro: 10; 100; 9. Porcentaje: 10; 100; 9. U+2212: −1; −5; 3. Con un «-»: -; 100; 20; 9. Con punto decimal ordena bien. Causa: parseNumber usa QString::toDouble (locale C) y looksNumeric pasa a texto toda la columna si un solo valor no es número. Matices: tablesort.h documenta «decimal con punto, locale C», así que es una limitación consciente en el código, pero no figura en CLAUDE.md, ni en ERRORES-DETECTADOS.md, ni en el manual, que promete que «detecta si la columna es numérica». Con coma decimal o punto de millar el resultado es claramente incorrecto para la interfaz en español. Las fechas dd/mm/aaaa sí quedan por día (01/12/2024; 03/05/2025; 15/01/2023, probado), pero reconocerlas es una mejora: el programa solo ofrece número o texto. Moneda y porcentaje también rozan la mejora. No se pierden datos y se puede deshacer.

**Arreglo propuesto.** Leer los números con la notación del idioma (coma decimal y grupos de millar), quitando moneda, % y espacios y aceptando U+2212; tomar «-» como celda vacía; y reconocer dd/mm/aaaa y aaaa-mm-dd.

### 164. [CORREGIDO] Las fórmulas que no dibujan nada desaparecen del archivo al guardar

**Gravedad:** media · **Dónde:** `src/math/mathblocks.cpp:447`

**Caso.** Abrir y guardar un texto con `${}$`, `$\text{}$`, `$\!$` o un bloque vacío `$$` / `$$` preparado para rellenarlo. Se guarda sin ellos. Insertar `{}` o `\!` con el diálogo tampoco inserta nada.

**Comprobación.** Reproducido con sonda propia sobre MainWindow (openPathInTab + DocumentIo::write, leyendo el disco). `antes ${}$ despues`, `$\text{}$` y `$\!$` se guardan como `antes  despues`; `Uno / $$ / $$ / Dos` y `$$ / (vacía) / $$` se guardan como `Uno / Dos`. isModified() es falso al abrir. Insertar `{}` con el diálogo real no inserta nada. Causa: renderFormulaRuns/renderTexAsRuns devuelve una lista vacía (o solo saltos, que son bloques sin fragmento) y applyReplacements borra el código en línea sin poner nada que lleve MathTex. Caso mínimo: `${}$`. Corrección: `${}^{14}C$`, que es el uso normal de `{}`, se conserva; solo desaparecen fórmulas que no dibujan nada, así que baja a media. El caso más realista es el bloque `$$` vacío preparado para rellenar. No figura en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En renderFormulaRuns, si el texto total de los runs está vacío (o es solo un salto), emitir un run visible con el propio TeX, para que la fórmula siga existiendo y se pueda editar.

### 165. [CORREGIDO] Una fórmula de varias líneas dentro de una cita muestra y exporta los signos > de la cita

**Gravedad:** media · **Dónde:** `src/math/mathblocks.cpp:220`

**Caso.** `> $$` / `> \frac{x}{2}` / `> + 1` / `> $$`. La fórmula se lee como «> x/2 > + 1», el diálogo de edición enseña los `>` y el .tex exportado contiene `>` dentro de `$$`, así que en el PDF salen signos «mayor que».

**Comprobación.** Reproducido con `> $$ / > \frac{x}{2} / > + 1 / > $$`: MathTex es `\n> \frac{x}{2}\n> + 1\n> ` y toLatex escribe esos `>` dentro de `$$` en el quote, de modo que salen como signos «mayor que». Pandoc, con un caso equivalente (`> $$ / > x / > y / > $$`), da el TeX `x / y` sin los `>`. Causa: findMath toma s.content de text.mid() sin quitar el prefijo de cita de las líneas siguientes. El guardado sale igual en este caso 2D. La sangría de lista se cuela igual, pero en TeX el espacio no importa.

**Arreglo propuesto.** Quitar de cada línea del contenido el prefijo de cita (y la sangría de la lista) al cargar. Al guardar, reponer en los saltos internos el prefijo del bloque donde está la fórmula, como hace mdwrap con los saltos forzados.

### 166. [CORREGIDO] Muchas órdenes corrientes de fórmulas escritas sin llaves se ven tal cual en vez de dibujarse

**Gravedad:** media · **Dónde:** `src/math/texparser.cpp:807`

**Caso.** `$\hat x$`, `$\vec v$`, `$\mathcal L$`, `$\mathbf x$`, `$\mathbb R$`, `$\frac12$`, `$x_\text{max}$` y `$e^\sqrt{x}$` son TeX válido y habitual. Se ven «\hat x», «\vec v», «\frac12», «x_\textmax», y la raíz del exponente sale vacía. `$\mathbb{E}[X]$` y `$\mathbb{F}_2$` se ven «\mathbbE[X]» (solo están R, N, Z, Q, C y P). `$x^ 2$` eleva el espacio y deja el 2 en la línea base.

**Comprobación.** Reproducido con renderTexAsRuns y pintando con paintFormula (imagen revisada). Salen en crudo `\hat x`, `\vec v`, `\mathcal L`, `\mathbf x`, `\mathbb R`, `\frac12`, `\mathbb{E}[X]` (se ve `\mathbbE[X]`), `\mathbb{F}_2`, `x_\text{max}`, `x_\mathrm{max}` y `x^\frac{1}{2}`; `x^ 2` eleva el espacio y deja el 2 en la línea base. Con llaves, `\hat{x}`, `\mathbf{x}`, `\mathbb{R}` y `\frac{1}{2}` van bien. pdflatex compila todas esas entradas. Corrección: `$e^\sqrt{x}$` NO es TeX válido (pdflatex: «Missing { inserted»), así que ese ejemplo se descarta. Causa: las órdenes exigen `{` detrás, y parseScript/readScriptArg leen solo el nombre de la orden, sin su argumento. No está entre las limitaciones documentadas. Solo afecta a la vista y a los formatos que usan los runs; el archivo y el LaTeX conservan el TeX.

**Arreglo propuesto.** Una función «leer argumento» común a los dos motores: salta espacios y acepta grupo, carácter u orden con sus propios argumentos. Usarla en \frac, \binom, acentos, alfabetos y scripts. Para \mathbb, componer cualquier letra con U+1D538… y las excepciones, como styledLetter.

### 167. [CORREGIDO] Las matrices con columnas indicadas (array) pintan esa indicación dentro de la primera celda

**Gravedad:** media · **Dónde:** `src/math/mathlayout.cpp:331`

**Caso.** `$$\begin{array}{cc} 1 & 2 \\ 3 & 4 \end{array}$$` se dibuja con «cc 1» en la primera celda. En `cases`, `\\[4pt]` pinta «[4pt]» al principio de la fila siguiente.

**Comprobación.** Sonda propia con measureFormula/paintFormula y con MainWindow real (setBodyMarkdown + captura del editor). `\begin{array}{cc} 1 & 2 \\ 3 & 4 \end{array}` se ve «cc 1  2 / 3  4»; la misma con `matrix` sale bien. `\begin{cases} x \\[4pt] y \end{cases}` pinta «[4pt] y». Causa: makeMatrix lee solo `{env}` y readMatrixCells empieza justo detrás, así que `{cc}` entra en la primera celda; tras `\\` se salta exactamente 2 caracteres. No figura entre las limitaciones de CLAUDE.md (solo cita align/aligned) ni en ERRORES-DETECTADOS.md. Solo afecta al dibujo: el TeX se guarda intacto.

**Arreglo propuesto.** Si el entorno es array (o alignedat), consumir el `[pos]` opcional y el grupo de columnas, y aprovecharlo para la alineación. En readMatrixCells, tras `\\`, saltar `*` y `[…]`.

### 168. [CORREGIDO] La norma y las matrices de doble barra se dibujan con una sola barra

**Gravedad:** media · **Dónde:** `src/math/mathlayout.cpp:268`

**Caso.** `$\|x\|$` (norma) se ve «|x|» (valor absoluto), y `\begin{Vmatrix}a\end{Vmatrix}` se dibuja igual que `vmatrix` (determinante). Cambia el significado de lo escrito.

**Comprobación.** Vmatrix y vmatrix se dibujan idénticas, con una barra (matrixDelim devuelve DelimBar para las dos). `\|x\|` sale «|x|» en los runs en línea (renderFormulaRuns), en texToUnicode (exportaciones sin formato rico) y en el motor 2D. En LaTeX `\|` es la doble barra (U+2016), así que se lee otra cosa: norma como valor absoluto, matriz de norma como determinante. No está documentado como limitación. El TeX guardado no cambia. El caso de `\left\|` (readTokenAsUnicode) es solo por lectura.

**Arreglo propuesto.** Emitir U+2016 para `\|` en los tres sitios y añadir un DelimDoubleBar que pinte dos líneas.

### 169. [CORREGIDO] Las fórmulas que siguen al cierre de una fórmula de varias líneas se quedan como texto

**Gravedad:** media · **Dónde:** `src/math/mathblocks.cpp:228`

**Caso.** `$$` / `a` / `$$ y luego $x_1$ con $y_1$`: las dos fórmulas de detrás se ven como texto `$x_1$`.

**Comprobación.** `$$⏎a⏎$$ y luego $x_1$ con $y_1$ fin` carga una sola fórmula y el resto se ve como texto `$x_1$`; con `$$a$$` en una línea salen las tres. Causa: en findMath, tras el cierre multilínea se hace `continue` a la línea siguiente. El comentario lo llama «simplificación consciente», pero no está en CLAUDE.md ni en ERRORES-DETECTADOS.md. Es MÁS GRAVE que lo informado: al quedar como prosa sin proteger, el guardado cambia el TeX. Visto: `$$⏎a⏎$$ $\hat x\,y\;z$` se guarda `$\\hat x\,y\;z$` (la barra de la orden se duplica y la fórmula queda rota en el archivo), y `… $$ dos $a_1*b$ y *c$` se guarda `$a_1\*b$ y \*c$`. Además, `$a*b$ z $c*d$` se ve en cursiva sin los asteriscos. Y si en esa línea se abre otro `$$` multilínea, tampoco se reconoce y sus líneas se juntan en `$$ b $$`. Sube a media por estropear el archivo, aunque escribir más fórmulas tras un `$$` de cierre es poco habitual.

**Arreglo propuesto.** Tras cerrar, seguir el bucle normal en la misma línea desde closeAt + 2.

### 170. [CORREGIDO] Un documento que empieza por una raya «---» esconde todo hasta la siguiente raya

**Gravedad:** media · **Dónde:** `src/io/documentio.cpp:33`

**Caso.** Abrir «---\n\n# Titulo\n\nTexto importante\n\n---\n\nResto\n». Solo se ve «Resto»: el título y el texto se toman por front matter, no se ven, no se editan y no se exportan. Con un front matter vacío («---\n---\n\n# Titulo… ---») pasa lo mismo. En disco no se pierden. Esperado: una raya seguida de una línea en blanco es una regla horizontal (criterio de Pandoc), y un front matter vacío acaba en su segunda raya.

**Comprobación.** Reproducido con openPathInTab: «---\n\n# Titulo\n\nTexto importante\n\n---\n\nResto» muestra solo «Resto» y el resto queda en frontMatter(); con front matter vacío «---\n---\n\n# Titulo…---» pasa lo mismo. Causa: la expresión de takeFrontMatter exige al menos un salto entre apertura y cierre (no reconoce el cierre inmediato) y no mira si la línea tras la apertura está en blanco. El caso del front matter vacío es inequívocamente erróneo; el de la línea en blanco depende del criterio (Pandoc lo trata como regla; otros programas, como Jekyll, lo tomarían por metadatos), pero para CommonMark es una regla y aquí se oculta contenido. No se pierde en disco. Las entradas [CORREGIDO] cubren solo el cierre con «...» y el «---» que escribía el propio programa (ahora guarda «- - -»), así que solo afecta a archivos escritos fuera.

**Arreglo propuesto.** No reconocer front matter si la línea que sigue a la apertura está en blanco, y admitir el cierre justo después de la apertura.

### 171. [CORREGIDO] Un archivo binario o en UTF-16 sin marca se abre como Markdown sin avisar y se destroza al guardar

**Gravedad:** media · **Dónde:** `src/io/literaltext.cpp:29`

**Caso.** Abrir un .md en UTF-16 sin BOM, o un binario corto sin extensión cuyos bytes sean UTF-8 válido. Se carga con cada NUL convertido en U+FFFD, y guardar lo escribe así. Con extensión .txt el mismo contenido se rechaza con aviso. Esperado: el mismo rechazo en los .md.

**Comprobación.** Reproducido con startSession(archivo), teclear y FileController::save. Un .md en UTF-16LE sin BOM se abre sin diálogo y se guarda como «\#\uFFFD \uFFFDT\uFFFDi...». «abc\0def» en un .md o en un archivo sin extensión se guarda como abc U+FFFD def. Los mismos bytes en .txt se rechazan con «No se pudo abrir». El UTF-16 con BOM sí se lee bien. Causa: DocumentIo::load solo consulta mdliteral::isUnicodeText (literaltext.cpp:22-32), que mira únicamente si el UTF-8 es válido; el rechazo del NUL (isUnsafe) está solo en decode(), que usan los literales. CLAUDE.md dice que lo que no es UTF-8 no se carga, «tampoco un .md», porque guardar haría definitiva la pérdida. Caso mínimo: archivo sin extensión con «abc\0def\n». No está en ERRORES-DETECTADOS.md. Matiz: solo se daña el disco si el usuario edita y guarda, y lo abierto ya se ve roto en pantalla. El arreglo propuesto no debe tocar la rama con BOM UTF-16, que vuelve antes con true.

**Arreglo propuesto.** Hacer que isUnicodeText devuelva false si el texto decodificado contiene U+0000.

### 172. [CORREGIDO] Guardar un Markdown creado en Windows cambia sus finales de línea sin avisar

**Gravedad:** media · **Dónde:** `src/io/documentio.cpp:266`

**Caso.** En Linux o macOS, abrir un .md con CRLF (creado en Windows), cambiar una palabra y guardar. Obtenido: cambian todas las líneas del archivo y en un repositorio el diff es el archivo entero. El BOM también desaparece. Los literales conservan ambas cosas y avisan si van a unificar los saltos; en Markdown no hay ningún aviso.

**Comprobación.** Reproducido en Linux por la vía normal: «uno\r\n\r\ndos\r\n» en .md, tras teclear una letra y guardar, queda «uno\n\ndosX\n\n»; «BOM+uno» queda sin BOM. El mismo contenido CRLF en .txt conserva los CRLF. No hay ningún aviso: hadMixedEol solo se rellena en loadLiteral. Causa: load() abre con QIODevice::Text y descarta el BOM al decodificar, y write() escribe con QIODevice::Text sin usar m_bom ni m_eol. En Windows, por la misma razón, un .md con LF debería pasar a CRLF (deducido del código, no ejecutado). La ida y vuelta byte a byte solo está prometida para los literales, pero el cambio en Markdown no figura como limitación en CLAUDE.md, en la ayuda ni en ERRORES-DETECTADOS.md. No se pierde contenido: el efecto es un diff del archivo entero.

**Arreglo propuesto.** Guardar m_bom y m_eol también al cargar Markdown y escribir con mdliteral::encode(frontMatter + cuerpo, m_bom, m_eol).

### 173. [CORREGIDO] Tras guardar un documento en otra carpeta, sus imágenes se siguen buscando en el sitio anterior

**Gravedad:** media · **Dónde:** `src/io/documentio.cpp:253`

**Caso.** Documento nuevo, guardarlo como n.md y poner una imagen con ruta relativa que está junto a él. El programa genera esa ruta al pegar o insertar en un documento ya guardado. Obtenido: la imagen no se resuelve hasta cerrar y reabrir. Lo mismo con los enlaces relativos (Ctrl+clic). Con «Guardar como» en sub/, las rutas se resuelven contra la carpeta vieja. Esperado: la carpeta del archivo recién guardado.

**Comprobación.** Reproducido con la función real de pegar imagen. Documento nuevo, guardado en sub/n.md: la baseUrl sigue vacía. InsertController::pasteImageFromClipboard crea sub/imagen-….png e inserta la ruta relativa, pero no se ve (0 píxeles rojos en la captura del editor; 30000 tras reabrir). Al guardar en otra/n.md, la baseUrl sigue en sub/, y openLink("z.md") abre sub/z.md en vez de otra/z.md. Causa: DocumentIo::write (documentio.cpp:253) no llama a setBaseUrl; solo lo hacen load, loadLiteral y loadFromString. Es muy habitual: afecta a toda imagen pegada o insertada desde la carpeta del documento en uno recién creado. El archivo guardado es correcto, y se arregla al reabrir. Excepción: si al guardar cambia el formato (.txt a .md), writeToFile recarga y la base queda bien.

**Arreglo propuesto.** En write(), tras guardar, poner la baseUrl de la carpeta de `path` si ha cambiado y rehacer la maqueta (markContentsDirty) para que se recarguen las imágenes.

### 174. [CORREGIDO] Guardar con un punto en el nombre («Informe v1.5») no añade .md y convierte el documento en texto plano

**Gravedad:** media · **Dónde:** `src/io/filecontroller.cpp:219`

**Caso.** Documento Markdown, Guardar como, escribir «Informe v1.5» (o «Acta 12.03», «Sr. Pérez»). Obtenido: se guarda «Informe v1.5» sin .md, y la pestaña se recarga como texto literal con las marcas a la vista y sin herramientas de formato. Esperado: «Informe v1.5.md».

**Comprobación.** Reproducido con FileController::saveAs y el diálogo de Qt, con el filtro «Archivos Markdown» elegido: «Informe v1.5» y «Sr. Pérez» se guardan sin .md y la pestaña pasa a literal; «Informe» sí queda como Informe.md. Causa: filecontroller.cpp:219 y mdsavepath::withExtension (savepath.cpp:12) solo miran si QFileInfo::suffix() está vacío, y aquí vale «5» o « Pérez»; después writeToFile ve que forPath da OtherText y recarga como texto. Abrir como literal una extensión desconocida es intencionado, pero no lo es tomar por extensión cualquier punto con el filtro Markdown elegido. No se pierde contenido: basta renombrar el archivo. Con un diálogo nativo que añada la extensión por su cuenta no se vería; no se probó ninguno. El arreglo debe seguir preguntando si el nombre completo ya existe.

**Arreglo propuesto.** Si el documento es Markdown, el filtro elegido no es «Todos los archivos» y la extensión no está en el catálogo (mdformat::isKnown), añadir la del filtro. La condición de mdsavepath::withExtension necesita el mismo cambio.

### 175. [CORREGIDO] Al cambiar de idioma, lo que se descartó se ofrece para recuperar en el siguiente arranque

**Gravedad:** media · **Dónde:** `src/app/mainwindow.cpp:407`

**Caso.** Editar, esperar al autoguardado, Ver → Idioma → English y responder «Descartar». Obtenido: el borrador sigue en disco. En el siguiente arranque se ofrece recuperar un trabajo ya descartado. Esperado: se borra, como hacen closeTab y closeEvent.

**Comprobación.** Reproducido: editar, autosaveDraft, setLanguage y «Descartar» dejan 1 borrador en disco. Sigue ahí tras abrir la ventana nueva con relaunchSession y cerrarla limpiamente, y el siguiente startSession ofrece recuperar i.md con el texto descartado. Causa: setLanguage (mainwindow.cpp, bucle final de las pestañas, en torno a 427) no llama a recovery()->clearDraft(), como sí hacen closeTab (1170) y closeEvent (1236); la ventana nueva usa otro slot y no puede limpiarlo. ERRORES-DETECTADOS.md lo da por [CORREGIDO] en la entrada «cerrar con Descartar no borra el borrador», que cita expresamente el bucle de setLanguage: esa parte sigue ocurriendo. No se pierden datos por sí solo, pero al aceptar se superpone texto descartado al archivo, y puede desembocar en el caso del index 4.

**Arreglo propuesto.** En el bucle final de setLanguage que recorre las pestañas, llamar a s->recovery()->clearDraft().

**También visto como:** Cambiar de idioma eligiendo «Descartar» deja el borrador: en el siguiente arranque se ofrece recuperar lo descartado.

### 176. [CORREGIDO] Si otro programa borra un archivo abierto, al cerrarlo se pierde la única copia sin preguntar

**Gravedad:** media · **Dónde:** `src/app/mainwindow.cpp:380`, `src/io/diskwatcher.cpp:100`

**Caso.** Con v.md abierto y sin cambios, otro programa lo borra (un git checkout, un rm por error). Solo sale un mensaje de 6 s en la barra de estado, y solo si la pestaña es la activa. Al cerrar la ventana no se pregunta nada y el contenido ya no está en ninguna parte. Esperado: marcarlo como modificado y ofrecer guardarlo.

**Comprobación.** Reproducido: v.md abierto sin cambios y borrado por fuera. Sale el mensaje «El archivo se eliminó o movió en disco.», isModified() sigue en false, y close() cierra con 0 diálogos y el archivo no existe: se va la última copia. Causa: el manejador de diskVanished (mainwindow.cpp:383) solo muestra un mensaje de 6 s, y solo si la pestaña es la activa; una en segundo plano no dice nada. isModified() compara con la línea base sin mirar si el archivo existe, así que maybeSave no pregunta. No está en ERRORES-DETECTADOS.md: lo anotado allí es la revigilancia cuando el archivo se recrea. Matiz: el archivo lo borró otro programa, no este, y con el documento abierto todavía se puede guardar. Marcarlo como modificado tiene un efecto que hay que cuidar: si el archivo reaparece (git checkout), dejaría de recargarse solo y preguntaría, así que hay que reponer la línea base.

**Arreglo propuesto.** Al recibir diskVanished, en cualquier pestaña, llamar a documentIo()->markDifferentFromDisk() y refrescar el título y la pestaña. Si el archivo reaparece igual, reponer la línea base.

**También visto como:** Si se borra el archivo de una pestaña en segundo plano, no se avisa nunca, y al cerrarla se pierde el texto sin preguntar.

### 177. [CORREGIDO] Al pasar una pestaña a otra ventana tras «Descartar», se vuelve a preguntar si guardar

**Gravedad:** media · **Dónde:** `src/app/mainwindow.cpp:1164`, `src/app/mainwindow.cpp:871`, `src/app/mainwindowsession.cpp:82`

**Caso.** Una pestaña tiene cambios, se elige «Abrir en una nueva ventana» (o se arrastra) y se responde «Descartar». La otra ventana abre la versión del disco y la original vuelve a preguntar «¿Quieres guardarlos?». Con «Cancelar» el documento queda abierto en las dos; con «Guardar» se escribe lo que se había descartado. Esperado: una sola pregunta y que la pestaña se cierre.

**Comprobación.** Comprobado con sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-instancias-1/v.cpp). Llama a openInNewWindow() real, que lanza un proceso --new-window con la versión del disco, y luego a closeTabForPath(), que es lo que hace main() al recibir kAdopted. Con «Descartar» en la primera pregunta sale una segunda idéntica. Si ahí se pulsa «Guardar», el disco pasa de «texto a» a «texto aXX», es decir, se escribe lo que se había descartado, con la otra ventana ya abierta sobre la versión vieja. Causa: maybeSave() devuelve true con Discard sin cambiar el estado del documento, y closeTabImpl (mainwindow.cpp, línea 1164 aprox.) vuelve a llamarlo. Con «Cancelar» la pestaña se queda y el archivo está abierto en las dos ventanas; esto se deduce del código (closeTabImpl vuelve sin cerrar), porque el recorte de la salida no mostró esa variante. startTabDrag usa la misma secuencia maybeSave -> kAdopted, pero el arrastre solo se ha comprobado leyendo el código. No figura en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Recordar en la pestaña que sus cambios se descartaron para el traspaso (y la revisión del documento en ese momento), y no volver a preguntar en closeTabForPath si no ha cambiado desde entonces.

**También visto como:** Al pasar una pestaña a otra ventana tras «Descartar», se vuelve a preguntar si guardar; Pasar una pestaña a otra ventana descartando los cambios pregunta dos veces.

### 178. [CORREGIDO] En los bloques de código, un // o # dentro de un texto entre comillas se pinta como comentario

**Gravedad:** media · **Dónde:** `src/highlight/codehighlighter.cpp:234`

**Caso.** Bloque ```json con `"paths": {"@/*": ["src/*"]},` (un tsconfig corriente) seguido de más líneas; o ```cpp con `glob("src/*.cpp");`; o `"url": "https://example.com"`; o ```python `color = "#ff0000"`. Obtenido: desde el `/*` de la cadena todas las líneas siguientes del bloque salen en verde cursiva de comentario; la URL queda partida en cadena + comentario. También en lenguajes de comentario `#`: `${#a[@]} $#`, `http://x/a#b`, y en un ```css (familia genérica) toda la línea `#menu {…}`. Al exportar, el color se hornea y pasa a HTML/PDF/DOCX. Esperado: el interior de una cadena no abre comentarios.

**Comprobación.** Sonda propia: abrir un .md en MainWindow y leer los formatos del editor WYSIWYG. En ```json, `"paths": {"@/*": ["src/*"]},` se pinta como cadena `"@` y comentario desde `/*`; las líneas siguientes (`"n": 1,` y la URL) salen enteras en #008000 cursiva. En ```cpp, `glob("src/*.cpp");` tiñe también `return x;`. En ```python, `"#ff0000"` es comentario desde `#`. `${#a[@]} $#` en bash y `#menu { color: red }` en css también salen como comentario. cloneForExport().toHtml() lleva el color y la cursiva horneados. Causa: rulesFor/highlightBlock aplican cada regla sobre la línea entera y la última gana; highlightMultilineComments busca `/*` con indexOf sin saber de cadenas. El daño acaba en el siguiente `*/` o al final de la valla (no pasa a la siguiente). Solo afecta al color, no al texto. No está en ERRORES-DETECTADOS.md. Corrección: al arreglarlo hay que cuidar los apóstrofos sueltos dentro de comentarios (`// don't`), que hoy salen bien porque el comentario se aplica el último. El caso css es distinto: es la familia genérica, que aplica `#` a cualquier lenguaje desconocido.

**Arreglo propuesto.** Recorrer la línea una sola vez, de izquierda a derecha, con una alternancia cadena|comentario (gana lo que empieza antes) y no buscar `/*` dentro de las cadenas ya reconocidas. Para `#`, exigir principio de línea o espacio delante.

### 179. [CORREGIDO] El esquema de un YAML omite claves con llaves, corchetes o muy largas y descoloca lo que contienen

**Gravedad:** media · **Dónde:** `src/highlight/datasyntax.cpp:245`

**Caso.** Un OpenAPI: `paths:\n  /users:\n    get: …\n  /users/{id}:\n    delete: …`. Obtenido en el esquema: `/users` con `get` y `delete` dentro; `/users/{id}` no aparece. Lo mismo con `${{ if … }}:` de GitHub/Azure, `c#: 1` y las claves largas de pnpm-lock.yaml. Además esas claves quedan sin color. Esperado: en contexto de bloque, `{}[],` y una `#` sin espacio delante son caracteres normales de una clave.

**Comprobación.** Abierto un .yaml en MainWindow y leído el QTreeWidget del panel de esquema: con `/users`, `/users/{id}`, `c#: 1`, una clave de 210 caracteres y `${{ if x }}:` no aparece ninguna de las cuatro últimas, y `delete` queda como hijo de `/users`. Los hijos `z` y `w` de las claves de primer nivel perdidas se cuelgan de `paths`. Esas líneas no llevan ningún token de color. PyYAML 6.0.2 acepta `/users/{id}`, `c#` y `${{ if x }}` como claves, así que el esperado es correcto. Causa: la expresión `key` de scanYaml excluye `#[]{},` siempre, aunque `flow` sea falso, y matchAt corta a 200 caracteres. OpenAPI con parámetros en la ruta es un uso corriente. Solo afecta a la presentación y a la navegación, el archivo no cambia.

**Arreglo propuesto.** Fuera de una colección en línea (flow == false), usar otra expresión que admita `[]{},` tras el primer carácter y `#` si no va tras un espacio, y pasar a matchAt un límite mayor para la clave (o buscar el `: ` a mano).

### 180. [CORREGIDO] En CSS, Intro tras una regla que empieza por # no sangra ni baja la llave de cierre

**Gravedad:** media · **Dónde:** `src/editor/codeedit.cpp:212`

**Caso.** En un .css, escribir `#menu {` (la llave se cierra sola) y pulsar Intro. Obtenido: `#menu {\n|}`, sin sangría; al seguir, `#menu {\ncolor: red;`. Con `.menu {` funciona: `.menu {\n  |\n}`. Esperado: lo mismo con ambos.

**Comprobación.** Con teclas reales en un .css: `#menu {` + Intro + `color: red;` da `#menu {\ncolor: red;}`. Con `.menu {` y con `ul #menu {` sale bien (`{\n  color: red;\n}`). Causa exacta: en mdcode::newLine, la condición `content.startsWith('#')` se aplica a toda sintaxis con corchetes, no solo a las que comentan con `#`. Solo falla si la línea EMPIEZA por `#`. No se pierde nada, es una ayuda al teclear que falla en un selector muy común; está en el límite entre media y baja.

**Arreglo propuesto.** Aplicar la condición `content.startsWith('#')` solo a Syntax::Yaml y Syntax::Ini.

### 181. [CORREGIDO] En YAML, Intro tras «- |» añade otro elemento en vez de entrar en el texto

**Gravedad:** media · **Dónde:** `src/editor/codeedit.cpp:78`

**Caso.** Lo habitual en GitLab CI: `script:\n  - |` + Intro + `echo hola`. Obtenido: `script:\n  - |\n  - echo hola` (un bloque vacío y otro elemento de la lista). Esperado: `  - |\n      echo hola`, como ya hace con `run: |`.

**Comprobación.** Con teclas reales en un .yml: `script:\n  - |` + Intro + `echo hola` da `  - |\n  - echo hola`, y lo mismo con `- >-`. `run: |` y `- run: |` sangran bien, así que la intención existe y este caso se escapa. El resultado es un YAML con otro significado (un elemento vacío y otro suelto), visible al momento. Causa: opensBlock exige `:` delante del `|`/`>`, y yamlPrefix acaba en la rama que pone otro `- `. Corrección al arreglo propuesto: la alternativa `\\s[|>]…$` daría falsos positivos con un texto como `- echo a >`; hay que exigir que la cabecera sea el contenido ENTERO del elemento (`^[|>][+\\-0-9]*$` con marcador no vacío).

**Arreglo propuesto.** Que opensBlock admita también la cabecera como contenido entero del elemento: `(?:^|:\\s*|\\s)[|>][+\\-0-9]*$` además de `:\\s*$` (la primera forma solo si hay marcador de lista).

### 182. [CORREGIDO] Compactar o dar formato a un XML quita espacios del texto si hay un comentario entre dos elementos

**Gravedad:** media · **Dónde:** `src/io/datalayout.cpp:182`

**Caso.** `<p><b>uno</b> <!-- c --> <i>dos</i></p>` → Compactar. Obtenido: `<p><b>uno</b><!-- c --><i>dos</i></p>`: se pierde el espacio entre las palabras («unodos»). Sin el comentario se conserva, y datalayout.h promete dejar como están los elementos que separan sus hijos con espacios en la misma línea.

**Comprobación.** Por la vía real (EditorStack::layOutData(true) sobre un .xml abierto): `<p><b>uno</b> <!-- c --> <i>dos</i></p>` pasa a `<p><b>uno</b><!-- c --><i>dos</i></p>`. También con `<?pi x?>` y con el espacio a un solo lado del comentario. Sin comentario se deja intacto, como promete datalayout.h. Causa: en xmlTokens la comprobación solo mira si el token n-2 es End/Empty. Matiz al título: la pérdida del espacio entre palabras ocurre al COMPACTAR. «Dar formato» no las junta, pero reparte los elementos en líneas y añade espacio donde la cabecera dice que no se toca. Es un caso poco frecuente (contenido mixto sin texto directo y con comentario en la misma línea) y se puede deshacer. Al arreglarlo hay que respetar el caso de tst_datalayout con un comentario al final de línea y un salto antes del elemento siguiente, que sí debe reformatearse.

**Arreglo propuesto.** Al llegar a un elemento, retroceder saltando Blank, Comment y Other hasta el End/Empty anterior, y marcar el padre si hubo algún Blank y ninguno llevaba salto de línea.

### 183. [CORREGIDO] Un apóstrofo en un comentario al principio de un XML descuadra el color de todo el documento

**Gravedad:** media · **Dónde:** `src/highlight/htmlsyntax.cpp:86`

**Caso.** Abrir un .xml con `<!DOCTYPE a [\n<!-- it's -->\n<!ENTITY e "x">\n]>\n<a id="1">t</a>`. Obtenido: desde el apóstrofo todo se colorea como cadena hasta el siguiente `'` del archivo, o hasta el final. Esperado: el comentario como comentario y el resto normal.

**Comprobación.** Abierto un .xml con `<!DOCTYPE a [`, `<!-- it's -->`, `<!ELEMENT a (b|c)>`, `]>` y dos elementos: desde el apóstrofo todo el documento sale en color de cadena, y matchingBrackets no encuentra la pareja de `(`. Con `its` el resto se colorea bien y la pareja se encuentra (43). Causa: `<!DOCTYPE` entra en InTag, que trata `'` como apertura de un valor y no reconoce `<!--`. Matiz: aun sin apóstrofo, el comentario del subconjunto interno no se pinta como comentario, sino como atributos. Dura hasta el siguiente `'` o el final. Solo color y emparejado de corchetes; hace falta un DOCTYPE con subconjunto interno y un apóstrofo, poco habitual, así que está en el límite con baja. En un .dtd los comentarios van al nivel superior y no les afecta.

**Arreglo propuesto.** En InTag, para los dialectos Xml y Dtd, reconocer `<!--` y pasar a un modo comentario que al cerrar vuelva a InTag (un bit más en el estado); lo ideal es un modo propio para el interior de `[ … ]`.

### 184. [CORREGIDO] Los atajos de símbolos como :pi: se sustituyen también dentro del código

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:785`

**Caso.** En un bloque ```python, teclear «a[1:pi:2]». También en código en línea: Ctrl+E y «a:pi:b» da «aπb». Esperado: el código literal.

**Comprobación.** Tecleando en un bloque python: «a[1:pi:2]» -> guardado «a[1π2]». Dentro de código en línea: «cod a:pi:b» -> `cod aπb`. Fuera del código funciona como se espera. Causa: ni la rama del «:» en handleEditorKeyPress ni expandShortcodeBefore miran si el bloque o el formato es de código. Se altera el código sin aviso, pero hace falta que entre los dos puntos haya un nombre del catálogo.

**Arreglo propuesto.** No expandir si el bloque es de código o el carácter anterior al cursor tiene fontFixedPitch.

### 185. [CORREGIDO] Al abrir un documento por primera vez el cursor está al final y lo tecleado se añade allí

**Gravedad:** media · **Dónde:** `src/io/filecontroller.cpp:312`

**Caso.** Abrir un documento largo. Se ve el principio, pero al teclear sin haber hecho clic el texto se añade al final y la vista salta allí. Si solo se lee y se cierra, al volver a abrirlo aparece desplazado al final. Con el modo foco activo se abre directamente por el final. Un .txt sí empieza en la posición 0.

**Comprobación.** Sonda propia por openPathInTab con 300 párrafos. Al abrir por primera vez, pos=3491 de 3492 con scroll 0/6363. Al teclear X, va al último párrafo («Parrafo 299X») y la vista salta a 6359. Al cerrar y reabrir, scroll=6359. Causa: el cursor queda al final tras setMarkdown, y restoreCursorPosition sale sin moverlo si la posición guardada es <= 0. Añadido al informe: también falla si el usuario cierra con el cursor en el inicio (Ctrl+Inicio), porque la posición 0 se trata como «no guardada» y al reabrir vuelve a pos=3491. Por eso no basta con arreglar solo la primera apertura: hay que poner el cursor al principio siempre que pos <= 0. No he repetido el caso del modo foco ni el del .txt. No hay comentario que lo documente como intencionado.

**Arreglo propuesto.** Llevar el cursor al principio tras cargar (en DocumentIo::load o en restoreCursorPosition cuando pos <= 0).

### 186. [CORREGIDO] «Ir a encabezado» no funciona en la vista de código y enseña una lista desfasada

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:726`, `src/app/mainwindowinput.cpp:728`

**Caso.** Abrir un .md, Ver > Código fuente Markdown, Ctrl+G y elegir «C2». La orden está habilitada y sale el diálogo, pero el cursor del código no se mueve: se mueve el del editor oculto. Si se han cambiado los encabezados en el código, la lista enseña los antiguos.

**Comprobación.** Sonda propia: c.md en vista de fuente, con la acción «Ir a encabezado...» habilitada. Al elegir C2, el cursor del fuente sigue en «# C» y el que se mueve es el del WYSIWYG oculto. Tras reescribir el fuente como «# Nuevo» y esperar 600 ms, la lista sigue siendo «C, C2». Causa: goToHeading usa siempre m_stack->editor(), a diferencia de goToLine, que usa activeEditor(). El clic en el panel de esquema (headingActivated, mainwindow.cpp:192) tiene el mismo defecto por código: solo usa el editor de fuente si el documento es literal. Conviene arreglar los dos a la vez.

**Arreglo propuesto.** En modo fuente, sacar los encabezados del texto del editor de código con su línea y mover el cursor de activeEditor(). Si no, deshabilitar la orden en ese modo.

**También visto como:** «Ir a encabezado» en la vista de código mueve el cursor del editor oculto y deja la ventana sin foco; Ir a encabezado (Ctrl+G) no hace nada en la vista de código y enseña una lista desfasada.

### 187. [CORREGIDO] Lo escrito en la vista de código no marca la pestaña como modificada, y la marca del título desaparece al volver a ella

**Gravedad:** media · **Dónde:** `src/app/mainwindow.cpp:786`

**Caso.** b.md en vista de código, escribir algo: el título lleva [*] pero la pestaña no lleva el punto. Ir a otra pestaña y volver: tampoco el título indica cambios, aunque los hay sin guardar.

**Comprobación.** Sonda propia tecleando en la vista de fuente de b.md. El título queda modificado (mod=1), pero la pestaña sigue «b.md» sin punto, también 600 ms después. Al ir a otra pestaña y volver, mod=0 con isSourceDirty()=1. Causa: updateTabLabel y setActiveStack miran solo documentIo()->isModified(), que no ve el fuente sin volcar; otros sitios (mainwindowsession.cpp:245 y 327, mainwindowmenus.cpp:180) sí combinan ambos. Matices: al teclear otra vez el asterisco del título vuelve, y no hay pérdida, porque maybeSave vuelca el fuente antes de preguntar. Está en la parte baja de media.

**Arreglo propuesto.** Usar isModified() || split()->isSourceDirty() en los dos sitios.

**También visto como:** La marca de «modificado» desaparece del título al volver a una pestaña con cambios sin volcar en el código, y la pestaña no la muestra nunca.

### 188. [CORREGIDO] Abrir un archivo reemplaza un documento sin título escrito en la vista de código en vez de usar otra pestaña

**Gravedad:** media · **Dónde:** `src/app/mainwindow.cpp:1134`

**Caso.** Documento nuevo, vista de código, escribir, abrir b.md. Esperado: b.md en una pestaña nueva, como ocurre en la vista normal. Obtenido: «¿Quieres guardarlos?»; con Cancelar no se abre b.md, y con Descartar se pierde lo escrito.

**Comprobación.** Sonda propia: documento nuevo, vista de fuente, teclear y openPathInTab(b.md). Sale «El documento tiene cambios sin guardar. ¿Quieres guardarlos?» y con Cancelar b.md no se abre. El mismo caso en WYSIWYG abre b.md en otra pestaña sin preguntar. Causa: `reuse` solo mira isModified(), falso mientras el fuente no se ha volcado. Matiz: tras Cancelar, maybeSave ya ha volcado el fuente (la pestaña pasa a «• Sin título»), así que por código un segundo intento abriría pestaña nueva. Nada se pierde sin que el usuario elija Descartar. El arreglo propuesto es correcto.

**Arreglo propuesto.** Añadir !m_stack->split()->isSourceDirty() a la condición de reutilizar.

**También visto como:** Abrir un archivo desde fuera reemplaza el documento sin título que se escribe en vista de fuente, en vez de usar otra pestaña.

### 189. [CORREGIDO] En la vista dividida, las órdenes lanzadas desde la paleta o la barra de búsqueda actúan en el panel equivocado

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:782`, `src/app/mainwindowmenus.cpp:283`

**Caso.** Vista dividida, cursor en el panel de código (posición 0), Ctrl+Mayús+P, «Pegar como texto plano». Esperado: se pega donde está el cursor. Obtenido: se pega en el WYSIWYG, en la posición de su propio cursor. Lo mismo vale para MAYÚSCULAS, Ordenar líneas, Limpiar Markdown o deshacer.

**Comprobación.** Sonda propia en vista dividida con el foco en el fuente (hasFocus=1, pos=0). Con la paleta y «Pegar como texto plano», al volver hasFocus()=0 aunque window.focusWidget() sigue siendo el fuente, y el texto se pega al final del WYSIWYG («hola mundoPEG») en vez de en la posición 0 del fuente. Causa: commandPalette llama a trigger() nada más volver de exec(), y SplitViewController::activeEditor() decide por hasFocus(), que exige que la ventana ya esté reactivada. showSymbolPicker ya rodea este mismo problema con focusWidget(), y goToLine toma el editor antes de abrir su diálogo. LÍMITE: visto solo en offscreen; no se ha ejecutado en X11 ni Wayland para no tocar la pantalla del usuario. Ahí la reactivación llega como evento posterior, así que se espera lo mismo; en Windows y macOS no está comprobado. Por código afecta igual a las demás órdenes que usan activeEditor() (deshacer, rehacer, mayúsculas, ordenar líneas). Un arreglo sencillo es que activeEditor() mire el focusWidget() de la ventana.

**Arreglo propuesto.** Recordar el panel activo antes de abrir la paleta y devolverle el foco antes de trigger(), o que activeEditor() use el último panel enfocado.

**También visto como:** Tras «Reemplazar todo» en el panel de código, el menú Editar > Deshacer no deshace nada en la vista dividida.

### 190. [CORREGIDO] Al cerrarse una pestaña que no se está viendo, el programa salta a otro documento

**Gravedad:** media · **Dónde:** `src/app/mainwindow.cpp:1163`

**Caso.** Pestañas a, b, c y d. Se manda a.md a una ventana nueva y, mientras arranca, se vuelve a d.md para seguir escribiendo. Al llegar la confirmación se cierra a.md y la pestaña activa pasa a ser b.md, así que lo que se teclea cae en otro documento. Por el código, pasa lo mismo al cerrar con la X una pestaña que no es la activa. Esperado: seguir en d.md.

**Comprobación.** Reproducido con kAdopted enviado por el socket: [a,b,c,*d] pasa a [*b,c,d] al adoptar a.md. También comprobado con la X, que el informe solo deducía: con d activa, tabCloseRequested sobre b deja activa c en vez de d. Causa: closeTabImpl hace setCurrentWidget(stack) sin condiciones, solo útil para el posible diálogo de guardado, y al quitar la pestaña Qt elige la vecina en vez de la que estaba activa. La activación es intencionada para el diálogo, pero no hay nada que justifique no volver a la pestaña anterior. En el traspaso el cambio llega de forma asíncrona mientras se escribe, así que el usuario queda en otro documento; que lo tecleado caiga allí se deduce, no lo medí. Con la X es más leve, porque el usuario está mirando la barra de pestañas. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Activarla solo si hay cambios que preguntar, y al terminar volver a la pestaña que estaba activa, si sigue existiendo.

**También visto como:** Cerrar una pestaña de fondo, o un archivo que no abre, cambia la pestaña activa.

### 191. [CORREGIDO] Con otra carpeta temporal, una segunda ejecución no ve la ventana abierta y ofrece borrar sus borradores

**Gravedad:** media · **Dónde:** `src/app/singleinstance.cpp:199`

**Caso.** El editor está abierto desde el escritorio y se lanza otra vez desde una terminal con otro TMPDIR (exportado en el .bashrc, nix-shell, etc.), con los mismos HOME y XDG_RUNTIME_DIR. Resultado: no se le entrega el archivo, la instancia viva sale del registro y, al arrancar sin archivo, la nueva dice que hay documentos de «una sesión anterior». Elija lo que elija el usuario, se borran del disco los borradores de la ventana viva. Esperado: reconocer la instancia viva.

**Comprobación.** Reproducido con un borrador creado por el autoguardado real, no puesto a mano: la primera instancia abre a.md, se escribe en ella y a los 5 s hay recovery-draft-*.md. Una segunda instancia sin archivo y con el mismo TMPDIR no pregunta y el borrador sigue. Con otro TMPDIR y los mismos HOME y XDG_RUNTIME_DIR pregunta por «documentos con cambios sin guardar de una sesión anterior: a.md»; tras «Descartar» no queda ningún borrador y la primera sigue viva, pero fuera del registro. Causa: el registro está en RuntimeLocation y el socket es un nombre relativo, que QLocalServer pone en QDir::tempPath(); ServerNotFoundError se toma por muerta en trySend y en otherInstancesAlive. Es una vía por la que vuelve a ocurrir lo marcado [CORREGIDO] sobre recoverymanager.cpp:37. Que se borren también al elegir «Recuperar» lo dice el código (el bucle removeDraft es incondicional). Matices: el borrado solo ocurre si la segunda arranca sin archivo; con archivo abre otra ventana y saca del registro a la primera. Gravedad rebajada: requiere TMPDIR distintos, y el texto sigue en la ventana viva. Solo se pierde la red de seguridad, que se rehace en la siguiente edición, así que para perder datos haría falta además un cierre anómalo.

**Arreglo propuesto.** Usar para el socket una ruta absoluta dentro de la carpeta privada del registro, o anotar en él server.fullServerName(). Antes de retirar una entrada o de borrar borradores, comprobar además que el PID no sigue vivo.

### 192. [CORREGIDO] Un archivo que se abre desde fuera mientras la ventana se está cerrando se pierde sin aviso

**Gravedad:** media · **Dónde:** `src/app/main.cpp:151`

**Caso.** Se cierra la única ventana con cambios y sale «¿Quieres guardarlos?». Con la pregunta abierta, se hace doble clic en b.md en el explorador: el proceso nuevo entrega la ruta y termina con código 0. Al responder «Descartar» (o «Guardar»), la aplicación termina y b.md no se abre en ningún sitio. Esperado: que se abra.

**Comprobación.** Reproducido con el main.cpp real y build/md-editor como cliente. Con «¿Quieres guardarlos?» abierto por el cierre, `md-editor b.md` sale con 0. Tanto al responder Descartar como Guardar, la aplicación termina con 0 y b.md no está ni en openFiles ni en recentFiles. Causa: drainInbox deja el mensaje en `inbox` mientras hay un activeModalWidget(); al aceptarse el cierre vuelve app.exec() y main() no mira la cola. La variante durante la destrucción de la ventana no la probé. Gravedad rebajada: no se pierde contenido, b.md está intacto en disco y basta con volver a abrirlo; es una petición ignorada sin aviso.

**Arreglo propuesto.** Dejar de escuchar y salir del registro al aceptar el cierre. Al volver de app.exec(), si quedan rutas kOpen en `inbox` (o en conexiones pendientes), relanzar el programa con ellas o crear otra ventana.

### 193. [CORREGIDO] El programa puede fallar si una pestaña pasa a otra ventana con su menú abierto

**Gravedad:** media · **Dónde:** `src/app/mainwindow.cpp:854`

**Caso.** Con dos pestañas, se elige «Abrir en una nueva ventana» en a.md. Mientras arranca la otra ventana, se vuelve a hacer clic derecho en esa pestaña. Llega kAdopted, la pestaña se cierra por debajo del menú y, al elegir otra vez «Abrir en una nueva ventana», el programa falla y se lleva lo que no esté guardado en las demás pestañas. Esperado: que no pase nada.

**Comprobación.** Reproducido por la vía real: kAdopted enviado por el socket local con el menú contextual abierto y atendido por drainInbox, no llamando a closeTabForPath a mano. Con ASan: heap-use-after-free en EditorStack::documentIo() <- openInNewWindow (mainwindow.cpp:865) <- showTabContextMenu (854), liberado en ~EditorStack por el deleteLater. Sin sanitizers, violación de segmento (código 139). La guarda de main.cpp solo mira activeModalWidget(), y un QMenu es un popup; `stack` es un puntero crudo que se usa tras menu.exec(). Solo falla «Abrir en una nueva ventana»: las otras acciones usan copias en `info`. Gravedad rebajada: hay que reabrir el menú de esa misma pestaña en el intervalo de arranque de la otra ventana y repetir la misma orden. Lo no guardado en las demás pestañas suele quedar en el borrador de autoguardado, que se escribe cada 5 s. El arreglo propuesto es correcto (QPointer y activePopupWidget()).

**Arreglo propuesto.** Guardar `stack` en un QPointer y comprobarlo tras menu.exec(). Además, aplazar el buzón también con QApplication::activePopupWidget().

### 194. [CORREGIDO] En el modo sin distracciones con la búsqueda abierta, Esc no hace nada

**Gravedad:** media · **Dónde:** `src/view/distractionfreecontroller.cpp:41`

**Caso.** F11, Ctrl+F y pulsar Esc con el foco en el campo de búsqueda, las veces que sea. Obtenido: no pasa nada. Esperado: se cierra la barra y con otro Esc se sale del modo. Los menús están ocultos y el manual dice que se sale con ESC o F11.

**Comprobación.** Reproducido con teclas reales: F11, Ctrl+F y Esc tres veces con el foco en el QLineEdit de la barra: el modo sigue activo y la barra visible. Controles: fuera del modo, Esc cierra la barra; en el modo sin barra, Esc sale. Causa: dos QShortcut de Esc válidos a la vez (el de ventana de DistractionFreeController y el WidgetWithChildren de FindReplaceBar); Qt lo trata como ambiguo y solo emite activatedAmbiguously, que nadie conecta. Matiz: hay salidas: F11, el botón ✕ de la barra, o hacer clic en el editor y pulsar Esc (comprobado: sale del modo). No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Desactivar m_escShortcut mientras la barra tenga el foco, o conectar también activatedAmbiguously para que gane la barra.

### 195. [EN PARTE] Algunos dibujos SVG pequeños congelan la ventana al mostrarlos

**Lo que queda.** la zona de un filtro puesto sobre un texto, una imagen, un <use> con trazo o algo que se define más abajo sigue sin saberse, y se cuenta el dibujo entero. Es lo prudente, y con 17 407 SVG reales no cambia ningún resultado.

**Gravedad:** media · **Dónde:** `src/view/svgimage.cpp:161`

**Caso.** Abrir un .svg pequeño con un solo <path> discontinuo o muy cruzado, o con muchas clases CSS. El dibujo se hace en el hilo de la interfaz y se repite en cada pausa al escribir. Esperado: «demasiado complejo para la vista previa», como con los <use> encadenados.

**Comprobación.** mdsvg::render, llamado por SvgPane en el hilo de la interfaz, medido a 800x800 con generadores propios y repitiendo los del informe: 20 puntos con dasharray .1 y extremos redondos, 354 bytes: 6,9 s; 100 puntos, 899 bytes: 51 s; gráfica de 5000 puntos con '1 1' y extremos redondos: 5,9 s; path de 2000 puntos cruzados sin discontinuo: 3,9 s; 10000 clases CSS: 4,0 s. Causa: sanitized() solo limita el número de elementos (kMaxElements) y la profundidad, no el coste de cada trazo ni reglas CSS por elementos. CORRECCIÓN: el caso de 100 puntos sí termina (51 s con tope de 3 GB). Los archivos normales van bien: gráfica discontinua '4 2' de 5000 puntos 78 ms, de 1000 puntos 15 ms, rejilla discontinua 2 ms, 1000 clases CSS 48 ms. Solo congelan dibujos patológicos o muy densos, pero es justo lo que el módulo pretende evitar con los <use>. Entre baja y media.

**Arreglo propuesto.** Sumar al coste los vértices de los trazos y la longitud dividida por el periodo de stroke-dasharray, y el producto de reglas CSS por elementos; o dibujar en otro hilo o proceso con un tiempo máximo.

### 196. [CORREGIDO] Al editar en el panel de código, la vista visual pierde la posición y el cursor acaba al final

**Gravedad:** media · **Dónde:** `src/view/splitviewcontroller.cpp:302`

**Caso.** Documento de 200 párrafos con el cursor en el 151. Activar Vista dividida, escribir en el código y volver a la vista visual. Obtenido: el cursor está en el último párrafo y la vista al principio, así que lo siguiente que se teclea va al final del documento, fuera de la vista. Lo mismo al volver de Código fuente tras escribir algo. Esperado: seguir donde se estaba.

**Comprobación.** Visto con sonda propia (a.cpp, caso 1), documento de 200 párrafos y cursor visual en el bloque 150. Sin editar el código, el cursor y el scroll se conservan en los dos modos. Con una sola tecla en el código:
- Dividida: tras la sincronización el cursor visual pasa al bloque 199 (el último) y el scroll se queda en 2893. Al pasar el foco al visual y teclear «ZZ», el texto acaba en el último párrafo («parrafo 199ZZ»), fuera de donde se estaba.
- Código fuente: al volver, cursor en 199 y scroll 0.
Causa: commitSourceToDocument llama a m_renderBody (setMarkdown) sin guardar ni reponer el cursor. syncDocumentFromSource y flushPendingSync solo reponen el scroll; toggleSourceMode(false) y toggleSplitView(false), ni eso. syncSourceFromDocument sí preserva cursor y scroll en sentido contrario, con un comentario que declara esa intención.
MATIZ: en dividida, la vista solo salta arriba si al salir quedaba un volcado pendiente; si ya se había sincronizado, el scroll se conserva y solo se pierde el cursor. Observación relacionada: al abrir por primera vez un .md el cursor visual también queda en el último bloque (159 de 160), porque restoreCursorPosition no hace nada si no hay posición guardada. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En commitSourceToDocument, guardar el bloque y la columna del cursor y el desplazamiento del visual antes de renderizar, y reponerlos acotados después.

### 197. [CORREGIDO] El índice insertado se corta o se deshace si algún título lleva \<algo> o empieza por un número

**Gravedad:** media · **Dónde:** `src/markdown/outline.cpp:77`

**Caso.** Con los títulos '# Informe', '## 1. Introducción', '## 2. Desarrollo'..., Insertar > Índice (TOC) crea un elemento vacío y dentro una lista numerada, en vez de '- 1. Introducción'. Con '# Uso de `vector<T>` rápido' y más encabezados detrás, el índice queda en 'Uso de vector' y el resto se pierde. '## [x] y' se vuelve una casilla marcada y '## - guion' otra lista. Las plantillas Informe, Práctica y Artículo científico del programa traen títulos numerados.

**Comprobación.** Reproducido con InsertController::insertTableOfContents. Con '## 1. Introducción' y '## 2. Desarrollo' sale '- Informe\n  -\n    1.  Introducción\n    2.  Desarrollo' (elemento vacío y lista numerada dentro). Con '# Uso de `vector<T>` rápido' y '## Otro' sale '- Uso de vector\n  -', y se pierde el resto. '## [x] y' se vuelve casilla marcada y '## - guion' otra lista anidada. Con títulos corrientes ('A', 'B') va bien. Causa: mdoutline::tableOfContentsMarkdown (outline.cpp:77) concatena h.text sin escapar, e insertcontroller.cpp:340 lo pasa a fromMarkdown, que además admite HTML. Gravedad: bajo de alta a media; el índice insertado sale mal, pero a la vista, se deshace y no se pierde nada del documento.

**Arreglo propuesto.** Escapar el texto de cada encabezado (inicio de bloque, corchetes, énfasis, '<', '$', '`') y convertirlo con el pipeline de mdrender; o construir la lista directamente con QTextList e insertText.

### 198. [CORREGIDO] En la búsqueda con expresiones regulares, las letras con tilde y la ñ no cuentan como letras

**Gravedad:** media · **Dónde:** `src/markdown/find.cpp:47`

**Caso.** En 'El año pasado', con Regex y sin «Palabra completa», reemplazar todo '\bo\b' por X da 'El añX pasado'; '\w+' encuentra 4 palabras y da 'X XñX X'. '(\w+) (\w+)' sobre 'Juan Pérez' solo coge 'Juan P'. Marcando «Palabra completa» sí funciona.

**Comprobación.** Reproducido con MainWindow, un .md abierto y la barra real: en 'El año pasado', /\bo\b/ con Regex da '1 de 1' y 'Todo' deja 'El añX pasado'; /\w+/ da '1 de 4' y 'X XñX X'. Con «Palabra completa» da 3 coincidencias y 'X X X'. Causa: en find.cpp, UseUnicodePropertiesOption solo se activa con wholeWord, así que en regex \w, \b y \d son ASCII. El propio comentario ('\b sensible a acentos') muestra la intención. El resultado cambia al marcar una opción que no tiene que ver, y 'Todo' parte palabras españolas (se puede deshacer). No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Activar UseUnicodePropertiesOption siempre que useRegex o wholeWord.

### 199. [CORREGIDO] «Palabra completa» no encuentra términos como C++ o C#

**Gravedad:** media · **Dónde:** `src/markdown/find.cpp:40`

**Caso.** En 'C++ y C y C#', buscar 'C++' o 'C#' con «Palabra completa» da «Sin coincidencias». Esperado: una coincidencia.

**Comprobación.** Reproducido en la barra real, sin Regex: en 'C++ y C y C#', 'C++' y 'C#' con «Palabra completa» dan 'Sin coincidencias'; sin la opción, 'C++' da '1 de 1'. Causa: el patrón es \b(?:C\+\+)\b, y el \b final tras un signo exige que detrás haya un carácter de palabra. Por eso falla ante espacio, puntuación o fin de línea y, por el mismo patrón, casaría dentro de 'C++11' (esto último deducido, no ejecutado). Afecta a cualquier término que empiece o acabe en signo. Buscar 'C' como palabra sí encuentra las 3, incluidas las de C++ y C#, cosa normal en otros editores. No está en ERRORES-DETECTADOS.md. Entre media y baja: la opción no viene marcada.

**Arreglo propuesto.** Usar (?<!\w)(?:…)(?!\w), o poner \b solo en el extremo del término que sea carácter de palabra.

### 200. [CORREGIDO] El recuento de palabras de una selección con una tabla cuenta toda la tabla como una sola

**Gravedad:** media · **Dónde:** `src/markdown/docstats.cpp:67`

**Caso.** Documento con una tabla a/b/c/d y 'fin': la barra de estado dice 5 palabras. Con Ctrl+E de seleccionar todo dice «Selección: 2 palabras». También cambian los caracteres sin espacios y los párrafos.

**Comprobación.** Reproducido en la barra de estado: con 'inicio', una tabla a/b/c/d y 'fin' dice '6 palabras · 19 caracteres'; tras seleccionar todo, 'Selección: 2 palabras · 19 caracteres'. Seleccionando solo las cuatro celdas, 'Selección: 1 palabra'. Causa: selectedText() devuelve 'inicio\uFDD0a\uFDD0b\uFDD0c\uFDD0d\uFDD1<sep>fin', y mdstats::analyze solo normaliza U+2029; U+FDD0/U+FDD1 no son espacio y pegan las palabras. Correcciones: el usuario ve mal las palabras y, con tablas grandes, el tiempo de lectura; el total de caracteres sale igual. Los párrafos y los caracteres sin espacios no se muestran para una selección (el diálogo de estadísticas usa siempre toPlainText()), así que esa parte no es visible. U+2028 ya separa palabras (probado: 'uno\\ dos' da 2).

**Arreglo propuesto.** Convertir también U+FDD0, U+FDD1 y U+2028 en '\n' en mdstats::analyze.

### 201. [CORREGIDO] «Reemplazar todo» con miles de coincidencias deja el programa bloqueado

**Gravedad:** media · **Dónde:** `src/editor/editorstack.cpp:1091`, `src/widgets/findreplacebar.cpp:371`

**Caso.** Documento grande con muchas coincidencias, por ejemplo la letra 'a' 96 000 veces en unos 240 KB: Reemplazar todo no termina en el minuto de la sonda. Con 20 000 tarda 3,5 s en la vista visual y 2,4 s en la de código. La misma barra sobre un QTextEdit suelto tarda 25 ms con 8000 coincidencias, frente a 688 ms en la ventana.

**Comprobación.** Reproducido con sonda propia por la vía real (MainWindow, openPathInTab, barra de reemplazo, acción «Todo»), reemplazando 'a' por 'e'. Vista visual: 2000 coincidencias 31 ms, 8000 271 ms, 20 000 1875 ms. Vista de código: 20 000 1958 ms, 80 000 (275 KB) 29 232 ms con la interfaz bloqueada. Es cuadrático. Buscar y resaltar esas mismas 80 000 tarda 80 ms. CAUSA comprobada aparte con un QTextDocument puro y 20 000 reemplazos: sin cursores previos 32 ms; tras crear y destruir 20 000 QTextCursor 1805 ms; con ellos vivos 13 726 ms. Es decir, el clearHighlight() de replaceAll evita lo peor, pero el documento sigue pagando por los cursores que EditorStack::setSearchMatches (src/editor/editorstack.cpp:1078) creó, uno por coincidencia; encaja con que la tabla interna de cursores de Qt no encoja al vaciarse (esto último es deducción, no se miró dentro de Qt). CORRECCIONES: no se cuelga, termina y el resultado es correcto (0 restantes); con unos miles de coincidencias no se nota. El origen está en setSearchMatches y no en findreplacebar.cpp:371. No consta en ERRORES-DETECTADOS.md. Al guardar posiciones enteras hay que ajustarlas al editar hasta que se recuente, que es lo que hoy dan los cursores.

**Arreglo propuesto.** No crear un cursor por coincidencia en EditorStack::setSearchMatches: guardar las posiciones como enteros y crear cursores solo para las visibles.

**También visto como:** «Reemplazar todo» es cuadrático después de haber resaltado las coincidencias: 40000 cambios, 7 s.

### 202. [CORREGIDO] Al importar una página web con codificación antigua, todas las tildes salen como signos rotos

**Gravedad:** media · **Dónde:** `src/markdown/htmlimport.cpp:36`

**Caso.** Archivo > Importar > Desde HTML con una página `charset=windows-1252`, que es lo que escribe Word en «Página web». «España € año» queda como `Espa�a � a�o`, sin aviso, y se guarda así. Lo mismo con iso-8859-15, con una página Latin-1 sin charset declarado y con XHTML o capítulos de EPUB que lo declaran en `<?xml encoding="ISO-8859-1"?>`. Esperado: leerlo bien, o al menos preguntar, como hace Abrir.

**Comprobación.** Llamada directa a mdimport::decodeHtml, que es lo que usa MainWindow::importHtml (mainwindow.cpp:963) sin ninguna comprobación ni aviso posterior: con windows-1252, «España €» sale con U+FFFD en las dos posiciones; igual con iso-8859-15; con `<?xml encoding="ISO-8859-1"?>` sin meta también se pierde la ñ. Con iso-8859-1 declarado en meta la ñ va bien, pero el 0x80 (€) queda como carácter de control C1. epubimport.cpp:124 usa la misma función. El comentario de htmlimport.h reconoce la caída a UTF-8, pero no figura como limitación en CLAUDE.md ni en ERRORES-DETECTADOS.md, y contradice la regla del proyecto de no cargar con U+FFFD lo que no es UTF-8. Bajo la gravedad a media: el HTML de origen queda intacto, el documento importado es nuevo y sin guardar, y el daño se ve a simple vista.

**Arreglo propuesto.** En decodeHtml, usar mdlegacy para los nombres que Qt no conoce y tratar iso-8859-1 como windows-1252, como los navegadores. Leer también la codificación de la declaración XML. Si los bytes no son UTF-8 válido y no hay charset, probar windows-1252 o abrir LegacyEncodingDialog.

### 203. [CORREGIDO] Al importar con Pandoc desde una carpeta con espacios se pierden todas las imágenes

**Gravedad:** media · **Dónde:** `src/markdown/pandocimport.cpp:102`

**Caso.** «Mis documentos/img.html» (o .epub, .tex) con `<img src="im.png" alt="gato">`. Pandoc escribe `![gato](/.../Mis documentos/img-media/im.png)` sin `<>`, que no es una imagen en Markdown. En el editor se ve el texto y se guarda `!\[gato](/.../Mis documentos/...)`. Esperado: la imagen. Con DOCX y ODT funciona, porque Pandoc emite `<img>`.

**Comprobación.** Reproducido con mi sonda (pandocArguments + mediaDirFor + repairImages + htmlTablesToMarkdown + carga) en una carpeta 'Mis documentos'. Con img.epub Pandoc da `![gato](/.../Mis documentos/img-media/media/file0.png)` sin <>. Quedan 0 imágenes en el documento y se guarda `!\[gato](...)`. DOCX y ODT van bien porque Pandoc emite <img> e imageMarkdown pone los <>. Causa: fillEmptyAlt solo toca `![](`, y nadie envuelve los destinos con espacios que ya traen texto alternativo. CORRECCIÓN: con HTML y LaTeX solo ocurre si el directorio de trabajo del proceso es la carpeta del documento, porque importWithPandoc no llama a setWorkingDirectory ni pasa --resource-path. Lanzado desde otro sitio, Pandoc avisa 'Could not fetch resource im.png' y deja `<span class="image placeholder" ...>` como texto, TAMBIÉN en rutas sin espacios. Es un segundo fallo, más general, que hay que arreglar a la vez (setWorkingDirectory a la carpeta del archivo). Bajo la gravedad: el original no se toca, la imagen queda extraída en disco y la ruta sigue visible en el texto.

**Arreglo propuesto.** En repairImages, envolver en `<...>` cualquier destino `](mediaDir/...)` con espacios o paréntesis. Como la ruta de extracción se conoce, basta con pasarla y buscarla literalmente. Otra vía es extraer a una carpeta temporal sin espacios y sustituir la ruta.

### 204. [CORREGIDO] Al importar con Pandoc se convierten etiquetas que formaban parte de un ejemplo de código

**Gravedad:** media · **Dónde:** `src/markdown/pandocimport.cpp:84`

**Caso.** Un DOCX con un bloque de código HTML: `<img src="logo.png" width="3">` y `<table>...</table>`. Se importa como `![logo](logo.png)` y una tabla de tuberías rota (`|---|---| | x | y |` fuera del bloque). También `` `<img src="a.png">` `` en línea y los bloques vallados. Esperado: el código intacto.

**Comprobación.** Reproducido con un DOCX que lleva un bloque de código con <img> y <table>. Pandoc lo devuelve sangrado con 4 espacios. Se importa `    ![logo](logo.png)` y la tabla pasa a `    |  |  |` seguida de `|---|---|` y `| x | y |` fuera del bloque. El código en línea `<img src="a.png">` pasa a `![a](a.png)`. En un bloque vallado (probado pasando el texto directamente a las dos funciones) también se cambian <img> y `![](b.png)`. Causa: imgTagsToMarkdown y fillEmptyAlt no miran si están en código. htmlTablesToMarkdown solo salta vallas, y su trimmed() acepta líneas con 4 espacios. Contradice la intención documentada: un <table> dentro de código es texto del usuario. Media y no alta: solo afecta a documentos con ejemplos de HTML y el original queda intacto, aunque el cambio es silencioso.

**Arreglo propuesto.** Hacer los tres pasos con el reconocedor común (mdfence con indentedCode) y mdcodespan::outsideCode para el código en línea.

### 205. [CORREGIDO] Una tabla de Word con una imagen y varios párrafos en una celda se importa como HTML a la vista

**Gravedad:** media · **Dónde:** `src/markdown/pandocimport.cpp:84`

**Caso.** DOCX en una ruta con espacios o paréntesis («Mis documentos/celdas.docx») y una tabla con dos párrafos en una celda y una imagen en otra. Obtenido: el documento muestra `<table> <colgroup> <col style=...` como texto, y dentro `![rId20](</.../Mis documentos/...png>)`. Esperado: tabla de tuberías con la imagen.

**Comprobación.** Reproducido con un DOCX real que tiene una celda de varios párrafos y una imagen. En 'Mis documentos/' la tabla entera queda como HTML crudo a la vista, con `![gato](</.../Mis documentos/...png>)` dentro y 0 imágenes. El mismo documento en una carpeta sin espacios se convierte en tabla de tuberías con su imagen. Causa: importWithPandoc llama a repairImages antes que a htmlTablesToMarkdown. El `</ruta con espacios>` que mete imageMarkdown rompe el XML, parseHtmlTable devuelve false y se deja el fragmento. El título del informe exagera: hace falta que la ruta tenga espacios o paréntesis.

**Arreglo propuesto.** Convertir antes las tablas que las imágenes, y que parseHtmlTable trate `<img>` dentro de la celda con mdrender::imageMarkdown.

### 206. [CORREGIDO] Al importar tablas complejas, el texto de las celdas se toma por formato y los datos se descolocan

**Gravedad:** media · **Dónde:** `src/markdown/pandocimport.cpp:221`

**Caso.** `<td>&lt;b&gt; [x](y)</td>` da `<b> [x](y)`: un enlace y una etiqueta que no estaban. `2*x*3` pierde los asteriscos y queda en cursiva en otros lectores. `<code>a`b</code>` da `` `a`b` ``. `<td rowspan="2">Lunes</td><td>8h</td>` seguido de `<td>9h</td>` pone «9h» en la columna de los días. Un enlace con un espacio en la dirección deja de serlo. Esperado: el texto literal y cada dato en su columna.

**Comprobación.** Reproducido con un DOCX (tabla con rowspan y una celda de dos párrafos) y con un fragmento HTML. CORRECCIÓN al informe: el rowspan sí llega desde un DOCX real. Pandoc emite `<td rowspan="2">` y la fila siguiente solo con `<td>9h</td>`; se importa `| Lunes fiesta | 8h |` y `| 9h |  |`, con el 9h en la columna de los días. Texto sin escapar: `&lt;b&gt; [x](y) 2*x*3` da `<b> [x](y) 2*x*3`, es decir, etiqueta, enlace y cursiva que no estaban. `<code>p`q</code>` da `` `p`q` ``. `10<sup>6</sup>` da `106`, y <del> se pierde. Un href `a b` o `a%20b(c` deja de ser enlace (`\[e](...)`). Causa: parseHtmlTable añade r.text() tal cual, pone siempre un solo acento grave y solo trata colspan, aunque pandocimport.h cita rowspan entre los casos que cubre.

**Arreglo propuesto.** Escapar los caracteres activos en el texto de la celda, usar tantos acentos graves como haga falta en el código, escribir los destinos con la regla de mdlink y llevar una cuenta de rowspan por columna que inserte celdas vacías.

### 207. [CORREGIDO] Al importar un EPUB o una página web se pierden las imágenes sin avisar

**Gravedad:** media · **Dónde:** `src/markdown/epubimport.cpp:124`

**Caso.** Importar un libro con `<img src="../media/file0.png">`: el Markdown lleva `![Un pie](../media/file0.png)`, un archivo que solo existe dentro del ZIP. Todas las ilustraciones salen como recuadros vacíos y no hay aviso. Con HTML, `src="img/a.png"` se queda relativo en un documento sin ubicación, y tampoco se ve. Con Pandoc sí se extraen y se referencian por ruta absoluta. Los enlaces entre capítulos (`c2.xhtml#s1`) quedan rotos.

**Comprobación.** Reproducido con EPUB hechos con Pandoc: epubToMarkdown da `![gato](../media/file0.png)` y `[dos](ch002.xhtml#d)`, destinos que solo existen dentro del ZIP. La función solo lee container.xml, el OPF y los capítulos, e importEpub no avisa de nada. No está documentado como limitación ni figura en ERRORES-DETECTADOS.md. En HTML, importHtml no usa la carpeta de origen y la salida lleva `![gato](im.png)`. Esa parte es menor: el archivo existe y la imagen reaparece si el .md se guarda en la misma carpeta que el HTML. La pérdida clara es la del EPUB.

**Arreglo propuesto.** En EPUB, extraer las imágenes citadas a `<nombre>-media` con mediaDirFor, validando que la ruta no salga de esa carpeta, y reescribir los destinos resueltos respecto al capítulo; cambiar los enlaces entre capítulos por `#ancla`. En HTML, resolver los src relativos contra la carpeta del archivo.

### 208. [CORREGIDO] Las celdas copiadas de una hoja de cálculo se pegan como una foto en vez de como tabla

**Gravedad:** media · **Dónde:** `src/editor/insertcontroller.cpp:195`

**Caso.** Copiar un rango de una hoja de cálculo, que ofrece a la vez HTML, texto e imagen, y pulsar Ctrl+V. Sale el diálogo «Pegar imagen» y se inserta `![imagen pegada](imagen-….png)`: los datos no se pueden editar. Esperado: la tabla, como con cualquier otro HTML; la imagen, solo si es lo único que hay o si se pide con Insertar > Pegar imagen.

**Comprobación.** Con HTML+texto+imagen en el portapapeles (offscreen) y Ctrl+V real sobre el editor sale el diálogo «Pegar imagen» y se guarda `![imagen pegada](imagen-….png)`; con el mismo contenido sin imagen sale la tabla correcta. Que Calc ofrece las dos cosas está comprobado de verdad: por UNO en soffice headless aislado, la selección de un rango ofrece image/png, image/bmp, text/html y text/plain;utf-16. Excel no se ha podido probar. Causa: editorstack.cpp:174 llama a handlePastedImage antes que a nada, y insertcontroller.cpp (handlePastedImage) solo mira hasImage(). Atenuante: «Pegar como Markdown» (Ctrl+Alt+V) da la tabla bien, y cancelar no inserta nada. Al arreglarlo, Insertar > Pegar imagen usa la misma función y debe seguir dando la imagen.

**Arreglo propuesto.** En el manejador de pegado, si hay HTML con `<table>` (o con texto fuera de `<img>`), dar prioridad al HTML. Mantener la imagen primero cuando el HTML solo contiene un `<img>`, como al copiar una imagen del navegador.

### 209. [CORREGIDO] Insertar una imagen cuyo nombre lleva #, ? o % deja una imagen que no se ve

**Gravedad:** media · **Dónde:** `src/markdown/markdownrender.cpp:180`

**Caso.** Insertar > Imagen, elegir «foto#1.png» con el botón «...». Se escribe `![imagen](foto#1.png)`: lo que sigue al `#` se toma por un fragmento y sale el recuadro de imagen ausente. Pasa también con «q?.png» y «a%20b.png» (un nombre con ese texto literal, corriente en descargas). Tampoco se vería en GitHub.

**Comprobación.** Con la acción «Imagen...», el diálogo real y archivos PNG reales junto al .md: `foto#1.png`, `q?.png` y `a%20b.png` se escriben sin codificar y el recurso del documento no carga (tamaño 0), mientras que `bien.png` y `100%.png` se ven. Causa: mdrender::imageMarkdown (markdownrender.cpp:180) solo trata `<`, `>`, espacios y paréntesis; el destino es una URL, así que `#` abre fragmento, `?` consulta y `%20` se decodifica. El esperado es correcto: en CommonMark el destino es una URL y GitHub tampoco lo resolvería. Codificar solo cuando es una ruta local elegida en disco, no cuando se teclea una URL ni una ruta ya codificada. El efecto en la importación de Pandoc no lo he ejecutado.

**Arreglo propuesto.** Cuando el destino es una ruta local elegida en disco, codificar `%`, `#` y `?` (`%25`, `%23`, `%3F`) antes de escribirla. No hacerlo si lo tecleado es una URL.

### 210. [CORREGIDO] El segundo párrafo de una cita importada o pegada de una web sale fuera de la cita

**Gravedad:** media · **Dónde:** `src/markdown/richpaste.cpp:29`

**Caso.** `<blockquote><p>uno</p><p>dos</p></blockquote>`, importado, pegado como Markdown o con Ctrl+V, da `> uno` y luego `dos` fuera de la cita. Lo mismo con una lista dentro de la cita. Esperado: `> uno`, `>`, `> dos`.

**Comprobación.** `<blockquote><p>uno</p><p>dos</p></blockquote><p>fuera</p>` da `> uno`, `dos`, `fuera`, tanto con mdrichpaste::htmlToMarkdown como con Ctrl+V y Guardar. Con una lista dentro: `> c1`, `- x`, `c2`. Causa vista en los bloques: el lector de HTML de Qt pone BlockQuoteLevel=1 solo al primer bloque; los demás quedan con el margen izquierdo de 40 y nivel 0. Por eso en pantalla parecen seguir en la cita y al guardar salen de ella. `<blockquote>uno<br>dos</blockquote>` sale bien. Es la forma normal de una cita de varios párrafos en la web. No se pierde texto. No está en ERRORES-DETECTADOS.md. Un arreglo por margen debe distinguir el margen de la cita de otros.

**Arreglo propuesto.** Tras setHtml, extender el nivel de cita a los bloques que venían dentro del `<blockquote>` (tienen la sangría de la cita), o reescribir antes el HTML repartiendo un `<blockquote>` por párrafo.

### 211. [CORREGIDO] Copiar y pegar un trozo con un diagrama deja en el archivo una imagen que no existe

**Gravedad:** media · **Dónde:** `src/editor/focuseditor.cpp:199`

**Caso.** Ctrl+A, Ctrl+C en un documento con un diagrama dibujado y Ctrl+V en otro punto u otro documento. La imagen de la preview se pega como imagen normal y se guarda ![](diagram://<hash>), un enlace interno que no existe para nadie. También ocurre con Supr al final de la última línea del código (la imagen entra en el código) y con «Copiar como Markdown» teniendo solo la imagen seleccionada. Esperado: la preview no se copia ni entra nunca en el Markdown.

**Comprobación.** Ctrl+A, copiar y pegar al final: en disco aparece ![](diagram://54976d…). Supr al final de la última línea del código: «A -> B![](diagram://…)» dentro de la valla. Sin la herramienta es más visible: lo que se copia o se mete en el código es el aviso entero «⚠ PlantUML no está instalado…» en cursiva, que se guarda como texto del documento; quitar solo las imágenes diagram:// no cubriría ese caso. Causa: al copiar se pierden las propiedades del bloque, y createMimeDataFromSelection no quita las previews. Se baja a media: ensucia el Markdown de forma visible, pero no pierde contenido del usuario. Que el bloque de código pegado llegue como `A -> B` en línea ocurre también con la vista previa apagada y no es parte de este fallo. «Copiar como Markdown» con solo la imagen no lo ejecuté.

**Arreglo propuesto.** En createMimeDataFromSelection, quitar las previews de la selección antes de generar el HTML y el texto. Como defensa, que removePreviewBlocks elimine también cualquier QTextImageFormat cuyo nombre empiece por «diagram://».

### 212. [CORREGIDO] Cerrar la pestaña mientras se dibuja un diagrama Mermaid deja un navegador abierto en segundo plano

**Gravedad:** media · **Dónde:** `src/diagram/diagramrenderer.cpp:124`

**Caso.** Abrir un documento con diagramas Mermaid y cerrar la pestaña o el programa antes de que terminen (o que venza el tiempo límite de 60 s). mmdc recibe SIGKILL y el chrome-headless-shell que lanzó queda huérfano, con su perfil en la carpeta temporal. Se acumula uno por diagrama en curso, de unos 100 MB solo el proceso principal. Esperado: no queda ningún proceso.

**Comprobación.** Sonda propia (r.cpp) con DiagramRenderer y el mmdc real: dos diagramas Mermaid en curso, se destruye el renderer; 2 navegadores headless al destruir y siguen 2 a los 8 s. Si el dibujo termina bien quedan 0. Causa: el destructor de QProcess (y proc->kill() al vencer el plazo) manda SIGKILL a mmdc, que no puede cerrar su Chrome. Comprobado aparte que con SIGTERM a mmdc no queda ningún navegador ni perfil a los 3 s, así que terminate() con un plazo breve sirve. Se baja a media: es una fuga de procesos y memoria que exige mmdc instalado y cerrar durante los pocos segundos del dibujo; no pierde datos ni cuelga el programa. No se probó el caso del límite de 60 s, que usa el mismo kill().

**Arreglo propuesto.** Terminar con terminate() y un plazo breve antes de kill(), ya que con SIGTERM puppeteer cierra su navegador. O lanzar la herramienta en su propio grupo de procesos (QProcess::setChildProcessModifier con setsid en Unix) y matar el grupo entero, tanto en el destructor del renderer como al vencer el plazo. Darle un TMPDIR propio para borrar también el perfil.

### 213. [CORREGIDO] Abrir un documento con muchos diagramas lanza todos los dibujos a la vez y satura el equipo

**Gravedad:** media · **Dónde:** `src/diagram/diagramcontroller.cpp:154`

**Caso.** Abrir un documento con 40 diagramas Mermaid: se ejecutan 40 mmdc simultáneos, cada uno con su Node y su Chrome. Además, cada pausa al escribir lanza otro sin cancelar el anterior, ya obsoleto. En un equipo normal puede agotar la memoria. Esperado: una cola con pocos procesos a la vez.

**Comprobación.** Con 25 diagramas PlantUML distintos y una herramienta simulada de 2 s, se lanzaron los 25 procesos antes de que acabara ninguno. DiagramController::refresh llama a render() por cada región y DiagramRenderer solo evita duplicar la misma fuente (m_inFlight): no hay cola, ni tope, ni cancelación de fuentes obsoletas (esto último visto en el código). Se baja a media: el consumo es real, pero el agotamiento de memoria es una extrapolación sin comprobar y requiere un documento con muchos diagramas; el resultado final es correcto.

**Arreglo propuesto.** Cola en DiagramRenderer con un máximo de 2 o 3 procesos en curso, y descarte de las peticiones pendientes cuya fuente ya no esté en el documento.

### 214. [CORREGIDO] Abrir un documento ajeno con diagramas puede conectar a internet y leer archivos del equipo

**Gravedad:** media · **Dónde:** `src/diagram/diagramrenderer.cpp:133`

**Caso.** Abrir un .md ajeno con un bloque plantuml que lleve «!include http://servidor/x» o un mermaid con <img src='http://servidor/x'> en una etiqueta. Con la vista previa activada por defecto, la petición sale sola al abrirlo y delata al lector. «!include /ruta/archivo» mete además un archivo local en la imagen, que luego se exporta. Esperado: lo que hace la vista previa de HTML y SVG del programa, que nunca sale a la red ni lee archivos ajenos; CLAUDE.md dice que descargar diccionarios es lo único que la usa.

**Comprobación.** Comprobado a través del propio DiagramRenderer con las herramientas reales y un servidor en 127.0.0.1: «!include http://…» de PlantUML hace GET /plant (dos veces) y un <img src> en una etiqueta Mermaid hace GET /mer (dos veces). «!include» de un archivo local genera la imagen con su contenido. refresh() se dispara al abrir y la vista previa está activa por defecto. Contradice la intención documentada (la vista previa de HTML y SVG no sale a la red; descargar diccionarios es «el único sitio del programa que usa la red»). Exige tener la herramienta instalada. CORRECCIÓN al arreglo propuesto: PLANTUML_SECURITY_PROFILE=SANDBOX NO tiene efecto con el plantuml instalado aquí (1.2020.02, el que hay en este Debian): con la variable puesta el archivo local se siguió incluyendo. Hace falta otra defensa para versiones antiguas, por ejemplo rechazar en la fuente las directivas de inclusión (!include y variantes, !import) antes de lanzarlo. No probé la opción de Chrome propuesta para Mermaid.

**Arreglo propuesto.** PlantUML: lanzarlo con PLANTUML_SECURITY_PROFILE=SANDBOX en el entorno del QProcess (o INTERNET/ALLOWLIST vacío si la versión no lo admite). Mermaid: pasar un -p con argumentos de Chrome que bloqueen la red (por ejemplo --host-resolver-rules="MAP * ~NOTFOUND").

### 215. [CORREGIDO] El primer Ctrl+Z tras editar un diagrama no deshace nada

**Gravedad:** media · **Dónde:** `src/diagram/diagramcontroller.cpp:228`

**Caso.** Escribir «abc» en la última línea de un diagrama, esperar a que se redibuje y pulsar Ctrl+Z: el texto sigue igual y hace falta un segundo Ctrl+Z. Con un bloque cpp basta uno. Es lo que ERRORES-DETECTADOS.md:255 da por [CORREGIDO] («ahora va en el mismo paso que lo último que se escribió»).

**Comprobación.** Teclear «abc» al final del código, esperar el redibujado y Ctrl+Z: con plantuml el código sigue en «A -> Babc» y hace falta un segundo Ctrl+Z; con cpp, o con plantuml y la vista previa apagada, basta uno. Es decir, lo marcado [CORREGIDO] en ERRORES-DETECTADOS.md:255 sigue ocurriendo al teclear letras sueltas. La prueba undoWithDiagrams no lo ve porque inserta «C -> D\n» en una sola operación con salto de línea. La causa que da el informe (joinPreviousEditBlock no se une a una inserción que no formaba bloque de edición) es coherente con lo observado, aunque no la verifiqué dentro de Qt. No se pierde nada: el segundo Ctrl+Z sí deshace; el efecto está entre media y baja.

**Arreglo propuesto.** No depender de joinPreviousEditBlock con órdenes sueltas: o sacar la preview del historial (dibujarla como adorno de la maqueta en lugar de como bloque), o detectar en el Ctrl+Z del editor que el paso solo tocó previews y deshacer también el siguiente. Ampliar undoWithDiagrams con texto tecleado sin salto de línea.

### 216. [CORREGIDO] La imagen de un diagrama reaparece aunque se haya desactivado la previsualización

**Gravedad:** media · **Dónde:** `src/diagram/diagramcontroller.cpp:237`

**Caso.** Desactivar Ver → Previsualizar diagramas mientras un dibujo está en curso (mmdc tarda segundos): al terminar, la imagen se inserta igualmente y ya no se quita. Lo mismo si después de desactivarlo se pulsa Ctrl+Z: el historial repone la imagen, se gasta ese Ctrl+Z y la imagen se queda. Esperado: sin vistas previas mientras esté apagado.

**Comprobación.** Reproducido con MainWindow, la acción real del menú «Previsualizar diagramas» y el plantuml real. (a) Teclear en el código, esperar a que el dibujo esté en curso y desactivar: previews=0 al apagar, previews=1 a los 4 s, con el ajuste guardado en falso. (b) Escribir «abc» en el último párrafo, dejar que refresque, desactivar y pulsar Ctrl+Z: previews pasa de 0 a 1, «finabc» no se deshace y la imagen sigue ahí 1 s después; hace falta un segundo Ctrl+Z para deshacer el texto, y la imagen se queda. Causa: onRendered (diagramcontroller.cpp:237) no mira m_enabled; setEnabled(false) no cancela los procesos en curso; removeOrphanPreviews pasa por editPreviews, que une el borrado al último paso del usuario, y con la previsualización apagada scheduleRefresh sale sin limpiar. Corrección al informe: lo de onFailed es solo un aviso de más en la barra de estado. No afecta al archivo guardado. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Salir de onRendered y onFailed si !m_enabled. Con la preview apagada, que un cambio del documento retire las que hayan vuelto por el historial, o vaciar de ellas el historial al apagar.

### 217. [CORREGIDO] Dos citas seguidas con un diagrama cada una se dibujan como uno solo

**Gravedad:** media · **Dónde:** `src/diagram/diagramcontroller.cpp:116`

**Caso.** Dos citas separadas por una línea en blanco, cada una con solo un bloque ```mermaid. Solo hay una vista previa, bajo la segunda, y su fuente son los dos diagramas pegados («graph TD … graph TD …»), que Mermaid rechaza o dibuja mal. Esperado: dos regiones y dos imágenes.

**Comprobación.** Reproducido: «> ```mermaid / graph TD / A-->B / ```», línea en blanco y otra cita igual con C-->D dan una sola región con fuente «graph TD\nA-->B\ngraph TD\nC-->D» y una sola preview; las cuatro líneas de código llevan el mismo FenceIdProperty. En CommonMark son dos citas con un bloque cada una. Controles que sí dan dos regiones: dos vallas dentro de la misma cita, dos vallas sin cita, en elementos de lista, y dos citas con texto delante de la valla. Causa: la carga no da identificadores distintos a dos vallas que están en citas distintas, y sameFence (codeblock.cpp) compara id, nivel de cita y lenguaje, pero no a qué cita pertenece el bloque. El arreglo va en codeblock, no en diagramcontroller.cpp:116. Al guardar, el Markdown sale idéntico: solo falla la vista previa. Es un caso poco habitual, en el límite entre media y baja.

**Arreglo propuesto.** Que la carga dé identificadores de valla distintos cuando los dos bloques están en citas distintas, o que sameFence compare también el número de cita de mdquote.

### 218. [CORREGIDO] El aviso de que falta el diccionario se repite en cada pestaña

**Gravedad:** media · **Dónde:** `src/spell/spellcontroller.cpp:170`

**Caso.** Arrancar con una sesión de 4 documentos en un idioma sin diccionario: aparecen 4 ventanas idénticas a la vez. El comentario y CLAUDE.md dicen «una vez por idioma y sesión». Además, «No volver a avisar» no cierra las que ya están abiertas, y si se descarga desde una, las otras pestañas siguen sin corrector.

**Comprobación.** Reproducido por la vía de arranque: AppSettings::openFiles con 4 documentos «lang: fr» y MainWindow::startSession dan 4 pestañas y 4 QMessageBox idénticos visibles a la vez. Marcar «No volver a avisar» y cerrar uno deja los otros 3 abiertos. Causa: m_warnedLanguages es miembro de SpellController, uno por pestaña, así que la comprobación no vale entre pestañas; contradice el comentario de applyLanguage («Solo una vez por idioma y sesión: al abrir varios documentos en el mismo idioma sería insufrible») y CLAUDE.md. Leído en el código, no ejecutado: tras descargar solo se llama a applyLanguage() del controlador que descargó, así que las demás pestañas siguen sin corrector hasta reabrir el documento.

**Arreglo propuesto.** Hacer m_warnedLanguages común a todos los controladores (estático o de la ventana) y, al terminar una descarga, llamar a applyLanguage() en todas las pestañas.

### 219. [CORREGIDO] Al descargar el diccionario británico o el portugués de Portugal se instala el americano o el brasileño

**Gravedad:** media · **Dónde:** `src/spell/dictionaryinstaller.cpp:33`

**Caso.** Usuario con sistema en en_GB (o documento «lang: en-GB») sin diccionario: el botón baja en_US y lo guarda como en_GB.aff/.dic. Desde entonces «colour» sale como falta y «color» como correcto, y al estar en la carpeta del usuario, que va primero, tapa al en_GB del sistema aunque se instale después. Con pt_PT baja pt_BR. Esperado: el diccionario pedido, o guardarlo con su nombre real.

**Comprobación.** Reproducido con DictionaryInstaller y la red sustituida por archivos locales: en_GB pide en/en_US.aff y .dic y guarda en_GB.aff/.dic; pt_PT pide pt_BR y guarda pt_PT; de_AT pide de_DE_frami y guarda de_AT. Después, con en-GB, «colour» es falta y «color» es correcta. Causa: targetName conserva la región pedida, mientras que mdspell::dictionaryUrls cae a la variante base cuando no conoce la región. userDictionaryDir() va la primera en searchPaths y availableDictionaries se queda con el primero, así que el falso en_GB tapa al del sistema aunque se instale después. Matices: el botón solo aparece si no hay ningún diccionario de ese idioma (con en_US instalado, pickDictionary ya lo usa para en_GB sin avisar), y usar la variante disponible como respaldo es la conducta normal del programa; lo incorrecto es guardarla con otro nombre, sin decirlo y de forma permanente. Con de_AT el efecto es menor. No está en ERRORES-DETECTADOS.md. No he comprobado, por no usar la red, si LibreOffice tiene en_GB y pt_PT en su repositorio.

**Arreglo propuesto.** Derivar el nombre de destino de la misma clave que eligió la URL (en_US, pt_BR): pickDictionary ya cae a la variante disponible. Y añadir en_GB, pt_PT, de_AT, etc. a la tabla de rutas si existen en el repositorio de LibreOffice.

### 220. [CORREGIDO] Una descarga de diccionario que falla deja uno roto que se usa después

**Gravedad:** media · **Dónde:** `src/spell/dictionaryinstaller.cpp:88`

**Caso.** Disco lleno al instalar un diccionario: se avisa del fallo, pero queda el .aff con un .dic vacío o a medias en la carpeta del usuario, que tiene prioridad sobre la del sistema. Al reabrir el documento el motor lo da por bueno y subraya todas las palabras, sin aviso de diccionario ausente. Esperado: no dejar nada a medias.

**Comprobación.** Reproducido con sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-corrector-diagramas-2/a.cpp): DictionaryInstaller real, respuestas desde los archivos de /usr/share/hunspell y escritura cortada con RLIMIT_FSIZE, que como un disco que se llena da una escritura parcial y luego error. Es PEOR de lo que dice el informe: con límite de 100000 bytes quedan es_ES.aff(100000) y es_ES.dic(100000, de 740869) y se emite finished(true), o sea «Diccionario instalado». Después setLanguage da true y casa, perro, zapato y ventana salen incorrectas. Causa: install() solo mira write() < 0, y en una escritura parcial write() devuelve los bytes escritos, no -1; tampoco se comprueban close()/flush() ni el tamaño escrito. El caso de /dev/full del informe (fallo avisado, pero quedan los archivos) sale del mismo código: no se borra nada al fallar. Contradice dictionaryinstaller.h («no queda un diccionario a medias que el motor intentaría cargar»). Consecuencia duradera: availableDictionaries() da por bueno el par, así que ya no sale el aviso ni el botón de descarga, y al ir la carpeta del usuario primero tapa el del sistema con el mismo nombre si se instala después. Se arregla solo borrando a mano los archivos. Matiz: el botón solo aparece si no hay ningún diccionario del idioma, así que al principio no tapa uno del sistema. Subo a media por el éxito falso y la persistencia, aunque el disco lleno sea raro. Arreglo: QSaveFile en los dos, comprobar write()==size y commit(), y borrar el primero si falla el segundo.

**Arreglo propuesto.** Escribir ambos con QSaveFile y hacer commit() de los dos solo si todo fue bien, comprobando su resultado; si falla el segundo, borrar el primero.

### 221. [CORREGIDO] Los textos con las tildes separadas de la letra salen subrayados casi enteros como faltas

**Gravedad:** media · **Dónde:** `src/spell/spellscan.cpp:49`

**Caso.** Documento cuyo texto usa acentos descompuestos (nombres de archivo y PDF de macOS, algunos conversores): «canción» se parte en «cancio» + «n» y se marca como falta. Lo mismo con guiones opcionales (U+00AD), habituales al pegar de una web o un PDF: «coo­perar» → «coo» + «perar». Las sugerencias reemplazan solo el trozo y estropean la palabra. Esperado: una sola palabra y correcta.

**Comprobación.** Reproducido abriendo un .md en MainWindow con lang: es_ES. La misma frase «La canción sonó en el jardín español.» en NFC no tiene subrayados; en NFD marca [cancio][n][sono][jardi][n][espan][ol]. «coo<U+00AD>perar» marca [coo][perar], y «cooperar» no. El menú ofrece «rancio», «calcio»… para «cancio», y sustituye solo ese trozo. Causa: isWordChar (spellscan.cpp) solo admite isLetterOrNumber y apóstrofos; las marcas combinantes (Mn/Mc) y U+00AD separan. No basta con tokenizar bien: el motor da NFC=1, NFD=0 y 0 para la palabra con U+00AD, así que hay que normalizar a NFC y quitar los invisibles antes de encode() en isCorrect y suggestions. En Unicode ambas formas son equivalentes, y nada en CLAUDE.md ni en ERRORES-DETECTADOS.md lo da por limitación. La entrada es poco habitual (texto venido de macOS, PDF o webs), pero el resultado es visible en casi todo el documento.

**Arreglo propuesto.** Aceptar en isWordChar las marcas combinantes, U+00AD y U+200C/U+200D cuando siguen a una letra; y en isCorrect/suggestions quitar los formatos invisibles y normalizar a NFC antes de codificar.

### 222. [CORREGIDO] En algunos escritorios Linux, Ctrl+H y Ctrl+Y no hacen nada aunque el manual los anuncia

**Gravedad:** media · **Dónde:** `src/app/mainwindowmenus.cpp:420`

**Caso.** En un escritorio Linux sin tema GNOME ni KDE, el usuario pulsa Ctrl+H, como dicen el manual (F1) y su tabla en los diez idiomas. No pasa nada: la acción «Reemplazar...» no tiene atajo. En KDE el atajo es Ctrl+R, y en macOS no hay ninguno. Con Ctrl+Y (rehacer) no ocurre nada en ningún Linux ni en macOS: el atajo asignado es Ctrl+Mayús+Z, que el manual no menciona. Se espera que funcionen los atajos documentados.

**Comprobación.** Sonda propia (work/ver-i18n-empaquetado-0/k.cpp): MainWindow real, teclas inyectadas por QWindowSystemInterface con mapas de xkbcommon y cada esquema de teclado de Qt. Ctrl+H no dispara nada y la barra no se abre con los esquemas X11 y KDE; sí con GNOME y Windows. Ctrl+Y no rehace en X11, KDE ni GNOME (el texto sigue vacío); Ctrl+Shift+Z sí rehace. En el esquema de Windows funcionan ambos, por eso las pruebas en offscreen no lo ven. Causa: QKeySequence::Replace está vacío en X11 y es Ctrl+R en KDE; QKeySequence::Redo es solo Ctrl+Shift+Z fuera de Windows. El manual anuncia Ctrl+H y Ctrl+Y en los diez idiomas, y el README anuncia Ctrl+H. No está en ERRORES-DETECTADOS.md. Matiz: en GNOME solo falla Ctrl+Y. La parte de macOS no la he probado.

**Arreglo propuesto.** Poner los atajos a mano: replaceAction->setShortcut(Qt::CTRL|Qt::Key_H) y redoAction->setShortcuts({Ctrl+Shift+Z, Ctrl+Y}). Revisar también Quit, que en Windows queda sin atajo. Añadir a tst_shortcuts una comprobación con los esquemas X11, KDE y Mac.

### 223. [CORREGIDO] El atajo de superíndice no funciona en los teclados habituales

**Gravedad:** media · **Dónde:** `src/app/mainwindowmenus.cpp:558`

**Caso.** Seleccionar texto y pulsar Ctrl+Mayús++, como dice el manual. Con teclado de EE. UU. o francés, la tecla coincide a la vez con Ctrl+Shift+= (Superíndice) y con Ctrl++ (Aumentar letra); Qt lo declara ambiguo y no hace ni una cosa ni la otra, así que tampoco amplía. Con teclado español o alemán, Ctrl+Mayús++ no dispara nada, y Ctrl+Mayús+0 (donde está el «=») amplía la letra en vez de poner superíndice.

**Comprobación.** Misma sonda propia, con pulsaciones por la vía de eventos de la ventana. Teclado de EE. UU., Ctrl+Mayús+tecla «=/+»: «Ambiguous shortcut overload: Ctrl++» y ninguna acción, en los cuatro esquemas probados (también el de Windows). Teclado español: Ctrl+Mayús+tecla «+» no hace nada y Ctrl+Mayús+0 dispara «Aumentar letra». El «+» del teclado numérico con Ctrl+Mayús tampoco sirve. Subíndice sí funciona en ambos. Causa: superAction usa Ctrl+Shift+Key_Equal, y las combinaciones posibles de esa tecla incluyen Ctrl++ y Ctrl+=, que son de zoomInAction (mainwindowmenus.cpp:946). Alemán y francés no los he ejecutado. La orden sigue disponible desde el menú Formato.

**Arreglo propuesto.** Elegir para Superíndice una combinación que no comparta tecla con el zoom, por ejemplo Ctrl+Shift+. o una con letra, y cambiarla en los diez manuales. Añadir «Ctrl+Shift++» como alternativa solo arreglaría el teclado español y el alemán.

### 224. [CORREGIDO] En rumano y portugués de Portugal, los botones de los diálogos salen en inglés

**Gravedad:** media · **Dónde:** `src/app/main.cpp:110`

**Caso.** Con la interfaz en rumano, cerrar un documento con cambios. La pregunta sale en rumano, pero los botones son «Save», «Cancel» y «Discard». Lo mismo ocurre en los diálogos de enlace, fórmula, snippets y preferencias («OK», «Cancel», «Close»). Con el sistema en pt_PT y el idioma en automático pasa igual, aunque la interfaz esté en portugués.

**Comprobación.** Sonda propia con la misma llamada que main.cpp:110. ro: load=0 y botones Save/Cancel/Discard. pt_PT: load=0, igual. pt y pt_BR: cargan qtbase_pt_BR y salen Salvar/Cancelar/Descartar. El Qt 6.8.2 instalado no trae qtbase_ro ni qtbase_pt ni qtbase_pt_PT. El rumano falla siempre; el portugués solo con el idioma en automático y el sistema en pt_PT, porque elegir «pt» en el menú funciona. Afecta a los botones estándar, no a los que el programa crea con tr().

**Arreglo propuesto.** Traducir en los .ts propios los textos de QPlatformTheme (Save, Discard, Cancel, OK, Close, Yes, No) para los idiomas sin traducción de Qt, o poner el texto de los botones con tr(). Para cualquier portugués, usar qtbase_pt_BR si falta el de la región.

### 225. [CORREGIDO] En Windows y macOS, los botones de los diálogos salen en inglés en todos los idiomas

**Gravedad:** media · **Dónde:** `src/app/main.cpp:110`

**Caso.** Descargar el ZIP de Windows o el DMG, con la interfaz en español o alemán, y cerrar un documento con cambios. Los botones serían «Save», «Discard» y «Cancel» en vez de traducidos.

**Comprobación.** No se puede ejecutar aquí (no hay windeployqt ni macdeployqt). El código cuadra: main.cpp:110 solo busca «qtbase_*» en TranslationsPath, y release.yml llama a windeployqt sin opciones de traducción y a macdeployqt sin copiar ningún .qm. Por conocimiento de las herramientas, windeployqt funde los catálogos en translations/qt_<idioma>.qm y macdeployqt no despliega traducciones; con eso load() falla y los botones quedan en inglés (la consecuencia de load=0 sí la he visto, en ro y pt_PT). Falta comprobar el contenido de un ZIP o DMG publicado. Nada en el paso de humo lo detectaría.

**Arreglo propuesto.** Empotrar en :/i18n los qtbase_*.qm de los idiomas admitidos (copiándolos en CMake) y cargarlos de ahí. Como mínimo, probar también «qt_» y copiar los .qm en el job de macOS. Comprobarlo en el paso de humo.

### 226. [CORREGIDO] En italiano y neerlandés, el botón que borra los borradores dice «Ignorar»

**Gravedad:** media · **Dónde:** `translations/md-editor_it.ts:2541`

**Caso.** El programa se cierra mal con cambios sin guardar. Al arrancar en italiano pregunta «Vuoi recuperarli?» con los botones «Recupera» e «Ignora» (en neerlandés, «Herstellen» y «Negeren»). El usuario pulsa «Ignora» creyendo que lo deja para más tarde, y los borradores se borran sin remedio. El original dice «Descartar», y los demás idiomas usan un término equivalente a descartar o abandonar.

**Comprobación.** Comprobado por lectura, sin ejecutar el diálogo; el código no deja duda. «Descartar» es «Ignora» en md-editor_it.ts y «Negeren» en md-editor_nl.ts; los otros idiomas comprobados usan Discard, Verwerfen, Abandonner, Odrzuć, Renunță y Descartar. En mainwindowsession.cpp, el bucle que llama a RecoveryManager::removeDraft recorre todos los borradores tras el diálogo, sea cual sea el botón, y no se vuelve a preguntar. El catálogo de Qt para el mismo concepto da «Scarta» y «Verwerpen» (visto en mi sonda). Quien pulse «Ignora» pensando en aplazar pierde los borradores. Media: exige un cierre anómalo, uno de esos dos idiomas y esa interpretación.

**Arreglo propuesto.** Traducir como «Scarta» en italiano y «Verwerpen» en neerlandés.

### 227. [CORREGIDO] Abrir o guardar un párrafo larguísimo con mucho formato tarda varios segundos

**Gravedad:** media · **Dónde:** `src/markdown/rawhtml.cpp:366`

**Caso.** Un .md con 4000 líneas seguidas sin línea en blanco (un registro pegado, para Markdown un solo párrafo) con <x>, *ok* o algo parecido en cada una, 263 KB. Cada serialización tarda 5,2 s; con 8000 líneas, 21 s. Como se serializa al guardar, al autoguardar, al cambiar de vista y hoy además en cada tecla, el documento no se puede usar. Esperado: escala lineal; toMarkdown de Qt solo tarda 0,4 s de esos 5,2.

**Comprobación.** Sonda propia (-O2), un párrafo con `*ok* <x>` en cada línea: documentMarkdown 1000 líneas/48K = 223 ms, 2000/99K = 941, 4000/200K = 4000; toMarkdown de Qt sobre el mismo documento, 4-14 ms. replaceTags solo: 167 ms con 1000 líneas y 746 con 2000, o sea la mayor parte; isPlain (rawhtml.cpp:279) recorre desde el principio todos los fragmentos del bloque por cada etiqueta. Otras pasadas, también cuadráticas: super/subíndices 1000 = 371 ms, 2000 = 1457; enlaces 113 y 435; saltos forzados 1000/2000/4000 líneas = 95, 369 y 1470; barras de escape al ABRIR 275 y 1046 (al guardar, 25 y 61). Abrir el registro de 200K en la ventana real tardó 57,6 s, por sumarse a las 14 serializaciones del index 0. Correcciones: un párrafo larguísimo SIN formato (el registro corriente, sin <x> ni *ok*) también es cuadrático, pero dentro de Qt: 197K = 3594 ms, de los que 3347 son de toMarkdown; arreglar estas pasadas no lo mejora. Y no todas las pasadas afectan a guardar: mdescape::render solo a la carga. Requiere miles de trozos con formato en un mismo párrafo, poco habitual: media.

**Arreglo propuesto.** En isPlain, avanzar un único iterador de fragmentos a la vez que las coincidencias. Envolver en beginEditBlock/endEditBlock los bucles de mdsupsub, mdlink::apply y mdhardbreak::replaceWithSentinels: dentro de uno Qt no calcula la x del cursor. En mdescape::render, recoger primero todas las marcas del bloque y aplicarlas de atrás hacia delante.

### 228. [CORREGIDO] La segunda línea de un párrafo muy sangrada que empieza por > o ``` se convierte en código

**Gravedad:** media · **Dónde:** `src/markdown/codeblock.cpp:177`

**Caso.** `- p` y debajo `      > q` se guarda como `- p`, línea en blanco y un bloque de código con `> q`. Con `- p.tex` y, seis espacios más adentro, una valla con código y detrás otro párrafo, la valla y ese párrafo entero («However…») quedan dentro del código, con sus ``` a la vista. Esperado: la continuación del párrafo, como la leen GitHub y pandoc.

**Comprobación.** Reproducido: «- p⏎      > q» se guarda como «- p» más un bloque de código con «> q». La causa se ve en la salida de mdrender::protect: «- p⏎⏎      > q». mdcodeblock::protect añade la línea en blanco (variables `code` y `quote`, codeblock.cpp hacia 171-180) sin mirar que la sangría supera en más de tres la del contenido. Qt puro, sin esa línea, lo lee bien como continuación («- p > q»), así que el defecto es del programa. También ocurre FUERA de listas: «texto⏎    > q» pasa a «texto⏎⏎    > q», que es código. Con la valla a 8 espacios, las ``` quedan dentro del código. Matiz: el párrafo siguiente («However…») solo queda dentro si va seguido y con la misma sangría; con una línea en blanco y sangría normal se conserva como párrafo. En CommonMark una línea muy sangrada no interrumpe un párrafo, así que el esperado es correcto. Rebajo la gravedad: no se pierde texto y la entrada es poco habitual.

**Arreglo propuesto.** No poner la línea en blanco, ni tomarlo por valla o cita, si la sangría supera en más de tres la del contenido del elemento y la línea anterior es texto del mismo párrafo.

### 229. [CORREGIDO] En algunos bloques de código, el tabulador se cambia por cuatro espacios al guardar

**Gravedad:** media · **Dónde:** `src/markdown/codeblock.cpp:162`

**Caso.** 1) Bloque dentro de una lista sangrada con tabuladores: `<TAB>```json`, `<TAB>"x": [`, `<TAB><TAB>"v"`, `<TAB>]`: el tabulador interior de `"v"` se guarda como cuatro espacios. 2) En cualquier bloque, una línea `<TAB>> f` (redirección en un script o un Makefile): se guarda como `    > f`. Esperado: el tabulador, como en el resto de casos.

**Comprobación.** Reproducidos los dos casos. 1) Valla sangrada con un tabulador en una lista: «<TAB><TAB>"v"» se guarda con cuatro espacios en vez del tabulador interior. El bucle solo descuenta espacios (`line.at(from) == ' '`), así que `from` no llega a `quoted + indent` y no se llama a protectTabs. 2) Bloque ```sh sin sangrar con «<TAB>> f»: se guarda «    > f». quotePrefixLen toma el tabulador y el `>` del código por prefijo de cita, y protectTabs empieza detrás del tabulador. El control (un Makefile normal en una valla) conserva el tabulador. ERRORES-DETECTADOS.md da este error por [CORREGIDO], y en estos dos casos sigue ocurriendo.

**Arreglo propuesto.** Descontar también el tabulador de la sangría de la valla, y dentro de un bloque usar el prefijo de cita de la línea que lo abrió, no el de cada línea.

### 230. [CORREGIDO] Algunos signos escritos con su nombre en HTML se ven y se guardan como texto

**Gravedad:** media · **Dónde:** `src/markdown/rawhtml.cpp:207`

**Caso.** `&langle;x&rangle; &check; &star; &Rarr;` se ve tal cual en el editor y se guarda como `\&langle;x\&rangle; \&check; \&star; \&Rarr;`: en GitHub pasa de ⟨x⟩ ✓ ☆ ↠ a leerse «&langle;x&rangle;…». Esperado: el carácter, o la entidad sin la barra.

**Comprobación.** Reproducido. `&langle;x&rangle; &check; &star; &Rarr;` queda como texto literal en el documento y se guarda como `\&langle;x\&rangle; \&check; \&star; \&Rarr;`; pandoc y markdown-it leen el original como ⟨x⟩ ✓ ☆ ↠. Con &hellip;, &rarr; y &mdash; va bien, porque Qt las conoce. Con la barra añadida, el archivo guardado deja de mostrar el carácter en cualquier otro programa: cambia el contenido. Causa: Qt no conoce todas las entidades de HTML5, la tabla de withKnownEntities solo cubre signos ASCII, y alwaysRe (literalescapes.cpp:69-70) escapa todo `&…;` que quede. Matiz: `&foo;` (inexistente) también gana barra, pero ahí es inocuo. No está en ERRORES-DETECTADOS.md. Afecta a entidades poco frecuentes.

**Arreglo propuesto.** Completar la tabla con las entidades de HTML5 que Qt no descifra, o al menos no escapar al guardar una que venía sin barra en el archivo.

### 231. [CORREGIDO] Las direcciones sueltas con ;, [ o & se cortan o ganan una barra al guardar

**Gravedad:** media · **Dónde:** `src/markdown/literalescapes.cpp:70`

**Caso.** `https://g.org/?p=s.git;a=summary` se guarda como `<https://g.org/?p=s.git>;a=summary`: el enlace lleva a otra página. `https://github.com/[owner]/[repo]/issues` → `https://github.com/\[owner]/\[repo]/issues`, y `https://e.com/x?toc=./ref/toc.json&view=1` → `…toc.json\&view=1`: en una dirección suelta la barra no es un escape y pasa a formar parte de ella. Esperado: la dirección sin cambios.

**Comprobación.** Reproducido. `https://g.org/?p=s.git;a=summary` -> `<https://g.org/?p=s.git>;a=summary`; `https://e.com/x?a=1&b=2;c=3` -> `[https://e.com/x?a=1\&b=2](https://e.com/x?a=1&b=2);c=3`; `https://github.com/[owner]/[repo]/issues` -> gana `\[`; `https://e.com/x?toc=./ref/toc.json&view=1` -> `…json\&view=1`. pandoc -f gfm lee las cuatro originales como enlace entero, y en lo guardado la barra entra en el href, así que el enlace queda roto en GitHub. Matiz: el caso sencillo `?a=1&b=2` conserva el destino. En pantalla el enlace también sale cortado o no es enlace. Lo [PENDIENTE] («una dirección suelta se guarda entre `<>`, se ve igual en GitHub») es otra cosa: aquí cambia el destino. Causa: el reconocedor de Qt/md4c acepta menos caracteres que GFM y literalescapes escapa el resto como texto corriente. En el caso de los corchetes, el primer guardado puede escapar solo el primero.

**Arreglo propuesto.** Reconocer al cargar las direcciones sueltas con las reglas de GFM y pasarlas a Qt entre `<>`, o al menos no escapar nada dentro de ellas al guardar.

### 232. [CORREGIDO] Pulsar Mayús+Intro en el código de una cita o lista lo parte o deja un carácter invisible en el archivo

**Gravedad:** media · **Dónde:** `src/markdown/codeblock.cpp:271`

**Caso.** `> ```c\n> cod\n> dos\n> ```\n\nfin`. Cursor tras «cod», Mayús+Intro, «xyz», guardar. Se escribe `> cod\nxyz\n> dos`, con la línea nueva sin `>`. Al reabrir, el código termina en «cod», «xyz» es un párrafo suelto y «dos» un párrafo de la cita. Se esperaba `> xyz` dentro de la valla. En un bloque de código dentro de una lista, lo guardado es `cod<U+2028>xyz` en una sola línea: en cualquier otro programa las dos líneas de código son una.

**Comprobación.** Con Mayús+Intro tras «cod» y «xyz» en `> ```c`, el archivo queda `> cod\nxyz\n> dos`. Al reabrir, el código es solo «cod», «xyz» es un párrafo suelto y «dos» un párrafo de la cita; el segundo guardado lo fija. En un bloque de código dentro de una lista se escribe `cod<U+2028>xyz` en una sola línea; también en una lista dentro de una cita. Al reabrir en este editor se ve igual, pero para cualquier otro programa es una sola línea de código. En un bloque suelto se guarda bien. Causa: el U+2028 se queda en el bloque de código; mdhardbreak salta el código y el escritor lo parte sin poner prefijo. El programa ya trata ese caso en documentos literales (mainwindowinput.cpp:485), pero no en el WYSIWYG. Gravedad: media, porque es un gesto poco habitual dentro de código, no se pierde texto y en el bloque normal funciona.

**Arreglo propuesto.** En los bloques de código, que Mayús+Intro inserte un bloque normal. Al serializar, partir en el clon cada bloque de código por sus U+2028, copiando su formato de bloque.

### 233. [CORREGIDO] Un encabezado aplicado al segundo párrafo de un elemento de lista se guarda como texto con almohadillas

**Gravedad:** media · **Dónde:** `src/markdown/nestedheadings.cpp:178`

**Caso.** `- uno\n\n  segundo\n\n- dos`. Cursor en «segundo» y aplicar Encabezado 2. En pantalla es un título; se guarda `  ##segundo` sin espacio tras las almohadillas. Al reabrir se lee «##segundo» como texto, y el siguiente guardado escribe `\##segundo`. Se esperaba `  ## segundo` leído como título.

**Comprobación.** applyHeading(2) sobre «segundo» en `- uno\n\n  segundo\n\n- dos` se ve como título (H2, indent 1). Se guarda `  ##segundo ` sin espacio tras las almohadillas y con uno al final. Al reabrir es el texto «##segundo», y el siguiente guardado escribe `\\##segundo`. CommonMark exige el espacio, así que el archivo está mal escrito. Causa: mdnestedheading::replaceWithSentinels solo cubre los encabezados con nivel de cita, y el de un párrafo con sangría queda en manos del escritor de Qt. Es distinto de lo que pasa con un archivo que ya trae `  ## segundo`: ese se lee como título de indent 0 y al guardar sale de la lista (`## segundo`), sin ensuciar el texto; conviene corregir también esa lectura, o el título guardado bien saldría luego de la lista. Gravedad media correcta: resultado incorrecto visible, y se deshace a mano.

**Arreglo propuesto.** Incluir en replaceWithSentinels los encabezados con sangría que no son un elemento (indent mayor que 0), y corregir su lectura en protect.

### 234. [CORREGIDO] Un encabezado con casilla de tarea se guarda con las almohadillas como texto

**Gravedad:** media · **Dónde:** `src/editor/formatcontroller.cpp:205`, `src/editor/formatcontroller.cpp:207`

**Caso.** Pulsar «Lista de tareas» en un título `## Dos`, o aplicar Encabezado 2 a una tarea `- [x] dos`. En pantalla se ve un título con casilla. Se guarda `- [ ] ## Dos`; al reabrir, el elemento dice «## Dos» y el siguiente guardado escribe `- [ ] \## Dos`. Se esperaba que la orden no combinara las dos cosas, o que quedara el texto sin las almohadillas.

**Comprobación.** Reproducido en MainWindow con archivo real, la acción «Lista de tareas» y FormatController::applyHeading(2), guardando con la acción Guardar. `## Dos` + Lista de tareas: en pantalla, encabezado 2 con casilla y en negrita; se guarda `- [ ] ## Dos`; al reabrir el texto es «## Dos» sin encabezado, y el segundo guardado (tras otra edición) da `- [ ] \## Dos`. Encabezado 2 sobre `- [x] dos` da `- [x] ## dos`, con el mismo final. La lectura al reabrir es la correcta en GFM: tras la casilla solo hay un párrafo, así que `##` es texto. Markdown no puede expresar la combinación y el programa deja crearla. Causa: toggleTaskItem (formatcontroller.cpp:190-206) no quita headingLevel, y setHeadingLevel no quita el marcador. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En toggleTaskItem, quitar el nivel de encabezado (y su formato de carácter) al poner la casilla; en setHeadingLevel, quitar la casilla.

**También visto como:** El botón «Lista de tareas» sobre un encabezado guarda `- [ ] # Título`, y al reabrir deja de ser encabezado y se ve la almohadilla.

### 235. [CORREGIDO] Unir texto a un bloque de código mete en él signos o espacios que no se ven

**Gravedad:** media · **Dónde:** `src/markdown/codeblock.cpp:271`

**Caso.** (1) Código dentro de una lista: `- uno\n\n  ```c\n  cod\n  ```\n\n- tres`. Supr al final de «cod» para subir «tres»: en pantalla pone «codtres» y se guarda `cod  tres`, con dos espacios de más. También ocurre al cortar y pegar un trozo dentro de ese código. (2) ```` ```c\ncod\n``` ```` seguido de `uno **neg** [e](http://a.b)`: Supr al final de «cod» muestra «coduno neg e» y se guarda `coduno **neg** [e](http://a.b)` dentro de la valla. Se esperaba el texto que se ve.

**Comprobación.** Reproducido con la tecla Supr real y con cut()/paste() de QTextEdit. (a) Código en una lista: Supr al final de «cod» con «- tres» detrás muestra «codtres» y guarda `cod  tres`; cortar «bc» y pegarlo al final de «a def» en el mismo bloque da `a def  bc`. (b) Unir un párrafo con negrita y enlace guarda `coduno **neg** [e](http://a.b)` dentro de la valla. Los controles salen bien: unir texto sin formato fuera de una lista da `coduno`, y teclear dentro del código en lista también. Matiz: los espacios de más solo salen en código dentro de una lista (uno por cada cambio de fragmento, tantos como la sangría) y no se acumulan en los guardados siguientes; los signos salen en cualquier bloque. Causa: Qt escribe el bloque de código fragmento a fragmento y markFences no unifica el formato de carácter. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En markFences (o antes, en el clon), dejar un único formato de carácter en cada bloque de código: el monoespaciado, sin énfasis, enlace ni imagen.

### 236. [CORREGIDO] En la vista dividida, los atajos de formato pulsados en el código cambian el otro panel y se llevan el cursor allí

**Gravedad:** media · **Dónde:** `src/editor/editorstack.cpp:389`

**Caso.** Archivo «uno / dos», vista dividida. Clic en el panel de código: Negrita se deshabilita, como debe. Se teclea «X» y se espera a la sincronización (250 ms): Negrita, Cursiva, Subrayado, Tachado y Código quedan habilitadas otra vez, aunque el cursor sigue en el código. Ctrl+B (o I, U, E, Ctrl+Mayús+X) actúa entonces sobre el editor visual, en la palabra donde quedó su cursor (el final del documento), y además le pasa el foco. Se sigue escribiendo «HOLA» y el texto entra en negrita al final del documento, no donde se escribía. Esperado: con el foco en el código esas órdenes no hacen nada.

**Comprobación.** Sonda propia con MainWindow, clics reales y atajos (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-r2-dividida-viva-0/a.cpp). Al entrar en el código, Negrita está deshabilitada; tras teclear X y esperar 400 ms queda habilitada. Con Ctrl+B el foco pasa al visual y «tres» (última palabra, donde el volcado deja el cursor) queda en negrita. Lo tecleado después, HOLA, sale como «**tresHOLA**» al final del documento en lugar de junto a «dos». Causa: EditorStack::refreshFormatActions() solo comprueba sourceMode(), y el volcado mueve el cursor del visual, así que FormatController::updateActions() rehabilita las acciones que updateActionsForFocus() había quitado. El manual (help-app.md:528) promete que se desactivan con el foco en el código. No está en ERRORES-DETECTADOS.md. Caso mínimo: «uno / dos / tres», dividida, teclear en el código, esperar 250 ms, Ctrl+B. Bajo la gravedad a media: el texto acaba en mal sitio, pero no se pierde, se ve y se puede deshacer.

**Arreglo propuesto.** En refreshFormatActions(), no llamar a updateActions() si activeEditor() no es el WYSIWYG (sourceMode() o splitMode() con el foco en sourceEditor()). O bien que updateActions() no habilite nada sin comprobar qué panel está activo.

### 237. [CORREGIDO] En la vista dividida, los cambios hechos con la barra de tabla o el lenguaje se pierden al seguir escribiendo en el código

**Gravedad:** media · **Dónde:** `src/view/splitviewcontroller.cpp:289`

**Caso.** Vista dividida con una tabla y el cursor del visual dentro de ella. Clic en el panel de código: la barra de tabla sigue visible y activa. Se pulsa «Insertar fila debajo»: el visual gana la fila, pero el código no se actualiza nunca, ni esperando 600 ms. Después se escribe «fin» en el código y la fila insertada desaparece. Si había una edición del código sin volcar (menos de 250 ms), el botón ni siquiera parece actuar: «Eliminar fila» quita la fila y el volcado la repone enseguida. Esperado: los dos paneles con la fila nueva, o los botones inactivos como las acciones del menú Tabla.

**Comprobación.** Sonda propia a.cpp. Cursor del visual en la celda «1» y clic en el código: la barra sigue visible, con sus siete botones activos y Qt::NoFocus. «Insertar fila debajo» añade la fila en el visual; 700 ms después el código sigue sin ella. Al volver al código y teclear «Z», la fila desaparece del visual y también del disco al guardar. Causa: onDocumentContentsChanged() descarta el cambio porque el código tiene el foco en ese momento, y el setFocus() posterior no encuentra ningún temporizador que vaciar; updateTableToolbar() no mira el panel activo. Correcciones: tras el botón el foco pasa al visual, y si se sigue escribiendo allí los paneles se sincronizan y no se pierde nada (comprobado). Guardar justo después también escribe la fila. Solo se pierde si lo siguiente es teclear en el código. Media, no alta: lo perdido es la operación de tabla recién hecha, no texto escrito. El subcaso con una edición del código pendiente no lo ejecuté, pero se sigue del código (flushPendingSync vuelca el código encima).

**Arreglo propuesto.** Que updateTableToolbar() oculte la barra cuando el panel activo es el código (llamarla también al cambiar el foco), o dar el foco al WYSIWYG, con flushPendingSync, antes de aplicar la operación. Como red de seguridad, que onDocumentContentsChanged() anote «documento más nuevo que el código» aunque el foco esté en el código, y que se sincronice al cambiar de foco.

### 238. [CORREGIDO] En la vista dividida, el panel de código se reescribe solo al cambiar de tema o de interlineado y pierde texto

**Gravedad:** media · **Dónde:** `src/view/splitviewcontroller.cpp:284`

**Caso.** Vista dividida, foco en el código. Se escribe una lista con «*», una definición «[ref]: http://e.com» que aún no se usa y un bloque ```mermaid a medio escribir. Sin tocar el panel visual, basta uno de estos gestos: (a) cambiar a otra ventana con Alt+Tab antes de que llegue la vista previa del diagrama (600 ms); (b) buscar y reemplazar en el código, con el foco en la barra, en un documento con diagrama; (c) cambiar el tema o el interlineado desde un diálogo como Preferencias. El texto del panel de código se sustituye por el Markdown regenerado desde el visual: la definición desaparece, la valla abierta se cierra y Ctrl+Z ya no recupera nada. Esperado: un cambio de presentación no reescribe lo que el usuario ha tecleado.

**Comprobación.** Sonda propia a.cpp por vías reales. (1) Ver/Editar > Preferencias abierto desde el menú y cambio de tema a Monokai en su desplegable: el código pasa de «uno|||* a|* b||[ref]: http://e.com|» a «uno||* a|* b|» y deshacer queda en false. (2) Pasar a otra ventana con un ```mermaid sin cerrar, sin la herramienta instalada: igual, además cierra la valla. Control: cambiar de ventana sin diagrama no reescribe nada. Causa: cambios de presentación del documento emiten contentsChanged fuera de m_syncing y, si el código no tiene el foco, arrancan m_syncToSourceTimer, que hace setPlainText sin comparar. Correcciones: elegir el tema directamente en el menú NO lo provoca, porque el código conserva el foco (comprobado); hace falta un diálogo, otra ventana o la barra de búsqueda. El caso de la barra de búsqueda (b) y el del interlineado no los ejecuté. La definición sin usar ya faltaba en el documento visual, que es lo que se guarda, así que se perdería igualmente al guardar; el daño propio es que desaparece de la vista mientras se escribe y se vacía el historial del código.

**Arreglo propuesto.** Guardar el Markdown canónico del documento en cada sincronización y, en syncSourceFromDocument(), no tocar el panel si documentMarkdown() no ha cambiado desde entonces. Así también se conserva el historial cuando no hay nada nuevo.

### 239. [CORREGIDO] En la vista dividida, escribir en un panel impide deshacer lo hecho en el otro

**Gravedad:** media · **Dónde:** `src/view/splitviewcontroller.cpp:432`

**Caso.** Vista dividida. En el visual se escribe, se borra el documento entero por error y se espera a la sincronización. Se hace clic en el código y se teclea una letra. A partir de ahí, ni Ctrl+Z en el código ni en el visual recuperan lo borrado. En sentido contrario pasa igual: tras escribir en el código, una sola letra en el visual deja el código sin nada que deshacer. Esperado: Ctrl+Z sigue llegando a lo anterior al menos en el panel donde se hizo, o el volcado cuenta como un paso más.

**Comprobación.** Sonda propia a.cpp: en el visual se escribe «PARRAFO », Ctrl+A y Supr; tras sincronizar se teclea «a» en el código. Cuatro Ctrl+Z en el código y otros cuatro en el visual dejan ambos vacíos: lo borrado no se recupera. Causa: syncSourceFromDocument() usa setPlainText() (vacía el historial del código) y el volcado contrario pasa por setBodyMarkdown(), que llama a clearUndoRedoStacks(). Matiz: solo pasar el foco de un panel al otro sin teclear conserva el historial del visual (comprobado); hace falta editar en el otro panel. CLAUDE.md documenta el vaciado al cargar y al volver de la vista de código, no en cada pausa de la vista dividida, y no figura como pendiente. El sentido código -> visual no lo ejecuté aparte, pero es el mismo setPlainText().

**Arreglo propuesto.** En la sincronización, sustituir el contenido como una edición: en el código, un QTextCursor que cambie solo el tramo distinto; en el visual, replaceBody() en vez de setBodyMarkdown() cuando el volcado viene de la vista dividida.

### 240. [CORREGIDO] En la vista de código, al teclear ``` y el lenguaje sobra un acento grave y el bloque no vale

**Gravedad:** media · **Dónde:** `src/editor/autopair.cpp:72`

**Caso.** Vista de código con «x = a*b*c # nota» ya escrito. En la línea de encima se teclea «```python», se baja con la flecha, se va al final del código, Intro y «```». La primera línea queda «```python`» (el tercer acento añadió su pareja) y el cierre queda con cuatro. Un acento en la información de la valla la invalida, así que al volver al visual o guardar el código es un párrafo con «\`\`\`python\`» y aparece otro bloque vacío. Si se teclea Intro tras el lenguaje, el acento sobrante baja a la línea siguiente y queda pegado al código hasta que se cierra a mano. Esperado: «```python» tal cual.

**Comprobación.** Sonda propia b.cpp, tecleando en la vista de código a pantalla completa sobre «intro / x = a*b*c # nota». Al escribir «```python» la línea queda «```python`»; bajando con la flecha y cerrando con «```» al final del código sale «````». Al guardar, el disco contiene «\`\`\`python\`», el código como párrafo y un bloque vacío. CommonMark prohíbe los acentos graves en la información de una valla de acentos, así que no es una valla válida. Causa: en mdautopair::apply el 1.º acento inserta pareja, el 2.º la salta y el 3.º vuelve a insertar pareja, porque no se mira el carácter anterior. Matiz: si se teclea todo seguido (```python, Intro, código, Intro, ```) el resultado final es correcto, porque el acento sobrante se salta al cerrar; solo falla al envolver código ya escrito, al pegar el código o al dejar la valla a medias. Los tests de autopair solo cubren uno y dos acentos.

**Arreglo propuesto.** En mdautopair::apply, no emparejar el acento grave si el carácter anterior al cursor ya es otro acento grave (se está escribiendo una valla o un código de varios acentos).

### 241. [CORREGIDO] Deshacer una orden de línea en la vista de código lleva el cursor al final del documento

**Gravedad:** media · **Dónde:** `src/editor/editorstack.cpp:1137`

**Caso.** Documento de 400 líneas en el panel de código, cursor en la línea 100. Ctrl+D duplica la línea y el cursor se queda en su sitio. Ctrl+Z quita el duplicado, pero el cursor salta a la última línea y la vista se desplaza hasta allí; con Rehacer pasa lo mismo. Lo que se teclee después va al final. Esperado: volver a la línea donde se dio la orden.

**Comprobación.** Sonda propia b.cpp con 801 líneas, en vista de código completa y en dividida. Ctrl+D en la línea 100: cursor en 100, scroll 1204. Ctrl+Z: línea 800, scroll 10640. Igual con Alt+Abajo y Ctrl+Z. Causa: applyLineOp() hace select(Document) + insertText, así que el paso de deshacer abarca todo el texto y Qt deja el cursor al final de lo repuesto. El texto se restaura bien; falla el sitio. Rehacer no lo ejecuté, pero sigue el mismo mecanismo. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Cambiar solo las líneas afectadas: calcular el prefijo y el sufijo comunes entre lines y r.lines, y reemplazar el tramo que difiere.

### 242. [CORREGIDO] Copiar un encabezado entero y pegarlo lo convierte en un párrafo en negrita

**Gravedad:** media · **Dónde:** `src/editor/focuseditor.cpp:217`

**Caso.** Seleccionar todo un documento que empieza por «## Uno» y pegarlo en uno nuevo, o copiar solo la línea del encabezado y pegarla en un párrafo vacío. Esperado: `## Uno`. Obtenido: `**Uno**`, que ya no está en el esquema. En una lista, `- # T` pasa a `- **T**`. Si hay un párrafo delante en la selección, el encabezado se conserva, pero su negrita explícita se pierde (`## Tit **b** fin` => `## Tit b fin`).

**Comprobación.** Visto: copiar el documento entero que empieza por `## Uno`, o solo esa línea, y pegarlo en un documento vacío o en un párrafo vacío da `**Uno**`. Incluso cortar y pegar el primer encabezado en su sitio lo deja en `**Uno**`. Con un párrafo delante, el encabezado se conserva, pero `## Tit **b** fin` pierde la negrita explícita. Causa: insertFragment da al primer bloque el formato del destino y la negrita estructural queda como de carácter, además de perderse ExplicitBoldProperty en el HTML. Lo pendiente de ERRORES-DETECTADOS.md es solo la lista copiada desde la primera línea: misma familia, otro caso. Gravedad media: el texto se conserva y es un resultado incorrecto. El caso `- # T` no lo probé.

**Arreglo propuesto.** Si la selección abarca entero su primer bloque y el destino está vacío, aplicar el formato de bloque del primero, como hace EditorStack::replaceBody. Si se pega un trozo de encabezado en un párrafo, quitar la negrita y el tamaño estructurales.

### 243. [CORREGIDO] El título de un enlace se pierde al copiarlo o arrastrarlo dentro del editor

**Gravedad:** media · **Dónde:** `src/editor/focuseditor.cpp:217`

**Caso.** `ver [uno](http://e.com/a "tit") ya`: copiar el párrafo y pegarlo, o arrastrar la palabra «uno» a otro punto de la línea. Esperado: el enlace con su título. Obtenido: `[uno](http://e.com/a)`.

**Comprobación.** Visto: `ver [uno](http://e.com/a "tit") ya` copiado y pegado, o cortado y pegado en su sitio, queda `ver [uno](http://e.com/a) ya`. El HTML de Qt no lleva el título del enlace (TextToolTip). El destino se conserva y los títulos son poco frecuentes, así que está en el límite con baja; es una pérdida silenciosa de contenido del archivo. El arrastre y las imágenes no los comprobé.

**Arreglo propuesto.** Llevar el título (TextToolTip) en el formato propio del portapapeles y reponerlo al pegar.

### 244. [CORREGIDO] «Copiar como Markdown» estropea el primer bloque de la selección

**Gravedad:** media · **Dónde:** `src/markdown/richpaste.cpp:49`

**Caso.** Seleccionar un bloque completo y usar Editar > Copiar como Markdown. Con ```` ```js a = 1 / (vacía) / b ``` ```` se copia `` `a = 1` `` y después una valla con el resto. Con `> a / > / > b` se copia `a` y `> b`. Con `> [!NOTE] / > texto` se copia `\[!NOTE]` y `> texto`. Con `## Tit **b** fin` se copia `**Tit b fin**`. Esperado: el mismo Markdown que se guarda en el archivo.

**Comprobación.** Visto activando la acción real del menú: valla js con info => `a = 1` en línea y después la valla con el resto; cita => `a` y `> b`; aviso => `\[!NOTE]` y `> texto`; `## Tit **b** fin` tras un párrafo => `**Tit b fin**`; la palabra «dos» de un encabezado => `**dos**`. Causa: cursor.insertFragment en un documento vacío (richpaste.cpp:49) descarta el formato del primer bloque. Matiz: si el encabezado es el primer bloque del documento sí sale `## Uno`, y por eso fragmentSelectionScoped pasa. Si la selección empieza en un párrafo corriente, lo demás sale bien. Bajo a media: el documento no se toca, el resultado es incorrecto y visible al pegar, y sin selección la copia es correcta.

**Arreglo propuesto.** Tras insertar, reponer el formato del primer bloque de la selección con mergeBlockFormat (como en replaceBody). O, mejor, recortar un clon del documento y serializarlo. Si solo se copia parte de un encabezado, quitar la negrita estructural.

### 245. [CORREGIDO] «Copiar como HTML» copia siempre el documento entero aunque haya una selección

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:380`

**Caso.** Con «uno / dos / tres» y solo «dos» seleccionado, usar Editar > Copiar como HTML y pegar en un correo. El manual (help-app.md:166) dice «copia la selección (o el documento) como HTML». Esperado: «dos». Obtenido: todo el documento, así que se puede enviar texto que no se quería compartir.

**Comprobación.** Visto con la acción real y solo «dos» seleccionado en `uno / dos / tres`: el HTML y el texto del portapapeles llevan los tres párrafos. copyHtmlToClipboard (exportcontroller.cpp:376) usa exportClone() sin mirar la selección. El manual, también en inglés y francés, dice que copia la selección (o el documento), y «Copiar como Markdown» sí la respeta. Matiz: el comentario de exportcontroller.h:68 dice «Copia el documento completo», así que código y comentario coinciden y es el manual el que promete otra cosa; hay que arreglar el código o el manual. Bajo a media: no se pierde nada y el exceso se ve al pegar.

**Arreglo propuesto.** Con selección, preparar el clon solo con ella (exportcontroller.cpp:299-306 ya lo hace para exportar o imprimir la selección) antes de llamar a toHtmlDocument.

### 246. [CORREGIDO] En la vista de código, copiar como Markdown o imprimir la selección no usa lo que está seleccionado

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:393`, `src/export/exportcontroller.cpp:397`

**Caso.** Ver > código fuente, seleccionar «dos» y Editar > Copiar como Markdown, que está habilitado. Esperado: «dos». Obtenido: el documento completo. Si en la vista visual había quedado seleccionado «uno», se copia «uno».

**Comprobación.** Sonda propia (v.cpp y w.cpp) con MainWindow real y la QAction «Copiar como Markdown», que sigue habilitada en modo fuente. Con «dos» seleccionado en el fuente se copia «uno//dos//tres». Si en el visual había quedado seleccionado «uno», se copia «uno». Ocurre igual en vista dividida con el foco en el fuente (activeEditor()==sourceEditor) y copia el documento entero. Causa: exportcontroller.cpp:397 lee siempre m_editor->textCursor(). El manual (help-app.md:168) dice que copia «la selección (o el documento entero)». Matiz: la selección vieja solo aparece si el fuente no tiene cambios sin volcar; commitSourceToDocument rehace el documento cuando los hay. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Si el editor activo es el de fuente, copiar su propia selección tal cual y, sin selección, todo el fuente.

**También visto como:** En la vista de código, «Copiar como Markdown», «Selección a PDF» e «Imprimir selección» usan la selección del editor oculto.

### 247. [CORREGIDO] Las imágenes copiadas se pegan como un carácter extraño en la vista de código o en otro programa

**Gravedad:** media · **Dónde:** `src/editor/focuseditor.cpp:199`

**Caso.** Copiar en la vista visual `a ![alt](a.png) **b** [c](http://d)` y pegarlo en el panel de código, o copiar una imagen y usar «Pegar como texto plano». Esperado: `![alt](a.png)` o su texto alternativo. Obtenido: un U+FFFC en el .md y la imagen perdida. «Copiar como HTML» pone el mismo carácter en su versión de texto, y en el text/markdown del portapapeles las anclas también salen como U+FFFC.

**Comprobación.** Reproducido con Ctrl+C real, paste() en el editor de fuente y Guardar. text/plain del portapapeles = «a U+FFFC b c»; pegado en la vista de código y guardado, el .md queda con U+FFFC y sin imagen. «Pegar como texto plano» da lo mismo, y «Copiar como HTML» deja U+FFFC en su text/plain. En las anclas, text/plain va bien (`<a id="q"></a>Hola`) pero text/markdown lleva U+FFFC. Correcciones: el text/markdown de Qt sí lleva bien la imagen (`![alt](a.png)`), solo falla con las anclas; pegar en el editor visual funciona; el texto de «Copiar como HTML» con un ancla no lleva U+FFFC. Causa: createMimeDataFromSelection deja el toPlainText de Qt, y addFormulasTo solo actúa si hay fórmula o ancla.

**Arreglo propuesto.** En createMimeDataFromSelection, poner siempre un text/plain sin caracteres objeto (la imagen como `![alt](ruta)` o su texto alternativo) y un text/markdown salido de documentMarkdown. Lo mismo en el texto de copyHtmlToClipboard.

### 248. [CORREGIDO] Insertar o pegar una imagen con ciertos signos en el texto alternativo la repite varias veces o no la inserta bien

**Gravedad:** media · **Dónde:** `src/editor/insertcontroller.cpp:178`, `src/editor/insertcontroller.cpp:260`

**Caso.** Con el documento guardado, pegar una imagen y escribir como texto alternativo «a [x] y». Esperado: `![a \[x\] y](imagen.png)`. Obtenido: cinco imágenes seguidas. Con «a *b* c» y «a <b> c» salen tres. Con «a\» no se inserta: queda el texto `!\[a](imagen…png)` y el PNG huérfano en la carpeta. Insertar > Imagen usa la misma llamada (línea 178).

**Comprobación.** Reproducido por las dos vías con sus diálogos reales: Ctrl+V de una imagen (QInputDialog) e InsertController::insertImage (twoFieldDialog), así que Insertar > Imagen queda ejecutado y no solo deducido. «a [x] y» da cinco imágenes; «a *b* c» y «a <b> c», tres; «a\\» (una barra final) deja `!\[a](...)` como texto y la imagen no entra. Van bien «Q&A», «snake_case_name», «a **» y «precio 3 < 5». Causa: QTextDocumentFragment::fromMarkdown sin mdlink::protect, y imageMarkdown solo escapa corchetes (ni `\`, ni `*`, ni `<`). Es el mismo defecto que ERRORES-DETECTADOS.md:218 da por [CORREGIDO], pero solo se arregló al abrir. Bajo de alta a media: pide signos poco habituales en el texto alternativo, se ve al momento y se deshace; el PNG queda en disco.

**Arreglo propuesto.** No pasar por el lector de Markdown: insertar un QTextImageFormat con name, ImageAltText y título mediante cursor.insertImage. O bien cargar un documento auxiliar con mdrender. Además, imageMarkdown debe escapar `\`, `*`, `_`, `<` y `&`.

**También visto como:** Insertar una imagen con `]`, `*` o `<` en el texto alternativo la inserta tres veces o la deja sin rótulo.

### 249. [CORREGIDO] El texto pegado de una web conserva sus colores y tamaño, y puede quedar ilegible

**Gravedad:** media · **Dónde:** `src/editor/focuseditor.cpp:217`

**Caso.** Copiar un párrafo de una página con tema oscuro (texto blanco) o una sola línea de código de VS Code y pegar con Ctrl+V. Esperado: el texto con el aspecto del documento, porque nada de eso se guarda en Markdown. Obtenido: letra blanca o #d4d4d4, casi invisible en un tema claro, fondo #1e1e1e y letra de 32 px que parece un título. El HTML exportado sale con ese color, y todo desaparece al reabrir el archivo.

**Comprobación.** Reproducido con Ctrl+V y HTML en el portapapeles. Párrafo web: fg #ffffff, bg #1e1e1e, 32 px. Línea de VS Code (text/html con un <div> de estilos y una sola línea): fg #9cdcfe / #d4d4d4 y 14 px. En ese caso el fondo NO llega a los caracteres, así que queda letra clara sobre página clara, peor de leer. Lo tecleado a continuación hereda el blanco y el tamaño. cloneForExport conserva #ffffff y 32 px en el HTML. En Markdown no se guarda nada de eso, luego lo que se ve no es lo que se reabre. prefersPlainText lo evita solo si el texto tiene varias líneas y ningún formato. Los datos no se pierden; remedio actual: «Pegar como texto plano» o «Pegar como Markdown».

**Arreglo propuesto.** Tras pegar HTML ajeno, quitar de lo insertado ForegroundBrush, BackgroundBrush, FontPixelSize, FontPointSize y FontFamilies (salvo monoespaciada, que es código). O convertirlo a Markdown y cargarlo con mdrender.

### 250. [CORREGIDO] Al pegar varios párrafos en una cita o una lista solo entra el primero

**Gravedad:** media · **Dónde:** `src/editor/focuseditor.cpp:217`

**Caso.** Copiar tres párrafos «a, b, c» y pegarlos en un renglón nuevo dentro de `> uno / > / > dos`. Esperado: los tres dentro de la cita. Obtenido: `> uno / > / > a`, después `b` y `c` como párrafos corrientes, y `> dos` como otra cita. En una lista pasa lo mismo: b y c salen de ella y la cortan en dos.

**Comprobación.** Reproducido con Intro y Ctrl+V. Cita: `> uno/>/> a//b//c//> dos`. Lista: `- uno/- a//b//c//- dos`. Pasa también con texto plano externo «a\\nb\\nc» y con HTML `<p>a</p><p>b</p><p>c</p>`, y al pegar al final de «uno» sin renglón nuevo. Causa: QTextCursor::insertFragment solo funde el primer bloque con el de destino; los demás traen su propio formato, sin nivel de cita ni lista. El esperado es razonable y el propio programa lo cumple por otra vía: «Pegar como texto plano» (insertPlainText) deja a, b y c dentro de la cita, y en la lista como tres elementos. El texto no se pierde, cambia la estructura.

**Arreglo propuesto.** Tras insertar, dar a los bloques pegados sin contenedor propio el nivel de cita del bloque de destino, sumándolo a los que ya traigan alguno. En una lista, darles la sangría del elemento.

### 251. [CORREGIDO] Soltar en el editor un enlace o una imagen del navegador no hace nada

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:271`

**Caso.** Arrastrar un enlace (text/uri-list con https://…, texto y HTML) o una imagen con sus datos desde el navegador y soltarlos en el texto. Esperado: que se inserte el enlace, o la imagen por el mismo camino que al pegarla (el manejador atiende también lo soltado). Obtenido: el cursor indica que se puede soltar, el evento se acepta y no se inserta nada ni sale un aviso.

**Comprobación.** Sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-r2-copiar-arrastrar-2/p.cpp): MainWindow real con un .md abierto y eventos DragEnter/DragMove/Drop enviados al viewport del editor activo, es decir, por el eventFilter real. No se probó con un navegador real, pero los navegadores ofrecen text/uri-list al arrastrar un enlace o una imagen. Resultados: con URL https + texto + HTML, los tres eventos quedan aceptados y el texto sigue siendo 'hola mundo'; lo mismo si además lleva imageData. No sale diálogo ni se abre pestaña. Controles: soltar solo texto lo inserta; soltar una imagen sin URL abre el diálogo 'Pegar imagen' y la inserta; pegar con Ctrl+V el mismo QMimeData del enlace sí inserta el enlace. Causa: MainWindow::handleZoomAndFileDrop (src/app/mainwindowinput.cpp, rama hasUrls()) solo actúa si urls().constFirst().toLocalFile() no está vacío, pero llama a acceptProposedAction() y devuelve true siempre, así que el evento no llega a QTextEdit. El comentario del código y el manual (help-app.md:78 y 196) solo hablan de ARCHIVOS, no de URL remotas; no está documentado como limitación ni figura en ERRORES-DETECTADOS.md. Añadido al informe: el mismo filtro atiende el editor de fuente, y allí soltar un enlace tampoco inserta nada (comprobado). Por lectura del código, solo se abre el primero de varios archivos soltados. No se pierden datos.

**Arreglo propuesto.** Consumir el evento solo si alguna URL es un archivo local. En otro caso, dejar que lo trate el editor.

### 252. [CORREGIDO] Insertar el índice en medio de un párrafo lo pega al texto, y sobre un encabezado lo destruye

**Gravedad:** media · **Dónde:** `src/editor/insertcontroller.cpp:340`

**Caso.** Abrir «# Uno\n\nintro» y, con el cursor al principio del título (donde queda al abrir), pulsar Insertar > Índice (TOC). El título deja de ser encabezado y queda pegado a la lista. Al principio de un párrafo, su texto se une al último elemento del índice. En una línea vacía sale bien. Esperado: el índice en bloques propios y lo demás intacto.

**Comprobación.** Reproducido: con el cursor al principio de «intro» queda «- Uno\n  - Dosintro»; en medio, «in\n\n- Uno\n  - Dostro»; al principio de «# Uno», «- Uno**Uno**»; ante «## Dos», «## - Uno\n- Dos**Dos**». Al final de un párrafo y en una línea vacía sale bien. Una tabla insertada en el mismo sitio sí queda en bloques propios. Causa: insertFragment sin abrir ni cerrar bloque. Correcciones: al abrir un archivo el cursor NO queda al principio sino al final (posición 9 en «Uno/intro», también tras 500 ms; en filecontroller.cpp:311 se lee además la posición recordada), así que abrir y pulsar Índice funciona; hay que llevar el cursor al principio o al medio. No se pierde texto, se ve enseguida y un deshacer lo repone: media, no alta.

**Arreglo propuesto.** Insertar el índice como bloque: si el cursor no está en un párrafo vacío, abrir uno nuevo con formato limpio antes del bloque actual y cerrar con otro, como hacen la tabla y la admonición.

### 253. [CORREGIDO] Un acento grave en el lenguaje de un bloque de código hace que este se trague el resto del documento

**Gravedad:** media · **Dónde:** `src/editor/formatcontroller.cpp:274`

**Caso.** Cursor en un bloque de código, Formato > Lenguaje del bloque, escribir «```js» (la valla entera, como se ve en el fuente) y guardar. Al reabrir, todo lo que seguía (el encabezado y la lista) está dentro del bloque de código. Con «a`b» la valla deja de serlo y el código pasa a prosa. Esperado: quitar los acentos graves o usar una valla de ~~~.

**Comprobación.** Reproducido con el diálogo real (editable). Con «```js» se guarda «``````js\nint x;\n```» y al reabrir todo lo que sigue («# fin», la lista) queda dentro del bloque de código. Con «a`b» se guarda «```a`b», que no es valla según CommonMark: el código pasa a prosa y el cierre abre otro bloque que se traga el resto. «js», « py » y «~~~js» no rompen nada. Causa: setCodeLanguage guarda el texto sin sanear y la valla se escribe con acentos graves. Gravedad rebajada: hace falta escribir acentos graves en un campo que ofrece «cpp», «python»…, y el texto sigue en el archivo; lo que se pierde es la estructura al reabrir.

**Arreglo propuesto.** Sanear `lang` en setCodeLanguage: trimmed(), quitar los acentos graves y los saltos. O bien escribir con ~~~ si el lenguaje lleva acentos graves.

### 254. [CORREGIDO] Aceptar el diálogo de snippets o plantillas borra lo guardado desde otra ventana

**Gravedad:** media · **Dónde:** `src/app/mainwindowmenus.cpp:744`

**Caso.** Dos ventanas del programa. En A se abre Insertar > Snippet > Gestionar snippets. En B se añade un snippet y se acepta. En A se acepta sin tocar nada: el snippet de B desaparece. Además, el menú de A no muestra los snippets de B hasta reiniciar, ni siquiera al volver a desplegarlo. Con las plantillas el código es igual (mainwindow.cpp:1111 y 1120). Es la misma clase de fallo que la del diccionario personal.

**Comprobación.** Reproducido con snippets y, esta vez también, con plantillas (manageTemplates): si AppSettings gana un elemento mientras el diálogo está abierto y se acepta sin tocar nada, queda 1 de 2 en ambos casos. La otra ventana se simuló escribiendo en AppSettings. Por código, saveAsTemplate hace lo mismo. El menú tampoco se rehace en aboutToShow: sigue sin el snippet nuevo. Causa: se lee la lista al abrir y se escribe entera al aceptar. Matiz: el diálogo relee AppSettings cada vez que se abre, así que solo se pierde lo guardado mientras ESTÁ abierto, y el menú se pone al día al aceptar el diálogo, no solo al reiniciar. Ventana de tiempo estrecha y dos procesos: media, no alta.

**Arreglo propuesto.** Al aceptar, releer la lista de AppSettings y aplicar solo las diferencias hechas en el diálogo (altas, bajas y cambios). Rehacer los menús en aboutToShow.

### 255. [CORREGIDO] Insertar una imagen con los datos en la propia dirección la estropea

**Gravedad:** media · **Dónde:** `src/editor/insertcontroller.cpp:165`

**Caso.** En un documento ya guardado, Insertar > Imagen con ruta «data:image/png;base64,…» cuyo base64 contiene «//» (muy frecuente). La dirección se trata como una ruta local, se pierde una barra y la imagen no se puede leer. Esperado: dejarla tal cual.

**Comprobación.** Reproducido en un documento guardado: «data:image/png;base64,iVBOR//w0K=» se guarda como «…iVBOR/w0K=», y «AAA//B/../CC==» como «AAA/CC==». «http://e.com/a//b.png» queda intacta. Causa: insertImage solo excluye las rutas con «://»; lo demás va por QDir::relativeFilePath, que limpia la ruta. Correcciones: solo ocurre con el documento ya guardado en disco (currentFile no vacío), y el base64 no puede contener puntos, así que lo de «..» no se da en la práctica; lo que daña es «//». Entrada poco frecuente (pegar un data: a mano en el campo), pero la imagen queda ilegible.

**Arreglo propuesto.** No hacer relativa una ruta con esquema (QUrl(path).scheme() de más de una letra). Mejor aún, hacerlo solo si QFileInfo(path).isAbsolute().

### 256. [CORREGIDO] Al volver de la vista de código, quedan activos botones que no corresponden

**Gravedad:** media · **Dónde:** `src/view/splitviewcontroller.cpp:351`

**Caso.** Cursor en un encabezado: Negrita, sangrías y Lenguaje del bloque están deshabilitados. Entrar en la vista de código y volver sin tocar nada: los tres quedan habilitados con el cursor en el mismo título, así que se puede aplicar una negrita que no se guarda. Si se edita el código, el cursor acaba en un párrafo normal y H1 sigue marcado. Esperado: el mismo estado que antes de entrar.

**Comprobación.** Reproducido con la acción real de vista de código y el cursor en «# Titulo». Antes: H1=1, negrita=0, sangría=0, lenguaje=0. Tras entrar y salir sin editar: H1=1, negrita=1, sangría=1, lenguaje=1, con el cursor aún en nivel 1. Causa: toggleSourceMode(false) llama a setWysiwygActionsEnabled(true) y solo emite tableActionsShouldUpdate; toggleSplitView(false) y updateActionsForFocus sí emiten formatActionsShouldUpdate. updateActions() deshabilita la negrita en encabezados a propósito, porque no se guarda (límite ya documentado), así que aquí se salta esa protección. No está en ERRORES-DETECTADOS.md. La variante de editar el código y que H1 quede marcado no la repetí, pero sale del mismo código.

**Arreglo propuesto.** Al salir (on == false), emitir también formatActionsShouldUpdate() después de setWysiwygActionsEnabled.

### 257. [CORREGIDO] Exportar una página web a HTML propone el mismo archivo y puede sustituir el original

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:105`

**Caso.** Abrir pag.html (con <script>, <nav class>, estilos) y elegir Exportar > A HTML, aceptando el nombre propuesto. Obtenido: el diálogo propone pag.html, el mismo archivo abierto; se escribe encima el HTML de QTextDocument (sin script, sin clases, DOCTYPE HTML 4.0) y el editor recarga ese contenido en silencio, así que la página original ya no está ni en disco ni en pantalla. Con un .tex abierto pasa lo mismo al exportar a LaTeX: el documento queda metido como texto dentro de otro .tex. Lo único que se interpone es la pregunta genérica de reemplazo del diálogo de archivos. Esperado: proponer otro nombre y no aceptar como destino el archivo abierto.

**Comprobación.** El caso principal del informe (página web a HTML) es FALSO en el programa: la acción «A HTML...» está deshabilitada en los documentos webPage (mainwindowmenus.cpp:108, setPreviewActions; lo vigila tst_htmldocument.cpp:148). Comprobado con .html, .htm y .xhtml: activa=0 y el archivo queda intacto. La paleta de comandos también omite las acciones deshabilitadas. La sonda del informe llamaba a exportHtml() directamente. Sí es real el caso secundario: con un .tex abierto, «A LaTeX...» está activa, propone el propio doc.tex y, al aceptar, el disco pasa a contener el .tex generado con el código original como texto dentro. El editor lo recarga solo y sin deshacer. Causa: suggestedExportPath no compara con currentFile() y runExport no lo rechaza como destino. Se rebaja a media: solo afecta a .tex a LaTeX, una operación de poco sentido, y antes se confirma «doc.tex already exists. Do you want to replace it?». El arreglo es el mismo (proponer otro nombre y rechazar el archivo abierto), sin tocar HTML.

**Arreglo propuesto.** En suggestedExportPath, si el resultado es el archivo abierto, añadir un sufijo («pag-exportado.html»). En runExport y writePdf, rechazar como destino currentFile().

### 258. [CORREGIDO] Si falla la exportación a PDF, se destruye el PDF que ya había

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:229`

**Caso.** Exportar a PDF sobre un archivo ya existente con el disco lleno. Obtenido: se avisa bien del disco lleno, pero el PDF anterior ha desaparecido y en su lugar hay 4096 bytes de un PDF truncado que no se abre. HTML, TXT y LaTeX (el .tex) sí conservan el anterior. Esperado: el archivo previo intacto.

**Comprobación.** Reproducido con la acción «A PDF...» en un tmpfs con 0 y con 4096 bytes libres (p2.cpp): sale el aviso correcto de disco lleno, pero el d.pdf anterior queda sustituido por un PDF truncado de 4096 u 8192 bytes. En las mismas condiciones, HTML conserva el archivo anterior gracias a QSaveFile. Causa: writePdf (exportcontroller.cpp ~l. 212-245) hace que QPrinter escriba sobre la ruta final y, si isCompletePdf falla, no restaura ni borra nada. Se rebaja a media: el usuario ya había aceptado reemplazarlo, se avisa del fallo y el PDF suele poder regenerarse. ERRORES-DETECTADOS.md solo da por corregido el aviso, no la pérdida del anterior.

**Arreglo propuesto.** Imprimir a un temporal en la misma carpeta, comprobar isCompletePdf y renombrarlo sobre el destino; si falla, borrar el temporal.

### 259. [CORREGIDO] Si el autoguardado falla, no se avisa ni se vuelve a intentar

**Gravedad:** media · **Dónde:** `src/io/filecontroller.cpp:287`

**Caso.** El usuario escribe en un documento sin título y en ese momento la carpeta de datos no se puede escribir (disco del HOME lleno o sin permiso). Obtenido: no hay borrador, no sale ningún mensaje y, aunque después se libere espacio, no se reintenta hasta la siguiente edición. Un corte de luz entonces lo pierde todo, y el usuario cree que tiene red de seguridad. Esperado: reintentar en el siguiente ciclo y avisar una vez en la barra de estado.

**Comprobación.** Reproducido tecleando en una pestaña nueva con la carpeta de datos en 0500: tras autosaveDraft, m_autosaveDirty=false, no hay borrador ni mensaje. Al devolver el permiso y llamar otra vez, sigue sin haberlo; solo aparece tras otra pulsación. Causa: autosaveDraft (filecontroller.cpp ~l. 283-298) baja la marca antes de escribir y RecoveryManager::saveDraft es void y descarta el resultado de writeFile. Lo ya [CORREGIDO] (que writeFile devolviera siempre true) es otra cosa: ese resultado sigue sin llegar a quien llama. Matiz: mientras se siga escribiendo se reintenta en cada ciclo; el hueco es la falta de aviso y la última edición antes de una pausa.

**Arreglo propuesto.** Que saveDraft devuelva bool; poner m_autosaveDirty a false solo si se escribió y emitir statusMessage la primera vez que falle.

### 260. [CORREGIDO] Una página web antigua convertida puede verse con las tildes rotas en el navegador

**Gravedad:** media · **Dónde:** `src/io/legacytext.cpp:316`

**Caso.** Abrir una página en windows-1252 sin `<meta charset>` (los navegadores usan windows-1252 por omisión y se veía bien), convertirla y guardarla. Obtenido: bytes en UTF-8 y ninguna declaración, de modo que servida por HTTP sin charset en la cabecera el navegador la lee como windows-1252 y sale «EspaÃ±a». Esperado: insertar `<meta charset="utf-8">` en la cabecera al convertir.

**Comprobación.** Reproducido: página en cp1252 sin meta, abierta con el diálogo «Convertir a UTF-8» y guardada. En disco queda en UTF-8 y sin ninguna declaración. withUtf8Charset (y declareUtf8 al guardar) solo sustituyen declaraciones existentes. Contradice la intención documentada (que el navegador no lea mal lo convertido). El efecto en el navegador se deduce de la norma, no lo ejecuté: por HTTP sin charset en la cabecera se usa la codificación por omisión, windows-1252 en español. Al abrirlo como archivo local, los navegadores suelen detectar UTF-8 y se vería bien, así que el daño aparece sobre todo al publicarla. No es conocido.

**Arreglo propuesto.** En la conversión de documentos con Charset::Html, si no hay ninguna declaración, insertar `<meta charset="utf-8">` tras `<head>` (o al principio si falta).

### 261. [CORREGIDO] Guardar una página web cambia el texto del usuario que mencione «charset=»

**Gravedad:** media · **Dónde:** `src/io/legacytext.cpp:157`

**Caso.** Página ya declarada como utf-8 y con algún acento, cuya cabecera tiene `<meta name="description" content="Cómo declarar charset=iso-8859-1 en tu web">`, un comentario `<!-- <meta charset="iso-8859-1"> era antes -->` y un script `var p='<meta charset="windows-1252">';`. Abrir y guardar. Obtenido: las tres cadenas pasan a decir utf-8, sin aviso: cambian el contenido y el comportamiento del script. Esperado: solo se corrige la declaración real, que aquí ya era correcta.

**Comprobación.** Reproducido abriendo, editando y guardando una página ya declarada utf-8: la descripción «charset=iso-8859-1», el meta dentro de un comentario y el literal de un <script> pasan todos a utf-8, sin aviso. Causa: charsetPattern(Html) acepta `charset=` dentro de cualquier atributo de cualquier <meta>, no distingue comentarios ni scripts, y foreignCharsets recorre todas las coincidencias aunque la declaración real ya sea correcta. Solo ocurre en la cabecera (headLength corta en </head> o <body>) y si el documento tiene algún carácter no ASCII. Es poco frecuente y queda en el límite con baja, pero altera en silencio texto y código del usuario en un formato que el proyecto promete conservar byte a byte.

**Arreglo propuesto.** Saltar comentarios, <script>, <style> y <title> (htmlsyntax ya los distingue), y aceptar solo el atributo `charset` propio o el `content` de un meta con http-equiv=content-type.

### 262. [CORREGIDO] Las páginas en griego, turco, ruso o japonés con codificación antigua se abren ilegibles

**Gravedad:** media · **Dónde:** `src/io/legacytext.cpp:126`

**Caso.** Abrir una página griega con `<meta charset="windows-1253">` (o turca, rusa en KOI8-R, japonesa en EUC-JP o x-sjis). Obtenido: la codificación que la página declara no está en la lista; la primera propuesta es Windows-1252 y, al convertir y guardar, el texto queda como «ÊáëçìÝñá êüóìå» con `charset="utf-8"`. Para griego, turco, KOI8-R y EUC-JP no hay ninguna opción correcta. Esperado: usar la declarada, que Qt sabe leer (la sonda generó los archivos con el QStringEncoder del propio Qt).

**Comprobación.** Reproducido por la vía real, archivos creados con QStringEncoder. Con windows-1253, windows-1254, koi8-r, euc-jp y x-sjis (y también iso-8859-7 y windows-1255) QStringDecoder::isValid() es cierto, pero la primera propuesta es windows-1252 y aceptar y guardar deja el texto ilegible con charset utf-8. Controles: shift_jis y windows-1251 se proponen los primeros y salen bien. Causa: candidates() solo recorre known() y canonicalName() no conoce esos nombres; la declaración se ignora sin decirlo. Correcciones: con x-sjis la opción correcta (Shift_JIS) sí está en la lista, solo que no la primera; en mi muestra la primera fue windows-1252, no IBM850 (depende de los bytes). Atenuante: el diálogo enseña la muestra ilegible y se puede cancelar sin tocar el disco, pero para las demás no hay ninguna opción válida.

**Arreglo propuesto.** En candidates(), si la codificación declarada no está en known() pero QStringDecoder la admite y decodifica sin error, añadirla la primera. Añadir los alias x-sjis, shift-jis, windows-31j, ks_c_5601-1987 y x-gbk.

### 263. [CORREGIDO] Si una imagen no se puede escribir al exportar a LaTeX, se anuncia éxito y falta la imagen

**Gravedad:** media · **Dónde:** `src/export/exportlatex.cpp:67`

**Caso.** (a) Ya existe i-img1.png de solo lectura: el .tex sale con `\texttt{[pie]}` en lugar de la imagen y solo se dice «Exportado a LaTeX». (b) Exportar con el disco casi lleno: el .tex falla con su aviso, pero en la carpeta quedan doc-img1.png y un doc-img2.png a medias (4096 de 15314 bytes), escritos encima de los de una exportación anterior, cuyo .tex sigue ahí. Esperado: avisar de las imágenes que faltan y no dejar restos ni estropear las anteriores.

**Comprobación.** Las dos partes reproducidas con ExportController::exportLatex. (a) Con i-img1.png de solo lectura ya existente, el .tex lleva `\texttt{[pie]}` sin includegraphics, la barra dice «Exportado a LaTeX» y no sale ningún aviso. (b) Exportación previa correcta (tex 676 bytes, imagen 43479); al repetirla simulando disco lleno (write() devuelve ENOSPC tras 5000 bytes) el .tex falla con aviso y sigue el antiguo, pero su i-img1.png queda truncado en 5000 bytes: la exportación anterior queda rota. Esto demuestra lo que el informe solo deducía. Causa: writeSidecar usa QFile con WriteOnly (trunca), no comprueba el cierre ni borra lo parcial, y el fallo no llega a LatexIssues. (b) es poco habitual y al menos avisa del fallo; las imágenes se regeneran exportando otra vez.

**Arreglo propuesto.** Escribir con QSaveFile, contar en LatexIssues las imágenes no traídas para que reportLatexIssues lo diga, y borrar las escritas si al final falla el .tex.

### 264. [CORREGIDO] Exportar un documento ajeno puede incluir un archivo privado disfrazado de imagen

**Gravedad:** media · **Dónde:** `src/export/exportutil.cpp:83`

**Caso.** Un .md o una página web recibidos llevan `![x](../priv/id_rsa?.png)` (también vale `#x.png`). En el editor solo se ve una imagen que falta. Al exportar a HTML, el archivo entero queda dentro como data:image/png; en LaTeX se copia como x-img1.png junto al .tex; EPUB usa la misma función. Quien devuelve o publica lo exportado entrega la clave sin saberlo. Esperado: solo se incrusta lo que es una imagen.

**Comprobación.** Reproducido abriendo el .md y el .html en MainWindow y pasando ExportController::sourceDocument() a los exportadores (sin los diálogos). `![x](../priv/id_rsa?.png)` y `#x.png`: el HTML lleva el texto del archivo en base64 como imagen; toLatex crea md-img1.png y md-img2.png con ese texto; y el EPUB también, cosa que el informe no había ejecutado (OEBPS/images/image1.png contiene 'MI CLAVE SECRETA'). Pasa igual con una página web. Causa: imageData saca la extensión del texto (QFileInfo(name).suffix() da png), localFileFor abre url.toLocalFile() sin consulta ni fragmento, y nadie comprueba que los bytes sean una imagen. Gravedad rebajada a media: exige un documento preparado que acierte la ruta del archivo, que la víctima lo exporte y que además entregue lo exportado; no hay pérdida de datos ni fallo en uso normal.

**Arreglo propuesto.** Sacar la extensión de la ruta ya resuelta (localFileFor) y conservar los bytes solo si QImageReader::imageFormat los reconoce como ese formato (o como SVG); si no, tratarla como imagen que no se puede traer.

### 265. [CORREGIDO] Importar un documento ajeno con Pandoc puede conectar a internet e incluir archivos privados

**Gravedad:** media · **Dónde:** `src/markdown/pandocimport.cpp:33`

**Caso.** Archivo > Importar > Otros formatos con un .tex, .rst, .org o .html recibido: `\input{/ruta/priv/clave.txt}`, `.. include::` o `#+include:` meten ese archivo en el documento importado; `<img src="/ruta/clave.txt">` lo copia a la carpeta de medios; y una imagen `http://...` se descarga al importar, lo que avisa a su autor. Mientras Pandoc trabaja la ventana espera hasta 30 s. Esperado: ninguna petición ni lectura fuera del documento, que es lo que se promete («el único sitio que usa la red» es el diccionario).

**Comprobación.** Reproducido con pandoc 3.1.11.1, los mismos argumentos que pandocArguments y un servidor en 127.0.0.1 (no el diálogo del programa). \input en .tex, .. include:: en .rst y #+include en .org meten el contenido de clave.txt en el Markdown; <img src=clave.txt> en .html lo copia a la carpeta de medios; y se piden /tex.png, /rst.png, /org.png y /html.png. Las cuatro extensiones están en pandocFilePattern, y CLAUDE.md dice que el corrector es el único sitio que usa la red. Con --sandbox no hay lectura ni petición y las rutas quedan originales; comprobado. Correcciones: incluir archivos es función normal de LaTeX/RST/Org, y --sandbox también dejaría fuera los capítulos legítimos de un .tex de varios archivos: habría que avisarlo. Gravedad rebajada a media: el archivo privado solo queda en el documento local del propio usuario y lo que sale por sí solo es la petición de la imagen.

**Arreglo propuesto.** Añadir `--sandbox` (Pandoc 2.15 o posterior), que sigue extrayendo lo que va dentro del paquete. Las imágenes que quedan fuera se pueden dejar con su ruta original. Si la versión no lo admite, avisar.

### 266. [CORREGIDO] Importar dos documentos con el mismo nombre cambia las imágenes del primero

**Gravedad:** media · **Dónde:** `src/markdown/pandocimport.cpp:48`

**Caso.** Importar informe.docx, guardar el .md, y más tarde importar otra versión de informe.docx en la misma carpeta; o importar 2024/informe.docx y 2025/informe.docx desde carpetas de solo lectura, que van las dos a imported-media/informe. Pandoc nombra las imágenes igual (media/rId20.png) y sobrescribe las anteriores: el primer documento pasa a enseñar las imágenes del segundo. Esperado: cada importación en su propia carpeta.

**Comprobación.** Reproducido con dos informe.docx propios (imagen roja y azul) y el mismo --extract-media: ambos Markdown apuntan a informe-media/media/rId20.png, cuyo md5 pasa del de la roja al de la azul. Por código, la carpeta depende solo de completeBaseName en mediaDirFor (pandocimport.cpp) y en la ruta alternativa imported-media/<nombre> (mainwindow.cpp:1038), y nadie mira si ya existe. El caso corriente es reimportar una versión nueva en la misma carpeta; también chocan informe.docx e informe.odt si coinciden los nombres internos de las imágenes (no probado). El primer documento, ya guardado, enseña otras imágenes sin aviso. No es alta porque se recupera si se conserva el original.

**Arreglo propuesto.** Si la carpeta de medios ya existe y no está vacía, usar un nombre libre (informe-media-2...). En la ruta alternativa, añadir un identificador de la carpeta de origen o un QUuid.

### 267. [CORREGIDO] En Windows, abrir un Markdown con una imagen en una ruta de red conecta con ese servidor sin preguntar

**Gravedad:** media · **Dónde:** `src/editor/imageobject.cpp:33`

**Caso.** Un .md con `![x](//servidor/r/x.png)` o `![y](file:///%2Fservidor/r/y.png)`: solo con abrirlo el programa intenta leer `//servidor/r/x.png`. En Windows eso es una conexión SMB, que envía las credenciales de red del usuario y puede bloquear la ventana mientras espera. La vista previa HTML ya lo impide; el Markdown no.

**Comprobación.** Reproducido abriendo el .md en MainWindow con un QAbstractFileEngineHandler propio: con solo abrirlo se piden repetidamente //servidor/r/x.png y //servidor/r/y.png, tanto con `//servidor/...` como con `file:///%2Fservidor/...`. Causa: el documento Markdown no tiene loadResource propio, y localFileFor (exportación) llama a QFileInfo::exists sin filtro. La vista previa HTML sí lo bloquea a propósito con isRegularLocalFile/isNetworkPath. Límite: la conexión SMB y el envío de credenciales solo ocurrirían en Windows y no se han podido ejecutar; lo comprobado es el intento de lectura. No consta en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Aplicar al documento Markdown y a localFileFor el mismo filtro mdhtmlpage::isRegularLocalFile / isNetworkPath antes de tocar el disco.

### 268. [CORREGIDO] Los enlaces a un encabezado con emoji no lo encuentran

**Gravedad:** media · **Dónde:** `src/markdown/htmlanchors.cpp:308`

**Caso.** README corriente: `[Inicio](#-inicio-rápido)` y `## 🚀 Inicio rápido`. Ctrl+clic dice «No se encuentra «-inicio-rápido» en este documento». GitHub quita los emoji del ancla. Con ✨ sí funciona, porque está en el plano básico. En LaTeX el enlace tampoco tendrá destino, porque usa la misma búsqueda.

**Comprobación.** Reproducido: `## 🚀 Inicio rápido` con #-inicio-rápido da -1 en findTarget y en findTargetInSource (headingSlug devuelve '🚀-inicio-rápido'); `## Uso 📦` con #uso- igual. `## ✨ Features` funciona en ambas. Causa: headingSlug conserva todo suplente (c.isSurrogate()) y folded(), la búsqueda aproximada, tampoco lo quita. CLAUDE.md declara que el encabezado se busca 'como lo enlaza GitHub', y GitHub quita los emoji (conocimiento previo, no consultado). En LaTeX, exportlatex.cpp:137 usa el mismo findTarget, así que el enlace sale sin destino (por lectura). Es un patrón muy corriente en README.

**Arreglo propuesto.** Recorrer por puntos de código (toUcs4) y conservar solo letras, cifras, marcas, '-' y '_', también fuera del plano básico; los emoji (So/Sk) y el U+200D se descartan.

### 269. [CORREGIDO] «Volver» lleva al final del documento si entretanto se ha editado en el panel de código

**Gravedad:** media · **Dónde:** `src/app/mainwindowinput.cpp:676`

**Caso.** Cursor en «par dos», seguir `#fin`, pasar a vista dividida (o de fuente), escribir algo en el código, volver a la visual y pulsar Alt+←. El cursor queda al final del documento en vez de en «par dos».

**Comprobación.** Reproducido con las acciones reales (Seguir enlace, vista dividida y vista de fuente, Volver). Con el origen en el bloque 2 y salto a #fin: sin editar el código vuelve al bloque 2; tras teclear en el panel de código, tanto en vista dividida como en fuente completa, vuelve al último bloque («zz»). Entrar y salir de esas vistas sin editar no lo provoca. Causa: goBack (mainwindowinput.cpp, ~676) da por hecho que al recargar los cursores se van a 0 y solo entonces usa place.position; commitSourceToDocument llama a setMarkdown y los QTextCursor guardados quedan al final, con posición > 0, así que se usa la posición mala. El comentario del código contradice lo que ocurre. No se pierde nada, solo se va al sitio equivocado. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** No fiarse de place.cursor si el documento se ha reescrito: anotar un contador de recargas en EditorStack (o vaciar el cursor en setBodyMarkdown y al cargar) y usar entonces place.position.

### 270. [CORREGIDO] Con un tema oscuro, la vista previa de impresión muestra el texto casi blanco sobre blanco

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:361`

**Caso.** Tema GitHub Dark o Solarized Dark, Archivo > Vista previa de impresión. Obtenido: el título y los párrafos se pintan con el color de texto del tema (#e6edf3, #eee8d5) y no se leen; solo salen negros los elementos de lista. Pasa con y sin números de página. Esperado: tinta negra, como en el PDF (el CHANGELOG lo da por corregido).

**Comprobación.** Sonda propia (papel.cpp) por ExportController::printPreview() real, con GitHub Dark. Título, párrafo y celdas salen casi blancos sobre el papel blanco, con y sin números de página; con el tema Claro salen oscuros. Solo el elemento de lista sale negro. Con números, también el pie 1 / 1 sale en gris muy claro. El PDF escrito a archivo en la misma sonda (con el tema Claro) sale bien, y nada indica que el papel impreso falle: el defecto visto es de la vista previa. La explicación del QPicture (el lápiz negro por defecto no se graba y se usa el del widget) encaja con lo visto, pero no la he comprobado por separado. No está en ERRORES-DETECTADOS.md; el CHANGELOG solo da por corregida la rama con números del PDF.

**Arreglo propuesto.** En printPreview(), poner Text y WindowText en negro en la paleta de QPrintPreviewWidget, de su QGraphicsView y del viewport de esta.

### 271. [CORREGIDO] Las tablas no tienen ningún borde, ni en pantalla ni en el papel

**Gravedad:** media · **Dónde:** `src/editor/editorstack.cpp:664`

**Caso.** Abrir un documento con una tabla `| A | B |`. styleTables le pone borde sólido de 1 px, pero con setBorderCollapse(true) Qt solo dibuja los bordes que tenga el formato de cada celda, y nadie los pone. Obtenido: columnas de texto sueltas, sin una sola línea. Esperado: la rejilla que describe el comentario del código («un solo trazo entre celdas, no doble»).

**Comprobación.** Capturas propias del editor y del PDF, con tabla cargada desde un .md: ninguna línea. Prueba mínima con Qt solo y el mismo QTextTableFormat que pone styleTables: colapsado sin borde de celda, 0 píxeles del color del borde; sin colapsar, 432; colapsado con borde en cada celda, 207. Causa: setBorderCollapse(true) en editorstack.cpp:668 hace que Qt ignore el borde de la tabla y dibuje solo el de las celdas, que nadie pone. El comentario del código y el de insertcontroller.h ('aplicarle borde visible') muestran que la rejilla es lo previsto. Es solo presentación: el Markdown no se altera.

**Arreglo propuesto.** Con el borde colapsado, poner además el borde a cada celda (QTextTableCellFormat::setBorder, setBorderStyle y setBorderBrush), también al insertar filas y columnas. O dejar setBorderCollapse(false). Añadir una prueba que mire píxeles.

### 272. [CORREGIDO] Con los números de página desactivados, el PDF los sigue llevando y corta las imágenes anchas

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:271`, `src/export/exportcontroller.cpp:281`

**Caso.** Desmarcar Ver > Números de página al imprimir y exportar a PDF un documento con una imagen de 1600x300. Obtenido: la imagen se acota al ancho imprimible de la página, pero QTextDocument::print() añade márgenes propios de 2 cm, así que empieza 2 cm más adentro y su lado derecho queda fuera de la hoja. Esperado: imagen entera.

**Comprobación.** PDF propio con writePdf y printPageNumbers=false, imagen de 1600x300 con franja roja de 100 px a la derecha: la franja desaparece entera. Con números sí se ve. Causa: clampImagesToWidth usa pageRect().width() (9582 a 1200 ppp), pero QTextDocument::print() añade 2 cm de margen a cada lado al no tener el documento tamaño de página. Ocurre solo con la opción desactivada, que no es lo de serie. Añadido al informe: en la rama con números queda un resto del mismo fallo, porque tampoco se descuenta el documentMargin (4 px, 50 unidades a 1200 ppp, cerca de 1 mm) y ese milímetro derecho se recorta. Al arreglarlo hay que descontar también ese margen; usar paintPaginated(false) sin más no lo quita.

**Arreglo propuesto.** En la rama sin números, usar paintPaginated(printer, doc, false), que ya existe, o descontar los 2 cm de cada lado en el ancho que se pasa a clampImagesToWidth.

**También visto como:** Con «Números de página» desactivado, el PDF y la impresión siguen llevando número de página.

### 273. [CORREGIDO] En el modo foco, la línea no se centra al escribir al final del documento

**Gravedad:** media · **Dónde:** `src/editor/editorstack.cpp:1184`

**Caso.** Activar el modo foco y escribir al final de un documento largo, que es el uso normal. Obtenido: la línea activa queda pegada al borde inferior, porque la barra de desplazamiento no pasa de su máximo. Esperado, según el manual: «la línea activa queda a media altura, en lugar de irse pegando al borde inferior».

**Comprobación.** Sonda propia: tras escribir 10 líneas al final de un documento de 80 párrafos con modo foco, el cursor queda en y=565 de 578. centeredScrollValue acota a [mínimo, máximo] y nada reserva espacio bajo el texto. El manual promete justo lo contrario ('en lugar de irse pegando al borde inferior'), y escribir al final es el uso principal. No figura como limitación en CLAUDE.md ni en ERRORES-DETECTADOS.md. No se pierde nada: la línea sigue visible y el atenuado funciona.

**Arreglo propuesto.** Con el modo foco activo, reservar media altura de la vista bajo el texto (por ejemplo, el margen inferior del marco raíz, sin que entre en el historial de deshacer) y recalcularlo al cambiar el tamaño de la ventana.

### 274. [CORREGIDO] En el modo foco se atenúa también la celda de la tabla en la que se escribe

**Gravedad:** media · **Dónde:** `src/editor/editorstack.cpp:935`

**Caso.** Modo foco con el cursor en una celda. Obtenido: la tabla entera se ve apagada, incluida la celda del cursor, y no queda nada nítido en la página. Esperado: destacar la celda (o la fila). Un cursor que empieza fuera de la tabla y acaba dentro se extiende a toda ella.

**Comprobación.** Sonda propia con una tabla de 3x2 y el cursor en 'celda2' (posición 22, longitud 7): los tramos atenuados resultan 0-43 y 10-52, y ambos cubren la celda. En la captura todo el documento sale apagado, incluida la celda activa. Causa: focusDimSelections (editorstack.cpp:935) crea selecciones con un extremo fuera de la tabla y otro dentro, y QTextCursor las extiende a la tabla entera. El manual dice que el párrafo del cursor 'destaca nítido'. Solo presentación, en el editor visual; en la vista de código no hay tablas y no ocurre.

**Arreglo propuesto.** Si el cursor está en una tabla, atenuar por separado lo de antes de la tabla, lo de después, y dentro de ella cada celda distinta de la actual con su propia selección.

### 275. [CORREGIDO] Los iconos de la barra de tabla no cambian con el tema y quedan negros sobre negro

**Gravedad:** media · **Dónde:** `src/editor/editorstack.cpp:161`

**Caso.** Con el cursor en una tabla, pasar de Claro a Oscuro (o que lo haga «Seguir el sistema»). Obtenido: los siete iconos conservan la tinta #1a1a1a sobre los botones #353535 y no se distinguen hasta que se mueve el cursor. Esperado: el color del texto del tema nuevo.

**Comprobación.** Sonda propia con MainWindow y las acciones reales del menú Ver > Tema. Con el cursor en una celda, al pasar de Claro a Oscuro la barra sigue visible con tinta #1a1a1a mientras el texto es #dcdcdc, y los iconos casi no se ven (captura /tmp/claude-1000/s/035853897578/scratchpad/work/ver-r2-pantalla-papel-1/out/barra1.png). Se corrige solo al mover el cursor. Causa: la conexión a themeChanged de editorstack.cpp:161 solo rehace las extraSelections, y updateTableToolbar() solo se llama por cursorPositionChanged, cambios del documento o cambio de vista. El comentario de updateTableToolbar dice que los iconos siguen al tema. Es pasajero, pero la barra queda ilegible hasta mover el cursor. No está en ERRORES-DETECTADOS.md. No probé ni el cambio automático de «Seguir el sistema» ni el cambio de pestaña.

**Arreglo propuesto.** En la conexión a themeChanged, llamar también a updateTableToolbar() tomando la tinta de QApplication::palette(), porque a la del editor aún no le ha llegado. Hacerlo también al activar una pestaña.

### 276. [CORREGIDO] En el PDF y al imprimir, las citas pierden la sangría y los párrafos su separación

**Gravedad:** media · **Dónde:** `src/export/exporters.cpp:447`

**Caso.** Exportar a PDF un documento con párrafos, una cita, un aviso y código. Obtenido: los márgenes de bloque (40 px de la cita, 12 del código, 5 a 16 entre párrafos y encabezados) se toman como puntos del dispositivo a 1200 ppp y casi desaparecen: la cita empieza a 2,4 pt del margen en vez de a unos 30, y todo sale apelmazado. Las listas y las letras sí se escalan. Esperado: las proporciones de la pantalla. Como la barra lateral tampoco se imprime, la cita solo se distingue por un gris muy claro.

**Comprobación.** Medido con pdftotext -bbox sobre PDF escritos por writePdf(exportClone()). Con números: párrafo xMin=23.04, cita y aviso 25.44, código 23.76, listas 53.04. Sin números: 66.30, 68.70, 67.02 y 96.30. Los 40 px de la cita quedan en 2,4 pt (40/1200 de pulgada) en vez de unos 30 pt, y los 12 px del código en 0,72 pt. En pantalla la cita sí sale sangrada a la altura de las listas (out/win.png y out/M1.png de mi carpeta). Causa: Qt escala al dpi del dispositivo las letras, las listas y las imágenes, pero no los márgenes de QTextBlockFormat, y renderToPrinter no lo compensa. Ocurre en las dos ramas. DEFECTO APARTE visto al medir: en la rama con números (la predeterminada) paintPaginated hace painter.translate(printable.topLeft()), y todo apunta a que el pintor de QPrinter ya parte de la esquina de la zona imprimible. El margen izquierdo y superior se aplicaría dos veces y el derecho y el inferior desaparecen: pageRect empieza en 10 pt y el texto en 23 = 10 + 10 + 3.

**Arreglo propuesto.** En renderToPrinter, antes de maquetar, multiplicar por dpiScale los márgenes de cada bloque (superior, inferior, izquierdo y derecho) del documento que se va a imprimir.

### 277. [CORREGIDO] Al imprimir o exportar una selección, el código sale sin colores

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:303`

**Caso.** Seleccionar todo (o un bloque de código) y Exportar > Selección a PDF. Obtenido: el código sale en negro. Exportando el documento entero sale con colores. Esperado: lo mismo en ambos casos.

**Comprobación.** Ejecutado exportSelectionPdf() real, con el diálogo de archivo respondido. Con todo seleccionado, el bloque de Python sale en negro; el mismo documento exportado entero sale con palabras clave, cadena y comentario en color (out/M1.png, a-num frente a s-todo, y también s-cod). Causa: selectionExportDocument copia el fragmento a un QTextDocument auxiliar sin resaltador, y bakeCodeHighlighting, dentro de cloneForExport, copia block.layout()->formats(), que ahí está vacío. printSelection usa la misma función. Es solo de aspecto, no se pierde texto: está en el límite entre media y baja.

**Arreglo propuesto.** Clonar el documento entero con cloneForExport y borrar del clon lo que queda fuera de la selección, en vez de insertar el fragmento en un documento vacío.

### 278. [CORREGIDO] Al imprimir o exportar una selección, las listas cambian de número y el primer bloque pierde su formato

**Gravedad:** media · **Dónde:** `src/export/exportcontroller.cpp:315`

**Caso.** Con la lista «5. quinto / 6. sexto / 7. séptimo», seleccionar desde «sexto» y Exportar > Selección a PDF. Obtenido: «5. sexto, 6. séptimo». Si la selección empieza a mitad de una cita o de un bloque de código, esa primera línea sale sin su fondo ni su sangría. Esperado: «6. sexto, 7. séptimo» y la cita y el código como tales.

**Comprobación.** Con «5. quinto / 6. sexto / 7. septimo», seleccionar de «sexto» a «septimo» y exportar la selección da «5. sexto / 6. septimo»: el contenido impreso es incorrecto. Causa: el fragmento conserva el start=5 de la lista y su primer elemento pasa a ser el sexto. Seleccionar desde mitad de una cita («alfa de texto») o desde el principio del texto de un bloque de código deja ese primer bloque sin fondo ni sangría; las líneas siguientes del código sí los llevan. Causa: insertFragment no aplica el formato de bloque del primer bloque al insertar en un documento vacío. Matiz: la numeración sale bien si la selección incluye el primer elemento de la lista (probado desde un párrafo anterior hasta «sexto»). La parte de la cita y el código es solo de aspecto; la gravedad la da la numeración.

**Arreglo propuesto.** Lo mismo que para los colores: partir del clon entero y recortar. Para la lista, fijar como inicio el número real del primer elemento (textList()->itemNumber(bloque) + start()).

### 279. [CORREGIDO] Las imágenes anchas dentro de listas, citas o tablas se cortan y tapan la celda de al lado

**Gravedad:** media · **Dónde:** `src/export/exporters.cpp:360`

**Caso.** Una imagen de 1600 px en un elemento de lista (`- texto` y debajo `![](ancha.png)`), y otra en la primera celda de una tabla con texto en la segunda. Obtenido en el PDF: la de la lista pierde su lado derecho; la de la tabla se pinta debajo del texto de la segunda columna, que queda encima del dibujo. Esperado: acotadas al hueco que tienen. En pantalla pasa lo mismo: el texto de la otra celda queda sobre la imagen, y en listas y citas aparece una barra de desplazamiento horizontal.

**Comprobación.** Con una imagen de 1600x200 con franja roja en el borde derecho: en el PDF, la de la lista, la de la cita y la de la tabla pierden ese borde, y el texto de la segunda celda queda pintado encima de la imagen, con números y sin ellos (out/M5.png). En pantalla ocurre lo mismo y aparece una barra horizontal (máximo 80; out/img-win.png). Causa: clampImagesToWidth usa el ancho de toda la página e ImageObject::intrinsicSize el textWidth() entero, sin descontar la sangría ni las columnas. CORRECCIÓN: en el papel también se corta la imagen SUELTA. Sin números pierde toda la franja derecha, porque QTextDocument::print() añade sus propios márgenes y el tope se calcula con pageRect completo. Con números llega hasta el borde físico del papel y pierde parte de la franja, por el doble desplazamiento de paintPaginated descrito en el 1. Por tanto, lo que CHANGELOG.md:556 da por arreglado sigue ocurriendo en parte, y el arreglo debe partir del ancho útil real de cada rama. No se pierde nada del documento guardado.

**Arreglo propuesto.** Descontar del ancho máximo la sangría del bloque (la de su lista más sus márgenes) y, en una tabla, repartirlo entre las columnas. Hacerlo en los dos sitios.

### 280. [CORREGIDO] En el PDF y al imprimir, una imagen más alta que la página se trocea en varias hojas

**Gravedad:** media · **Dónde:** `src/export/exporters.cpp:360`

**Caso.** Una captura de móvil o un diagrama vertical de 400x2400 px. Obtenido: sale cortada en tres trozos en tres hojas y, sin números de página, invade además los márgenes. Esperado: encogida para caber en una hoja, como se hace con el ancho.

**Comprobación.** Una imagen de 400x2400 sale troceada en tres hojas en las dos ramas (out/M4.png). Sin números de página, además, los trozos invaden los márgenes superior e inferior. Causa: clampImagesToWidth solo limita la anchura y la maqueta de Qt no encoge una línea más alta que la página. Matiz: el contenido aparece completo, repartido entre hojas; no se pierde. Encogerla para que quepa en una hoja es lo coherente con lo que ya se hace a lo ancho, aunque no está documentado como intención.

**Arreglo propuesto.** Pasarle también la altura útil de la página (sin el pie) y reducir en proporción si se supera.

### 281. [CORREGIDO] En el manual, el código no crece con el zoom y los enlaces conservan el color del tema anterior

**Gravedad:** media · **Dónde:** `src/widgets/helpdialog.cpp:161`

**Caso.** Subir el zoom y abrir el manual: los fragmentos de código se quedan a 9 pt mientras el texto crece. Abrir el manual con el tema claro y pasar al oscuro: los enlaces del índice siguen en azul oscuro sobre fondo casi negro, y así siguen al cerrarlo y volver a abrirlo, porque la ventana se reutiliza. Esperado: código proporcionado y enlaces del color del tema.

**Comprobación.** Con showHelpDialog() y zoom +8, el visor está a 17 pt y 113 fragmentos de código siguen clavados a 9 pt. Con el manual abierto en tema claro, pasar a Oscuro deja los enlaces en #0a66c2 sobre fondo #232323, cuando el tema pide #5aa0ff; al cerrar y reabrir siguen igual, porque la ventana se reutiliza (out/man2.png). Causa: loadPage llama a setMarkdown sin mdcharfix, que es quien quita el FontPointSize absoluto, y changeEvent solo atiende FontChange. Matiz: por el código, elegir la otra página del índice recarga el documento y tomaría el color nuevo, así que hay salida sin reiniciar (no ejecutado). Los enlaces se leen con dificultad, no desaparecen. Para el tamaño del código, la vía es el zoom normal de la interfaz.

**Arreglo propuesto.** Llamar a mdcharfix::apply sobre el documento tras setMarkdown, y en changeEvent(PaletteChange) volver a poner el color de los enlaces, o recargar la página conservando el desplazamiento.

### 282. [CORREGIDO] El símbolo ℹ️ y los números en tecla obligan a compilar con xelatex un documento corriente

**Gravedad:** baja · **Dónde:** `src/export/latextext.cpp:155`

**Caso.** Exportar «ℹ️ Nota informativa» o «Paso 1️⃣ hola», muy habituales en un README. Obtenido: needsUnicodeEngine=true, cabecera «% Este documento contiene texto en un alfabeto que pdflatex no compone» y aborto con pdflatex. Esperado: tratarlos como los demás emoji (equivalente o descarte contado) y seguir siendo portable.

**Comprobación.** «ℹ️ Nota informativa» y «Paso 1️⃣ hola» dan uni=1 y pdflatex aborta con el \errmessage; el control con 😀 se descarta, se cuenta y compila. Causa: U+2139 es letra (Ll) y U+20E3 es marca (Me), así que needsOtherFont las toma por escritura. Corrección al informe: no es una regresión de compilación. En HEAD pdflatex también fallaba («Unicode character ℹ (U+2139)», «U+20E3»), y sin explicación útil; con HEAD y xelatex faltaba además el signo (1 Missing character) y ahora no falta ninguno. Es una mejora incompleta: un emoji suelto obliga a cambiar de motor, con aviso. Por eso baja.

**Arreglo propuesto.** En needsOtherFont, excluir U+20D0–U+20FF y el bloque Letterlike Symbols (U+2100–U+214F), y añadir ℹ a symbolMap (p. ej. «(i)»).

### 283. [CORREGIDO] En el LaTeX en español, el signo % del código en línea pierde o gana espacios

**Gravedad:** baja · **Dónde:** `src/export/latextext.cpp:189`

**Caso.** Exportar con idioma español «`printf("%d %s", a % b)`». Obtenido en el PDF: el espacio antes de cada % se cambia por uno fino, y aparece uno fino donde no había. En un bloque de código sale bien. Esperado: el código tal cual.

**Comprobación.** Medido con pdftotext -bbox: en \texttt, entre «%d» y «%s» quedan 1,8 pt frente a 5,6 pt en el Verbatim del mismo documento, y aparecen 1,8 pt entre la comilla y «%d» donde no había nada. Causa: babel-spanish redefine `\%` como \es@sppercent (\unskip más un espacio fino), y special() usa `\%` también en Place::Code. Matiz: los espacios no desaparecen del todo («%n %d» sale con uno fino, no pegado como dice el título) y el código se sigue leyendo; solo ocurre con babel en español. Por eso baja. En Place::Code valdría `\symbol{37}`; `\spanishplainpercent` lo quitaría también de la prosa.

**Arreglo propuesto.** En Place::Code escribir `\char`\%{}` o `\symbol{37}`; o añadir al preámbulo español la opción que deja el % sin espacio.

### 284. [EN PARTE] En el LaTeX, el texto de las celdas se solapa en las tablas con muchas columnas

**Lo que queda.** si una celda combinada abarca la primera columna y otras, la tabla no se reparte y sigue como antes, porque su texto no se puede dividir. Solo pasa con tablas traídas de páginas web.

**Gravedad:** baja · **Dónde:** `src/export/exportlatex.cpp:311`

**Caso.** Un cuadrante mensual de 31 días más el nombre, o una tabla de 30 columnas. Obtenido: el ancho de cada columna menos 2\tabcolsep (12 pt) queda en casi nada, y las celdas se montan unas sobre otras. Esperado: legible.

**Comprobación.** Reproducido con sonda propia: setMarkdownWithExtensions sobre el .md, toLatex sobre el documento original con ruta de salida (la misma función a la que llama ExportController), dos pasadas de pdflatex y PDF rasterizado para mirarlo. Todos compilan sin errores.

Causa: columnsOf() (exportlatex.cpp, desde la línea 311) reserva kGap=2.3 letras por columna y reparte las 82 de kSmallLine. Con muchas columnas, left = 82 - 2.3*n deja muy poco (unas 8 letras para 32 columnas), y Columns::width() escribe \dimexpr part\linewidth-2\tabcolsep. Con 32 columnas, part es 0.030-0.033 y, una vez restados los 12 pt fijos de \tabcolsep, no queda ancho útil para el texto. Además longWord tiene un mínimo de 3 letras, así que el trozo más corto que se deja sin partir ya no cabe. No se reduce \tabcolsep ni se baja de \footnotesize.

Resultados (columna de nombre más N columnas):
- N=12, una letra por celda: bien, 0 Overfull.
- N=16: 27 Overfull, legible, sin solape.
- N=20: 63 Overfull, la primera columna queda casi pegada a la segunda, aún legible.
- N=24: 102 Overfull, la primera columna ya toca o pisa la segunda ('Tur1', 'Ana8,').
- N=31: 133 Overfull, 'Tur' y 'Ana' quedan montados sobre la columna 1, y la tabla sobresale algo por la derecha.
- 30 columnas con 'colN'/'datoN': todas las celdas se montan con la vecina ('colcolcol...', 'datdatdat...').

Correcciones al informe: (1) en el cuadrante de 31 días con una letra por celda lo que se solapa es la primera columna con la segunda; las demás se distinguen bien en la imagen. El 'AnaMMMM...' sale de la extracción de texto, no de lo que se ve. El solape general solo aparece con celdas de 3 letras o más. (2) El umbral de unas 24 columnas es correcto. (3) Relacionado y con menos columnas: una tabla de 13 (Año más 12 meses) con cifras de 4 dígitos no se solapa, pero parte cada número en dos líneas ('123' / '4').

Caso mínimo: tabla de 30 columnas con cabeceras col0..col29 y una fila dato0..dato29. No figura en ERRORES-DETECTADOS.md ni entre las limitaciones de CLAUDE.md. Gravedad baja: tabla poco habitual, el .tex compila y conserva todo el texto. No comprobé la afirmación sobre cómo salía con HEAD.

**Arreglo propuesto.** Con más de unas 12 columnas, reducir \tabcolsep (p. ej. a 2pt) y la letra (\scriptsize o \tiny) dentro del mismo grupo, o girar la página.

### 285. [CORREGIDO] En el DOCX, el segundo párrafo y el código de un elemento de lista salen sin sangría

**Gravedad:** baja · **Dónde:** `src/export/exportdocx.cpp:363`

**Caso.** `- item`, línea en blanco, `  segundo párrafo` y un bloque de código sangrado. Obtenido: el párrafo y el código, al margen, como si la lista hubiera acabado. Esperado: sangrados bajo el elemento.

**Comprobación.** `- item`, párrafo `segundo` y bloque de código dentro del elemento, y `- otro`: en el DOCX `segundo` sale sin pPr y el código solo con sombreado, los dos al margen, y luego sigue la viñeta. DocxWriter no lee nunca bf.indent(). Es cosmético: no falta texto. El ODT tiene el mismo defecto. En HTML Qt escribe el `<p>` dentro del `<ul>` pero fuera del `<li>`, así que ahí sí queda sangrado al verlo.

**Arreglo propuesto.** Traducir bf.indent() a `w:ind w:left` en los párrafos y el código que no son un elemento de lista.

### 286. [CORREGIDO] En el DOCX, el código sale sin colores

**Gravedad:** baja · **Dónde:** `src/export/exportdocx.cpp:317`

**Caso.** Exportar a DOCX un documento con un bloque de C++ coloreado. Obtenido: todo negro. Esperado: colores como en HTML, PDF y ODT; CHANGELOG.md:760 y CLAUDE.md lo dan por hecho.

**Comprobación.** Comprobado con MainWindow real (openPathInTab + ExportController::exportClone + writeDocx) y el resaltador activo. El clon lleva los colores (int=#0000ff, "cad"=#a31515), pero word/document.xml tiene cada línea de código en un solo run, únicamente con w:rFonts, y ningún w:color w:val en todo el documento. Causa: la rama isCodeLine de exportdocx.cpp:317 usa block.text() y descarta los formatos. También se pierden la negrita y la cursiva del resaltado. CHANGELOG.md:760 dice literalmente que DOCX sale coloreado. No consta en ERRORES-DETECTADOS.md. Caso mínimo: un bloque ```cpp con `int x = 1; // com`.

**Arreglo propuesto.** Recorrer los fragmentos del bloque de código y emitir `w:color` y `w:b` según su formato.

### 287. [CORREGIDO] En el EPUB, las líneas de los bloques de código salen demasiado separadas

**Gravedad:** baja · **Dónde:** `src/export/exportepub.cpp:212`

**Caso.** Un bloque de cuatro líneas de Python exportado a EPUB. Obtenido: cada línea con un hueco grande encima y debajo. Esperado: interlineado normal.

**Comprobación.** Comprobado: content.xhtml lleva un <pre> por línea (Qt) y epubStyleCss pone padding: 0.6em a cada uno, unos 1,2em extra entre líneas. Renderizado en Chromium, el paso entre líneas de código es de unos 29 px, frente a los aproximadamente 18 de la letra. Los estilos en línea de Qt anulan los márgenes, pero no el relleno. El fondo queda continuo y el texto intacto: es solo estético. El export HTML no tiene esa hoja de estilo.

**Arreglo propuesto.** Unir los `<pre>` seguidos de un mismo bloque en uno solo, o dejar el relleno vertical a cero.

### 288. [CORREGIDO] El título y el idioma se leen mal de unos metadatos corrientes al principio del documento

**Gravedad:** baja · **Dónde:** `src/export/exporters.cpp:151`

**Caso.** `author:\n  name: X\n  title: Doctor\ntitle: Bueno` da el título «Doctor»; `title: >-` con el texto debajo da «>-»; `title: Mi doc # comentario` incluye el comentario; `title: 'It''s'` queda con dos apóstrofos y `"Un \"q\""` con las barras; una línea sangrada `  Lang: algo` de un resumen se toma por el idioma. Ese título va a la portada del DOCX, al EPUB, al HTML y a los datos del PDF.

**Comprobación.** Sonda propia por la vía real (DocumentIo::loadFromString, frontMatter() y frontMatterValue()): `author:/  title: Doctor/title: Bueno` da «Doctor»; `title: >-` da «>-»; `title: Mi doc # comentario` conserva el comentario; `'It''s'` queda «It''s»; `"Un \"q\""` conserva las barras; `"A: b" # c` conserva además las comillas. `abstract: |/  Lang: algo/lang: fr` da idioma «algo», y languageForCode cae a «en». Causa: la expresión `(?im)^[ \t]*clave[ \t]*[:=]...` de exporters.cpp:151 admite sangría y mayúsculas, toma la primera coincidencia y solo quita las comillas de los extremos. ExportController::exportTitle() lo pasa a los exportadores y pdfDocumentInfo() a los datos del PDF. Matices: el idioma solo es el valor propuesto en el diálogo de exportación, así que se puede corregir a mano. También lo lee spellcontroller.cpp:105-107 para elegir el diccionario, cosa que el informe no dice. El archivo .md no se altera. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Aceptar solo claves sin sangría, quitar el comentario final si no hay comillas, deshacer los escapes y leer los bloques `>` y `|`.

### 289. [CORREGIDO] En el EPUB hay identificadores repetidos y el índice salta a otro sitio si el documento tiene anclas como «sec1»

**Gravedad:** baja · **Dónde:** `src/export/exportepub.cpp:92`

**Caso.** `<a id="sec1"></a>` en un párrafo y después `# Capítulo`. Obtenido: dos `id="sec1"`; la entrada del índice del libro apunta a los dos, y el lector salta al primero, que no es el capítulo. Esperado: identificadores únicos.

**Comprobación.** Sonda propia: `Texto <a id="sec1"></a> uno`, `# Capitulo`, `## Dos`, cargado con mdrender y pasado por cloneForExport y writeEpub. content.xhtml sale con `<a id="sec1"></a>` en el párrafo y `<h1 id="sec1">`, y nav.xhtml y toc.ncx apuntan a `content.xhtml#sec1`. Un id repetido no es válido en XHTML/EPUB 3, y el salto va al primero, que no es el capítulo (esto último no se probó en un lector). Causa: epubAnchorHeadings (exportepub.cpp:92) numera `secN` sin mirar los identificadores del cuerpo, y writeEpub convierte después `<a name=` en `<a id=`. Solo falla si el ancla del usuario se llama exactamente `secN` con N no mayor que el número de encabezados.

**Arreglo propuesto.** Usar un prefijo propio poco probable, o saltarse los identificadores que ya estén en el cuerpo.

### 290. [CORREGIDO] Una página web exportada a HTML lleva dos títulos

**Gravedad:** baja · **Dónde:** `src/export/exporthtml.cpp:76`

**Caso.** Abrir un .html con `<title>P</title>` y exportarlo a HTML. Obtenido: dos elementos `<title>` en la cabecera. Esperado: uno.

**Comprobación.** Sonda propia: una página con `<title>P</title>`, cloneForExport y toHtmlDocument con título dan una cabecera con dos `<title>`. Causa: toHtmlDocument (exporthtml.cpp:76) inserta el suyo sin mirar si toHtml() ya escribió el de metaInformation(DocumentTitle), que clone() conserva. En el programa ocurre siempre que la página tenga título, porque exportTitle() devuelve ese mismo metadato. Matiz: por eso los dos títulos son iguales y el navegador usa el primero, así que no se ve nada raro; el único efecto es HTML no válido. No afecta a «Copiar como HTML», que pasa título vacío, ni a los documentos Markdown, donde no se vio que Qt ponga ese metadato.

**Arreglo propuesto.** Fijar el título con setMetaInformation en el clon, o sustituir el que haya en lugar de añadir otro.

### 291. [CORREGIDO] Un bloque de código que empieza por líneas en blanco las pierde al abrir, o desaparece si no tiene más

**Gravedad:** baja · **Dónde:** `src/markdown/codeblock.cpp:118`

**Caso.** ```` ``` ```` / línea en blanco / `  a` / ```` ``` ````. Obtenido: ```` ``` ```` / `  a` / ```` ``` ````. Dentro de una lista (`- ```` / en blanco / `  a`) sí se conserva. Esperado: igual que en el archivo.

**Comprobación.** Ocurre, pero el alcance del informe es incorrecto: solo si el bloque de código es lo primero del documento. ```` ``` ```` / en blanco / `  a` al principio pierde la línea en blanco, y si hay varias iniciales se pierden todas. Con un párrafo, un encabezado u otro bloque de código delante (`T` / en blanco / ```` ``` ```` / en blanco / `  a`) se conservan y el archivo queda igual, también con lenguaje y con dos en blanco. En el caso inicial el documento cargado tiene solo el bloque [a] y el protegido es correcto, así que se pierde en la lectura de Qt, al insertar en el documento aún vacío. El arreglo propuesto valdría, pero solo hace falta para el primer bloque.

**Arreglo propuesto.** Poner también kFenceLine en la primera línea del bloque cuando está vacía y hay más código detrás; numberFences ya lo retira.

**También visto como:** Un bloque de código que se queda con dos líneas vacías desaparece si le sigue otro.

### 292. [CORREGIDO] Dos saltos de línea forzados seguidos parten el párrafo en dos

**Gravedad:** baja · **Dónde:** `src/markdown/hardbreaks.cpp:131`

**Caso.** `a\` / `\` / `b` (un párrafo con una línea vacía dentro). Obtenido: `a` / en blanco / `b`, dos párrafos. Lo mismo al pulsar Mayús+Intro dos veces en el editor. Esperado: `a\` / `\` / `b`, que CommonMark admite y el archivo ya traía.

**Comprobación.** Confirmado solo en parte: vale para lo que ya venía en el archivo, no para Mayús+Intro.

Comprobado: con DocumentIo::load, una edición y write, `a\` / `\` / `b` se guarda como `a` / en blanco / `b`. También cambia `a  ` / `\` / `b`. markdown-it y pandoc dan UN párrafo con dos <br> para el original, así que el archivo cambia de estructura sin avisar. No se pierde texto y la segunda vez es estable.

Causa: mdhardbreak::normalize (hardbreaks.cpp), rama `!list && count > 1` -> insertBlock().

Corrección al informe: el caso tecleado (Mayús+Intro dos veces, reproducido con eventos de teclado) es una decisión deliberada, no un fallo. El comentario dice «una línea en blanco es el final del párrafo», y tst_realdocuments::typedBreaks lo fija: «dos seguidos» -> `a\n\nb`; «dos seguidos en una lista» -> un solo salto. El arreglo propuesto, tal cual, rompería ese test. Habría que limitarlo a los saltos que llevan BackslashProperty, es decir, los que venían del archivo.

Caso no citado en el informe: en una lista, `- a\` / `  \` / `  b` pierde uno de los dos saltos (sale `- a\` / `  b`).

**Arreglo propuesto.** Escribir los saltos seguidos con la forma de barra invertida (`\` sola en la línea) en vez de abrir un bloque nuevo.

### 293. [CORREGIDO] El título de un enlace partido en dos líneas junta las dos palabras

**Gravedad:** baja · **Dónde:** `src/markdown/linktargets.cpp:199`

**Caso.** `[a](u "c` y, en la línea siguiente, `d") e` -> `[a](u "cd") e`. Esperado: `"c d"`.

**Comprobación.** Reproducido con DocumentIo: `[a](u "c` + salto + `d") e` -> `[a](u "cd") e`. Con el título en una sola línea se conserva. Un título puede ocupar varias líneas en CommonMark, y pandoc lo lee con el salto. En memoria el toolTip es correcto (`c\nd`): se pierde al guardar, donde el salto se quita sin poner un espacio. Pasa también en las imágenes (`![a](u "c\nd")` -> `"cd"`), cosa que el informe no dice. Poco habitual y solo afecta al título: baja.

**Arreglo propuesto.** En mdlink::protect, cambiar por un espacio el salto que cae dentro de un título.

### 294. [CORREGIDO] Al guardar se añade una barra a un signo que va detrás de código o de un enlace al principio del párrafo

**Gravedad:** baja · **Dónde:** `src/markdown/literalescapes.cpp:115`

**Caso.** `` `i`+1 `` -> `` `i`\+1 ``; `` `a`- b `` -> `` `a`\- b ``; `[1](u). b` -> `[1](u)\. b`. Se ve igual, pero el archivo cambia sin haber editado nada. Un texto escrito en el editor se guarda sin barra la primera vez y con ella la segunda.

**Comprobación.** Reproducido con DocumentIo: `` `i`+1 `` -> `` `i`\+1 ``, `` `a`- b `` -> `` `a`\- b ``, `[1](u). b` -> `[1](u)\. b`. También se confirma que tecleado se guarda sin barra la primera vez y con ella tras reabrir. El resultado es estable y se ve igual. Correcciones: (1) hay dos causas. Tras código la barra la pone Qt: setMarkdown y toMarkdown a secas dan ya `` `a`\- b `` (también con `#`). Tras un enlace o una negrita que empieza el párrafo (`[1](u). b`, `[1](u)) b`, `**1**. b`) Qt solo NO la pone (comprobado con el primero y el último); encaja con startRe en appendAmbiguous (literalescapes.cpp, hacia la línea 115), que mira el texto plano del bloque (`1. b`) sin contar que delante irá `[` o `**`. El informe se equivoca al decir que appendAmbiguous no interviene. (2) Con código no hace falta estar al principio del párrafo: `` x `a`- b `` también gana la barra. El arreglo tiene que cubrir las dos causas.

**Arreglo propuesto.** Al restaurar, quitar la barra de `-`, `+`, `.` y `)` cuando delante, en la misma línea, haya texto que no sea sangría o prefijo y la barra no venga de kBackslash.

### 295. [CORREGIDO] Deshacer un formato aplicado a una selección exige pulsar Ctrl+Z dos veces

**Gravedad:** baja · **Dónde:** `src/editor/formatcontroller.cpp:41`

**Caso.** Seleccionar `dos`, Ctrl+B, Ctrl+Z: la negrita sigue. Hace falta un segundo Ctrl+Z. Igual con todos los formatos de carácter y al quitarlos.

**Comprobación.** Reproducido: seleccionar `dos`, Ctrl+B deja 2 pasos de deshacer; tras un Ctrl+Z sigue `**dos**` y hace falta el segundo. Causa: mergeCharFormatOnSelection aplica el formato dos veces a la misma selección (cursor.mergeCharFormat y m_editor->mergeCurrentCharFormat), sin un bloque de edición común. Solo se ha ejecutado con negrita; los demás formatos de carácter pasan por la misma función. Gravedad correcta.

**Arreglo propuesto.** Con selección, llamar solo a uno de los dos, o meterlos en un mismo beginEditBlock/endEditBlock.

### 296. [CORREGIDO] Deshacer la inserción de una tabla o un aviso exige pulsar Ctrl+Z dos veces

**Gravedad:** baja · **Dónde:** `src/editor/insertcontroller.cpp:322`

**Caso.** Insertar > Tabla (o Admonición) y Ctrl+Z: el primero no cambia nada visible, porque solo deshace el borde de la tabla o el color del aviso.

**Comprobación.** Reproducido en ambos. Tabla: el primer Ctrl+Z deja la tabla en el Markdown y solo deshace el borde; el segundo la quita. Admonición: el primero deja `> [!NOTE]` y el segundo la quita. Causa: styleTables() (por la señal tableInserted) y mdadmonition::renderAdmonitionsInDocument editan el documento después de endEditBlock, en un paso aparte. Como control, insertar una regla horizontal se deshace de una vez. Gravedad correcta.

**Arreglo propuesto.** Usar cursor.joinPreviousEditBlock() para el estilo, o aplicarlo antes de cerrar el bloque de edición.

### 297. [CORREGIDO] Pulsar viñetas sobre una lista de tareas quita la lista en vez de dejarla con viñetas

**Gravedad:** baja · **Dónde:** `src/editor/formatcontroller.cpp:183`

**Caso.** `- [x] uno` / `- [ ] dos`: el botón de viñetas sale sin marcar (solo lo está el de tareas); al pulsarlo quedan dos párrafos sueltos.

**Comprobación.** Reproducido: en `- [x] uno`/`- [ ] dos` la acción de viñetas está sin marcar y la de tareas marcada; al pulsar Viñetas quedan dos párrafos sueltos, sin lista y sin el estado de las casillas. applyList compara solo style()==ListDisc y no mira el marcador, en contra de updateActions, cuyo comentario dice que una lista de tareas «marca solo tareas, no viñetas». «Numerada» sobre las mismas tareas sí conserva las casillas. Se deshace en un paso.

**Arreglo propuesto.** En applyList, si el bloque lleva marcador de tarea y se pide ListDisc, quitar solo el marcador.

### 298. [CORREGIDO] Citar un elemento de en medio de una lista añade una línea vacía a la cita

**Gravedad:** baja · **Dónde:** `src/editor/blockconstructs.cpp:111`

**Caso.** `- uno`, `- dos`, `- tres`, cursor en `dos` y Cita. Aparece un párrafo vacío citado encima de `dos`, y se guarda `> `, `> `, `> - dos`. Al reabrir y guardar cambia otra vez.

**Comprobación.** `- uno`, `- dos`, `- tres` con Cita en `dos` guarda `> `, `> `, `> - dos`; al reabrir, el párrafo vacío desaparece y el Markdown cambia. También pasa al citar una lista entera que va detrás de un párrafo. Si se cita el primer elemento al principio del documento no ocurre. Causa: en BlockConstruct::toggle queda un bloque vacío tras removeSelectedText, insertFragment no lo une con un primer bloque que es elemento de lista, y luego se le pone la cita. No se pierde texto.

**Arreglo propuesto.** Si el fragmento empieza por una lista, borrar el bloque vacío que queda delante, o cambiar solo el formato de los bloques como hace toggleInPlace con las tablas.

### 299. [CORREGIDO] Capitalizar pone mayúsculas tras un apóstrofo, una cifra o una tilde separada

**Gravedad:** baja · **Dónde:** `src/markdown/texttransform.cpp:29`, `src/markdown/texttransform.cpp:30`

**Caso.** `I don't know l'amour`, Capitalizar. Resultado: `I Don'T Know L'Amour`.

**Comprobación.** mdtext::capitalize da `I Don'T Know L'Amour`. Con apóstrofo tipográfico, `d’or` pasa a `D’Or`, y con tilde combinante (e + U+0301), `éte` pasa a `ÉTe`. Causa: cualquier carácter que no sea letra reinicia la palabra. Los tests solo fijan ese comportamiento para el guion y el paréntesis, no para el apóstrofo. `L'Amour` es discutible, porque en francés e italiano se admite como título; `Don'T` y la marca combinante son errores claros.

**Arreglo propuesto.** No reiniciar la palabra con ' o ’ entre dos letras, ni con marcas combinantes, o usar QTextBoundaryFinder.

**También visto como:** Capitalizar pone en mayúscula lo que sigue a un apóstrofo, una cifra o una tilde combinada.

### 300. [CORREGIDO] Ordenar una tabla por una columna de fórmulas en dos alturas no hace nada

**Gravedad:** baja · **Dónde:** `src/editor/tablecontroller.cpp:141`

**Caso.** Columna con $\frac{3}{2}$, $\frac{1}{2}$ y $\frac{2}{2}$; Ordenar > Ascendente: se queda como estaba y sin aviso, porque la clave de todas es la cadena vacía. Lo mismo con una columna de imágenes.

**Comprobación.** Sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-tablas-2/p.cpp) con MainWindow, DocumentIo::load y TableController::sortByColumn. Con $\frac{3}{2}$, $\frac{1}{2}$, $\frac{2}{2}$ el orden no cambia ni ascendente ni descendente. Con ![c], ![a], ![b] (probado solo en ascendente) tampoco. Causa: la clave es toPlainText() sin los U+FFFC, así que un objeto 2D o una imagen dan clave vacía; todas empatan y se sale por '!changed' sin aviso. Las fórmulas inline ($x^3$, $x^1$, $x^2$) sí se ordenan. No se pierde nada. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Formar la clave con el TeX (MathTexProperty) de cada fórmula y el texto alternativo de cada imagen.

### 301. [CORREGIDO] La negrita de parte de una celda de cabecera se pierde al abrir y guardar

**Gravedad:** baja · **Dónde:** `src/markdown/tablescan.cpp:110`

**Caso.** «|**Nota:** texto|b|» se guarda como «|Nota: texto|b|», y «|***c***|» como «|*c*|». Solo se conserva si la negrita ocupa la celda entera, aunque ERRORES-DETECTADOS.md dice que la que venía en el archivo sí se conserva.

**Comprobación.** Reproducido con DocumentIo: '|**Nota:** texto|b|' pasa a '|Nota: texto|b|'; '|**A** b|' a '|A b|'; '|***c***|' a '|*c*|'; '|a **b**|' a '|a b|'; '|**a** **b**|' a '|a b|'; '|a **`c`**|' a '|a `c`|'; '__a__ b' también la pierde. '|**f**|' y '|__a__|' (celda entera) se conservan, y en un encabezado '# a **b** c' también. Causa: boldRe en mdtablescan::markHeader solo marca la celda si '**' la abre y la cierra, y excluye '***'. No es lo ya anotado como [PENDIENTE], que es la negrita puesta a mano; ahí se afirma que 'la que venía en el archivo sí se conserva', y aquí no se cumple. Baja: no se pierde texto y la cabecera se ve en negrita igualmente.

**Arreglo propuesto.** Marcar cada tramo ** de la celda (kBoldHeader al abrir y otra marca al cerrar), o aplicar ExplicitBoldProperty por tramos.

### 302. [CORREGIDO] Una raíz sin llaves seguida de un emoji o una letra especial muestra un carácter roto

**Gravedad:** baja · **Dónde:** `src/math/mathlayout.cpp:248`

**Caso.** `$\sqrt 𝑥$` o `$\sqrt 😀$` (letra matemática del plano astral): bajo la raíz sale un carácter de sustitución y otro fuera.

**Comprobación.** `\sqrt 😀` y `\sqrt 𝑥` pintan un signo de sustitución bajo la raíz y otro fuera; `\sqrt{𝑥}` sale bien. Causa: en makeSqrt, `radTex = QString(tex.at(k)); i = k + 1;` toma media pareja UTF-16. La rama de detrás de una barra (`else if (i < n) ++i`) hace lo mismo. Es un resto de lo que ERRORES-DETECTADOS.md da por corregido («pares subrogados UTF-16 partidos»), que cambió los demás sitios a takeCharacter. Muy poco habitual, y solo en el dibujo.

**Arreglo propuesto.** radTex = takeCharacter(tex, i).

### 303. [CORREGIDO] Un salto de línea en una fórmula de dos alturas pinta una barra invertida

**Gravedad:** baja · **Dónde:** `src/math/mathlayout.cpp:418`

**Caso.** `$$a \\ \frac{b}{c}$$` se dibuja «a \ b/c». La misma orden en una fórmula en línea da un espacio.

**Comprobación.** `a \\ \frac{b}{c}` se dibuja «a \ b/c», con la barra a la vista. En línea, `a \\ b` da «a   b», porque renderTexAsRuns tiene un caso propio para `\\` que emite un espacio; en buildHList el carácter escapado cae en `atom = glyph(e, font)`. Es una incoherencia entre los dos motores. En LaTeX un `\\` suelto dentro de `$$` tampoco parte bien la línea, así que la entrada es dudosa, pero la barra no debería verse. Detalle de dibujo.

**Arreglo propuesto.** En buildHList, tratar `\\` como espacio, igual que en renderTexAsRuns, o repartir la fórmula en filas.

### 304. [CORREGIDO] El índice de una raíz se sale por arriba e invade la línea anterior

**Gravedad:** baja · **Dónde:** `src/math/mathlayout.cpp:598`

**Caso.** `$\sqrt[3]{x}$`: el 3 se pinta por encima del rectángulo que el objeto pide a Qt, así que invade la línea anterior o queda cortado al principio del documento.

**Comprobación.** Medido: con fuente de 22 pt, la primera tinta de `\sqrt[3]{x}` queda 5 px por encima de la caja de measureFormula (alto 49 px). Con `\sqrt[3]{\frac{a}{b}}` cabe (+3 px), así que solo pasa con radicandos de una línea. El comentario del código dice que el índice queda «dentro de su altura», y no es cierto. Corrección al informe: en el editor real, con la fuente normal, el 3 solo se acerca a los trazos bajos de la línea de arriba; no vi que se cortara. El corte al principio del documento no lo he comprobado.

**Arreglo propuesto.** b.asc = max(rad.asc + gap + t, ascenso real del índice en la posición en que se pinta).

### 305. [CORREGIDO] La negrita aplicada a una fórmula, o la que llevaba al copiarla, se pierde

**Gravedad:** baja · **Dónde:** `src/math/mathclipboard.cpp:112`

**Caso.** Seleccionar una fórmula en `ab $x^2$ cd` y pulsar Negrita: en pantalla está en negrita y se guarda `ab $x^2$ cd`. Copiar y pegar la fórmula de `**$x^2$** y` da `**$x^2$** y$x^2$`.

**Comprobación.** Con MainWindow real. En `ab $x^2$ cd`, seleccionar solo la fórmula y pulsar Negrita da peso de negrita en el documento y se guarda `ab $x^2$ cd`. Con copy()/paste() reales, `**$x^2$** y` da `**$x^2$** y$x^2$` y `**n $x^2$** y` da `… y**n** $x^2$`. Causa: replaceMathWithSentinels solo mira StyleProperty, que se pone al cargar, no la negrita del run; y al copiar, esa propiedad no pasa al HTML. Matiz: si se pone en negrita todo el párrafo sí se guarda `**ab $x^2$ cd**`, porque la fórmula queda dentro de las marcas. Tras reabrir, la fórmula se ve con peso normal, así que la negrita es poco más que simbólica. No es la limitación documentada, que habla de encabezados y cabeceras de tabla.

**Arreglo propuesto.** En replaceMathWithSentinels, sumar a StyleProperty la negrita y el tachado del propio run (la cursiva no, que es la de la fórmula). En addFormulasTo, guardar el estilo de cada entrada junto a su TeX en el formato propio.

### 306. [CORREGIDO] Teclear «- », «# » o «> » delante de una fórmula no crea la lista, el encabezado o la cita

**Gravedad:** baja · **Dónde:** `src/math/formulacontroller.cpp:250`

**Caso.** Párrafo `$x$`: cursor al principio y teclear «- ». Esperado: se convierte en lista, como con cualquier otro texto. Obtenido: queda «- x» como texto y se guarda `\- $x$`.

**Comprobación.** Tecleado con QTest::keyClicks en MainWindow real, con el cursor al principio. Delante de `$x$` y de `$x$ y`, «- », «# », «> » y «1. » se guardan como `\- $x$`, `\# $x$`, `\> $x$` y `1\. $x$`; delante de `x` dan lista, encabezado y cita. Causa: handleMathKeyPress inserta él mismo la tecla en el borde y devuelve true, y handleEditorKeyPress sale antes de applyInputRule. Por lo mismo tampoco llegan los shortcodes `:nombre:` ni applyAutoPair. Corrección: el «(» no sirve de prueba del auto-emparejado, porque delante de `x` tampoco se empareja. Queda la barra de herramientas como alternativa y no se pierde texto.

**Arreglo propuesto.** En el borde, limpiar solo el formato de inserción y devolver false para que sigan los demás manejadores, o llamar a applyInputRule antes que a handleMathKeyPress.

### 307. [CORREGIDO] Una línea con muchos signos de dólar y código en línea deja el programa parado varios segundos

**Gravedad:** baja · **Dónde:** `src/math/mathblocks.cpp:134`

**Caso.** Una línea de 14 000 caracteres con 2000 tramos de código en línea alternados con 2000 `$a` tarda 12,5 s solo en findMath, que se ejecuta al abrir. Con 7000 caracteres, 1,8 s. Hace falta una línea muy larga y cargada, por ejemplo una referencia de variables de shell pegada en un párrafo.

**Comprobación.** Reproducido con sonda propia por la vía real de carga (mdrender::setMarkdownWithExtensions, que pasa por protect -> protectMath -> findMath). Una sola línea con «`b` $a » repetido, sin ningún cierre válido (0 fórmulas), compilada sin optimizar como el build por defecto: 1750 car. 20 ms; 3500 car. 150 ms; 7000 car. 1,19 s; 14 000 car. 9,8 s en findMath y 10,1 s en la carga completa. Al doblar la línea se multiplica por 8: es cúbico. Controles: con solo código o solo `$` en la misma longitud (7000 car.), 0 y 31 ms; con lo mismo repartido en 1000 líneas, 1 ms. Así que hace falta que todo esté en UNA línea.

Causa: matchAt (mathblocks.cpp, bucle desde la 117) recorre la línea hasta el final por cada `$` que no cierra, y en cada `$` que encuentra llama a inRange antes de mirar la regla del espacio previo; inRange recorre linealmente todos los tramos de código. Aperturas x cierres candidatos x tramos.

Correcciones al informe: los tiempos son de una compilación sin optimizar (CMAKE_BUILD_TYPE vacío, que es también lo que da el build normal documentado). Con mathblocks.cpp en -O2, 14 000 car. tardan 1,3 s y 7000 car. 0,16 s; sigue siendo cúbico pero unas 7 veces menos. Un párrafo realista (100 frases con un `$HOME` y un código cada una, 4600 car. en una línea) tarda 2 ms, así que en uso normal no se nota. No hay pérdida de datos ni cuelgue indefinido. Guardar no se ve afectado (28 ms). No se comprobó el caso alternativo de 36 s («$a` » x 5000).

No consta en ERRORES-DETECTADOS.md: lo que hay (texparser, O(n²) con TeX hostil) es otro código. Arreglo barato: comprobar el espacio previo antes de inRange, y búsqueda binaria en los tramos de código, que ya están ordenados. La gravedad baja es correcta.

**Arreglo propuesto.** Calcular una sola vez por línea las posiciones de los `$` que pueden cerrar, y buscar el tramo de código con búsqueda binaria. Con la regla de abandonar la apertura ante un `$` precedido de espacio, el caso desaparece.

### 308. [CORREGIDO] Abrir una tubería con nombre deja el programa bloqueado para siempre

**Gravedad:** baja · **Dónde:** `src/io/documentio.cpp:191`

**Caso.** mkfifo p.md y abrirlo (diálogo, arrastre o línea de comandos). La ventana se queda bloqueada para siempre, con todas sus pestañas. Esperado: un aviso de que no es un archivo corriente.

**Comprobación.** Visto con el binario real (build/md-editor p.md, p.md = FIFO sin escritor, HOME aislado). El proceso queda dormido en wait_for_partner, y la pila es MainWindow::startSession > FileController::openFile > loadFromDisk > DocumentIo::load > QFile::open. No hay ningún isFile() en esa vía. Matiz: con un escritor (echo hola > p.md) la primera lectura termina, pero el proceso vuelve a quedar bloqueado en la apertura de una FIFO; por el código, es la segunda lectura, DiskWatcher::watch > updateSnapshot > readDisk. O sea que se cuelga siempre, haya o no quien escriba. La sustitución de procesos de bash (md-editor <(echo hola)) no se cuelga. Caso muy raro, gravedad baja correcta. El arreglo (rechazar en load lo que exista y no sea isFile) debe ir antes de abrir y cubrir también loadLiteral; rechazar todo lo que no sea isFile dejaría fuera la sustitución de procesos, que hoy no se cuelga.

**Arreglo propuesto.** Antes de abrir, rechazar lo que exista y no sea QFileInfo::isFile(), con su motivo en mdfileerr::hint.

### 309. [CORREGIDO] Tras elegir «Conservar los míos» y deshacer, el documento sale como guardado aunque el disco tenga otra cosa

**Gravedad:** baja · **Dónde:** `src/app/mainwindowsession.cpp:277`

**Caso.** Editar k.md, otro programa lo cambia, elegir «Conservar los míos» y deshacer hasta el texto original. Obtenido: no aparece como modificado y al cerrar no pregunta, aunque lo que se ve («viejo») no es lo que hay en disco («otro programa»). Esperado: seguir modificado hasta guardar.

**Comprobación.** Sonda propia con MainWindow: abrir k.md («viejo»), teclear Z, sobrescribir el archivo desde fuera, pulsar «Conservar los míos» y deshacer. Resultado: isModified=false, isWindowModified=false, editor «viejo», disco «otro programa», y close() se acepta con 0 preguntas. Causa: la rama «conservar» de onDiskExternalChange solo llama a setSnapshot(diskBytes) y no toca la línea base, que sigue siendo el contenido antiguo. reloadFromDisk, cuando falla, sí llama a markDifferentFromDisk() para esto mismo, así que la intención está clara. Alcance: exige deshacer hasta el texto original. No se pierde lo del otro programa; lo que se pierde es el aviso de que lo conservado no está en disco. Al arreglarlo conviene refrescar también título y pestaña.

**Arreglo propuesto.** Al conservar, llamar también a documentIo()->markDifferentFromDisk(), como hace ya reloadFromDisk cuando falla la carga.

### 310. [CORREGIDO] Todo Markdown guardado acaba con una línea en blanco de más

**Gravedad:** baja · **Dónde:** `src/io/documentio.cpp:291`

**Caso.** Abrir «uno\n» y guardar: queda «uno\n\n». Le pasa a cualquier documento Markdown con texto, y en git sale «new blank line at EOF». Esperado: un solo salto final. Guardar otra vez no añade más.

**Comprobación.** Abrir, teclear una letra y guardar con FileController::save: «uno\n» sale como «unoZ\n\n», y el segundo guardado ya no cambia. Corrección al informe: NO le pasa a todo .md, solo a los que terminan en párrafo, cita (> q) o etiqueta HTML con texto detrás. Los que acaban en lista, bloque de código o regla horizontal salen con un único salto. Causa: write() vuelca tal cual documentMarkdown(), y Qt cierra cada párrafo con dos saltos. No figura en ERRORES-DETECTADOS.md, ni entre las diferencias dadas por buenas, y los tests lo ocultan al recortar los saltos finales. No cambia lo que se ve, solo ensucia el diff. De paso se vio lo mismo al principio: un documento que empieza por una tabla gana una línea en blanco delante («\n|a|b|…»).

**Arreglo propuesto.** Al escribir, dejar un único «\n» al final. Quitarlo solo en write() evita tocar la línea base.

### 311. [CORREGIDO] No se puede guardar un archivo con permiso de escritura si su carpeta no lo tiene

**Gravedad:** baja · **Dónde:** `src/io/documentio.cpp:262`

**Caso.** Un archivo sobre el que el usuario tiene permiso de escritura dentro de una carpeta en la que no puede crear archivos (carpetas compartidas, /etc con permiso por grupo, montajes de un solo archivo). Guardar falla siempre, aunque el archivo admite la escritura directa. Esperado: escribirlo, como hacen otros editores.

**Comprobación.** Archivo escribible en una carpeta 0555: save() devuelve false, con el aviso «No tienes permiso para escribir en la carpeta…» y «Permission denied». El mismo archivo se abre en ReadWrite sin problema. Causa: QSaveFile necesita crear el temporal en la carpeta y write() no activa setDirectWriteFallback. Comprobé aparte que con setDirectWriteFallback(true) open y commit funcionan ahí y el contenido queda bien. Atenuantes: no se pierde nada, el aviso dice la causa real y propone otra carpeta, y la escritura atómica es una decisión documentada. Es una carencia en un caso poco habitual: baja. La vía directa debe limitarse a archivo existente y escribible en carpeta no escribible.

**Arreglo propuesto.** Usar file.setDirectWriteFallback(true) cuando el archivo exista y sea escribible pero su carpeta no. Se pierde la atomicidad solo en ese caso.

### 312. [CORREGIDO] Guardar separa los archivos unidos por un enlace duro y el otro se queda con la versión vieja

**Gravedad:** baja · **Dónde:** `src/io/documentio.cpp:262`

**Caso.** h.md y h2.md son el mismo archivo (ln h.md h2.md). Editar h.md y guardar: h2.md conserva el texto anterior y dejan de estar enlazados, sin aviso.

**Comprobación.** Con h.md y h2.md enlazados (link()), editar y guardar h.md deja h.md=«hZ» y h2.md=«h», sin ningún aviso. Causa: QSaveFile escribe un temporal y lo renombra encima, con lo que h.md pasa a ser otro inodo. Es la consecuencia conocida de la escritura atómica, elegida a propósito en write() para no truncar el original, y no está recogida ni como limitación ni como pendiente. No se pierde contenido: la otra ruta se queda con la versión anterior. Caso raro y de esperado discutible (muchos editores que guardan por renombrado hacen lo mismo): baja, más una mejora que un fallo. Escribir en el sitio renunciaría a la atomicidad para esos archivos.

**Arreglo propuesto.** Si el archivo tiene más de un enlace, escribir en el sitio guardando antes una copia de respaldo, o al menos avisar.

### 313. [CORREGIDO] En XHTML, tras un script vacío el resto del documento se queda sin colores

**Gravedad:** baja · **Dónde:** `src/highlight/htmlsyntax.cpp:99`

**Caso.** Un .xhtml con `<head><script src="x.js"/>` seguido de `<title>t</title></head><body id="b">`. En XHTML ese elemento está vacío. Obtenido: ningún token en las líneas siguientes hasta un `</script`. Esperado: seguir coloreando las etiquetas.

**Comprobación.** Abierto un .xhtml con `<head><script src="x.js"/>` y dos líneas más: estas no reciben ningún formato. En XHTML (XML) el elemento está vacío, de modo que el esperado es correcto. Causa: en InTag, al llegar a `>` se pasa a Raw si s.raw no es NoRaw, sin mirar si había `/`, y .xhtml usa Syntax::Html. En .html el comportamiento actual es el correcto (el navegador ignora esa barra). Solo color, y con un `</script>` posterior se recupera.

**Arreglo propuesto.** Distinguir XHTML (dialecto o sintaxis propia) y no entrar en Raw si la etiqueta acaba en `/>`. En .html el comportamiento actual es el del navegador.

### 314. [CORREGIDO] En XML no se colorean los elementos cuyo nombre empieza por guion bajo

**Gravedad:** baja · **Dónde:** `src/highlight/htmlsyntax.cpp:147`

**Caso.** `<_a x="1">t</_a>` en un .xml: es un nombre válido, pero ni la etiqueta ni sus atributos se colorean, porque se toma por un «<» suelto.

**Comprobación.** Abierto un .xml: `<_a x="1">t</_a>` no recibe ningún formato, mientras que `<a x="1">t</a>` en la línea siguiente se colorea entero. `_` es NameStartChar en XML 1.0, así que el nombre es válido. Causa: el modo Text de scanLine exige `isLetter()` en el primer carácter del nombre y, si no, lo trata como un «<» suelto. Solo color y poco frecuente.

**Arreglo propuesto.** Admitir `_` (y `:`) como primer carácter del nombre en los dialectos Xml y Dtd.

### 315. [CORREGIDO] El esquema de un INI omite claves con corchetes o las que siguen a un valor con un corchete sin cerrar

**Gravedad:** baja · **Dónde:** `src/io/dataoutline.cpp:422`

**Caso.** Un .ini `[a]\nformato=[%H:%M\notra=1\nmas=2\n[b]\nName[es]=x`. Obtenido: `a > formato`, `b > …`; no salen `otra`, `mas` ni `Name[es]`. Esperado: todas las claves; en INI un `[` en el valor es texto. También falta en archivos reales: `user[www] = www`.

**Comprobación.** Sonda propia sobre mddataoutline::outlineOf (Syntax::Ini, la que el catálogo asigna a ini/conf/cfg/toml). Con `[a] / formato=[%H:%M / otra=1 / mas=2 / [b] / Name[es]=x / zz=1` salen solo a, formato, b y zz. Son dos causas distintas. (1) dataoutline.cpp: un valor que empieza por `[` sin cerrar deja `brackets` > 0 y las claves siguientes se saltan hasta la próxima sección; es la tolerancia pensada para listas de TOML, y con el corchete cerrado (`[%H:%M] %m`) no pasa. (2) datasyntax.cpp: la expresión de clave excluye `[` y `]`, así que `Name[es]=` y `user[www] = www` no dan entrada. La segunda es la más real: /usr/share/doc/adduser/examples/adduser.local.conf tiene `group[users] = users`, `mkdir[www] = true`, etc. Solo afecta al esquema (y al color de la clave), no al texto.

**Arreglo propuesto.** Contar corchetes de varias líneas solo si el valor puede ser de TOML, por ejemplo abandonando la cuenta cuando una línea siguiente tiene forma `clave = valor`; y admitir `[…]` tras el primer carácter de la clave.

### 316. [CORREGIDO] En un INI, el nombre de la sección incluye el comentario que lleva detrás

**Gravedad:** baja · **Dónde:** `src/highlight/datasyntax.cpp:343`

**Caso.** `[s.t] ; foo]` en un .ini: en el esquema aparece `s.t] ; foo`, y todo se colorea como sección. Con `#` se corta bien; con `;`, el comentario propio de los .ini, no.

**Comprobación.** `[s.t] ; foo]` da un único token Tag con toda la línea y la entrada `s.t] ; foo` en el esquema; `[z] ; [viejo]`, algo más creíble, da `z] ; [viejo`. Con ` #` se corta bien, y `[u] ; normal` también (el comentario se colorea). Precisión: solo falla si el comentario con `;` contiene un `]`; un comentario corriente con `;` no se ve afectado. Causa: en scanIni solo se busca ` #` antes de lastIndexOf(']'), aunque el resto de la función sí trata ` ;` como comentario.

**Arreglo propuesto.** Cortar también en ` ;`, o buscar el primer `]` que cierra fuera de comillas.

### 317. [CORREGIDO] En TOML, la última fila de una lista de varias líneas se colorea como si fuera una sección

**Gravedad:** baja · **Dónde:** `src/highlight/datasyntax.cpp:345`

**Caso.** `a = [\n  [1, 2],\n  [3, 4]\n]`: `[1, 2],` sale con sus números y `[3, 4]`, sin coma final, en negrita de sección. Esperado: las dos iguales.

**Comprobación.** En `a = [ / [1, 2], / [3, 4] / ]` la primera fila da dos Number y la última, sin coma, un token Tag con la línea entera; con coma final salen iguales. También `["x", 1]` se colorea como sección. El comentario del código dice que las líneas interiores de una lista de TOML acaban en coma, y la última no tiene por qué llevarla. TOML válido y habitual. Solo es color: el esquema no saca una sección falsa, porque dataoutline lo filtra con `brackets` y la expresión `section`.

**Arreglo propuesto.** Guardar en el estado de scanIni la profundidad de corchetes abierta por un valor y no reconocer secciones mientras sea mayor que 0, o aplicar el mismo criterio que la expresión `section` de dataoutline.cpp:382.

### 318. [CORREGIDO] El esquema de un archivo de datos puede cortar un emoji y mostrar un carácter roto

**Gravedad:** baja · **Dónde:** `src/io/dataoutline.cpp:32`

**Caso.** Un JSON con una clave o un primer valor de 59 letras seguidas de un emoji: la entrada del esquema acaba en `�…`. Esperado: cortar antes del emoji.

**Comprobación.** shortened() usa text.left(60) sin mirar suplentes. Con 59 letras y un emoji, tanto en la clave de un JSON como en el primer valor de un elemento de lista, el texto de la entrada no es UTF-16 válido (isValidUtf16() falso) y acaba en `�…`. Ocurre solo si el carácter astral cae justo en la posición 59-60. Es un detalle visual del panel de esquema; no toca el documento.

**Arreglo propuesto.** Si el último QChar de text.left(60) es un suplente alto, quitarlo, como ya hace mdsyntax::matchAt.

### 319. [CORREGIDO] Un XML 1.1 correcto se marca como erróneo y no se le puede dar formato

**Gravedad:** baja · **Dónde:** `src/io/datacheck.cpp:206`

**Caso.** Abrir `<?xml version="1.1"?>\n<a><b/></a>`: la barra de estado dice «Línea 1: Unsupported XML version» y Dar formato se niega a actuar. Esperado: no señalar un error que el archivo no tiene (la 1.1 es una recomendación del W3C y Java la admite).

**Comprobación.** Por la vía real (MainWindow::openPathInTab de un .xml): problemText() = «Línea 1: Unsupported XML version», y layOutData(false) no cambia el texto; el mismo archivo con version="1.0" no da error y sí se formatea. El XML 1.1 es correcto según el W3C, así que es un falso error que viene de QXmlStreamReader. XML 1.1 es muy poco usado, y se puede editar y guardar igual. Sobre el arreglo propuesto: cambiar la versión a 1.0 en la copia vale para casi todo, pero las referencias a caracteres de control (`&#1;`), legales solo en 1.1, seguirían dando error; y hay que aplicarlo también donde mdlayout lea el XML con el mismo lector, no solo en datacheck.

**Arreglo propuesto.** Antes de pasar el texto al lector, si la declaración dice version="1.1", cambiarla en la copia por "1.0" (misma longitud, no mueve las posiciones).

### 320. [CORREGIDO] En JSON, cualquier carácter de control se anuncia como si fuera un tabulador

**Gravedad:** baja · **Dónde:** `src/io/datacheck.cpp:146`

**Caso.** Un JSON con U+0001 o un ESC (de un registro con colores) dentro de una cadena: el aviso dice «un tabulador en un texto se escribe \\t», y el usuario busca un tabulador que no existe.

**Comprobación.** mdcheck::check sobre `["a<c>"]` con U+0001, U+0008, U+001B y U+001F da siempre «un tabulador en un texto se escribe \t», el mismo mensaje que con U+0009. La condición es `c.unicode() < 0x20` sin distinguir. El error y la posición son correctos (JSON prohíbe esos caracteres); lo equivocado es solo el texto del mensaje.

**Arreglo propuesto.** Mensaje del tabulador solo si c == '\t'; para el resto, uno propio con el código (`\u%1`).

### 321. [CORREGIDO] Una línea muy larga de CSS tarda muchísimo en colorearse

**Gravedad:** baja · **Dónde:** `src/highlight/datasyntax.cpp:191`

**Caso.** Entrada patológica: `a{` + `b:c,` × 25 000 (100 KB en una línea). También, sin acabar en coma, una lista larga de selectores `a:hover,` dentro de un `@media`. Obtenido: la interfaz se queda parada en el resaltado. Esperado: tiempo lineal, como en el resto de formatos medidos (1-3 MB en menos de 1 s).

**Comprobación.** scanCss medido con la biblioteca del proyecto sin optimizar: `a{`+`b:c,`×n acabado en coma: 25 KB 1,8 s y 50 KB 7,0 s (cuadrático). Selectores `a:hover,` dentro de `@media x{` en una línea: 12,5 KB 0,22 s, 25 KB 0,85 s, 50 KB 3,5 s (cuadrático). CSS comprimido normal, 250 KB en 17 ms. Por la vía real, abrir ese .css de 48 KB de selectores bloquea la ventana 3,4 s, frente a 44 ms uno normal de 50 KB. Causa: el bucle `for k = colon` recorre hasta el siguiente `{`, `;` o `}` por cada nombre seguido de `:`. La entrada es artificial: ninguna hoja real tiene decenas de KB de selectores seguidos en una línea, y una versión optimizada tardará menos. Se queda en baja.

**Arreglo propuesto.** Recordar la posición y el signo del próximo `{`/`;`/`}` ya encontrado y recalcularlo solo cuando `colon` lo rebase.

### 322. [CORREGIDO] En los bloques de código, los textos entre comillas muy largos se quedan sin color

**Gravedad:** baja · **Dónde:** `src/highlight/codehighlighter.cpp:77`

**Caso.** Un bloque ```js con `x = "…20 000 caracteres…"` (una imagen `data:` en base64). Obtenido: la cadena no se colorea. Con 10 000 caracteres sí. Esperado: el mismo color sea cual sea la longitud.

**Comprobación.** Con mdrender::setMarkdownWithExtensions y CodeBlockHighlighter sobre un bloque ```js con `x = "AAAA…"`: se colorean enteras las cadenas de 5 000, 10 000 y 15 000 caracteres, y ninguna de 20 000 ni de 50 000; igual con comillas simples. El límite está, pues, entre 15 000 y 20 000 (el informe decía 10 000-20 000). La causa es coherente con el grupo capturador repetido `([^"\\]|\\.)*`, que agota la pila del JIT de PCRE2: la coincidencia falla y globalMatch no devuelve nada, sin aviso. Solo afecta al color, en pantalla y al exportar (bakeCodeHighlighting copia lo que pinta el resaltador), y con cadenas muy largas en una línea.

**Arreglo propuesto.** Usar una repetición posesiva y sin captura: `"(?:[^"\\\\]++|\\\\.)*+"`, y lo mismo con comillas simples.

### 323. [CORREGIDO] Dar formato a un XML que contiene XHTML con prefijo mete espacios visibles entre las palabras

**Gravedad:** baja · **Dónde:** `src/io/datalayout.cpp:133`

**Caso.** SVG con `xmlns:x='http://www.w3.org/1999/xhtml'` y `<foreignObject><x:p><x:b>a</x:b><x:i>b</x:i></x:p></foreignObject>` → Dar formato. Obtenido: `<x:b>a</x:b>` y `<x:i>b</x:i>` en líneas distintas, con lo que «ab» se dibuja «a b». datalayout.h dice que los párrafos de XHTML se dejan como están; sin prefijo sí se cumple.

**Comprobación.** Reproducido con sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-datos-codigo-2/p.cpp) llamando a mdlayout::pretty y compact con Check::Xml, las mismas funciones que usa EditorStack::layOutData; no se ha ejecutado la orden desde la ventana. El SVG de prueba está bien formado (QXmlStreamReader lo lee sin error), así que la comprobación previa de sintaxis no debería impedirlo. mdlayout::supports solo excluye formatos sin comprobación y páginas web, y el SVG admite la orden según el CHANGELOG.

Caso mínimo: `<svg xmlns="http://www.w3.org/2000/svg" xmlns:x="http://www.w3.org/1999/xhtml"><foreignObject width="99" height="50"><x:p><x:b>a</x:b><x:i>b</x:i></x:p></foreignObject></svg>`. Al dar formato, `<x:b>` y `<x:i>` quedan en líneas distintas dentro de `<x:p>`: aparece un espacio en blanco entre dos elementos en línea, que en XHTML se ve («a b» en vez de «ab»). El mismo contenido con `<p xmlns="http://www.w3.org/1999/xhtml">` se deja intacto. También falla si el prefijo se declara en el propio `<x:p>`.

Causa: keepsSpaces (src/io/datalayout.cpp) solo busca `xmlns=` sin prefijo y además exige que la etiqueta no lleve prefijo; no se anotan los prefijos declarados. El comentario «Con prefijo, ese espacio de nombres no es el suyo» y la prueba «xslt que genera xhtml» cubren otro caso (xmlns por defecto en una etiqueta con prefijo ajeno), no este. datalayout.h promete dejar como están los párrafos de XHTML, sin excluir los que llevan prefijo. No aparece en ERRORES-DETECTADOS.md.

Ampliación al informe: compactar tiene el fallo inverso. Con `<x:b>a</x:b>`, salto de línea, `<x:i>b</x:i>`, quita el salto y junta las dos palabras («a b» pasa a «ab»). Si los hijos van separados por un espacio en la misma línea, el código los protege con otra regla.

Gravedad baja correcta: XHTML con prefijo dentro de un SVG o XML es poco habitual, no se pierde texto y la orden se puede deshacer. El arreglo propuesto es razonable si resuelve el prefijo por ámbito y conserva el caso XSLT de la prueba.

**Arreglo propuesto.** Anotar los prefijos declarados con `xmlns:p="http://www.w3.org/1999/xhtml"` y tratar como intocable el elemento más externo que lleve uno de ellos.

### 324. [CORREGIDO] Cambiar de idioma en el modo sin distracciones deja oculta la barra de formato para siempre

**Gravedad:** baja · **Dónde:** `src/app/mainwindow.cpp:421`

**Caso.** F11, Ctrl+Mayús+P, «Deutsch», Intro. La ventana recreada sale sin barra de formato, y en los arranques siguientes tampoco está; no hay entrada de menú propia para recuperarla. El comentario de setLanguage da por hecho que el menú no es accesible en ese modo, pero la paleta sí lo es.

**Comprobación.** Sonda propia: con el modo sin distracciones activo, paleta con «Deutsch» e Intro. La ventana recreada sale con la barra de formato oculta, y el arranque siguiente también. Causa: setLanguage guarda saveState() con las barras ocultas en vez de sessionState()/sessionGeometry(); el comentario que lo justifica olvida la paleta. CORRECCIÓN: no queda oculta «para siempre». Entrar y salir otra vez del modo (F11 dos veces) la recupera, comprobado (barra=1). Además, el menú contextual estándar de QMainWindow (createPopupMenu, clic derecho en barras o dock) lista «Formato». Gravedad rebajada por ser una secuencia rara y recuperable sin pérdida.

**Arreglo propuesto.** Usar m_distraction->sessionGeometry() y sessionState(), como closeEvent.

### 325. [CORREGIDO] Al cerrar una pestaña no se recuerda la posición del cursor

**Gravedad:** baja · **Dónde:** `src/app/mainwindow.cpp:1172`

**Caso.** Con dos pestañas, poner el cursor de a.md en la posición 12, cerrar la pestaña y pulsar Ctrl+Mayús+R. Esperado: el documento vuelve donde se dejó. Obtenido: queda en la posición guardada en una sesión anterior.

**Comprobación.** Con posición guardada 5, cursor puesto en 12, cerrar la pestaña y 'Reabrir pestaña cerrada': vuelve a 5. Cerrando la ventana sí se recuerda 12. closeTabImpl no llama a rememberCursorPosition(); solo lo hacen closeEvent, setLanguage y FileController al reemplazar el documento. Corrección al informe: si el archivo no tenía posición guardada, no queda en una 'de una sesión anterior', sino al FINAL del documento (el 29 de su sonda es el final del texto). Eso descubre algo relacionado: al abrir un archivo por primera vez el cursor queda al final (pos 24 de 24), y uno cerrado con el cursor en 0 también se reabre al final, porque restoreCursorPosition() sale con pos<=0.

**Arreglo propuesto.** Llamar a stack->file()->rememberCursorPosition() en closeTabImpl antes de reset()/removeTab().

### 326. [CORREGIDO] El interlineado elegido no se aplica al documento vacío inicial

**Gravedad:** baja · **Dónde:** `src/app/mainwindow.cpp:312`

**Caso.** Interlineado Doble, arrancar sin sesión y escribir: sale sencillo. Lo mismo al cerrar la última pestaña. Con Archivo > Nuevo sí sale doble.

**Comprobación.** Con lineSpacing=200 y startSession("") sin sesión, tras teclear 'hola' lineHeight=0 aunque el menú marca Doble; Archivo > Nuevo da 200; tras cerrar la última pestaña vuelve a 0. Pasar a la vista de fuente y volver tampoco lo repone si no se ha tocado el fuente. Causa: el constructor llama a documentIo()->reset() después de configureStack (que sí aplica el interlineado), y closeTabImpl hace reset() en la última pestaña; applyLineSpacing solo se reaplica en documentLoaded, setBodyMarkdown y similares. Se arregla al guardar y reabrir o al volver a elegir el interlineado.

**Arreglo propuesto.** Reaplicar el interlineado tras reset() (en EditorStack, al recibir currentFileChanged con ruta vacía, o con una señal propia).

### 327. [CORREGIDO] Tras cambiar el interlineado, Ctrl+Z deshace el interlineado en vez de lo escrito

**Gravedad:** baja · **Dónde:** `src/editor/editorstack.cpp:784`

**Caso.** Escribir «hola», Ver > Interlineado > Doble, Ctrl+Z. Esperado: se deshace lo escrito. Obtenido: vuelve el interlineado sencillo en ese documento, el texto sigue y el menú y el ajuste siguen en Doble.

**Comprobación.** Elegir el interlineado en el menú y deshacer revierte solo el interlineado del documento: con 'q' escrito y luego Sencillo, undo deja 'betaq' con lineHeight=200 mientras el ajuste sigue en 100. Causa: applyLineSpacing hace mergeBlockFormat en un beginEditBlock propio, que entra en el historial; CLAUDE.md dice que lo que toca el documento sin ser una edición se une al último paso del usuario. Efecto añadido que el informe no recoge: también BORRA el rehacer pendiente (isRedoAvailable pasa de 1 a 0), y lo hace en todas las pestañas, porque el menú lo aplica a todas. Unirlo al paso anterior no basta: tampoco debe aplicarse así mientras haya algo que rehacer, como ya hace DiagramController.

**Arreglo propuesto.** Unirlo al paso anterior (joinPreviousEditBlock), como hace DiagramController::editPreviews, o aplicarlo sin tocar el historial.

### 328. [CORREGIDO] Al cambiar de idioma queda activa la última pestaña y no la que se estaba viendo

**Gravedad:** baja · **Dónde:** `src/app/mainwindowsession.cpp:45`

**Caso.** Pestañas a, b, c con a activa, cambiar de idioma: la ventana nueva muestra c. main() pasa la ruta activa en reopenPath, pero se ignora si hay sesión.

**Comprobación.** Con '*a.md | b.md | c.md', setLanguage('de') y relaunchSession con la ruta realmente emitida acaba en '*c.md'. Corrección importante de la causa: la ruta emitida por languageChangeRequested ya es c.md, no a.md, porque el bucle de setLanguage hace m_tabs->setCurrentIndex(i) por cada pestaña y deja activa la última antes de emitir (la sonda del informe pasaba a.md a mano). El arreglo propuesto (usar reopenPath en relaunchSession) NO basta: además hay que recordar la pestaña activa en setLanguage antes del bucle. Ese mismo bucle deja activa otra pestaña si se cancela el aviso.

**Arreglo propuesto.** Tras reabrir la sesión, llamar a openPathInTab(reopenPath) si no está vacía (salta a su pestaña).

### 329. [CORREGIDO] Al soltar varios archivos sobre la ventana solo se abre el primero

**Gravedad:** baja · **Dónde:** `src/app/mainwindowinput.cpp:274`

**Caso.** Seleccionar b.md y c.md en el explorador y soltarlos sobre el editor. Esperado: dos pestañas. Obtenido: solo b.md, sin aviso. Además, un enlace web arrastrado desde el navegador se acepta y no hace nada.

**Comprobación.** Con DragEnter y Drop enviados al viewport del editor: dos archivos locales dan 'a.md | *b.md' y el segundo se pierde sin aviso. Un QDropEvent con https://ejemplo.es/ se acepta (enter y drop aceptados), no cambia el documento ni abre nada. Causa: handleZoomAndFileDrop usa solo urls().constFirst().toLocalFile() y devuelve true siempre que hasUrls(). El manual habla de soltar 'un archivo', así que lo de varios es una carencia y no contradice lo documentado, pero la línea de órdenes y el .desktop (%F) sí admiten varios. Tampoco se abre nada si la primera URL es remota y la segunda local (deducido del código).

**Arreglo propuesto.** Recorrer todas las URL locales (diferido tras el evento) y no consumir el soltado si ninguna es local.

### 330. [CORREGIDO] «Revertir a lo guardado» no siempre aparece en la paleta de órdenes aunque haya cambios

**Gravedad:** baja · **Dónde:** `src/app/mainwindowmenus.cpp:177`

**Caso.** Abrir el menú Archivo con el documento limpio, editar y abrir la paleta: la orden no aparece, aunque ya hay cambios que revertir.

**Comprobación.** Reproducido con sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-pestanas-sesion-3/v.cpp), que abre el menú con popup() y lee la lista del diálogo real de la paleta filtrando por «Revertir». Causa: el estado de revertAction solo se recalcula en QMenu::aboutToShow del menú Archivo (mainwindowmenus.cpp:177), y mdcommands::collectFrom descarta las acciones deshabilitadas sin abrir el menú. Resultados: abrir el menú con el documento limpio y teclear después -> la orden no sale en la paleta aunque isModified() es cierto; al reabrir el menú vuelve a salir. También pasa al revés: si el menú nunca se ha abierto, la orden sale con el documento limpio (elegirla solo recarga del disco, inocuo). Caso mínimo: abrir a.md, desplegar y cerrar Archivo, escribir, Ctrl+Mayús+P, «Revertir». Es la única acción del programa que depende de aboutToShow. No está en ERRORES-DETECTADOS.md. No se pierde nada y la orden sigue en el menú. Matiz: en la sonda el atajo de la paleta solo llegó la primera vez (en offscreen, tras el popup no llega); las demás se llamó a commandPalette() directamente, que es lo mismo que dispara la acción. El arreglo propuesto es válido.

**Arreglo propuesto.** Recalcular su estado también en commandPalette() antes de collectCommands().

### 331. [CORREGIDO] El indicador de línea y columna sale vacío al arrancar

**Gravedad:** baja · **Dónde:** `src/app/mainwindow.cpp:565`

**Caso.** Con «Mostrar línea y columna» activado, arrancar con un documento nuevo: el rótulo está visible pero en blanco hasta mover el cursor o escribir.

**Comprobación.** Reproducido con sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-pestanas-sesion-3/v.cpp) siguiendo el arranque de main.cpp: show() y startSession diferido con QTimer::singleShot(0). Con showLineColumn activado y sin archivo, el rótulo está visible y vacío 800 ms después de arrancar, y sigue vacío tras dar el foco al editor y esperar otros 400 ms. Causa: updateLineColumn() (mainwindow.cpp:565) sale si !isVisible(), falso mientras la ventana no se ha mostrado; la llamada hecha durante la construcción se pierde y nada la repite tras show(). Corrección al alcance: solo ocurre si se arranca con el documento nuevo vacío; abriendo un archivo en el arranque el rótulo sale bien («Ln 2, Col 4» con el cursor al final), porque la carga ocurre con la ventana ya visible. Se corrige solo al escribir o mover el cursor. El comentario de mainwindowmenus.cpp:980 («rellena el texto al activarlo, antes estaba vacío») muestra que un rótulo vacío no es lo querido. No está en ERRORES-DETECTADOS.md. Usar isHidden() es coherente con la causa: setVisible(true) explícito deja isHidden() en falso aunque el padre no se vea.

**Arreglo propuesto.** Comprobar isHidden() en vez de !isVisible().

### 332. [CORREGIDO] Lanzar el programa dos veces seguidas abre dos ventanas vacías y borra la sesión guardada

**Gravedad:** baja · **Dónde:** `src/app/mainwindowsession.cpp:133`

**Caso.** Hay una sesión guardada con a.md y b.md y el programa se lanza dos veces seguidas (doble clic en un lanzador de un solo clic). Resultado: dos ventanas en blanco. Al cerrarlas, openFiles queda vacío y la sesión se pierde. Esperado: una de las dos restaura las pestañas.

**Comprobación.** El defecto existe, pero el escenario está inflado. Con la sesión a.md,b.md guardada y dos procesos lanzados a la vez, vi una vez las dos ventanas en blanco y openFiles=@Invalid() al cerrarlas. Solo ocurrió con desfase cero, en 1 de 3 intentos; en otra tanda de 4 lanzamientos casi simultáneos no ocurrió ninguna vez. Con desfases de 5, 10, 20, 30, 50, 80, 120, 150 y 200 ms (un intento cada uno) la segunda siempre entregó a la primera y la sesión se conservó. La ventana es solo lo que media entre deliverPaths() y listen(), que son consecutivos en main.cpp, y el proceso completo tarda unos 32 ms en estar registrado. Por tanto un doble clic humano, con unos 100 ms o más entre pulsaciones, no lo provoca en condiciones normales; hacen falta lanzamientos prácticamente simultáneos (un script o un autoarranque duplicado). Se pierde la lista de pestañas, no contenido, y los archivos siguen en recientes. El análisis de la causa (falta de exclusión y las dos se ven vivas en otherInstancesAlive) es correcto.

**Arreglo propuesto.** Hacer «entregar o darse de alta» bajo un mismo cerrojo, o desempatar por el orden del registro: solo renuncia a la sesión quien tenga delante otra instancia viva. Y que una ventana que arrancó en blanco por ese motivo no escriba openFiles si sigue vacía.

### 333. [CORREGIDO] Si la última ventana está bloqueada, los archivos que se abren desde fuera no se abren en ninguna

**Gravedad:** baja · **Dónde:** `src/app/singleinstance.cpp:279`

**Caso.** Hay dos ventanas y la última creada está colgada u ocupada. Doble clic en b.md: el proceso sale con 0 en medio segundo y no se abre nada mientras siga así; si hay que matarla, la petición se pierde. Esperado: usar la otra instancia, que sí ha contestado, o abrir una ventana propia.

**Comprobación.** Reproducido con procesos reales de build/md-editor: dos instancias y la última parada con SIGSTOP. `md-editor b.md` tarda 0,525 s, sale con 0 y b.md no aparece en recientes; tras matar la parada sigue sin abrirse. Causa: deliverPaths descarta el resultado de queryOpen cuando una instancia no contesta y luego sendToLatest vuelve a empezar por la última; trySend da Ok porque el núcleo acepta la conexión y los bytes aunque el proceso no los lea. Por el mismo código pasaría también con una sola instancia colgada (no probado). Gravedad rebajada: exige una instancia colgada. Si solo está ocupada, la petición queda en el socket y se atenderá al volver en sí (el informe lo vio tras SIGCONT; yo no lo repetí). No se pierde contenido, y una vez muerta la colgada, repetir la apertura se entrega a la otra (el reintento salió con 0).

**Arreglo propuesto.** Entregar a la última instancia que haya contestado a la pregunta, y hacer que kOpen se confirme con una respuesta. Si nadie confirma, devolver las rutas en leftover.

### 334. [CORREGIDO] Si se cancela el cierre automático tras pasar una pestaña, esa ventana ya no guarda la sesión

**Gravedad:** baja · **Dónde:** `src/app/mainwindowsession.cpp:93`

**Caso.** La ventana tiene a.md y un documento sin título escrito en vista de fuente. Se traspasa a.md, la ventana intenta cerrarse sola, pregunta por el otro documento y se pulsa «Cancelar». Se sigue trabajando, se abren b.md y c.md y se cierra: la sesión guardada sigue siendo la de antes. Esperado: b.md y c.md.

**Comprobación.** Comprobado con un caso de control. Si el documento sin título se escribió en WYSIWYG, la ventana no intenta cerrarse, m_skipSessionSave queda en 0 y la sesión guardada es b.md,c.md. Si se escribió en vista de fuente, la ventana intenta cerrarse y pregunta; con «Cancelar» sigue visible con m_skipSessionSave=1, y tras abrir b.md y c.md y cerrar, la sesión sigue siendo «/vieja». Causa: closeTabForPath (mainwindowsession.cpp:88-93) mira isModified() sin isSourceDirty() y pone el indicador antes de close(); nada lo devuelve a false si closeEvent se cancela. En la práctica solo se llega con un documento sin título escrito en vista de fuente. El fondo es el mismo olvido de isSourceDirty() que en el index 2.

**Arreglo propuesto.** Mirar también isSourceDirty() antes de decidir el cierre, y volver a poner m_skipSessionSave a false si closeEvent se cancela o si se abre otro documento.

### 335. [CORREGIDO] Un archivo que deja de poder leerse provoca avisos falsos y repetidos de cambio en disco

**Gravedad:** baja · **Dónde:** `src/io/diskwatcher.cpp:107`

**Caso.** c.md está abierto y sin cambios, y pierde el permiso de lectura un rato. Sale el error de recarga y el documento queda marcado como modificado. Al volver a la pestaña dice que «ha cambiado en disco y tienes cambios sin guardar», y al recuperar el permiso lo repite, aunque el contenido es el mismo que se abrió. Esperado: como mucho un aviso de que no se puede leer, y ninguno al volver.

**Comprobación.** Comprobado con e.md sin cambios y chmod 000. Sale el error «No se pudo recargar» y el documento queda modificado. Al cambiar de pestaña y volver, sale «ha cambiado en disco y tienes cambios sin guardar», y al reponer el permiso sale otra vez, con el contenido idéntico al abierto y modificado=1. Causa: readDisk() devuelve un QByteArray vacío cuando no puede abrir el archivo, y checkChange lo compara con la instantánea como si fuera su contenido. reloadFromDisk no actualiza la instantánea porque seen.isNull(), y «Conservar los míos» guarda la instantánea vacía, lo que provoca el tercer aviso. Matiz: que el primer error salga y que el documento se marque como distinto del disco es defendible; lo falso son los avisos segundo y tercero. No se pierde texto. Es poco habitual (cambio de permisos o recurso de red que falla).

**Arreglo propuesto.** Que readDisk() indique si pudo leer. Si no pudo, no emitir externalChange ni tocar la instantánea, y volver a mirar más tarde como con un archivo que falta.

### 336. [CORREGIDO] A veces una ventana no detecta que ya hay otra abierta si las dos arrancan o se cierran a la vez

**Gravedad:** baja · **Dónde:** `src/app/singleinstance.cpp:182`

**Caso.** Una instancia se da de alta o de baja justo cuando otro proceso lee el registro: el segundo lo ve truncado y cree que no hay nadie. Por el código, abriría su propia ventana en vez de entregar el archivo, y sin archivo podría ofrecer los borradores de la ventana viva. En uso normal la ventana dura microsegundos.

**Comprobación.** Comprobado entre procesos, no con hilos: un proceso hijo se da de alta y de baja cada 1 ms y el padre lee el registro. En 1176 de 306200 lecturas (0,4 %) falta la entrada fija, que nadie retira; al final el registro está bien. Causa: editRegistry reescribe el archivo truncándolo bajo QLockFile, pero registeredNames() lee sin cerrojo. Consecuencia, solo por el código: el proceso nuevo abre su propia ventana, u otherInstancesAlive() devuelve false y startSession puede ofrecer y borrar los borradores de la ventana viva. En uso real hace falta que un arranque coincida en microsegundos con un alta o una baja, así que es muy improbable. El registro no se corrompe: las escrituras sí van bajo cerrojo.

**Arreglo propuesto.** Escribir el registro con QSaveFile (temporal y renombrado), o leerlo bajo el mismo cerrojo.

### 337. [CORREGIDO] Un archivo abierto a través de un enlace simbólico se duplica en otra pestaña

**Gravedad:** baja · **Dónde:** `src/app/mainwindow.cpp:1128`

**Caso.** a.md está abierto y se abre l.md, que es un enlace simbólico a a.md. Quedan dos pestañas independientes sobre el mismo archivo, y al guardar una la otra lo ve como un cambio ajeno. Esperado: saltar a la que ya está abierta.

**Comprobación.** Comprobado con a.md abierto y openExternalPaths({l.md}), siendo l.md un enlace a a.md: quedan 2 pestañas. openPathInTab compara cadenas, y hasOpenFile y closeTabForPath usan absoluteFilePath(), que no resuelve enlaces, así que entre instancias pasa lo mismo (esto por el código). Corrección al informe: al guardar una, el enlace se conserva y la otra pestaña, si no tiene cambios, se recarga sola y sin preguntar (0 diálogos). Solo hay conflicto si las dos tienen cambios, y en ese caso el programa avisa, de modo que no se pierde nada en silencio. No está recogido en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Comparar con canonicalFilePath() (y con absoluteFilePath() si el archivo no existe) en una función común para los tres sitios.

### 338. [CORREGIDO] Al abrir de golpe miles de archivos con el programa ya en marcha, no se abre ninguno

**Gravedad:** baja · **Dónde:** `src/app/singleinstance.cpp:360`

**Caso.** Con el editor abierto, se ejecuta `md-editor` con unos 8000 archivos de ruta larga. El proceso sale como si los hubiera entregado y no se abre ninguno. Esperado: abrirlos, trocear la petición o avisar.

**Comprobación.** Comprobado con el emisor en otro proceso, llamando a deliverPaths(). Con 3000 rutas, entregado y 3000 recibidas. Con 8000 rutas (más de 1 MiB, porque QString viaja en UTF-16), el emisor dice entregado sin sobrantes y el receptor recibe 0. Causa: onNewConnection aborta la conexión al pasar de kMaxMessage y decode() rechaza ese tamaño, pero trySend da por bueno que los bytes salieran del socket, sin comprobar el tope ni esperar confirmación. Con ese resultado main() saldría sin abrir nada y sin avisar. Cabe en una línea de órdenes de Linux (unos 0,5 MB en UTF-8), pero abrir miles de archivos de golpe no es un uso realista.

**Arreglo propuesto.** Repartir las rutas en varios mensajes por debajo de kMaxMessage, y que trySend devuelva Failed si el mensaje supera el tope.

### 339. [CORREGIDO] Al cambiar de tema, las tablas conservan el color de borde del tema anterior

**Gravedad:** baja · **Dónde:** `src/editor/editorstack.cpp:161`

**Caso.** Con el tema Claro, abrir un documento con una tabla y pasar a Alto contraste. Obtenido: el borde sigue en #c0c0c0. Esperado: #ffffff, el de ese tema. No se corrige hasta recargar el documento o insertar otra tabla.

**Comprobación.** Reproducido con ThemeController::applyTheme recorriendo los 8 temas: una tabla cargada con Claro conserva #c0c0c0 en todos (Oscuro debería dar #555555, GitHub Dark #30363d, Alto contraste #ffffff, Solarized Dark #586e75). Causa: styleTables() fija palette().color(Mid) en el QTextTableFormat y el manejador de themeChanged de EditorStack solo rehace las extraSelections. Gravedad baja: es solo presentación, no toca el Markdown, y en los cambios probados el borde sigue viéndose sobre la página, con un tono que no es el del tema. Para el arreglo: llamar a styleTables() justo tras applyTheme no basta, porque la paleta de m_editor aún no se ha actualizado (en la sonda tomó el color del tema anterior); hay que usar QApplication::palette(), como ya indica CLAUDE.md para las capas.

**Arreglo propuesto.** Que el borde no se guarde en el formato con el color del tema (pintarlo desde la paleta, como la barra de las citas), o rehacerlo en themeChanged sin que entre en el historial de deshacer.

### 340. [CORREGIDO] Una página web con miles de etiquetas sin cerrar bloquea la ventana muchos segundos

**Gravedad:** baja · **Dónde:** `src/view/htmlpage.cpp:58`

**Caso.** Abrir un .html de 60 KB con 20000 <b> sin cerrar, o de 100 KB con 20000 <div>. La vista previa se rehace en cada pausa al escribir. withoutDeepTables solo aplana tablas. Esperado: un tope de anidamiento también para las demás etiquetas.

**Comprobación.** Medido por la vía real (MainWindow::openPathInTab de un .html, h.cpp), con la máquina algo cargada. <b> sin cerrar: 1000 = 57 ms, 5000 = 916 ms, 20000 (60 KB) = 14,9 s. <div> sin cerrar: 300 = 17 ms, 1000 = 53 ms, 5000 = 1,0 s, 20000 (100 KB) = 17,7 s. Control con 20000 etiquetas cerradas: 0,33-0,37 s, así que la causa es la profundidad y el coste es cuadrático. El bloqueo ocurre dentro de la apertura, en el hilo de la interfaz. withoutDeepTables solo cuenta <table>. No es un cuelgue indefinido y exige una página patológica (miles de niveles; con 1000 no se nota), por lo que baja es correcta. Al escribir, el intervalo de la vista previa se adapta hasta 3 s, pero cada refresco vuelve a bloquear. mdhtmlpage::Document (exportación) usa el mismo filtro, así que le afectaría igual; esto no se ha medido.

**Arreglo propuesto.** Contar la profundidad de todas las etiquetas que se abren y, pasado un tope (unos cientos), quitarlas como se hace con las tablas.

### 341. [CORREGIDO] Salir del modo sin distracciones vuelve a mostrar la barra de formato aunque estuviera oculta

**Gravedad:** baja · **Dónde:** `src/view/distractionfreecontroller.cpp:114`

**Caso.** Clic derecho en la barra de herramientas y desmarcar «Formato»; F11 y F11 otra vez. Obtenido: la barra de formato está visible. Esperado: sigue oculta. De la barra de búsqueda sí se recuerda el estado.

**Comprobación.** Visto por la vía del usuario (a.cpp, caso 4). El menú contextual por defecto de QMainWindow (contextMenuPolicy por defecto) ofrece «Formato» habilitado. Al desmarcarlo la barra queda oculta, y tras entrar y salir con la acción del modo sin distracciones vuelve a estar visible. Causa: DistractionFreeController::setActive(false) llama a m_formatToolBar->show() sin condición (línea 114), mientras que la barra de búsqueda sí se recuerda con m_findBarWasVisible. Al cerrar después de salir del modo, sessionState() guarda la barra ya visible, así que la preferencia se pierde también para la próxima sesión (deducido del código, no ejecutado).

**Arreglo propuesto.** Guardar al entrar si la barra estaba visible y mostrarla al salir solo en ese caso, como con m_findBarWasVisible.

### 342. [CORREGIDO] Un SVG con medidas menores que uno no se dibuja

**Gravedad:** baja · **Dónde:** `src/view/svgimage.cpp:173`

**Caso.** Abrir <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 .4 .2"><rect width=".4" height=".2" fill="red"/></svg>. Obtenido: imagen nula, que la vista previa anuncia como «No se puede dibujar». Esperado: el dibujo a escala, porque el SVG no lleva width ni height y su tamaño lo pone el panel.

**Comprobación.** Visto con sonda propia (a.cpp, caso 5), en mdsvg::render y abriendo el .svg en la ventana (nota «No se puede dibujar»). viewBox='0 0 .4 .2' da una imagen de 0x0, igual que con width/height='100%' y que con width='.4' height='.2'. Con width='100' height='50' y el mismo viewBox sale bien (400x200). El SVG es válido y sin width/height debe ocupar el panel. Causa: QImageReader::size() devuelve un QSize entero, redondeado a 0, y render() abandona con natural.isEmpty().
AMPLIACIÓN: el mismo redondeo DEFORMA los dibujos de viewBox pequeño que no llegan a cero. viewBox='0 0 1.4 .6' se pinta a 400x400 en vez de unos 400x171. El arreglo debe tomar la proporción en decimales siempre, no solo cuando el tamaño sale vacío. Es poco habitual: baja.

**Arreglo propuesto.** Si el tamaño entero sale vacío, tomar la proporción del viewBox o de width y height en decimales al reescribir el SVG.

### 343. [CORREGIDO] Buscar un texto seleccionado que contiene un espacio duro no da coincidencias

**Gravedad:** baja · **Dónde:** `src/widgets/findreplacebar.cpp:218`

**Caso.** Con '10 %' escrito con espacio duro (U+00A0), seleccionarlo y pulsar Ctrl+F: el término es lo seleccionado, pero sale «Sin coincidencias». Ocurre en la vista visual y en la de código.

**Comprobación.** Reproducido en la vista visual y en la de código: con '10<U+00A0>%' seleccionado, showFind() (Ctrl+F) pone el término con el espacio duro y sale 'Sin coincidencias'. Tecleando '10 %' con espacio normal sí sale '1 de 1'. Causa: currentMatches() busca en toPlainText(), que cambia U+00A0 por un espacio, y showFind() toma el término de selectedText(), que lo conserva. Corrección al arreglo: basta normalizar U+00A0 en el término. Buscar solo sobre mdliteral::textOf haría que el espacio normal dejara de encontrar el duro, que hoy funciona.

**Arreglo propuesto.** Buscar sobre mdliteral::textOf(document) y tratar el espacio normal del término como equivalente al duro, o normalizar U+00A0 en el término.

### 344. [CORREGIDO] Al reemplazar con expresiones regulares, los grupos ($1) se escriben tal cual

**Gravedad:** baja · **Dónde:** `src/widgets/findreplacebar.cpp:378`

**Caso.** Con Regex, buscar '(\w+) (\w+)' en 'Juan Pérez' y reemplazar por '$2, \1': el documento queda con el texto literal '$2, \1'. Lo habitual en un reemplazo con regex es '\1' o '$1'. El manual no dice que no se admitan.

**Comprobación.** Comportamiento reproducido: 'Juan Pérez' con /(\w+) (\w+)/ y reemplazo '$2, \1' queda '$2, \1érez' (la 'é' sin cubrir es el fallo del índice 0, no este). El informe dice que queda el literal '$2, \1'; en ese ejemplo queda además 'érez'. Causa: mdfind::Match solo lleva start y length, y replaceOne/replaceAll insertan m_replaceEdit->text() tal cual. Matiz: es una función que falta, no una regresión. Ni el manual ni la interfaz prometen grupos en el reemplazo, aunque tampoco avisan de que no los hay. Es lo que se espera de un reemplazo con regex y el resultado sustituye texto por '$1' literal, pero se deshace con un Ctrl+Z.

**Arreglo propuesto.** Guardar los grupos capturados en Match y expandir \N y $N cuando Regex está activo; si no se quiere admitir, decirlo en el manual.

### 345. [CORREGIDO] Tras mover una sección en el esquema, el cursor salta al final del documento

**Gravedad:** baja · **Dónde:** `src/editor/editorstack.cpp:1107`, `src/editor/editorstack.cpp:1109`, `src/editor/editorstack.cpp:850`

**Caso.** Con el cursor en 'uno' (sección A), arrastrar C delante de B en el esquema y seguir escribiendo: lo tecleado aparece al final del documento, no donde estaba el cursor. Con un documento largo la vista no se mueve, así que se escribe fuera de lo que se ve.

**Comprobación.** Reproducido emitiendo sectionMoveRequested, la señal que lanza el arrastre en el panel, con 61 secciones y el cursor en la posición 5: tras mover, el cursor queda en 825 de 826 (final), con el scroll en 0 de 3806 y el cursor fuera de la vista. Al teclear, 'HOLA' aparece tras 'texto 59.'. Causa: replaceBody hace select(Document), removeSelectedText e insertFragment, y el cursor del editor acaba al final; nadie lo repone. Limpiar Markdown, que el informe no ejecutó, también lo hace: con el cursor en 3 acabó en 15 de 16. Se puede deshacer y no se pierde nada.

**Arreglo propuesto.** Guardar el cursor antes (encabezado que lo contiene y desplazamiento dentro de la sección) y reponerlo al terminar replaceBody.

**También visto como:** «Limpiar Markdown» deja el cursor al final del documento, en la vista de código y en la visual; «Limpiar Markdown» sobre un documento ya limpio crea un paso de deshacer y lleva el cursor al final.

### 346. [CORREGIDO] Un encabezado que solo tiene una fórmula o una imagen sale en blanco en el esquema

**Gravedad:** baja · **Dónde:** `src/markdown/outline.cpp:28`

**Caso.** Abrir un documento con '# $\frac{a}{b}$' o '# ![logo](x.png)': la entrada del esquema no tiene texto. Ir a encabezado y el índice (TOC) usan el mismo texto. Esperado: el TeX o el texto alternativo.

**Comprobación.** Reproducido abriendo un .md: '# $\\frac{a}{b}$', '# ![logo](x.png)' y '# [![Build](a.svg)](https://x)' dan texto vacío en headingsOf y en las entradas del OutlinePanel, y tableOfContentsMarkdown genera '- ' vacíos. Con texto alrededor sale 'Con  dentro', sin la fórmula y con doble espacio. '# $x^2$' (sin 2D) sí sale: 'x2'. Causa: outline.cpp:28 quita los U+FFFC sin sustituirlos. El caso de la imagen es realista: muchos README empiezan por '# ![logo](…)'. «Ir a encabezado» y el índice del EPUB usan la misma función (leído, no ejecutado). La entrada sigue siendo navegable, solo falta el rótulo.

**Arreglo propuesto.** Al recorrer los fragmentos del encabezado, sustituir el objeto de fórmula por texToUnicode de su TeX y la imagen por su texto alternativo.

### 347. [CORREGIDO] Plegar una sección en el esquema pliega también las que se llaman igual

**Gravedad:** baja · **Dónde:** `src/widgets/outlinepanel.cpp:267`

**Caso.** Con '# A / ## Ej / ### k1' y '# B / ## Ej / ### k2', plegar el «Ej» de A y seguir escribiendo: al refrescarse el panel se pliega también el «Ej» de B. Esperado: solo el que se plegó.

**Comprobación.** Reproducido en MainWindow con '# A/## Ej/### k1' y '# B/## Ej/### k2': al plegar el primer Ej quedan (plegado, abierto); tras teclear una letra al final y pasar el temporizador de 300 ms, los dos están plegados. Causa: en buildTree la KeyRole de Markdown es solo h.text; la ruta del padre y el contador de repetidos solo se aplican con m_isData, y applyViewState pliega todo lo que tenga esa clave. CLAUDE.md dice que lo desplegado se recuerda 'por ruta, no por texto: se repite', pero en el apartado de datos; para Markdown no está documentado como limitación. Matiz para el arreglo: tst_outlinepanel exige que m_toggled contenga 'A', que se sigue cumpliendo en la raíz con la clave por ruta.

**Arreglo propuesto.** Usar también en Markdown la clave por ruta y número de repetición.

### 348. [CORREGIDO] Aceptar el diálogo con un snippet o una plantilla sin nombre lo borra sin avisar

**Gravedad:** baja · **Dónde:** `src/markdown/snippets.cpp:17`

**Caso.** En Gestionar snippets, vaciar el nombre de uno que tiene cuerpo y pulsar Aceptar: desaparece y su texto se pierde sin mensaje. En Guardar como plantilla ocurre igual si se deja el nombre vacío. Esperado: pedir un nombre o poner uno.

**Comprobación.** Reproducido por la vía real: acción «Gestionar snippets...», seleccionar el que tiene cuerpo, vaciar el nombre y pulsar Aceptar. El diálogo se cierra sin mensaje y en los ajustes solo queda el otro snippet; el cuerpo se pierde. También ejecutado con plantillas (MainWindow::manageTemplates, vaciar el nombre y Aceptar): quedan 0. «Guardar como plantilla» usa el mismo diálogo y el mismo guardado (leído, no ejecutado). Causa: accepted va directo a QDialog::accept sin validar (snippetsdialog.cpp y usertemplatesdialog.cpp) y serialize() salta las entradas sin nombre (snippets.cpp:17, usertemplate.cpp). Que serialize descarte las sin nombre es deliberado según su comentario; lo que falta es validar o avisar en el diálogo. Baja: exige que el usuario borre el nombre él mismo, porque «Añadir» ya pone uno por defecto. No consta en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Validar en accept(): si hay cuerpo y no hay nombre, seleccionar esa entrada y pedirlo, o usar la primera línea del cuerpo.

### 349. [CORREGIDO] El signo & de los nombres no se ve en las pestañas ni en los menús

**Gravedad:** baja · **Dónde:** `src/app/mainwindow.cpp:1207`, `src/app/mainwindowmenus.cpp:731`

**Caso.** Un snippet llamado 'R&D' aparece como 'RD' en Insertar > Snippet, con la D como tecla de acceso. Lo mismo con las plantillas de usuario (línea 261).

**Comprobación.** Reproducido y capturado el menú pintado: el snippet «R&D» se ve como «RD» con la D subrayada, y la plantilla de usuario «P&L» como «PL» con la L subrayada; QKeySequence::mnemonic da Alt+D y Alt+L. Causa: addAction(s.name) en rebuildSnippetsMenu y addAction(name) en rebuildTemplateMenu (src/app/mainwindowmenus.cpp) pasan el nombre del usuario sin duplicar los &. Solo afecta al rótulo; el snippet guardado conserva su nombre. En plantillas, el escape debe aplicarse a las del usuario. No consta en ERRORES-DETECTADOS.md. El programa ya duplica los & en src/app/mainwindow.cpp:584.

**Arreglo propuesto.** Duplicar los & del nombre (&&) al crear la acción, como ya se hace en updateProblem.

**También visto como:** El «&» de los nombres se pierde en pestañas, menús y mapa de caracteres.

### 350. [CORREGIDO] «Limpiar Markdown» junta listas distintas y convierte en código, o al revés, lo que sigue a algunas viñetas

**Gravedad:** baja · **Dónde:** `src/markdown/markdowntidy.cpp:110`

**Caso.** `- a`, `- b`, línea en blanco, `* c`, `* d` son dos listas; tras limpiar es una sola, y con espacio entre elementos. `-     codigo` (una viñeta con código sangrado) pasa a `- codigo`, texto normal. `*   a` seguido de un bloque de código a 8 espacios: el código gana dos espacios delante, porque la viñeta se estrecha y lo que va debajo no se mueve.

**Comprobación.** Ocurre, pero en menos sitios de lo que da a entender. (1) Dos listas contiguas `- a/- b` y `* c/* d` pasan a ser una sola, y suelta, en WYSIWYG y en fuente: el documento canónico conserva los dos signos y tidy los iguala (pandoc -f commonmark lo confirma). (2) `-     codigo` y `*   a` con código a 8 espacios solo fallan si se teclean o pegan en la vista de fuente y se limpia antes de volcar: al abrir un archivo así, el programa ya lo muestra como valla y la limpieza no lo estropea. En ese caso limitado sí se reproduce: `- codigo` queda como texto y el código gana dos espacios. Causa: bulletRe en markdowntidy.cpp, que cambia signo y espacios sin mirar la lista anterior ni lo que cuelga. Uniformar las viñetas a `- ` es intención documentada; el fallo es el cambio de estructura. Se pide a mano, se puede deshacer y no pierde texto: baja.

**Arreglo propuesto.** Cambiar solo el signo de la viñeta y conservar los espacios que la siguen, o mover también la sangría de lo que cuelga de ella. No cambiar el signo si la lista anterior es contigua y usa otro distinto.

### 351. [CORREGIDO] Pegar una página con muchas tablas anidadas congela la ventana

**Gravedad:** baja · **Dónde:** `src/editor/focuseditor.cpp:217`

**Caso.** Ctrl+V de un HTML con 18 tablas una dentro de otra tarda 3 s; con 24 serían unos tres minutos, con la aplicación sin responder. Son raras fuera de correos reenviados muchas veces o de contenido malicioso. La vista previa de HTML ya las aplana con withoutDeepTables; el pegado no.

**Comprobación.** Con Ctrl+V de N tablas anidadas: 10 niveles 27 ms, 14 152 ms, 15 277 ms, 16 540 ms, 17 1034 ms, 18 2079 ms; se dobla por nivel (la sonda va sin optimizar, pero el coste es de Qt). Pasando el mismo HTML por mdhtmlpage::withoutDeepTables, 21-28 ms en todos los casos, así que el arreglo propuesto funciona. FocusEditor::insertFromMimeData lo entrega tal cual a QTextEdit. No he medido más de 18 niveles: 20 serían unos 8 s y 24 unos 2 minutos, por extrapolación. Gravedad rebajada: hacen falta 18 o más tablas anidadas para notarlo de verdad, algo casi inexistente en un pegado normal. mdrichpaste::htmlToMarkdown (Pegar como Markdown) tampoco aplana, visto en el código, y convendría arreglarlo a la vez.

**Arreglo propuesto.** Pasar el HTML por mdhtmlpage::withoutDeepTables antes de entregarlo a QTextEdit::insertFromMimeData.

### 352. [CORREGIDO] La tipografía inteligente pone comillas de cierre donde toca abrir tras ¡, ¿ o una raya

**Gravedad:** baja · **Dónde:** `src/markdown/texttransform.cpp:64`

**Caso.** `¡"Hola"! ¿"Qué"? —"Dijo"` da `¡”Hola”! ¿”Qué”? —”Dijo”`. También `"'a'"` da `“’a’` en vez de `“‘a’`. Esperado: `¡“Hola”!`. Son signos corrientes en español.

**Comprobación.** Reproducido con la función y con la acción de menú «Tipografía inteligente» en MainWindow: `¡"Hola"! ¿"Qué"? —"Dijo"` da `¡”Hola”! ¿”Qué”? —”Dijo”`; `"'a'"` da `“’a’”`; `«"x"»` da `«”x”»`. Causa: atOpen (texttransform.cpp:64) solo admite inicio, espacio y ( [ {. El manual promete comillas «según el contexto» y el idioma de origen es el español, donde ¡ y ¿ ante comillas son corrientes. También falla en la vista de fuente con marcas delante: `*"hola"*` da `*”hola”*`. Cuidado con el arreglo: tras una raya `—` la comilla puede ser de cierre (`"Pero—"`), así que conviene mirar también el carácter siguiente. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Añadir a atOpen `¡`, `¿`, `—`, `–`, `«`, `“`, `‘`, y tratar una comilla recta anterior que acaba de abrir como apertura.

### 353. [CORREGIDO] Se avisa de un error en un diagrama que ya está corregido

**Gravedad:** baja · **Dónde:** `src/diagram/diagramcontroller.cpp:253`

**Caso.** Dejar un diagrama roto un instante (se lanza el dibujo) y corregirlo enseguida: cuando falla el dibujo antiguo sale igualmente «No se pudo previsualizar el diagrama… revisa su sintaxis». El comentario del código dice que solo se avisa si la fuente rota sigue quieta. Además, con PlantUML el motivo es siempre «(ERROR)», porque se toma la primera línea de stderr y la útil es la tercera.

**Comprobación.** Reproducido con el plantuml real, tecleando «esto no vale » en el código y borrándolo. Sale «No se pudo previsualizar el diagrama PlantUML: revisa su sintaxis (ERROR).» con el código ya en «A -> B» y su imagen puesta, tanto si se corrige durante el dibujo como si se corrige después del fallo y antes de los 1,5 s. Causa: notifyPendingFailure no comprueba que la fuente siga en el documento, y onRendered solo cancela el aviso si la fuente que falló es la misma que se acaba de dibujar. Contradice la intención escrita en el .h y el .cpp («solo si la fuente rota se queda quieta»). También cierto lo del motivo: stderr es «ERROR\n<línea>\nSyntax Error?\n…» y se toma la primera línea. Solo es un mensaje de 8 s en la barra de estado.

**Arreglo propuesto.** En notifyPendingFailure, salir si ninguna región de scanRegions() tiene esa fuente. Para PlantUML, usar la línea 3 (y el número de línea de la 2) como motivo.

### 354. [CORREGIDO] La memoria crece sin límite mientras se edita un diagrama

**Gravedad:** baja · **Dónde:** `src/diagram/diagramrenderer.cpp:113`

**Caso.** Cada pausa al escribir un diagrama genera una imagen nueva sin comprimir que se guarda en m_cache, y otra referencia como recurso diagram://<hash> del documento, hasta cerrar la pestaña. Un diagrama de 1500×1000 son 6 MB por pausa: una tarde de trabajo puede ser más de 1 GB. Esperado: conservar solo las recientes.

**Comprobación.** Visto con plantuml real: tres pausas al editar llevan m_cache de 3 a 6 imágenes (unos 220 KB en total con un diagrama mínimo), con una sola preview en el documento. En diagramrenderer.cpp solo hay m_cache.insert, sin límite ni borrado, y setPreviewBlock añade con addResource un recurso diagram://<hash> por cada fuente, que tampoco se retira. Ambos viven hasta cerrar la pestaña. Matiz: la imagen de la caché y la del recurso comparten datos (QImage), así que no se duplica la memoria. La cifra de más de 1 GB es una extrapolación con diagramas grandes y cientos de pausas, no una medida.

**Arreglo propuesto.** Usar QCache<QString, QImage> con coste en bytes (unos 64 MB) y retirar del documento el recurso de las previews huérfanas que ya no estén en el historial.

### 355. [CORREGIDO] La descarga del diccionario puede quedarse esperando para siempre

**Gravedad:** baja · **Dónde:** `src/spell/dictionaryinstaller.cpp:63`

**Caso.** Con una conexión que acepta y no contesta (portal cautivo, red caída a mitad), la barra se queda en «Descargando el diccionario…» sin fin, no sale el aviso con «Reintentar», y cualquier otra descarga en esa pestaña se ignora en silencio porque m_busy sigue activo.

**Comprobación.** Reproducido con sonda propia (b.cpp en la misma carpeta) y otro caso: servidor local que manda cabeceras y un trozo del cuerpo y se calla. A los 39 s: finished=0, peticiones=1, busy=1; el install("de") intermedio no hizo petición ni avisó. transferTimeout vale 0 (sin límite) en la petición y en el gestor, y no hay setTransferTimeout en src. Vía real: botón «Descargar e instalar» -> SpellController::downloadDictionary, que pone «Descargando el diccionario…» con duración 0 y llama a install(), que con m_busy vuelve sin decir nada. Matices: no bloquea la interfaz, y el instalador es por pestaña, así que otra pestaña o reiniciar lo resuelven. Un portal cautivo que responda con una redirección o un error sí terminaría; el caso es el de una conexión que se queda muda.

**Arreglo propuesto.** Poner request.setTransferTimeout(30000) en las dos peticiones y, si está ocupado, emitir finished(false, …) o encolar en lugar de volver sin más.

### 356. [CORREGIDO] Una palabra con una parte en negrita se subraya como falta y no ofrece sugerencias

**Gravedad:** baja · **Dónde:** `src/highlight/codehighlighter.cpp:213`

**Caso.** Escribir «sub**raya**do» (o resaltar las iniciales de unas siglas, «**H**iper…»): el subrayado mira cada trozo de formato por separado y marca «sub», aunque «subrayado» es correcta. El menú contextual mira la palabra entera, la ve bien y no da sugerencias ni «Ignorar», así que no hay modo de quitarlo. También marca el resto suelto tras una fórmula o un superíndice («ésimo», «H» de H~2~O).

**Comprobación.** Reproducido en MainWindow con el showContextMenu real: en «El subrayado y el sub**raya**do.» se subraya [sub] solo en la segunda, y el menú sobre ese trozo trae únicamente las acciones estándar (Undo, Redo…), sin sugerencias, «Añadir» ni «Ignorar». Causa: highlightSpelling tokeniza cada QTextFragment (forEachProseFragment) y showContextMenu tokeniza block.text() entero, aunque su comentario dice «misma tokenización que el subrayado». También confirmado «$n$ésimo» -> [ésimo] y «H~2~O» -> [H], los dos sin opciones en el menú (en H2O la palabra entera lleva dígito y se descarta). Corrección menor: «do» y «raya» no se marcan porque son palabras válidas; se marca solo el trozo que no lo sea. Es solo presentación y no afecta al Markdown.

**Arreglo propuesto.** Tokenizar el texto completo del bloque y descartar las palabras que toquen un fragmento excluido (código, fórmula, enlace), con una función común para el resaltado y el menú.

### 357. [CORREGIDO] El corrector subraya como faltas las etiquetas, los avisos, los atajos de símbolos y los ordinales

**Gravedad:** baja · **Dónde:** `src/highlight/codehighlighter.cpp:212`

**Caso.** Documento en español con etiquetas HTML, un aviso de GitHub, un shortcode sin expandir, notas con identificador o los ordinales corrientes «1.º», «2.ª» y «nº»: todo sale como falta. Esperado: no corregir nombres de etiqueta y atributo, marcadores ni ordinales.

**Comprobación.** Reproducido en MainWindow con es_ES: «El 1.º y la 2.ª, nº 5, n.º 5.» marca [º][ª][nº][n][º]; «[!WARNING]» marca [WARNING]; «<span class="rojo">…<br>» marca [span][class][span][br]; «<div align="center">» marca [div][align][center][div]; «:smile:» marca [smile]; «[^nota-xx]» y su definición marcan [xx]. Causa: forEachProseFragment solo excluye monoespaciado, fórmulas y enlaces, y º/ª son letras (Lo) para isLetterOrNumber. No consta como limitación en CLAUDE.md ni en ERRORES-DETECTADOS.md. Matices: «[!NOTE]» no se marca con este diccionario, así que depende de la palabra; aquí el menú sí ofrece «Ignorar» y «Añadir al diccionario», de modo que el usuario puede quitarlo. Lo más claro como defecto son los ordinales, corrientes en español, y las etiquetas HTML y el marcador de aviso, que son sintaxis; el shortcode sin expandir y el identificador de nota son más discutibles. Molestia visual sin efecto en el documento.

**Arreglo propuesto.** En forEachProseFragment, saltar los tramos de etiqueta HTML (mdhtml ya los reconoce), el marcador de admonición y los rótulos [^id]; en tokenize, descartar las palabras formadas solo por º/ª y la forma «nº».

### 358. [CORREGIDO] El manual nombra menús y órdenes que en el programa se llaman de otra manera

**Gravedad:** baja · **Dónde:** `src/help/help-app_fr.md:184`

**Caso.** El usuario lee el manual en su idioma y busca la orden citada. En francés el manual dice «Insérer → Lien…», pero el menú se llama «Insertion». En portugués dice «Ver → …» en todas partes y el menú es «Exibir». En alemán, «Ansicht → Theme» es «Design», «Einfügen → Hinweis» es «Hinweisblock» y «Nächtliches warmes Licht» es otro texto. En rumano, «Inserare → Link…» es «Legătură…» y «Casetă» es «Casetă evidențiată». En neerlandés, «Beeld → Markdown-bron» es «Markdown-broncode» y «Tekst omzetten» es «Tekst transformeren». En los diez idiomas, incluido el español, se cita «Formato → Encabezado», y ese menú no tiene ningún submenú ni orden «Encabezado»: están H1 a H6 sueltos.

**Comprobación.** Cotejados manual, .ts y mainwindowmenus.cpp. Francés: el manual dice «Insérer → Lien…» (líneas 184, 194, 197, 206) y el menú es «Insertion». Portugués: «Ver → …» en unas 20 rutas y el menú es «Exibir». Alemán: «Theme» frente a «Design», y «Nächtliches warmes Licht» frente a «Warmes Nachtlicht». Inglés: «Night warm light» frente a «Warm night light». Italiano: «Pulisci Markdown» frente a «Pulisci il Markdown». «Formato → Encabezado» (help-app.md:136, también en chino) no existe: el menú tiene H1 a H6 sueltos. Corrección: parte de la lista del script no son errores, sino abreviaturas del manual como «Aumentar/Disminuir sangría», que agrupa dos órdenes. Baja: es documentación, y la orden se encuentra igualmente.

**Arreglo propuesto.** Corregir los manuales con los textos reales de los .ts y añadir una prueba como menunames.py a tst_help o a check-translations.sh. En vez de «Formato → Encabezado», escribir «Formato → H1…H6».

### 359. [CORREGIDO] El paquete de macOS lleva los diccionarios sin sus licencias

**Gravedad:** baja · **Dónde:** `scripts/fetch-dictionaries.sh:73`

**Caso.** El job de macOS llama a fetch-dictionaries.sh sin GITHUB_TOKEN (el de Windows sí lo pasa), así que auth=() queda vacío. Con el bash 3.2 de macOS y «set -u», expandir "${auth[@]}" vacío es un error «unbound variable». Como está dentro de «if listing=$(...)», no detiene el script: entra en la rama «licencias sin traer» para los nueve idiomas. El DMG se publicaría con los diccionarios y con licenses/ vacía, cuando el propio script dice que las licencias viajan con ellos.

**Comprobación.** No ejecutable aquí: solo hay bash 5.2, donde la expansión vacía funciona (comprobado). El razonamiento es correcto: el script usa set -u, auth=() queda vacío porque el job de macOS no pasa GITHUB_TOKEN (el de Windows sí), y en bash anterior a 4.4 "${auth[@]}" vacío da «unbound variable». Dentro del $(...) del if solo falla la subshell y se entra en la rama else, así que no se trae ninguna licencia y el empaquetado sigue. Depende de que el runner macos-15 use el bash 3.2 del sistema; el workflow no instala otro. Baja: el comentario del script ya acepta seguir sin licencias si la API falla, y THIRDPARTY-DICTIONARIES.txt queda con el enlace a la licencia de cada idioma. No afecta al funcionamiento del programa, solo al cumplimiento de licencias del DMG.

**Arreglo propuesto.** Usar ${auth[@]+"${auth[@]}"}, pasar GITHUB_TOKEN también en el job de macOS y hacer que falle el empaquetado si no se trae ninguna licencia.

### 360. [CORREGIDO] El guion de compilación falla en macOS si se ejecuta sin opciones

**Gravedad:** baja · **Dónde:** `build.sh:44`

**Caso.** En macOS, sistema para el que el README documenta ./build.sh («Linux / macOS»), ejecutar «./build.sh» sin opciones. Con el bash 3.2 del sistema termina en «args[@]: unbound variable» antes de compilar nada.

**Comprobación.** No ejecutado: solo hay bash 5.2 y ninguna imagen local con 3.2. La causa se sostiene: el CHANGES de bash (/usr/share/doc/bash/CHANGES.gz) dice que solo desde la serie 4.4 un array vacío con nounset deja de dar «unbound variable». build.sh:5 activa -u y la línea 44 hace set -- "${args[@]}" con args=() si no hay argumentos, así que con el /bin/bash 3.2 de macOS aborta. Correcciones: el README no documenta «./build.sh» a secas en «Linux / macOS», sino las órdenes de cmake y el atajo «./build.sh -x example.md», que lleva argumentos y no falla por esto. «./build.sh» sin nada sale en la ayuda del propio script y en CLAUDE.md. Con un bash de Homebrew por delante en el PATH tampoco falla (el shebang usa env). nproc ausente no aborta: con -j "" cmake sigue adelante, comprobado.

**Arreglo propuesto.** set -- ${args[@]+"${args[@]}"}, y $(nproc 2>/dev/null || sysctl -n hw.ncpu).

### 361. [CORREGIDO] La prueba de traducciones da por bueno un fallo de la herramienta y no comprueba nada

**Gravedad:** baja · **Dónde:** `tests/check-translations.sh:36`

**Caso.** Si lupdate no existe, no arranca o cambia el formato de su salida, la prueba tst_translations pasa sin haber comprobado nada. Un texto nuevo sin traducir llegaría a publicarse.

**Comprobación.** Ejecutado con un lupdate inexistente: «bash tests/check-translations.sh /no/existe src translations» imprime «Traducciones OK: completas y sincronizadas con el código.» y devuelve 0. Causa: el «|| true» de la línea 36 y que después solo se buscan los textos «(N new» y «Removed N». Matiz: la ruta la pone CMake con $<TARGET_FILE:Qt6::lupdate>, así que lo normal es que lupdate exista. El riesgo real es que falle al arrancar o que cambie su salida. La comprobación de type="unfinished" sigue funcionando, pero no detecta textos nuevos que no estén en los .ts. Es un defecto de la prueba, no del programa.

**Arreglo propuesto.** Comprobar el código de salida de lupdate y exigir que su salida contenga la línea de resumen esperada («Found N source text(s)»). Si no, fallar.

### 362. [CORREGIDO] En el menú Archivo, y en la barra de menús en francés, hay letras de acceso repetidas

**Gravedad:** baja · **Dónde:** `src/app/mainwindowmenus.cpp:186`

**Caso.** En español, abrir Archivo y pulsar C: hay tres entradas con esa letra (Guardar como, Abrir carpeta contenedora, Cerrar pestaña), así que solo mueve la selección en vez de ejecutar. En francés, Alt+A corresponde a la vez a «Affichage» y «Aide», y Alt+T a «Format» y «Tableau».

**Comprobación.** Sonda propia con MainWindow y los .qm de build. En español, Archivo repite C (Guardar como, Abrir carpeta contenedora, Cerrar pestaña), I, P, R y S. Al pulsar C con el menú abierto, este sigue abierto y solo se selecciona «Guardar como». En francés, la barra repite A (Affichage/Aide) y T (Format/Tableau): el primer Alt+A abre Affichage y el segundo Aide; con Alt+T pasa igual. Hay repetidas en el menú Archivo de los diez idiomas; en la barra, solo en francés. Corrección: en francés Alt+letra sí abre un menú, el primero, y repetir la tecla pasa al otro, así que todo sigue siendo accesible con más pulsaciones. Una de las dos R es «Abrir recientes», que estaba deshabilitada en la prueba por no haber recientes.

**Arreglo propuesto.** Repartir las letras en el código y en los .ts, empezando por la barra de menús en francés, y añadir esta comprobación a las pruebas.

### 363. [CORREGIDO] El manual dice que F10 abre la barra de menús, y en Linux no lo hace

**Gravedad:** baja · **Dónde:** `src/help/help-app.md:472`

**Caso.** En Linux, quien trabaja solo con teclado lee en «Accesibilidad» que «F10 o Alt abre la barra de menús» y pulsa F10: no pasa nada. Alt sí funciona.

**Comprobación.** Sonda propia con el MainWindow real, estilo Fusion y teclas enviadas a la ventana: F10 no deja entrada activa ni abre ningún menú; Alt sí activa la barra. La frase está en los diez manuales (help-app.md:472 y sus traducciones). Además, el comentario de mainwindowmenus.cpp:830-831 parte de la misma idea equivocada («F10 no se usa: la reserva Qt para abrir la barra de menús»), y convendría corregirlo a la vez. Probado en offscreen, no en un escritorio real. No se comprobó Windows, donde F10 la trata el propio sistema.

**Arreglo propuesto.** Añadir un QShortcut F10 que active la primera entrada de la barra, o quitar F10 de los manuales.

### 364. [CORREGIDO] El manual sigue diciendo que la barra de tabla flota sobre la tabla

**Gravedad:** baja · **Dónde:** `src/help/help-app.md:242`

**Caso.** El manual dice que al entrar en una tabla «aparece una barra flotante sobre ella». Ahora es una fila fija encima del editor, que desplaza el documento al aparecer; el usuario la busca junto a la tabla.

**Comprobación.** Cotejo de textos, sin sonda. help-app.md:242 dice «aparece una barra flotante sobre ella», y lo mismo dicen las nueve traducciones, incluidas la francesa (fr:247) y la italiana (it:242), «barre flottante» y «barra flottante», que el informe no citaba. CLAUDE.md dice expresamente que TableToolbar es una fila propia encima del editor y no un overlay. README.md:134 repite el error («a floating bar appears over the table») y también hay que cambiarlo. Es documentación desfasada: la función no falla.

**Arreglo propuesto.** Cambiarlo en los diez manuales por algo como «aparece una fila de botones encima del editor».

### 365. [CORREGIDO] Al instalar en una carpeta con espacios, el lanzador no funciona

**Gravedad:** baja · **Dónde:** `install.sh:124`

**Caso.** PREFIX="$HOME/Mis programas" ./install.sh. El .desktop queda con «Exec=/home/x/Mis programas/bin/md-editor %F» sin comillas, y el programa no se puede abrir desde el menú ni con doble clic.

**Comprobación.** Reproducido con el mismo sed de install.sh (línea 130 del script) y un ejecutable de prueba en una carpeta «Mis programas/bin». Con el .desktop resultante, «gio launch» responde que no se pudo cargar la información de la aplicación y no arranca nada; con Exec="ruta" %F entre comillas arranca y recibe el archivo. desktop-file-validate no avisa. No se ejecutó install.sh entero. Solo afecta a un PREFIX con espacios, poco habitual; con /usr/local y ~/.local, los documentados, no ocurre salvo que el propio HOME tenga espacios. Por lectura, un «&» o un «|» en la ruta también estropean el sed.

**Arreglo propuesto.** Escribir Exec="$DEST" %F entre comillas y escapar en la ruta los caracteres especiales de sed.

### 366. [CORREGIDO] El programa instalado con el guion de instalación va más lento porque se compila sin optimizar

**Gravedad:** baja · **Dónde:** `install.sh:99`

**Caso.** «sudo ./install.sh», la instalación recomendada en el README, configura sin CMAKE_BUILD_TYPE y el binario instalado va sin -O. Abrir y guardar documentos largos tarda casi el doble que en los paquetes publicados, que usan Release.

**Comprobación.** install.sh sin -m configura sin CMAKE_BUILD_TYPE y CMakeLists.txt no pone ninguno por defecto. build/CMakeCache.txt lo tiene vacío y flags.make da solo «-std=gnu++17», sin -O; los paquetes de release.yml usan Release. Medida propia con el manual repetido tres veces (85 603 caracteres), frente a -O2 en src/markdown y src/math: cargar pasa de unos 79 a 57 ms y serializar de unos 63 a 50 ms. Corrección: la diferencia medida es de un 25-40 %, no «casi el doble», y son decenas de milisegundos en documentos largos, porque buena parte del tiempo es de Qt, que ya va optimizado. No es un resultado incorrecto, sino una mejora de rendimiento. El README llama «opcional» a esta instalación, no «recomendada».

**Arreglo propuesto.** En CMakeLists.txt, poner Release si no se indica CMAKE_BUILD_TYPE y el generador es de configuración única, o pasar -DCMAKE_BUILD_TYPE=Release en install.sh y build.sh.

### 367. [CORREGIDO] El wiki dice que se instala la versión de tamaño mínimo, y solo ocurre con una opción

**Gravedad:** baja · **Dónde:** `wiki/Instalacion.md:46`

**Caso.** El wiki dice «El script install.sh compila una build de tamaño mínimo» y da la orden «sudo ./install.sh». Esa orden instala la build normal de build/; la mínima necesita -m, que no se menciona en ese apartado.

**Comprobación.** Cotejo de textos. Los diez archivos wiki/Instalacion*.md (es, en, de, fr, it, nl, pl, pt, ro, zh) dicen en la línea 46 que install.sh compila una build de tamaño mínimo y dan «sudo ./install.sh» sin mencionar -m. En el script, MINIMAL=0 por defecto y sin -m se usa build/, la build normal; solo -m usa build-min/ con MinSizeRel. La ayuda del propio script y CLAUDE.md lo explican bien, y el README no afirma nada del tamaño. Solo es documentación desfasada.

**Arreglo propuesto.** Corregir la frase y añadir el ejemplo con -m en todos los idiomas del wiki.

### 368. [CORREGIDO] Las pruebas de los paquetes publicados no detectan que falte una pieza de Qt

**Gravedad:** baja · **Dónde:** `.github/workflows/release.yml:141`

**Caso.** Si linuxdeploy o windeployqt olvidan un plugin (por ejemplo, el de SVG o el de plataforma), el paso de humo puede pasar igual. install-qt-action exporta QT_PLUGIN_PATH hacia el Qt del runner, y ni el paso de Linux ni el de Windows lo limpian; en Windows solo se recorta PATH. El comentario del paso dice que sirve justo para detectar eso.

**Comprobación.** El título se confirma, pero la causa principal no es la que da el informe.

REPRODUCCIÓN LOCAL (build/md-editor copiado a una carpeta con qt.conf hacia un directorio de plugins propio, con el mismo arranque que el paso de humo: offscreen, MD_EDITOR_NO_POPUPS y smoke.md). Matiz: esperé 6 s en vez de 10.
(a) Sin ningún plugin y sin QT_PLUGIN_PATH: aborta con «Could not find the Qt platform plugin "offscreen"».
(b) Sin ningún plugin en el paquete, pero con QT_PLUGIN_PATH hacia el Qt del sistema: sigue vivo, así que el paso daría OK con un paquete sin plugins.
(c) Solo con offscreen, sin svg ni xcb y sin QT_PLUGIN_PATH: también sigue vivo.

CORRECCIÓN: (c) demuestra que limpiar el entorno no basta. El criterio «vivo a los 10 s con offscreen» no detecta nunca que falte el plugin de SVG o de imágenes, ni el de plataforma real (xcb o windows), porque no usa ninguno. El comentario de release.yml:119-124 promete justo detectar «un plugin de Qt que linuxdeploy no metiera». El paso de macOS (release.yml:410) arranca igual con offscreen; ahí otool solo mira bibliotecas, no plugins.

NO EJECUTADO: que install-qt-action exporte QT_PLUGIN_PATH y que linuxdeploy-plugin-qt y windeployqt no incluyan offscreen es conocimiento previo. En el YAML sí se ve que ningún paso limpia esa variable, y que en Windows solo se recorta PATH.

No afecta al programa ni prueba que algún paquete publicado esté incompleto: es un hueco de la comprobación. No figura en ERRORES-DETECTADOS.md.

ARREGLO: limpiar QT_PLUGIN_PATH, LD_LIBRARY_PATH y QT_ROOT_DIR, y comprobar que los plugins esperados están en el paquete (platforms/libqxcb.so o qwindows.dll, imageformats/svg, iconengines/svg) o arrancar con la plataforma real. Ojo: si solo se limpia el entorno y se mantiene offscreen, el paso fallaría siempre si el paquete no trae ese plugin.

**Arreglo propuesto.** Quitar QT_PLUGIN_PATH, LD_LIBRARY_PATH y QT_ROOT_DIR antes de arrancar, y usar el plugin real del paquete (en Linux, xcb con Xvfb; en Windows, el nativo).

### 369. [CORREGIDO] En Flatpak con Wayland, la ventana saldría sin su icono ni su lanzador

**Gravedad:** baja · **Dónde:** `src/app/main.cpp:37`

**Caso.** Con el paquete Flatpak, el .desktop se renombra a io.github.manuelariascalleja.Markdown-editor.desktop, pero el programa anuncia siempre «md-editor» como nombre de escritorio. En Wayland, el gestor de ventanas busca md-editor.desktop, no lo encuentra y muestra un icono genérico.

**Comprobación.** La discrepancia de nombres es real, pero el efecto está exagerado.

COMPROBADO: con FLATPAK_ID definido, QGuiApplication::desktopFileName() está vacío por defecto y pasa a «md-editor» tras la llamada de main.cpp:37. Nada en src/ consulta FLATPAK_ID. El post-install del manifiesto renombra el .desktop y los iconos al app-id sin tocar ese nombre. El app_id de Wayland no coincidiría, por tanto, con el nombre del .desktop exportado.

LO QUE EL INFORME OMITE:
(1) El .desktop lleva StartupWMClass=md-editor y el manifiesto no lo cambia.
(2) La biblioteca de GNOME Shell 48.7 instalada importa meta_window_get_sandboxed_app_id y g_desktop_app_info_get_startup_wm_class. Tiene, pues, dos vías para asociar la ventana sin depender del nombre del archivo, y en GNOME el fallo descrito no debería darse.

Donde puede quedar el icono genérico es en compositores que buscan el icono solo por el nombre del .desktop. Creo que es el caso del icono de ventana de KWin (barra de título, Alt+Tab), pero es conocimiento previo, no comprobado; la barra de tareas de Plasma probablemente sí acierta por StartupWMClass.

NO EJECUTADO: la sesión es X11/Cinnamon, no hay compositor Wayland de pruebas y no se construyó el Flatpak. El paquete tampoco está publicado: el README de packaging/flatpak dice que falta el envío a Flathub.

No figura en ERRORES-DETECTADOS.md. El arreglo propuesto (usar FLATPAK_ID si existe) es correcto y barato.

**Arreglo propuesto.** Usar el valor de la variable FLATPAK_ID como nombre de escritorio cuando exista.

### 370. [CORREGIDO] Exportar a LaTeX un documento con miles de enlaces internos tarda demasiado

**Gravedad:** baja · **Dónde:** `src/export/exportlatex.cpp:137`

**Caso.** Exportar a .tex un documento de 78 KB con 2000 secciones, cada una con su ancla y un enlace a ella (un índice o un glosario grande): 4,9 s con la ventana congelada. Con 500, 0,29 s. Los demás formatos tardan menos de 0,12 s con el mismo documento.

**Comprobación.** Sonda propia con exportlatex.cpp en -O2 y documento cargado con DocumentIo: 500 enlaces internos distintos (23K) = 285 ms, 1000 (47K) = 1193, 2000 (98K) = 5019, iguales al repetir; cloneForExport del mismo documento, 11, 24 y 55 ms. Causa: linkTargets (exportlatex.cpp:137) llama por cada destino distinto a mdanchor::findTarget, que cada vez reúne todas las anclas (marksIn) y todos los encabezados (headingsOf) del documento (htmlanchors.cpp:291-305). No depende de la optimización. Con índices normales de decenas de enlaces no se nota: baja, como decía el informe.

**Arreglo propuesto.** Reunir una sola vez las anclas y los encabezados y resolver todos los fragmentos contra esas listas: una variante de findTarget que las reciba ya hechas.

### 371. [CORREGIDO] Un enlace con negrita y cursiva a la vez pierde una de las dos al guardar

**Gravedad:** baja · **Dónde:** `src/markdown/linktargets.cpp:94`

**Caso.** `**_[c](uv)_** w` se guarda como `**[c](uv)** w`. Igual `_**[c](u_v)**_` y `*__[c](u_v)__*` (esta pierde la negrita). Esperado: las dos marcas. `_[c](u_v)_` sí se conserva.

**Comprobación.** Reproducido. `**_[c](uv)_** w` -> `**[c](uv)** w`; `_**[c](u_v)**_` -> `**[c](u_v)**`; `*__[c](u_v)__*` -> `*[c](u_v)*` (pierde la negrita). Se conservan `_[c](u_v)_`, `_see [c](uv) x_`, `***[c](uv)***` y `**_see [c](uv)_**`. pandoc y markdown-it confirman que el original lleva las dos marcas. Causa: `_` se carga como subrayado y en un enlace es indistinguible del suyo; protectUnderlined (linktargets.cpp:94) solo lo anota si el `_` va tras un espacio o al principio y justo delante de `[`. No está registrado (lo dado por bueno es `[**a**](b)` -> `**[a](b)**`, que no pierde nada). Baja: solo se pierde un énfasis en una combinación concreta.

**Arreglo propuesto.** Admitir otras marcas de énfasis delante y detrás del `_` en protectUnderlined.

### 372. [CORREGIDO] Una línea muy larga de guiones gana barras en cada guardado

**Gravedad:** baja · **Dónde:** `src/markdown/linewrap.cpp:53`

**Caso.** Una línea de texto `+-----…-----+-----…-----+ | x` de más de 80 columnas (el borde de una tabla de texto) se guarda con un `\` en medio de los guiones, y con otro más cada vez que se guarda: `----\----`, luego `---\-\----`. Se lee igual, pero el archivo cambia siempre y se va llenando de barras. Esperado: que el segundo guardado no cambie nada.

**Comprobación.** Reproducido con párrafos `+---…---+---…---+ | x`. Con 60+60 guiones salen 2 barras, luego 4, luego 5, y en el cuarto guardado ya no cambia; con 200+200 siguen aumentando en cada uno de los cuatro guardados probados. Una línea `text ---…--- end` gana una barra y ya no cambia. Corrección: «cada vez que se guarda» es exagerado, porque en los casos cortos se estabiliza tras 2 o 3 guardados. Se lee igual, pues `\-` es un guion. Causa coherente con el código: el falso espacio de withBreaks (linewrap.cpp) da a Qt un sitio donde partir delante de `-`, Qt escapa ese signo al principio de línea y la barra queda al volver a unir; como esa barra desplaza los siguientes cortes, aparecen más. También confirmado lo de los corchetes: un párrafo que empieza por `[installation_path]/host-linux-[arch]/S` guarda `-[arch]` la primera vez y `-\[arch]` la segunda, y luego es estable; no ocurre si hay texto delante en mis pruebas. Contradice en parte el [CORREGIDO] de «Algunos archivos cambian otra vez al guardarlos por segunda vez».

**Arreglo propuesto.** No ofrecer sitio de corte delante de un carácter que Qt escaparía al principio de línea (`-`, `+`, `#`, `>`, cifra con punto), o quitar la barra que siga a un falso espacio.

### 373. [CORREGIDO] Pulsar Intro al principio de una tarea hecha la deja como pendiente

**Gravedad:** baja · **Dónde:** `src/app/mainwindowinput.cpp:365`

**Caso.** `- [x] dos\n- [ ] tres`. Cursor delante de «dos» e Intro para añadir una tarea encima. La casilla marcada se queda en el elemento vacío y «dos» pasa a `[ ]`. Se guarda `- [x] \n- [ ] dos`; al reabrir, el elemento vacío desaparece y se pierde que «dos» estaba hecha. Se esperaba la tarea nueva sin marcar y «dos» todavía marcada.

**Comprobación.** Reproducido con Intro real delante de «dos» en `- [x] dos`: queda un elemento vacío marcado y «dos» sin marcar. Se guarda `- [x] \n- [ ] dos\n- [ ] tres`; al reabrir, el elemento vacío no está y «dos» consta como pendiente. Escribiendo en la línea nueva: `- [x] nuevo\n- [ ] dos`, es decir, la marca pasa a la tarea equivocada. Es lo que hace QTextEdit (el bloque nuevo, que lleva el texto, nace sin marcar); el programa no lo trata. Se ve en pantalla y se corrige con un clic, de ahí la gravedad baja.

**Arreglo propuesto.** Con Intro al principio de una tarea con texto, insertar delante el elemento vacío sin marcar y dejar la casilla en el que lleva el texto.

### 374. [CORREGIDO] Aumentar la sangría del primer elemento, o dos veces seguidas, muestra un nivel que no se guarda

**Gravedad:** baja · **Dónde:** `src/editor/formatcontroller.cpp:243`

**Caso.** `- uno\n- dos`: cursor en «uno» y «Aumentar sangría». En pantalla queda en el segundo nivel, pero se guarda `- uno\n- dos` y al reabrir vuelve al primero, sin que el documento conste como modificado. Lo mismo al sangrar dos niveles por debajo del elemento de encima. Se esperaba que la orden no hiciera nada, porque Markdown no puede expresarlo.

**Comprobación.** Reproducido con la acción «Aumentar sangría». En «uno» (primer elemento) la lista pasa al nivel 2 en pantalla, el documento no consta como modificado y al guardar y reabrir vuelve al nivel 1. En «dos», pulsada dos veces, se ve el nivel 3 y se guarda y reabre como nivel 2. Es correcto que no se guarde: Markdown no expresa un nivel sin padre. El fallo es que changeListIndent (formatcontroller.cpp:218-233) no limita el nivel al del elemento anterior más uno. No se pierde texto. No está documentado como limitación.

**Arreglo propuesto.** En changeListIndent, limitar el nivel nuevo al del elemento anterior más uno, y no hacer nada en el primero de la lista.

### 375. [CORREGIDO] Cuando el archivo se recarga por un cambio en disco, la vista salta a otro sitio

**Gravedad:** baja · **Dónde:** `src/app/mainwindowsession.cpp:309`

**Caso.** Archivo de 400 líneas sin cambios locales, desplazado a la mitad y con el cursor cerca del borde superior. Otro programa añade una línea al final y el editor recarga solo. La vista del panel con foco se desplaza casi una pantalla (la línea del cursor pasa de arriba a abajo) y, en vista dividida, el otro panel se va al principio. Esperado: el mismo sitio en los dos paneles, como en la sincronización normal, que sí conserva el desplazamiento.

**Comprobación.** Sonda propia b.cpp: archivo reescrito desde fuera con una línea más y recarga automática por DiskWatcher. El cursor se queda en su línea, pero el scroll cambia: WYSIWYG solo 2254->1743, código solo 2754->2240, y en dividida el panel activo igual y el otro 900->0, con el foco en cualquiera de los dos. Causa: reloadFromDisk() solo guarda la posición del cursor del editor activo, y ni la carga ni refreshSourceFromDocument() conservan el desplazamiento (syncSourceFromDocument() sí lo hace). El comentario del código solo promete conservar «aproximadamente la posición del cursor», así que es un detalle de comodidad, sin pérdida de contenido.

**Arreglo propuesto.** En reloadFromDisk(), guardar el valor de la barra vertical (y el cursor) de los dos editores antes de cargar y reponerlos después de refreshSourceFromDocument().

### 376. [CORREGIDO] «Copiar como Markdown» de parte de una lista cambia su numeración o sus niveles

**Gravedad:** baja · **Dónde:** `src/markdown/richpaste.cpp:49`

**Caso.** En `5. a / 6. b / 7. c`, copiar «b» y «c»: se obtiene `5.  b / 6.  c`. En `- a / (sub) - b / (sub) - c / - d`, copiar de «b» a «d»: se obtiene `- b / (sub) - c / - d`, con c como hijo de b cuando eran hermanos. Esperado: 6 y 7 en el primer caso, y b y c al mismo nivel en el segundo.

**Comprobación.** Visto con la acción real: b..c de `5. a / 6. b / 7. c` => `5.  b / 6.  c`; b..d de la lista anidada => `- b / (sub) - c / - d`, con c convertida en hija de b. El cambio de numeración es discutible (el fragmento conserva el inicio de su lista), pero el anidamiento es claramente erróneo. El pegado normal da el mismo resultado.

**Arreglo propuesto.** Fijar el inicio de la lista del fragmento según itemNumber() del primer elemento seleccionado, y dar al primer bloque la misma sangría que a sus hermanos.

### 377. [CORREGIDO] Pegar una lista en un elemento recién abierto deja una viñeta vacía delante

**Gravedad:** baja · **Dónde:** `src/editor/focuseditor.cpp:217`

**Caso.** En `- uno / - dos / - tres`, pulsar Intro tras «dos» y pegar una lista copiada (`- a / - d`). Esperado: que «a» ocupe el elemento vacío, como ocurre al pegar en un párrafo vacío. Obtenido: `- dos / - / - a …`, con un elemento vacío que se guarda. Al mover elementos arrastrándolos quedan también viñetas vacías.

**Comprobación.** Reproducido: en `- uno/- dos/- tres`, Intro tras «dos» y pegar la lista `a, d` copiada del propio editor da `- dos/-/- a/- d/- tres`. Alcance más estrecho de lo dicho: con una lista de HTML externo (`<ul><li>…`) sale bien, sin viñeta vacía, y también en un párrafo vacío o al final de «dos» sin Intro. Causa exacta: el HTML que genera Qt al copiar desde el primer elemento lleva delante un `<p style="-qt-paragraph-type:empty">`, y ese párrafo vacío ocupa el elemento de destino. Se quita borrando la viñeta. No es la entrada [PENDIENTE] de ERRORES-DETECTADOS.md:122 (allí se pierden las viñetas al copiar desde la primera línea del documento). No comprobé la parte de arrastrar elementos.

**Arreglo propuesto.** Si el bloque de destino es un elemento de lista vacío y lo pegado empieza por un elemento de lista, quitar el bloque vacío que queda delante dentro del mismo paso de deshacer.

### 378. [CORREGIDO] Un bloque de HTML copiado y pegado gana dos espacios al final de cada línea

**Gravedad:** baja · **Dónde:** `src/markdown/richpaste.cpp:49`

**Caso.** Copiar un bloque `<div align="center">` / `<b>x</b>` / `</div>` y pegarlo en otra pestaña, o usar «Copiar como Markdown» con él seleccionado. Esperado: las mismas tres líneas. Obtenido: `<div align="center">··` / `<b>x</b>··` / `</div>`, con saltos forzados que no estaban.

**Comprobación.** Reproducido. Seleccionando el bloque `<div align="center">/<b>x</b>/</div>`, tanto Ctrl+C/Ctrl+V en otra pestaña como «Copiar como Markdown» dan dos espacios al final de las dos primeras líneas. El text/plain del portapapeles sale bien. Corrección: con todo seleccionado y texto delante y detrás del bloque, «Copiar como Markdown» sale CORRECTO, así que falla solo cuando el HTML es el primer bloque del fragmento. Causa ahí: insertFragment en un documento vacío funde el primer bloque con el de destino y pierde mdhtml::BlockProperty, con lo que los U+2028 se escriben como saltos forzados. Al pegar con Ctrl+V la propiedad se pierde siempre, porque pasa por HTML. En un div casi no se nota; dentro de un párrafo o un `<pre>` solo añade espacios finales.

**Arreglo propuesto.** Conservar BlockProperty en el primer bloque del fragmento y en el portapapeles propio, o usar el formato propio con Markdown.

### 379. [CORREGIDO] Pegar una imagen en la vista de código no hace nada y no avisa

**Gravedad:** baja · **Dónde:** `src/editor/focuseditor.cpp:194`

**Caso.** En la vista de código, o con el foco en ese panel en la vista dividida, pegar una captura con Ctrl+V. El manual (help-app.md:192) dice que Ctrl+V la guarda junto al .md y la inserta. Esperado: `![alt](imagen-….png)` en el fuente, o un aviso. Obtenido: nada; «Insertar > Pegar imagen» está deshabilitado.

**Comprobación.** Sonda propia con MainWindow real: se activa 'Código fuente Markdown' con su acción, se pone una QImage en el portapapeles y se envía Ctrl+V con QTest::keyClick al editor de fuente. canPaste() da true, el texto no cambia, no hay diálogo y la barra de estado sigue mostrando la ruta del archivo, sin aviso. 'Insertar > Pegar imagen' está deshabilitada. Control: Ctrl+V con texto sí pega. Causa: FocusEditor::canInsertFromMimeData acepta imágenes en cualquier FocusEditor, pero setMimeInsertHandler solo se llama para m_editor (src/editor/editorstack.cpp:173); en el de fuente cae en QTextEdit::insertFromMimeData, que con acceptRichText=false y sin texto no hace nada. Matices: que la acción de menú esté deshabilitada en la vista de código es deliberado (va en m_wysiwygActions, como insertar enlace, imagen o tabla), y en un documento literal (.txt, .json) no insertar nada sería lo normal. El defecto es la falta de aviso o de inserción en el fuente de un Markdown, donde el manual (help-app.md:192) promete Ctrl+V sin excluir esa vista. No está en ERRORES-DETECTADOS.md. Si se arregla con un manejador en el fuente, debe limitarse a Markdown; el de InsertController escribe en m_editor, así que no se puede reutilizar tal cual.

**Arreglo propuesto.** Poner también un manejador en el editor de fuente que guarde el PNG e inserte el texto de mdrender::imageMarkdown, o mostrar un mensaje en la barra de estado.

### 380. [CORREGIDO] Una pestaña que no se está viendo cambia el estado de los botones de la activa

**Gravedad:** baja · **Dónde:** `src/editor/editorstack.cpp:385`

**Caso.** Pestaña A con un bloque mermaid y el cursor al final; pestaña B activa con el cursor en una tabla. Al apagar o encender Ver > Previsualizar diagramas (o al llegar el resultado de un diagrama de A), el cursor de A se mueve y actualiza las acciones compartidas: en B se deshabilitan las órdenes de tabla aunque el cursor sigue en la tabla. En una lista se desmarca Viñetas y se apagan las sangrías. En un título se desmarca H1 y se habilita Negrita. Dura hasta mover el cursor.

**Comprobación.** Sonda propia con MainWindow real: pestaña A con un bloque mermaid, B activa y Ver > Previsualizar diagramas pulsado por su acción. Al apagarla cambia el estado de B sin mover su cursor: en una celda, «Insertar fila debajo» pasa de habilitada a deshabilitada; en una lista, Viñetas y sangría pasan de 1 a 0; en un título, H1 pasa de 1 a 0 y Negrita queda habilitada. Causa: el cursorPositionChanged del editor de A llega a refreshFormatActions() y TableController::updateActions(), que escriben en acciones compartidas sin mirar si su pestaña es la activa. Correcciones al informe: no hace falta que el cursor de A esté al final, ocurre también donde queda al abrir el archivo. El paso de encender no lo aislé (el estado ya venía mal del apagado) ni probé la llegada de un diagrama real, aunque usa la misma vía. Bajo la gravedad a baja: no toca el documento y se corrige al mover el cursor.

**Arreglo propuesto.** Que cada EditorStack sepa si es el activo (lo fija setActiveStack) y no toque las acciones compartidas si no lo es.

### 381. [CORREGIDO] En Preferencias, tras marcar y desmarcar «Seguir el sistema», la lista muestra un tema que no es el activo

**Gravedad:** baja · **Dónde:** `src/widgets/preferencesdialog.cpp:34`, `src/widgets/preferencesdialog.cpp:63`

**Caso.** Preferencias > Apariencia: elegir Monokai, marcar «Seguir el sistema» (se aplica el tema claro) y desmarcarlo. La lista sigue diciendo Monokai con el tema claro puesto, y elegir Monokai no hace nada porque el índice no cambia. Hay que escoger otro tema y volver, o reabrir el diálogo.

**Comprobación.** Reproducido en el diálogo abierto por openPreferences(): Monokai elegido, clic en «Seguir el sistema» (tema light, la lista sigue en Monokai) y otro clic para quitarlo (tema light, lista Monokai). Al desplegar la lista y pulsar Intro sobre Monokai, el tema sigue en light. Causa: makeExclusiveCombo solo escucha currentIndexChanged, que no salta al reelegir el mismo índice, y no sigue los cambios de las acciones. Solo pasa si el tema previo no coincide con el claro u oscuro que aplica el sistema.

**Arreglo propuesto.** En makeExclusiveCombo, conectar toggled de cada acción para mover el índice de la lista con las señales bloqueadas, y usar `activated` en vez de `currentIndexChanged`.

**También visto como:** Preferencias: tras activar y desactivar «Seguir el sistema», la lista de temas enseña uno que no es y no deja volver a elegirlo.

### 382. [CORREGIDO] Cancelar el diálogo de enlace deja su botón marcado

**Gravedad:** baja · **Dónde:** `src/editor/insertcontroller.cpp:122`

**Caso.** Cursor en un párrafo sin enlace, pulsar el botón Enlace y cancelar. El botón queda marcado, como si el cursor estuviera en un enlace, hasta mover el cursor.

**Comprobación.** Reproducido con clic en el QToolButton real de Enlace y el diálogo rechazado: antes marcado=0, después acción y botón marcados=1; al mover el cursor vuelve a 0. Causa: la acción es marcable, el clic la conmuta e insertLink() sale en la línea 122 sin emitir formatActionsShouldRefresh. La salida de URL y texto vacíos (línea 131) tiene el mismo defecto por lectura. Por la misma razón, cancelar sobre un enlace existente debería dejarlo desmarcado (no ejecutado).

**Arreglo propuesto.** Emitir formatActionsShouldRefresh también en las salidas tempranas (líneas 122 y 131).

### 383. [CORREGIDO] Con interlineado amplio, lo que se inserta sale con interlineado sencillo

**Gravedad:** baja · **Dónde:** `src/editor/editorstack.cpp:794`

**Caso.** Ver > Interlineado > Doble. Insertar un snippet con una lista, una tabla o una admonición. Esos bloques quedan con interlineado sencillo entre los demás al doble, hasta recargar el archivo o volver a elegir el interlineado.

**Comprobación.** Reproducido con Ver > Interlineado > Doble por su acción. Tras insertar un snippet con lista: [uno:200][dos:200][:200][a:0][b:0]. Tras Insertar > Tabla, las celdas y el párrafo siguiente quedan con lineHeight 0. Causa: insertMarkdown inserta un fragmento con su propio formato de bloque, y applyLineSpacing solo se llama al cargar, al cambiar el ajuste y al reescribir el cuerpo. No comprobé las admoniciones por separado. Es solo presentación: no llega al Markdown. Un párrafo nuevo con Intro sí hereda el interlineado.

**Arreglo propuesto.** Aplicar el interlineado a los bloques nuevos tras insertMarkdown, tableInserted y las admoniciones, dentro del mismo paso de deshacer.

### 384. [CORREGIDO] Un ajuste cambiado en otra ventana se aplica solo a las pestañas nuevas

**Gravedad:** baja · **Dónde:** `src/app/mainwindow.cpp:770`

**Caso.** Con dos ventanas, en B se activa «Resaltar línea actual», se pone Interlineado doble y se apaga Previsualizar diagramas. En A, abrir una pestaña nueva: esa pestaña sale con los ajustes de B, mientras las otras y las marcas del menú de A siguen como estaban. Esperado: que las pestañas y el menú de una misma ventana coincidan.

**Comprobación.** Reproducido con un segundo proceso real que escribe los ajustes mientras la ventana sigue abierta. Al crear después una pestaña: línea actual menú=0, p1=0, p2=1; interlineado menú=Sencillo, p1=100, p2=200; diagramas menú=1, p1=1, p2=0. Causa: configureStack lee AppSettings para la línea actual y el interlineado (y la pestaña nueva también toma de ahí los diagramas), mientras que el modo foco se toma de la acción del menú, que es lo coherente. Corrección al informe: el sitio de los dos primeros es /home/manuel/git/Escritorio/Markdown-editor/src/app/mainwindowmenus.cpp:116-117, no mainwindow.cpp:770. Exige dos ventanas en procesos distintos.

**Arreglo propuesto.** Configurar la pestaña nueva con el estado de las acciones de la ventana, o refrescar el menú y todas las pestañas al leer un valor distinto.

### 385. [CORREGIDO] La paleta de órdenes no encuentra nada si se escribe sin tildes

**Gravedad:** baja · **Dónde:** `src/app/commands.cpp:88`

**Caso.** Ctrl+Mayús+P y escribir sin tildes «estadisticas»: lista vacía. «formula» propone primero «Editar > Transformar texto > MAYÚSCULAS» y «codigo», «Nuevo desde plantilla > … > Nota diaria», en vez de Fórmula y Código. Afecta igual al francés, al polaco, etc. Esperado: comparar sin diacríticos.

**Comprobación.** Reproducido con los comandos del menú real: «estadisticas» da 0 resultados y «estadísticas» 1; «formula» da 2 (MAYÚSCULAS y minúsculas) y no incluye Fórmula, que sí sale con «fórmula»; «codigo» da 6 con «Nota diaria» primero, mientras que «código» da Formato > Código. Causa: fuzzyMatch compara letra a letra con toLower(), sin quitar diacríticos. No hay test ni comentario que lo declare intencionado, y el manual (helpdialog.cpp:60) sí descompone y quita tildes para sus anclas. Es una carencia de comodidad: la orden se encuentra escribiendo la tilde o por el menú.

**Arreglo propuesto.** Normalizar el texto y la consulta (NFD sin marcas combinantes, en minúsculas) antes de comparar en fuzzyMatch.

### 386. [CORREGIDO] Un comentario al principio de una página web convertida impide corregir la codificación que declara

**Gravedad:** baja · **Dónde:** `src/io/legacytext.cpp:175`

**Caso.** Página en ISO-8859-1 con `<!-- cerrar antes de <body> -->` en la cabecera y detrás `<meta charset="iso-8859-1">`. Convertir y guardar. Obtenido: el archivo queda en UTF-8 pero sigue diciendo iso-8859-1, así que el navegador muestra «Ã¡» por «á». Tampoco se usa el charset declarado para elegir la codificación propuesta. Esperado: `utf-8`.

**Comprobación.** Sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-r2-fallos-disco-1/p.cpp) con MainWindow::openPathInTab, diálogo de codificación y save(). Página que declara iso-8859-15 con `<!-- antes de <body> -->` delante del meta: el disco queda en UTF-8 y sigue diciendo iso-8859-15, y se propone windows-1252 en vez de la declarada. Pasa igual con `<script>var s='</head>';</script>`. El control con `<!-- nada -->` propone ISO-8859-15 y queda en utf-8. Causa: headLength (legacytext.cpp) corta en la primera aparición textual de `</head` o `<body`; afecta a declaredCharset, foreignCharsets y withUtf8Charset, y por tanto también a DocumentIo::declareUtf8. Se baja a baja: hace falta que ese texto esté en un comentario o script anterior al meta, algo raro. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** Buscar el final de la cabecera fuera de comentarios y scripts, con el mismo recorrido que el arreglo anterior.

### 387. [CORREGIDO] Un archivo con un nombre muy largo se abre pero no se puede guardar, y el aviso da una causa falsa

**Gravedad:** baja · **Dónde:** `src/io/documentio.cpp:263`

**Caso.** Abrir un .md existente cuyo nombre ocupa entre 249 y 255 bytes (por ejemplo, 124 letras cirílicas más «.md»; son nombres válidos), editar y guardar. Obtenido: no se guarda nunca, y el aviso dice «Comprueba que la unidad sigue conectada y que otro programa no tiene el archivo abierto… Motivo: Error desconocido». Esperado: guardarlo o, al menos, decir que el nombre es demasiado largo.

**Comprobación.** Reproducido con .md y .txt: nombres de 248 bytes se guardan; de 249, 250 y 255 se abren pero save() falla siempre, con «Comprueba que la unidad sigue conectada…» y «Motivo que da el sistema: Error desconocido». Causa: QSaveFile abre un temporal con el nombre más «.XXXXXX» (7 bytes) y pasa de los 255 de NAME_MAX; mdfileerr::hint no contempla ese caso. Se baja a baja: nombres así son muy raros, no se pierde nada (el aviso dice que los cambios siguen en el editor) y Guardar como con un nombre más corto funciona. El informe dice que afecta a writeUtf8File; eso no lo he ejecutado.

**Arreglo propuesto.** Si QSaveFile no abre por la longitud del nombre, usar un temporal de nombre corto en la misma carpeta y renombrarlo. Añadir en mdfileerr::hint el caso de nombre demasiado largo.

### 388. [CORREGIDO] Un archivo antiguo recién convertido se trata como si el usuario lo hubiera modificado

**Gravedad:** baja · **Dónde:** `src/app/mainwindowsession.cpp:244`

**Caso.** Abrir log.txt en windows-1252 y convertirlo sin escribir nada; otro programa le añade una línea. Obtenido: «ha cambiado en disco y tienes cambios sin guardar… perderás tus cambios», aunque no hay ninguno; y al elegir Recargar vuelve a preguntar la codificación ya elegida. Se repite con cada cambio (un registro que crece). Esperado: recargar sin preguntar y con la misma codificación.

**Comprobación.** Reproducido: log.txt en windows-1252 convertido y sin tocar queda modif=1; cada línea añadida por fuera saca «ha cambiado en disco y tienes cambios sin guardar… (perderás tus cambios)» y, al elegir Recargar, otra vez el diálogo de codificación. Repetido dos veces seguidas. Causa: load() con legacyEncoding deja la línea base vacía y onDiskExternalChange se guía por isModified(); reloadFromDisk no recuerda la codificación elegida. Que cuente como modificado es intencionado y está documentado; lo incorrecto es hablar de cambios del usuario que no existen y repetir la pregunta. Sin pérdida de datos.

**Arreglo propuesto.** Guardar en DocumentIo la codificación elegida y el contenido convertido; si el texto no ha cambiado desde entonces, recargar en silencio con esa codificación.

### 389. [CORREGIDO] La muestra del diálogo de conversión sale vacía si el texto no lleva tildes

**Gravedad:** baja · **Dónde:** `src/io/legacytext.cpp:285`

**Caso.** Abrir un .txt en UTF-16 (el «Unicode» del Bloc de notas o de Excel) con «Name<tab>Value / foo<tab>bar». Obtenido: bajo «Así se lee» no aparece nada, como si el archivo estuviera vacío o ilegible. Esperado: las primeras líneas del archivo.

**Comprobación.** Reproducido: .txt UTF-16LE con BOM y «Name\tValue\nfoo\tbar» abre el diálogo con UTF-16LE como única opción y la muestra vacía; al aceptar, el texto se carga bien. Causa: sample() descarta toda línea sin caracteres >= 0x80. Solo puede pasar con UTF-16 o UTF-32 con BOM, porque un archivo de un byte puramente ASCII es UTF-8 válido y no llega al diálogo. Solo es presentación.

**Arreglo propuesto.** Si no hay ninguna línea con caracteres no ASCII, devolver las primeras líneas no vacías.

### 390. [CORREGIDO] Guardar encima de un archivo abierto en otra pestaña no avisa y deja dos pestañas del mismo archivo

**Gravedad:** baja · **Dónde:** `src/io/filecontroller.cpp:229`

**Caso.** uno.md abierto con cambios sin guardar; en la pestaña dos.md, Guardar como… uno.md. Obtenido: dos pestañas del mismo archivo. Al volver a la primera sale «ha cambiado en disco»; con «Conservar los míos» y Guardar se borra lo que se acaba de guardar desde la otra, sin más aviso. Al abrir, el programa sí evita los duplicados. Esperado: avisar de que ese archivo está abierto en otra pestaña con cambios.

**Comprobación.** Reproducido con saveAs() desde dos.md hacia uno.md, abierto en otra pestaña con cambios: quedan dos pestañas con la misma ruta. Al volver a la primera sale «ha cambiado en disco»; con «Conservar los míos», save() devuelve éxito sin más aviso y el disco pasa de «dos» a «uno / sin guardar». Causa: saveAs/writeToFile no consultan las demás pestañas, mientras openPathInTab sí evita duplicados. Atenuantes: el diálogo de archivo pide confirmar la sobrescritura (en mi sonda esa confirmación estaba activa y la desactivé para seguir) y hay un segundo aviso donde el usuario elige conservar lo suyo; no hay pérdida silenciosa, solo falta decir que el archivo está abierto en otra pestaña.

**Arreglo propuesto.** En saveAs, preguntar a la ventana si la ruta está abierta en otra pestaña; si lo está, avisar o cerrar la otra tras confirmarlo.

### 391. [CORREGIDO] Al convertir un LaTeX antiguo a UTF-8, sus tildes salen mal al compilarlo

**Gravedad:** baja · **Dónde:** `src/io/documentio.cpp:234`

**Caso.** Abrir un .tex en ISO-8859-1 con `\usepackage[latin1]{inputenc}`, convertirlo y guardarlo. Obtenido: contenido en UTF-8 pero declarado latin1, así que pdflatex compone «EspaÃ±a»; no se avisa de que hay que cambiar la declaración. Ocurre igual con `# -*- coding: latin-1 -*-` en Python. Esperado: cambiar la declaración o avisar en el diálogo.

**Comprobación.** Reproducido con una sonda propia (/tmp/claude-1000/s/035853897578/scratchpad/work/ver-r2-fallos-disco-2/p.cpp) por la vía del usuario: MainWindow::openExternalPaths, el diálogo de codificación aceptado con la opción propuesta (Windows-1252/Latin-1) y la acción Guardar.

Resultado con el .tex: el disco queda en UTF-8 y conserva \usepackage[latin1]{inputenc}. He compilado con pdflatex. El original da «España, canción» con código 0. El convertido da «EspaÃ±a, canci3 n» con código 1, es decir, además de salir mal los acentos hay errores de compilación.

Resultado con el .py: ejecutado también. Con «# -*- coding: latin-1 -*-» se conserva la línea, y python3 pasa de imprimir «España» a «EspaÃ±a» sin ningún error.

Causa: .tex y .py no tienen fila en mdformat::all() y caen en OtherText con Charset::None. DocumentIo::declareUtf8 (documentio.cpp:236) sale enseguida, y la conversión tampoco cambia la declaración, porque charsetPattern solo conoce Html, Xml y Css. Los textos del diálogo dicen que el archivo quedará en UTF-8, pero no avisan de que el propio archivo declara otra codificación.

El esperado es razonable: el proyecto ya corrige este mismo problema en HTML, XML, DTD y CSS, y el comentario de withUtf8Charset da el mismo motivo. No aparece en ERRORES-DETECTADOS.md ni entre las limitaciones de CLAUDE.md.

Gravedad baja: no se pierde contenido, solo afecta a archivos antiguos con declaración propia y en formatos sin soporte específico, y se arregla cambiando una línea.

Correcciones al informe: el caso de Python queda comprobado, no solo deducido; y en LaTeX el daño puede ser mayor que unos acentos mal compuestos, porque con «ó» la compilación da error. Caso mínimo: un .tex en latin-1 con [T1]{fontenc}, [latin1]{inputenc} y «canción».

**Arreglo propuesto.** Reconocer también la opción de inputenc y la línea `coding:`, o avisar tras la conversión si el texto contiene una de esas declaraciones.

### 392. [CORREGIDO] En la vista de código, muchos enlaces a encabezados no llevan a ningún sitio

**Gravedad:** baja · **Dónde:** `src/markdown/htmlanchors.cpp:336`

**Caso.** En la vista de código, seguir `[x](#título-uno)` con el encabezado escrito como `Título uno` + `=====`, o encabezados con enlace (`## [Foo](http://a.b) bar`), con énfasis `_Uno_` o `__Uno__`, con imagen, con código que lleva `<b>`, con `&amp;`, o dentro de una lista, una cita o un aviso. Sale «No se encuentra...». Esperado: el mismo destino que en la visual. Además, con `T` subrayado y luego `## T`, `#t-1` deja de existir porque el primero no se cuenta.

**Comprobación.** Reproducido con findTarget sobre el documento cargado y findTargetInSource sobre el mismo fuente, que es lo que elige goToFragment según sourceMode(). La visual lo encuentra y la fuente da -1 en: título subrayado con ===, `## [Foo](http://a.b) bar`, `## _Uno_`, `## A &amp; B`, `- # En lista`, `> ## En cita` y #t-1 con el primer T subrayado. Funcionan en ambas `## Normal`, `## **Uno**` y `` ## Uno `x` ``. Causa: headingRe solo admite ^ {0,3}#{1,6} y el ancla se calcula con el Markdown sin interpretar. El caso inverso también ocurre (`## Raíz $\frac{1}{2}$ fin` con #raíz-frac12-fin: visual -1, fuente encontrado), aunque ahí no he verificado cuál es el ancla de GitHub. No comprobé los casos con imagen, con <b> en código ni en un aviso. Gravedad rebajada a baja: solo afecta a seguir enlaces desde la vista de código, con encabezados que no son los corrientes, y sale un mensaje claro sin dañar nada.

**Arreglo propuesto.** Buscar el encabezado en el documento interpretado (mdoutline::headingsOf sobre el fuente cargado) y pasar de su ordinal a la línea con el mecanismo de mdoutline::headingLines, o reconocer los subrayados y los prefijos `>` y `-` y limpiar el título de marcas.

### 393. [CORREGIDO] En la vista de código no se pueden seguir los enlaces por referencia y algunas direcciones se abren mal

**Gravedad:** baja · **Dónde:** `src/markdown/linktargets.cpp:381`

**Caso.** En la vista de código, con el cursor en `[uno][r]`, `[uno][]`, `[uno](b.md (t))`, `[uno](b.md "a \"b\" c")`, `[u [x] no](b.md)`, `www.ejemplo.com` o un correo: «No hay ningún enlace en el cursor», aunque en la visual sí lo son. Con `ver https://a.b/c.` abre `https://a.b/c.` con el punto, y con `https://a.b/c, y` incluye la coma: página inexistente. Dentro de `` `[uno](b.md)` `` sigue un enlace que es código.

**Comprobación.** Reproducido con MainWindow real, vista de fuente y la acción «Seguir enlace», tecleando el texto en el panel de código: [uno][r], [uno][], [uno](url (t)), [u [x] no](url), www.ejemplo.com y un correo dan «No hay ningún enlace en el cursor»; «https://a.b/c.» y «https://a.b/c,» se abren con el signo final; dentro de `código` sigue el enlace. Causa: mdlink::targetAt (linktargets.cpp:379-396) es una sola expresión regular sobre el párrafo, sin definiciones de referencia, sin mirar el código y con https?://[^\s<>()]+ para las direcciones sueltas. CORRECCIÓN: el alcance es menor. Al abrir un .md y pasar a la vista de fuente, el texto que se ve es el ya serializado: las referencias salen como [uno](b.md), el título entre paréntesis y las direcciones sueltas en una forma que sí se reconoce, y todos esos casos funcionan (comprobado abriendo los archivos). Solo fallan mientras el texto está recién tecleado en el panel de código. Con un archivo recién abierto fallan de verdad dos: el título con comillas escapadas ([uno](u "a \"b\" c"), sin enlace) y el código en línea o vallado, que se sigue como enlace. Por eso baja.

**Arreglo propuesto.** Resolver `[texto][ref]`, `[ref][]` y `[ref]` con las definiciones del documento, limitar la búsqueda a mdcodespan::outsideCode, quitar la puntuación final de las direcciones sueltas y admitir los títulos entre paréntesis o con comillas escapadas.

### 394. [CORREGIDO] Un enlace a un archivo que no existe no hace nada ni avisa

**Gravedad:** baja · **Dónde:** `src/app/mainwindowinput.cpp:581`

**Caso.** Ctrl+clic en `[x](noexiste.md)`: no pasa nada y no hay mensaje. En un documento nuevo sin guardar, `[x](otro.md)` entrega al sistema la dirección `otro.md`, sin carpeta: se resolverá según el directorio desde el que se lanzó el programa. Esperado: «No existe ...» y «Guarda antes el documento».

**Comprobación.** Reproducido con MainWindow y un manejador de QDesktopServices: noexiste.md se entrega como file://DIR/noexiste.md sin mensaje en la barra; en una pestaña nueva sin guardar (baseUrl vacía), otro.md se entrega como la URL relativa «otro.md», sin mensaje. openLink (mainwindowinput.cpp:548-583) solo comprueba isFile() para abrir en pestaña y, si no, cae en QDesktopServices::openUrl sin mirar el resultado. Lo que haga después el escritorio (quizá un aviso propio) no se ha probado; el programa no dice nada. Es falta de aviso, no pérdida.

**Arreglo propuesto.** Antes de delegar: si sigue siendo relativa, avisar de que el documento no tiene carpeta; si es local y no existe, mensaje en la barra de estado con la ruta; y avisar también si openUrl devuelve false.

### 395. [CORREGIDO] Los enlaces a muchas anclas escritas en HTML no encuentran su destino

**Gravedad:** baja · **Dónde:** `src/markdown/htmlanchors.cpp:28`

**Caso.** `[Arriba](#t)` con `<h2 id="t">Fin</h2>`, `<div id="t"></div>`, `<a name="t"/>`, `<a id="t" class="k"></a>`, `<a id=t></a>`, `<a id="t">Fin</a>` o `<span id="t"></span>`; tampoco `#fin` con `<h2>Fin</h2>`. Son formas corrientes en los README y sale «No se encuentra «t» en este documento».

**Comprobación.** Reproducido con «Seguir enlace» en la visual y en la fuente: con <h2 id>, <div id>, <a name="t"/>, <a id class>, <a id=t>, <a id="t">Fin</a> y <span id> sale «No se encuentra «t» en este documento»; <a id="t"></a> sí funciona. Causa: findTarget y findTargetInSource solo conocen las anclas de tagRe() (id o name como único atributo, entre comillas, vacía y con cierre) y los encabezados Markdown. Matiz: que tagRe sea estricta es deliberado para DIBUJAR la marca («Solo las vacías: con texto dentro, o con un href, es otra cosa»), pero nada documenta que el salto no deba encontrar las demás. Es una carencia de una función nueva, con aviso claro al usuario. No está en ERRORES-DETECTADOS.md.

**Arreglo propuesto.** En choose(), tras las anclas propias, buscar en el texto y en los bloques de HTML cualquier etiqueta con `id=` o `name=` (en cualquier orden, con comillas o sin ellas) y los `<h1>` a `<h6>`, sin cambiar cómo se dibujan.

### 396. [CORREGIDO] Al exportar puede incrustarse otra imagen con el mismo nombre que no es la del documento

**Gravedad:** baja · **Dónde:** `src/export/exportutil.cpp:56`

**Caso.** Documento en doc/ con `![x](foto.png)` y sin doc/foto.png; el programa se lanzó desde una carpeta que sí tiene un foto.png. En el editor la imagen falta, pero el HTML y el LaTeX exportados llevan esa otra foto. Esperado: la misma imagen que se ve, o ninguna.

**Comprobación.** Reproducido con MainWindow: con foto.png solo en el directorio de trabajo, el editor no pinta la imagen (0 píxeles rojos; control con la foto junto al .md: 1600) y toHtmlDocument incrusta data:image; sin ese archivo en el directorio de trabajo no hay data:. imageData recibe los bytes de localFileFor, cuyo segundo intento QFileInfo::exists(name) (exportutil.cpp:56) resuelve la ruta relativa contra el directorio de trabajo. Al usarla todos los que llaman a imageData, afecta a más de un formato; aquí solo se ha ejecutado HTML. Nota: un QTextEdit sin el pintor de imágenes del proyecto sí la muestra, porque Qt hace el mismo intento; en el programa no. Necesita que falte la imagen y que haya otra homónima en el directorio de arranque: raro.

**Arreglo propuesto.** Hacer ese segundo intento solo si QDir::isAbsolutePath(name).

### 397. [CORREGIDO] Importar un EPUB pequeño que se descomprime en gigas cierra el programa y se pierde lo no guardado

**Gravedad:** baja · **Dónde:** `src/markdown/epubimport.cpp:128`

**Caso.** Importar un EPUB de 1,4 MB cuyo capítulo ocupa 1,5 GB descomprimido. El programa aborta por falta de memoria si no hay suficiente. Esperado: rechazarlo con un aviso.

**Comprobación.** Reproducido con EPUB propios: uno de 204 KB con un capítulo de 200 MB de espacios llega a 1023 MB de memoria; otro de 1,2 MB con 1200 MB y el espacio de direcciones limitado a 3,5 GB termina en std::bad_alloc y abort (rc 134). MainWindow llama a epubToMarkdown(file.readAll()) sin límite ni captura, y epubimport.cpp:~118 llama a zip.fileData sin mirar el tamaño declarado. CORRECCIONES: solo pasa con un archivo hecho a propósito y elegido por el usuario, y solo aborta si falta memoria (se forzó con un límite artificial); con memoria de sobra termina. «Se pierde lo no guardado» está inflado: el borrador de recuperación se guarda con un temporizador de 5 s por pestaña, así que se perderían como mucho los últimos segundos.

**Arreglo propuesto.** Consultar antes QZipReader::fileInfoList() y no leer entradas de más de, por ejemplo, 50 MB, ni pasar de un total razonable.

### 398. [CORREGIDO] En el modo foco, al cambiar el zoom o la ventana la línea activa sale del centro o de la vista

**Gravedad:** baja · **Dónde:** `src/editor/editorstack.cpp:1175`

**Caso.** Modo foco con el cursor a media página de un documento largo; subir el zoom 8 pasos o cambiar la altura de la ventana. Obtenido: no se vuelve a centrar; con el zoom, la línea en la que se escribía queda varias pantallas más abajo. Esperado: seguir centrada.

**Comprobación.** Sonda propia: centrado y=289 de 578; ventana más alta, 289 de 878; más baja, 289 de 328 (aún visible); 'Aumentar letra' 8 veces, y=896 de 516, fuera de la vista. centerCursorLine solo se llama desde cursorPositionChanged y setTypewriterMode. Rebajado a baja: es transitorio, porque la primera tecla o movimiento del cursor vuelve a centrar (tras teclear, 258 de 516), y no se pierde nada. Con el cambio de tamaño la línea se descentra y solo se sale de la vista si se encoge bastante.

**Arreglo propuesto.** Llamar a centerCursorLine(activeEditor()) en el manejador de cambio de tamaño y al final de setContentScale o applyZoom, ya con el texto recolocado.

### 399. [CORREGIDO] El título de los avisos se lee mal por falta de contraste en todos los temas

**Gravedad:** baja · **Dónde:** `src/markdown/admonitions.cpp:190`

**Caso.** Abrir un documento con `> [!WARNING]` o `> [!TIP]`. El color del título es el mismo en los ocho temas. Obtenido, contra su propio fondo: WARNING 2,81:1 en Claro (2,55 con la luz cálida, que viene activada; 2,40 en Solarized Light), TIP 2,72, NOTE 2,78 en Monokai. En Alto contraste tampoco llegan NOTE, IMPORTANT y CAUTION. Esperado: 4,5:1, que es lo que el proyecto exige al resto del texto.

**Comprobación.** Contraste recalculado con mdtheme::contrastRatio, el acento y su tinte (alfa 28) sobre cada página; las cifras del informe coinciden. Claro: WARNING 2,81 y TIP 3,01 (2,55 y 2,72 con luz cálida). Solarized Light con luz cálida: WARNING 2,40. Monokai: NOTE 2,78. El color es fijo (types()) y se pone en el formato de carácter en renderAdmonitionsInDocument. Correcciones: «en todos los temas» vale para algún tipo de aviso en cada tema, no para todos: en Alto contraste TIP (5,67) y WARNING (6,07) cumplen, y en GitHub Dark también (4,95 y 5,30). El TIP 2,72 del informe es con luz cálida. Solo afecta a la línea del marcador, no al texto del aviso. No está en ERRORES-DETECTADOS.md. El color también sale así en el PDF.

**Arreglo propuesto.** Pintar el título desde el resaltador con un tono por tema (claro y oscuro), como ya se hace con los enlaces, y añadir la comprobación a tst_themespec.

### 400. [CORREGIDO] Varios colores del código tienen poco contraste con su fondo en algunos temas

**Gravedad:** baja · **Dónde:** `src/view/themespec.cpp:59`

**Caso.** Leer código con comentarios o números en los temas Claro, Oscuro, GitHub Light y los dos Solarized. Los colores se comprobaron contra la página, no contra el tinte del panel de código ni con la luz cálida. Obtenido: números 4,04 en Claro (3,68 con luz cálida), comentarios 3,99 en GitHub Light (3,63), comentarios 4,07 en Oscuro, y los cuatro colores por debajo de 4,5 en Solarized Light (3,78 a 4,04 con luz cálida). Esperado: 4,5:1 o más, que es el objetivo que declara el propio archivo.

**Comprobación.** Recalculado con codeBackground() compuesto sobre la página. Claro: números 4,04 (3,68 con luz cálida), comentarios 4,51 (4,11). Oscuro: comentarios 4,07. GitHub Light: comentarios 3,99 (3,63), palabras clave 4,70 (4,28). Solarized Light: 4,18/4,25/4,40/4,11 (3,84/3,91/4,04/3,78). Solarized Dark: palabras clave 4,09, cadenas 4,15 y números 4,07, pero comentarios 4,90, que sí cumple. tst_themespec solo exige 4,5 contra t.base, y el objetivo declarado en themespec.cpp es sobre la página; el código se ve casi siempre sobre el tinte. Es un defecto pequeño: el déficit es leve y se lee.

**Arreglo propuesto.** Oscurecer (o aclarar) esos tonos hasta cumplir sobre el panel de código, y medir en tst_themespec contra código y contra la página con luz cálida.

### 401. [CORREGIDO] El resaltado no se ve si dentro hay negrita, cursiva o código

**Gravedad:** baja · **Dónde:** `src/highlight/codehighlighter.cpp:195`

**Caso.** Escribir `una ==marca con **negrita** dentro== aquí`. Obtenido: ni un carácter resaltado y los `==` sueltos a la vista. `==marca entera==` sí se resalta. Esperado: resaltar todo el interior.

**Comprobación.** Abierto un .md en MainWindow y mirado layout()->formats() y la captura. `==marca entera==` lleva fondo en (6,12); `==marca con **negrita** dentro==` y ``==con `cod` ahí==`` no llevan ninguno. Causa: highlightMarks aplica spansIn a cada fragmento por separado (forEachProseFragment), y el == de apertura y el de cierre caen en fragmentos distintos. Precisión: si toda la marca cabe dentro de un mismo fragmento (`**todo ==x== aquí**`) sí se resalta. Los «==» a la vista no son parte del fallo: se ven siempre, por diseño. El Markdown no se altera.

**Arreglo propuesto.** Buscar las marcas en el texto del bloque entero, ignorando las que caigan en código o fórmulas, y aplicar el fondo a cada trozo sin perder su formato.

### 402. [CORREGIDO] El resaltado desaparece en el PDF y al imprimir, y quedan los signos ==

**Gravedad:** baja · **Dónde:** `src/export/exporters.cpp:187`

**Caso.** Seleccionar texto, Formato > Resaltar, y exportar a PDF o imprimir. Obtenido: «==marcado==» sin fondo alguno. Esperado: el fondo que se ve en pantalla. Al exportar se conservan los colores del código, pero solo los de los bloques de código.

**Comprobación.** Exportado con ExportController::exportClone + writePdf, la vía real: en el PDF «==marca entera==» sale sin fondo, y en pantalla lo tiene. Causa: el fondo es una capa del resaltador, y bakeCodeHighlighting solo copia los formatos de los bloques de código; nadie hornea las marcas. No está documentado como limitación ni en ERRORES-DETECTADOS.md. Corrección: que los signos == queden a la vista es coherente con la pantalla y con la ayuda («se guarda como texto literal»); el defecto es la pérdida del fondo, y quitar los delimitadores sería una mejora opcional. Al salir de cloneForExport, afecta por lectura también a HTML, ODF y EPUB (no ejecutado).

**Arreglo propuesto.** En cloneForExport, aplicar el fondo a los tramos de mdmark::spansIn como formato real, con un amarillo para papel, y quitar los delimitadores.

### 403. [CORREGIDO] El texto del PDF empieza demasiado cerca del borde del papel con los ajustes de fábrica

**Gravedad:** baja · **Dónde:** `src/export/exporters.cpp:462`

**Caso.** Exportar a PDF en A4 con los ajustes de fábrica. Obtenido: márgenes de unos 8 mm a izquierda y arriba. Con los números desactivados son de 23 mm, de modo que esa opción cambia además los márgenes y el número de líneas por hoja. Esperado: el mismo margen de lectura en los dos casos.

**Comprobación.** Dos PDF exportados por writePdf con el mismo documento, medidos con pdftotext -bbox en A4 (595x842 pt). Con números de página (ajuste por defecto: true) el título empieza en x=23,04 y=23,04 pt, unos 8,1 mm; sin ellos, en 66,30/66,30 pt, unos 23,4 mm. Causa: paintPaginated usa pageRect entero como cuerpo, sin margen propio, mientras que QTextDocument::print() añade 2 cm. No se pierde texto, pero la página sale casi hasta el borde y la opción del número cambia márgenes y paginación. No está documentado como intencionado. Al corregirlo hay que ajustar también clampImagesToWidth.

**Arreglo propuesto.** Dar a paintPaginated un margen de unos 2 cm alrededor del cuerpo (o fijar los márgenes de página del QPrinter al exportar), y usarlo también en clampImagesToWidth.

### 404. [CORREGIDO] La primera celda de la cabecera de una tabla no sale en negrita si va detrás de un bloque de código

**Gravedad:** baja · **Dónde:** `src/markdown/charformatfix.cpp:62`

**Caso.** Un bloque ```python``` y, tras una línea en blanco, `| Primera | Segunda |`. Obtenido, en pantalla y en el PDF: «Primera» en letra normal y «Segunda» en negrita. Esperado: toda la cabecera en negrita. Es un defecto del importador de Qt, como los que ya repara mdcharfix.

**Comprobación.** Abierto en MainWindow: con la tabla justo detrás de un bloque ```python, «Primera» tiene peso 400 y «Segunda» 700; la misma tabla detrás de un párrafo tiene las dos en 700. Se ve en la captura y en el PDF. Es un defecto del importador de Qt que mdcharfix no repara (solo encabezados y tamaño del código). Solo de presentación. Al corregirlo hay que cuidar que la negrita estructural añadida no se guarde como `**`, y anotar antes la explícita, como en los encabezados.

**Arreglo propuesto.** En mdcharfix::apply, poner la negrita estructural a los trozos de la primera fila de cada tabla que no la tengan, y comprobar que el Markdown guardado no cambia.

### 405. [CORREGIDO] En una lista dentro de una cita, la barra lateral se pinta encima de la viñeta

**Gravedad:** baja · **Dónde:** `src/editor/focuseditor.cpp:174`

**Caso.** `> texto` seguido de `> - elemento en cita`. Obtenido: la barra vertical se dibuja 8 px a la izquierda del texto del elemento, justo donde está la viñeta, y la atraviesa. Además queda más a la derecha que la barra del resto de la cita. Esperado: una barra continua a la izquierda de la viñeta.

**Comprobación.** En la captura del editor con `> texto` y `> - elemento`, la barra del elemento se pinta encima de la viñeta, y en las listas numeradas atraviesa el «1.». cursorRect().left() vale 44 en el párrafo de la cita y 84 en el elemento, y la barra va en left - kQuoteBarGap, así que además salta 40 px a la derecha respecto al resto de la cita. El comentario del código busca que siga la sangría de la cita anidada, pero cursorRect incluye también la de la lista. Solo ocurre en pantalla: la barra no se dibuja en el PDF.

**Arreglo propuesto.** Colocar la barra según el nivel de cita (sangría de la cita, sin la de la lista) y no según el inicio del texto del bloque.
