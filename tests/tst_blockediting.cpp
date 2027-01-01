// Lo que se guarda después de editar con las teclas y las órdenes de verdad: que el archivo diga lo
// que se ve, y que al reabrirlo no cambie.
#include <QtTest>

#include <memory>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QDate>
#include <QDialog>
#include <QInputDialog>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QMimeData>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextTable>
#include <QTimer>

#include <functional>

#include "documentio.h"
#include "editorstack.h"
#include "exporters.h"
#include "exportutil.h"
#include "focuseditor.h"
#include "formatcontroller.h"
#include "insertcontroller.h"
#include "mainwindow.h"
#include "markdownrender.h"
#include "splitviewcontroller.h"
#include "tableedit.h"

using Steps = std::function<void(EditorStack *)>;
Q_DECLARE_METATYPE(Steps)

class TestBlockEditing : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void saves_data();
    void saves();
    void codeBelowAQuotedItemStaysOut();
    void emptyItemAboveBlanksStaysAnItem();
    void quotingAnItemKeepsTheListsApart_data();
    void quotingAnItemKeepsTheListsApart();
    void textOnARuleCountsAsAChange();
    void requotedRuleLooksLikeTheRest();
    void onlyTextGoesIntoACell_data();
    void onlyTextGoesIntoACell();
    void copiedRowPastedInACell();
    void blocksAreRefusedInACell();
    void imageNames_data();
    void imageNames();
    void insertedImageIsNamedAfterItsFile();
    void formats_data();
    void formats();
    void undoesAFormatInOneStep();
    void ordersThatDoNotFitAreOff();
    void pastesAnAddressInCode();
    void languageCannotBreakTheFence();
    void insertedMarkdownLosesNothing();
    void insertedBlocksKeepTheirKind_data();
    void insertedBlocksKeepTheirKind();
    void insertedTableKeepsTheHeading();
    void insertedMarkdownLooksLikeTheRest();
    void rewritingKeepsTheCursor();
    void rewritesAnEmptyFirstItem_data();
    void rewritesAnEmptyFirstItem();
    void pastesText_data();
    void pastesText();
    void insertsBesideAFormula_data();
    void insertsBesideAFormula();
    void insertsBetweenHeadings();
    void redoStaysInTheText();
    void ruleAboveAFormerItemIsSaved_data();
    void ruleAboveAFormerItemIsSaved();
    void enterAlwaysGoesDown_data();
    void enterAlwaysGoesDown();
    void enterInAnEmptyCellKeepsItsColumn_data();
    void enterInAnEmptyCellKeepsItsColumn();

private:
    static void select(QTextEdit *editor, const QString &from, const QString &to)
    {
        const QTextCursor first = editor->document()->find(from);
        const QTextCursor last = editor->document()->find(to, first.selectionStart());
        QVERIFY2(!first.isNull() && !last.isNull(), qPrintable(from + to));
        QTextCursor c = first;
        c.setPosition(first.selectionStart());
        c.setPosition(last.selectionEnd(), QTextCursor::KeepAnchor);
        editor->setTextCursor(c);
    }
    static QAction *action(const MainWindow &w, const QString &text)
    {
        const QList<QAction *> actions = w.findChildren<QAction *>();
        for (QAction *a : actions)
            if (a->text() == text && (a->isCheckable() || text != QLatin1String("Lista de tareas")))
                return a;
        return nullptr;
    }
    static void load(QTextEdit *editor, const QString &md)
    {
        mdrender::setMarkdownWithExtensions(editor, md);
    }
    static QString saved(const QTextEdit *editor)
    {
        QString md = mdtable::documentMarkdown(editor->document());
        while (md.endsWith(QLatin1Char('\n')))
            md.chop(1);
        return md;
    }
    static void place(QTextEdit *editor, const QString &text, bool end = false)
    {
        QTextCursor c = editor->document()->find(text);
        QVERIFY2(!c.isNull(), qPrintable(text));
        c.setPosition(end ? c.selectionEnd() : c.selectionStart());
        editor->setTextCursor(c);
    }
    static QStringList cells(const QTextEdit *editor)
    {
        QStringList out;
        for (QTextBlock b = editor->document()->begin(); b.isValid(); b = b.next())
            if (QTextCursor(b).currentTable())
                out << b.text();
        return out;
    }
};

void TestBlockEditing::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

void TestBlockEditing::cleanup()
{
    QSettings().clear();
}

void TestBlockEditing::saves_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<Steps>("steps");
    QTest::addColumn<QString>("out");
    const auto row = [](const char *name, const char *md, const Steps &steps, const char *out) {
        QTest::newRow(name) << QString::fromUtf8(md) << steps << QString::fromUtf8(out);
    };
    const auto key = [](EditorStack *s, Qt::Key k, int times = 1) {
        for (int i = 0; i < times; ++i)
            QTest::keyClick(s->editor(), k);
    };

    row("subelemento vacío", "uno\n\n- cc\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("cc"), true);
        key(s, Qt::Key_Return);
        s->format()->indentList();
    }, "uno\n\n- cc\n\n  -\n\nfin");
    row("subelemento que se vacía", "- cc\n  - dd\n- ee", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("dd"));
        key(s, Qt::Key_Delete, 2);
    }, "- cc\n\n  -\n- ee");
    row("subelemento vacío en una numerada", "1. cc", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("cc"), true);
        key(s, Qt::Key_Return);
        s->format()->indentList();
    }, "1.  cc\n\n    1.");
    row("salir de la lista con una sublista detrás", "1. uno\n2. dos\n   - sub\n3. tres",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("dos"), true);
            key(s, Qt::Key_Return, 2);
            QTest::keyClicks(s->editor(), QStringLiteral("xyz"));
        }, "1.  uno\n2.  dos\n\nxyz\n\n- sub\n\n3.  tres");
    row("quitar la numeración de un elemento", "1. uno\n2. dos\n   - sub\n     - más\n   - sub2",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("dos"));
            s->format()->applyList(QTextListFormat::ListDecimal);
        }, "1.  uno\n\ndos\n\n- sub\n  - más\n- sub2");
    // Dos listas que se quedan juntas siguen diciendo lo mismo al reabrir.
    const auto emptied = [=](EditorStack *s) {
        select(s->editor(), QStringLiteral("xyz"), QStringLiteral("xyz"));
        key(s, Qt::Key_Delete);
    };
    const auto removed = [=](EditorStack *s) {
        emptied(s);
        key(s, Qt::Key_Backspace);
    };
    row("párrafo vaciado entre dos numeradas", "1. a\n\nxyz\n\n1. b\n2. c", emptied, "1.  a\n\n1)  b\n2)  c");
    row("párrafo borrado entre dos numeradas", "1. a\n\nxyz\n\n1. b\n2. c", removed, "1.  a\n\n1)  b\n2)  c");
    row("lo mismo, tras una sublista", "1. a\n   - s\n\nxyz\n\n1. b", removed, "1.  a\n    - s\n\n1)  b");
    row("lo mismo, en una cita", "> 1. a\n>\n> xyz\n>\n> 1. b", removed, "> 1.  a\n>\n> 1)  b\n> ");
    row("la segunda sigue la cuenta", "1. a\n\nxyz\n\n2. b", removed, "1.  a\n2.  b");
    row("la tercera se distinguía de la segunda", "1. a\n\nxyz\n\n1. b\n\n2) c", removed, "1.  a\n\n1)  b\n\n2.  c");
    // Lo que se numera al lado de una lista numerada es de ella, y una orden deshecha no la parte.
    using Order = std::function<void(EditorStack *)>;
    const Order number = [](EditorStack *s) { s->format()->applyList(QTextListFormat::ListDecimal); };
    const Order bullet = [](EditorStack *s) { s->format()->applyList(QTextListFormat::ListDisc); };
    const Order quote = [](EditorStack *s) { s->format()->toggleBlockquote(); };
    const auto apply = [=](const QStringList &words, const QList<Order> &orders) {
        return [=](EditorStack *s) {
            for (const QString &word : words) {
                place(s->editor(), word);
                for (const Order &order : orders)
                    order(s);
            }
        };
    };
    const char *three = "1.  uno\n2.  dos\n3.  tres";
    row("numerar el párrafo de debajo de una numerada", "1. a\n\nxyz", apply({"xyz"}, {number}), "1.  a\n2.  xyz");
    row("numerar el de encima", "xyz\n\n1. a", apply({"xyz"}, {number}), "1.  xyz\n2.  a");
    row("numerar bajo una con paréntesis", "1) a\n\nxyz", apply({"xyz"}, {number}), "1)  a\n2)  xyz");
    row("numerar y quitarlo, entre dos", "1. a\n\nxyz\n\n1. b", apply({"xyz"}, {number, number}), "1.  a\n\nxyz\n\n1.  b");
    for (const char *word : {"uno", "dos", "tres"}) {
        const QByteArray name = QByteArray("volver a dejar igual «") + word + "»: ";
        row((name + "numerada").constData(), three, apply({word}, {number, number}), three);
        row((name + "viñetas").constData(), three, apply({word}, {bullet, number}), three);
        row((name + "cita").constData(), three, apply({word}, {quote, quote}), three);
    }
    row("quitar la cita de en medio de una abierta", "1. uno\n\n> 2. dos\n\n2. tres", apply({"dos"}, {quote}), three);
    row("quitar la cita junto a una tabla", "1. uno\n\n> 2. dos\n>\n> |x|\n> |-|\n> |y|", apply({"dos"}, {quote}),
        "1.  uno\n2.  dos\n\n\n|x|\n|---|\n|y|");
    // Un número tecleado es el que se ve, y no cambia los de la lista de al lado.
    const auto typed = [=](const char *before, const char *text) {
        return [=](EditorStack *s) {
            place(s->editor(), QString::fromUtf8(before));
            QTest::keyClicks(s->editor(), QString::fromUtf8(text));
        };
    };
    const auto typedBelow = [=](const char *last, const char *text) {
        return [=](EditorStack *s) {
            place(s->editor(), QString::fromUtf8(last), true);
            key(s, Qt::Key_Return, 2);
            QTest::keyClicks(s->editor(), QString::fromUtf8(text));
        };
    };
    row("teclear el número que sigue", three, typedBelow("tres", "4. x"), "1.  uno\n2.  dos\n3.  tres\n4.  x");
    row("teclear un número más alto", "1. a\n2. b\n\nxyz", typed("xyz", "10. "), "1.  a\n2.  b\n\n10) xyz");
    row("teclear un 1 bajo una lista", "5. a\n6. b", typedBelow("b", "1. x"), "5.  a\n6.  b\n\n1)  x");
    row("teclear otro signo", "1. a\n2. b\n\nxyz", typed("xyz", "1) "), "1.  a\n2.  b\n1)  xyz");
    row("teclear números sin orden", "3. a\n4. b\n5. c\n6. d", [=](EditorStack *s) {
        for (const auto &[text, number] : {qMakePair("b", "7. "), qMakePair("c", "5. ")}) {
            place(s->editor(), QString::fromUtf8(text));
            key(s, Qt::Key_Backspace, 2);
            QTest::keyClicks(s->editor(), QString::fromUtf8(number));
        }
    }, "3.  a\n\n7)  b\n5.  c\n\n4)  d");
    row("teclear un número sobre una lista", "xyz\n\n1. a\n2. b", typed("xyz", "3. "), "3.  xyz\n\n1)  a\n2)  b");
    row("teclear el número anterior al de una lista", "xyz\n\n5. a\n6. b", typed("xyz", "4. "), "4.  xyz\n5.  a\n6.  b");
    row("quitar un número y volver a teclearlo", three, [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("dos"));
        key(s, Qt::Key_Backspace, 2);
        QTest::keyClicks(s->editor(), QStringLiteral("2. "));
    }, three);
    row("quitar el número a un elemento con sublista", "1. uno\n   1. s1\n   2. s2\n2. dos", apply({"uno"}, {number}),
        "uno\n\n1.  s1\n2.  s2\n\n1)  dos");
    row("párrafo vacío en un elemento", "1. uno\n\n   par\n2. dos", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("par"));
        key(s, Qt::Key_Return);
    }, "1.  uno\n\n    par\n\n2.  dos");
    row("numerar tres párrafos", "uno\n\ndos\n\ntres", apply({"uno", "dos", "tres"}, {number}), three);
    row("numerar tres párrafos, sin orden", "uno\n\ndos\n\ntres", apply({"uno", "tres", "dos"}, {number}), three);
    row("numerar tres viñetas", "- uno\n- dos\n- tres", apply({"uno", "dos", "tres"}, {number}), three);
    row("deshacer la numeración", "1. a\n\nxyz\n\n2. b", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("xyz"));
        number(s);
        s->editor()->undo();
    }, "1.  a\n\nxyz\n\n2.  b");
    row("dos de viñetas que se ven como una", "- a\n\nxyz\n\n- b", removed, "- a\n- b");
    const char *code = "- uno\n\n  seg\n\n  ```c\n  cod\n\n  dos\n  ```\n\n- tres\n\nfin";
    row("Retroceso al principio del código", code, [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("cod"));
        key(s, Qt::Key_Backspace);
    }, "- uno\n\n  seg\n\n```c\ncod\n\ndos\n```\n\n- tres\n\nfin");
    row("Retroceso en otra línea del código", code, [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("dos"));
        key(s, Qt::Key_Backspace);
    }, "- uno\n\n  seg\n\n  ```c\n  cod\n  dos\n  ```\n\n- tres\n\nfin");
    row("una línea del código sin su sangría", code, [=](EditorStack *s) {
        QTextCursor c = s->editor()->document()->find(QStringLiteral("cod"));
        QTextBlockFormat format;
        format.setIndent(0);
        c.mergeBlockFormat(format);
    }, "- uno\n\n  seg\n\n```c\ncod\n\ndos\n```\n\n- tres\n\nfin");
    row("nivel de encabezado en una línea del código", "```\ncod\ndos\n```\nfin", [=](EditorStack *s) {
        QTextBlockFormat format;
        format.setHeadingLevel(2);
        QTextCursor(s->editor()->document()->find(QStringLiteral("dos"))).mergeBlockFormat(format);
    }, "```\ncod\ndos\n```\nfin");
    row("viñeta delante de un código sangrado", "par\n\n    sangrado **a**\n    dos\n\nfin",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("par"));
            s->format()->applyList(QTextListFormat::ListDisc);
        }, "- par\n\n```\nsangrado **a**\ndos\n```\nfin");
    row("texto en una raya", "par\n\n---\n\nfin", [=](EditorStack *s) {
        QTextCursor c = s->editor()->document()->find(QStringLiteral("par"));
        c.movePosition(QTextCursor::NextBlock);
        s->editor()->setTextCursor(c);
        QTest::keyClicks(s->editor(), QStringLiteral("hola"));
    }, "par\n\nhola\n\n- - -\nfin");
    const auto toRule = [](EditorStack *s) {
        QTextCursor c = s->editor()->document()->find(QStringLiteral("par"));
        c.movePosition(QTextCursor::NextBlock);
        s->editor()->setTextCursor(c);
    };
    row("tarea en una raya", "par\n\n---\n\nfin", [=](EditorStack *s) {
        toRule(s);
        s->format()->toggleTaskItem();
    }, "par\n\n- - -\nfin");
    row("raya con casilla", "par\n\n---\n\nfin", [=](EditorStack *s) {
        toRule(s);
        s->format()->applyList(QTextListFormat::ListDisc);
        QTextBlockFormat format;
        format.setMarker(QTextBlockFormat::MarkerType::Unchecked);
        s->editor()->textCursor().mergeBlockFormat(format);
    }, "par\n\n- ___\n\nfin");
    row("encabezado en un párrafo de un elemento", "- uno\n\n  segundo\n\n- dos",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("segundo"));
            s->format()->applyHeading(2);
        }, "- uno\n\n  ## segundo\n\n- dos");
    row("título en un elemento que empieza por código", "- uno\n\n  ```c\n  x\n  ```\n- dos",
        [=](EditorStack *s) {
            select(s->editor(), QStringLiteral("uno"), QStringLiteral("uno"));
            key(s, Qt::Key_Delete);
            s->format()->applyHeading(2);
        }, "- ## \n\n  ```c\n  x\n  ```\n- dos");
    for (const char *md : {"| ![i](b.png) | $\\frac{a}{b}$ |\n|---|---|\n| [e](http://a.b) | **n** |",
                           "x\n\n| a |\n|---|\n| **b** |"})
        row(qPrintable(QStringLiteral("Intro sobre una tabla seleccionada: %1").arg(QLatin1String(md, 5))),
            md, [=](EditorStack *s) {
                s->editor()->selectAll();
                key(s, Qt::Key_Return);
            }, "");
    // La tarea no lleva definiciones: lo de detrás de la casilla es texto.
    row("nota al pie en una tarea", "ref[^1]\n\n[^1]: nota", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("nota"));
        s->format()->toggleTaskItem();
    }, "ref[^1]\n\n- [ ] [^1]: nota");
    row("rótulo de una nota con un espacio", "ref[^1]\n\n[^1]: nota", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("]: nota"));
        QTest::keyClicks(s->editor(), QStringLiteral("a b"));
    }, "ref[^1]\n\n\\[^1a b]: nota");
    row("rótulo de una nota sin nada", "ref[^1]\n\n[^1]: nota", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("]: nota"));
        key(s, Qt::Key_Backspace);
    }, "ref[^1]\n\n\\[^]: nota");
    row("código unido al párrafo de antes", "par\n\n```\na*b_c\n```", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("a*b_c"));
        key(s, Qt::Key_Backspace);
    }, "par`a*b_c`");
    row("código sangrado unido al de antes", "par\n\n    a*`b_c\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("par"), true);
        key(s, Qt::Key_Delete);
    }, "par``a*`b_c``\n\nfin");
    const auto type = [](EditorStack *s, const QString &text) { QTest::keyClicks(s->editor(), text); };
    const auto paste = [](EditorStack *s) { QTest::keyClick(s->editor(), Qt::Key_V, Qt::ControlModifier); };
    const auto cut = [](EditorStack *s, int from, int to) {
        QTextCursor c = s->editor()->textCursor();
        c.setPosition(from);
        c.setPosition(to, QTextCursor::KeepAnchor);
        s->editor()->setTextCursor(c);
        QTest::keyClick(s->editor(), Qt::Key_X, Qt::ControlModifier);
    };
    const auto go = [](EditorStack *s, int position) {
        QTextCursor c = s->editor()->textCursor();
        c.setPosition(position);
        s->editor()->setTextCursor(c);
    };
    for (const char *md : {"<!-- c -->", "- <!-- c -->", "> <!-- c -->"}) {
        const QByteArray lead = QByteArray(md).left(md[0] == '<' ? 0 : 2);
        const QByteArray below = lead == "- " ? QByteArray("  ") : lead;
        row(qPrintable(QStringLiteral("dos comentarios en un bloque, %1").arg(QLatin1String(md))), md,
            [=](EditorStack *s) {
                s->editor()->moveCursor(QTextCursor::End);
                QTest::keyClick(s->editor(), Qt::Key_Return, Qt::ShiftModifier);
                type(s, QStringLiteral("<!-- d -->"));
            }, (QByteArray(md) + "\n" + (lead == "> " ? "> " : "") + "\n" + below + "<!-- d -->").constData());
    }
    row("comentario pegado delante de otro", "<!-- c -->\n<!-- d -->\nx", [=](EditorStack *s) {
        cut(s, 11, 22);
        go(s, 0);
        paste(s);
    }, "<!-- d -->\n\n<!-- c -->\n\nx");
    row("línea pegada delante de un bloque de HTML", "uno\n\n<div>\nx\n</div>", [=](EditorStack *s) {
        cut(s, 0, 4);
        paste(s);
    }, "uno\n\n<div>\nx\n</div>");
    row("fragmento delante de un bloque de HTML", "<div>\nx\n</div>", [=](EditorStack *s) {
        go(s, 0);
        s->insertSnippet(QStringLiteral("uno\n"));
    }, "uno\n\n<div>\nx\n</div>");
    row("comentario delante de una imagen, unidos", "<!-- nota -->\n\n![foto](b.png)", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("-->"), true);
        key(s, Qt::Key_Delete);
    }, "<!-- nota -->\n\n![foto](b.png)");
    row("bloque de HTML unido a un párrafo", "<div>\nx\n</div>\n\nver ![foto](b.png) y [e](http://a.b) **n**",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("ver"));
            key(s, Qt::Key_Backspace);
        }, "<div>\nx\n</div>\n\nver ![foto](b.png) y [e](http://a.b) **n**");
    row("comentario unido a una fórmula, en una lista", "- <!-- nota -->\n\n  $$\\frac{a}{b}$$",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("-->"), true);
            key(s, Qt::Key_Delete);
        }, "- <!-- nota -->\n\n  $$\\frac{a}{b}$$");
    row("comentario a medias unido a una imagen", "<!-- nota -->\n\n![foto](b.png)", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral(" -->"));
        QTextCursor c = s->editor()->textCursor();
        c.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
        s->editor()->setTextCursor(c);
        key(s, Qt::Key_Delete);
    }, "\\<!-- nota![foto](b.png)");
    const auto deleting = [=](const QString &text) {
        return [=](EditorStack *s) {
            select(s->editor(), text, text);
            key(s, Qt::Key_Delete);
        };
    };
    row("comentario que se queda sin cerrar", "<!-- a -->\n\nb\n\n<!-- c -->\n\nd", deleting(QStringLiteral(" -->")),
        "\\<!-- a\n\nb\n\n<!-- c -->\n\nd");
    row("y con una línea más", "<!-- a\nz -->\n\nb", deleting(QStringLiteral(" -->")), "\\<!-- a  \nz\n\nb");
    row("pero no si no hay nada detrás", "b\n\n<!-- a -->", deleting(QStringLiteral(" -->")), "b\n\n<!-- a");
    row("pre que se queda sin cerrar en una cita", "> <pre>a</pre>\n>\n> b\n\nc", deleting(QStringLiteral("</pre>")),
        "> \\<pre>a\n> \n> b\n\nc");
    row("bloque de HTML convertido en tarea", "<div>\n- x\n</div>\n\nb", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("x"));
        action(*qobject_cast<MainWindow *>(s->window()), QStringLiteral("Lista de tareas"))->trigger();
    }, "- [ ] <div>  \n  \\- x  \n      </div>\n\nb");
    row("Intro en una cita", "> a\n>\n> b", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("a"), true);
        key(s, Qt::Key_Return);
    }, "> a\n> \n> b");
    row("Intro al final de una cita", "> a\n\nb", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("a"), true);
        key(s, Qt::Key_Return);
    }, "> a\n\nb");
    row("Intro al principio de una cita", "x\n\n> a\n\nb", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("a"));
        key(s, Qt::Key_Return);
    }, "x\n\n> a\n\nb");
    row("Intro en una cita de dentro", "> > a\n>\n> b", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("a"), true);
        key(s, Qt::Key_Return);
        key(s, Qt::Key_Return);
    }, "> > a\n\n> b");
    const auto order = [=](const QString &from, const QString &to, const char *name) {
        return [=](EditorStack *s) {
            select(s->editor(), from, to);
            action(*qobject_cast<MainWindow *>(s->window()), QString::fromUtf8(name))->trigger();
        };
    };
    const char *withTable = "- a\n- b\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n  c\n- d";
    row("sangrar un elemento con una tabla", withTable, order(QStringLiteral("b"), QStringLiteral("b"), "Aumentar sangría"),
        "- a\n  - b\n\n    |x|y|\n    |---|---|\n    |1|2|\n\n    c\n\n- d");
    row("y el que va detrás de la tabla", "- a\n\n  |x|y|\n  |---|---|\n  |1|2|\n- d", order(QStringLiteral("d"), QStringLiteral("d"), "Aumentar sangría"),
        "- a\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n  - d");
    row("quitarle la sangría", "- a\n  - b\n\n    |x|y|\n    |---|---|\n    |1|2|\n\n    c",
        order(QStringLiteral("b"), QStringLiteral("b"), "Disminuir sangría"),
        "- a\n- b\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n  c");
    row("sacar de la lista un elemento con una tabla", withTable, order(QStringLiteral("b"), QStringLiteral("b"), "Lista de viñetas"),
        "- a\n\nb\n\n\n|x|y|\n|---|---|\n|1|2|\n\nc\n\n- d");
    row("ordenar elementos con una tabla", "- b\n\n  |x|y|\n  |---|---|\n  |1|2|\n- a",
        order(QStringLiteral("b"), QStringLiteral("a"), "Ordenar líneas"),
        "- b\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n- a");
    row("copiar una tabla de un elemento a otro", "- p\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n  z\n- a\n- b",
        [=](EditorStack *s) {
            select(s->editor(), QStringLiteral("p"), QStringLiteral("z"));
            QTest::keyClick(s->editor(), Qt::Key_C, Qt::ControlModifier);
            place(s->editor(), QStringLiteral("a"), true);
            paste(s);
        },
        "- p\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n  z\n\n- a\n- p\n\n  |x|y|\n  |---|---|\n  |1|2|\n\n  z\n\n- b");
    row("texto delante de un comentario de dos líneas", "x\n\n<!-- a\nb -->", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("<!--"));
        type(s, QStringLiteral("z"));
    }, "x\n\nz<!-- a  \nb -->");
    row("lo mismo con una línea que abriría una lista", "x\n\n<!-- a\n- b -->", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("<!--"));
        type(s, QStringLiteral("z"));
    }, "x\n\nz<!-- a  \n    - b -->");
    for (const char *md : {"par [e](http://a.b) y ![i](b.png) **n**\n\n-", "par **n**\n\n- q\n-",
                           "$$\\frac{a}{b}$$\n\n-"})
        row(qPrintable(QStringLiteral("Intro sobre lo que acaba en un elemento vacío: %1").arg(QLatin1String(md, 9))),
            md, [=](EditorStack *s) {
                s->editor()->selectAll();
                key(s, Qt::Key_Return);
                type(s, QStringLiteral("z"));
            }, "-\n- z");
    const auto enterOver = [=](const QString &from, const QString &to) {
        return [=](EditorStack *s) {
            select(s->editor(), from, to);
            key(s, Qt::Key_Return);
            type(s, QStringLiteral("z"));
        };
    };
    row("Intro sobre parte de una tarea hecha", "- [x] abc def", enterOver(QStringLiteral("ef"), QStringLiteral("ef")),
        "- [x] abc d\n- [ ] z");
    row("Intro desde una tarea hecha hasta la siguiente", "- [x] abc def\n- [x] qr",
        enterOver(QStringLiteral("c d"), QStringLiteral("q")), "- [x] ab\n- [ ] zr");
    // Lo de delante de la selección y lo de detrás siguen siendo lo que eran, se seleccione hacia donde sea.
    const auto enterBetween = [=](int from, int fromColumn, int to, int toColumn) {
        return [=](EditorStack *s) {
            const QTextDocument *doc = s->editor()->document();
            QTextCursor c = s->editor()->textCursor();
            c.setPosition(doc->findBlockByNumber(from).position() + fromColumn);
            c.setPosition(doc->findBlockByNumber(to).position() + toColumn, QTextCursor::KeepAnchor);
            s->editor()->setTextCursor(c);
            key(s, Qt::Key_Return);
        };
    };
    const char *pair = "a\n\nb\n\n# Titulo $x$\n\nc";
    row("Intro hasta el principio de un título", pair, enterBetween(1, 0, 2, 0), "a\n\n# Titulo $x$\n\nc");
    row("lo mismo, hacia arriba", pair, enterBetween(2, 0, 1, 0), "a\n\n# Titulo $x$\n\nc");
    row("Intro hasta dentro de un título", pair, enterBetween(1, 0, 2, 3), "a\n\n# ulo $x$\n\nc");
    row("Intro desde una lista hasta un título", "- a [e](http://a.b) ![i](b.png)\n\n# T\n\nfin",
        enterBetween(0, 0, 1, 0), "# T\n\nfin");
    row("Intro desde un párrafo hasta una lista", "par\n\n- uno\n- dos\n\nfin", enterBetween(0, 2, 1, 1),
        "pa\n\n- no\n- dos\n\nfin");
    row("Intro desde una lista hasta un párrafo", "- uno\n- dos\n\npar **n**", enterBetween(2, 1, 0, 1),
        "- u\n\nar **n**");
    row("Intro desde una cita hasta un código", "> uno\n\n```c\nx;\ny;\n```", enterBetween(0, 1, 2, 0),
        "> u\n\n```c\ny;\n```");
    row("Intro desde el final de un párrafo hasta un título", pair, enterBetween(1, 1, 2, 0),
        "a\n\nb\n\n# Titulo $x$\n\nc");
    row("Intro desde una lista hasta una tarea hecha", "- uno\n- [x] dos **n**\n\nfin", enterBetween(0, 2, 1, 0),
        "- un\n- [x] dos **n**\n\nfin");
    row("Intro desde un párrafo hasta una raya", "par\n\n---\n\nfin", [=](EditorStack *s) {
        enterBetween(0, 2, 1, 0)(s);
        type(s, QStringLiteral("z"));
    }, "pa\n\nz\n\n- - -\nfin");
    const QString linked = QStringLiteral("\n\n![i](b.png) y [e](http://a.b)\n\nfin");
    for (const char *md : {"> cita", "> [!NOTE]\n> cita", "par"})
        row(qPrintable(QStringLiteral("Intro desde un párrafo vacío, tras %1").arg(QLatin1String(md))),
            (md + linked).toUtf8().constData(), [=](EditorStack *s) {
                QTextCursor end = s->editor()->document()->find(QStringLiteral("cita"));
                if (end.isNull())
                    end = s->editor()->document()->find(QStringLiteral("par"));
                end.setPosition(end.selectionEnd());
                s->editor()->setTextCursor(end);
                key(s, Qt::Key_Return);
                const int empty = s->editor()->textCursor().blockNumber();
                enterBetween(empty + 2, 0, empty, 0)(s);
            }, (QByteArray(md) + "\n\nfin").constData());
    row("Intro desde un título sin texto", ("# a" + linked).toUtf8().constData(), [=](EditorStack *s) {
        select(s->editor(), QStringLiteral("a"), QStringLiteral("a"));
        key(s, Qt::Key_Delete);
        enterBetween(2, 0, 0, 0)(s);
    }, "fin");
    // En un título, una fórmula de varias líneas va en una.
    const char *theorem = "# Teorema\n\n$$\n\\frac{a}{b}\n= 1\n$$\n\nfin";
    row("fórmula de varias líneas unida a un título", theorem, [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("Teorema"), true);
        key(s, Qt::Key_Delete);
    }, "# Teorema$$\\frac{a}{b} = 1$$\n\nfin");
    row("fórmula de varias líneas como título", "u\n\n$$\nx^2\n+1\n$$", [=](EditorStack *s) {
        s->editor()->moveCursor(QTextCursor::End);
        s->format()->applyHeading(2);
    }, "u\n\n## $$x^2 +1$$");
    // Junto a un bloque de HTML, lo que se pega no es parte de él.
    const char *note = "fin\n\n- uno [e](http://a.b) **n**\n\n<!-- a -->";
    for (const bool end : {false, true}) {
        const QByteArray item = "- uno [e](http://a.b) **n**";
        row(end ? "elemento pegado detrás de un comentario" : "elemento pegado delante de un comentario", note,
            [=](EditorStack *s) {
                place(s->editor(), QStringLiteral("uno e n"));
                s->editor()->moveCursor(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
                QTest::keyClick(s->editor(), Qt::Key_C, Qt::ControlModifier);
                place(s->editor(), QStringLiteral("<!-- a -->"), end);
                QTest::keyClick(s->editor(), Qt::Key_V, Qt::ControlModifier);
            }, ("fin\n\n" + item + (end ? "\n\n<!-- a -->\n\n" : "\n") + item + (end ? "" : "\n\n<!-- a -->"))
                   .constData());
    }
    row("cortar y pegar detrás de un comentario", "<!-- a -->\n\nuno [e](http://a.b) **n**\n\nfin",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("-->"), true);
            s->editor()->moveCursor(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
            s->editor()->moveCursor(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            QTest::keyClick(s->editor(), Qt::Key_X, Qt::ControlModifier);
            QTest::keyClick(s->editor(), Qt::Key_V, Qt::ControlModifier);
        }, "<!-- a -->\n\nuno [e](http://a.b) **n**\n\nfin");
    // Lo de detrás se había unido al párrafo de antes: al pegar vuelve a ser lo que era.
    for (const char *before : {"<!-- a -->", "par", "- z"}) {
        for (const char *after : {"# Tit **n**", "- li [e](http://a.b) **n**\n- dos", "- [x] li **n**", "> cit **n**",
                                  "uno [e](http://a.b) **n**", "```c\nuno;\ndos;\n```"}) {
            for (const int column : {0, 2}) {
                const bool item = before[0] == '-';
                const bool code = after[0] == '`';
                if (item && code && column > 0)
                    continue;  // el código pegado en un elemento es del elemento
                const QByteArray saved = QByteArray(before) + (item && after[0] == '-' ? "\n" : "\n\n") + after
                                         + (code ? "\nfin" : "\n\nfin");
                row(qPrintable(QStringLiteral("cortar y pegar tras %1, hasta %2 de %3")
                                   .arg(QLatin1String(before)).arg(column).arg(QLatin1String(after, 6))),
                    saved.constData(), [=](EditorStack *s) {
                        QTextCursor c = s->editor()->textCursor();
                        c.movePosition(QTextCursor::Start);
                        c.movePosition(QTextCursor::EndOfBlock);
                        c.setPosition(c.block().next().position() + column, QTextCursor::KeepAnchor);
                        s->editor()->setTextCursor(c);
                        QTest::keyClick(s->editor(), Qt::Key_X, Qt::ControlModifier);
                        QTest::keyClick(s->editor(), Qt::Key_V, Qt::ControlModifier);
                    }, saved.constData());
            }
        }
    }
    row("cortar en un sitio y pegar en otro", "par\n\n# Tit\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("par"), true);
        s->editor()->moveCursor(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
        QTest::keyClick(s->editor(), Qt::Key_X, Qt::ControlModifier);
        place(s->editor(), QStringLiteral("in"));
        QTest::keyClick(s->editor(), Qt::Key_V, Qt::ControlModifier);
    }, "parTit\n\nf\n\nin");
    row("salto de línea pegado delante de un título", "u\n\n# Tit **n**", [=](EditorStack *s) {
        QApplication::clipboard()->setText(QStringLiteral("\n"));
        place(s->editor(), QStringLiteral("Tit"));
        QTest::keyClick(s->editor(), Qt::Key_V, Qt::ControlModifier);
    }, "u\n\n# Tit **n**");
    row("texto pegado detrás de un comentario", "uno\n\n<!-- a -->", [=](EditorStack *s) {
        QApplication::clipboard()->setText(QStringLiteral("dos"));
        s->editor()->moveCursor(QTextCursor::End);
        QTest::keyClick(s->editor(), Qt::Key_V, Qt::ControlModifier);
    }, "uno\n\n<!-- a -->dos");
    row("Intro con una tarea hecha y vacía al final", "- abc\n- [x]", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("bc"));
        QTextCursor c = s->editor()->textCursor();
        c.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
        s->editor()->setTextCursor(c);
        key(s, Qt::Key_Return);
        type(s, QStringLiteral("z"));
    }, "- a\n- [ ] z");
    row("Intro sobre una raya y el párrafo de detrás", "---\n\nuno\n\nfin", [=](EditorStack *s) {
        QTextCursor c(s->editor()->document());
        c.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor);
        s->editor()->setTextCursor(c);
        key(s, Qt::Key_Return);
        type(s, QStringLiteral("z"));
    }, "- - -\nz\n\nuno\n\nfin");
    row("Intro sobre todo, con una raya al final", "uno\n\n---", [=](EditorStack *s) {
        s->editor()->selectAll();
        key(s, Qt::Key_Return);
        type(s, QStringLiteral("z"));
    }, "- - -\nz");
    row("Intro desde el código de una lista hasta el final", "1. uno\n\n   ```c\n   cod\n   ```\n\nfin",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("co"), true);
            QTextCursor c = s->editor()->textCursor();
            c.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
            s->editor()->setTextCursor(c);
            key(s, Qt::Key_Return);
        }, "1.  uno\n\n    ```c\n    co\n    ```");
    row("párrafo vacío entre dos códigos, uno de una lista", "- uno\n\n  ```c\n  cod\n  ```\n\nx\n\n```\nk\n```",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("x"));
            key(s, Qt::Key_Delete);
        }, "- uno\n\n  ```c\n  cod\n  ```\n```\nk\n```");
    row("fórmula unida a un código de una lista",
        "3. tres\n\n   ```py\n   a = 1\n   ```\n4. cuatro\n\n   $$\n   \\frac{a}{b}\n   $$\n\nfin", [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("a = 1"), true);
            QTextCursor c = s->editor()->textCursor();
            c.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor, 2);
            s->editor()->setTextCursor(c);
            key(s, Qt::Key_Delete);
        }, "3.  tres\n\n    ```py\n    a = 1$$\n       \\frac{a}{b}\n       $$\n    ```\nfin");
    row("pegado en un código que pasa a ser texto", "a\n\n```\ncod\n```", [=](EditorStack *s) {
        QApplication::clipboard()->setText(QStringLiteral("pegado"));
        place(s->editor(), QStringLiteral("cod"), true);
        paste(s);
        place(s->editor(), QStringLiteral("cod"));
        key(s, Qt::Key_Backspace);
    }, "a`codpegado`");
    row("aviso con una viñeta vacía encima de la tabla de un elemento", "- uno\n\n  |a|b|\n  |---|---|\n  |1|2|", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("uno"), true);
        s->insert()->insertAdmonition(QStringLiteral("TIP"));
        QTest::keyClicks(s->editor(), QStringLiteral("- "));
    }, "- uno\n\n> [!TIP]\n> \n> -\n> \n\n|a|b|\n|---|---|\n|1|2|");
    row("citar una raya", "par\n\n---\n\nfin", [=](EditorStack *s) {
        s->editor()->selectAll();
        s->format()->toggleBlockquote();
    }, "> par\n> \n> - - -\n> \n> fin");

    // Lo que se queda sin cerrar no se lleva lo que haya debajo, hasta el siguiente cierre o hasta el final.
    const auto unclose = [=](EditorStack *s) {
        place(s->editor(), QStringLiteral(" -->"));
        key(s, Qt::Key_Delete, 4);
    };
    row("comentario sin cerrar", "<!-- a -->\n\nHola\n\n<!-- b -->\n\nfin", unclose,
        "\\<!-- a\n\nHola\n\n<!-- b -->\n\nfin");
    row("comentario sin cerrar en una lista", "- <!-- a -->\n\n  Hola\n\n  <!-- b -->", unclose,
        "- \\<!-- a\n\n  Hola\n\n  <!-- b -->");
    row("comentario de dos líneas sin cerrar", "<!-- a\nz -->\n\nHola\n\n<!-- b -->", unclose,
        "\\<!-- a  \nz\n\nHola\n\n<!-- b -->");
    row("el último comentario sin cerrar", "<!-- a -->\n\nHola", unclose, "\\<!-- a\n\nHola");
    row("script sin cerrar", "<script>\nvar a=1;\n</script>\n\nHola\n\n<pre>\nx\n</pre>", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("</script>"));
        key(s, Qt::Key_Delete, 9);
    }, "\\<script>  \nvar a=1;\n\nHola\n\n<pre>\nx\n</pre>");
    row("apertura tecleada", "Hola\n\nx\n\n<!-- b -->", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("Hola"));
        QTest::keyClicks(s->editor(), QStringLiteral("<!-- "));
    }, "\\<!-- Hola\n\nx\n\n<!-- b -->");
    // Lo que se cierra más abajo en su mismo párrafo, también tras una línea en blanco, sigue siendo HTML.
    const auto breakBefore = [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("<"));
        QTest::keyClick(s->editor(), Qt::Key_Return, Qt::ShiftModifier);
    };
    row("Mayús+Intro delante de un comentario", "<!-- a\n\nb -->\n\nfin", breakBefore, "<!-- a\n\nb -->\n\nfin");
    row("Mayús+Intro delante de un pre", "<pre>\nx\n\ny\n</pre>\n\nfin", breakBefore,
        "<pre>\nx\n\ny\n</pre>\n\nfin");
    row("Mayús+Intro delante de un comentario citado", "> <!-- a\n>\n> b -->\n\nfin", breakBefore,
        "> <!-- a\n>\n> b -->\n\nfin");
    row("Mayús+Intro delante de un comentario con otra apertura", "<!-- a\n<pre>\n\nb -->\n\n<pre>\nx\n</pre>",
        breakBefore, "<!-- a\n<pre>\n\nb -->\n\n<pre>\nx\n</pre>");
    row("texto y Mayús+Intro delante de un pre", "<pre>\nx\n\ny\n</pre>\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("<"));
        QTest::keyClicks(s->editor(), QStringLiteral("Mira"));
        QTest::keyClick(s->editor(), Qt::Key_Return, Qt::ShiftModifier);
    }, "Mira  \n    <pre>  \nx\n\ny  \n</pre>\n\nfin");
    row("HTML convertido en tarea", "<div>\n  <b>x</b>\n</div>\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("<div>"));
        s->format()->toggleTaskItem();
    }, "- [ ] <div>  \n  <b>x</b>  \n      </div>\n\nfin");

    row("Intro en una cita", "> uno\n>\n> dos\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("uno"), true);
        key(s, Qt::Key_Return);
    }, "> uno\n> \n> dos\n\nfin");
    row("Intro al final de una cita", "> uno\n>\n> dos\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("dos"), true);
        key(s, Qt::Key_Return);
    }, "> uno\n> \n> dos\n\nfin");
    row("párrafo de una cita que se vacía", "uno\n\n> dos\n\ntres", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("dos"));
        key(s, Qt::Key_Delete, 3);
    }, "uno\n\ntres");
    const auto emptyQuoted = [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("x"));
        key(s, Qt::Key_Delete);
    };
    row("párrafo de una cita que se vacía entre dos tablas", "|a|\n|---|\n|1|\n\n> x\n\n|b|\n|---|\n|2|",
        emptyQuoted, "\n|a|\n|---|\n|1|\n\n\n|b|\n|---|\n|2|");
    row("párrafo de una cita que se vacía tras una tabla", "|a|\n|---|\n|1|\n\n> x\n\nfin", emptyQuoted,
        "\n|a|\n|---|\n|1|\n\nfin");
    row("párrafo de una cita que se vacía delante de una tabla", "> x\n\n|a|\n|---|\n|1|\n\nfin", emptyQuoted,
        "\n|a|\n|---|\n|1|\n\nfin");
    row("párrafo vacío en una cita entre dos códigos", "> ```\n> a\n> ```\n>\n> x\n>\n> ```\n> b\n> ```",
        [=](EditorStack *s) {
            place(s->editor(), QStringLiteral("x"));
            key(s, Qt::Key_Delete);
        }, "> ```\n> a\n> ```\n> ```\n> b\n> ```");

    // Una línea vacía de código con el formato de un título o de una negrita: se escribía `****`.
    const auto upTo = [=](EditorStack *s, const QString &text, bool backwards, Qt::Key k) {
        place(s->editor(), text);
        QTextCursor c = s->editor()->textCursor();
        const int start = c.position();
        const int end = s->editor()->document()->find(QStringLiteral("x")).selectionStart()
                        + (k == Qt::Key_Delete ? 2 : 0);
        c.setPosition(backwards ? end : start);
        c.setPosition(backwards ? start : end, QTextCursor::KeepAnchor);
        s->editor()->setTextCursor(c);
        key(s, k);
    };
    row("Intro desde un título hasta un código", "p\n\n## T\n\n```c\nx\n```\nfin", [=](EditorStack *s) {
        upTo(s, QStringLiteral("T"), false, Qt::Key_Return);
    }, "p\n\n```c\n\nx\n```\nfin");
    row("Intro desde una negrita hasta un código citado", "p\n\n**n**\n\n> ```c\n> x\n> ```\n\nfin",
        [=](EditorStack *s) { upTo(s, QStringLiteral("n"), true, Qt::Key_Return); },
        "p\n\n> ```c\n> \n> x\n> ```\nfin");
    row("Supr desde un título hasta una línea vacía de código", "p\n\n## T\n\n```c\nx\n\ny\n```\nfin",
        [=](EditorStack *s) { upTo(s, QStringLiteral("T"), false, Qt::Key_Delete); }, "p\n\n```c\n\ny\n```\nfin");
    row("código escrito en negrita", "p\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("p"), true);
        key(s, Qt::Key_Return);
        QTextCharFormat bold;
        bold.setFontWeight(QFont::Bold);
        s->editor()->mergeCurrentCharFormat(bold);
        s->format()->toggleCodeBlock();
        QTest::keyClicks(s->editor(), QStringLiteral("a"));
        key(s, Qt::Key_Return, 2);
        QTest::keyClicks(s->editor(), QStringLiteral("b"));
    }, "p\n\n```\na\n\nb\n```\nfin");

    // El `$$` que queda suelto se emparejaba con el que abre la fórmula de más abajo. Solo se escapa si
    // lo de en medio deja que se emparejen.
    const auto typeDollars = [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("x"), true);
        QTest::keyClicks(s->editor(), QStringLiteral(" $$a$$"));
    };
    row("$$ tecleados encima de una imagen y una fórmula", "x\n\n![i](b.png)\n\n$$E = mc^2$$\n\nfin", typeDollars,
        "x \\$\\$a\\$$\n\n![i](b.png)\n\n$$E = mc^2$$\n\nfin");
    row("$$ tecleados encima de un párrafo y una fórmula", "x\n\npar\n\n$$E = mc^2$$\n\nfin", typeDollars,
        "x \\$\\$a\\$$\n\npar\n\n$$E = mc^2$$\n\nfin");
    row("$$ tecleados encima de un título y una fórmula", "x\n\n# T\n\n$$E = mc^2$$\n\nfin", typeDollars,
        "x \\$\\$a$$\n\n# T\n\n$$E = mc^2$$\n\nfin");
    row("$$ tecleados encima de un comentario y una fórmula", "x\n\n<!-- nota -->\n\n$$E = mc^2$$", typeDollars,
        "x \\$\\$a$$\n\n<!-- nota -->\n\n$$E = mc^2$$");
    row("$$ tecleados encima de un bloque de HTML y una fórmula",
        "x\n\n<div>\nHola mundo entero\n</div>\n\n$$\\frac{a}{b}$$", typeDollars,
        "x \\$\\$a$$\n\n<div>\nHola mundo entero\n</div>\n\n$$\\frac{a}{b}$$");
    // Con un precio delante: al escapar el `$$`, el `$` que queda de él cerraba una fórmula con el del precio.
    const auto typePid = [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("PID es"), true);
        QTest::keyClicks(s->editor(), QStringLiteral(" $$"));
    };
    row("$$ tecleado tras un precio, con una fórmula más abajo",
        "Cuesta $5 y el PID es\n\n![i](b.png)\n\n$$E = mc^2$$\n\nfin", typePid,
        "Cuesta \\$5 y el PID es \\$$\n\n![i](b.png)\n\n$$E = mc^2$$\n\nfin");
    row("$$ tecleado tras un precio y otro más abajo", "Cuesta $5 y el PID es\n\npar\n\nq\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("q"));
        key(s, Qt::Key_Delete);
        QTest::keyClicks(s->editor(), QStringLiteral("$$ c"));
        typePid(s);
    }, "Cuesta \\$5 y el PID es \\$$\n\npar\n\n$$ c\n\nfin");
    row("$$ tecleado tras un precio, sin nada que lo cierre", "Cuesta $5 y el PID es\n\nfin", typePid,
        "Cuesta $5 y el PID es $$\n\nfin");
    row("$ en la línea de antes de un salto forzado", "a$v  \nhola\n\nx\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("hola"), true);
        QTest::keyClicks(s->editor(), QStringLiteral(" b$$$ c"));
    }, "a$v  \nhola b$$$ c\n\nx\n\nfin");
    row("$$ tecleado delante de una etiqueta que empieza línea", "hola  \n    </div>\n\nx^2 $$\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("hola"), true);
        QTest::keyClicks(s->editor(), QStringLiteral(" $$a$$ero"));
    }, "hola \\$\\$a\\$$ero  \n    </div>\n\nx^2 $$\n\nfin");
    row("$$ con una etiqueta en medio, sin teclear nada", "$$\n\n<span class=\"a\">z</span> $$x\n\nfin",
        [](EditorStack *) {}, "$$\n\n<span class=\"a\">z</span> $$x\n\nfin");

    row("Supr al final de un comentario delante de un título", "<!-- c -->\n\n# T **x**\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("<!-- c -->"), true);
        key(s, Qt::Key_Delete);
    }, "<!-- c -->\n\nT **x**\n\nfin");
    row("Retroceso al principio de un título detrás de HTML", "<div>\nx\n</div>\n\n# T\n\nfin", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("T"));
        key(s, Qt::Key_Backspace);
    }, "<div>\nx\n</div>T\n\nfin");

    // Un elemento sin texto con una línea en blanco debajo ya ha acabado: lo suyo sería código.
    const auto emptyAndIndent = [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("dos"));
        key(s, Qt::Key_Return);
        place(s->editor(), QStringLiteral("dos"));
        key(s, Qt::Key_Tab);
    };
    row("lista numerada separada, con el de encima vacío y el siguiente sangrado", "1. uno\n\n2. dos\n\n3. tres",
        emptyAndIndent, "1.  uno\n\n2.\n    1.  dos\n\n3.  tres");
    row("viñetas separadas, con la de encima vacía y la siguiente sangrada", "- uno\n\n- dos\n\n- tres",
        emptyAndIndent, "- uno\n\n-\n  - dos\n\n- tres");
    row("lista numerada separada y citada, con el de encima vacío", "> 1. uno\n>\n> 2. dos\n>\n> 3. tres",
        emptyAndIndent, "> 1.  uno\n>\n> 2.\n>     1.  dos\n>\n> 3.  tres\n> ");
    // Uno que no empieza en 1, dos niveles más adentro que el de encima.
    const char *threeLevels = "1. a\n   1. b\n      1. cc\n      2. d\n2. e";
    row("tercer nivel numerado debajo de un elemento del primero", threeLevels, [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("cc"), true);
        key(s, Qt::Key_Return, 2);
        QTest::keyClicks(s->editor(), QStringLiteral("2. z"));
    }, "1.  a\n    1.  b\n        1.  cc\n2.  z\n\n    2.  d\n3.  e");
    row("tercer nivel numerado, cortado el segundo", "- a\n  - bb\n    1. cc\n    2. d\n- e", [=](EditorStack *s) {
        select(s->editor(), QStringLiteral("bb"), QStringLiteral("cc"));
        QTest::keyClick(s->editor(), Qt::Key_X, Qt::ControlModifier);
    }, "- a\n\n  1.\n  2.  d\n- e");
    // Intro dos veces deja un párrafo vacío fuera de la cita: la sublista que sigue se guardaba como código.
    const auto leaveAfter = [=](const QString &text) {
        return [=](EditorStack *s) {
            place(s->editor(), text, true);
            key(s, Qt::Key_Return, 2);
        };
    };
    row("Intro dos veces en una sublista citada", "> 1. a\n>    - bb\n>    - cc\n> 2. d", leaveAfter(QStringLiteral("bb")),
        "> 1.  a\n>     - bb\n>     - cc\n> 2.  d\n> ");
    row("Intro dos veces en una sublista citada de viñetas", "> - a\n>   - bb\n>   - cc\n> - d",
        leaveAfter(QStringLiteral("bb")), "> - a\n>   - bb\n>   - cc\n> - d\n> ");
    row("Intro dos veces antes de un párrafo de su elemento citado", "> 1. aa\n>\n>    par\n> 2. d",
        leaveAfter(QStringLiteral("aa")), "> 1.  aa\n> \n>     par\n> \n> 2.  d\n> ");
    row("Intro dos veces antes de un código de su elemento citado", "> 1. aa\n>\n>    ```c\n>    x\n>    ```\n> 2. d",
        leaveAfter(QStringLiteral("aa")), "> 1.  aa\n> \n>     ```c\n>     x\n>     ```\n> 2.  d\n> ");
    row("un párrafo vacío entre un elemento vacío y su sublista", "1. aa\n\n   1. b\n\n   2. cc\n\n   3. d", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("aa"), true);
        key(s, Qt::Key_Backspace, 2);
        select(s->editor(), QStringLiteral("b"), QStringLiteral("cc"));
        QTest::keyClick(s->editor(), Qt::Key_X, Qt::ControlModifier);
        key(s, Qt::Key_Return);
    }, "1.\n    1.  d");
    // Lo mismo sin el párrafo vacío: la segunda lista venía de otra cita.
    row("sangrar el primer elemento de la cita siguiente", "> 1. aa\n\n> - cc\n> - d", [=](EditorStack *s) {
        place(s->editor(), QStringLiteral("cc"), false);
        s->format()->indentList();
    }, "> 1.  aa\n>     - cc\n> - d\n> ");
    // Una etiqueta de bloque llega hasta una línea en blanco: se quedaba con la sublista.
    row("Mayús+Intro delante de una etiqueta con sublista", "- xx\n  - uno\n- fin", [=](EditorStack *s) {
        select(s->editor(), QStringLiteral("xx"), QStringLiteral("xx"));
        QTest::keyClicks(s->editor(), QStringLiteral("<b>"));
        place(s->editor(), QStringLiteral("<b>"));
        QTest::keyClick(s->editor(), Qt::Key_Return, Qt::ShiftModifier);
    }, "- <b>\n\n  - uno\n- fin");
    for (const char *tag : {"<div>", "</div>", "<details>", "<b>", "<hr>"}) {
        const QByteArray name = QByteArray("sublista de un elemento que es solo ") + tag;
        row(name.constData(), "- x\n  - b\n- c", [=](EditorStack *s) {
            select(s->editor(), QStringLiteral("x"), QStringLiteral("x"));
            QTest::keyClicks(s->editor(), QString::fromLatin1(tag));
        }, QByteArray(QByteArray("- ") + tag + "\n\n  - b\n- c").constData());
    }
    row("sublista de una etiqueta en código", "- `<div>`\n  - b\n- c", [](EditorStack *) {}, "- `<div>`\n  - b\n- c");
    row("sublista de una etiqueta con una barra detrás", "- <b>\\\n  x\n  - b", [](EditorStack *) {}, "- <b>\\\n  x\n  - b");
    row("lista numerada sobre una raya", "---", [](EditorStack *s) {
        s->editor()->setTextCursor(QTextCursor(s->editor()->document()->lastBlock()));
        s->format()->applyList(QTextListFormat::ListDecimal);
    }, "1.  ___");
    // Lo que en pantalla es texto no se guarda como la casilla de una tarea.
    row("una lista de un párrafo que empieza por [ ]", "[ ] a\n\n[x] b", [](EditorStack *s) {
        s->editor()->selectAll();
        s->format()->applyList(QTextListFormat::ListDisc);
    }, "- \\[ ] a\n- \\[x] b");
}

void TestBlockEditing::saves()
{
    QFETCH(QString, md);
    QFETCH(Steps, steps);
    QFETCH(QString, out);
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    load(stack->editor(), md);
    steps(stack);
    QCOMPARE(saved(stack->editor()), out);
    load(stack->editor(), out);
    QCOMPARE(saved(stack->editor()), out);
}

// El código de un elemento que pasa a una cita se queda fuera de ella: no es del que se abra detrás.
void TestBlockEditing::codeBelowAQuotedItemStaysOut()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    load(stack->editor(), QStringLiteral("- cc\n\n  ```\n  cod\n  ```\n\n- fin"));
    place(stack->editor(), QStringLiteral("cc"), true);
    stack->format()->toggleBlockquote();
    QTest::keyClick(stack->editor(), Qt::Key_Return);
    QCOMPARE(saved(stack->editor()), QStringLiteral("> - cc\n> -\n\n```\ncod\n```\n\n- fin"));
}

// Un elemento vacío con un párrafo de solo blancos detrás no se une al texto del de encima.
void TestBlockEditing::emptyItemAboveBlanksStaysAnItem()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    load(stack->editor(), QStringLiteral("- uno\n  1. bb\n\n     par"));
    for (const QString &word : {QStringLiteral("bb"), QStringLiteral("par")}) {
        select(stack->editor(), word, word);
        QTest::keyClick(stack->editor(), Qt::Key_Delete);
    }
    QTest::keyClick(stack->editor(), Qt::Key_Tab);
    QCOMPARE(saved(stack->editor()).trimmed(), QStringLiteral("- uno\n\n  1."));
}

void TestBlockEditing::quotingAnItemKeepsTheListsApart_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("word");
    QTest::addColumn<QString>("out");
    QTest::newRow("con una sublista") << "1. a\n   1. s1\n   2. s2\n2. b\n3. d" << "a"
                                      << "> 1.  a\n\n1.  s1\n2.  s2\n\n1)  b\n2)  d";
    QTest::newRow("de viñetas, con una sublista") << "- a\n  1. s1\n  2. s2\n\n1. b\n2. d" << "a"
                                                  << "> - a\n\n1.  s1\n2.  s2\n\n1)  b\n2)  d";
    QTest::newRow("de una sublista") << "- a\n  1. s1\n  2. s2\n\n1. b\n2. d" << "s1"
                                     << "- a\n\n> 1.  s1\n\n1.  s2\n\n1)  b\n2)  d";
}

// La sublista que se queda sin su elemento, que pasa a una cita, no se une a la lista que sigue.
void TestBlockEditing::quotingAnItemKeepsTheListsApart()
{
    QFETCH(QString, md);
    QFETCH(QString, word);
    QFETCH(QString, out);
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    load(stack->editor(), md);
    place(stack->editor(), word);
    stack->format()->toggleBlockquote();
    QCOMPARE(saved(stack->editor()), out);
    // Al reabrirlo, la línea en blanco tras la lista citada se escribe dentro de la cita.
    load(stack->editor(), out);
    const qsizetype last = out.lastIndexOf(QLatin1Char('>'));
    const qsizetype blank = out.indexOf(QStringLiteral("\n\n"), last) + 1;
    QCOMPARE(saved(stack->editor()), QString(out).insert(blank, QStringLiteral("> ")));
}

// Al quitar la cita de un aviso con una tabla y volver a ponerla, los párrafos ya no llevan su color: lo
// que salga de la raya tampoco.
void TestBlockEditing::requotedRuleLooksLikeTheRest()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    QTextEdit *editor = stack->editor();
    load(editor, QStringLiteral("> [!WARNING]\n> x\n>\n> | a |\n> |---|\n> | b |\n>\n> ---\n>\n> fin\n"));
    for (int i = 0; i < 2; ++i) {
        editor->selectAll();
        stack->format()->toggleBlockquote();
    }
    const QTextBlock rule = editor->document()->lastBlock().previous();
    QVERIFY(rule.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth));
    editor->setTextCursor(QTextCursor(rule));
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClicks(editor, QStringLiteral("n"));
    const QTextBlock typed = editor->textCursor().block();
    QCOMPARE(typed.text(), QStringLiteral("n"));
    QCOMPARE(typed.blockFormat().intProperty(QTextFormat::BlockQuoteLevel), 1);
    QCOMPARE(typed.blockFormat().background(),
             editor->document()->lastBlock().blockFormat().background());
}

void TestBlockEditing::textOnARuleCountsAsAChange()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("par\n\n---\n\nfin\n");
    file.close();
    QTextEdit editor;
    DocumentIo io(&editor);
    QString error;
    QVERIFY2(io.load(path, &error), qPrintable(error));
    QVERIFY(!io.isModified());
    QTextCursor(editor.document()->firstBlock().next()).insertText(QStringLiteral("hola"));
    QVERIFY(io.isModified());
}

// Una celda no puede llevar bloques: lo que se pegue o inserte en ella queda como texto en línea.
void TestBlockEditing::onlyTextGoesIntoACell_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("markdown");
    QTest::addColumn<QString>("cell");
    QTest::newRow("tabla de una web")
        << "<table><tr><td>a</td><td><b>b</b></td></tr><tr><td>1</td><td><b>2</b></td></tr></table>"
        << QString() << "a b 1 **2**";
    QTest::newRow("lista de una web") << "<ul><li>a</li><li>b</li></ul>" << QString() << "a b";
    QTest::newRow("título de una web") << "<h2>a</h2>" << QString() << "a";
    QTest::newRow("varios párrafos") << "<p>a</p><p><i>b</i></p>" << QString() << "a *b*";
    QTest::newRow("snippet con una lista") << QString() << "- a\n- b\n" << "a b";
    QTest::newRow("snippet con una tabla") << QString() << "|a|b|\n|-|-|\n|1|2|\n" << "a b 1 2";
}

void TestBlockEditing::onlyTextGoesIntoACell()
{
    QFETCH(QString, html);
    QFETCH(QString, markdown);
    QFETCH(QString, cell);
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    load(stack->editor(), QStringLiteral("|z|y|\n|---|---|\n|uno|importante|\n|dos|tres|\n"));
    QTextCursor c = stack->editor()->document()->find(QStringLiteral("uno"));
    stack->editor()->setTextCursor(c);  // se sustituye lo seleccionado
    if (markdown.isEmpty()) {
        auto *mime = new QMimeData;
        mime->setHtml(html);
        QApplication::clipboard()->setMimeData(mime);
        stack->editor()->paste();
    } else {
        stack->insertMarkdown(markdown);
    }
    const QString md = saved(stack->editor());
    QVERIFY2(md.contains(QRegularExpression(QStringLiteral("\\n\\|%1 *\\|importante *\\|\\n\\|dos")
                                                .arg(QRegularExpression::escape(cell)))),
             qPrintable(md));
    load(stack->editor(), md);
    QCOMPARE(cells(stack->editor()).size(), 6);
}

void TestBlockEditing::copiedRowPastedInACell()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    FocusEditor *editor = stack->editor();
    load(editor, QStringLiteral("|z|y|\n|---|---|\n|uno|*x*|\n|dos|tres|\n\n- a $x^2$\n- b\n"));
    QTextCursor c = editor->document()->find(QStringLiteral("uno"));
    c.setPosition(c.currentTable()->cellAt(1, 0).firstPosition());
    c.setPosition(c.currentTable()->cellAt(1, 1).lastPosition(), QTextCursor::KeepAnchor);
    editor->setTextCursor(c);
    editor->copy();
    place(editor, QStringLiteral("dos"), true);
    editor->paste();
    const QString md = saved(editor);
    QVERIFY2(md.contains(QStringLiteral("|dosuno *x*|tres")), qPrintable(md));
    QCOMPARE(QTextCursor(editor->document()->find(QStringLiteral("tres"))).currentTable()->rows(), 3);

    // Una lista con una fórmula, que viaja en un formato propio.
    place(editor, QStringLiteral("a "));
    c = editor->textCursor();
    c.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
    editor->setTextCursor(c);
    editor->copy();
    place(editor, QStringLiteral("tres"), true);
    editor->paste();
    QVERIFY2(saved(editor).contains(QStringLiteral("|tresa $x^2$ b|")), qPrintable(saved(editor)));
}

void TestBlockEditing::blocksAreRefusedInACell()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    const QString md = QStringLiteral("# t\n\n|z|y|\n|---|---|\n|uno|dos|");
    load(stack->editor(), md);
    place(stack->editor(), QStringLiteral("uno"));
    const QString before = saved(stack->editor());
    QApplication::clipboard()->setText(QStringLiteral("a\tb\n1\t2"));
    int warnings = 0;
    const auto closing = [&](const std::function<void()> &order) {
        QTimer timer;
        connect(&timer, &QTimer::timeout, this, [&] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                ++warnings;
                box->accept();
            }
        });
        timer.start(10);
        order();
    };
    closing([&] { stack->insert()->insertHorizontalRule(); });
    closing([&] { stack->insert()->insertAdmonition(QStringLiteral("NOTE")); });
    closing([&] { stack->insert()->insertTableOfContents(); });
    closing([&] {
        const QList<QAction *> actions = w.findChildren<QAction *>();
        for (QAction *action : actions)
            if (action->text() == QLatin1String("Tabla desde el portapapeles"))
                action->trigger();
    });
    QCOMPARE(warnings, 4);
    QCOMPARE(saved(stack->editor()), before);
}

void TestBlockEditing::imageNames_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("almohadilla") << "foto#1.png";
    QTest::newRow("interrogación") << "q?.png";
    QTest::newRow("porcentaje con cifras") << "a%20b.png";
    QTest::newRow("porcentaje") << "100%.png";
    QTest::newRow("espacios y paréntesis") << "a b (1)#2.png";
}

void TestBlockEditing::imageNames()
{
    QFETCH(QString, name);
    QTemporaryDir dir;
    QImage image(8, 8, QImage::Format_RGB32);
    image.fill(Qt::red);
    if (!image.save(dir.filePath(name), "PNG"))
        QSKIP("El sistema no admite ese nombre de archivo");
    FocusEditor editor;  // en Windows, el de Qt no lee una ruta entera con un `%23`
    editor.document()->setBaseUrl(QUrl::fromLocalFile(dir.path() + QLatin1Char('/')));
    for (const QString &path : {name, dir.filePath(name)}) {
        load(&editor, mdrender::imageMarkdown(mdrender::encodedPath(path), QStringLiteral("a")));
        const QTextImageFormat format =
            editor.document()->firstBlock().begin().fragment().charFormat().toImageFormat();
        QVERIFY(format.isValid());
        const QVariant loaded =
            editor.document()->resource(QTextDocument::ImageResource, QUrl(format.name()));
        QVERIFY2(loaded.isValid()
                     && (loaded.typeId() != QMetaType::QByteArray || !loaded.toByteArray().isEmpty()),
                 qPrintable(format.name()));
        // Al imprimir y exportar se lee de la copia.
        const std::unique_ptr<QTextDocument> clone(mdexport::cloneForExport(editor.document()));
        QVERIFY2(!mdexport::decodedImage(format.name(), clone.get()).isNull(), qPrintable(format.name()));
        QVERIFY2(!mdexport::localFileFor(format.name(), clone->baseUrl()).isEmpty(),
                 qPrintable(format.name()));
        const QString md = saved(&editor);
        load(&editor, md);
        QCOMPARE(saved(&editor), md);
    }
}

// Sin texto alternativo se pone el nombre del archivo, y no su dirección.
void TestBlockEditing::insertedImageIsNamedAfterItsFile()
{
    QTemporaryDir dir;
    QImage image(8, 8, QImage::Format_RGB32);
    image.fill(Qt::red);
    const QString path = dir.filePath(QStringLiteral("a 100%#1.png"));
    QVERIFY(image.save(path, "PNG"));
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    QTimer timer;
    connect(&timer, &QTimer::timeout, this, [&] {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dialog)
            return;
        const QList<QLineEdit *> fields = dialog->findChildren<QLineEdit *>();
        for (QLineEdit *field : fields)
            field->setText(field == fields.last() ? path : QString());
        dialog->accept();
    });
    timer.start(10);
    stack->insert()->insertImage();
    const QString md = saved(stack->editor()).trimmed();
    QVERIFY2(md.startsWith(QStringLiteral("![a 100%#1](<")), qPrintable(md));
    QVERIFY2(md.endsWith(QStringLiteral("/a 100%25%231.png>)")), qPrintable(md));
}

// Las órdenes de Formato, desde su acción: una selección (o el cursor, sin `to`) y las órdenes que se
// dan, o lo que se teclea si no hay ninguna que se llame así.
void TestBlockEditing::formats_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("from");  // con `$` al final, el cursor va detrás; vacío, todo
    QTest::addColumn<QString>("to");
    QTest::addColumn<QStringList>("orders");
    QTest::addColumn<QString>("out");
    const auto row = [](const char *name, const char *md, const char *from, const char *to,
                        const QStringList &orders, const char *out) {
        QTest::newRow(name) << QString::fromUtf8(md) << QString::fromUtf8(from)
                            << QString::fromUtf8(to) << orders << QString::fromUtf8(out);
    };
    const QString bold = QStringLiteral("Negrita");
    const QString h2 = QStringLiteral("H2");
    const QString bullets = QStringLiteral("Lista de viñetas");
    const QString numbers = QStringLiteral("Lista numerada");
    const QString tasks = QStringLiteral("Lista de tareas");
    const QString quote = QStringLiteral("❝ Cita");
    const QString code = QStringLiteral("Bloque");
    const QString indent = QStringLiteral("Aumentar sangría");
    const QString outdent = QStringLiteral("Disminuir sangría");

    // El código
    const char *py = "ini\n\n```py\ncod\nmas\ntres\n```\nfin";
    for (const QString &order : {bold, h2, bullets, numbers, tasks, QStringLiteral("Superíndice"),
                                 QStringLiteral("Resaltar"), QStringLiteral("# "),
                                 QStringLiteral("> ")}) {
        const bool typed = order.endsWith(QLatin1Char(' '));
        const QByteArray name = "código: " + order.toUtf8();
        row(name.constData(), py, "mas", typed ? "" : "mas", {order},
            typed ? QByteArray(py).replace("mas", order.toUtf8() + "mas").constData() : py);
    }
    row("negrita con código en medio", py, "ini", "fin", {bold},
        "**ini**\n\n```py\ncod\nmas\ntres\n```\n**fin**");
    row("encabezado con código en medio", py, "ini", "fin", {h2},
        "## ini\n\n```py\ncod\nmas\ntres\n```\n## fin");
    row("párrafo con formato unido al código",
        "```\ncod\n```\npar **n** `c` [u](http://e.com) ~~t~~ x^2^ $x^2$", "par", "", {"\b"},
        "```\ncodpar n c u t x2 $x^2$\n```");
    row("encabezado unido al código", "```\ncod\n```\n## par", "par", "", {"\b"},
        "```\ncodpar\n```");
    row("cita en una línea del código", py, "mas", "", {quote},
        "ini\n\n> ```py\n> cod\n> mas\n> tres\n> ```\nfin");
    row("cita en un código sangrado", "ini\n\n    cod\n    mas\n\nfin", "mas", "", {quote},
        "ini\n\n> ```\n> cod\n> mas\n> ```\nfin");

    // Apagar un formato detrás de una palabra
    row("negrita", "hola ", "hola$", "", {" ", bold, "mundo", bold, " fin"}, "hola **mundo** fin");
    row("cursiva", "hola ", "hola$", "", {" ", "Cursiva", "mundo feliz", "Cursiva", " fin"},
        "hola *mundo feliz* fin");
    row("código en línea", "hola ", "hola$", "", {" ", "Código", "mundo", "Código", " fin"},
        "hola `mundo` fin");
    row("superíndice", "hola ", "hola$", "", {" ", "Superíndice", "mundo", "Superíndice", " fin"},
        "hola ^mundo^ fin");
    const QString super = QStringLiteral("Superíndice");
    const QString subscript = QStringLiteral("Subíndice");
    const QString strike = QStringLiteral("Tachado");
    row("superíndice con su espacio", "uno dos", "uno ", "", {"SEL", super}, "^uno^ dos");
    row("subíndice con su espacio", "uno dos", "uno ", "", {"SEL", subscript}, "~uno~ dos");
    row("subíndice de varias palabras", "uno dos", "", "", {subscript, bold}, "**~uno~ ~dos~**");
    row("superíndice en un enlace", "[uno dos](u)", "", "", {super}, "[^uno^ ^dos^](u)");
    row("escribir un espacio en un superíndice", "x^2^", "2$", "", {" - z"}, "x^2^ ^-^ ^z^");
    // Las tres `~` seguidas serían una valla, o texto: el que se queda es el subíndice.
    row("subíndice y tachado", "tres", "", "", {subscript, strike}, "~tres~");
    row("tachado y subíndice", "uno tres", "tres", "", {"SEL", strike, subscript}, "uno ~tres~");
    row("tachado que acaba en un subíndice", "ab H~2~ c", "", "", {strike}, "~~ab H~2~ c~~");
    row("tachado junto a un subíndice", "Ho~2~", "Ho", "", {"SEL", strike}, "~~H~~o~2~");
    row("tachado, negrita y subíndice", "a ~b~", "", "", {strike, bold}, "**~~a~~ ~b~**");
    row("subíndice en un enlace y lo que lo sigue", "[uno](u)x dos", "unox", "", {"SEL", subscript},
        "[~uno~](u)~x~ dos");
    row("subíndice en un enlace y su coma", "[uno](u), dos", "uno,", "", {"SEL", subscript},
        "[~uno~](u)~,~ dos");
    row("subíndice que acaba en un enlace", "x[uno](u) dos", "xuno", "", {"SEL", subscript},
        "~x~[~uno~](u) dos");
    row("subíndice y tachado en un enlace", "[uno dos](u) tres", "uno", "dos tres",
        {"SEL", subscript, "SELTO", strike}, "[~uno~ ~~dos~~](u) ~~tres~~");
    row("superíndice y tachado", "tres", "", "", {super, strike}, "~~^tres^~~");
    // Una referencia a una nota no se parte
    const char *note = "uno[^1] dos\n\n[^1]: n";
    row("negrita en una nota pegada", note, "[^1]", "", {"SEL", bold}, note);
    row("cursiva en una nota pegada", note, "[^1]", "", {"SEL", "Cursiva"}, note);
    row("negrita en media nota", "uno [^12] dos\n\n[^12]: n", "^1", "", {"SEL", bold},
        "uno [^12] dos\n\n[^12]: n");
    row("negrita en una nota pegada, con marcas en el nombre", "uno[^_a_] dos\n\n[^_a_]: n", "[^a]", "",
        {"SEL", bold}, "uno[^_a_] dos\n\n[^_a_]: n");
    row("negrita desde una nota con marcas en el nombre", "uno[^_a_] dos\n\n[^_a_]: n", "[^a] dos", "",
        {"SEL", bold}, "uno[^_a_] **dos**\n\n[^_a_]: n");
    row("negrita hasta una nota con marcas en el nombre", "uno[^_a_] dos\n\n[^_a_]: n", "uno[^a]", "",
        {"SEL", bold}, "**uno[^_a_]** dos\n\n[^_a_]: n");
    row("negrita en una nota suelta", "uno [^1] dos\n\n[^1]: n", "[^1]", "", {"SEL", bold},
        "uno **[^1]** dos\n\n[^1]: n");
    row("nota con la negrita puesta", "uno", "uno$", "", {bold, "Nota al pie", "n"}, "uno[^1]\n\n[^1]: n");
    row("dentro de la palabra", "uno dos", "os", "", {bold}, "uno **dos**");

    // Encabezados
    row("encabezado con negrita", "par **neg** *cur*", "par", "", {h2}, "## par **neg** *cur*");
    row("poner y quitar", "par **neg $x$ b** *cur*", "par", "", {h2, h2}, "par **neg $x$ b** *cur*");
    row("quitar uno del archivo", "## par **neg** fin", "par", "", {h2}, "par **neg** fin");
    row("promover varios", "## a\n\npar\n\n### b", "a", "b", {"Promover encabezado"},
        "# a\n\npar\n\n## b");
    row("degradar varios", "## a\n\n### b\n\npar", "a", "par", {"Degradar encabezado"},
        "### a\n\n#### b\n\npar");
    row("tarea en un encabezado", "## Dos **n**", "Dos", "", {tasks}, "- [ ] Dos **n**");
    row("encabezado en una tarea", "- [x] dos", "dos", "", {h2}, "- ## dos");
    row("escribir tras poner y quitar", "hola", "hola$", "", {h2, h2, " mas"}, "hola mas");
    row("escribir tras cambiar y quitar", "hola mundo", "undo", "", {h2, "H3", "H3", "XX"},
        "hola mXXundo");
    row("escribir en una tarea que era encabezado", "hola", "hola$", "", {h2, tasks, " mas"},
        "- [ ] hola mas");
    row("escribir tras quitar uno en negrita", "**hola**", "hola$", "", {h2, h2, " mas"},
        "**hola mas**");
    row("la negrita elegida antes de la tarea", "hola ", "hola$", "", {" ", bold, tasks, "mas"},
        "- [ ] hola **mas**");
    const char *withTable = "par\n\n|a|b|\n|---|---|\n|c|d|\n\nfin";
    row("encabezado con una tabla en medio", withTable, "par", "fin", {h2},
        "## par\n\n\n|a|b|\n|---|---|\n|c|d|\n\n## fin");
    row("viñetas con una tabla en medio", withTable, "par", "fin", {bullets},
        "- par\n\n\n|a|b|\n|---|---|\n|c|d|\n\n- fin");
    row("viñetas con una tabla delante", "|a|b|\n|---|---|\n|c|d|\n\nfin", "", "", {bullets},
        "|a|b|\n|---|---|\n|c|d|\n\n- fin");
    row("tareas con una tabla en medio", withTable, "par", "fin", {tasks},
        "- [ ] par\n\n\n|a|b|\n|---|---|\n|c|d|\n\n- [ ] fin");

    // Listas
    row("tareas en bloques distintos", "par\n\n## Tit\n\n> cita", "par", "cita", {tasks},
        "- [ ] par\n- [ ] Tit\n\n> - [ ] cita\n>");
    row("quitar la lista de bloques distintos", "## H\n\n> cita\n\n- uno", "H", "uno", {bullets},
        "## H\n\n> cita\n\nuno");
    const char *nested = "- uno\n- dos\n  - tres\n- cuatro";
    row("numerar una lista anidada", nested, "uno", "cuatro", {numbers},
        "1.  uno\n2.  dos\n    1.  tres\n3.  cuatro");
    row("tareas en una lista anidada", nested, "uno", "cuatro", {tasks},
        "- [ ] uno\n- [ ] dos\n  - [ ] tres\n- [ ] cuatro");
    row("tareas en una numerada y un párrafo", "par\n\n1. uno", "par", "uno", {tasks},
        "- [ ] par\n1.  [ ] uno");
    row("numerar con un segundo párrafo", "- uno\n\n  seg\n- dos", "uno", "dos", {numbers},
        "1.  uno\n\n    seg\n\n2.  dos");
    row("viñetas en unas tareas", "- [x] uno\n- [ ] dos", "uno", "dos", {bullets}, "- uno\n- dos");
    row("viñetas en unas tareas con asterisco", "* [x] uno\n* [ ] dos", "uno", "dos", {bullets},
        "- uno\n- dos");
    row("viñetas en unas tareas numeradas", "1. [x] uno\n2. [ ] dos", "uno", "dos", {bullets},
        "- uno\n- dos");
    row("viñetas en una tarea con un más", "+ [x] uno", "uno", "", {bullets}, "- uno");
    const char *afterDone = "- [x] hecha\n\npar\n\notro";
    row("tarea tras una hecha", afterDone, "par", "", {tasks}, "- [x] hecha\n- [ ] par\n\notro");
    row("tarea más abajo de una hecha", afterDone, "otro", "", {tasks},
        "- [x] hecha\n\npar\n\n- [ ] otro");
    row("viñetas tras una hecha", afterDone, "par", "", {bullets}, "- [x] hecha\n- par\n\notro");
    row("lista al teclear tras una hecha", afterDone, "par", "", {"- "},
        "- [x] hecha\n- par\n\notro");
    row("numerada tras una hecha", afterDone, "par", "", {numbers},
        "- [x] hecha\n1.  par\n\notro");
    row("tarea en lo que se sacó de la lista", "- [x] uno", "uno", "", {"\b", tasks}, "- [ ] uno");
    row("sangrar una lista anidada", nested, "dos", "cuatro", {indent},
        "- uno\n  - dos\n    - tres\n  - cuatro");
    row("disminuir una lista anidada", nested, "uno", "cuatro", {outdent}, nested);
    row("sangrar el primero", "- uno\n- dos", "uno", "", {indent}, "- uno\n- dos");
    row("sangrar la lista entera", "- uno\n- dos", "uno", "dos", {indent}, "- uno\n- dos");

    // Citas y código
    row("citar un elemento de en medio", "- uno\n- dos\n- tres", "dos", "", {quote},
        "- uno\n\n> - dos\n>\n- tres");
    row("citar una lista tras un párrafo", "par\n\n- uno\n- dos", "uno", "dos", {quote},
        "par\n\n> - uno\n> - dos\n>");
    row("citar un encabezado", "par\n\n## Tit\n\nfin", "Tit", "", {quote},
        "par\n\n> ## Tit\n\nfin");
    row("quitar la cita de un código", "par\n\n> ```c\n> cod\n> ```\n\nfin", "cod", "", {quote},
        "par\n\n```c\ncod\n```\nfin");
    row("código con una fórmula y una imagen", "dos **n** $x^2$ $\\frac{a}{b}$ ![alt](x.png) y", "dos",
        "", {code}, "```\ndos n $x^2$ $\\frac{a}{b}$ ![alt](x.png) y\n```");
    row("código con una valla y un tabulador", "a\tb ``` c", "a", "", {code},
        "```\na\tb ``` c\n```");

    // Código en línea sobre un texto que ya lo lleva, y lo que no puede ir en un superíndice
    const QString span = QStringLiteral("Código");
    row("código sobre código", "- Ejecuta `make` ahora", "", "", {span}, "- `Ejecuta make ahora`");
    row("código en la letra de al lado", "Ver `a`x fin", "x", "x", {span}, "Ver `ax` fin");
    row("código sobre código, en una celda", "|x|\n|---|\n|usa `a\\|b` ya|", "usa", "ya", {span},
        "|x         |\n|---|\n|`usa a\\|b ya`|");
    row("código sobre una nota", "ver [^1] ya\n\n[^1]: n", "ver", "ya", {span}, "`ver [^1] ya`\n\n[^1]: n");
    row("código sobre un superíndice", "x^2^ y", "", "", {span}, "`x2 y`");
    row("superíndice sobre código", "Usa `make` siempre", "", "", {super}, "^Usa^ `make` ^siempre^");
    row("subíndice sobre código", "Usa `make` siempre", "", "", {QStringLiteral("Subíndice")},
        "~Usa~ `make` ~siempre~");
    row("superíndice sobre código, dos veces", "Usa `make` siempre", "Usa", "siempre", {super, super}, "Usa `make` siempre");
    row("superíndice sobre un ancla", "## T <a id=\"y\"></a>", "", "", {super}, "## ^T^ <a id=\"y\"></a>");
    row("superíndice sobre una imagen, una fórmula y una nota", "a ![i](i.png) $x^2$ [^1] b\n\n[^1]: n", "a", "b",
        {super}, "^a^ ![i](i.png) $x^2$ [^1] ^b^\n\n[^1]: n");
    row("superíndice sobre el rótulo de una nota", "x [^1]\n\n[^1]: n", "]:", "n", {super}, "x [^1]\n\n[^1]: ^n^");
    row("superíndice sobre una etiqueta", "a <kbd>b</kbd> <i class=\"c\">d</i>", "", "", {super},
        "^a^ ^<kbd>b</kbd>^ <i class=\"c\">^d</i>^");

    // Celdas
    const char *table = "|a  |b|\n|---|---|\n|c|d|";
    for (const QString &order : {code, h2, bullets, numbers, tasks}) {
        const QByteArray name = "celda: " + order.toUtf8();
        row(name.constData(), table, "c", "", {order}, "|a|b|\n|---|---|\n|c|d|");
    }
    // Al cargar se anota que el enlace no iba en la cursiva de al lado, y la orden manda más.
    const QString underline = QStringLiteral("Subrayado");
    row("subrayado de un párrafo con un enlace pegado a otro", "_Ver_[guía](a.md) y", "", "", {underline},
        "_Ver[guía](a.md) y_");
    row("subrayado quitado de un párrafo con un enlace", "_Ver [guía](a.md) y_", "", "", {underline},
        "Ver [guía](a.md) y");
    row("subrayado de unas celdas con un enlace", "|_a_[b](c)|d|\n|---|---|\n|e|f|", "a", "d", {underline},
        "|_a[b](c)_|_d_|\n|---|---|\n|e |f|");
    row("celda: cita al teclear", table, "c", "", {"> "}, "|a  |b|\n|---|---|\n|\\> c|d|");
    row("celda: lista al teclear", table, "c", "", {"- "}, "|a  |b|\n|---|---|\n|\\- c|d|");
}

void TestBlockEditing::formats()
{
    QFETCH(QString, md);
    QFETCH(QString, from);
    QFETCH(QString, to);
    QFETCH(QStringList, orders);
    QFETCH(QString, out);
    MainWindow w;
    FocusEditor *editor = w.findChild<EditorStack *>()->editor();
    load(editor, md);
    if (from.isEmpty())
        editor->selectAll();
    else if (!to.isEmpty())
        select(editor, from, to);
    else
        place(editor, from.endsWith(QLatin1Char('$')) ? from.chopped(1) : from,
              from.endsWith(QLatin1Char('$')));
    for (const QString &order : std::as_const(orders)) {
        if (QAction *a = action(w, order))
            a->trigger();
        else if (order == QLatin1String("SEL"))  // `from`, seleccionado
            select(editor, from, from);
        else if (order == QLatin1String("SELTO"))  // y `to`
            select(editor, to, to);
        else if (order == QLatin1String("\b"))
            QTest::keyClick(editor, Qt::Key_Backspace);
        else
            QTest::keyClicks(editor, order);
    }
    // Las líneas vacías de una cita llevan un espacio, y la tabla empieza tras una línea en blanco.
    const auto clean = [](QString text) {
        return text.replace(QLatin1String("> \n"), QLatin1String(">\n")).trimmed();
    };
    const QString result = saved(editor);
    QCOMPARE(clean(result), out);
    load(editor, result);
    QCOMPARE(saved(editor), result);
}

void TestBlockEditing::undoesAFormatInOneStep()
{
    MainWindow w;
    FocusEditor *editor = w.findChild<EditorStack *>()->editor();
    load(editor, QStringLiteral("_Ver_[guía](a.md) y"));
    editor->document()->clearUndoRedoStacks();
    editor->selectAll();
    action(w, QStringLiteral("Subrayado"))->trigger();
    editor->undo();
    QCOMPARE(saved(editor), QStringLiteral("_Ver_[guía](a.md) y"));
    editor->redo();
    QCOMPARE(saved(editor), QStringLiteral("_Ver[guía](a.md) y_"));
    QCOMPARE(editor->textCursor().position(), 9);
    for (const char *order : {"Negrita", "H2", "Lista de tareas"}) {
        load(editor, QStringLiteral("uno **dos** tres"));
        editor->document()->clearUndoRedoStacks();
        const QString before = saved(editor);
        select(editor, QStringLiteral("uno"), QStringLiteral("uno"));
        action(w, QString::fromUtf8(order))->trigger();
        QVERIFY(saved(editor) != before);
        editor->undo();
        QCOMPARE(saved(editor), before);
    }
}

void TestBlockEditing::ordersThatDoNotFitAreOff()
{
    MainWindow w;
    FocusEditor *editor = w.findChild<EditorStack *>()->editor();
    load(editor, QStringLiteral("par\n\n```\ncod\n```\n\n|a|b|\n|-|-|\n|c|d|\n"));
    const auto enabled = [&](const char *name) {
        return action(w, QString::fromUtf8(name))->isEnabled();
    };
    const auto inlines = {"Negrita", "Código", "Enlace", "Enlace...", "Resaltar", "Superíndice",
                          "Subíndice"};
    const auto blocks = {"H1", "H6", "Lista de viñetas", "Lista numerada", "Lista de tareas"};
    place(editor, QStringLiteral("cod"));
    for (const char *name : inlines)
        QVERIFY2(!enabled(name), name);
    for (const char *name : blocks)
        QVERIFY2(!enabled(name), name);
    QVERIFY(enabled("Bloque") && enabled("❝ Cita"));
    QTextCursor cell(editor->document());
    cell.movePosition(QTextCursor::End);
    while (!cell.currentTable())
        QVERIFY(cell.movePosition(QTextCursor::PreviousCharacter));
    editor->setTextCursor(cell);
    for (const char *name : inlines)
        QVERIFY2(enabled(name), name);
    for (const char *name : blocks)
        QVERIFY2(!enabled(name), name);
    QVERIFY(!enabled("Bloque") && enabled("❝ Cita"));
    place(editor, QStringLiteral("par"));
    for (const char *name : inlines)
        QVERIFY2(enabled(name), name);
    for (const char *name : blocks)
        QVERIFY2(enabled(name), name);

    // En la vista dividida, al ponerse al día el panel sin foco no vuelven a estar activas.
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    SplitViewController *split = w.findChild<EditorStack *>()->split();
    action(w, QStringLiteral("Vista dividida"))->trigger();
    split->sourceEditor()->setFocus();
    QTRY_VERIFY(split->sourceEditor()->hasFocus());
    QVERIFY(!enabled("Bloque"));
    place(editor, QStringLiteral("cod"));
    QVERIFY(!enabled("Bloque") && !enabled("Negrita"));
}

// En el código, una dirección sustituye a lo seleccionado en vez de hacer de ello un enlace.
void TestBlockEditing::pastesAnAddressInCode()
{
    MainWindow w;
    FocusEditor *editor = w.findChild<EditorStack *>()->editor();
    load(editor, QStringLiteral("par\n\n```\ncod x\n```\n\n    sangrado y"));
    QApplication::clipboard()->setText(QStringLiteral("http://e.com/a"));
    for (const char *text : {"cod", "sangrado"}) {
        select(editor, QString::fromUtf8(text), QString::fromUtf8(text));
        editor->paste();
    }
    const QString md = saved(editor);
    QVERIFY2(md.contains(QStringLiteral("```\nhttp://e.com/a x\n```")), qPrintable(md));
    QVERIFY2(md.contains(QStringLiteral("    http://e.com/a y")), qPrintable(md));
}

void TestBlockEditing::languageCannotBreakTheFence()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    for (const char *typed : {"```js", "j`s", " js "}) {
        load(stack->editor(), QStringLiteral("```\ncod\n```\n# fin"));
        place(stack->editor(), QStringLiteral("cod"));
        QTimer::singleShot(0, this, [typed] {
            auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            dialog->setTextValue(QString::fromUtf8(typed));
            dialog->accept();
        });
        stack->format()->setCodeLanguage();
        QCOMPARE(saved(stack->editor()), QStringLiteral("```js\ncod\n```\n# fin"));
    }
}

void TestBlockEditing::insertedMarkdownLosesNothing()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    load(stack->editor(), QStringLiteral("antes:\n"));
    stack->editor()->moveCursor(QTextCursor::End);
    stack->insertMarkdown(QStringLiteral("<kbd>Ctrl</kbd> y List<int> con $x^2$ fin"));
    QCOMPARE(saved(stack->editor()), QStringLiteral("antes:<kbd>Ctrl</kbd> y List<int> con $x^2$ fin"));
}

void TestBlockEditing::insertedBlocksKeepTheirKind_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<int>("at");
    QTest::addColumn<QString>("inserted");
    QTest::addColumn<QString>("after");
    const QString text = QStringLiteral("uno dos\n");
    QTest::newRow("título al final") << text << 7 << "## a" << "uno dos\n\n## a";
    QTest::newRow("título en medio") << text << 3 << "## a" << "uno\n\n## a\n\ndos";
    QTest::newRow("título al principio") << text << 0 << "## a" << "## a\n\nuno dos";
    QTest::newRow("título y párrafo") << text << 7 << "# T\n\np" << "uno dos\n\n# T\n\np";
    QTest::newRow("título y lista") << text << 7 << "# T\n\n- a\n\n> c" << "uno dos\n\n# T\n\n- a\n\n> c";
    QTest::newRow("párrafo y título") << text << 7 << "p\n\n# T" << "uno dosp\n\n# T";
    QTest::newRow("cita") << text << 7 << "> a\n> b" << "uno dos\n\n> a b";
    QTest::newRow("código") << text << 7 << "```py\na\nb\n```" << "uno dos\n\n```py\na\nb\n```";
    QTest::newRow("aviso") << text << 7 << "> [!NOTE]\n> hola" << "uno dos\n\n> [!NOTE]\n> hola";
    QTest::newRow("html") << text << 7 << "<div>\na\n</div>" << "uno dos\n\n<div>\na\n</div>";
    QTest::newRow("lista tras un texto") << text << 7 << "- a\n- b" << "uno dos\n\n- a\n- b";
    QTest::newRow("lista en una lista") << "- uno\n" << 3 << "- a\n- b" << "- uno\n- a\n- b";
    QTest::newRow("nota") << text << 7 << "a[^1]\n\n[^1]: nota" << "uno dosa[^1]\n\n[^1]: nota";
    QTest::newRow("fórmula") << text << 7 << "$\\alpha_1$ H~2~O x^2^" << "uno dos$\\alpha_1$ H~2~O x^2^";

    // Al principio de un párrafo que ya es algo, o en uno vacío.
    const QString code = QStringLiteral("```py\na\nb\n```");
    const QString note = QStringLiteral("> [!NOTE]\n> hola");
    const QString title = QStringLiteral("uno\n\n# dos\n");
    QTest::newRow("raya ante un título") << title << 4 << "---" << "uno\n\n- - -\n# dos";
    QTest::newRow("cita ante un título") << title << 4 << "> a" << "uno\n\n> a\n\n# dos";
    QTest::newRow("código ante el título de un elemento")
        << "- # uno\n- dos\n" << 0 << code << "- ```py\n  a\n  b\n  ```\n- # uno\n- dos";
    QTest::newRow("texto dentro de una fórmula") << "fin $a+b$ z\n" << 5 << "q" << "fin $a+b$q z";
    QTest::newRow("lista dentro de una fórmula") << "fin $a+b$ z\n" << 5 << "- q"
                                                 << "fin $a+b$\n\n- q\n\nz";
    QTest::newRow("aviso ante un título") << title << 4 << note << "uno\n\n> [!NOTE]\n> hola\n\n# dos";
    QTest::newRow("lista ante un título") << title << 4 << "- a\n- b" << "uno\n\n- a\n- b\n\n# dos";
    QTest::newRow("html ante un título") << title << 4 << "<div>\na\n</div>"
                                         << "uno\n\n<div>\na\n</div>\n\n# dos";
    QTest::newRow("párrafos en un título") << title << 5 << "p\n\nq" << "uno\n\n# dp\n\nq\n\n# os";
    QTest::newRow("código ante una cita") << "uno\n\n> dos\n" << 4 << code
                                          << "uno\n\n> ```py\n> a\n> b\n> ```\n> dos";
    QTest::newRow("código ante un elemento") << "- uno\n- dos\n" << 4 << code
                                             << "- uno\n- ```py\n  a\n  b\n  ```\n- dos";
    QTest::newRow("aviso ante un elemento") << "- uno\n- dos\n" << 4 << note
                                            << "- uno\n- > [!NOTE]\n  > hola\n\n- dos";
    QTest::newRow("código en un elemento vacío") << "- uno\n-\n" << 4 << code
                                                 << "- uno\n- ```py\n  a\n  b\n  ```";

    // Delante o detrás de un bloque de HTML no es parte de él; en medio, sí.
    const QString note2 = QStringLiteral("<!-- a -->\n\nfin\n");
    const QString table = QStringLiteral("|a|b|\n|---|---|\n|1|2|");
    QTest::newRow("lista ante un comentario") << note2 << 0 << "- a\n- b" << "- a\n- b\n\n<!-- a -->\n\nfin";
    QTest::newRow("lista tras un comentario") << note2 << 10 << "- a\n- b" << "<!-- a -->\n\n- a\n- b\n\nfin";
    QTest::newRow("título y párrafo ante un comentario")
        << note2 << 0 << "# T\n\npar" << "# T\n\npar\n\n<!-- a -->\n\nfin";
    QTest::newRow("tabla tras un comentario") << note2 << 10 << table
                                              << "<!-- a -->\n\n\n" + table + "\n\nfin";
    QTest::newRow("código tras HTML") << "<div>\nx\n</div>\n" << 14 << code << "<div>\nx\n</div>\n\n" + code;
    QTest::newRow("negrita tras un comentario") << note2 << 10 << "**n**" << "<!-- a -->\n\n**n**\n\nfin";
    QTest::newRow("texto tras un comentario") << note2 << 10 << "z" << "<!-- a -->z\n\nfin";
    QTest::newRow("tabla ante un título") << title << 4 << table << "uno\n\n\n" + table + "\n\n# dos";
    QTest::newRow("tabla ante el primer título") << "# uno\n" << 0 << table << "\n" + table + "\n\n# uno";

    // Cada elemento, con su casilla y en su nivel.
    const QString tasks = QStringLiteral("- [ ] uno\n- [x] dos\n");
    QTest::newRow("tarea tras una hecha") << tasks << 7 << "- [ ] t" << "- [ ] uno\n- [x] dos\n- [ ] t";
    QTest::newRow("lista tras una tarea") << tasks << 7 << "- a\n- b"
                                          << "- [ ] uno\n- [x] dos\n- a\n- b";
    QTest::newRow("tarea en una lista") << "- uno\n- dos\n" << 4 << "- [ ] t"
                                        << "- uno\n- [ ] t\n- dos";
    QTest::newRow("números en viñetas") << "- uno\n" << 3 << "1. a\n2. b" << "- uno\n1.  a\n2.  b";
    QTest::newRow("números en números") << "1. uno\n2. dos\n" << 3 << "1. a\n2. b"
                                        << "1.  uno\n2.  a\n3.  b\n4.  dos";
    QTest::newRow("casilla sin texto") << text << 7 << "- [ ] " << "uno dos\n\n- [ ] ";
    QTest::newRow("texto al principio de un título") << "# uno\n" << 0 << "a *b*" << "# a *b*uno";
    QTest::newRow("texto al principio de una lista") << "- uno\n- dos\n" << 0 << "a" << "- auno\n- dos";
    QTest::newRow("anidada en una anidada") << "- uno\n  - dos\n" << 7 << "- a\n  - b\n- c"
                                            << "- uno\n  - dos\n  - a\n    - b\n  - c";
}

void TestBlockEditing::insertedBlocksKeepTheirKind()
{
    QFETCH(QString, before);
    QFETCH(int, at);
    QFETCH(QString, inserted);
    QFETCH(QString, after);
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    load(stack->editor(), before);
    const QString original = saved(stack->editor());
    QTextCursor c = stack->editor()->textCursor();
    c.setPosition(at);
    stack->editor()->setTextCursor(c);
    stack->insertSnippet(inserted);
    QCOMPARE(saved(stack->editor()), after);
    QTextDocument reopened;
    mdrender::load(&reopened, after);
    QCOMPARE(mdtable::documentMarkdown(&reopened).trimmed(), after.trimmed());
    stack->editor()->undo();  // en un solo paso
    QCOMPARE(saved(stack->editor()), original);
}

void TestBlockEditing::insertedTableKeepsTheHeading()
{
    const QString table = QStringLiteral("|||\n|---|---|\n|||\n|||\n\n");
    const auto inserted = [](const QString &before, int at) {
        MainWindow w;
        auto *stack = w.findChild<EditorStack *>();
        load(stack->editor(), before);
        QTextCursor c = stack->editor()->textCursor();
        c.setPosition(at);
        stack->editor()->setTextCursor(c);
        QTimer::singleShot(0, qApp, [] {
            if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
                dialog->accept();
        });
        stack->insert()->insertTable();
        return saved(stack->editor()).remove(QLatin1Char(' ')).trimmed();
    };
    QCOMPARE(inserted(QStringLiteral("# Notas\n\nfin"), 0), table + QStringLiteral("#Notas\n\nfin"));
    QCOMPARE(inserted(QStringLiteral("fin\n\n## Notas"), 4),
             QStringLiteral("fin\n\n\n") + table + QStringLiteral("##Notas"));
}

void TestBlockEditing::insertedMarkdownLooksLikeTheRest()
{
    const QString snippet = QStringLiteral("# Tit `cod` fin\n\n- a\n\n```\nx\n```\n");
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    stack->setLineSpacing(200);
    load(stack->editor(), QStringLiteral("uno\n"));
    stack->editor()->moveCursor(QTextCursor::End);
    stack->insertSnippet(snippet);
    stack->editor()->moveCursor(QTextCursor::End);
    QTest::keyClick(stack->editor(), Qt::Key_Return);
    QTimer::singleShot(0, qApp, [] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
            dialog->accept();
    });
    stack->insert()->insertTable();
    for (QTextBlock b = stack->editor()->document()->begin(); b.isValid(); b = b.next()) {
        QCOMPARE(b.blockFormat().lineHeight(), 200.0);
        if (b.text() == QLatin1String("x"))
            QVERIFY(b.blockFormat().background().style() != Qt::NoBrush);
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            QVERIFY(!it.fragment().charFormat().hasProperty(QTextFormat::FontPointSize));
            if (b.blockFormat().headingLevel() > 0)
                QCOMPARE(it.fragment().charFormat().fontWeight(), int(QFont::Bold));
        }
    }
}

void TestBlockEditing::rewritingKeepsTheCursor()
{
    MainWindow w;
    w.show();
    auto *stack = w.findChild<EditorStack *>();
    FocusEditor *editor = stack->editor();
    stack->setBodyMarkdown(QStringLiteral("# A\n\nuno\n\n# B\n\n- x\n- x\n\n# C\n\n- x\n- z\n"));
    const QString original = saved(editor);
    // Detrás de la segunda «x» de B, que al mover C delante queda más abajo.
    QTextCursor c(editor->document()->findBlockByNumber(4));
    c.movePosition(QTextCursor::EndOfBlock);
    editor->setTextCursor(c);
    const int position = c.position();
    stack->replaceBody(QStringLiteral("# A\n\nuno\n\n# C\n\n- x\n- z\n\n# B\n\n- x\n- x\n"));
    QCOMPARE(editor->textCursor().blockNumber(), 7);
    QVERIFY(editor->textCursor().atBlockEnd());
    editor->undo();
    QCOMPARE(saved(editor), original);
    QCOMPARE(editor->textCursor().position(), position);
    // Al principio de un título, que es donde lo deja el esquema.
    place(editor, QStringLiteral("B"));
    stack->replaceBody(QStringLiteral("# A\n\nuno\n\n# C\n\n- x\n- z\n\n# B\n\n- x\n- x\n"));
    QCOMPARE(editor->textCursor().block().text(), QStringLiteral("B"));
    QVERIFY(editor->textCursor().atBlockStart());
}

void TestBlockEditing::rewritesAnEmptyFirstItem_data()
{
    QTest::addColumn<QString>("md");
    for (const char *md : {"-\n- dos", "- [ ] \n- dos", "1.\n2. dos", "-\n\n$$x$$", "> -\n> - dos",
                           "-\n  - a\n- b", "-\n\n  ```c\n  x\n  ```\n- dos", "- #\n- dos"})
        QTest::newRow(md) << QString::fromUtf8(md);
}

// Sin reproducirlo, el documento se cargaba de nuevo y no quedaba nada que deshacer.
void TestBlockEditing::rewritesAnEmptyFirstItem()
{
    QFETCH(QString, md);
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    FocusEditor *editor = stack->editor();
    load(editor, md);
    const QString wanted = saved(editor);
    stack->setBodyMarkdown(QStringLiteral("uno\n\ndos\n"));
    stack->replaceBody(md);
    QCOMPARE(saved(editor), wanted);
    QVERIFY(editor->document()->isUndoAvailable());
    editor->undo();
    QCOMPARE(saved(editor), QStringLiteral("uno\n\ndos"));
    editor->redo();
    QCOMPARE(saved(editor), wanted);
}

void TestBlockEditing::pastesText_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("out");
    const auto row = [](const char *name, const char *md, int from, int to, const char *text,
                        const char *out) {
        QTest::newRow(name) << QString::fromUtf8(md) << from << to << QString::fromUtf8(text)
                            << QString::fromUtf8(out);
    };
    const char *image = "a ![i](b.png) fin";
    row("tras una imagen", image, 3, 7, "PEG", "a ![i](b.png)PEG");
    row("tras una imagen, varios párrafos", "a ![i](b.png) fin\n\notro", 3, 10, "PEG",
        "a ![i](b.png)PEGro");
    row("sobre una imagen", image, 2, 3, "PEG", "a PEG fin");
    row("tras un ancla", "a <a id=\"x\"></a> fin", 3, 7, "PEG", "a <a id=\"x\"></a>PEG");
    row("tras una imagen con enlace", "a [![i](b.png)](http://c.d) fin", 3, 7, "PEG",
        "a [![i](b.png)](http://c.d)PEG");
    const char *title = "# uno dos\n\nfin";
    row("al principio de un título", title, 0, 0, "PEG", "# PEGuno dos\n\nfin");
    row("sobre el principio de un título", title, 0, 3, "PEG", "# PEG dos\n\nfin");
    row("sobre un título entero", title, 0, 7, "PEG", "# PEG\n\nfin");
    row("líneas al principio de un título", title, 0, 0, "a\nb", "# a\n\nb\n\n# uno dos\n\nfin");
    row("líneas al final de un título", title, 7, 7, "a\nb", "# uno dosa\n\nb\n\nfin");
    row("en el título de un elemento", "- # uno\n- dos", 0, 0, "PEG", "- # PEGuno\n- dos");
    const char *code = "```c\nuno\n\ndos\n```\n\n[enlace](http://a.b) fin";
    row("de un código a un enlace", code, 4, 12, "PEG",
        "```c\nuno\n```\nPEG[ace](http://a.b) fin");
    row("de un párrafo a un código", "uno\n\n```\ncod a\ncod b\n```", 0, 6, "PEG",
        "```\nPEGd a\ncod b\n```");
    row("sobre todo el documento", "uno\n\n- [x] dos", 0, 7, "PEG", "PEG");
    row("en una regla", "uno\n\n---\n\ndos", 4, 4, "PEG", "uno\n\n- - -\nPEG\n\ndos");
    row("en la cabecera de una tabla", "| a | b |\n|---|---|\n| c | d |", 2, 2, "PEG",
        "\n|aPEG|b|\n|---|---|\n|c   |d|");
    // Con el formato que tenga todo lo que sustituye.
    row("sobre una negrita", "uno **dos** tres", 4, 7, "PEG", "uno **PEG** tres");
    row("sobre una negrita, en una lista", "- uno **dos** tres", 4, 7, "PEG", "- uno **PEG** tres");
    row("sobre un enlace", "uno [enl](http://a.b). Fin", 4, 7, "PEG", "uno [PEG](http://a.b). Fin");
    row("sobre un enlace, en una lista", "- [enl](http://a.b) y", 0, 3, "PEG", "- [PEG](http://a.b) y");
    row("sobre un enlace, al revés", "> uno [enl](http://a.b). Fin", 7, 4, "PEG",
        "> uno [PEG](http://a.b). Fin");
    row("detrás de un enlace", "- uno [enl](http://a.b). Fin", 7, 8, "PEG",
        "- uno [enl](http://a.b)PEG Fin");
    row("delante de un enlace", "- uno [enl](http://a.b) y", 0, 4, "PEG", "- PEG[enl](http://a.b) y");
    row("de un texto a un enlace", "- uno [enl](http://a.b) y", 2, 6, "PEG",
        "- unPEG[l](http://a.b) y");
    row("de un título a otro", "# A **b** `c`\n\n## D", 5, 6, "PEG", "# A **b** `c`PEGD");
    row("sobre un salto", "a\n\n[enl](http://a.b) b", 1, 2, "PEG", "aPEG[enl](http://a.b) b");
    row("sobre un superíndice", "x^2^ y", 1, 2, "n", "x^n^ y");
    row("espacios sobre un superíndice", "x^2^ y", 1, 2, "n m", "xn m y");
    row("de un subíndice a un superíndice", "a~1~^2^ y", 1, 3, "n", "an y");
    row("sobre una nota", "a[^1] y\n\n[^1]: n", 1, 5, "n", "an y\n\n[^1]: n");
    row("el número de una nota", "a[^1] y\n\n[^1]: n", 3, 4, "2", "a[^2] y\n\n[^1]: n");
    row("sobre todo un párrafo", "[enl](http://a.b)", 0, 3, "PEG", "PEG");
}

void TestBlockEditing::pastesText()
{
    QFETCH(QString, md);
    QFETCH(int, from);
    QFETCH(int, to);
    QFETCH(QString, text);
    QFETCH(QString, out);
    MainWindow w;
    FocusEditor *editor = w.findChild<EditorStack *>()->editor();
    load(editor, md);
    editor->document()->clearUndoRedoStacks();
    const QString before = saved(editor);
    QTextCursor c = editor->textCursor();
    c.setPosition(from);
    c.setPosition(to, QTextCursor::KeepAnchor);
    editor->setTextCursor(c);
    QApplication::clipboard()->setText(text);
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(saved(editor), out);
    editor->undo();
    QCOMPARE(saved(editor), before);
    load(editor, out);
    QCOMPARE(saved(editor), out);
}

void TestBlockEditing::insertsBesideAFormula_data()
{
    QTest::addColumn<int>("from");
    QTest::addColumn<int>("to");
    QTest::addColumn<QString>("out");
    QTest::newRow("dentro") << 5 << 5 << "fin $a+b$% z";
    QTest::newRow("hasta dentro") << 2 << 5 << "fi% z";
}

// Con el cursor dentro de una fórmula, todo lo que inserta un texto lo deja detrás de ella.
void TestBlockEditing::insertsBesideAFormula()
{
    QFETCH(int, from);
    QFETCH(int, to);
    QFETCH(QString, out);
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    const QString date = QLocale::system().toString(QDate::currentDate(), QLocale::LongFormat);
    const QList<QPair<QString, std::function<void()>>> orders{
        {QStringLiteral("PEG"), [&] { stack->insertPlainText(QStringLiteral("PEG")); }},
        {QStringLiteral("PEG"), [&] { stack->insertMarkdown(QStringLiteral("PEG")); }},
        {date, [&] { stack->insert()->insertDate(); }},
        {QStringLiteral("[^1]"), [&] { stack->insert()->insertFootnote(); }},
    };
    for (const auto &order : orders) {
        load(stack->editor(), QStringLiteral("fin $a+b$ z"));
        QTextCursor c = stack->editor()->textCursor();
        c.setPosition(from);
        c.setPosition(to, QTextCursor::KeepAnchor);
        stack->editor()->setTextCursor(c);
        order.second();
        QCOMPARE(saved(stack->editor()).section(QLatin1Char('\n'), 0, 0),
                 QString(out).replace(QLatin1Char('%'), order.first));
    }
}

// Al unir un título que acaba en código con otro, lo insertado no es parte del código.
void TestBlockEditing::insertsBetweenHeadings()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    for (const int to : {6, 7}) {
        load(stack->editor(), QStringLiteral("# A **b** `c`\n\n## D"));
        QTextCursor c = stack->editor()->textCursor();
        c.setPosition(5);
        c.setPosition(to, QTextCursor::KeepAnchor);
        stack->editor()->setTextCursor(c);
        stack->insert()->insertFootnote();
        QCOMPARE(saved(stack->editor()).section(QLatin1Char('\n'), 0, 0),
                 QStringLiteral("# A **b** `c`[^1]") + (to == 6 ? QStringLiteral("D") : QString()));
    }
}

// Con dos cambios de formato en el mismo sitio, Qt mandaba el cursor más allá del final.
void TestBlockEditing::redoStaysInTheText()
{
    MainWindow w;
    auto *stack = w.findChild<EditorStack *>();
    FocusEditor *editor = stack->editor();
    QTest::failOnWarning(QRegularExpression(QStringLiteral("out of range")));
    load(editor, QStringLiteral("fin"));
    editor->document()->clearUndoRedoStacks();
    editor->selectAll();
    action(w, QStringLiteral("Negrita"))->trigger();
    stack->format()->applyHeading(2);
    editor->undo();
    editor->redo();
    QCOMPARE(saved(editor), QStringLiteral("## **fin**"));
    QCOMPARE(editor->textCursor().position(), 3);

    // También al final del documento, donde no hay nada detrás.
    for (const QString &md : {QStringLiteral("uno dos"), QStringLiteral("uno")}) {
        load(editor, md);
        editor->document()->clearUndoRedoStacks();
        place(editor, QStringLiteral("uno"), true);
        QTimer::singleShot(0, qApp, [] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            const auto fields = dialog->findChildren<QLineEdit *>();
            for (QLineEdit *field : fields)
                field->setText(QStringLiteral("http://a.b"));
            dialog->accept();
        });
        stack->insert()->insertLink();
        editor->undo();
        editor->redo();
        QCOMPARE(editor->textCursor().position(), 13);
    }
}

void TestBlockEditing::ruleAboveAFormerItemIsSaved_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<QString>("out");
    QTest::newRow("viñeta") << "hola\n\n---\n\n- xyz\n\nfin" << "hola\n\n- - -\n\nxyz\n\nfin";
    QTest::newRow("número") << "---\n\n1. xyz" << "- - -\n\nxyz";
    QTest::newRow("tarea") << "---\n\n- [x] xyz" << "- - -\n\nxyz";
    QTest::newRow("más elementos") << "- a\n\n---\n\n- xyz\n- otro" << "- a\n\n- - -\n\nxyz\n\n- otro";
    QTest::newRow("dos rayas") << "---\n\n---\n\n- xyz" << "- - -\n- - -\n\nxyz";
    QTest::newRow("en una cita") << "> ---\n>\n> - xyz" << "> - - -\n> \n> xyz";
}

// Retroceso deja con sangría lo que saca de una lista, y Qt no escribe la raya que tenga encima.
void TestBlockEditing::ruleAboveAFormerItemIsSaved()
{
    QFETCH(QString, md);
    QFETCH(QString, out);
    MainWindow w;
    QTextEdit *editor = w.findChild<EditorStack *>()->editor();
    const auto rules = [editor] {
        int count = 0;
        for (QTextBlock b = editor->document()->begin(); b.isValid(); b = b.next())
            count += b.blockFormat().hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth) ? 1 : 0;
        return count;
    };
    load(editor, md);
    const int before = rules();
    place(editor, QStringLiteral("xyz"));
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(saved(editor), out);
    load(editor, out);
    QCOMPARE(rules(), before);
}

void TestBlockEditing::enterAlwaysGoesDown_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("leaving");  // los Intro que se gastan en salir de una lista o una cita
    QTest::newRow("documento nuevo") << QString() << 0;
    QTest::newRow("párrafo") << QStringLiteral("xyz\n\nfin") << 0;
    QTest::newRow("título") << QStringLiteral("# xyz") << 0;
    QTest::newRow("negrita") << QStringLiteral("**xyz**") << 0;
    QTest::newRow("lista") << QStringLiteral("- xyz\n\nfin") << 1;
    QTest::newRow("tarea") << QStringLiteral("- [x] xyz") << 1;
    QTest::newRow("párrafo de un elemento") << QStringLiteral("- a\n\n  xyz\n- b") << 1;
    QTest::newRow("cita") << QStringLiteral("> xyz\n\nfin") << 1;
    QTest::newRow("lista citada") << QStringLiteral("> - xyz") << 1;
}

// Intro baja siempre una línea, también en un párrafo vacío y con cualquier interlineado.
void TestBlockEditing::enterAlwaysGoesDown()
{
    QFETCH(QString, md);
    QFETCH(int, leaving);
    for (const int spacing : {100, 150}) {
        MainWindow w;
        auto *stack = w.findChild<EditorStack *>();
        QTextEdit *editor = stack->editor();
        stack->setLineSpacing(spacing);
        load(editor, md);
        editor->document()->clearUndoRedoStacks();
        if (!md.isEmpty())
            place(editor, QStringLiteral("xyz"), true);
        const QString before = saved(editor);
        const int blocks = editor->document()->blockCount();
        const int first = editor->textCursor().blockNumber();
        for (int i = 0; i < 4 + leaving; ++i)
            QTest::keyClick(editor, Qt::Key_Return);
        QCOMPARE(editor->document()->blockCount(), blocks + 4);
        QCOMPARE(editor->textCursor().blockNumber(), first + 4);
        const QTextBlockFormat format = editor->textCursor().blockFormat();
        QCOMPARE(format.lineHeight(), qreal(spacing));
        QVERIFY(!editor->textCursor().currentList());
        QCOMPARE(format.intProperty(QTextFormat::BlockQuoteLevel), 0);
        // En un párrafo vacío, Mayús+Intro sigue siendo un salto dentro de él.
        QTest::keyClick(editor, Qt::Key_Return, Qt::ShiftModifier);
        QCOMPARE(editor->document()->blockCount(), blocks + 4);
        while (editor->document()->isUndoAvailable())
            editor->undo();
        QCOMPARE(editor->document()->blockCount(), blocks);
        QCOMPARE(saved(editor), before);
        while (editor->document()->isRedoAvailable())
            editor->redo();
        QCOMPARE(editor->document()->blockCount(), blocks + 4);
    }
}

void TestBlockEditing::enterInAnEmptyCellKeepsItsColumn_data()
{
    QTest::addColumn<QString>("md");
    QTest::addColumn<int>("cell");  // bloque de la celda vacía
    QTest::addColumn<int>("alignment");
    QTest::newRow("centrada") << QStringLiteral("| a | b |\n|---|:-:|\n| e | |\n| c | d |") << 4
                              << int(Qt::AlignHCenter);
    QTest::newRow("a la derecha") << QStringLiteral("| a | b |\n|---|--:|\n| | |\n\nfin") << 4
                                  << int(Qt::AlignRight);
    QTest::newRow("cabecera") << QStringLiteral("| a | |\n|---|:-:|\n| e | f |") << 2
                              << int(Qt::AlignHCenter);
    QTest::newRow("sin alinear") << QStringLiteral("| a | b |\n|---|---|\n| e | |") << 4
                                 << int(Qt::AlignLeft);
    QTest::newRow("tabla citada") << QStringLiteral("> | a | b |\n> |---|:-:|\n> | e | |") << 4
                                  << int(Qt::AlignHCenter);
}

// La alineación y la cita de una celda vacía son de su tabla: Intro no las quita, y baja a la primera.
void TestBlockEditing::enterInAnEmptyCellKeepsItsColumn()
{
    QFETCH(QString, md);
    QFETCH(int, cell);
    QFETCH(int, alignment);
    MainWindow w;
    QTextEdit *editor = w.findChild<EditorStack *>()->editor();
    load(editor, md);
    editor->document()->clearUndoRedoStacks();
    const QString before = saved(editor);
    QTextCursor c(editor->document()->findBlockByNumber(cell));
    QVERIFY(c.block().text().isEmpty());
    editor->setTextCursor(c);
    const int quote = c.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
    for (int i = 1; i <= 2; ++i) {
        QTest::keyClick(editor, Qt::Key_Return);
        QCOMPARE(editor->textCursor().blockNumber(), cell + i);
        QCOMPARE(saved(editor), before);
    }
    for (int i = 0; i <= 2; ++i) {
        const QTextBlockFormat format =
            editor->document()->findBlockByNumber(cell + i).blockFormat();
        QCOMPARE(int(format.alignment() & Qt::AlignHorizontal_Mask), alignment);
        QCOMPARE(format.intProperty(QTextFormat::BlockQuoteLevel), quote);
    }
    while (editor->document()->isUndoAvailable())
        editor->undo();
    QCOMPARE(saved(editor), before);
    while (editor->document()->isRedoAvailable())
        editor->redo();
    QCOMPARE(editor->textCursor().blockNumber(), cell + 2);
    QTest::keyClicks(editor, QStringLiteral("x"));
    QVERIFY(saved(editor) != before);
}

QTEST_MAIN(TestBlockEditing)
#include "tst_blockediting.moc"
