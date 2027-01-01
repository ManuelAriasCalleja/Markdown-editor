#include <QtTest>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QLineEdit>
#include <QTextDocumentFragment>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QTextBlock>
#include <QTextFragment>
#include <QTimer>

#include "editorstack.h"
#include "outline.h"
#include "filecontroller.h"
#include "focuseditor.h"
#include "formulacontroller.h"
#include "insertcontroller.h"
#include "mainwindow.h"
#include "tableedit.h"

// Lo que se inserta o se pega en el editor visual, con los diálogos de verdad: enlaces, imágenes,
// índices y tablas, y lo que queda en el archivo.
class TestInsertController : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test")); }
    void init();
    void cleanup();

    void pastedAddressLinksTheSelection_data();
    void pastedAddressLinksTheSelection();
    void linkDialog_data();
    void linkDialog();
    void textAfterALinkIsNotPartOfIt_data();
    void textAfterALinkIsNotPartOfIt();
    void cancelledLinkLeavesItsButton();
    void insideHtml();
    void imageKeepsItsText_data();
    void imageKeepsItsText();
    void dataAddressIsNotAPath();
    void pastedImageOnAFullDisk();
    void spreadsheetCellsAreATable();
    void pastedHtml_data();
    void pastedHtml();
    void tableOfContentsIsABlock_data();
    void tableOfContentsIsABlock();
    void tableOfContentsKeepsOddTitles();
    void insertionsAreOneUndoStep();

private:
    void makeWindow()
    {
        m_window = std::make_unique<MainWindow>();
        m_stack = m_window->findChild<EditorStack *>();
        m_editor = m_stack->editor();
    }
    bool open(const QByteArray &markdown)
    {
        makeWindow();  // sin nada pendiente de guardar
        const QString path = m_dir->filePath(QStringLiteral("a.md"));
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(markdown) == markdown.size()
               && (file.close(), m_stack->file()->openFile(path));
    }
    QString body() const { return mdtable::documentMarkdown(m_editor->document()).trimmed(); }
    // Selecciona `from` y, si se pide, hasta el final de `to`.
    void select(const QString &from, const QString &to = QString())
    {
        QTextCursor c = m_editor->document()->find(from);
        QVERIFY(!c.isNull());
        if (!to.isEmpty()) {
            const QTextCursor end = m_editor->document()->find(to, c);
            QVERIFY(!end.isNull());
            c.setPosition(c.selectionStart());
            c.setPosition(end.selectionEnd(), QTextCursor::KeepAnchor);
        }
        m_editor->setTextCursor(c);
    }
    // El cursor, `offset` caracteres detrás del principio de `text`.
    void place(const QString &text, int offset)
    {
        QTextCursor c = m_editor->document()->find(text);
        QVERIFY(!c.isNull());
        c.setPosition(c.selectionStart() + offset);
        m_editor->setTextCursor(c);
    }
    void paste(QMimeData *mime)
    {
        QApplication::clipboard()->setMimeData(mime);
        m_editor->paste();
    }
    // Escribe en los campos del próximo diálogo y lo acepta. Uno nulo se deja como esté.
    void fill(const QStringList &values, bool accept = true)
    {
        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, timer, [this, timer, values, accept] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog)
                return;
            timer->deleteLater();
            const QList<QLineEdit *> edits = dialog->findChildren<QLineEdit *>();
            m_shown.clear();
            for (qsizetype i = 0; i < edits.size(); ++i) {
                m_shown << edits.at(i)->text();
                if (i < values.size() && !values.at(i).isNull())
                    edits.at(i)->setText(values.at(i));
            }
            if (auto *tex = dialog->findChild<QPlainTextEdit *>())
                tex->setPlainText(values.value(0));
            if (auto *box = qobject_cast<QMessageBox *>(dialog))
                m_shown << box->text();
            accept ? dialog->accept() : dialog->reject();
        });
        timer->start(5);
    }

    std::unique_ptr<QTemporaryDir> m_dir;
    std::unique_ptr<MainWindow> m_window;
    EditorStack *m_stack = nullptr;
    FocusEditor *m_editor = nullptr;
    QStringList m_shown;  // lo que traían los campos del último diálogo
};

void TestInsertController::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    m_shown.clear();
}

void TestInsertController::cleanup()
{
    m_window.reset();
    QSettings().clear();
}

void TestInsertController::pastedAddressLinksTheSelection_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("from");
    QTest::addColumn<QString>("to");
    QTest::addColumn<QString>("after");
    QTest::newRow("palabra") << "uno dos tres" << "dos" << "" << "uno [dos](http://e.com/a_b) tres";
    QTest::newRow("negrita") << "uno **dos** tres" << "dos" << "" << "uno **[dos](http://e.com/a_b)** tres";
    QTest::newRow("con imagen y fórmulas")
        << "uno ![f](f.png) y $\\frac{1}{2}$ o $x^2$ tres" << "uno" << "tres"
        << "[uno ![f](f.png) y $\\frac{1}{2}$ o $x^2$ tres](http://e.com/a_b)";
    QTest::newRow("otro enlace") << "uno [dos](http://a.b) tres" << "dos" << "" << "uno [dos](http://e.com/a_b) tres";
    QTest::newRow("en HTML") << "<div>\ndos\n</div>" << "dos" << "" << "<div>\nhttp://e.com/a_b\n</div>";
}

void TestInsertController::pastedAddressLinksTheSelection()
{
    QFETCH(QString, before);
    QFETCH(QString, from);
    QFETCH(QString, to);
    QVERIFY(open(before.toUtf8()));
    select(from, to);
    auto *mime = new QMimeData;
    mime->setText(QStringLiteral("http://e.com/a_b"));
    paste(mime);
    QTEST(body(), "after");
    m_editor->undo();
    QCOMPARE(body(), before);
}

void TestInsertController::linkDialog_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("from");  // se selecciona, salvo que `to` sea «|», el cursor dentro, o «>», detrás
    QTest::addColumn<QString>("to");
    QTest::addColumn<QStringList>("typed");
    QTest::addColumn<QStringList>("shown");
    QTest::addColumn<QString>("after");
    const QString keep;
    const QString link = QStringLiteral("uno [dos](http://a.b) tres");
    const QStringList linkFields{QStringLiteral("dos"), QStringLiteral("http://a.b")};
    QTest::newRow("dentro, sin cambios") << link << "dos" << "|" << QStringList{keep, keep} << linkFields << link;
    QTest::newRow("dentro, otra dirección")
        << link << "dos" << "|" << QStringList{keep, "http://e.com"} << linkFields << "uno [dos](http://e.com) tres";
    QTest::newRow("dentro, otro texto")
        << link << "dos" << "|" << QStringList{"cuatro", keep} << linkFields << "uno [cuatro](http://a.b) tres";
    QTest::newRow("dentro, con formato")
        << "[a **b** `c`](http://a.b \"t\")" << "b" << "|" << QStringList{keep, "http://e.com"}
        << QStringList{"a b c", "http://a.b"} << "[a **b** `c`](http://e.com \"t\")";
    QTest::newRow("quitar") << link << "dos" << "" << QStringList{keep, ""} << linkFields << "uno dos tres";
    QTest::newRow("quitar, desde dentro") << link << "dos" << "|" << QStringList{keep, ""} << linkFields << "uno dos tres";
    QTest::newRow("sin dirección")
        << "uno dos" << "dos" << "|" << QStringList{"plano", ""} << QStringList{"", ""} << "uno dplanoos";
    QTest::newRow("sin texto")
        << "uno dos" << "dos" << "" << QStringList{"", "http://e.com"} << QStringList{"dos", ""}
        << "uno <http://e.com>";
    const QString rich = QStringLiteral("intro **fuerte** $\\frac{1}{2}$ $x^2$ ![f](f.png) y `cod` fin");
    QTest::newRow("selección con de todo")
        << rich << "fuerte" << "cod" << QStringList{keep, "http://e.com"} << QStringList{}
        << "intro [**fuerte** $\\frac{1}{2}$ $x^2$ ![f](f.png) y `cod`](http://e.com) fin";
    QTest::newRow("y otro texto")
        << rich << "fuerte" << "cod" << QStringList{"fuertes \uFFFC x2 \uFFFC y cod", "http://e.com"} << QStringList{}
        << "intro [**fuertes** $\\frac{1}{2}$ $x^2$ ![f](f.png) y `cod`](http://e.com) fin";
    // Lo de al lado no es del enlace.
    QTest::newRow("tras un subíndice")
        << "H~2~O~2~" << "O2" << ">" << QStringList{"doc", "http://e.com"} << QStringList{"", ""}
        << "H~2~O~2~[doc](http://e.com)";
    QTest::newRow("tras un código")
        << "Usa `foo`" << "foo" << ">" << QStringList{"doc", "http://e.com"} << QStringList{} << "Usa `foo`[doc](http://e.com)";
    QTest::newRow("tras una negrita")
        << "**neg**" << "neg" << ">" << QStringList{"doc", "http://e.com"} << QStringList{} << "**neg**[doc](http://e.com)";
    QTest::newRow("en un título")
        << "## Uno" << "Uno" << ">" << QStringList{"doc", "http://e.com"} << QStringList{} << "## Uno[doc](http://e.com)";
    QTest::newRow("otro texto en vez de un código")
        << "usa `foo` ya" << "foo" << "" << QStringList{"la web", "http://e.com"} << QStringList{}
        << "usa [la web](http://e.com) ya";
    QTest::newRow("un código corregido")
        << "usa `foo` ya" << "foo" << "" << QStringList{"food", "http://e.com"} << QStringList{}
        << "usa [`food`](http://e.com) ya";
    QTest::newRow("otro texto, con título")
        << "[uno](http://a.b \"t\")" << "uno" << "|" << QStringList{"dos", keep} << QStringList{} << "[dos](http://a.b \"t\")";
    QTest::newRow("algo delante")
        << "x `foo`" << "foo" << "" << QStringList{"ufoo", "http://e.com"} << QStringList{} << "x [`ufoo`](http://e.com)";
    QTest::newRow("dos párrafos")
        << "uno\n\ndos" << "uno" << "dos" << QStringList{keep, "http://e.com"} << QStringList{}
        << "[uno](http://e.com)\n\n[dos](http://e.com)";
}

void TestInsertController::linkDialog()
{
    QFETCH(QString, before);
    QFETCH(QString, from);
    QFETCH(QString, to);
    QFETCH(QStringList, typed);
    QFETCH(QStringList, shown);
    QVERIFY(open(before.toUtf8()));
    if (to == QLatin1String("|"))
        place(from, 1);
    else if (to == QLatin1String(">"))
        place(from, int(from.size()));
    else
        select(from, to);
    fill(typed);
    m_stack->insert()->insertLink();
    if (!shown.isEmpty())
        QCOMPARE(m_shown, shown);
    QTEST(body(), "after");
    if (body() != before) {
        m_editor->undo();
        QCOMPARE(body(), before);
        m_editor->redo();
        const QString text = m_editor->toPlainText();
        QVERIFY(open(body().toUtf8()));
        QTEST(body(), "after");
        QCOMPARE(m_editor->toPlainText(), text);
    }
}

void TestInsertController::textAfterALinkIsNotPartOfIt_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<int>("offset");  // desde el principio de «dos»
    QTest::addColumn<QString>("after");
    QTest::newRow("al final") << "ver [dos](http://a.b)" << 3 << "ver [dos](http://a.b) y\n\nz";
    QTest::newRow("en medio") << "ver [dos](http://a.b) fin" << 3 << "ver [dos](http://a.b) y\n\nz fin";
    QTest::newRow("dentro") << "ver [dos](http://a.b)" << 1 << "ver [d y](http://a.b)\n\nz[os](http://a.b)";
    QTest::newRow("delante") << "[dos](http://a.b)" << 0 << "y\n\nz[dos](http://a.b)";
}

void TestInsertController::textAfterALinkIsNotPartOfIt()
{
    QFETCH(QString, before);
    QFETCH(int, offset);
    QVERIFY(open(before.toUtf8()));
    place(QStringLiteral("dos"), offset);
    QTest::keyClicks(m_editor, offset == 0 ? QStringLiteral("y") : QStringLiteral(" y"));
    QTest::keyClick(m_editor, Qt::Key_Return);
    QTest::keyClicks(m_editor, QStringLiteral("z"));
    QTEST(body(), "after");

    // Y lo mismo tras insertarlo, o al borrar lo que tenía detrás.
    QVERIFY(open("uno x"));
    place(QStringLiteral("x"), 0);
    fill({QStringLiteral("aqui"), QStringLiteral("http://e.com")});
    m_stack->insert()->insertLink();
    QTest::keyClick(m_editor, Qt::Key_Delete);
    QTest::keyClicks(m_editor, QStringLiteral(" y"));
    QCOMPARE(body(), QStringLiteral("uno [aqui](http://e.com) y"));
}

void TestInsertController::cancelledLinkLeavesItsButton()
{
    QVERIFY(open("uno [dos](http://a.b)"));
    QAction *link = nullptr;
    const QList<QAction *> actions = m_window->findChildren<QAction *>();
    for (QAction *action : actions)
        if (action->isCheckable() && action->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_K))
            link = action;
    QVERIFY(link);
    for (const auto &[text, checked] : {qMakePair(QStringLiteral("uno"), false), qMakePair(QStringLiteral("dos"), true)}) {
        place(text, 1);
        QCOMPARE(link->isChecked(), checked);
        fill({}, false);
        link->trigger();
        QCOMPARE(link->isChecked(), checked);
    }
    place(QStringLiteral("uno"), 1);
    fill({QString(), QString()});  // y al aceptar sin escribir nada
    link->trigger();
    QVERIFY(!link->isChecked());
}

// En un bloque de HTML solo se guarda el texto: lo insertado desaparecía del archivo.
void TestInsertController::insideHtml()
{
    const QByteArray html = "<div>\nhola mundo\n</div>";
    QVERIFY(open(html));
    place(QStringLiteral("mundo"), 0);
    fill({QStringLiteral("una \"foto\""), QStringLiteral("foto.png")});
    m_stack->insert()->insertImage();
    QCOMPARE(body(), QStringLiteral("<div>\nhola <img src=\"foto.png\" alt=\"una &quot;foto&quot;\">mundo\n</div>"));

    QVERIFY(open(html));
    place(QStringLiteral("mundo"), 0);
    fill({QStringLiteral("\\frac{1}{2}")});
    m_stack->formula()->insertFormula();
    QCOMPARE(body(), QStringLiteral("<div>\nhola $\\frac{1}{2}$mundo\n</div>"));

    QVERIFY(open(html));
    place(QStringLiteral("mundo"), 1);
    m_stack->insert()->insertLink();  // sin diálogo
    QCOMPARE(body(), QString::fromUtf8(html));
    int marks = 0;
    const QList<QAction *> actions = m_window->findChildren<QAction *>();
    for (const QAction *action : actions)
        if (action->shortcut() == QKeySequence(QKeySequence::Bold)
            || action->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_K)) {
            QVERIFY(!action->isEnabled());
            ++marks;
        }
    QCOMPARE(marks, 2);
}

void TestInsertController::imageKeepsItsText_data()
{
    QTest::addColumn<QString>("alt");
    QTest::addColumn<QString>("markdown");
    QTest::newRow("normal") << "foto" << "ini ![foto](foto.png)";
    QTest::newRow("corchetes") << "a [x] y" << "ini ![a \\[x\\] y](foto.png)";
    QTest::newRow("uno suelto") << "a]b" << "ini ![a\\]b](foto.png)";
    QTest::newRow("asteriscos") << "a *b* c" << "ini ![a *b* c](foto.png)";
    QTest::newRow("etiqueta") << "a <b> c" << "ini ![a <b> c](foto.png)";
    QTest::newRow("barra") << "a\\" << "ini ![a\\\\](foto.png)";
    QTest::newRow("entidad") << "&amp; <x> &#64; R&D; &x" << "ini ![\\&amp; <x> \\&#64; R&D; &x](foto.png)";
    QTest::newRow("sin texto") << "" << "ini ![foto](foto.png)";
}

void TestInsertController::imageKeepsItsText()
{
    QFETCH(QString, alt);
    QFETCH(QString, markdown);
    QVERIFY(open("ini x"));
    select(QStringLiteral("x"));
    fill({alt, QStringLiteral("foto.png")});
    m_stack->insert()->insertImage();
    QCOMPARE(body(), markdown);
    QVERIFY(open(markdown.toUtf8()));
    QCOMPARE(m_editor->toPlainText(), QStringLiteral("ini \uFFFC"));  // una sola
    QCOMPARE(body(), markdown);

    // Y pegada.
    QVERIFY(open("ini"));
    m_editor->moveCursor(QTextCursor::End);
    fill({alt});
    auto *mime = new QMimeData;
    mime->setImageData(QImage(4, 4, QImage::Format_RGB32));
    paste(mime);
    QCOMPARE(m_editor->toPlainText(), QStringLiteral("ini\uFFFC"));
    QCOMPARE(QDir(m_dir->path()).entryList({QStringLiteral("imagen-*.png")}).size(), 1);
}

void TestInsertController::dataAddressIsNotAPath()
{
    QVERIFY(open("ini"));
    const QString address = QStringLiteral("data:image/png;base64,iVBOR//w0K=");
    fill({QStringLiteral("f"), address});
    m_stack->insert()->insertImage();
    QVERIFY(body().contains(QStringLiteral("](%1)").arg(address)));

    QVERIFY(open("ini"));  // una ruta del disco sí se hace relativa
    fill({QStringLiteral("f"), m_dir->filePath(QStringLiteral("sub/b.png"))});
    m_stack->insert()->insertImage();
    QVERIFY(body().contains(QLatin1String("](sub/b.png)")));
}

// QImage::save daba por buena una imagen que no cabía en el disco.
void TestInsertController::pastedImageOnAFullDisk()
{
    QVERIFY(open("ini"));
    // Sin sitio de verdad no se puede probar sin montar nada: una carpeta que ya no está falla igual.
    QVERIFY(QDir(m_dir->path()).removeRecursively());
    fill({QStringLiteral("a")});
    auto *second = new QTimer(this);
    connect(second, &QTimer::timeout, second, [this, second] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            second->deleteLater();
            m_shown = {box->text()};
            box->accept();
        }
    });
    second->start(5);
    auto *mime = new QMimeData;
    mime->setImageData(QImage(4, 4, QImage::Format_RGB32));
    paste(mime);
    QCOMPARE(body(), QStringLiteral("ini"));
    QCOMPARE(m_shown.size(), 1);
}

void TestInsertController::spreadsheetCellsAreATable()
{
    QVERIFY(open("ini\n\n"));
    m_editor->moveCursor(QTextCursor::End);
    auto *mime = new QMimeData;
    mime->setHtml(QStringLiteral("<table><tr><td>a</td><td>b</td></tr><tr><td>1</td><td>2</td></tr></table>"));
    mime->setText(QStringLiteral("a\tb\n1\t2\n"));
    mime->setImageData(QImage(4, 4, QImage::Format_RGB32));
    paste(mime);
    QVERIFY(body().endsWith(QLatin1String("\n\n|a|b|\n|---|---|\n|1|2|")));
}

void TestInsertController::pastedHtml_data()
{
    QTest::addColumn<QString>("html");
    QTest::addColumn<QString>("markdown");
    QTest::newRow("código en línea") << "x <code>a*b_c[0]</code> y" << "x `a*b_c[0]` y";
    QTest::newRow("código en bloque")
        << "<pre><code>f:\n    *a*\n\n    # x\n</code></pre>" << "```\nf:\n    *a*\n\n    # x\n```";
    QTest::newRow("cita") << "<blockquote style='margin:0'><p>uno</p><p>dos</p></blockquote>"
                          << "> uno\n> \n> dos";
    QTest::newRow("código al empezar una lista")
        << "<ol><li><pre>x\ny</pre></li><li>b</li><li>c</li></ol>"
        << "1.  ```\n    x\n    y\n    ```\n2.  b\n3.  c";
    QTest::newRow("solo código en la lista")
        << "<ul><li><pre>x</pre></li></ul>" << "- ```\n  x\n  ```";
    QTest::newRow("y en una cita")
        << "<blockquote><ul><li><pre>x</pre></li><li>t</li></ul><p>u</p></blockquote>"
        << "> - ```\n>   x\n>   ```\n> - t\n> \n> u";
    QTest::newRow("cita con solo una tabla")
        << "<blockquote><table><tr><td>t</td></tr></table></blockquote>" << "> |t|\n> |---|";
    QTest::newRow("cita con una raya")
        << "<blockquote><p>a</p><hr><p>b</p></blockquote><p>f</p>" << "> a\n> \n> - - -\n> \n> b\n\nf";
    QTest::newRow("letra de adorno")
        << "<span style=\"font-family:'Monotype Corsiva'\">Querida Ana</span>" << "Querida Ana";
    QTest::newRow("etiqueta") << "<p>Usa &lt;b&gt; ya</p>" << "Usa \\<b> ya";
}

void TestInsertController::pastedHtml()
{
    QFETCH(QString, html);
    QVERIFY(open(""));
    auto *mime = new QMimeData;
    mime->setHtml(html);
    paste(mime);
    QTEST(body(), "markdown");
    m_editor->undo();
    QCOMPARE(body(), QString());

    // En medio de un párrafo, la primera línea de un bloque de código es código en línea.
    QVERIFY(open("uno dos"));
    place(QStringLiteral("dos"), 0);
    mime = new QMimeData;
    mime->setHtml(QStringLiteral("<pre>a*b</pre>"));
    paste(mime);
    QCOMPARE(body(), QStringLiteral("uno `a*b`dos"));

    // Lo copiado del propio editor.
    QVERIFY(open("uno `a*b` dos"));
    select(QStringLiteral("a*b"));
    m_editor->cut();
    m_editor->moveCursor(QTextCursor::End);
    m_editor->paste();
    QCOMPARE(body(), QStringLiteral("uno  dos`a*b`"));
    QVERIFY(open("Usa <b> ya"));
    m_editor->selectAll();
    m_editor->cut();
    m_editor->paste();
    QCOMPARE(body(), QStringLiteral("Usa <b> ya"));

    QVERIFY(open("uno `a*b` $x^2$ dos"));  // con una fórmula va por otro formato
    select(QStringLiteral("a*b"), QStringLiteral("x2"));
    m_editor->cut();
    m_editor->paste();
    QCOMPARE(body(), QStringLiteral("uno `a*b` $x^2$ dos"));

    QVERIFY(open("|a|b|\n|---|---|\n|1|2|"));  // y en una celda, que es una línea
    place(QStringLiteral("2"), 1);
    mime = new QMimeData;
    mime->setHtml(QStringLiteral("<ul><li><code>a*b</code></li><li>&lt;i&gt;</li></ul>"));
    paste(mime);
    QVERIFY(body().endsWith(QLatin1String("\n|---|---|\n|1|2`a*b` \\<i>|")));
}

void TestInsertController::tableOfContentsIsABlock_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("offset");
    QTest::addColumn<QString>("after");
    const QString doc = QStringLiteral("# Uno\n\nintro\n\n## Dos");
    const QString toc = QStringLiteral("- Uno\n  - Dos\n\n");
    QTest::newRow("ante el título") << doc << "Uno" << 0 << toc + doc;
    QTest::newRow("en el título") << doc << "Uno" << 1 << "# Uno\n\n" + toc + "intro\n\n## Dos";
    QTest::newRow("ante el párrafo") << doc << "intro" << 0 << "# Uno\n\n" + toc + "intro\n\n## Dos";
    QTest::newRow("en el párrafo") << doc << "intro" << 2 << "# Uno\n\nintro\n\n" + toc + "## Dos";
    QTest::newRow("en el código")
        << "# Uno\n\n```\na\nb\n```\n\n## Dos" << "a" << 1 << "# Uno\n\n```\na\nb\n```\n" + toc + "## Dos";
    QTest::newRow("en el HTML")
        << "# Uno\n\n<div>\na\n</div>\n\n## Dos" << "a" << 1 << "# Uno\n\n<div>\na\n</div>\n\n" + toc + "## Dos";
    QTest::newRow("en una cita") << "# Uno\n\n> a\n\n## Dos" << "a" << 1 << "# Uno\n\n> a\n\n" + toc + "## Dos";
    const QString own = QStringLiteral("* U\n\n");  // con otra viñeta, no es la misma lista
    QTest::newRow("en una cita larga")
        << "# U\n\n> uno\n> \n> dos\n>\n> |t|\n> |---|\n>\n> tres\n\nf" << "uno" << 1
        << "# U\n\n> uno\n> \n> dos\n>\n> |t|\n> |---|\n>\n> tres\n\n- U\n\nf";
    QTest::newRow("en un aviso")
        << "# U\n\n> [!WARNING]\n> No borres esto.\n\nf" << "WARN" << 1
        << "# U\n\n> [!WARNING]\n> No borres esto.\n\n- U\n\nf";
    QTest::newRow("ante un aviso")
        << "# U\n\n> [!WARNING]\n> No borres esto." << "[!WARN" << 0
        << "# U\n\n- U\n\n> [!WARNING]\n> No borres esto.";
    QTest::newRow("entre dos citas")
        << "# U\n\n> uno\n\n> dos" << "uno" << 1 << "# U\n\n> uno\n\n- U\n\n> dos";
    QTest::newRow("en una lista") << "# U\n\n- a\n- b\n- c\n\nf" << "b" << 1 << "# U\n\n- a\n- b\n- c\n\n" + own + "f";
    QTest::newRow("ante una lista") << "# U\n\n- a\n- b" << "a" << 0 << "# U\n\n" + own + "- a\n- b";
    QTest::newRow("en una sublista")
        << "# U\n\n- a\n  - b\n  - c\n- d\n\nf" << "b" << 1 << "# U\n\n- a\n  - b\n  - c\n- d\n\n" + own + "f";
    QTest::newRow("en una cita de una lista")
        << "# U\n\n- a\n\n  > q\n\n- d" << "q" << 1 << "# U\n\n- a\n\n  > q\n\n- d\n\n* U";
    QTest::newRow("en una lista de una cita")
        << "# U\n\n> - a\n> - d\n> \n> z\n\nf" << "a" << 1 << "# U\n\n> - a\n> - d\n> \n> z\n\n- U\n\nf";
    QTest::newRow("tras una lista")
        << "# U\n\n- a\n\nf" << "f" << 0 << "# U\n\n- a\n\n" + own + "f";
}

void TestInsertController::tableOfContentsIsABlock()
{
    QFETCH(QString, before);
    QFETCH(QString, text);
    QFETCH(int, offset);
    QVERIFY(open(before.toUtf8()));
    const QString saved = body();
    place(text, offset);
    m_stack->insert()->insertTableOfContents();
    QTEST(body(), "after");
    m_editor->undo();
    QCOMPARE(body(), saved);
    m_editor->redo();
    QVERIFY(open(body().toUtf8()));
    QTEST(body(), "after");  // y se vuelve a leer igual
}

// Un título es texto, lleve los signos que lleve: el índice se guarda y se reabre igual.
void TestInsertController::tableOfContentsKeepsOddTitles()
{
    for (const char *title : {"[«[x]: b", ")[^1]([^", "~~~--\"~~", "_==_www.a.es", "~~...~~www.a.es", "[x]: y"}) {
        QVERIFY(open(""));
        const QString text = QString::fromUtf8(title);
        QTextCursor c(m_editor->document());
        c.insertFragment(mdoutline::tableOfContents({{1, text, 0}, {2, QStringLiteral("Otro"), 1}}));
        QVERIFY(open(body().toUtf8()));
        QStringList entries;
        for (QTextBlock b = m_editor->document()->begin(); b.isValid(); b = b.next())
            if (b.textList())
                entries << b.text();
        QCOMPARE(entries, (QStringList{text, QStringLiteral("Otro")}));
    }
}

void TestInsertController::insertionsAreOneUndoStep()
{
    QVERIFY(open("ini"));
    m_editor->moveCursor(QTextCursor::End);
    fill({});
    m_stack->insert()->insertTable();
    QVERIFY(body().contains(QLatin1Char('|')));
    m_editor->undo();
    QCOMPARE(body(), QStringLiteral("ini"));
    QVERIFY(!m_editor->document()->isUndoAvailable());

    m_stack->insert()->insertAdmonition(QStringLiteral("NOTE"));
    QVERIFY(body().contains(QLatin1String("[!NOTE]")));
    m_editor->undo();
    QCOMPARE(body(), QStringLiteral("ini"));
    QVERIFY(!m_editor->document()->isUndoAvailable());
}

QTEST_MAIN(TestInsertController)
#include "tst_insertcontroller.moc"
