#include <QtTest>

#include <QTimer>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QLineEdit>
#include <QApplication>

#include "usertemplatesdialog.h"
#include "usertemplate.h"

// Pruebas de la (de)serialización de las plantillas de usuario (mdusertemplate).
class TestUserTemplate : public QObject
{
    Q_OBJECT
private slots:
    void removingShowsTheSelectedOne_data();
    void removingShowsTheSelectedOne();
    void acceptAsksForTheMissingName();
    void roundTripPreservesFields();
    void bodyWithNewlinesSurvives();
    void emptyNameDropped();
    void invalidCategoryFallsBackToPersonal();
};

void TestUserTemplate::roundTripPreservesFields()
{
    const QList<mdusertemplate::UserTemplate> in = {
        {QStringLiteral("Contrato"), QStringLiteral("# Contrato\n"), mdtemplate::Category::Legal},
        {QStringLiteral("ADR"), QStringLiteral("# Decisión\n"), mdtemplate::Category::Programming},
    };
    const QList<mdusertemplate::UserTemplate> out =
        mdusertemplate::deserialize(mdusertemplate::serialize(in));
    QCOMPARE(out.size(), 2);
    QCOMPARE(out[0].name, QStringLiteral("Contrato"));
    QCOMPARE(out[0].body, QStringLiteral("# Contrato\n"));
    QCOMPARE(out[0].category, mdtemplate::Category::Legal);
    QCOMPARE(out[1].category, mdtemplate::Category::Programming);
}

void TestUserTemplate::bodyWithNewlinesSurvives()
{
    const QString body = QStringLiteral("Línea 1\n\nLínea 3\n- viñeta\n");
    const QList<mdusertemplate::UserTemplate> in = {
        {QStringLiteral("X"), body, mdtemplate::Category::Personal}};
    const auto out = mdusertemplate::deserialize(mdusertemplate::serialize(in));
    QCOMPARE(out.size(), 1);
    QCOMPARE(out[0].body, body);
}

void TestUserTemplate::emptyNameDropped()
{
    const QList<mdusertemplate::UserTemplate> in = {
        {QStringLiteral("  "), QStringLiteral("cuerpo"), mdtemplate::Category::Personal},
        {QStringLiteral("Buena"), QStringLiteral("cuerpo"), mdtemplate::Category::Personal}};
    const auto out = mdusertemplate::deserialize(mdusertemplate::serialize(in));
    QCOMPARE(out.size(), 1);
    QCOMPARE(out[0].name, QStringLiteral("Buena"));
}

void TestUserTemplate::invalidCategoryFallsBackToPersonal()
{
    // Una entrada con categoría fuera de rango (999) debe caer a Personal, no romper.
    const QChar sep(0x1F);
    const QStringList stored = {QStringLiteral("Nombre") + sep + QStringLiteral("999") + sep
                               + QStringLiteral("cuerpo")};
    const auto out = mdusertemplate::deserialize(stored);
    QCOMPARE(out.size(), 1);
    QCOMPARE(out[0].category, mdtemplate::Category::Personal);
    QCOMPARE(out[0].body, QStringLiteral("cuerpo"));
}

void TestUserTemplate::removingShowsTheSelectedOne_data()
{
    QTest::addColumn<int>("removed");
    for (int i = 0; i < 4; ++i)
        QTest::addRow("%d", i) << i;
}

void TestUserTemplate::removingShowsTheSelectedOne()
{
    QFETCH(int, removed);
    UserTemplatesDialog dialog({{QStringLiteral("A"), QStringLiteral("cA"), mdtemplate::Category::Personal},
               {QStringLiteral("B"), QStringLiteral("cB"), mdtemplate::Category::Personal},
               {QStringLiteral("C"), QStringLiteral("cC"), mdtemplate::Category::Personal},
               {QStringLiteral("D"), QStringLiteral("cD"), mdtemplate::Category::Personal}});
    auto *list = dialog.findChild<QListWidget *>();
    auto *body = dialog.findChild<QPlainTextEdit *>();
    list->setCurrentRow(removed);
    for (QPushButton *button : dialog.findChildren<QPushButton *>())
        if (button->text() == QStringLiteral("Eliminar"))
            button->click();
    const int row = list->currentRow();
    const auto left = dialog.templates();
    QCOMPARE(left.size(), 3);
    QVERIFY(body->isEnabled());
    QCOMPARE(dialog.findChild<QLineEdit *>()->text(), left.at(row).name);
    QCOMPARE(body->toPlainText(), left.at(row).body);

    // Lo que se escribe va al seleccionado, y a ningún otro.
    body->setPlainText(QStringLiteral("nuevo"));
    const auto edited = dialog.templates();
    for (int i = 0; i < edited.size(); ++i)
        QCOMPARE(edited.at(i).body, i == row ? QStringLiteral("nuevo") : left.at(i).body);
}

void TestUserTemplate::acceptAsksForTheMissingName()
{
    UserTemplatesDialog dialog({{QStringLiteral("A"), QStringLiteral("cA"), mdtemplate::Category::Personal},
               {QStringLiteral("B"), QStringLiteral("cB"), mdtemplate::Category::Personal},
               {QStringLiteral("C"), QStringLiteral("cC"), mdtemplate::Category::Personal},
               {QStringLiteral("D"), QStringLiteral("cD"), mdtemplate::Category::Personal}});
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

QTEST_MAIN(TestUserTemplate)
#include "tst_usertemplate.moc"
