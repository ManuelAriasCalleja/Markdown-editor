#include <QtTest>

#include <QTimer>
#include <QScopeGuard>
#include <QComboBox>
#include <QCheckBox>
#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QPalette>
#include <QSettings>
#include <QTextBlock>
#include <QTextLayout>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextFragment>

#include "themespec.h"
#include "preferencesdialog.h"
#include "mainwindow.h"
#include "appsettings.h"
#include "codehighlighter.h"
#include "themecontroller.h"

// Pruebas de ThemeController: cambio de tema (señal/estado) y recoloreado de
// enlaces. Usa un almacén de QSettings de prueba para no tocar los ajustes
// reales del usuario (applyTheme persiste la elección).
class TestThemeController : public QObject
{
    Q_OBJECT

private slots:
    void preferencesFollowTheActiveTheme();
    void initTestCase();
    void cleanup();
    void appliesDarkAndEmitsSignal();
    void recolorsLinksToThemeColor();
    void warmLightTogglePersists();
    void warmLightOffLeavesBaseUntinted();
    void followSystemTogglePersists();
    void followSystemAppliesSystemTheme();
    void retargetRecolorsNewEditor();

private:
    static QColor firstAnchorColor(QTextEdit &edit);
};

void TestThemeController::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

void TestThemeController::cleanup()
{
    QSettings().clear();
}

QColor TestThemeController::firstAnchorColor(QTextEdit &edit)
{
    // Con el que se pinta: el del documento es el que hubiera al cargarlo.
    const QTextDocument *doc = edit.document();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        for (const QTextLayout::FormatRange &range : b.layout()->formats())
            if (range.format.hasProperty(QTextFormat::ForegroundBrush))
                return range.format.foreground().color();
    return QColor();
}

void TestThemeController::appliesDarkAndEmitsSignal()
{
    QTextEdit edit;
    CodeBlockHighlighter hl(edit.document());
    ThemeController theme(&edit, &hl);

    QSignalSpy spy(&theme, &ThemeController::themeChanged);
    QVERIFY(!theme.isDark());

    theme.applyTheme(mdtheme::ThemeId::Dark);
    QVERIFY(theme.isDark());
    QCOMPARE(theme.currentTheme(), mdtheme::ThemeId::Dark);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().value<mdtheme::ThemeId>(), mdtheme::ThemeId::Dark);
}

void TestThemeController::recolorsLinksToThemeColor()
{
    QTextEdit edit;
    CodeBlockHighlighter hl(edit.document());
    ThemeController theme(&edit, &hl);

    edit.setMarkdown(QStringLiteral("[enlace](https://example.com)"));
    theme.applyTheme(mdtheme::ThemeId::Dark);  // enlaces al color de enlace del tema

    QCOMPARE(firstAnchorColor(edit),
             mdtheme::specFor(mdtheme::ThemeId::Dark).link);
}

void TestThemeController::warmLightTogglePersists()
{
    QTextEdit edit;
    CodeBlockHighlighter hl(edit.document());
    ThemeController theme(&edit, &hl);

    QVERIFY(theme.isWarmLight());  // activada por defecto
    theme.setWarmLight(false);
    QVERIFY(!theme.isWarmLight());
    QVERIFY(!AppSettings::warmLight());  // se persiste

    theme.setWarmLight(true);
    QVERIFY(theme.isWarmLight());
    QVERIFY(AppSettings::warmLight());
}

void TestThemeController::warmLightOffLeavesBaseUntinted()
{
    QTextEdit edit;
    CodeBlockHighlighter hl(edit.document());
    ThemeController theme(&edit, &hl);

    // Con la luz cálida apagada el fondo oscuro es exacto, sea la hora que sea.
    theme.setWarmLight(false);
    theme.applyTheme(mdtheme::ThemeId::Dark);
    QCOMPARE(qApp->palette().color(QPalette::Base),
             mdtheme::specFor(mdtheme::ThemeId::Dark).base);
}

void TestThemeController::followSystemTogglePersists()
{
    QTextEdit edit;
    CodeBlockHighlighter hl(edit.document());
    ThemeController theme(&edit, &hl);

    QVERIFY(!theme.followsSystem());  // desactivado por defecto

    theme.setFollowSystem(true);
    QVERIFY(theme.followsSystem());
    QVERIFY(AppSettings::followSystemTheme());  // se persiste

    theme.setFollowSystem(false);
    QVERIFY(!theme.followsSystem());
    QVERIFY(!AppSettings::followSystemTheme());
}

void TestThemeController::followSystemAppliesSystemTheme()
{
    QTextEdit edit;
    CodeBlockHighlighter hl(edit.document());
    ThemeController theme(&edit, &hl);

    // systemTheme() es siempre uno de los dos temas claro/oscuro canónicos.
    const mdtheme::ThemeId sys = theme.systemTheme();
    QVERIFY(sys == mdtheme::ThemeId::Light || sys == mdtheme::ThemeId::Dark);

    // Partimos de un tema distinto del del sistema para ver el efecto de activar
    // el seguimiento: debe quedar aplicado el tema del SO.
    theme.applyTheme(sys == mdtheme::ThemeId::Dark ? mdtheme::ThemeId::Light
                                                   : mdtheme::ThemeId::Dark);
    theme.setFollowSystem(true);
    QCOMPARE(theme.currentTheme(), sys);
}

void TestThemeController::retargetRecolorsNewEditor()
{
    // Un solo control de tema (como en la ventana) sirve a varias pestañas: al
    // cambiar de pestaña, retarget() reapunta al editor de la activa y le reaplica
    // el tema vigente. Antes había un control por pestaña, cada uno con su propio
    // temporizador escribiendo la paleta global: se pisaban y el tinte parecía
    // activarse/desactivarse solo.
    QTextEdit a;
    CodeBlockHighlighter ha(a.document());
    ThemeController theme(&a, &ha);
    theme.applyTheme(mdtheme::ThemeId::Dark);

    // Otra "pestaña" (su propio editor/resaltador) con enlaces del Markdown: al
    // activarse debe tomar el color de enlace del tema vigente.
    QTextEdit b;
    CodeBlockHighlighter hb(b.document());
    b.setMarkdown(QStringLiteral("[enlace](https://example.com)"));
    theme.retarget(&b, &hb);

    QCOMPARE(firstAnchorColor(b), mdtheme::specFor(mdtheme::ThemeId::Dark).link);
}

void TestThemeController::preferencesFollowTheActiveTheme()
{
    MainWindow w;
    w.m_theme->applyTheme(mdtheme::ThemeId::Monokai);
    bool done = false;
    QTimer::singleShot(0, &w, [&] {
        auto *dialog = qobject_cast<PreferencesDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        const QScopeGuard close([dialog] { dialog->close(); });
        const QString monokai = QStringLiteral("Monokai");
        QComboBox *themes = nullptr;
        for (QComboBox *combo : dialog->findChildren<QComboBox *>())
            if (combo->findText(monokai) >= 0)
                themes = combo;
        QVERIFY(themes);
        QCOMPARE(themes->currentText(), monokai);
        const int before = themes->currentIndex();
        for (QCheckBox *check : dialog->findChildren<QCheckBox *>())
            if (check->text() == QStringLiteral("Seguir el sistema")) {
                check->click();
                check->click();
            }
        QVERIFY(w.m_theme->currentTheme() != mdtheme::ThemeId::Monokai);
        QVERIFY(themes->currentIndex() != before);
        themes->setCurrentIndex(before);  // y se puede volver a elegir
        QCOMPARE(w.m_theme->currentTheme(), mdtheme::ThemeId::Monokai);
        done = true;
    });
    QMetaObject::invokeMethod(&w, &MainWindow::openPreferences);
    QVERIFY(done);
}

QTEST_MAIN(TestThemeController)
#include "tst_themecontroller.moc"
