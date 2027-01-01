#include <QtTest>

#include <QTimer>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QLineEdit>
#include <QApplication>

#include "settingsmerge.h"
#include "snippetsdialog.h"
#include "snippets.h"

using mdsnippet::Snippet;

class TestSnippets : public QObject
{
    Q_OBJECT

private slots:
    void removingShowsTheSelectedOne_data();
    void removingShowsTheSelectedOne();
    void acceptAsksForTheMissingName();
    void mergeKeepsWhatAnotherWindowSaved();
    void roundTripPreservesNameAndBody();
    void bodyWithNewlinesSurvives();
    void dropsEntriesWithoutName();
    void toleratesEntryWithoutSeparator();
};

void TestSnippets::roundTripPreservesNameAndBody()
{
    const QList<Snippet> in = {
        {QStringLiteral("Firma"), QStringLiteral("Un saludo,\n**Manuel**")},
        {QStringLiteral("Aviso"), QStringLiteral("> [!NOTE]\n> Ojo")},
    };
    const QList<Snippet> out = mdsnippet::deserialize(mdsnippet::serialize(in));
    QCOMPARE(out.size(), 2);
    QCOMPARE(out.at(0).name, in.at(0).name);
    QCOMPARE(out.at(0).body, in.at(0).body);
    QCOMPARE(out.at(1).name, in.at(1).name);
    QCOMPARE(out.at(1).body, in.at(1).body);
}

void TestSnippets::bodyWithNewlinesSurvives()
{
    const QList<Snippet> in = {{QStringLiteral("Tabla"),
                                QStringLiteral("| a | b |\n|---|---|\n| 1 | 2 |")}};
    const QList<Snippet> out = mdsnippet::deserialize(mdsnippet::serialize(in));
    QCOMPARE(out.size(), 1);
    QCOMPARE(out.at(0).body, in.at(0).body);
}

void TestSnippets::dropsEntriesWithoutName()
{
    const QList<Snippet> in = {
        {QStringLiteral("  "), QStringLiteral("sin nombre")},
        {QString(), QStringLiteral("vacío")},
        {QStringLiteral("Válido"), QStringLiteral("ok")},
    };
    const QList<Snippet> out = mdsnippet::deserialize(mdsnippet::serialize(in));
    QCOMPARE(out.size(), 1);
    QCOMPARE(out.at(0).name, QStringLiteral("Válido"));
}

void TestSnippets::toleratesEntryWithoutSeparator()
{
    // Una entrada cruda sin separador: todo es el nombre, cuerpo vacío.
    const QList<Snippet> out = mdsnippet::deserialize({QStringLiteral("SoloNombre")});
    QCOMPARE(out.size(), 1);
    QCOMPARE(out.at(0).name, QStringLiteral("SoloNombre"));
    QVERIFY(out.at(0).body.isEmpty());
}

void TestSnippets::removingShowsTheSelectedOne_data()
{
    QTest::addColumn<int>("removed");
    for (int i = 0; i < 4; ++i)
        QTest::addRow("%d", i) << i;
}

void TestSnippets::removingShowsTheSelectedOne()
{
    QFETCH(int, removed);
    SnippetsDialog dialog({{QStringLiteral("A"), QStringLiteral("cA")},
               {QStringLiteral("B"), QStringLiteral("cB")},
               {QStringLiteral("C"), QStringLiteral("cC")},
               {QStringLiteral("D"), QStringLiteral("cD")}});
    auto *list = dialog.findChild<QListWidget *>();
    auto *body = dialog.findChild<QPlainTextEdit *>();
    list->setCurrentRow(removed);
    for (QPushButton *button : dialog.findChildren<QPushButton *>())
        if (button->text() == QStringLiteral("Eliminar"))
            button->click();
    const int row = list->currentRow();
    const auto left = dialog.snippets();
    QCOMPARE(left.size(), 3);
    QVERIFY(body->isEnabled());
    QCOMPARE(dialog.findChild<QLineEdit *>()->text(), left.at(row).name);
    QCOMPARE(body->toPlainText(), left.at(row).body);

    // Lo que se escribe va al seleccionado, y a ningún otro.
    body->setPlainText(QStringLiteral("nuevo"));
    const auto edited = dialog.snippets();
    for (int i = 0; i < edited.size(); ++i)
        QCOMPARE(edited.at(i).body, i == row ? QStringLiteral("nuevo") : left.at(i).body);
}

void TestSnippets::acceptAsksForTheMissingName()
{
    SnippetsDialog dialog({{QStringLiteral("A"), QStringLiteral("cA")},
               {QStringLiteral("B"), QStringLiteral("cB")},
               {QStringLiteral("C"), QStringLiteral("cC")},
               {QStringLiteral("D"), QStringLiteral("cD")}});
    dialog.show();
    auto *list = dialog.findChild<QListWidget *>();
    auto *name = dialog.findChild<QLineEdit *>();
    list->setCurrentRow(1);
    name->setText(QStringLiteral(" "));
    list->setCurrentRow(3);
    int warnings = 0;
    QTimer::singleShot(0, &dialog, [&warnings] {
        if (QWidget *box = QApplication::activeModalWidget()) {
            ++warnings;
            box->close();
        }
    });
    dialog.accept();
    QCOMPARE(warnings, 1);
    QVERIFY(dialog.isVisible());
    QCOMPARE(list->currentRow(), 1);

    // Sin texto no hay nada que perder: se descarta como siempre.
    dialog.findChild<QPlainTextEdit *>()->clear();
    dialog.accept();
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
}

// Aceptar el diálogo guardaba su lista entera encima de lo que otra ventana hubiera añadido.
void TestSnippets::mergeKeepsWhatAnotherWindowSaved()
{
    const Snippet a{QStringLiteral("A"), QStringLiteral("a")};
    const Snippet a2{QStringLiteral("A"), QStringLiteral("a2")};
    const Snippet a3{QStringLiteral("A"), QStringLiteral("a3")};
    const Snippet b{QStringLiteral("B"), QStringLiteral("b")};
    const Snippet c{QStringLiteral("C"), QStringLiteral("c")};
    const Snippet d{QStringLiteral("D"), QStringLiteral("d")};
    using List = QList<Snippet>;
    using mdsettings::merged;
    QCOMPARE(merged(List{a, b}, List{a, b}, List{a, b, c}), (List{a, b, c}));   // sin tocar nada
    QCOMPARE(merged(List{a, b}, List{a2, d}, List{a, b, c}), (List{a2, d, c})); // cambio, baja y alta
    QCOMPARE(merged(List{a, b}, List{a, b}, List{b}), (List{b}));               // baja en la otra
    QCOMPARE(merged(List{a}, List{a2}, List{a3}), (List{a2, a3}));              // las dos cambiaron
    QCOMPARE(merged(List{a}, List{}, List{a}), List{});
}

QTEST_MAIN(TestSnippets)
#include "tst_snippets.moc"
