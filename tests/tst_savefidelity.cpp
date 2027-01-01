#include <QtTest>

#include <QDir>
#include <QFile>
#include <QRandomGenerator>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextList>
#include <QTextTable>

#include "blockconstructs.h"
#include "codeblock.h"
#include "markdownrender.h"
#include "mathblocks.h"
#include "tableedit.h"

// Lo que se guarda, al volver a abrirlo, tiene que ser el mismo documento. El lector y el
// escritor de Markdown de Qt fallan sobre todo en las juntas —una tabla detrás de un bloque de
// código, un código detrás de una lista—, así que aquí se prueba cada tipo de bloque detrás de
// cada otro, y se compara la ESTRUCTURA de antes y de después, no el texto: que el texto deje
// de cambiar no dice nada si ya se ha perdido la tabla.
class TestSaveFidelity : public QObject
{
    Q_OBJECT

private slots:
    void everyPairOfBlocks();
    void arrangements_data();
    void arrangements();
    void exactText_data();
    void exactText();
    void changedText();
    void blankLinesInAListItem_data();
    void blankLinesInAListItem();
    void indentedCodeInsideOtherBlocks_data();
    void indentedCodeInsideOtherBlocks();
    void bodyStartingWithARuleIsNotMetadata();
    void insertedTableAfterCode();
    void severalParagraphsInACell();
    void severalParagraphsNextToANestedTable();
    void pastedTables_data();
    void pastedTables();
    void shortLinesWithHardBreaks();
    void loneSignsBetweenHardBreaks();
    void emptyItemsAndUnderlines();
    void signsThatStayInTheParagraph();
    void quotedTableWithSpacesInTheHeader();
    void codeToggledNextToCode();
    void twoEqualFormulasInARow();
    void privateUseCharactersAreText();
    void realDocuments_data();
    void realDocuments();
    void randomDocuments_data();
    void randomDocuments();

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
    // Una línea por bloque con todo lo que lo define. Los párrafos vacíos que Qt deja entre
    // medias no cuentan: no llegan al Markdown.
    static QStringList structure(const QString &md)
    {
        QTextDocument doc;
        load(doc, md);
        QStringList out;
        QTextBlockFormat before;
        int fence = 0;
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
            const QTextBlockFormat f = b.blockFormat();
            const bool code = f.hasProperty(QTextFormat::BlockCodeLanguage);
            const bool rule = f.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
            const QTextCursor c(b);
            const QTextTable *table = c.currentTable();
            const QTextList *list = b.textList();
            if (f.hasProperty(QTextFormat::BlockCodeFence) && !mdcodeblock::sameFence(before, f))
                ++fence;
            before = f;
            if (b.text().isEmpty() && !code && !rule && !table && !list)
                continue;
            QString line = b.text();
            line += QStringLiteral(" h%1 cita%2 marca%3").arg(f.headingLevel())
                        .arg(f.intProperty(QTextFormat::BlockQuoteLevel)).arg(int(f.marker()));
            if (list)
                line += QStringLiteral(" lista%1/%2").arg(list->format().indent()).arg(list->format().style());
            if (code)
                line += QStringLiteral(" codigo%1 %2")
                            .arg(f.hasProperty(QTextFormat::BlockCodeFence) ? fence : 0)
                            .arg(f.stringProperty(QTextFormat::BlockCodeLanguage));
            if (rule)
                line += QStringLiteral(" raya");
            if (table)
                line += QStringLiteral(" tabla%1:%2").arg(table->columns()).arg(table->cellAt(c).column());
            out << line;
        }
        return out;
    }
    // El texto de cada bloque con sus formatos: `una <B>negrita</B>`. La negrita de un encabezado
    // y la de la primera fila de una tabla no son del autor.
    static QStringList styled(const QTextDocument &doc)
    {
        QStringList out;
        for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
            const QTextTable *table = QTextCursor(b).currentTable();
            const bool bold = b.blockFormat().headingLevel() < 1
                              && !(table && table->cellAt(b.position()).row() == 0);
            QString line;
            QString last;
            for (auto it = b.begin(); !it.atEnd(); ++it) {
                const QTextCharFormat f = it.fragment().charFormat();
                QString style;
                style += bold && f.fontWeight() >= QFont::DemiBold ? QStringLiteral("B") : QString();
                style += f.fontItalic() ? QStringLiteral("I") : QString();
                style += f.fontStrikeOut() ? QStringLiteral("S") : QString();
                style += f.fontUnderline() && !f.isAnchor() ? QStringLiteral("U") : QString();
                style += f.fontFixedPitch() ? QStringLiteral("C") : QString();
                style += f.anchorHref();
                // Dónde empieza un formato entre dos palabras no se ve ni se puede escribir.
                const QString text = it.fragment().text();
                if (style != last && !text.trimmed().isEmpty()) {
                    while (line.endsWith(QLatin1Char(' ')))
                        line.chop(1);
                    line += QStringLiteral(" <%1> ").arg(style) + text.trimmed();
                    line += text.endsWith(QLatin1Char(' ')) ? QStringLiteral(" ") : QString();
                    last = style;
                } else {
                    line += text;
                }
            }
            if (!line.trimmed().isEmpty())
                out << line.trimmed();
        }
        return out;
    }
    static QByteArray report(const QString &in, const QString &out)
    {
        return (QStringLiteral("\n--- entra\n%1\n--- sale\n%2").arg(in, out)).toUtf8();
    }
};

void TestSaveFidelity::everyPairOfBlocks()
{
    const QStringList blocks = {
        QStringLiteral("texto con **negrita**"),
        QStringLiteral("# Título"),
        QStringLiteral("### Tres con *énfasis*"),
        QStringLiteral("- uno\n- dos"),
        QStringLiteral("1. uno\n2. dos"),
        QStringLiteral("- [ ] uno\n- [x] dos"),
        QStringLiteral("- # Uno\n- # Dos"),
        QStringLiteral("- uno\n\n  ```c\n  int a;\n  ```"),
        QStringLiteral("- ```c\n  int a;\n  ```\n- dos"),
        QStringLiteral("> cita a\n>\n> cita b"),
        QStringLiteral("> # Título\n>\n> texto"),
        QStringLiteral("> - uno\n> - dos"),
        QStringLiteral("> ```c\n> int a;\n> ```"),
        QStringLiteral("> [!NOTE]\n>\n> aviso"),
        QStringLiteral("```c\nint a;\n\nint b;\n```"),
        QStringLiteral("```c\nint z;\n```"),
        QStringLiteral("```\nhola\n```"),
        QStringLiteral("~~~\nhola\n~~~"),
        QStringLiteral("```c\n```"),
        QStringLiteral("- a\n-\n- b"),
        QStringLiteral("    sangrado uno\n    sangrado dos"),
        QStringLiteral("|a|b|\n|---|---|\n|1|2|"),
        QStringLiteral("|x|y|z|\n|:-:|---|--:|\n|1|2|3|"),
        QStringLiteral("---"),
        QStringLiteral("$$\\frac{a}{b}$$"),
        QStringLiteral("[^1]: nota al pie"),
        QStringLiteral("H~2~O y x^2^"),
    };
    int pairs = 0;
    for (const QString &first : blocks) {
        for (const QString &second : blocks) {
            const QString in = first + QStringLiteral("\n\n") + second + QLatin1Char('\n');
            const QString once = save(in);
            QVERIFY2(structure(once) == structure(in), report(in, once));
            const QString twice = save(once);
            QVERIFY2(twice == once, report(once, twice));
            ++pairs;
        }
    }
    QCOMPARE(pairs, int(blocks.size() * blocks.size()));
}

void TestSaveFidelity::arrangements_data()
{
    QTest::addColumn<QString>("md");
    QTest::newRow("tres vallas iguales") << "```\na\n```\n```\nb\n```\n```\nc\n```\n";
    QTest::newRow("vallas en una lista")
        << "- uno\n\n  ```\n  a\n  ```\n\n  ```\n  b\n  ```\n- dos\n";
    QTest::newRow("vallas en una cita") << "> ```\n> a\n> ```\n>\n> ```\n> b\n> ```\n";
    QTest::newRow("cita que sigue tras el código") << "> ```\n> a\n> ```\n>\n> sigue\n\nfin\n";
    QTest::newRow("código en la línea del número") << "9. ```\n   a\n   ```\n10. ```\n    b\n    ```\n";
    QTest::newRow("código en la viñeta, en una cita") << "> - ```c\n>   int a;\n>   ```\n> - dos\n";
    QTest::newRow("código bajo la viñeta vacía") << "-\n  ```\n  z\n  ```\n";
    QTest::newRow("Markdown de ejemplo")
        << "````md\n```c\nx\n```\n```c\ny\n```\n````\n\n~~~~\n~~~\nz\n~~~\n~~~~\n";
    QTest::newRow("código sangrado antes de otros")
        << "    a\n\nuno\n\n```c\nint a;\n```\n\ndos\n\n```c\nint b;\n\n```\n\ntres\n";
    QTest::newRow("comentario de YAML") << "```yaml\n- # comentario\n- a: 1\n```\n";
    QTest::newRow("sangrado que parece encabezado") << "    - # comentario #\n    > # b\n";
    QTest::newRow("encabezado pegado al texto") << "> texto\n> # T\n> sigue\n\n- # L\n  sigue\n";
    QTest::newRow("encabezados subrayados") << "> Uno\n> ===\n>\n> Dos\n> ---\n\n- Tres\n  ---\n- x\n";
    QTest::newRow("encabezado con hijos") << "- # A\n  - b\n  - c\n\n1. # D\n   ## E\n\nfin\n";
    QTest::newRow("encabezado largo en una cita")
        << "> ## " + QStringLiteral("palabra ").repeated(20) + "*cursiva* y `código largo`\n>\n> fin\n";
    QTest::newRow("listas en citas tras una lista") << "- a\n\n> - b\n> - c\n\n1. d\n\n> 1. e\n";
    QTest::newRow("rayas") << "a\n\n---\n\n```\nb\n```\n\n---\n";
    QTest::newRow("viñetas en una numerada") << "1. a\n   - b\n     1. c\n   - d\n2. e\n";
    QTest::newRow("numerada en viñetas") << "- a\n  1. b\n     - c\n  2. d\n- e\n";
    QTest::newRow("números de tres cifras") << "99. a\n    - b\n100. c\n     - d\n";
    QTest::newRow("tareas numeradas") << "1. [ ] a\n2. [x] b\n   - [ ] c\n";
    QTest::newRow("cita en un elemento") << "- a\n\n  > cita\n  > sigue\n\n  fin\n- b\n";
    QTest::newRow("párrafos en un elemento")
        << "1. a\n\n   Otro **con** *formatos* y `código`, más [un enlace](u).\n\n   - b\n2. c\n";
    QTest::newRow("código con líneas en blanco en una lista")
        << "- a\n\n  ```\n  uno\n\n  dos\n  ```\n- b\n";
    QTest::newRow("código pegado al elemento") << "- a\n  ```c\n  int b;\n  ```\n  c\n- d\n";
    QTest::newRow("barra vertical en una celda") << "|a|b|\n|-|-|\n|`x\\|y`|1 \\| 2|\n";
    QTest::newRow("código vacío en una lista") << "- a\n\n  ```c\n  ```\n- ```\n  ```\n- b\n";
    QTest::newRow("código vacío en una cita") << "> ```\n> ```\n>\n> b\n";
    QTest::newRow("código sin cerrar al final") << "a\n\n- b\n  ```c\n";
    QTest::newRow("código con solo líneas vacías") << "```\n\n\n```\n\nb\n";
    QTest::newRow("elemento vacío") << "- a\n-\n- b\n\n1. c\n2.\n3. d\n";
}

void TestSaveFidelity::arrangements()
{
    QFETCH(QString, md);
    const QString once = save(md);
    QVERIFY2(structure(once) == structure(md), report(md, once));
    const QString twice = save(once);
    QVERIFY2(twice == once, report(once, twice));
}

// Lo que se escribe igual que estaba: aquí sí importa cada carácter.
void TestSaveFidelity::exactText_data()
{
    QTest::addColumn<QString>("md");
    QTest::newRow("título en una lista") << "- # Uno\n- # Dos";
    QTest::newRow("título en una cita") << "> # Uno";
    QTest::newRow("código en la viñeta") << "- ```c\n  int a;\n  ```\n- dos";
    QTest::newRow("código vacío") << "```c\n```\na\n\n~~~\n~~~";
    QTest::newRow("valla de cuatro") << "````md\n```c\nx\n```\n````";
    QTest::newRow("comilla invertida") << "a `` ` `` b";
    QTest::newRow("comillas en los bordes") << "a `` `x` `` b";
    QTest::newRow("comilla en medio") << "a ``x`y`` b y ` `` ` c";
    QTest::newRow("barras del usuario") << "``a\\`b`` y `C:\\x`";
    QTest::newRow("comillas en un enlace") << "[``a`b``](u)";
    QTest::newRow("fórmula escrita como código") << "`$x^2$` no es $x^2$ ni `$$y$$`";
    QTest::newRow("subrayado en un título") << "# a *b* _c_ ~~d~~ **e**";
    QTest::newRow("almohadilla final") << "# Clave \\#";
    QTest::newRow("almohadilla pegada") << "# Lenguaje C#";
    QTest::newRow("admonición escapada") << "> \\[!NOTE]\n> \n> texto";
    QTest::newRow("admonición") << "> [!NOTE]\n> \n> texto";
    QTest::newRow("nota junto a un superíndice") << "a x^2^[^1] y b[^2]^3^\n\n[^1]: H~2~O y z^3^";
    QTest::newRow("asterisco en una dirección") << "a\\*b [x](http://e.com/a*b) y [y](a_b_ \"t\")";
    QTest::newRow("super dentro de sub") << "a ~x^2^~ b y ^a~b~^ c";
    QTest::newRow("fórmula de bloque vacía") << "Antes\n\n$$\n\n$$\n\nDespués";
    QTest::newRow("fórmulas que no dibujan nada") << "a ${}$ b $\\!$ c $\\text{}$";
    QTest::newRow("precio delante de fórmulas de bloque") << "Precio $5 y $$x$$\n\nun párrafo\n\n$$y$$";
    QTest::newRow("fórmulas en una tabla citada") << "> |A |B  |\n> |---|---|\n> |$5|$x$|";
    QTest::newRow("precios en una tabla citada") << "> |A |B |\n> |---|---|\n> |$5|$6|";
    QTest::newRow("comilla escapada delante de una fórmula") << "usa \\` y $\\frac{a}{b}$ con `c`";
    QTest::newRow("comillas sueltas en dos elementos") << "- usa \\` y $x_1$\n- otro \\` y $y_1$";
    QTest::newRow("dos dólares en la prosa y en el código") << "El PID es $$ en bash.\n\n```sh\nkill $$\n```";
    QTest::newRow("dos dólares en dos párrafos") << "Uno $$ a.\n\nDos $$ b.";
    QTest::newRow("dos dólares en dos elementos") << "- uno $$ a\n- $$ dos b";
    QTest::newRow("dólares en un título") << "[a](u \"de $5-$10\") ![a](u \"$x$\") [b](<u v> \"t \\\"q\\\" $x$\")";
    QTest::newRow("fórmulas en una cabecera") << "|a **$x$** z|$y$|**$z$**|\n|---|---|---|\n|1      |2  |3  |";
    QTest::newRow("precios con guion") << "De $5-$10 euros, US$5 y US$10; $5/$10.";
    QTest::newRow("fórmula de varias líneas en una cita") << "> $$\n> \\frac{x}{2}\n> + 1\n> $$";
    QTest::newRow("fórmula de varias líneas en una cita de una lista") << "- a\n\n  > $$\n  > x\n  >\n  > + y\n  > $$";
    QTest::newRow("fórmula de varias líneas en una lista citada") << "> - $$\n>   a\n>   + b\n>   $$\n>";
    QTest::newRow("fórmulas tras una de varias líneas") << "$$\na\n$$ $\\hat x\\,y$ y $$\nb\n$$";
    QTest::newRow("fórmula con líneas en blanco") << "$$\na\n\nb\n$$\n\n$$ \\sum\n\nx $$";
    QTest::newRow("fórmula con líneas en blanco tras un texto") << "Sea $$\n\\begin{aligned}\n    a \\\\\n\n    b_1\n\\end{aligned}\n$$ con *esto*.\n\n- Sea $$\n  a_1\n\n  \\beta\n  $$ fin\n\n> Sea $$\n> a_1\n>\n> \\beta\n> $$ fin";
    QTest::newRow("dos dólares al empezar un párrafo") << "$$ es el PID del shell.\n\nOtro.\n\n$$\n\\frac{a}{b}\n$$\n\nfin\n\n$$\n\\beta\n$$";
    QTest::newRow("fórmula con signos en una lista") << "- a\n- $$F = m a\n  + \\alpha_1 v$$\n- b";
    QTest::newRow("fórmulas en negrita en una cabecera") << "|**$x$ y $z$** c|***$x$***|\\*k $m$ **$x$** d|*k* $m$|**$x$** $y$ `z`|\n|---|---|---|---|---|\n|1          |2  |3           |4    |5        |";
    QTest::newRow("dólares sueltos y énfasis") << "|a    |b         |\n|---|---|\n|*k $m$*|$a $ $ z $|\n\nCuesta \\$5 y **$x$** vale";
    QTest::newRow("fórmula con signos al empezar línea") << "$$\na\n> b\n- c\n$$\n\ntexto $$a\n+ b$$ fin";
    QTest::newRow("fórmulas con espacios y cifras detrás") << "Con $\\alpha $ y $\\beta$, $x$2 y $\\alpha$5.";
    QTest::newRow("fórmula en línea pegada a una de bloque") << "$a$$$b$$";
    QTest::newRow("fórmulas pegadas") << "$a$$a$$b$ y $$c$$";
    QTest::newRow("fórmula pegada a código") << "`a`$x$`b`";
    QTest::newRow("viñetas en una numerada") << "1.  a\n    - b\n    - c\n2.  d";
    QTest::newRow("tareas numeradas") << "1.  [ ] a\n2.  [x] b";
    QTest::newRow("barras del autor") << "\\_a\\_ y \\*b\\*, \\~c\\~ o \\$5 y \\$6";
    QTest::newRow("mayor escapado") << "\\> no es una cita";
    QTest::newRow("énfasis anidado") << "**a *b* c** y *d **e** f* y ***g** h*";
    QTest::newRow("código en negrita") << "**`x`** y *`y` z* y ~~`w`~~";
    QTest::newRow("destinos con espacios") << "[doc](<mi doc (1).md>) y ![foto](<mi foto.png>)";
    QTest::newRow("corchetes en el rótulo") << "[e\\[f\\]](u) y ![a\\]b](c.png)";
    QTest::newRow("virgulillas en una dirección") << "[u](http://a.es/~u/~v) y <http://b.es/~x~>";
    QTest::newRow("dólares en una dirección") << "[z](http://e.com/$a$b) y $x$";
    QTest::newRow("destino con escapes") << "[w](a_(b)_*c*) y [v](C:\\t\\a.md)";
    QTest::newRow("énfasis en el texto de una imagen") << "![una *foto*](x.png) y ![A &amp; B](y.png)";
    QTest::newRow("entidad escrita como texto en el de una imagen") << "![a \\&amp; <x> \\&#64;](x.png) y ![&copy;](y.png)";
    QTest::newRow("precios en una tabla") << "|a |b |\n|---|---|\n|5$|6$|\n|1^|2^|\n|q~|r~|";
    QTest::newRow("fórmula con barras en una tabla") << "|a  |b|\n|---|---|\n|$\\|x\\|$|c|";
    QTest::newRow("fórmula de varias líneas") << "a\n\n$$\na + b\n= c\n$$\n\nb";
    QTest::newRow("fórmula de varias líneas en una lista") << "- a\n\n  $$\n  a+b\n  $$\n\n- b";
    QTest::newRow("clase de caracteres en el código de una lista")
        << "- a\n\n  ```js\n  x(/[^a-z]+/g, '')\n  ```";
    QTest::newRow("líneas cortas con salto forzado")
        << "Días de apertura:  \nLunes  \nMartes  \nMiércoles  \nJueves  \nViernes  \nSábado  \n"
           "Domingo  \nEnero  \nFebrero  \nMarzo";
    QTest::newRow("fechas con barra final")
        << "Las fechas:\\\n2020/03/01\\\n2020/03/02\\\n2020/03/03\\\n2020/03/04\\\n2020/03/05\\\n"
           "2020/03/06\\\n2020/03/07\\\n2020/03/08\\\n2020/03/09";
    // Con una barra detrás, un signo suelto es texto.
    for (const char *sign : {"-", "+", "#", "1.", "1)", "---", "==="})
        QTest::addRow("%s y una barra", sign)
            << QStringLiteral("a\\\n") + QLatin1String(sign) + QStringLiteral("\\\nb");
    QTest::newRow("número y una barra") << "1.\\\nfoo";
    QTest::newRow("signo y una barra en una lista") << "- a\\\n  -\\\n  b";
    QTest::newRow("título sin nada encima") << "===  \nfin";
    QTest::newRow("negrita en una tabla citada") << "> |**Nombre**|Edad|\n> |---|---|\n> |Ana   |3   |";
    const QString blanks = QStringLiteral("- a\n\n- ```python\n  def a():\n\n\n\n  def b():\n  ```");
    QTest::newRow("líneas en blanco en el código de una viñeta") << blanks;
    QTest::newRow("y detrás de dos párrafos") << QString(blanks).replace("- a\n", "- a\n\n  b\n");
    QTest::newRow("y nada más abrirlo") << "- a\n\n- ```\n\n\n  x\n  ```";
    QTest::newRow("tabla de ejemplo en el código de una viñeta")
        << "- ```\n  |a|b|\n  |:-:|--:|\n  ```\nx\n\n\n|a|b|\n|--:|:-:|\n|1|2|";
    QTest::newRow("y en una numerada") << "1.  ```\n    |a|b|\n    |---|---|\n    ```\nx\n\n\n|a|b|\n|--:|:-:|\n|1|2|";
    QTest::newRow("negrita en un enlace") << "[a **b** c](u) y **[d](v)**";
}

void TestSaveFidelity::exactText()
{
    QFETCH(QString, md);
    QCOMPARE(save(md + QLatin1Char('\n')).trimmed(), md);
}

// Intro en una celda, o pegar varias líneas, hacen otro párrafo, y al guardar era otra columna.
void TestSaveFidelity::severalParagraphsInACell()
{
    for (const QString &where : {QStringLiteral("c"), QStringLiteral("a"), QStringLiteral("d")}) {
        QTextDocument doc;
        load(doc, QStringLiteral("|a|b|\n|:-:|---|\n|c|d|\n\nfin\n"));
        QTextCursor c = doc.find(where);
        c.clearSelection();
        c.insertBlock();
        c.insertText(QStringLiteral("más"));
        c.insertBlock();
        const QString md = mdtable::documentMarkdown(&doc);
        QVERIFY2(md.contains(where + QStringLiteral(" más")), qPrintable(md));
        QTextDocument again;
        load(again, md);
        const QTextTable *table = QTextCursor(again.find(QStringLiteral("b"))).currentTable();
        QVERIFY(table);
        QCOMPARE(table->rows(), 2);
        QCOMPARE(table->columns(), 2);
        QVERIFY(!again.find(QStringLiteral("d")).isNull());
        QCOMPARE(mdtable::documentMarkdown(&again), md);
    }
}

// Con otra tabla en una celda, las de fuera se recorrían dos veces, y al unir los párrafos se borraba
// el contenido de la tabla.
void TestSaveFidelity::severalParagraphsNextToANestedTable()
{
    QTextDocument doc;
    load(doc, QStringLiteral("|Nombre|Notas|\n|---|---|\n|Ana|primera|\n|Luis|segunda|\n"));
    QTextCursor c = doc.find(QStringLiteral("primera"));
    c.clearSelection();
    c.insertBlock();
    c = doc.find(QStringLiteral("Luis"));
    c.clearSelection();
    c.insertHtml(QStringLiteral("<table><tr><td>n1</td><td>n2</td></tr></table>"));
    const QString md = mdtable::documentMarkdown(&doc);
    for (const char *text : {"Nombre", "Notas", "Ana", "primera", "Luis", "segunda", "n1", "n2"})
        QVERIFY2(md.contains(QLatin1String(text)), qPrintable(md));
    QVERIFY2(md.contains(QLatin1String("|Luis n1 n2|segunda|")), qPrintable(md));
}

// Markdown no tiene celdas de varias filas ni tablas dentro de otras: los datos cambiaban de columna.
void TestSaveFidelity::pastedTables_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QStringList>("rows");  // sin el relleno de las celdas
    QTest::newRow("varias filas")
        << "<table><tr><th>A</th><th>B</th><th>C</th></tr><tr><td rowspan=2>1</td><td>2</td><td>3</td></tr>"
           "<tr><td>5</td><td>6</td></tr></table>"
        << QStringList{"|A|B|C|", "|---|---|---|", "|1|2|3|", "||5|6|"};
    QTest::newRow("varias filas y columnas")
        << "<table><tr><th>A</th><th>B</th><th>C</th></tr><tr><td rowspan=3 colspan=2>1</td><td>3</td></tr>"
           "<tr><td>6</td></tr><tr><td>7</td></tr></table>"
        << QStringList{"|A|B|C|", "|---|---|---|", "|1||3|", "|||6|", "|||7|"};
    QTest::newRow("tabla dentro de otra")
        << "<table><tr><td>a <b>n</b><table><tr><td>x</td><td><i>y</i></td></tr></table>z</td><td>b</td></tr>"
           "<tr><td><table><tr><td>p<table><tr><td>q</td></tr></table></td></tr></table></td><td>c</td></tr></table>"
           "<p>tras</p>"
        << QStringList{"|a n x *y* z|b|", "|---|---|", "|p q|c|", "tras"};
}

void TestSaveFidelity::pastedTables()
{
    QFETCH(QString, html);
    QFETCH(QStringList, rows);
    QTextDocument doc;
    doc.setHtml(html);
    QString md = mdtable::documentMarkdown(&doc);
    for (int pass = 0; pass < 2; ++pass) {  // y al reabrirlo cada dato sigue en su columna
        QCOMPARE(QString(md).remove(QRegularExpression(" +(?=\\|)")).split('\n', Qt::SkipEmptyParts), rows);
        md = save(md);
    }
}

// Qt tomaba por una palabra unas líneas cortas seguidas, y al partirla se comía una letra.
void TestSaveFidelity::shortLinesWithHardBreaks()
{
    const QStringList words = QStringLiteral("Lunes Mar X 2020/03/02 Miércoles sí").split(QLatin1Char(' '));
    for (int seed = 0; seed < 300; ++seed) {
        QRandomGenerator random(static_cast<quint32>(seed));
        QString text = QStringLiteral("Una línea");
        for (int i = 0; i < 25; ++i)
            text += QChar(QChar::LineSeparator) + words.at(int(random.bounded(6)));
        for (const QString &prefix : {QString(), QStringLiteral("- "), QStringLiteral("> ")}) {
            QTextDocument doc;
            load(doc, prefix + QStringLiteral("Z\n"));
            QTextCursor c = doc.find(QStringLiteral("Z"));
            c.insertText(text);
            const QString seen = c.block().text();
            QTextDocument again;
            load(again, mdtable::documentMarkdown(&doc));
            QCOMPARE(QTextCursor(again.find(QStringLiteral("Una"))).block().text(), seen);
        }
    }
}

// Entre dos saltos, un signo suelto se guardaba sin escapar y al abrirlo era una lista o un título.
void TestSaveFidelity::loneSignsBetweenHardBreaks()
{
    const QChar br(QChar::LineSeparator);
    for (const char *sign : {"-", "+", "*", "#", "##", "1.", "1)", "---", "===", ">", "|", "_", ":"})
        for (const QString &text : {QStringLiteral("gran") + br + QLatin1String(sign) + br + QStringLiteral("fin"),
                                    QLatin1String(sign) + QString(br) + QStringLiteral("fin"),
                                    QStringLiteral("gran") + br + QLatin1String(sign)})
            for (const QString &prefix : {QString(), QStringLiteral("- "), QStringLiteral("> ")}) {
                QTextDocument doc;
                load(doc, prefix + QStringLiteral("Z\n"));
                QTextCursor c = doc.find(QStringLiteral("Z"));
                c.insertText(text);
                const QString md = mdtable::documentMarkdown(&doc);
                QTextDocument again;
                load(again, md);
                QVERIFY2(again.begin().text() == text, qPrintable(md));
                QCOMPARE(mdtable::documentMarkdown(&again), md);
            }
}

// Con espacios detrás no son texto: un elemento vacío, o el subrayado de un título.
void TestSaveFidelity::emptyItemsAndUnderlines()
{
    QCOMPARE(save(QStringLiteral("a  \n-  \nb\n")).trimmed(), QStringLiteral("## a\n\nb"));
    QCOMPARE(save(QStringLiteral("a  \n===  \nb\n")).trimmed(), QStringLiteral("# a\n\nb"));
}

// Un signo solo, o un número que no sea el 1, no puede interrumpir un párrafo: aunque lleve dos espacios
// detrás es texto, y el salto es un salto. Pero en otro elemento de la lista sí es uno vacío.
void TestSaveFidelity::signsThatStayInTheParagraph()
{
    const auto check = [](const char *markdown, const char *expected) {
        const QString md = save(QString::fromUtf8(markdown));
        QCOMPARE(md.trimmed(), QString::fromUtf8(expected));
        QCOMPARE(save(md), md);
    };
    check("La fábrica cerró en\n1999.  \nDespués vino otra.\n",
          "La fábrica cerró en 1999.  \nDespués vino otra.");
    check("- Nació en\n  1999.  \n  Murió en 2001\n- otro\n", "- Nació en 1999.  \n  Murió en 2001\n- otro");
    check("Se vendieron\n1.  \nOtra línea\n", "Se vendieron 1.  \nOtra línea");
    check("Lista de ventajas\n*  \nfin\n", "Lista de ventajas *  \nfin");
    check("a  \n+  \nb\n", "a  \n+  \nb");
    check("> a  \n> 7)  \n> b\n", "> a  \n> 7)  \n> b");
    check("- a  \n*  \n- b\n", "- a\n*\n- b");
    check("1. a\n2.  \n3. c\n", "1.  a\n2.\n3.  c");
}

// La primera celda ganaba un espacio, o un punto si la cabecera iba en negrita.
void TestSaveFidelity::quotedTableWithSpacesInTheHeader()
{
    QCOMPARE(save(QStringLiteral("> | **Nombre** | Edad |\n> |---|---|\n> | Ana | 3 |\n")).trimmed(),
             QStringLiteral("> |**Nombre**|Edad|\n> |---|---|\n> |Ana   |3   |"));
    QCOMPARE(save(QStringLiteral("> | a|b|\n> |---|---|\n> |1|2|\n")).trimmed(),
             QStringLiteral("> |a|b|\n> |---|---|\n> |1|2|"));
}

// Con dos líneas en blanco en un elemento, el lector de Qt da la lista por acabada si el texto de
// antes acaba en cierta posición: se prueban todas.
// Lo que Qt escribe de otra forma, pero diciendo lo mismo.
void TestSaveFidelity::changedText()
{
    const QList<QPair<QString, QString>> cases = {
        {QStringLiteral("a `b\n$c` y `$d` e"), QStringLiteral("a `b $c` y `$d` e")},
        {QStringLiteral("[a]\n\n[a]: http://e.com/$x$ \"t $y$\""),
         QStringLiteral("[a](http://e.com/$x$ \"t $y$\")")},
        {QStringLiteral("Sea\n$$\na\n\nb_1\n$$\nfin"), QStringLiteral("Sea $$\na\n\nb_1\n$$ fin")},
        // En medio del texto no se volvería a leer.
        {QStringLiteral("- Sea\n  $$ masa = 1\n\n  xyz $$\n  fin"),
         QStringLiteral("- Sea\n  $$ masa = 1\n\n  xyz $$\n  fin")},
        {QStringLiteral("- a\n- $$a\n+ b$$"), QStringLiteral("- a\n- $$a\n  + b$$")},
        {QStringLiteral("Cuesta $5 y\n**$x$** vale"), QStringLiteral("Cuesta \\$5 y **$x$** vale")},
    };
    for (const auto &[in, out] : cases)
        QCOMPARE(save(in).trimmed(), out);
    for (const auto &[in, out] : cases)
        QCOMPARE(save(out).trimmed(), out);
}

void TestSaveFidelity::blankLinesInAListItem_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("lines");
    QTest::newRow("código") << "1.  a\n\n\n    ```c\n    b\n    ```\n2.  c\n" << 3;
    QTest::newRow("párrafo") << "1.  a\n\n\n    b\n\n\n\n    c\n" << 3;
    QTest::newRow("lista anidada") << "- a\n  - b\n\n\n    c\n- d\n" << 4;
    QTest::newRow("en una cita") << "> - a\n>\n>\n>   b\n" << 2;
    QTest::newRow("dentro del código") << "- a\n\n      b\n\n\n      c\n" << 5;
}

void TestSaveFidelity::blankLinesInAListItem()
{
    QFETCH(QString, md);
    QFETCH(int, lines);
    const QStringList expected = structure(md);
    for (int length = 1; length <= 260; ++length) {
        const QString before = QString(length, QLatin1Char('x')) + QStringLiteral("\n\n");
        QCOMPARE(structure(before + md).mid(1), expected);
        QCOMPARE(expected.size(), lines);
    }
    QVERIFY(!save(md).contains(QRegularExpression(QStringLiteral("[^`]\n[ >]*\n[ >]*\n[ >]*[a-z`]"))) || lines == 5);
}

// Dentro de una lista o de una cita, el código sangrado se guarda con una valla: es lo mismo, y
// Qt no lo sabe escribir de la otra manera.
void TestSaveFidelity::indentedCodeInsideOtherBlocks_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("expected");
    QTest::newRow("en un elemento") << "- a\n\n      b\n\n      c\n- d"
                                    << "- a\n\n  ```\n  b\n\n  c\n  ```\n- d";
    QTest::newRow("en la viñeta") << "-     b\n- c" << "- ```\n  b\n  ```\n- c";
    QTest::newRow("en el número") << "1.     b\n2. c" << "1.  ```\n    b\n    ```\n2.  c";
    QTest::newRow("en una cita") << "> a\n>\n>     b" << "> a\n> \n> ```\n> b\n> ```";
    QTest::newRow("en una lista de una cita") << "> - a\n>\n>       b"
                                              << "> - a\n> \n>   ```\n>   b\n>   ```";
    QTest::newRow("fuera, como estaba") << "    - a\n    -     b" << "    - a\n    -     b";
}

void TestSaveFidelity::indentedCodeInsideOtherBlocks()
{
    QFETCH(QString, md);
    QFETCH(QString, expected);
    const QString once = save(md + QLatin1Char('\n'));
    QCOMPARE(once.split(QLatin1Char('\n'), Qt::SkipEmptyParts).join(QLatin1Char('\n')).trimmed(),
             expected.split(QLatin1Char('\n'), Qt::SkipEmptyParts).join(QLatin1Char('\n')).trimmed());
    QCOMPARE(save(once), once);
}

void TestSaveFidelity::bodyStartingWithARuleIsNotMetadata()
{
    // Qt descartaba, como si fueran metadatos, todo lo que hubiera entre las dos rayas.
    const QString out = save(QStringLiteral("---\n\ntexto importante\n\n---\n\nfin\n"));
    QVERIFY2(out.contains(QStringLiteral("texto importante")), qPrintable(out));
}

void TestSaveFidelity::insertedTableAfterCode()
{
    // Hecho a mano en el editor, sin pasar por el lector.
    QTextDocument doc;
    load(doc, QStringLiteral("```c\nint a;\n```\n"));
    QTextCursor c(&doc);
    c.movePosition(QTextCursor::End);
    QTextTable *table = c.insertTable(2, 2);
    table->cellAt(0, 0).firstCursorPosition().insertText(QStringLiteral("a"));
    table->cellAt(1, 1).firstCursorPosition().insertText(QStringLiteral("d"));
    const QString out = mdtable::documentMarkdown(&doc);
    QVERIFY2(out.startsWith(QStringLiteral("```c\nint a;\n```\n")), qPrintable(out));
    QTextDocument again;
    load(again, out);
    int cells = 0;
    for (QTextBlock b = again.begin(); b.isValid(); b = b.next())
        cells += QTextCursor(b).currentTable() ? 1 : 0;
    QCOMPARE(cells, 4);
}

void TestSaveFidelity::codeToggledNextToCode()
{
    // Convertir en código el párrafo de debajo de otro bloque no los junta, y quitarlo no se
    // lleva el de arriba.
    QTextEdit editor;
    load(*editor.document(), QStringLiteral("```\nuno\n```\n\ndos\n"));
    QTextCursor c = editor.textCursor();
    c.movePosition(QTextCursor::End);
    while (c.block().text().isEmpty())
        c.movePosition(QTextCursor::PreviousBlock);
    editor.setTextCursor(c);
    const CodeBlock code;
    code.toggle(&editor);
    QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(),
             QStringLiteral("```\nuno\n```\n```\ndos\n```"));
    code.toggle(&editor);
    QCOMPARE(mdtable::documentMarkdown(editor.document()).trimmed(),
             QStringLiteral("```\nuno\n```\ndos"));
}

void TestSaveFidelity::twoEqualFormulasInARow()
{
    QTextDocument doc;
    QTextCursor c(&doc);
    for (int i = 0; i < 2; ++i)
        for (const mdmath::MathRun &run : mdmath::renderFormulaRuns(QStringLiteral("x_1"), false))
            c.insertText(run.text, run.fmt);
    QCOMPARE(mdmath::mathGroupBounds(&doc).size(), 2);
    const QString out = mdtable::documentMarkdown(&doc);
    QCOMPARE(out.trimmed(), QStringLiteral("$x_1$$x_1$"));
    QTextDocument again;
    load(again, out);
    QCOMPARE(mdmath::mathGroupBounds(&again).size(), 2);
}

void TestSaveFidelity::privateUseCharactersAreText()
{
    // Los usan fuentes de iconos y el logotipo de Apple (U+F8FF).
    QString text = QStringLiteral("a");
    for (ushort c = 0xF8E0; c <= 0xF8FF; ++c)
        text += QChar(c);
    text += QStringLiteral("1b");
    QCOMPARE(save(text).trimmed(), text);
    QCOMPARE(save(QStringLiteral("# ") + text).trimmed(), QStringLiteral("# ") + text);
}

// El manual, que es lo más parecido a lo que escribe una persona: párrafos largos con código y
// negritas, listas con párrafos dentro, tablas.
void TestSaveFidelity::realDocuments_data()
{
    QTest::addColumn<QString>("path");
    const QStringList names =
        QDir(QStringLiteral(":/help")).entryList({QStringLiteral("*.md")}, QDir::Files);
    for (const QString &name : names)
        QTest::newRow(qPrintable(name)) << QStringLiteral(":/help/") + name;
}

void TestSaveFidelity::realDocuments()
{
    QFETCH(QString, path);
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString md = QString::fromUtf8(file.readAll());
    QTextDocument before;
    load(before, md);
    const QString once = mdtable::documentMarkdown(&before);
    QTextDocument after;
    load(after, once);
    QCOMPARE(styled(after), styled(before));
    QCOMPARE(structure(once), structure(md));
    QCOMPARE(mdtable::documentMarkdown(&after), once);
}

void TestSaveFidelity::randomDocuments_data()
{
    QTest::addColumn<bool>("glued");
    QTest::newRow("palabras sueltas") << false;
    QTest::newRow("formatos en mitad de una palabra") << true;
}

// Documentos hechos en el editor, no leídos: signos sueltos y formatos que se cruzan. El texto
// que se guarda es el que había, sea cual sea.
void TestSaveFidelity::randomDocuments()
{
    QFETCH(bool, glued);
    const QStringList words = {
        QStringLiteral("uno"), QStringLiteral("palabra"), QStringLiteral("larguísima"),
        QStringLiteral("a"), QStringLiteral("(x)"), QStringLiteral("«c»"), QStringLiteral("fin."),
        QStringLiteral("a_b"), QStringLiteral("*"), QStringLiteral("3*4"), QStringLiteral("-"),
        QStringLiteral("1."), QStringLiteral("#"), QStringLiteral("`"), QStringLiteral("\\"),
        QStringLiteral("<b>"), QStringLiteral("&amp;"), QStringLiteral("x^2"),
        QStringLiteral("~"), QStringLiteral("漢字"), QStringLiteral("[n]"), QStringLiteral("!"),
        QStringLiteral("|"), QStringLiteral("50%"), QStringLiteral("="), QStringLiteral("+"),
        QStringLiteral("_z"), QStringLiteral("**"), QStringLiteral("nota*"), QStringLiteral("😀"),
    };
    for (quint32 seed = 1; seed <= 400; ++seed) {
        QRandomGenerator random(seed);
        QTextDocument doc;
        QTextCursor c(&doc);
        const int blocks = random.bounded(1, 4);
        for (int b = 0; b < blocks; ++b) {
            if (b > 0)
                c.insertBlock(QTextBlockFormat(), QTextCharFormat());
            const int kind = random.bounded(4);
            if (kind == 1)
                c.createList(random.bounded(2) ? QTextListFormat::ListDisc
                                               : QTextListFormat::ListDecimal);
            QTextCharFormat format;
            const int count = random.bounded(1, 26);
            for (int i = 0; i < count; ++i) {
                if (random.bounded(3) == 0) {
                    format = QTextCharFormat();
                    const int bits = random.bounded(16);
                    if (bits & 1)
                        format.setFontWeight(QFont::Bold);
                    if (bits & 2)
                        format.setFontItalic(true);
                    if ((bits & 12) == 4)
                        format.setFontStrikeOut(true);
                    if (bits == 8)
                        format.setFontUnderline(true);
                    if (bits == 12)
                        format.setFontFixedPitch(true);
                }
                if (i > 0 && (!glued || random.bounded(3) == 0))
                    c.insertText(QStringLiteral(" "),
                                 random.bounded(2) ? format : QTextCharFormat());
                c.insertText(words.at(random.bounded(int(words.size()))), format);
            }
        }
        const QString once = mdtable::documentMarkdown(&doc);
        QTextDocument again;
        load(again, once);
        const auto texts = [](const QTextDocument &d) {
            QStringList out;
            for (QTextBlock b = d.begin(); b.isValid(); b = b.next())
                if (!b.text().trimmed().isEmpty())
                    out << b.text().trimmed();
            return out;
        };
        QVERIFY2(texts(again) == texts(doc),
                 report(texts(doc).join(QLatin1Char('\n')), once) + "semilla "
                     + QByteArray::number(seed));
        // Dentro de una palabra hay énfasis que Markdown no sabe expresar: se pierde ese énfasis.
        if (!glued)
            QVERIFY2(styled(again) == styled(doc),
                     report(styled(doc).join(QLatin1Char('\n')), once) + "semilla "
                         + QByteArray::number(seed));
    }
}

QTEST_MAIN(TestSaveFidelity)
#include "tst_savefidelity.moc"
