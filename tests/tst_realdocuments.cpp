// Lo que cambiaba al guardar documentos públicos de verdad, reducido a lo mínimo. Cada caso se abre,
// se guarda, y lo guardado se vuelve a abrir y a guardar: no puede cambiar otra vez.
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextList>
#include <QElapsedTimer>
#include <QtTest>

#include <limits>

#include "codeblock.h"
#include "docclipboard.h"
#include "markdownrender.h"
#include "rawhtml.h"
#include "tableedit.h"

class TestRealDocuments : public QObject
{
    Q_OBJECT

private slots:
    void splitHtmlBlockIsStillHtml();
    void sameAtAnyPosition_data();
    void sameAtAnyPosition();
    void saves_data();
    void saves();
    void blockIsOneParagraph();
    void editedBlockIsNoLongerHtml();
    void typedTagIsHtml();
    void infoGoesWithItsLanguage();
    void linkedImageKeepsItsLink();
    void typedText_data();
    void typedText();
    void typedBreaks_data();
    void typedBreaks();
    void titleThatIsNoLongerOne_data();
    void titleThatIsNoLongerOne();
    void nothingOfOursReachesTheText();
    void loneMarkInTheFile_data();
    void loneMarkInTheFile();
    void timeGrowsWithTheSize_data();
    void timeGrowsWithTheSize();
    void longParagraphs_data();
    void longParagraphs();
    void longTables();
    void manyTypedDollars();

private:
    static void load(QTextDocument &doc, const QString &md)
    {
        doc.setMarkdown(mdrender::protect(md), mdrender::kMarkdownFeatures);
        mdrender::renderPasses(&doc);
    }
    static QString save(const QString &md)
    {
        QTextDocument doc;
        load(doc, md);
        return mdtable::documentMarkdown(&doc);
    }
};

void TestRealDocuments::saves_data()
{
    QTest::addColumn<QString>("in");
    QTest::addColumn<QString>("out");
    const auto same = [](const char *name, const char *md) {
        QTest::newRow(name) << QString::fromUtf8(md) << QString::fromUtf8(md);
    };
    const auto to = [](const char *name, const char *in, const char *out) {
        QTest::newRow(name) << QString::fromUtf8(in) << QString::fromUtf8(out);
    };

    // Una tarea pegada a la cita con la que acaba el elemento de antes.
    to("tarea tras una cita", "- [x] a\n  > c\n- [x] d", "- [x] a\n\n  > c\n\n- [x] d");
    to("tarea tras una cita que acaba en blanco", "- [x] a\n  > c\n  >\n- [x] d", "- [x] a\n\n  > c\n\n- [x] d");
    to("tarea numerada tras un aviso", "1. [ ] a\n   > [!NOTE]\n   > c\n2. [x] d",
       "1.  [ ] a\n\n    > [!NOTE]\n    > c\n\n2.  [x] d");
    to("tarea tras la cita de una sublista", "- [x] a\n  - [ ] b\n    > c\n- [x] d",
       "- [x] a\n  - [ ] b\n\n    > c\n\n- [x] d");
    to("tarea tras código citado", "- [x] a\n  > ```\n  > c\n  > ```\n- [x] d",
       "- [x] a\n\n  > ```\n  > c\n  > ```\n- [x] d");
    to("tarea citada tras una cita", "> - [x] a\n>   > c\n> - [x] d\n\nfin",
       "> - [x] a\n> \n>   > c\n> \n> - [x] d\n> \nfin");
    // La cita sin nada que separa dos listas no es la de la tarea de antes.
    to("lista de tareas tras otra que acaba en una cita", "3. [x] a\n\n   > q\n\n>\n\n1. [ ] b\n2. [x] c",
       "3.  [x] a\n\n    > q\n\n1)  [ ] b\n2)  [x] c");
    to("lo mismo, sin líneas en blanco", "1. a\n   > q\n>\n1. [x] b", "1.  a\n\n    > q\n\n1)  [x] b");
    to("lo mismo, con viñetas", "- [x] a\n  > q\n>\n- [x] b", "- [x] a\n\n  > q\n\n* [x] b");
    to("lo mismo, tras un aviso y en una cita", "> - [x] a\n>   > [!NOTE]\n>   > q\n> >\n> - [x] b\n\nfin",
       "> - [x] a\n> \n>   > [!NOTE]\n>   > q\n> \n> * [x] b\n> \nfin");

    // Un elemento que empieza por otro bloque. Con una línea en blanco tras la viñeta, no sería suyo.
    to("una cita en un elemento", "- uno\n- > hola\n- dos", "- uno\n- > hola\n\n- dos");
    to("tras una línea en blanco no es suya", "- uno\n-\n\n  > hola\n\n- dos", "- uno\n-\n\n> hola\n\n- dos");
    to("ni una tabla", "-\n\n  |a|b|\n  |-|-|\n  |1|2|", "-\n\n\n|a|b|\n|---|---|\n|1|2|");
    to("un aviso en un elemento", "- > [!NOTE]\n  > hola\n- dos", "- > [!NOTE]\n  > hola\n\n- dos");
    to("cita y texto en un elemento", "1. a\n2. > c\n   > d\n\n   e\n3. f", "1.  a\n2.  > c d\n\n    e\n\n3.  f");
    to("cita en una lista citada", "> - > a\n> - b", "> - > a\n> \n> - b\n> ");
    to("una cita en la de un elemento", "1. > uno\n   > > dos\n\n   sigue\n2. otro\n3. más",
       "1.  > uno\n    >\n    > > dos\n\n    sigue\n\n2.  otro\n3.  más");
    to("una lista y una cita en la de un elemento", "- > - a\n  >   > b", "- > - a\n  >\n  >   > b");
    to("un aviso con una cita, en un elemento", "- > [!NOTE]\n  > > z", "- > [!NOTE]\n  >\n  > > z");
    to("una cita en la de un elemento, tras su texto", "- uno\n\n  > a\n  > > b", "- uno\n\n  > a\n  >\n  > > b");
    to("fórmula en una cita de un elemento", "1.  > uno\n    > > $x$ `c`", "1.  > uno\n    >\n    > > $x$ `c`");
    same("$$ de una nota y una fórmula en la cita de un elemento",
         "$$\n\\frac{a}{b}\n$$\n\n[^1]: nota \\$$\n\n-\n  - > $$E$$");
    same("$$ en un elemento y otro en una lista sin texto delante", "- nota $$ cod\n-\n  - $$~~ $$$$");
    same("$$ de una tabla en un elemento y otros más abajo",
         "- |a|$$ |\n  |---|---|\n  |b|$$x$$|\n\na$$$$ el PID es<br>  $$\n\n-\n  - x");
    same("un aviso en la cita de un elemento", "- > > a\n  > \n  > > [!NOTE]\n  > > z");
    to("un aviso tras el título de un elemento", "- # uno\n  > [!NOTE]\n  > dos",
       "- # uno\n\n  > [!NOTE]\n  > dos");
    to("elementos tras una cita, en una sublista", "- x\n    1. a\n        - > z\n    2. - b\n    3. c",
       "- x\n\n  1.  a\n      - > z\n\n  2.\n      - b\n\n  3.  c");
    to("código detrás de la cita de un elemento", "-    > x\n\n    a", "- > x\n\n```\na\n```");
    to("código detrás de la tabla de un elemento", "1.    > | a | b |\n      > |---|---|\n      > | 1 | 2 |\n\n    a",
       "1.  > |a|b|\n    > |---|---|\n    > |1|2|\n\n```\na\n```");
    same("código detrás de una cita fuera de la lista", "- a\n\n> b\n\n    c");
    to("código en un elemento, tras otro con una cita", "9.  - > uno\n\n    -     tres\n    - b",
       "9.\n    - > uno\n\n    - ```\n      tres\n      ```\n    - b");
    same("tabla en un elemento", "- |a|b|\n  |---|---|\n  |1|2|");
    same("elementos uno dentro de otro", "- > 1.  > hola");
    same("tabla, en una lista de una cita", "- > - |a|b|\n  >   |---|---|\n  >   |1|2|");
    same("código en un elemento", "- ```\n  a\n  ```\n- b");
    to("dirección con un signo de etiqueta", "http://x.y/a>b", "http://x.y/a>b");

    to("título vacío delante de un código", "- #\n  ```c\n  x\n  ```\n- dos",
       "- # \n\n  ```c\n  x\n  ```\n- dos");

    // HTML
    to("lo que era texto no pasa a ser una etiqueta", "a &lt;br&gt; b", "a \\<br> b");
    same("lo mismo, ya guardado", "a \\<br> b");
    same("ampersand en una etiqueta", "a <a href=\"https://x.y/?a=1&b=2\">z</a>");
    same("ampersand escrito como entidad", "a <a href=\"https://x.y/?a=1&amp;b=2\">z</a>");
    same("énfasis dentro de un comentario", "a <!-- b *c* d_e_f $x$ --> d");
    same("dirección dentro de un comentario", "<!-- ver https://x.y/z ya -->");
    same("comentario con líneas en blanco", "<!--\n\na\n* b\n\n-->\n\nc");
    same("pre con sangrías", "<pre>\n  a\n\n    b\n</pre>\n\nc");
    same("etiqueta de varias líneas", "<div\n  class=\"a\"\n  id=\"b_c\">\n\n[a](b)\n\n</div>");
    same("bloque dentro de una lista", "- a\n\n  <details>\n  <summary>b</summary>\n\n  c\n\n  </details>");
    same("bloque dentro de una cita", "> <p>\n> a & b\n> </p>\n> \n> c");
    to("comentario sin cerrar", "a\n\n<!-- b", "a\n\n<!-- b");
    to("entidad que Qt no conoce", "a &quest;b", "a \\?b");

    to("etiqueta que solo cierra una entidad", "x <b&gt; y </b&gt; <i>z</i>", "x \\<b> y \\</b> <i>z</i>");
    to("etiqueta con una entidad dentro", "x <&#47;b> <a &#98;>", "x \\</b> \\<a b>");
    same("etiqueta con entidades en un atributo", "x <a title=&quot;x&quot;> y");
    same("etiqueta con la barra al final", "x <b\\> y");
    to("entidades en lo que no es una imagen", "a ![&lt;br&gt;] **b**", "a ![\\<br>] **b**");
    to("imagen por referencia con entidades", "![&lt;b&gt; &amp;]\n\n[&lt;b&gt; &amp;]: /u",
       "![&lt;b&gt; &amp;](/u)");

    // Marcas junto a una entidad
    to("cursiva tras un espacio duro", "Ver&nbsp;_El Quijote_ y *otro*", "Ver\u00A0_El Quijote_ y *otro*");
    to("cursiva ante un espacio duro", "- _a_&nbsp;– b", "- _a_\u00A0– b");
    to("cursiva entre ampersands", "&amp;_a_&amp;", "&_a_&");
    to("código, espacio duro y cursiva", "`_a_`&nbsp;_b_", "`_a_`\u00A0_b_");
    to("cursiva y entidad en un título", "## _a_&gt;", "## _a_>");
    to("cursiva tras un espacio escrito con su número", "&#32;_a_ b", "_a_ b");
    to("asteriscos que no cierran tras una entidad", "**a&amp;**y", "\\*\\*a&\\*\\*y");
    to("negrita con una entidad dentro", "**&amp;a&nbsp;b&amp;**", "**\\&a\u00A0b&**");

    // Énfasis con `_` en el texto de un enlace
    to("un _ suelto antes de un enlace en cursiva", "_<b>[_a_] c\n\n[_a_]: u", "\\_<b>_[a](u)_ c");
    to("negrita y cursiva en todo el enlace", "- [___a___](u): b", "- **_[a](u)_**: b");
    to("negrita y cursiva en parte del enlace", "[x ___a___](u)", "[x **_a_**](u)");
    to("negrita y cursiva en una referencia", "[___a___][r]\n\n[r]: u", "**_[a](u)_**");
    to("cursiva en el rótulo", "Ver [_a_] b\n\n[_a_]: u", "Ver _[a](u)_ b");
    to("cursiva en parte del rótulo", "[x _a_ y][] b\n\n[x _a_ y]: u", "[x _a_ y](u) b");
    to("negrita en el rótulo de otro texto", "[x][__a__]\n\n[__a__]: u", "[x](u)");
    to("código tras tabulador y espacios en un elemento", "-\t  uno\n-\t  dos\n\n## Título\n\nTexto.",
       "- ```\n  uno\n  ```\n- ```\n  dos\n  ```\n## Título\n\nTexto.");
    to("lista pegada a una tabla", "\n|a|b|\n|---|---|\n|1|2|\n- uno\nsigue y&amp;amp;z\n- dos",
       "\n|a|b|\n|---|---|\n|1|2|\n\n- uno sigue y\\&amp;z\n- dos");
    to("número pegado a una tabla", "\n|a|b|\n|---|---|\n|1|2|\n2. uno\nsigue", "\n|a|b|\n|---|---|\n|1|2|\n\n2.  uno sigue");
    to("raya pegada a una tabla", "\n|a|b|\n|---|---|\n|1|2|\n***\nsigue", "\n|a|b|\n|---|---|\n|1|2|\n\n- - -\nsigue");
    to("rótulo en la cabecera de una tabla", "|[**a**]|\n|---|\n|b|\n\n[**a**]: u",
       "\n|**[a](u)**|\n|---|\n|b|");

    // Líneas tan sangradas que siguen al párrafo, y saltos forzados
    same("etiqueta sangrada con un salto detrás", "uno  \n    <div>  \nx  \n    </div>");
    to("línea sangrada con un salto detrás", "uno  \n    dos  \ntres", "uno  \ndos  \ntres");
    to("guion muy sangrado tras un salto", "uno  \n    - dos", "uno  \n\\- dos");
    to("código con una viñeta tras un título con espacios detrás, en una cita",
       "> ## Uso  \n>     - x\n>     - y", "> ## Uso\n> \n> ```\n> - x\n> - y\n> ```");
    to("lo mismo sin los espacios", "> ## Uso\n>     - x", "> ## Uso\n> \n> ```\n> - x\n> ```");
    to("código con un número tras un título, en una lista", "- # T  \n      1. x",
       "- # T\n\n  ```\n  1. x\n  ```");
    to("código con una viñeta tras un título subrayado, en una lista", "- T\n  ===\n      - x",
       "- # T\n\n  ```\n  - x\n  ```");
    same("comentario con un salto dentro de un texto", "z <!-- a  \nb --> c");
    same("comentario en una cita", "> z <!-- a  \n> b --> c");
    to("comentario en una cita, sin salto", "> > z <!-- a\n> > b --> c", "> > z <!-- a b --> c");
    same("comentario en una lista", "- z <!-- a  \n  b --> c");
    same("comentario con una línea que abriría una lista", "z <!-- a  \n    - b --> c");

    // Enlaces e imágenes
    same("dirección entre dos pares de ángulos", "x <<https://a.com>> y");
    same("dirección con un ángulo dentro", "a https://e.com>b c");
    same("dirección entre dos pares de ángulos, tras una barra", "C:\\\\<<https://a.com>> y");
    to("un _ escrito como entidad tras un enlace", "[x](u)&#95;a&#95; b", "[x](u)\\_a\\_ b");
    to("un _ escrito como entidad ante un enlace", "a &#95;[x](u)&#95;", "a \\_[x](u)\\_");
    to("un _ escrito como entidad tras una negrita", "**x**&#95;a&#95; b", "**x**\\_a\\_ b");
    same("un _ suelto tras un enlace", "[x](u)_a b_c y");

    // Las marcas del nombre de una nota son parte de él
    same("nota con cursiva en el nombre", "x[^_nota_] y\n\n[^_nota_]: n");
    same("nota con asteriscos en el nombre", "> x[^*a*] y [^**1**]\n\n[^*a*]: n\n\n[^**1**]: n");
    same("nota con un tachado en el nombre", "# x[^a~~b~~]\n\n[^a~~b~~]: n");
    same("nota con negrita en el nombre, en un título", "## x[^**1**]\n\n[^**1**]: n");

    // Un enlace que empieza por un superíndice
    same("superíndice y negrita en un enlace", "[^1^ **dos**](u) tres");
    same("superíndice y cursiva en un enlace", "[^1^ *dos*](u) tres");
    same("subíndice y tachado en un enlace", "[~1~ ~~dos~~](u) ~~tres~~");
    to("tilde suelta en un enlace antes de un tachado", "[q~r](u) ~~q~r~~", "[q\\~r](u) ~~q\\~r~~");
    same("imagen dentro de un enlace", "[![T](a.svg)](https://x.y) b");
    same("con título", "[![T](a.svg \"u\")](https://x.y \"v\")");
    to("por referencia", "[![T][]][L]\n\n[T]: a.svg\n[L]: x", "[![T](a.svg)](x)");
    same("varias seguidas", "[![A](a.svg)](x) [![B](b.svg)](y)");
    same("imagen sin texto", "a\n\n![](a.png)");
    same("imagen sin texto en un enlace", "[![](a.png)](x)");
    same("enlace que parece una tarea", "- [X](https://x.com/v)\n- [a](b)");
    same("coma tras una dirección en una lista", "- a\n\n  > b <https://x.y/z>, `c` d");

    // Énfasis
    same("enlace en mitad de un subrayado", "_a [b](c)_ d");
    same("subrayado dentro de un enlace", "a [_b c_ d](u)");
    same("dos guiones bajos", "a **b** c");
    to("dos guiones bajos, escritos así", "a __b__ c, d__e__f", "a **b** c, d__e__f");
    same("dos espacios en un encabezado", "### a:  b");
    same("negrita en parte de una cabecera", "\n|**a:** b|a **b**|***c***|**a** **b**|**a *b* c** d|\n|---|---|---|---|---|");
    same("negrita junto a un enlace en una cabecera", "\n|[**a** b](u)|a**b**c|**$x$** $y$|**a $x$ b** c|\n|---|---|---|---|");
    same("encabezado vacío", "# T\n\n## \n\nx");
    same("al principio", "## \n\n## Dos");
    same("delante de una lista", "# T\n\n## \n\n- x");
    same("delante de código", "# T\n\n## \n\n```\nx\n```");
    same("encabezados vacíos en una lista y una cita", "- a\n\n  ## \n\n  b\n\n- ## \n- c\n\n> ## \n> \n> x");
    to("encabezado vacío con almohadillas de cierre", "##\n\n### #\nx", "## \n\n### \n\nx");
    to("encabezado vacío al final", "a\n\n##", "a\n\n## ");
    to("título pegado a una tabla", "\n|a|b|\n|---|---|\n|1|2|\n##\n# T\nx",
       "\n|a|b|\n|---|---|\n|1|2|\n\n## \n\n# T\n\nx");
    same("almohadillas en una fórmula", "$$\na\n##\nb\n# #\n$$");
    same("almohadillas en una fórmula citada", "> $$\n> x\n> ##\n> # y\n> $$");
    same("título y subrayado en una fórmula de una lista", "- $$\n  a\n  # b\n  ===\n  $$");
    same("negrita junto a cursiva en una cabecera", "\n|**a**_b_|_b_**a**|\n|---|---|\n|1 |2 |");
    same("código en negrita en una cabecera", "\n|**`A`**|b|\n|---|---|\n|1|2|");

    // Código
    const QByteArray longLine =
        "    int a = 0;  // una línea bastante más larga que las ochenta columnas a las que se parte";
    same("código sangrado con una línea larga", "a\n\n" + longLine + "\n\nb");
    same("código sangrado con dos dólares", "a\n\n    echo $a:$b\n    c `d\n\ne");
    same("lo que sigue al lenguaje", "```python hl_lines=\"2 3\"\na\n```");
    same("tabuladores", "```make\na:\n\tb\tc\n```");
    same("tabuladores en código sangrado", "a\n\n    b\tc");
    same("vallas de los dos signos dentro de otra", "````\n```\na\n~~~\n```\n````");
    same("lo mismo, junto a otra más larga", "````\n> ```\na\n```\n````");
    same("una valla citada dentro de otra", "```\n> ```\n> a\n```");

    same("código sangrado con un signo de cita", "a\n\n    b\n         >::c;\n    > d\n\ne");
    same("una valla dentro de código sangrado", "a\n\n    ``` b c\n    d\n\ne `f` $g$ <h i=\"&\">\n\n```j k\nl\n```");
    to("lo mismo, en una lista", "- a\n\n      > b\n\n      > c",
       "- a\n\n  ```\n  > b\n\n  > c\n  ```");

    // Bloques
    to("tabla pegada a un párrafo", "uso:\n| a | b |\n|---|---|\n| 1 | 2 |",
       "uso:\n\n\n|a|b|\n|---|---|\n|1|2|");
    same("lista con los elementos separados", "- a\n\n- b\n\n- c");
    same("lista con los elementos juntos", "- a\n- b\n- c");
    // Saltos de línea dentro de un párrafo
    same("salto con dos espacios", "a  \nb");
    same("salto con una barra", "a\\\nb");
    same("salto en una lista", "- a  \n  b\n- c\\\n  d");
    same("salto en una lista numerada", "1.  a  \n    b\n2.  c");
    same("salto en una cita", "> a  \n> b");
    same("salto entre formatos", "**a**  \n*b*, **c  \nd** e.  \n[f](g)\\\n`h`");
    same("salto y dirección", "- <https://a.b>  \n  ![c](d.png)  \n  e");
    same("tras el salto, lo que parecería otra cosa", "a  \n\\- b  \n1\\. c  \n\\# d  \n\\> e");
    to("cita que sigue sin su signo", "> a  \nb", "> a  \n> b");
    to("espacios que no son un salto", "a  \n\n- b  \n- c  \n\n# d  \n\ne", "a\n\n- b\n- c\n\n# d\n\ne");
    to("barra que no es un salto", "`a\\\nb` c", "`a\\ b` c");
    to("definiciones con espacios detrás", "[a][] [b][]\n\n[a]: x  \n[b]: y  \n", "[a](x) [b](y)");
    same("código con espacios detrás", "```\na  \nb\\\nc\n```");
    to("tabla con espacios detrás", "|a|b|  \n|---|---|  \n|1|2|  \n|3|4|",
       "\n|a|b|\n|---|---|\n|1|2|\n|3|4|");
    same("línea larga con un salto",
         "- una línea bastante larga que se parte a las ochenta columnas, como todas las\n"
         "  demás  \n  y otra que va detrás del salto, también larga, y que se parte en el mismo\n"
         "  sitio que las demás");

    to("dos líneas en blanco entre elementos",
       "    n\n```js\n```\n1. a&b\n       ```\n     - 1.5\n2. ![g|h](<x (1).png>)",
       "    n\n\n```js\n```\n1.  a\\&b \\`\\`\\`\n    - 1.5\n2.  ![g|h](<x (1).png>)");
    same("lista separada, con tareas", "- [ ] a\n\n- [x] b");
    to("lista de varios párrafos en una cita, tras código sangrado",
       "a\n\n    b\n\nc\n\n> - uno\n>\n>   dos\n> - tres",
       "a\n\n    b\n\nc\n\n> - uno\n> \n>   dos\n> \n> - tres\n> ");
    to("código en una lista citada, tras código sangrado",
       "    b\n\n> 1. uno\n>\n>    ```\n>    c\n>    ```\n> 2. dos",
       "    b\n\n> 1.  uno\n> \n>     ```\n>     c\n>     ```\n> 2.  dos\n> ");
    to("valla con tabulador pegada a su elemento", "- a:\n\t```ts\n\tx\n\ty\n\t```",
       "- a:\n\n  ```ts\n  x\n  y\n  ```");
    to("lo mismo, en una numerada y con texto detrás",
       "1. a\n2. b:\n\t```ts\n\tx\n\t```\n\t**N:** b",
       "1.  a\n2.  b:\n\n    ```ts\n    x\n    ```\n    **N:** b");
    to("elemento que empieza por un tabulador", "1.  aa\n2.  \tbb\n3.  cc\n\nfin",
       "1.  aa\n2.  ```\n     bb\n    ```\n3.  cc\n\nfin");
    same("lenguaje con tildes", "```código\nx\n```");
    same("lenguaje en chino y más cosas detrás", "```中 foo é\nx\n```");
    to("cita muy sangrada que sigue a un párrafo", "- p\n      > q", "- p > q");
    to("lo mismo, fuera de una lista", "texto\n    > q", "texto > q");
    to("lo mismo, en una cita", "> p\n>      > q", "> p > q");
    to("lo mismo, tras un salto forzado", "texto  \n    > q", "texto  \n\\> q");
    to("valla muy sangrada que sigue a un párrafo",
       "- p\n        ```c\n        x\n        ```\n        fin\n\ny", "- p `c x ` fin\n\ny");
    to("tabulador en el código de una lista sangrada con ellos",
       "- x\n\t```json\n\t[\n\t\t1\n\t]\n\t```", "- x\n\n  ```json\n  [\n  \t1\n  ]\n  ```");
    same("redirección en un Makefile", "```make\na:\n\t> f\n```");
    same("lo mismo, en código sangrado", "a\n\n    b\n    > c\td");
    same("código que empieza por líneas en blanco", "```\n\n\n  a\n```\nb");
    same("documento que empieza por código en blanco", "```py\n\n\n```\n```py\ntres\n```");
    same("código sangrado tras una raya", "- - -\n    a  \n    b \\\n    <div>\n    \tc\n    \n    \n    x");
    to("entidades al principio de una lista", "- &rarr; uno\n- &rarr; dos", "- → uno\n- → dos");
    to("entidad al principio de una numerada", "1. &quot;a&quot;\n2. b", "1.  \"a\"\n2.  b");
    to("entidad al principio de un título", "## &#10003; Hecho", "## ✓ Hecho");
    to("entidad al principio de una cita", "> &quot;a&quot; b", "> \"a\" b");
    to("entidades con formato",
       "**a &amp; b** c *d &gt;* [e &#8209; f](u) ~~g &nbsp; h~~ **&eacute;** **i &#42; j** k",
       "**a & b** c *d >* [e ‑ f](u) ~~g \u00A0 h~~ **é** **i * j** k");
    to("entidades que Qt no conoce", "&langle;x&rangle; &check; &Rarr; &foo; **&foo; a**",
       "⟨x⟩ ✓ ↠ \\&foo; **\\&foo; a**");
    same("entidades en direcciones, imágenes y fórmulas",
         "[a](u?a&amp;b \"c &quot; d\") ![e &amp; f](g.png) $h &lt; i$");
    same("entidad escrita como texto", "a \\&lt;div\\&gt; b \\&quest; c");
    to("entidad que sería una lista o una cita", "&gt; a\n\n&#45; b", "\\> a\n\n\\- b");
    to("menor delante de un enlace", "P&lt;[R](#c)&gt; y", "P<[R](#c)> y");
    to("menor delante de una negrita", "L&lt;**T**&gt;", "L<**T**>");
    same("menor con formatos detrás", "<_any_ at m.de> si a <*b* y c> d");
    to("HTML en una lista de una cita", "> - t\n>   <div>\n>   a\n>   </div>",
       "> - t\n> \n>   <div>\n>   a\n>   </div>");
    to("elemento que sigue a uno con HTML, en una cita", "> - <p>\n>\n>   </p>\n> - x",
       "> - <p>\n> \n>   </p>\n> \n> - x\n> ");
    same("nota en una lista", "- [^1]: Smith");
    same("nota en una cita", "a[^1].\n\n> [^1]: Autor");
    to("nota pegada al texto de su elemento", "1. a\n   [^1]: https://e.com",
       "1.  a\n\n    [^1]: <https://e.com>");
    to("notas en líneas seguidas", "a[^1] b[^2]\n\n[^1]: Uno.\n[^2]: Dos.",
       "a[^1] b[^2]\n\n[^1]: Uno.\n\n[^2]: Dos.");
    // Debajo de una tabla o de un título, lo muy sangrado no sigue a ningún párrafo.
    to("código sangrado pegado a una tabla", "| a | b |\n|---|---|\n| b | c |\n    ```sh\n    ls\n    ```\n\nfin",
       "\n|a|b|\n|---|---|\n|b|c|\n\n    ```sh\n    ls\n    ```\n\nfin");
    to("cita muy sangrada pegada a una tabla", "| a | b |\n|---|---|\n| b | c |\n    > d\n    e",
       "\n|a|b|\n|---|---|\n|b|c|\n\n    > d\n    e");
    to("código sangrado pegado a un título subrayado", "T\n===\n    > c\n    d",
       "# T\n\n    > c\n    d");
    to("código en una nota", "[^1]: a:\n    ```sh\n    b\n    c\n    ```\n\nfin",
       "[^1]: a:\n\n    ```sh\n    b\n    c\n    ```\n\nfin");
    to("cita en una nota", "[^1]: a\n    > b", "[^1]: a\n\n    > b");
    to("lista con tabulador en una cita", "> \t- u\n>\n> \t  ```sh\n> \t  x\n> \t  \t> f\n> \t  ```\n>\n> fin",
       "> - u\n> \n>   ```sh\n>   x\n>   \t> f\n>   ```\n> fin");
    to("lo mismo, en una sublista", "> * a\n> \t- b\n>\n> \t  ```\n> \t  x\n> \t  \ty\n> \t  ```",
       "> * a\n>   - b\n> \n>     ```\n>     x\n>     \ty\n>     ```");
    to("entidades en el rótulo de una referencia",
       "Ver [el R&amp;D][] y [otro][A &rarr; B] y [&lt;T&gt;].\n\n"
       "[el R&amp;D]: https://e.com/rd\n[A &rarr; B]: https://e.com/ab?x&amp;y\n[&lt;T&gt;]: u",
       "Ver [el R\\&D](https://e.com/rd) y [otro](https://e.com/ab?x&amp;y) y [\\<T>](u).");
    to("menor delante de una negrita, en un título", "### P&lt;**T**&gt; y Q<**R**>",
       "### P<**T**> y Q<**R**>");
    to("menor delante de una negrita, en una cabecera", "| P&lt;**T**&gt; | Q<**R**> |\n|---|---|\n| P&lt;**T**&gt; | b |",
       "\n|P<**T**>|Q<**R**>|\n|---|---|\n|P<**T**>|b   |");
    to("blancos escritos como entidades", "a\n\n&#32;&#32;&#32;&#32;b *c*&#32;&#32;\nd&#32;*e*\n\n&#9;f\n\n- &#32;g",
       "a\n\nb *c* d *e*\n\nf\n\n- g");
    to("lo que sigue a uno no empieza la línea", "&#32;# a\n\n&#32;- b", "\\# a\n\n\\- b");
    to("lo que no es una nota, tras un salto", "a  \n    [^b]: c\n\nd", "a  \n\\[^b]: c\n\nd");
    to("HTML muy sangrado que sigue a un párrafo", "a\n      <div>\n      b\n      </div>\n\nc",
       "a <div> b </div>\n\nc");
    same("lo mismo, tras un salto", "a  \n    <div> b </div>\n\n- c\\\n      <p>");
    to("línea muy sangrada que sigue a una cita", "> a\n    &lt;b&gt; [c&amp;d]\n\n[c&amp;d]: e\n",
       "> a \\<b> [c\\&d](e)");
    to("código sangrado con una `>` tras una cita", "> a\n    \n\t  > - b\n\nc", "> a\n\n      > - b\n\nc");
    same("nota de ejemplo en un código", "```\na\n[^1]: b\n```");
    // Listas dentro de listas
    to("sublista que no empieza en 1", "- a\n\n  3. b\n  4. c", "- a\n\n  3.  b\n  4.  c");
    to("subelemento vacío tras un texto", "1. a\n\n   *", "1.  a\n\n    *");
    same("subelemento vacío y otro elemento detrás", "- a\n\n  -\n- b");
    same("subelemento vacío y un párrafo detrás", "- a\n\n  -\n\nb");
    to("sublista tras HTML", "1. <div>\n   a\n\n   - b\n   - c\n\n   </div>",
       "1.  <div>\n    a\n\n    - b\n    - c\n\n    </div>");
    to("sublista con párrafos en un elemento vacío", "1. - a\n\n     b\n   - c",
       "1.\n    - a\n\n      b\n\n    - c");
    to("lista en la viñeta, tras un código", "```\na\n```\n\n- - b\n  - c",
       "```\na\n```\n\n-\n  - b\n  - c");
    to("lista en la viñeta de en medio", "1. a\n2. - b\n   - c\n3. d",
       "1.  a\n2.\n    - b\n    - c\n3.  d");
    to("lista en la viñeta, tras una tarea", "- [x] a\n  - - b", "- [x] a\n\n  -\n    - b");
    to("lista en la viñeta, en una cita", "> 1. - a\n>    - b", "> 1.\n>     - a\n>     - b\n> ");
    to("listas de listas", "- 1. a\n  2. b\n- 1. c", "-\n  1.  a\n  2.  b\n-\n  1.  c");
    to("lo mismo, con números altos", "9. 3. a", "9.\n    3.  a");
    to("lo mismo, entre otros", "- a\n- 3. b\n  4. c\n- d", "- a\n-\n  3.  b\n  4.  c\n- d");
    to("lista debajo de una viñeta vacía", "- \n  2. a", "-\n  2.  a");
    to("código en la lista de una viñeta", "+ 9. ```c\n     a\n     ```", "+\n  9.  ```c\n      a\n      ```");
    to("lo que sigue a una tabla en una lista",
       "1. a\n\n   |b|c|\n   |---|---|\n   |1|2|\n\n   d **e**.\n\n   - f\n2. g",
       "1.  a\n\n    |b|c|\n    |---|---|\n    |1|2|\n\n    d **e**.\n\n    - f\n\n2.  g");
    same("código detrás de una lista con párrafos", "- a\n\n  b\n\n```c\na\n\nb\n```");

    // Encabezados y rayas dentro de listas y citas
    to("encabezado pegado en una lista", "- a\n  ## B\n  c", "- a\n\n  ## B\n\n  c");
    to("encabezado en un paso", "1. a\n\n   ### B\n\n   c\n\n   ```sh\n   d\n   ```\n2. e",
       "1.  a\n\n    ### B\n\n    c\n\n    ```sh\n    d\n    ```\n2.  e");
    to("encabezado subrayado en una lista", "- a\n\n  b\n  c\n  ---\n  d", "- a\n\n  ## b c\n\n  d");
    to("encabezado de varias líneas en una cita", "> a\n> b\n> ===\n> c", "> # a b\n> \n> c");
    to("encabezado y lista que no empieza en 1, en una cita", "> ## A\n> 2. b\n> 3. c",
       "> ## A\n> \n> 2.  b\n> 3.  c\n> ");
    to("lo mismo, en una lista", "- ## A\n  2. b", "- ## A\n  2.  b");
    to("elementos seguidos que son encabezados", "2. # A\n3. b", "2.  # A\n3.  b");
    to("raya en una lista", "- a\n\n  ---\n\n  b\n- c", "- a\n\n  - - -\n\n  b\n\n- c");
    to("raya al final de un elemento", "- a\n  ***\n- b", "- a\n\n  - - -\n\n- b");
    to("raya en una cita", "> a\n> ***\n> b", "> a\n> \n> - - -\n> \n> b");
    to("raya al principio de una cita", "> ---\n>\n> a", "> - - -\n> \n> a");
    to("raya en un aviso", "> [!NOTE]\n> a\n>\n> ---\n>\n> b", "> [!NOTE]\n> a\n> \n> - - -\n> \n> b");
    to("raya en la viñeta", "1. * * *\n2. a", "1.  ___\n2.  a");
    to("línea muy sangrada en un paso", "1. a\n       #1 y\n       # 2\n2. b", "1.  a #1 y # 2\n2.  b");
    to("asteriscos muy sangrados en un elemento", "- a\n      ***\n  b", "- a *** b");
    to("lo mismo, en una cita", "> a\n>     ***\n> b", "> a *** b");
    to("asteriscos en el código de una viñeta", "-      ***", "- ```\n   ***\n  ```");
    to("raya citada pegada a un elemento", "- a\n> ---\n> b", "- a\n\n> - - -\n> \n> b");
    to("raya en la cita de un elemento", "- a\n  > ---\n  > b", "- a\n\n  > - - -\n  >\n  > b");
    to("guiones citados pegados a un elemento", "- a\n> --\n> b", "- a\n\n> \\-- b");
    to("raya fuera de la lista de la cita", "> - a\nb\n> ---", "> - a b\n> \n> - - -");
    to("encabezado citado en un elemento", "- a\n  > b\n  > ---\n  > c", "- a\n\n  > ## b\n  >\n  > c");
    to("raya citada debajo de la cita de un elemento", "- a\n  > b\n> ---", "- a\n\n  > b\n\n> - - -");
    to("cita con una línea sin su marca", "> a\nb\n>     - c", "> a b - c");
    to("lo mismo, en una lista", "> 1. a\nb\n   3. c", "> 1.  a b\n> \n3.  c");
    to("encabezado citado pegado a un párrafo", "a\n> b\n> ---", "a\n\n> ## b");
    to("salto con barra en un título subrayado", "- a\\\n  b\n  ---", "- ## a b");
    to("lo mismo, en una cita", "> a\\\n> b\\\n> c\n> ===", "> # a b c");
    to("barra que no es un salto en un título", "> a\\\\\n> b\n> ===", "> # a\\\\ b");
    to("barra en el código de un título", "> `a\\\n> b`\n> ===", "> # `a\\ b`");
    to("lista sangrada en una cita", ">    - a b\n>    - b", "> - a b\n> - b\n> ");
    to("lo mismo, pegada a un texto", "> c\n>    - a\n>    - b", "> c\n> \n> - a\n> - b\n> ");
    to("lo mismo, numerada", ">    1. a\n>    2. b\n>\n>       c\n>\n> d",
       "> 1.  a\n> 2.  b\n> \n>     c\n> \n> d");

    // Una lista citada y sangrada no cambia lo que tiene alrededor.
    to("código pegado a una lista citada y sangrada",
       "> p\n>\n>   - uno\n> ```yaml\n> a:\n>   b: 1\n> ```", "> p\n> \n> - uno\n> \n> ```yaml\n> a:\n>   b: 1\n> ```");
    to("lo mismo, con la lista lo primero de la cita", ">   - uno\n> ```\n>   a\n>     b\n> ```",
       "> - uno\n> \n> ```\n>   a\n>     b\n> ```");
    to("sublista tras un párrafo de dos líneas", ">  1. a\n>   b.\n>     - c\n>     - d", "> 1.  a b.\n>     - c\n>     - d\n> ");
    to("párrafo tras otro de dos líneas", ">  - a\n>   b\n>\n>    c", "> - a b\n> \n>   c");
    to("número que sigue a un párrafo de dos líneas", ">  - a\n>   b\n>    2. c", "> - a b 2. c\n> ");
    to("cita tras una lista citada y sangrada", "> p\n>\n>  - a\n>\n>   > b\n>\n> c",
       "> p\n> \n> - a\n> \n> > b\n> \n> c");
    to("lo mismo, pegada", "> p\n>\n>   * a\n>   * b\n>   > c", "> p\n> \n> * a\n> * b\n> \n> > c");
    to("título tras una lista citada y sangrada", ">  - a\n> b\n>   # T", "> - a b\n> \n> # T");
    to("código sangrado tras una lista citada y sangrada", "> p\n>\n>   1. a\n>\n>     # T",
       "> p\n> \n> 1.  a\n> \n> ```\n> # T\n> ```");
    to("cita muy adentro en una lista citada", "> p\n>\n>  - a\n>       > b", "> p\n> \n> - a\n> \n>   > b");
    to("lista sangrada en la cita de un elemento", "- a\n  >   - b\n  >   - c\n- d", "- a\n\n  > - b\n  > - c\n\n- d");
    to("lista sangrada en una cita, tras otra lista", "1. a\n2. b\n\n>   * c\n>   * d\n\nfin",
       "1.  a\n2.  b\n\n> * c\n> * d\n> \nfin");
    to("lo mismo, con un párrafo suyo", "- a\n\n>    - b\n>    - c\n>\n>      d", "- a\n\n> - b\n> - c\n> \n>   d");
    to("lo mismo, con código sangrado", "- a\n\n>   - b\n>\n>         cod\n>   - c",
       "- a\n\n> - b\n> \n>   ```\n>   cod\n>   ```\n> - c\n> ");
    to("lo mismo, empezando por el código", "- a\n\n>  -     cod", "- a\n\n> - ```\n>   cod\n>   ```");
    to("lo mismo, dentro del elemento", "- >  - a\n  >   - b", "- > - a\n  > - b");
    to("título tras un número solo", "1.\n\n   ## Uno\n\n   texto\n\n2.\n\n   ## Dos",
       "1.\n\n## Uno\n\ntexto\n\n2.\n\n## Dos");
    to("título tras un número solo, en una cita", "> 1.\n>\n>    # Hola", "> 1.\n> \n> # Hola");
    to("viñetas muy sangradas en un párrafo", "Nota:\n    - - a\n    - - b", "Nota: - - a - - b");
    to("viñeta y número, igual", "Texto\n    - 1. paso", "Texto - 1. paso");
    to("lo mismo en un elemento", "- T\n      - - a", "- T - - a");
    to("lo mismo en una cita", "> T\n>     - - a", "> T - - a");
    to("imagen con enlace sin cerrar, tras un código sangrado", "Texto\n\n    npm i\n[![npm",
       "Texto\n\n    npm i\n\n\\[![npm");
    // Una cita vacía entre dos listas las separa: sin ella tienen que distinguirse por el signo.
    to("dos numeradas", "3. a\n>\n3. b", "3.  a\n\n3)  b");
    to("dos numeradas que siguen la cuenta", "1. a\n>\n2. b", "1.  a\n\n2)  b");
    to("dos numeradas con líneas en blanco", "1. a\n\n>\n\n1. b", "1.  a\n\n1)  b");
    to("dos de viñetas", "- a\n>\n- b", "- a\n\n* b");
    to("tres de viñetas", "- a\n>\n- b\n>\n- c", "- a\n\n* b\n\n- c");
    to("dos de dentro de un elemento", "- a\n  - x\n  >\n  - b", "- a\n  - x\n\n  * b");
    to("dos, tras la cita de un elemento", "1. a\n\n   > q\n\n>\n\n1. b", "1.  a\n\n    > q\n\n1)  b");
    to("lo mismo, de viñetas", "- a\n\n  > q\n\n>\n\n- b", "- a\n\n  > q\n\n* b");
    to("lo mismo, sin nada más en el elemento", "- > q\n\n>\n\n- b", "- > q\n\n* b");
    to("lo mismo, con la vacía pegada", "- a\n\n  > q\n>\n\n- b", "- a\n\n  > q\n\n* b");
    to("lo mismo, en una cita", "> - a\n>\n>   > q\n>\n> >\n>\n> - b", "> - a\n> \n>   > q\n> \n> * b\n> ");
    to("una sola, con la vacía en el elemento", "- a\n\n  > q\n\n  >\n\n- b", "- a\n\n  > q\n\n- b");
    // Lo mismo con una definición, que Qt no ve si se usa.
    to("dos separadas por una definición", "1. a\n2. b\n\n[1]: http://u\n\n1. c [1]\n2. d",
       "1.  a\n2.  b\n\n1)  c [1](http://u)\n2)  d");
    to("dos separadas por varias definiciones", "1. a\n\n[r]: u\n[s]: v\n\n1. b [r] [s]", "1.  a\n\n1)  b [r](u) [s](v)");
    to("dos separadas por una definición, pegada", "1. a\n   - x\n\n[r]: u\n1. b [r]", "1.  a\n    - x\n\n1)  b [r](u)");
    to("lo mismo en un elemento", "- a\n  1. x\n\n  [r]: u\n\n  1. b [r]", "- a\n  1.  x\n\n  1)  b [r](u)");
    to("dos en una cita, separadas por una definición", "> 1. a\n>\n> [r]: u\n>\n> 1. b [r]",
       "> 1.  a\n>\n> 1)  b [r](u)\n> ");
    to("dos separadas por una definición citada", "1. a\n\n> [r]: u\n\n1. b [r]", "1.  a\n\n1)  b [r](u)");
    to("de viñetas, se ven como una", "- a\n\n[r]: u\n\n- b [r]", "- a\n\n- b [r](u)");
    to("la segunda sigue la cuenta", "1. a\n2. b\n\n[r]: u\n\n3. c [r]", "1.  a\n2.  b\n\n3.  c [r](u)");
    to("una sola con una definición citada en un elemento", "- a\n\n  > [r]: u\n\n- b [r]", "- a\n\n- b [r](u)");
    to("una sola con una definición en un elemento", "- a\n\n  [r]: u\n\n- b [r]", "- a\n\n- b [r](u)");
    to("dos en una cita", "> 1. a\n> > \n>\n> 1. c", "> 1.  a\n>\n> 1)  c\n> ");
    to("la que ya se distinguía de la de en medio", "1. a\n>\n1. b\n\n1) c", "1.  a\n\n1)  b\n\n1.  c");
    same("dos que se distinguen", "- a\n\n* b\n\n1.  c\n\n1)  d");
    to("dos en citas distintas", "> 1. a\n\n> 1. b", "> 1.  a\n\n> 1.  b\n> ");
    to("una sola con una cita vacía en un elemento", "- a\n\n  >\n\n- b", "- a\n\n- b");
    to("una sola con código, cita y tabla", "1. a\n\n       cod\n2. b\n\n   > q\n3. c\n\n   |x|y|\n   |-|-|\n4. d",
       "1.  a\n\n    ```\n    cod\n    ```\n2.  b\n\n    > q\n\n3.  c\n\n    |x|y|\n    |---|---|\n\n4.  d");
    to("lista sangrada en otra cita", "> a\n\n>   - b\n>   - c", "> a\n\n> - b\n> - c\n> ");

    // Un elemento que empieza por código sangrado
    to("entidad en el código de un elemento", "1.      a &amp; b", "1.  ```\n     a &amp; b\n    ```");
    to("lo mismo, con otra línea", "-     a &amp; b\n\n      c &lt; d", "- ```\n  a &amp; b\n\n  c &lt; d\n  ```");
    to("dirección en el código de un elemento", "-     https://e.com x", "- ```\n  https://e.com x\n  ```");
    to("fórmula y marcas en el código de un elemento", "-     $x$ x^2^", "- ```\n  $x$ x^2^\n  ```");
    to("código tras un tabulador en un elemento", "-\t\ta &amp; b\n- c", "- ```\n    a &amp; b\n  ```\n- c");

    for (const char *code : {"<div>", "</a>", "<foo>", "<!-- c -->", "<?xml?>", "<p>x</p>", "<script>", "[z]: w"}) {
        const QString text = QString::fromLatin1(code);
        QTest::newRow(qPrintable(QStringLiteral("código que empieza por «%1» en la viñeta").arg(text)))
            << QStringLiteral("-     %1\n- b").arg(text) << QStringLiteral("- ```\n  %1\n  ```\n- b").arg(text);
        QTest::newRow(qPrintable(QStringLiteral("«%1», en una cita y con un párrafo detrás").arg(text)))
            << QStringLiteral("> 1.      %1\n>\n>     a\n> 2. b").arg(text)
            << QStringLiteral("> 1.  ```\n>      %1\n>     ```\n>     a\n> \n> 2.  b\n> ").arg(text);
    }
    to("código con etiquetas, de varias líneas, en la viñeta", "1.     <a>\n         <b>1</b>\n       </a>\n2. b",
       "1.  ```\n    <a>\n      <b>1</b>\n    </a>\n    ```\n2.  b");
    to("código en la viñeta tras un párrafo muy adentro", "- a\n      ```yaml\n-     b", "- a \\`\\`\\`yaml\n- ```\n  b\n  ```");

    to("dólares en el código de una viñeta", "1.     $$\n2. a\n3.     b\n\n$$\nx\n$$",
       "1.  ```\n    $$\n    ```\n2.  a\n3.  ```\n    b\n    ```\n$$\nx\n$$");

    // Un bloque de HTML acaba donde su elemento: lo de detrás ya no es suyo.
    to("código tras un elemento que es HTML, en una cita", "> - </div>\n> a\n>\n>     *      k",
       "> - </div>\n> \n> a\n> \n> ```\n> *      k\n> ```");
    to("lo mismo, con una etiqueta cualquiera", "- <a>\nb\n\n    *      k", "- <a>\n\nb\n\n    *      k");
    to("lo mismo, con un comentario", "- <!-- c -->\nb\n\n    *      k", "- <!-- c -->\n\nb\n\n    *      k");

    // Una línea de una fórmula no empieza una cita.
    same("línea de una fórmula que parece una lista citada", "$$\nx\n>  - 3\n$$");
    same("lo mismo, en unos casos", "$$\n\\begin{cases}\na\n>   + b\n\\end{cases}\n$$");

    // El texto de un elemento vacío empieza una columna detrás de su viñeta, lleve los blancos que lleve.
    to("sublista de un elemento vacío con un tabulador, en una cita", ">   *\t\n>     * a", "> *\n>   * a\n> ");
    to("sublista de un elemento vacío con varios espacios", "*    \n  * a", "*\n  * a");
    to("código a la izquierda de un elemento vacío", ">   1.\t\n>     * a", "> 1.\n> \n> ```\n> * a\n> ```");
    to("cita tras un elemento vacío y una línea en blanco", "-   \n\n   > a", "-\n\n> a");

    // Lo que ocupa un tabulador depende de la columna en la que está.
    to("raya tras un espacio y un tabulador en una lista citada", ">  1. \t***", "> 1.  ___\n> ");
    to("signo con un tabulador tras un salto forzado", "a  \n      +\tb", "a  \n\\+\tb");
    to("lo mismo, con un número", "a  \n      1.\tb", "a  \n1\\.\tb");

    // La `>` de una línea en blanco no es el destino de una definición.
    same("corchetes que no son una definición, en una cita", "> - [ \\[x]:\n> ");

    same("párrafo tras una cita, en una lista citada", "> - a\n> \n>   > b\n> \n>   c");
    to("lo mismo, con la lista sangrada", ">    - a\n>\n>      > b\n>\n>      c\n>    - d",
       "> - a\n> \n>   > b\n> \n>   c\n> \n> - d\n> ");

    // Tareas sin texto
    same("tarea vacía y un párrafo", "- [ ] \n\na");
    same("tarea vacía entre títulos", "## A\n\n- [ ] \n\n## B\n\nc");
    same("tareas vacías entre otras", "- [ ] \n- [x] a\n- [x] ");
    to("tarea vacía pegada a un texto", "a\n- [x] \n- b", "a\n\n- [x] \n- b");
    same("viñetas dentro de un código sangrado", "a\n\n     - \n     - b\n\nc");
    same("tarea vacía en una sublista", "- a\n  - [ ] \n- b");
    same("subelemento vacío en una tarea vacía", "- [ ] \n\n  -\n- b");
    to("sublista que no empieza en 1 en una tarea vacía", "- [ ] \n\n  3. x\n  4. y",
       "- [ ] \n\n  3.  x\n  4.  y");
    to("casilla muy sangrada detrás de un texto", "a\n      - [ ]\n\nb", "a - [ ]\n\nb");
    to("texto muy sangrado detrás de una casilla", "- [ ]\n      ## b", "- [ ] \\## b");
    to("cita detrás de una tarea vacía", "- [ ]\n> b", "- [ ] \n\n> b");
    to("código tras una raya que cierra la lista", "3. a\n  ***\n      ***\n      #1",
       "3.  a\n\n- - -\n      ***\n      #1");
    to("número muy sangrado en una lista citada", ">   1. a\n>     3. b", "> 1.  a 3. b\n> ");
    to("lista separada dentro de una cita", "> - a\n>\n> - b", "> - a\n>\n> - b\n> ");

    // Enlaces e imágenes
    same("imágenes iguales pegadas", "![a](i.png)![a](i.png)![a](i.png) texto");
    to("imágenes iguales en una celda", "|![a](i.png)![a](i.png)|b|\n|---|---|\n|1|2|",
       "\n|![a](i.png)![a](i.png)|b|\n|---|---|\n|1 |2|");
    to("comillas en el título de una imagen", "![a](u 'di \"b\" c')",
       "![a](u \"di \\\"b\\\" c\")");
    same("comillas escapadas en el título de una imagen", "![a](u \"di \\\"b\\\" c\")");
    to("comillas en el título de un enlace", "[a](u 'di \"b\" c')",
       "[a](u \"di \\\"b\\\" c\")");
    to("signo escapado en una dirección", "[a](http://e.com/foo\\_bar) x",
       "[a](http://e.com/foo_bar) x");
    to("más signos escapados en una dirección", "[a](http://e.com/foo\\*b\\~c\\$d\\^e\\&f) x",
       "[a](http://e.com/foo*b~c$d^e&f) x");
    to("signo escapado en la ruta de una imagen", "![a](foo\\_bar.png)",
       "![a](foo_bar.png)");
    to("barra en el título de un enlace en una celda", "|[x](u \"a \\| b\")|fin|\n|---|---|\n|1|2|",
       "\n|[x](u \"a \\| b\")|fin|\n|---|---|\n|1|2  |");
    to("barra en una dirección en una celda", "|[x](http://e.com/a\\|b)|n|\n|---|---|\n|<http://x.y/a\\|b>|2|",
       "\n|[x](http://e.com/a\\|b)             |n|\n|---|---|\n|<http://x.y/a\\|b>|2|");
    to("barra en una imagen en una celda", "|![x \\| y](i.png \"t \\| u\")|n|\n|---|---|\n|1|2|",
       "\n|![x \\| y](i.png \"t \\| u\")|n|\n|---|---|\n|1|2|");
    same("comentario y definición sin usar", "[//]: # (nota)\n[pendiente]: http://e.com\n\nTexto");
    same("otros comentarios", "[comment]: <> (Esto es un comentario)\n\n[//]: # \"otro\"\n\nTexto");
    to("definición sin usar entre otras", "[a][b] c\n\n[b]: u\n[d]: v\n\nfin",
       "[a](u) c\n\n[d]: v\n\nfin");
    same("comentario en un elemento", "- a\n\n  [//]: # (x)\n\n- b");
    same("definiciones en elementos seguidos", "- [1]: http://a\n- [2]: http://b\n- [3]: http://c \"t\"");
    same("definiciones en una numerada", "1.  [1]: http://a\n2.  [2]: http://b");
    same("definiciones tras un elemento", "- uno\n- [a]: u\n- [b]: v");
    same("definiciones en una lista dentro de otra",
         "- a\n  - [1]: http://a\n  - [2]: http://b\n- [3]: http://b");
    to("definición y otra en una cita", "x\n\n[a]: u\n> [b]: v\n> cita",
       "x\n\n[a]: u\n\n> [b]: v\n> \n> cita");
    to("definición en una cita y otra fuera", "> [a]: u\n[b]: v", "> [a]: u\n\n[b]: v");
    to("definición y otra en un elemento", "[1]: http://a\n- [2]: http://b",
       "[1]: http://a\n\n- [2]: http://b");
    to("definiciones en un elemento y en su lista", "1. x\n\n   [a]: u\n   - [b]: v",
       "1.  x\n\n    [a]: u\n\n    - [b]: v");
    to("definición y un número que no es el 1", "[a]: u\n2. x", "[a]: u\n\n2\\. x");  // sigue al párrafo: es texto
    to("definición con la dirección fuera de la cita", "> [a]:\nu", "> [a]:\n> u");
    to("definición bajo un comentario", "<!-- c -->\n[a]: http://u\n\nFin",
       "<!-- c -->\n\n[a]: http://u\n\nFin");
    to("definición bajo un comentario de varias líneas", "<!--\nc\n-->\n[a]: http://u",
       "<!--\nc\n-->\n\n[a]: http://u");
    to("definición bajo un comentario de un texto", "a <!-- c -->\n[a]: u",
       "a <!-- c --> \\[a]: u");
    to("insignia con sus definiciones bajo un comentario",
       "[![T]][l]\n\n<!-- L -->\n[T]: https://e.com/t.svg\n[l]: https://e.com\n[o]: https://e.com/x",
       "[![T](https://e.com/t.svg)](https://e.com)\n\n<!-- L -->\n\n[o]: https://e.com/x");
    same("definición en un aviso", "> [!NOTE]\n> [a]: http://u");
    same("definición en un aviso, tras una línea en blanco", "> [!NOTE]\n> \n> [a]: http://u");
    to("referencia partida en una cita", "> Ver [guía de\n> uso] y\n\n[guía de uso]: http://e.com/g",
       "> Ver [guía de uso](http://e.com/g) y");
    to("rótulo partido en una cita", "> Ver [x][ref\n> dos] y\n\n[ref dos]: http://e.com/g",
       "> Ver [x](http://e.com/g) y");
    to("insignia partida en una cita", "> [![A\n> b]][l]\n\n[a b]: i.png\n[l]: u", "> [![A b](i.png)](u)");
    same("enlace con un espacio por texto", "[ ](u) hola");
    same("enlace con un espacio en un título", "# [ ](u) hola");
    same("solo un enlace con un espacio", "a\n\n[ ](u)\n\nb");
    same("enlace con un espacio en una lista", "- [ ](u) hola\n- b");
    to("lo que parece una definición en un párrafo", "uno\n[//]: # (x)",
       "uno \\[//]: # (x)");
    same("imagen con enlace tras un código en otro", "[`r`](e) [![I](b)](r)");
    same("imagen con enlace tras un código entre corchetes", "[`r`] y [![I](b)](r)");
    same("imagen con enlace tras un corchete suelto", "(0, 1] [![b](b.svg)](u)");
    same("imagen con enlace tras un corchete escapado", "a\\] b [![b](b.svg)](u)");
    to("insignia por referencia", "[![T]][L]\n\n[T]: https://e.com/a.svg\n[L]: https://e.com",
       "[![T](https://e.com/a.svg)](https://e.com)");
    to("insignia por referencia en dos líneas", "[![Build\nStatus]][L]\n\n[Build Status]: https://e.com/a.svg\n[L]: https://e.com",
       "[![Build Status](https://e.com/a.svg)](https://e.com)");
    same("correo en el texto de un enlace", "the [sudo-workers@sudo.ws list](https://e.com) x");
    same("dirección en el texto de un enlace", "[https://x.com/a b](https://e.com)");
    same("www en el texto de un enlace", "[www.x.com aqui](https://e.com)");
    same("dirección que es todo el texto del enlace", "[https://x.com/a](https://e.com)");
    same("correo escapado en un enlace", "[\\@fulano](https://e.com)");
    same("enlace sin texto en un título", "## [](#header-1)Header 1");
    same("enlace sin texto", "a [](u) b");
    same("solo un enlace sin texto", "[](u)");
    same("enlace sin texto en un elemento", "- [](u)");
    same("enlace sin texto y con título", "a [](u \"t\") b");
    same("cursiva y código en un enlace", "[_a_ y `b`](u)");
    same("código y cursiva en un enlace", "[`b` y _a_](u)");
    to("cursiva y corchetes en un enlace", "[ver _esto_ y [x]](u)",
       "[ver _esto_ y \\[x\\]](u)");
    to("título en dos líneas", "[a](u \"c\nd\") e",
       "[a](u \"c d\") e");
    to("título de una imagen en dos líneas", "![a](u \"c\nd\") e",
       "![a](u \"c d\") e");
    same("enlace en negrita y cursiva", "**_[c](uv)_** w");
    to("enlace en cursiva y negrita", "_**[c](u_v)**_",
       "**_[c](u_v)_**");
    to("enlace en los dos énfasis", "*__[c](u_v)__*",
       "***[c](u_v)***");
    same("enlace en cursiva", "_[c](u_v)_ y _ver [c](uv) x_");
    to("dirección en cursiva", "_mira <https://e.com/a_b>_ y _foo@b.com_",
       "_mira <https://e.com/a_b>_ y _[foo@b.com](mailto:foo@b.com)_");
    to("dirección con punto y coma", "https://g.org/?p=s.git;a=summary",
       "<https://g.org/?p=s.git;a=summary>");
    to("dirección con corchetes", "https://github.com/[owner]/[repo]/issues",
       "<https://github.com/[owner]/[repo]/issues>");
    to("dirección con &", "https://e.com/x?toc=./ref/toc.json&view=1",
       "<https://e.com/x?toc=./ref/toc.json&view=1>");
    to("dirección con & y punto y coma", "https://e.com/x?a=1&b=2;c=3",
       "<https://e.com/x?a=1&b=2;c=3>");
    to("dirección con una raya", "https://e.com/Cauchy–Riemann y ya", "<https://e.com/Cauchy–Riemann> y ya");
    to("dirección en japonés", "https://e.com/日本・東京（x） fin", "<https://e.com/日本・東京（x）> fin");
    to("dirección con otros signos", "https://e.com/a→b’s/¿q🎉", "<https://e.com/a→b’s/¿q🎉>");
    to("dirección con una entidad", "Mira https://e.com/?a=1&amp;b=2 y", "Mira <https://e.com/?a=1&b=2> y");
    to("dirección con una entidad detrás", "https://e.com/?a=1&amp;b=2&quot; y &copy;",
       "<https://e.com/?a=1&b=2>\" y ©");
    to("dirección al final de una frase", "(ver https://e.com/a_(b)).",
       "(ver <https://e.com/a_(b)>).");
    same("solo una fórmula en un enlace", "[$E$](u)");
    same("fórmula en un enlace", "[a $x$ b](c.md) y [a $\\frac{1}{2}$ b](c.md \"t\")");
    same("subíndice en un enlace", "[H~2~O](u)");
    same("superíndice en un enlace", "[1^er^ premio](u)");
    same("enlace en un superíndice", "x^[1](#r)^ y");

    // Negrita con `__`
    to("__ con un asterisco", "__void sendData(const char*, int)__",
       "**void sendData(const char\\*, int)**");
    to("__ con código", "__a `b` c__ y __`d`__",
       "**a `b` c** y **`d`**");
    to("__ con una fórmula", "__$x$__",
       "**$x$**");
    to("tres guiones bajos", "___texto___",
       "**_texto_**");
    to("__ con cursiva", "__*a*__",
       "***a***");
    to("__ con negrita", "__a **b** c__",
       "**a b c**");
    to("__ con un enlace", "__[a](b)__ y __a__ y __a@b.es__",
       "**[a](b)** y **a** y **[a@b.es](mailto:a@b.es)**");
    to("__ dentro de una palabra", "a__b__c y `__d__`",
       "a__b__c y `__d__`");

    // Signos
    same("~ de aproximadamente", "- a (~35 FPS) b (~35 FPS).");
    same("~ entre porcentajes", "10%~20% y 30%~40%");
    to("~ suelta junto a una cursiva", "~_x_ ~3 a", "\\~_x_ ~3 a");
    to("tachado con uno y con dos", "~~d~~ y ~e f~ g",
       "~~d~~ y ~~e f~~ g");
    same("signo tras un código", "`i`+1");
    same("guion tras un código", "x `a`- b");
    same("guion tras un código en un título", "# `a` - b");
    same("número en un enlace y un punto", "[1](u). b");
    same("número en un enlace y un paréntesis", "[1](u)) b");
    same("número en negrita y un punto", "**1**. b");
    to("corchete antes de un enlace en un elemento", "- uno\n\n  Texto [ver [doc](http://e.com)] fin",
       "- uno\n\n  Texto [ver [doc](http://e.com)] fin");
    to("lo mismo en una numerada", "1.  uno\n\n    Texto [ver [doc](http://e.com)] fin",
       "1.  uno\n\n    Texto [ver [doc](http://e.com)] fin");
    to("línea muy larga de guiones", "+------------------------------------------------------------+------------------------------------------------------------+ | x",
       "\\+------------------------------------------------------------+------------------------------------------------------------+ |\nx");
    same("corchetes en una palabra larga", "[installation_path]/host-linux-[arch]/S");
    to("enlace sin texto en un subíndice", "~[](u)H~ a", "\\~[](u)H\\~ a");
    same("dos saltos forzados seguidos", "a\\\n\\\nb");
    same("dos saltos forzados con espacios", "a  \n\\\nb");
    same("dos saltos forzados en una lista", "- a\\\n  \\\n  b");

    // Código sangrado en un elemento o en una cita
    to("código en la línea de la viñeta, con una redirección", "-     $ ls\n      > out.txt",
       "- ```\n  $ ls\n  > out.txt\n  ```");
    to("lo mismo, con una etiqueta", "1.     x\n       <b>", "1.  ```\n    x\n    <b>\n    ```");
    to("cita con código pegada al texto de un elemento", "- a\n  >     x\n- b",
       "- a\n\n  > ```\n  > x\n  > ```\n- b");
    to("lo mismo, numerado", "1. a\n   >     x\n2. b", "1.  a\n\n    > ```\n    > x\n    > ```\n2.  b");
    to("dos citas con código", ">     a\n\n>     b", "> ```\n> a\n> ```\n\n> ```\n> b\n> ```");
    to("una cita con una línea en blanco en su código", ">     a\n>\n>     b", "> ```\n> a\n> \n> b\n> ```");
    to("cita, su línea de detrás y más de ella", "> a\nb\n>     <c", "> a b <c");
    to("un menor suelto no acaba la cita", "> a\n<\n>     b", "> a < b");

    // Una viñeta sin nada no interrumpe un párrafo
    to("viñeta vacía tras un párrafo", "Compra:\n* \n\nOtro", "Compra: *\n\nOtro");
    to("número vacío tras un párrafo", "Texto\n1. ", "Texto 1.");
    to("viñeta vacía y una lista", "Lista:\n* \n* a", "Lista: *\n\n* a");
    to("viñeta vacía tras el texto de un elemento", "- a\n  + \n- b", "- a +\n- b");
    to("elemento vacío entre otros", "- a\n- \n- b", "- a\n-\n- b");

    // Celdas
    to("celda que acaba en una barra", "| a | b |\n|---|---|\n| C:\\ | x\\ |\n| `C:\\` | y |",
       "\n|a  |b |\n|---|---|\n|C:\\\\ |x\\\\ |\n|`C:\\`|y |");
    same("celda con un espacio duro", "\n|a|b|\n|---|---|\n|\u00a0|x|");
    to("aviso con un elemento vacío", "> [!TIP]\n> 1.", "> [!TIP]\n> \n> 1.\n> ");

    // Definiciones
    same("nota al pie en una tarea", "ref[^1]\n\n- [ ] [^1]: nota");
    to("definición en una tarea", "- [x] [r]: nota", "- [x] \\[r]: nota");
    same("rótulo de nota con un espacio", "ref[^1]\n\n[^1a b]: nota");
    same("rótulo de nota vacío", "[^]: nota");
    same("rótulo de nota en dos líneas", "ref[^1]\n\n[^1\n2]: nota");
    same("rótulo en dos líneas", "[a\nb]: nota\n\nfin");
    same("rótulo en dos líneas, citado", "> [a\n> b]: nota");
    to("rótulo en dos líneas en una tarea", "- [ ] [a\n  b]: nota", "- [ ] \\[a b]: nota");
    to("rótulo en dos líneas, usado", "x [a b] y\n\n[a\nb]: http://u.es", "x [a b](http://u.es) y");
    to("rótulo que corta un subrayado", "[a\n---\nb]: nota", "## \\[a\n\nb]: nota");
    to("definición tras una línea sin su cita", "> a\nb\n> [^x y]: n", "> a b [^x y]: n");
    to("lo mismo, de un enlace", "> a\nb\n> [r]: n", "> a b \\[r]: n");

    // La viñeta pegada a la `>` de su cita
    to("viñeta pegada a la cita, con código", ">-     if (a\n>       > b)",
       "> - ```\n>   if (a\n>   > b)\n>   ```");
    to("lo mismo, en un elemento", "- >1.     a", "- > 1.  ```\n  >     a\n  >     ```");
    to("viñeta pegada a la cita, con una valla", ">- ```\n>   c\n>   ```", "> - ```\n>   c\n>   ```");
    to("viñeta pegada a la cita, con tabuladores", ">-\t\ta", "> - ```\n>    a\n>   ```");
    to("dos viñetas pegadas a la cita", ">- - a\n>- b", "> -\n>   - a\n> - b\n> ");
    same("viñeta pegada a la cita en un código", "```\n>- a\n```");
    same("viñeta pegada a la cita en un bloque de HTML", "<div>\n>- a\n</div>");

    // Un destino entre `<>` no es una dirección suelta: lo que seguía se guardaba dos veces.
    same("destino entre <> con un espacio duro", "x [a](<\u00a0https://e.com>) fin\n\nb");
    to("destino entre <> con paréntesis", "x [a](<(https://e.com)>) c\n\nb", "x [a]((https://e.com)) c\n\nb");
    to("definición con un espacio duro", "[1]: \u00a0https://e.com\n\n[1]\n\nb", "[1](<\u00a0https://e.com>)\n\nb");
    to("imagen y título", "x ![a](<«https://e.com»> \"t\") c\n\nb", "x ![a](«https://e.com» \"t\") c\n\nb");
    to("destinos en una celda", "|[a](<#https://e.com>)|c|\n|-|-|\n|d|e|",
       "\n|[a](#https://e.com)|c|\n|---|---|\n|d|e|");
    to("referencia que parece una dirección", "[<.a:b>]\n\n[<.a:b>]: c", "[<.a:b>](c)");
    // Un correo puede empezar por una cifra o un signo, e ir en el texto de un enlace.
    to("correo con cifras", "Ana <12345678a@uni.es>, _<1@b.es>_",
       "Ana [12345678a@uni.es](mailto:12345678a@uni.es), _[1@b.es](mailto:1@b.es)_");
    to("correo con signos", "- <_a@uni.es> <58+t@b.es>",
       "- [_a@uni.es](mailto:_a@uni.es) [58+t@b.es](mailto:58+t@b.es)");
    to("correo en un enlace", "[<ana@uni.es>](mailto:ana@uni.es) c", "[ana@uni.es](mailto:ana@uni.es) c");
    same("correo que es texto en un enlace", "[\\<a@b.es>](x) [\\<http://a.es>](x)");
    // La sangría de una línea sin las `>` de la cita es la del elemento en el que está la cita.
    to("valla sangrada bajo una cita", "- a\n  > c\n    ```sh\n    d\n    ```\n- b",
       "- a\n\n  > c\n\n  ```sh\n  d\n  ```\n- b");
    to("valla muy sangrada bajo una cita", "- a\n  > c\n      ~~~\n      d\n      ~~~\n- b",
       "- a\n\n  > c ~~~ d ~~~\n\n- b");
    // Una `>` de un código sangrado no es una cita.
    to("código sangrado en una cita", ">     > a &amp; x^2^ $y$\n>     > https://e.com",
       "> ```\n> > a &amp; x^2^ $y$\n> > https://e.com\n> ```");
    for (const char *code : {"cod", "a = b * c;\n>   >\n>   >   int x;"}) {
        const QByteArray md = "> - uno\n> \n>   > - ```c\n>   >   " + QByteArray(code) + "\n>   >   ```";
        same(code, md.constData());
    }
    to("elemento vacío en una cita de una lista citada", "> - uno\n>\n>   > -\n>   > - b",
       "> - uno\n> \n>   > -\n>   > - b\n> > ");
    to("código sangrado en una lista citada", "> - a\n>\n>       > &amp;", "> - a\n> \n>   ```\n>   > &amp;\n>   ```");
    same("código sangrado tras una valla citada", "> ```\n> a\n> ```\n      > - b");
    // Una valla o una viñeta con ella, tan sangradas, siguen al párrafo.
    to("viñeta con una valla en un párrafo", "x\n    - ```\ny", "x - \\`\\`\\` y");
    to("raya de tabla tras un párrafo sin celdas", "x\n    > b\n|-|-|", "x > b |-|-|");
    to("cita más sangrada que su elemento", "   2. m\n    >\n    c", "2.  m > c");
    to("cita más sangrada que su elemento, en otra", ">    2. m\n>     >\n>     c\n> d", "> 2.  m > c d\n> ");
    to("HTML tras una viñeta que es texto", "  2. m\n    - i\n     <div>x</div>", "2.  m - i\n\n    <div>x</div>");
    same("código sangrado tras la valla de un elemento", "- ```\n  a\n  ```\nb\n\n    > q\n    <!-- c -->");
    to("definición que sigue a un párrafo", "a\n    > ```\n[r]: u", "a > \\`\\`\\` \\[r]: u");
    // La línea en blanco de delante de un bloque de HTML va fuera de la cita que se abre con él.
    to("cita con HTML en un elemento", "1. a\n   > <div>x</div>\n2. b",
       "1.  a\n\n    > <div>x</div>\n\n2.  b");
    to("cita con una definición en un elemento", "- a\n  > [r]: u\n- b", "- a\n\n  > [r]: u\n\n- b");
    // Si la cita ya estaba abierta, va dentro, aunque a la línea de antes le falte la `>`.
    to("HTML tras una línea sangrada sin su cita", "> a\n    <b>c</b>\n> <!-- d -->",
       "> a <b>c</b>\n> \n> <!-- d -->");
    to("HTML tras una dirección sangrada sin su cita", "- > a\n      <https://e.com> c\n  > <div>x</div>",
       "- > a <https://e.com> c\n  >\n  > <div>x</div>");
    to("lo mismo, en una lista citada", "> - a\n    <b>c</b>\n>   <div>x</div>\n> - d",
       "> - a <b>c</b>\n> \n>   <div>x</div>\n> \n> - d\n> ");
    // Un título o una raya tan sangrados son texto, y lo de debajo sigue en su párrafo.
    to("almohadilla sangrada y fórmulas", "a\n    # b\n    c $x^2$ d $y_1$", "a # b c $x^2$ d $y_1$");
    to("raya sangrada y fórmulas", "a\n    ---\n    $x$", "a --- $x$");
    to("almohadilla sangrada en una cita", "> a\n>     # b\n    > $z$ x^2^", "> a # b > $z$ x^2^");
    // Una `>` fuera del elemento en el que está la cita abre otra.
    to("código en otra cita, con una >", "- a\n  > b\n>     > c", "- a\n\n  > b\n\n> ```\n> > c\n> ```");
    to("código en otra cita, con una etiqueta", "- > a\n>     <b>x</b>", "- > a\n\n> ```\n> <b>x</b>\n> ```");
    to("código en otra cita, con un correo", "- > a\n>     <1@b>", "- > a\n\n> ```\n> <1@b>\n> ```");
    to("código en otra cita, con una > sola", "1. >*\n>     >\n>\n> c", "1.  > *\n\n> ```\n> >\n> ```\n> c");
    to("código en una cita, tras una nota al pie", "[^1]: a\n>     > &amp; x^2^",
       "[^1]: a\n\n> ```\n> > &amp; x^2^\n> ```");
    to("elemento que parece una raya de tabla", "a\n    <b>x</b>\n- |--\n- |---",
       "a <b>x</b>\n\n- |--\n- |---");
    // Que un signo lleve barra no cambia lo que hay que poner en el de al lado.
    to("más y dos tildes", "+~3-5K in + ~1-2K out", "\\+~3-5K in + ~1-2K out");

    // Mezclas de listas, citas, tablas y código que solo se ven en documentos hechos al azar.
    to("lista tras una raya pegada a otra", "* b\n---\n\n+ c", "* b\n\n- - -\n+ c");
    to("cita de un elemento que empieza por una línea vacía", "- a\n  >\n  > b", "- a\n\n  > b");
    to("lo mismo, con código", "- a\n  >\n  >     c", "- a\n\n  > ```\n  > c\n  > ```");
    to("lista sangrada en una cita, tras una valla", "- d\n  > ```\n  > h\n  > ```\n  >\n  > >   - a",
       "- d\n\n  > ```\n  > h\n  > ```\n  > >\n  > > - a");
    to("línea sin su > y una cita en el elemento", "> - a\n    k\n>     > x",
       "> - a k\n> \n>   > x");
    to("código tras la cita de un elemento de otro", " -    - uno\n      > a\n\n    dos",
       "-\n  - uno\n\n  > a\n\n```\ndos\n```");
    to("dos definiciones en una viñeta, una sin sangría", "- [r]: u\n[a]: n\n[a] [r]",
       "- [a](n) [r](u)");
    to("definición tras la cita de un elemento", "1. -\n   > - [r]: u\n   [a]: n\n\n   > x",
       "1.\n    -\n\n    > - [r]: u\n\n    [a]: n\n\n    > x");
    to("texto sangrado tras una definición en una viñeta", "- [a]: n\n\n    muy\n  > x\n\n[a]",
       "- muy\n\n  > x\n\n[a](n)");
    to("cita tras una definición que sigue a una viñeta vacía", "-\n[a]: n\n  > x\n\n[a]",
       "-\n\n> x\n\n[a](n)");
    to("$$ en un elemento y otro en una cita de fuera", "   - $$\n   > y $$", "- $$\n\n> y $$");
    to("cuatro $$ sueltos", "> y $$\n- $$\n> $$ x\n\n- $$", "> y $$\n\n- $$\n\n> $$ x\n\n- $$");
    to("rayas de una tabla más adentro que su cabecera", "- > # T\n    - s\n  |a|b|\n        |-|-|",
       "- > # T\n\n  - s |a|b| |-|-|");
    same("título tras la tabla de un elemento", "- |a|b|\n  |---|---|\n  |1|2|\n\n  # dos");
    to("texto tras la tabla de un elemento numerado", "1. uno\n\n   |a|b|\n   |---|---|\n   |1|2|\n\n   x\n2. dos",
       "1.  uno\n\n    |a|b|\n    |---|---|\n    |1|2|\n\n    x\n\n2.  dos");
    to("tabla, lista y cita en un elemento", "- x\n\n  |a|b|\n  |---|---|\n  |1|2|\n\n  - q\n\n    |a|b|\n    |---|---|\n    |1|2|\n\n  > c\n- y",
       "- x\n\n  |a|b|\n  |---|---|\n  |1|2|\n\n  - q\n\n    |a|b|\n    |---|---|\n    |1|2|\n\n  > c\n\n- y");
    to("tabla citada en un elemento", "- x\n  > |a|b|\n  > |---|---|\n\n  p",
       "- x\n\n  > |a|b|\n  > |---|---|\n\n  p");
    to("tabla pegada al texto de su elemento", "- x\n  |a|b|\n  |---|---|\n  |1|2|\n- y",
       "- x\n\n  |a|b|\n  |---|---|\n  |1|2|\n\n- y");
    to("rayas sin la sangría de su elemento", "- x\n|a|b|\n|---|---|\n- y",
       "- x |a|b| |---|---|\n- y");
    to("rayas fuera de la cita", "> |a|b|\n|---|---|", "> |a|b| |---|---|");
    to("dos citas, y la segunda empieza por código", "> a\n\n>     x", "> a\n\n> ```\n> x\n> ```");
    to("texto tras el código de un elemento citado", ">  -     cod\n>\n>    texto\n>  - b",
       "> - ```\n>   cod\n>   ```\n>   texto\n> \n> - b\n> ");
    to("nota al pie muy adentro de un párrafo", "- t\n      h\n      [^1]: n", "- t h [^1]: n");
    to("valla muy adentro, tras una línea sin sangría", "> - x\n> y\n>     - ```",
       "> - x y\n>   - ```\n>     ```");
    to("fila y raya muy adentro", "- t\n      |a|b|\n      ---", "- t |a|b| ---");
    to("código tras una valla en una lista citada", ">  - a\n>\n>    ```\n>    b\n>    ```\n>\n>        c",
       "> - a\n> \n>   ```\n>   b\n>   ```\n>   ```\n>   c\n>   ```");
    to("línea sin sus > antes de una lista", "> > > z\n> uno\n> >  +     k",
       "> > > z uno\n> > \n> > + ```\n> >   k\n> >   ```");
    to("dos $$ en dos citas", "> $$ x\n\n- ```\n  k\n  ```\n\n> y $$",
       "> $$ x\n\n- ```\n  k\n  ```\n> y $$");
    to("pre sin cerrar en un elemento", "- <pre>\n\n      cod\n- b", "- <pre>\n\n      cod\n\n- b");
    to("pre sin cerrar tras un texto", "- a <pre>\n      k", "- a <pre> k");
    same("comentario sin cerrar en una cita", "> <!-- a\n> *b*\n\nc *d*");
    to("HTML bajo una viñeta vacía", "-\n  <div>\n  *a*\n  </div>", "- <div>\n  *a*\n  </div>");
    to("raya y HTML en un elemento", "- a\n\n  * * *\n  <!-- c -->", "- a\n\n  - - -\n\n  <!-- c -->");
    to("raya en la línea de la viñeta y HTML", "- * * *\n  <div>", "- ___\n\n  <div>");
    to("elemento vacío de otro tipo y texto", "- x\n1)  \nfoo", "- x\n1)\n\nfoo");
    to("definición bajo una viñeta vacía", "1.\n   [a]: n", "1.  [a]: n");
    to("cita tras la definición de un elemento", "1. [a]: n\n   > x", "1.  [a]: n\n\n    > x");
    to("línea sin su > tras una definición", "> [a]: n\nb", "> [a]: n\n> \n> b");
    same("definición en la cita de un elemento citado", "- > - [r]: u");
    to("definición y una línea muy sangrada", "[a]: n\n        muy", "[a]: n\n\nmuy");
    to("código citado que empieza por >", ">     > x", "> ```\n> > x\n> ```");
    to("título de una cita y código debajo", "> # T\n    > q", "> # T\n\n    > q");
    to("lo mismo, con otra cita detrás", "> # T\n    > q\n> > z", "> # T\n\n    > q\n\n> > z");
    to("definición tras un número que no es el 1", "Requisitos del punto\n4. [RFC]: https://e.com/rfc\n\nSegún [RFC].",
       "Requisitos del punto 4. \\[RFC]: <https://e.com/rfc>\n\nSegún [RFC].");
    to("lo mismo, sin usar", "Hola\n2. [s]: #x", "Hola 2. \\[s]: #x");
    to("lo mismo, en una cita", "> hola\n> 3. [s]: x", "> hola 3. \\[s]: x");
    to("lo mismo, en un elemento", "- hola\n  3. [s]: x", "- hola 3. \\[s]: x");
    to("salto forzado tras una definición", "[r]: http://q.r\nCalle Mayor 1  \nMadrid",
       "[r]: http://q.r\n\nCalle Mayor 1  \nMadrid");
    to("salto forzado tras una definición que se usa", "> [r]: http://q.r\n> Calle Mayor 1  \n> Madrid [r]",
       "> Calle Mayor 1  \n> Madrid [r](http://q.r)");
    to("dirección en negrita en un título", "# ver **http://e.com/x** hoy", "# ver **<http://e.com/x>** hoy");
    same("dirección en negrita y cursiva en un título", "# *a **<http://e.com/x>** b*");
    same("imagen y dirección en la negrita de un título", "# ver **a ![a](b.png) <http://e.com/x> y** hoy");
    to("cita con una línea vacía y código bajo una viñeta", "-\n  >\n  >     k\n  b", "- > ```\n  > k\n  > ```\n  b");
    to("lo mismo, dentro de otra cita", "> -\n>   >\n>   >     k", "> - > ```\n>   > k\n>   > ```");
    to("cita vacía entre dos párrafos de un elemento", "- a\n  >\n  b", "- a\n\n  b");
    to("lista pegada a un bloque de HTML, y código", "<p>x</p>\n1. e\n\n    <d>\n\n    y",
       "<p>x</p>\n1. e\n\n    <d>\n    \n    y");
    same("lista y valla en un bloque de HTML", "<div>\n- a\n```\nb\n\nc");
    to("$$ a los dos lados de un HTML sin cerrar", "1. $$\n   <!-- c\n     $$ z\n   x",
       "1.  $$\n\n    <!-- c\n      $$ z\n    x");
    to("salto forzado en una línea sin su >", "> - b\na  \n> a", "> - b a  \n>   a\n> ");
    to("lo mismo, con una sola de sus dos >", "> > b\n> a  \n> > a", "> > b a  \n> > a");
    to("dos códigos con una cita vacía en medio", "    a\n>\n    b", "    a\n\n```\nb\n```");
    to("cita que empieza fuera de la lista y sigue más adentro", "- a\n>\n   > k\n> q", "- a\n\n> k q");
    to("texto de un elemento que empieza por una cita vacía", "1.\n   >\n   a\n2. b", "1.  a\n2.  b");
    to("título citado tras un > muy adentro", "1. k\n         > q\n   > # T", "1.  k > q\n\n    > # T");
    to("definición bajo unos = que no son un subrayado", "# a\n===\n[r]: http://q.r\n\n[r]",
       "# a\n\n=== \\[r]: <http://q.r>\n\n[r]");
    to("dos citas vacías seguidas bajo una viñeta", "1.\n      >\n     >\n   - a\n   > q", "1.\n    - a\n\n    > q");
    to("un guion bajo una definición no es un subrayado", "[a]: n\n-\n[b]: n\nc [a]", "\\- \\[b]: n c [a](n)");
    to("unos = muy adentro de un párrafo", "hola\n9.    > a\n      > ===\n      >     a", "hola 9.    > a > === >     a");
    to("código en línea que se cierra al empezar una línea", "a `` x\n`` y", "a `x` y");
    to("lo mismo, solo en su línea", "a `\nx\n`. y", "a `x`. y");
    to("código en línea con rayas", "a `b\n|-|-|\nc` d", "a `b |-|-| c` d");
    to("valla sangrada en una cita", ">   ```\n>   a\n>   ```\n\nb", "> ```\n> a\n> ```\nb");
    to("valla sin cerrar seguida de otra en una lista", "- ```\n  a\n- b\n\n  ```\n  c\n  ```",
       "- ```\n  a\n  ```\n- b\n\n  ```\n  c\n  ```");
    same("imagen en un texto en cursiva", "*a ![b](c.png) d*");
    same("imagen en un texto tachado", "~~a ![b](c.png) d~~");
    to("lista separada con tabuladores", "*\ta\n\n*\tb", "* a\n\n* b");
    to("numerada tras una lista con tabuladores", "*\ta\n\n10) k", "* a\n\n10) k");
    to("dos viñetas vacías con una línea en blanco", "-\n\n  -", "-\n\n-");
    to("código bajo un número vacío", "1)\n\n10)\n\n    -", "1)\n\n2)\n\n```\n-\n```");
    to("pre pegado a una cita", "> k\n<pre>", "> k\n\n<pre>");
    to("pre pegado a un texto", "--\\>\n<pre>", "\\--\\>\n\n<pre>");
    same("valla dentro de un pre sin cerrar", "<pre>\n```");
    same("comentario sin cerrar, con una línea sangrada", "<!-- c\n  k");
    to("número que no es el 1 y una valla", "hola\nx y\n9. ```\n   uno\n   ```",
       "hola x y 9. \\`\\`\\` uno\n\n```\n```");
    to("lista numerada en la cita de un elemento", ">  -  >    1. tres\n>     >    2. dos\n>     >       a",
       "> - > 1.  tres\n>   > 2.  dos a\n> > ");
    to("cita en un número de la cita de un elemento", "- >    1. a\n  >\n  >    2. > [!NOTE]\n  >       > dos\n  x y",
       "- > 1.  a\n  >\n  > 2.  > [!NOTE]\n  >     > dos x y");
    to("código en la línea de debajo de una viñeta", "-\n      k", "- ```\n  k\n  ```");
    to("lo mismo, con una > en el código", "1.\n       > q", "1.  ```\n    > q\n    ```");
    to("cita bajo una línea de cita vacía", "-\n  >\n  > > a", "- > > a");
    to("código en una lista citada y sangrada", "1. >  -     z",
       "1.  > - ```\n    >   z\n    >   ```");
    to("código en una lista de dos citas", "- > >  +     k", "- > > + ```\n  > >   k\n  > >   ```");
    to("valla en una cita, y texto fuera de ella", "> - > ```\n>   a",
       "> - > ```\n>   > ```\n>   a");
    same("$$ en una cita y en la de dentro", "> $$ x\n> > y $$");
    to("$$ en una cita y otro al salir", "> $$ x\n>\n> y\n\n-     k\n\n> y $$",
       "> $$ x\n> \n> y\n\n- ```\n  k\n  ```\n> y $$");
    same("$$ tras una cita", "> a $$ x\n\ny $$ b");
    to("$$ dentro de un pre", "  $$ z\n\n<pre>\nx $$ y $$\n</pre>",
       "$$ z\n\n<pre>\nx $$ y $$\n</pre>");
    to("$$ en un elemento y otro en su cita", "- $$\n  > $$ x\n  $$", "- $$\n\n  > $$ x\n  >   $$");
    to("fórmula tras una valla sin cerrar de una lista citada", "> - ```\n>\n> x $$ y $$",
       "> - ```\n>   ```\n> x $$ y $$");
    to("valla sin cerrar de un elemento y otra en una cita", "- ```\n> ```\n- a",
       "- ```\n  ```\n> ```\n> ```\n- a");
    to("valla sin cerrar en la cita de un elemento", "1. > ```\n   a\n   *",
       "1.  > ```\n    > ```\n    a *");
    to("código en dos citas y rayas debajo", "> >     k\n> > a\n> > |-|-|",
       "> > ```\n> > k\n> > ```\n> > a |-|-|");

    // La negrita de solo una parte de una cabecera.
    same("negrita en parte de una cabecera", "\n|a **b** c|P<**T**>|a **b $x$**|\n|---|---|---|\n|1    |2   |3      |");
    // Enlaces e imágenes pegados, o dentro de un énfasis.
    same("dos enlaces iguales pegados", "[a](u)[a](u) y [$x$](u)[$x$](u)");
    same("dos enlaces iguales con marcas entre medias", "[a](u)**[b](u)** **[a](u)[b](u)**");
    same("dos enlaces iguales con subrayado entre medias", "[$x$](u)_[a](u)_");
    same("dos direcciones iguales pegadas", "<http://e.com><http://e.com>");
    to("una dirección tras una referencia", "[r]<http://e.com/y>\n\n[r]: u", "[r](u)<http://e.com/y>");
    to("dos correos iguales pegados", "<a@b.com><a@b.com>", "[a@b.com](mailto:a@b.com)[a@b.com](mailto:a@b.com)");
    same("dos direcciones iguales pegadas, con signos", "<http://e.com/a?b&c><http://e.com/a?b&c> <http://e.com/a\\b><http://e.com/a\\b>");
    to("una dirección suelta pegada a otra", "http://e.com<http://e.com>", "<http://e.com><http://e.com>");
    to("una dirección pegada a un correo", "<a@b.com>http://e.com/x", "[a@b.com](mailto:a@b.com)<http://e.com/x>");
    same("imagen en cursiva", "*a ![x](u.png) b* **![x](u.png)** ~~c ![x](u.png)~~");
    same("imagen con enlace en negrita", "**a [![x](u.png)](v) b**");
    // Direcciones sueltas con signos al lado.
    same("dirección y corchete con barra", "www.e.com/x\\[ y");
    same("dirección con una barra", "http://e.com/a\\_b");
    to("dirección, paréntesis y barra", "http://e.com/x)\\~ y", "<http://e.com/x>)\\~ y");
    to("dirección pegada a su cita, en una lista", "- >http://e.com/a", "- > <http://e.com/a>");
    to("dirección tras una línea en blanco y una cita", "\n>www.e.com/x~", "> [www.e.com/x](http://www.e.com/x)~");
    to("dirección en una celda que parece una definición", "|[x]:&nbsp;www.e.com/y|\n|---|",
       "\n|\\[x]: [www.e.com/y](http://www.e.com/y)|\n|---|");
    to("correo tras lo que parece una definición", "x\n[r]: u a@b.com", "x \\[r]: u [a@b.com](mailto:a@b.com)");
    same("correo tras un corchete con barra", "[r]:\\[1a@b.com");
    to("dirección tras otra y un signo", "www.a.com - >http://e.com/a", "[www.a.com](http://www.a.com) - >http://e.com/a");
    to("dirección con dólares y un espacio duro", "http://e.com/a$x$&nbsp;y", "<http://e.com/a$x$>\u00a0y");
    // El énfasis de una dirección pegada a una letra va por dentro.
    to("dirección en negrita tras una letra", "Ver**http://e.com** ya", "Ver[**http://e.com**](http://e.com) ya");
    to("dirección con corchetes en negrita tras una letra", "Ver**https://e.com/lista?x[]=1** ya",
       "Ver[**https://e.com/lista?x\\[\\]=1**](https://e.com/lista?x[]=1) ya");
    to("dirección en cursiva tras una letra", "a*http://e.com/b|* x", "a[*http://e.com/b|*](http://e.com/b|) x");
    to("dirección en subíndice", "CO~http://e.a~ x", "CO~<http://e.a>~ x");
    to("dirección en negrita", "Ver **http://e.com** ya", "Ver **<http://e.com>** ya");
    // Un correo junto a un espacio duro.
    to("correo y espacio duro", "a a@b.com&nbsp;y", "a [a@b.com](mailto:a@b.com)\u00a0y");
    to("espacio duro y correo", "**Correo:**&nbsp;a@b.com", "**Correo:**\u00a0[a@b.com](mailto:a@b.com)");
    to("correo y espacio duro en negrita", "x **a@b.com&nbsp;** y", "x **[a@b.com](mailto:a@b.com)**\u00a0 y");
    to("correo y espacio duro en una celda", "| a@b.com&nbsp; |\n|---|", "\n|[a@b.com](mailto:a@b.com)\u00a0|\n|---|");
    // Signos sueltos que con las barras de los demás serían otra cosa.
    to("menos y dos tildes", "-~ _+ (~4)]", "\\-~ _+ (~4)]");
    same("un corchete solo", "\\[ \\]");
    to("definición con corchetes en el rótulo", "[\\][r]: u", "\\[\\]\\[r]: u");
    to("corchete sin cerrar en un título", "# [«[x]: b", "# [«\\[x]: b");
    same("nota y corchetes sueltos en un título", "# )[^1]([^");
    same("lo que con una barra no es una nota", "a \\[^1] b[^1] [\\^1]");
    same("super/subíndice con una barra dentro", "x^\\[a]^ y");
    same("barra delante de un signo en el lenguaje", "~~~\\\\* x\na\n~~~");
    to("tilde en el lenguaje", "~~~~\\~\na\n~~~~", "~~~\\~\na\n~~~");
    // Un código en línea repartido entre líneas muy sangradas: la barra no es un salto.
    to("código con una barra, entre lo que parecen vallas", "x\n           ```\n\\\n           ``` b", "x `\\` b");
    to("código en varias líneas sangradas", "x\n           ``` a\n\\b\\\n           ``` c", "x `a \\b\\` c");
    // El salto de una línea con un enlace que no se cierra hacía de ella otro párrafo.
    to("salto tras un enlace sin cerrar", "[a](b \\\ndos", "\\[a](b\\\ndos");
    to("salto con espacios tras un enlace sin cerrar", "[a](b  \ndos", "\\[a](b  \ndos");
    to("salto tras lo que parece una definición", "[a]: b c  \nz", "\\[a]: b c  \nz");
    same("salto tras un enlace", "[a](b) x  \ndos");
    // `$`.
    to("dos precios en líneas seguidas", "Cuesta $5 y\nb 10$ fin", "Cuesta \\$5 y b 10$ fin");
    to("dos precios en líneas seguidas, sin palabras", "Cuesta $5,\n10$ fin", "Cuesta \\$5, 10$ fin");
    // El ajuste del texto a un ancho parte una fórmula en línea.
    to("fórmula partida en dos líneas", "La suma $x_1 +\nx_2$ vale uno.", "La suma $x_1 + x_2$ vale uno.");
    to("fórmula partida, con órdenes", "Sea $\\alpha_1 +\n\\beta_2$ y $z$", "Sea $\\alpha_1 + \\beta_2$ y $z$");
    to("fórmula partida en un elemento", "- Si $a <\n  b$ entonces", "- Si $a < b$ entonces");
    to("fórmula partida en una cita", "> Si $a <\n> b$ y $c =\nd$", "> Si $a < b$ y $c = d$");
    to("fórmula partida en una nota", "x[^1]\n\n[^1]: sea $f(x,\n    y)$", "x[^1]\n\n[^1]: sea $f(x, y)$");
    to("intervalo partido en dos líneas", "Sea $x = (0,\n1]$ y $a \\left[ b,\nc \\right)$ y",
       "Sea $x = (0, 1]$ y $a \\left[ b, c \\right)$ y");
    to("fórmula partida y pegada a una letra", "the $(n -\n1)$th", "the $(n - 1)$th");
    same("fórmula con un salto forzado", "Sea $a +  \nb$ y");
    // Las etiquetas, las casillas y los corchetes que solo usan otros programas.
    same("etiquetas de Obsidian", "#proyecto/x #idea\n\n- [ ] #task Comprar\n- #a\n\n> #cita");
    to("etiquetas en una celda", "| [[A]] | #b |\n|---|---|\n| # c | #d |", "\n|[[A]]|#b|\n|---|---|\n|\\# c  |#d|");
    same("etiqueta en un título", "# #tag");
    same("almohadillas que serían un título", "\\# a\n\n\\#\n\n\\###### b");
    same("etiquetas escapadas", "\\#a\n\n\\##b");
    same("casillas propias", "- [/] a medias\n- [i] x\n- \\[/] c\n- \\[x] d\n- [x] e");
    same("corchetes que no son un enlace", "[TOC]\n\nnota^[en línea], [ver @s, p. 3] y [a b]{.c}");
    same("corchetes escapados", "\\[TOC] y \\[b](c) y a \\[d] e");
    same("corchetes con una definición", "a \\[R] y [s] c\n\n[r]: u");
    // El nombre de una nota de Obsidian es texto.
    same("guiones bajos dobles en un enlace de Obsidian", "[[__init__]] y ![[__i__.png]] y [[d_e_]] *c*");
    same("enlace de Obsidian y un corchete escapado", "[[__a__]]\\[a]");
    same("enlace de Obsidian y algo que no lo hace otro", "[[__i__]](a b) y [[__i__]][b] y [[__i__]][[__j__]]");
    same("enlace de Obsidian y una cursiva", "[[__i__]]_[a]_ y [[__i__]]*(a b)* y _[a]_[[__j__]]");
    to("enlace de Obsidian que es otro", "[[__i__]][b] y [[__i__]](u)\n\n[b]: u", "[\\[**i**\\]](u) y [\\[**i**\\]](u)");
    same("bloque de Obsidian junto a un superíndice", "[[Nota#^a1b2c3]] x^2^");
    to("enlace de Obsidian en el texto de otro", "[x [[__a__]] y](u)", "[x \\[\\[**a**\\]\\] y](u)");
    same("muchos corchetes seguidos", "[abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc][abc]");
    // Lo que va pegado a la primera línea de una nota.
    to("lista pegada a una nota", "x[^1]\n\n[^1]: nota.\n    - a\n    - b", "x[^1]\n\n[^1]: nota.\n\n    - a\n    - b");
    to("lista pegada al rótulo de una nota", "x[^1]\n\n[^1]:\n    1. a\n    2. b", "x[^1]\n\n[^1]:\n\n    1. a\n    2. b");
    to("lista de una nota con una línea sin sangría", "x[^1]\n\n[^1]: nota.\n    - a\nb\n2. c",
       "x[^1]\n\n[^1]: nota.\n\n    - a\n    b\n\n2.  c");
    to("lista de una nota citada, con una línea suelta", "> [^1]: n\n>     - a\nb", "> [^1]: n\n> \n>     - a\n>     b");
    to("lista de una nota citada, con un elemento sin su >", "> [^1]: n\n>     - a\n    - b", "> [^1]: n\n> \n>     - a\n>     - b");
    to("lista de una nota citada", "> x[^1]\n>\n> [^1]: nota\n>     - a", "> x[^1]\n> \n> [^1]: nota\n> \n>     - a");
    to("tabla pegada a una nota", "x[^1]\n\n[^1]: Valores:\n    | a | b |\n    |---|---|\n    | 1 | 2 |",
       "x[^1]\n\n[^1]: Valores:\n\n    | a | b |\n    |---|---|\n    | 1 | 2 |");
    // Una valla pegada a una nota acaba: lo que sigue no es código.
    to("valla pegada a una nota", "[^1]: n\n    ```\n    t\n    ```\n\nx^2^ __b__ $a_1$ [r]\n\n[^2]: m\n    - a\n\n[r]: u",
       "[^1]: n\n\n    ```\n    t\n    ```\n\nx^2^ **b** $a_1$ [r](u)\n\n[^2]: m\n\n    - a");
    to("valla sin cerrar pegada a una nota citada", "> [^1]: n\n>     ```\n>     t\n>\n> x^2^ __b__",
       "> [^1]: n\n> \n>     ```\n>     t\n> \n> x^2^ **b**");
    // Lo de una nota se guarda como está, y necesita su definición aunque la use también el texto.
    to("referencia en la lista de una nota y fuera", "Ver [R].\n\n[^1]: Casos:\n    - el de [R]\n    - otro\n\n[R]: u",
       "Ver [R](u).\n\n[^1]: Casos:\n\n    - el de [R]\n    - otro\n\n[R]: u");
    to("referencia en la tabla de una nota y fuera",
       "[i][f] ![i][f] [s]\n\n[^1]: n\n    | a | ![i][f] |\n    |---|---|\n\n[f]: i.png\n[s]: v",
       "[i](i.png) ![i](i.png) [s](v)\n\n[^1]: n\n\n    | a | ![i][f] |\n    |---|---|\n\n[f]: i.png");
    to("referencia en el segundo párrafo de una nota y fuera", "> [r]\n>\n> [^1]: n\n>\n>     b [r]\n>\n> [r]: u",
       "> [r](u)\n> \n> [^1]: n\n> \n>     b [r]\n> \n> [r]: u");
    to("referencia en un código que no es de una nota", "[r]\n\n[^1]: n\n\nb\n\n    [r]\n\n[r]: u", "[r](u)\n\n[^1]: n\n\nb\n\n    [r]");
    to("título y raya pegados a una nota", "x[^1]\n\n[^1]: n\n    # T\n    ***", "x[^1]\n\n[^1]: n\n\n    # T\n    ***");
    to("cita de una nota y una fórmula debajo", "x[^1]\n\n[^1]: n\n    > q\n    a $x$ b", "x[^1]\n\n[^1]: n\n\n    > q\n    a $x$ b");
    to("número que no abre una lista en una nota", "x[^1]\n\n[^1]: n\n    2. a", "x[^1]\n\n[^1]: n 2. a");
    same("dos $$ en una frase", "Usa kill $$ para matar el proceso y echo $$ para verlo");
    to("dos $$ en una frase larga",
       "El largo texto de esta línea llega casi a las ochenta columnas, creo que sí, va $$ para matar el proceso $$",
       "El largo texto de esta línea llega casi a las ochenta columnas, creo que sí, va\n$$ para matar el proceso $$");
    to("fórmula pegada a unos $$", "$x$$/\n-$$y$$", "$x$\\$/ -$$y$$");
    // Lo que va pegado, sin una línea en blanco.
    to("tabla sin barras a los lados en un elemento numerado",
       "1.  a\n\n    x | y\n    --|--\n    1 | 2\n    3 | 4",
       "1.  a\n\n    |x|y|\n    |---|---|\n    |1|2|\n    |3|4|");
    to("tabla sin barras a los lados en una sublista",
       "- a\n  - b\n\n    x | y\n    --|--\n    1 | 2\n    3 | 4\n    5 | 6\n\n    fin\n- c",
       "- a\n  - b\n\n    |x|y|\n    |---|---|\n    |1|2|\n    |3|4|\n    |5|6|\n\n    fin\n\n- c");
    to("tabla sin barras a los lados y texto detrás",
       "1. Opciones:\n\n   Nombre | Precio\n   ---|---\n   Pan | 2\n\n   Nota al final.\n2. Otra",
       "1.  Opciones:\n\n    |Nombre|Precio|\n    |---|---|\n    |Pan   |2     |\n\n    Nota al final.\n\n2.  Otra");
    to("tabla sin barras a los lados pegada a su elemento",
       "- a\n  x | y\n  --|--\n  1 | 2\n- b",
       "- a\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n- b");
    to("tabla sin barras a los lados, sola y con alineación",
       "10. a\n\n    x | y\n    :-:|--\n11. b",
       "10. a\n\n    |x |y|\n    |:-:|---|\n\n11. b");
    to("tabla sin barras a los lados en una lista citada",
       "> 1.  a\n>\n>     x | y\n>     --|--\n>     1 | 2",
       "> 1.  a\n>\n>     |x|y|\n>     |---|---|\n>     |1|2|");
    to("valla pegada a una tabla",
       "| Orden | Uso |\n|---|---|\n| `a` | uno |\n```sh\nnpm i\n\nnpm start\n```\n\n## Licencia\n\nMIT",
       "\n|Orden|Uso|\n|---|---|\n|`a`    |uno|\n\n```sh\nnpm i\n\nnpm start\n```\n## Licencia\n\nMIT");
    to("valla de tildes pegada a una tabla",
       "|a|b|\n|-|-|\n|1|2|\n~~~\ndef f(x):\n\nf(1)\n~~~",
       "\n|a|b|\n|---|---|\n|1|2|\n\n~~~\ndef f(x):\n\nf(1)\n~~~");
    to("valla pegada a una tabla citada",
       "> |a|b|\n> |-|-|\n> |1|2|\n> ```\n> x\n>\n> y\n> ```\n\nfin",
       "\n> |a|b|\n> |---|---|\n> |1|2|\n>\n> ```\n> x\n> \n> y\n> ```\nfin");
    to("valla pegada a una tabla citada en una lista",
       "- > |a|b|\n  > |-|-|\n  > |1|2|\n  > ```\n  > x\n  >\n  > y\n  > ```\n- z",
       "- > |a|b|\n  > |---|---|\n  > |1|2|\n  >\n  > ```\n  > x\n  >\n  > y\n  > ```\n- z");
    to("valla pegada a las rayas de una tabla",
       "|a|b|\n|-|-|\n```\nx\n\ny\n```",
       "\n|a|b|\n|---|---|\n\n```\nx\n\ny\n```");
    to("valla fuera de la cita de la tabla",
       "> |a|b|\n> |-|-|\n> |1|2|\n```\nx\n\ny\n```",
       "\n> |a|b|\n> |---|---|\n> |1|2|\n\n```\nx\n\ny\n```");
    to("raya pegada a una tabla citada",
       "> | a | b |\n> |---|---|\n> | 1 | 2 |\n> ---",
       "\n> |a|b|\n> |---|---|\n> |1|2|\n>\n> - - -");
    to("raya pegada a una tabla en una lista",
       "- a\n\n  | a | b |\n  |---|---|\n  | 1 | 2 |\n  ---\n- b",
       "- a\n\n  |a|b|\n  |---|---|\n  |1|2|\n\n  - - -\n\n- b");
    to("raya pegada a una tabla en un aviso",
       "> [!NOTE]\n> | a | b |\n> |---|---|\n> | 1 | 2 |\n> ---\n> más",
       "> [!NOTE]\n> |a|b|\n> |---|---|\n> |1|2|\n>\n> - - -\n> \n> más");
    to("raya pegada a una tabla sin filas",
       "> | a | b |\n> |---|---|\n> ---",
       "\n> |a|b|\n> |---|---|\n>\n> - - -");
    to("signos de igual pegados a una tabla citada",
       "> | a | b |\n> |---|---|\n> | 1 | 2 |\n> ===",
       "\n> |a  |b|\n> |---|---|\n> |1  |2|\n> |===| |");
    to("texto tras la raya pegada a una tabla",
       "> | a | b |\n> |---|---|\n> | 1 | 2 |\n> ---\n> x\n> ---",
       "\n> |a|b|\n> |---|---|\n> |1|2|\n>\n> - - -\n> \n> ## x");
    to("raya pegada a unas notas",
       "Texto[^1] y[^2].\n\n[^1]: Uno\n[^2]: Dos\n---\n\nFin",
       "Texto[^1] y[^2].\n\n[^1]: Uno\n\n[^2]: Dos\n\n- - -\nFin");
    to("raya pegada a una nota en una lista",
       "- T[^1]\n\n  [^1]: Uno\n  ---\n- b",
       "- T[^1]\n\n  [^1]: Uno\n\n  - - -\n\n- b");
    to("raya pegada a una nota en una lista numerada",
       "1.  a\n\n    [^1]: Uno\n    ---\n2.  b",
       "1.  a\n\n    [^1]: Uno\n\n    - - -\n\n2.  b");
    to("raya pegada a una nota citada",
       "> T[^1]\n>\n> [^1]: Uno\n> ---\n> x",
       "> T[^1]\n> \n> [^1]: Uno\n> \n> - - -\n> \n> x");
    to("raya pegada a una nota de dos líneas",
       "T[^1]\n\n[^1]: Uno\nsigue\n---\nFin",
       "T[^1]\n\n[^1]: Uno sigue\n\n- - -\nFin");
    to("raya pegada a una nota tras una tabla",
       "- a\n  - uno\n\n    | a | b |\n    |---|---|\n    | 1 | 2 |\n  [^1]: nota\n  ---\n- b",
       "- a\n  - uno\n\n    |a|b|\n    |---|---|\n    |1|2|\n\n  [^1]: nota\n\n  - - -\n\n- b");
    to("aviso que empieza por un número que no es el 1",
       "> [!NOTE]\n> 2. Haz esto\n> 3. Y esto",
       "> [!NOTE]\n> \n> 2.  Haz esto\n> 3.  Y esto\n> ");
    to("aviso que empieza por código sangrado",
       "> [!NOTE]\n>     npm i",
       "> [!NOTE]\n> \n> ```\n> npm i\n> ```");
    to("aviso que empieza por una definición",
       "> [!TIP]\n> [a]: http://x.es\n> Texto [a]",
       "> [!TIP]\n> Texto [a](http://x.es)");
    to("aviso que empieza por una raya",
       "> [!NOTE]\n> ---",
       "> [!NOTE]\n> \n> - - -");
    to("aviso que empieza por una viñeta vacía",
       "> [!NOTE]\n> -\n> - a",
       "> [!NOTE]\n> \n> -\n> - a\n> ");
    to("aviso en una lista que empieza por un número",
       "- > [!NOTE]\n  > 2. Haz esto\n  > 3. Y esto\n- b",
       "- > [!NOTE]\n  >\n  > 2.  Haz esto\n  > 3.  Y esto\n\n- b");
    to("aviso que empieza por <br> y una lista con código",
       "> [!NOTE]\n> <br>\n> - uno\n>\n>   ```\n>   c\n>   ```\n> - dos\n\nfin",
       "> [!NOTE]\n> <br>\n> \n> - uno\n> \n>   ```\n>   c\n>   ```\n> - dos\n> \nfin");
    to("aviso que empieza por <br> y una lista con una tabla",
       "> [!NOTE]\n> <br>\n> Texto\n> - uno\n>\n>   |a|b|\n>   |-|-|\n>   |1|2|\n> - dos\n\nfin",
       "> [!NOTE]\n> <br> Texto\n> \n> - uno\n>\n>   |a|b|\n>   |---|---|\n>   |1|2|\n>\n> - dos\n> \nfin");
    same("marcador de aviso dentro de un comentario", "<!--\n> [!NOTE]\n> 2. a\n-->");
    to("correo en negrita al final de una cursiva de guiones",
       "_Escribe a __ana@b.es___",
       "_Escribe a **[ana@b.es](mailto:ana@b.es)**_");
    to("correo en negrita dentro de una cursiva de guiones",
       "- [x] _a __b@c.es__ d_",
       "- [x] _a **[b@c.es](mailto:b@c.es)** d_");
    to("correo pegado a un enlace en una cursiva",
       "_a@b.es[x](y) c_",
       "_[a@b.es](mailto:a@b.es)[x](y) c_");
    to("barra al final de una fila sin barras",
       "| a | b |\n|---|---|\n| 1 | 2 |\nC:\\",
       "\n|a  |b|\n|---|---|\n|1  |2|\n|C:\\\\ | |");
    to("barra al final de una fila corta",
       "| a | b |\n|---|---|\n| C:\\",
       "\n|a  |b|\n|---|---|\n|C:\\\\ | |");
    to("barra al final de una fila citada",
       "> | a | b |\n> |---|---|\n> Texto\\",
       "\n> |a     |b|\n> |---|---|\n> |Texto\\\\ | |");
    to("nota de dos párrafos en un elemento que empieza por otra lista",
       "1. - uno\n   - dos\n\n   [^1]: nota\n\n       sigue\n2. fin",
       "1.\n    - uno\n    - dos\n\n    [^1]: nota\n\n       sigue\n\n2.  fin");
    to("nota de dos párrafos en un elemento que empieza por una raya",
       "1. ---\n   1. uno\n\n   [^1]: nota\n\n       sigue",
       "1.  ___\n    1.  uno\n\n    [^1]: nota\n\n        sigue");
    to("nota de dos párrafos en un elemento anidado vacío",
       "1. 1. - x\n\n      [^1]: nota\n\n          sigue",
       "1.\n    1.\n        - x\n\n        [^1]: nota\n\n           sigue");
    to("nota de dos párrafos tras una tabla, en un elemento que empieza por otra lista",
       "1. - x\n\n   | a | b |\n   |---|---|\n   | 1 | 2 |\n\n   [^1]: nota\n\n       sigue",
       "1.\n    - x\n\n    |a|b|\n    |---|---|\n    |1|2|\n\n    [^1]: nota\n\n       sigue");
    same("negrita de un enlace que es un superíndice", "a**^[b](c)^**");
    same("cursiva de guiones pegada a un enlace", "_Ver_[guía](a.md)");
    same("enlace pegado a una cursiva de guiones", "[guía](a.md)_n_ x");
    same("enlace entre dos cursivas de guiones", "_a_[b](c)_d_");
    to("referencia pegada a una cursiva de guiones",
       "_s_[1]\n\n[1]: t",
       "_s_[1](t)");
    same("marcador de aviso en un código citado", "> Así:\n> \n> ```\n> a\n> [!NOTE]\n> x\n> ```\nfin");
    same("marcador de aviso en el código de un aviso", "> [!TIP]\n> ```\n> [!NOTE]\n> x\n> ```\n> fin");
    same("marcador de aviso escapado en un código citado", "> ```\n> \\[!NOTE]\n> x\n> ```\nfin");
    same("marcador de aviso escapado y citado en un código", "```\n> \\[!NOTE]\n> x\n```");
    to("marcador de aviso en un código sangrado de una cita",
       "> t\n>\n>     a\n>     [!NOTE]\n>     \\[!TIP]",
       "> t\n> \n> ```\n> a\n> [!NOTE]\n> \\[!TIP]\n> ```");
    // Como lo lee GitHub: la línea sin `>` sigue al párrafo del marcador.
    to("aviso cuyo texto va sin su >",
       "> [!WARNING]\nNo borres\nla carpeta.\n\nfin",
       "> [!WARNING]\n> No borres la carpeta.\n\nfin");
    to("aviso en una lista cuyo texto va sin su >",
       "- > [!WARNING]\n  No borres.\n- > [!TIP]\nSí.\n\nfin",
       "- > [!WARNING]\n  > No borres.\n\n- > [!TIP]\n  > Sí.\n\nfin");
    to("aviso en otra cita cuyo texto lleva una > de menos",
       "> a\n>\n> > [!NOTE]\n> b",
       "> a\n> \n> > [!NOTE]\n> > b");
    to("aviso cuyo texto va sin su > y muy adentro",
       "> [!NOTE]\n     2. a",
       "> [!NOTE]\n> 2\\. a");
    to("lista pegada a un aviso de otra cita, fuera de él",
       "> > [!NOTE]\n> 2. a\n\nfin",
       "> > [!NOTE]\n> \n> 2.  a\n> \nfin");
    to("lista pegada a un aviso, fuera de él",
       "> [!NOTE]\n2. a",
       "> [!NOTE]\n\n2.  a");
    for (const char *text : {"Texto de", "![](i.png)", "**N** x", "$$x$$", "<br>"}) {
        const QByteArray name = QByteArray("pegado a la tabla de una sublista: ") + text;
        to(name.constData(),
           QByteArray("- ini\n  - uno\n\n    |a|b|\n    |-|-|\n    |1|2|\n  ").append(text).append("\n- fin").constData(),
           QByteArray("- ini\n  - uno\n\n    |a|b|\n    |---|---|\n    |1|2|\n\n  ").append(text).append("\n\n- fin").constData());
    }
    to("tabla pegada a la de una sublista",
       "- ini\n  - a|b\n    -|-\n    1|2\n  c|d\n  -|-\n  3|4\n- fin",
       "- ini\n  - |a|b|\n    |---|---|\n    |1|2|\n\n  |c|d|\n  |---|---|\n  |3|4|\n\n- fin");
    to("texto pegado a la tabla de una sublista citada",
       "> - ini\n>   - |a|b|\n>     |-|-|\n>   Texto\n> - fin",
       "> - ini\n>   - |a|b|\n>     |---|---|\n>\n>   Texto\n> \n> - fin\n> ");
    to("rayas de tabla de una cita bajo una línea con barras",
       "a | b\n> ---|---\n> ---\n> x",
       "a | b\n\n> ## ---|---\n> \n> x");
    to("raya en un número vacío pegado a una nota",
       "[^1]:\n1.\n   ---",
       "[^1]:\n\n1.  ___");
    to("raya en un número vacío y sangrado pegado a una nota citada",
       "> [^1]: n\n>   1.\n>      ---",
       "> [^1]: n\n> \n> 1.  ___\n> ");
    to("título bajo una definición, muy sangrado",
       "Ver [r].\n\n[r]: http://x.y\n    # instalar\n    make",
       "Ver [r](http://x.y).\n\n\\# instalar make");
    to("raya bajo una definición, muy sangrada",
       "Ver [r].\n\n[r]: http://x.y\n    ***", "Ver [r](http://x.y).\n\n\\***");
    to("valla bajo una definición, muy sangrada",
       "Ver [r].\n\n[r]: http://x.y\n    ~~~\n    a\n\nFin __n__",
       "Ver [r](http://x.y).\n\n\\~\\~\\~ a\n\nFin **n**");
    to("dirección sin esquema con una llave pegada",
       "{ver www.b.es} fin", "{ver [www.b.es}](http://www.b.es}) fin");
    to("raya en un número pegado a una nota",
       "> [^1]: n\n> 2. a\n>    ---",
       "> [^1]: n\n> \n> 2.  ## a\n> ");
    same("enlace dentro de una cursiva de guiones", "_a [b](c) d_ y _e[f](g)_");

    // Lo que llevan un código, el HTML, las notas de Obsidian y las definiciones sin usar.
    to("un `>` solo en el código de una lista",
       "1. a\n   - b\n\n     ```jsx\n     <Button\n       f={g}\n     >\n       Hola\n     </Button>\n     ```\n\n2. c", "1.  a\n    - b\n\n      ```jsx\n      <Button\n        f={g}\n      >\n        Hola\n      </Button>\n      ```\n\n2.  c");
    same("un `>` en el código de una cita de un elemento", "- a\n\n  > ```\n  > x\n  > >\n  > y\n  > ```");
    to("líneas de `>` en el código, y nada más",
       "- a\n  1. b\n\n     ```\n     >\n     >>\n     ```\n- c", "- a\n  1.  b\n\n      ```\n      >\n      >>\n      ```\n\n- c");
    to("un `>` en un código sangrado de una lista",
       "1. a\n   - b\n\n         x\n         >\n         y", "1.  a\n    - b\n\n      ```\n      x\n      >\n      y\n      ```");
    to("código con tabuladores en una lista",
       "- a\n\n\t\t>>> x = 1\n\t\t>>> print(x)\n\t\t1\n- b", "- a\n\n  ```\n    >>> x = 1\n    >>> print(x)\n    1\n  ```\n- b");
    to("código con tabuladores en una lista numerada",
       "1. a\n\n\t\tnpm i\n\t\tnpm start\n\n2. b", "1.  a\n\n    ```\n     npm i\n     npm start\n    ```\n\n2.  b");
    to("código con tabuladores en un elemento de dentro",
       "- a\n\t- b\n\n\t\t\t> x\n\t\t\ty\n- c", "- a\n  - b\n\n    ```\n      > x\n      y\n    ```\n\n- c");
    to("comentario con tabuladores en una lista",
       "- a\n\n\t<!--\n\toculto\n\t-->\n- b", "- a\n\n  <!--\n  oculto\n  -->\n\n- b");
    to("comentario con una línea menos sangrada",
       "1. a\n\n    <!-- x\n   y -->\n\n2. b", "1.  a\n\n    <!-- x\n    y -->\n\n2.  b");
    to("pre con tabuladores en una lista",
       "1. a\n\n\t<pre>\n\tuno\n\t  dos\n\n\ttres\n\t</pre>\n\n2. b", "1.  a\n\n    <pre>\n    uno\n      dos\n\n    tres\n    </pre>\n\n2.  b");
    to("etiquetas con tabuladores en una lista",
       "- a\n\n\t<p align=\"center\">\n\t  <img src=\"x.png\">\n\t</p>\n- b", "- a\n\n  <p align=\"center\">\n    <img src=\"x.png\">\n  </p>\n\n- b");
    to("etiqueta tras un número que es del párrafo", "a\n3) <b>\nc", "a 3) <b> c");
    to("definición con tabulador en la lista de una cita",
       "> - a\n>\n> \t[zz]: http://x.es\n> - b", "> - a\n> \n>   [zz]: http://x.es\n> \n> - b\n> ");
    same("enlaces de Obsidian", "![[a.png|300]] y [[Nota|otra]] y [[Nota#Sec]]");
    same("enlaces de Obsidian en una tarea", "- [ ] Tarea **[[Nota]]** ![[x]] #tag ^abc");
    to("enlaces de Obsidian en una celda",
       "z\n\n|a|b|\n|---|---|\n|[[N\\|o]]|![[f.png]]|", "z\n\n\n|a      |b         |\n|---|---|\n|[[N\\|o]]|![[f.png]]|");
    same("corchetes dobles escapados", "\\[[x]] y [\\[y]] y \\[\\[z\\]\\] y \\![[v]]");
    same("enlace de Obsidian con una nota al pie", "[[a]][^1] y ![[b]][^1]\n\n[^1]: n");
    same("enlace de Obsidian con algo que no lo hace otro", "[[a]]\\(b) y [[a]](b c) y [[a]][b] y [[a]][]");
    to("corchetes dobles que son un enlace", "[[a]](b) y [[c]][d]\n\n[d]: v", "[\\[a\\]](b) y [\\[c\\]](v)");
    to("corchetes dobles que llevan un enlace", "[[a]] y [[b]]\n\n[a]: http://x.es", "[[a](http://x.es)] y [[b]]");
    to("enlace de Obsidian a final de línea",
       "palabra palabra palabra palabra palabra palabra palabra [[Una nota con un nombre largo]] y más", "palabra palabra palabra palabra palabra palabra palabra\n[[Una nota con un nombre largo]] y más");
    same("aviso de Obsidian", "> [!info]- Plegado\n> ![[foto.png]]");
    to("aviso de Obsidian sin título", "> [!info]\n> Texto\n> mas", "> [!info]\n> Texto mas");
    to("aviso de Obsidian con el texto aparte", "> [!FAQ]+ T\n>\n> x", "> [!FAQ]+ T\n> \n> x");
    same("aviso de GitHub con título", "> [!NOTE] Título\n> a");
    to("aviso de Obsidian muy sangrado", ">   [!info]- T\n>   ![[a]]", "> [!info]- T\n> ![[a]]");
    to("aviso de Obsidian sangrado en una lista", "- a\n  >  [!info] T\n  >  x", "- a\n\n  > [!info] T\n  > x");
    to("aviso de Obsidian escapado", "> \\[!info] T\n> a", "> \\[!info] T a");
    to("aviso que es un enlace", "> [!info]\n> a\n\n[!info]: v", "> [\\!info](v) a");
    same("definición cuyo rótulo está en un HTML", "<p align=\"center\">\n[web][1]\n</p>\n\n[1]: http://x.es");
    same("definición cuyo rótulo está en un comentario",
         "<!-- [1] -->\n\na <!-- [2] --> b\n\n[1]: http://x.es\n[2]: http://y.es");
    same("definición cuyo rótulo es una casilla", "- [x] hecho\n\n[x]: http://y.es");
    same("definición cuyo rótulo está en una fórmula",
         "$a[1]$ y\n\n$$\nb[2]\n$$\n\n[1]: http://x.es\n[2]: http://y.es");
    to("definición cuyo rótulo está en un HTML y en un enlace",
       "<div>\n[1]\n</div>\n\n[1]\n\n[1]: http://x.es", "<div>\n[1]\n</div>\n\n[1](http://x.es)");
    same("definición repetida", "<s>\n[1]\n\n[1]:\"\n[1]: h");
    to("definición junto a otro rótulo que no existe", "[1][zz]\n\n[1]: h", "\\[1][zz]\n\n[1]: h");
    to("U+2029 al final de una línea", "- uno\u2029\n- dos", "- uno\n- dos");
    to("U+2029 en medio de un párrafo", "- a\u2029b\n- c", "- a  \n  b\n- c");
    to("U+2029 al final de un título", "# a\u2029\n\nb", "# a\n\nb");
    to("U+2029 en el código", "```\na\u2029\nb\n```", "```\na\nb\n```");
    to("U+2029 tras un guion que es texto", "uno\n-\u2029", "uno \\-");
    to("U+2029 tras unas rayas", "---\u2029\n\n> a\n> ===\u2029", "\\---\n\n> a \\===");
    to("U+2029 tras lo que serían las rayas de una tabla", "a\n|-|\u2029", "a \\|-|");
    to("U+2029 solo en su línea", "a\n\u2029\nb", "a b");
    to("U+2029 al principio de una cita", "> \u2029\na", "> a");
    to("U+2029 en una viñeta vacía tras un párrafo", "a\n- \u2029\n- b", "a\n\n-\n- b");
    to("U+2029 tras una valla que es del código", "```\n```\u2029\nx\n```", "````\n```\n\nx\n````");
    to("U+2029 tras una barra", "a\\\u2029\nb", "a\\\\ b");
    to("viñeta que sigue al párrafo, con un salto", "5.   e\n    -  \n|", "5.  e -  \n    \\|");
    to("título que sigue al párrafo, con un salto", "5.   e\n    # T  \n   y", "5.  e # T  \n    y");
    same("código en blanco delante de un salto", "a ` `  \nb");
    to("casilla sola en su línea tras una línea en blanco", "- a\n\n- [x]\n  **b** c\n\n- d", "- a\n\n- [x] **b** c\n\n- d");
    to("casilla sola en su línea tras una cita", "- a\n  > b\n- [ ]\n  c", "- a\n\n  > b\n\n- [ ] c");
    same("casilla sola y vacía tras una línea en blanco", "- a\n\n- [ ] \n\n- d");
}

void TestRealDocuments::saves()
{
    QFETCH(QString, in);
    QFETCH(QString, out);
    const auto trimmed = [](QString md) {
        while (md.endsWith(QLatin1Char('\n')))
            md.chop(1);
        return md;
    };
    const QString first = save(in);
    QCOMPARE(trimmed(first), out);
    QCOMPARE(save(first), first);
}

void TestRealDocuments::blockIsOneParagraph()
{
    QTextDocument doc;
    load(doc, QStringLiteral("a\n\n<pre>\n  b\n\nc\n</pre>\n\nd"));
    const QTextBlock html = doc.firstBlock().next();
    QVERIFY(html.blockFormat().boolProperty(mdhtml::BlockProperty));
    QCOMPARE(html.text().split(QChar::LineSeparator).size(), 5);
    QCOMPARE(html.next().text(), QStringLiteral("d"));
}

// El lector de Qt toma a veces una posición del texto por un bloque, y daba la lista por acabada. Depende
// de dónde caiga cada línea, módulo 256.
void TestRealDocuments::sameAtAnyPosition_data()
{
    QTest::addColumn<QString>("md");
    const auto add = [](const char *name, const char *md) { QTest::newRow(name) << QString::fromUtf8(md); };
    add("párrafo tras una valla", "1. a\n2. b:\n\n   ```\n   c\n   ```\n\n   d\n\n3. e");
    add("sin línea en blanco", "1.  a\n\n    ```\n    c\n    ```\n    d\n2.  e");
    add("sublista tras una valla", "- a\n\n  ```\n  c\n  ```\n\n  - d\n- e");
    add("valla tras otra", "- a\n\n  ```\n  c\n  ```\n\n  ```\n  d\n  ```\n- e");
    add("en una cita", "> - a\n>\n>   ```\n>   c\n>   ```\n>\n>   d\n> - e");
    add("en una lista citada de una lista", "- a\n\n  > - b\n  >\n  >   ```\n  >   c\n  >   ```\n  >\n  >   d\n  > - e");
    add("dos listas separadas por una cita vacía", "1. a\n\n>\n\n1. b\n\n   c\n2. d");
    add("dos listas separadas por una definición", "1. a [r]\n\n[r]: u\n\n1. b\n\n   c\n2. d");
    add("blancos con sangría", "1.  a\n\n    \n\n    d\n\n2.  e");
    add("tarea tras la cita vacía que separa dos listas", "1. [x] a\n\n   > q\n\n>\n\n1. [ ] b\n2. [x] c");
    add("blancos con sangría en una sublista", "- a\n  - b\n\n    \n  \n    d\n- e");
    add("cita tras HTML", "1. <img src=\"a.png\">\n\n   > c\n2. d");
    add("valla pegada a una tabla", "- a\n\n  | x | y |\n  |---|---|\n  | 1 | 2 |\n  ```\n  c\n  ```\n\n  d\n- e");
    add("tabla sin barras a los lados", "1.  a\n\n    x | y\n    --|--\n    1 | 2\n\n    d\n2.  e");
    add("texto pegado a la tabla de una sublista", "- a\n  - | x | y |\n    |---|---|\n    | 1 | 2 |\n  b\n\n  c\n- e");
    add("aviso cuyo texto va sin su >", "- > [!NOTE]\n  a\n\n  b\n- d");
    add("raya pegada a una nota", "1. a\n\n   [^1]: b\n   ---\n   c\n2. d");
    add("aviso que empieza por un número", "- > [!NOTE]\n  > 2. a\n  >\n  >    b\n  > 3. c\n- d");
    add("cita tras HTML, en otra cita", "> - a\n>\n>   <br>\n>\n>   > c\n> - d");
    add("código con `>` en una sublista", "1.  a\n    - b\n\n      ```\n      x\n      >\n      y\n      ```\n\n      d\n\n2.  e");
    add("código con tabuladores", "- a\n\n\t\t> x\n\t\ty\n- b\n\n  d\n- e");
    add("HTML con tabuladores", "1. a\n\n\t<!--\n\tx\n\n\ty\n\t-->\n\n\tb\n2. d");
    add("aviso de Obsidian en un elemento", "- > [!info]- T\n  > [[a]]\n  >\n  > b\n- d");
}

void TestRealDocuments::sameAtAnyPosition()
{
    QFETCH(QString, md);
    const QString expected = save(QStringLiteral("z\n\n") + md).mid(1);
    for (int i = 2; i <= 257; ++i) {
        const QString fill(i, QLatin1Char('z'));
        QCOMPARE(save(fill + QStringLiteral("\n\n") + md).section(QLatin1Char('z'), -1), expected);
    }
}

// Si se le quita el principio, es texto, y se guarda como cualquier otro.
void TestRealDocuments::editedBlockIsNoLongerHtml()
{
    QTextDocument doc;
    load(doc, QStringLiteral("<p>\n*b*\n</p>"));
    QTextCursor c(&doc);
    c.insertText(QStringLiteral("x"));
    const QString md = mdtable::documentMarkdown(&doc);
    QVERIFY2(md.contains(QStringLiteral("\\*b\\*")), qPrintable(md));
}

void TestRealDocuments::typedTagIsHtml()
{
    QTextDocument doc;
    QTextCursor(&doc).insertText(QStringLiteral("a <img src=\"b_c_d.png?x=1&y=2\"> *c*"));
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(),
             QStringLiteral("a <img src=\"b_c_d.png?x=1&y=2\"> \\*c\\*"));
}

void TestRealDocuments::infoGoesWithItsLanguage()
{
    QTextDocument doc;
    load(doc, QStringLiteral("```python title=\"a\"\nb\n```"));
    QTextBlock b = doc.firstBlock();
    QCOMPARE(b.blockFormat().stringProperty(QTextFormat::BlockCodeLanguage),
             QStringLiteral("python"));
    QTextBlockFormat change;
    change.setProperty(QTextFormat::BlockCodeLanguage, QStringLiteral("java"));
    QTextCursor(b).mergeBlockFormat(change);
    QCOMPARE(mdtable::documentMarkdown(&doc).trimmed(), QStringLiteral("```java\nb\n```"));
}

void TestRealDocuments::linkedImageKeepsItsLink()
{
    QTextDocument doc;
    load(doc, QStringLiteral("[![T](a.svg)](https://x.y)"));
    const QTextCharFormat format = doc.firstBlock().begin().fragment().charFormat();
    QVERIFY(format.isImageFormat());
    QVERIFY(format.isAnchor());
    QCOMPARE(format.anchorHref(), QStringLiteral("https://x.y"));
}

// Lo que se escribe en el editor es texto, también después de guardarlo y abrirlo.
void TestRealDocuments::typedText_data()
{
    QTest::addColumn<QString>("text");  // los párrafos, separados por |
    QTest::addColumn<QString>("out");
    QTest::newRow("una fórmula como texto") << "$\\frac{1}{2}$" << "\\$\\\\frac{1}{2}$";
    QTest::newRow("dos fórmulas como texto") << "$x_1$ y $x_2$" << "\\$x_1$ y \\$x_2$";
    QTest::newRow("precios") << "Vale $5 y luego 6$ fin" << "Vale \\$5 y luego 6$ fin";
    QTest::newRow("variables") << "$HOME y $PATH$" << "\\$HOME y \\$PATH$";
    QTest::newRow("precios que no se emparejan") << "cuesta $5 y $6" << "cuesta $5 y $6";
    QTest::newRow("fórmula de bloque en una línea") << "$$x^2$$" << "\\$\\$x^2$$";
    QTest::newRow("fórmula de bloque en tres párrafos") << "$$|\\frac|$$" << "\\$$\n\n\\\\frac\n\n$$";
    QTest::newRow("un tabulador delante") << "Uno|	Hola 2*3*4" << "Uno\n\nHola 2\\*3\\*4";
    QTest::newRow("cuatro espacios delante") << "    hola *x*" << "hola \\*x\\*";
    QTest::newRow("un enlace de Obsidian") << "[[a]] y ![[b]]" << "[[a]] y ![[b]]";
    QTest::newRow("una etiqueta") << "#idea y [b]|# título" << "#idea y [b]\n\n\\# título";
    QTest::newRow("una casilla escrita") << "[x] a|[ver] (b c)" << "\\[x] a\n\n[ver] (b c)";
    QTest::newRow("un enlace de Obsidian con guiones") << "[[__init__]] y __a__" << "[[__init__]] y \\_\\_a\\_\\_";
    QTest::newRow("un enlace de Obsidian y unos corchetes") << "[[__a__]][b] y [[__a__]](b c)" << "[[__a__]][b] y [[__a__]](b c)";
    QTest::newRow("corchetes que serían un enlace") << "[[a]](b)" << "\\[[a]](b)";
}

void TestRealDocuments::typedText()
{
    QFETCH(QString, text);
    QFETCH(QString, out);
    QTextDocument typed;
    QTextCursor c(&typed);
    const QStringList paragraphs = text.split(QLatin1Char('|'));
    for (const QString &paragraph : paragraphs) {
        if (!c.atStart())
            c.insertBlock();
        c.insertText(paragraph);
    }
    const QString saved = mdtable::documentMarkdown(&typed);
    QCOMPARE(saved.trimmed(), out);
    QTextDocument doc;
    load(doc, saved);
    QTextBlock b = doc.begin();
    for (const QString &paragraph : paragraphs) {
        QCOMPARE(b.text(), paragraph.trimmed());
        b = b.next();
    }
    QCOMPARE(mdtable::documentMarkdown(&doc), saved);
}

void TestRealDocuments::typedBreaks_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("list");
    QTest::addColumn<QString>("out");
    QTest::newRow("uno") << "a|b" << false << "a  \nb";
    QTest::newRow("en una lista") << "a|b" << true << "- a  \n  b";
    QTest::newRow("con espacios al lado") << "a | b" << false << "a  \nb";
    QTest::newRow("dos seguidos") << "a||b" << false << "a\n\nb";
    QTest::newRow("dos seguidos en una lista") << "a||b" << true << "- a  \n  b";
    QTest::newRow("en los extremos") << "|a|" << false << "a";
    QTest::newRow("delante de un guion") << "a|- b" << false << "a  \n\\- b";
    QTest::newRow("delante de una raya") << "a|---" << false << "a  \n\\---";
}

// El título de un aviso acaba con su línea, pero solo mientras es un aviso: en una lista o fuera de la cita, un
// salto de línea sería un espacio al reabrir.
void TestRealDocuments::titleThatIsNoLongerOne_data()
{
    QTest::addColumn<bool>("list");
    QTest::addColumn<QString>("out");
    QTest::newRow("en una lista") << true << "> - [!info]- T  \n>   texto\n>";
    QTest::newRow("fuera de la cita") << false << "\\[!info]- T  \ntexto";
}

void TestRealDocuments::titleThatIsNoLongerOne()
{
    QFETCH(bool, list);
    QFETCH(QString, out);
    QTextDocument doc;
    load(doc, QStringLiteral("> [!info]- T\n> texto"));
    QTextCursor c(&doc);
    if (list)
        c.createList(QTextListFormat::ListDisc);
    else
        c.setBlockFormat(QTextBlockFormat());
    const QString md = mdtable::documentMarkdown(&doc);
    QCOMPARE(md.trimmed(), out);
    QCOMPARE(save(md), md);
}

// Los que se ponen con Mayús+Intro.
void TestRealDocuments::typedBreaks()
{
    QFETCH(QString, text);
    QFETCH(bool, list);
    QFETCH(QString, out);
    QTextDocument doc;
    QTextCursor c(&doc);
    if (list)
        c.createList(QTextListFormat::ListDisc);
    c.insertText(text.replace(QLatin1Char('|'), QChar::LineSeparator));
    const QString md = mdtable::documentMarkdown(&doc);
    QCOMPARE(md.trimmed(), out);
    QCOMPARE(save(md), md);
}

void TestRealDocuments::nothingOfOursReachesTheText()
{
    const QStringList texts = {
        QStringLiteral("- a\n\n- [X](b) _c [d](e)_\n\n- [![](f)](g) [_h_ i](j)"),
        QStringLiteral("|**a**|b|\n|---|---|\n|<b c=\"&\">|&lt;d&gt;|"),
        QStringLiteral("```a b\n\tc\n```\n\n<p>\nd & e\n</p>"),
        QStringLiteral("- a  \n  b\\\n  c  \n\n# d  \ne\\\n"),
        QStringLiteral("- a\n\n- `b`\n\n- $c$\n\n- # d"),
    };
    for (const QString &md : texts) {
        QTextDocument doc;
        load(doc, md);
        const QString text = doc.toPlainText();
        for (const QChar c : text)
            QVERIFY2(!(c.unicode() >= 0xFDD0 && c.unicode() <= 0xFDEF) && c.unicode() != 0xFFFF
                         && !(c.unicode() >= 0x100 && c.unicode() < 0x180),
                     qPrintable(text));
    }
}

// Partido en dos párrafos (al pegar), sigue siendo un bloque que solo se cierra en el segundo.
// Una de nuestras marcas en el propio archivo, también la última del párrafo: abrirlo no acababa nunca.
void TestRealDocuments::loneMarkInTheFile_data()
{
    QTest::addColumn<QString>("md");
    for (ushort c = 0xFDD2; c <= 0xFDEF; ++c)
        for (const char *md : {"%1\n", "- a\n- %1\n", "> %1\n", "# a%1%1\n"})
            QTest::newRow(qPrintable(QString::number(c, 16) + QLatin1Char(' ') + QLatin1String(md).trimmed()))
                << QString::fromLatin1(md).replace(QLatin1String("%1"), QChar(c));
}

void TestRealDocuments::loneMarkInTheFile()
{
    QFETCH(QString, md);
    save(md);  // basta con que termine
}

void TestRealDocuments::splitHtmlBlockIsStillHtml()
{
    QTextDocument doc;
    load(doc, QStringLiteral("<pre>\na *b* c\nd *e* f\n</pre>\n\nfin"));
    QTextCursor c = doc.find(QStringLiteral("d *e*"));
    c.setPosition(c.selectionStart());
    c.insertBlock();
    const QString md = mdtable::documentMarkdown(&doc);
    QVERIFY2(!md.contains(QLatin1Char('\\')), qPrintable(md));
    QCOMPARE(save(md), md);
}

void TestRealDocuments::timeGrowsWithTheSize_data()
{
    QTest::addColumn<QString>("in");
    QTest::newRow("corchetes detrás de una tabla con dos enlaces")
        << QStringLiteral("| [a](b) | [c](d) |\n|---|---|\n\n")
               + QStringLiteral("- [ ] tarea pendiente de revisar\n").repeated(1500);
    QTest::newRow("corchetes en una fila")
        << QStringLiteral("| ") + QStringLiteral("[a ").repeated(4000) + QStringLiteral("| [c](d) |\n|---|---|\n");
    QTest::newRow("dirección a medias delante de un bloque de código")
        << QStringLiteral("a <b:c\n\n```\n") + QString(300000, QLatin1Char('x')) + QStringLiteral("\n```\n");
    QTest::newRow("valla y párrafo en cada elemento")
        << QStringLiteral("- a\n\n  ```\n  c\n  ```\n\n  b\n\n").repeated(2000);
    QTest::newRow("direcciones a medias en un párrafo")
        << QStringLiteral("<a id=\"x\"></a>a <a id=\"y\"></a>b [c](#x)\n").repeated(6000);
    QTest::newRow("precios en un párrafo de muchas líneas")
        << QStringLiteral("cuesta $5 y luego\nmás ").repeated(20000);
    QTest::newRow("dólares sin cerrar en un párrafo de muchas líneas")
        << QStringLiteral("$a ").repeated(5000) + QStringLiteral("palabra suelta\n").repeated(20000);
    QTest::newRow("notas con listas")
        << QStringLiteral("x[^1]\n\n[^1]: nota\n    - a\n    - b\nc\n\n").repeated(4000);
    QTest::newRow("enlaces de Obsidian en un párrafo")
        << QStringLiteral("[[__a__]] y [b](c) y [[n#^d]]\n").repeated(6000);
    QTest::newRow("rayas con varios espacios")
        << QStringLiteral("-   -   -   -   -   -   -   -   -   -   -   -   -\n\n").repeated(200);
}

// Con una expresión regular que busque hacia delante sin tope, uno de estos tarda minutos.
void TestRealDocuments::timeGrowsWithTheSize()
{
    QFETCH(QString, in);
    QElapsedTimer t;
    t.start();
    mdrender::protect(in);
    QVERIFY2(t.elapsed() < 5000, qPrintable(QString::number(t.elapsed())));
}

// Unos `$$` tecleados encima de una fórmula: se escapan de uno en uno, y cada vez no se puede volver a
// analizar el documento entero. Con más de cincuenta, los que quedan van a la vez.
void TestRealDocuments::manyTypedDollars()
{
    const auto measure = [](int count) {
        QTextDocument doc;
        load(doc, QStringLiteral("x\n\n").repeated(count)
                      + QStringLiteral("Una frase de un documento largo, con `código` y *énfasis*.\n\n").repeated(2500)
                      + QStringLiteral("$$E = mc^2$$\n"));
        for (QTextBlock b = doc.begin(); b.blockNumber() < count; b = b.next()) {
            QTextCursor c(b);
            c.movePosition(QTextCursor::EndOfBlock);
            c.insertText(QStringLiteral(" cuesta $5 y $$"));
        }
        qint64 best = std::numeric_limits<qint64>::max();
        QString saved;
        for (int i = 0; i < 2; ++i) {
            QElapsedTimer t;
            t.start();
            saved = mdtable::documentMarkdown(&doc);
            best = qMin(best, t.elapsed());
        }
        QTextDocument again;
        load(again, saved);
        return qMakePair(best, again.toPlainText() == doc.toPlainText());
    };
    const auto one = measure(1);
    for (const int count : {45, 120}) {
        const auto many = measure(count);
        QVERIFY(many.second);
        QVERIFY2(many.first < 2 * one.first + 200,
                 qPrintable(QStringLiteral("%1 y %2 ms").arg(one.first).arg(many.first)));
    }
}

// Un párrafo el cuádruple de largo no puede tardar mucho más de cuatro veces más, ni al abrir ni al guardar.
void TestRealDocuments::longParagraphs_data()
{
    QTest::addColumn<QString>("line");
    const auto add = [](const char *name, const char *line) { QTest::newRow(name) << QString::fromUtf8(line); };
    add("énfasis", "una **línea** de *texto* con ~~algo~~ de <b>énfasis</b> y más\n");
    add("super/subíndices", "H~2~O y x^2^ con otra cosa y más texto de relleno\n");
    add("enlaces", "una [línea](u) de [texto](v) con http://e.com/a y más\n");
    add("enlaces pegados y con énfasis", "[__a__](u)[b](u)[*c*](v) [](w) más\n");
    add("imágenes", "una ![a](u.png) y [![b](v.png)](w) más\n");
    add("código y fórmulas", "una `línea` de `texto` con $x^2$ y más\n");
    add("etiquetas y anclas", "una <b>x</b> <br> <a id=\"x\"></a> y &nbsp;más\n");
    add("enlaces sin cerrar y saltos", "[a](b \\\n");
    add("fórmulas pegadas a unos $$", "x$x$$/\n");
    add("acentos graves sueltos y saltos", "` \\\n");
    add("código y saltos", "`a` \\\n");
    add("precios", "cuesta $5 y 10$ y $$ más\n");
}

void TestRealDocuments::longParagraphs()
{
    QFETCH(QString, line);
    const auto measure = [&line](int count) {
        qint64 best = std::numeric_limits<qint64>::max();
        for (int i = 0; i < 2; ++i) {
            QElapsedTimer t;
            t.start();
            save(line.repeated(count));
            best = qMin(best, t.elapsed());
        }
        return best;
    };
    const qint64 small = measure(1000);
    const qint64 large = measure(4000);
    // Si fuera cuadrático, sería 16 veces más.
    QVERIFY2(large < 8 * small + 200, qPrintable(QStringLiteral("%1 y %2 ms").arg(small).arg(large)));
}

// Preguntar por cada celda algo que recorre la tabla entera bloqueaba el editor con unas cientos de filas.
void TestRealDocuments::longTables()
{
    for (const char *prefix : {"", "> ", "  "}) {
        const QString in = QString::fromLatin1(prefix);
        const auto measure = [&in](int count) {
            const QString table = (in + QStringLiteral("| a | b | c | d | e | f |\n") + in
                                   + QStringLiteral("|---|:-:|--:|---|---|---|\n")
                                   + (in + QStringLiteral("| uno | `dos` | 3 | **x** | y | z |\n")).repeated(count));
            qint64 best = std::numeric_limits<qint64>::max();
            for (int i = 0; i < 2; ++i) {
                QElapsedTimer t;
                t.start();
                save((in == QLatin1String("  ") ? QStringLiteral("- a\n\n") : QString()) + table);
                QTextDocument doc;
                QTextCursor cursor(&doc);
                mdclip::insert(cursor, mdclip::fromMarkdown(table));
                best = qMin(best, t.elapsed());
            }
            return best;
        };
        const qint64 small = measure(100);
        const qint64 large = measure(400);
        QVERIFY2(large < 8 * small + 200, qPrintable(QStringLiteral("%1 y %2 ms").arg(small).arg(large)));
    }
}

QTEST_MAIN(TestRealDocuments)
#include "tst_realdocuments.moc"
