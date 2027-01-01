#include <QtTest>

#include <QAction>
#include <QApplication>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QScopedValueRollback>
#include <QSet>

#include <private/qguiapplication_p.h>
#include <qpa/qplatformtheme.h>

#include "mainwindow.h"

namespace {
// Un escritorio con los atajos estándar de otro: en offscreen Qt usa los de Windows.
class DesktopTheme : public QPlatformTheme
{
public:
    explicit DesktopTheme(KeyboardSchemes scheme) : m_scheme(scheme) {}
    QVariant themeHint(ThemeHint hint) const override
    {
        return hint == KeyboardScheme ? QVariant(int(m_scheme)) : QPlatformTheme::themeHint(hint);
    }

private:
    KeyboardSchemes m_scheme;
};
} // namespace

// Atajos de teclado de la ventana principal. Nacen de tres fallos reales, los tres
// invisibles desde el código: un atajo puede estar «puesto» y no funcionar.
//
//  - «Cerrar pestaña» usaba setShortcut(QKeySequence::Close), y en X11 esa
//    constante tiene DOS enlaces (Ctrl+F4 y Ctrl+W) de los que el singular se
//    queda con el primero: Ctrl+W no cerraba nada pese a estar documentado.
//  - «Buscar siguiente/anterior» (F3 / Mayús+F3) estaban en la ayuda pero no
//    existían en el código.
//  - «Preferencias» usaba QKeySequence::Preferences, que viene VACÍO fuera de
//    macOS: la entrada se quedaba sin atajo.
//
// Y, de propina, la comprobación que habría cazado el intento de arreglo: dos
// acciones con el mismo atajo lo dejan AMBIGUO y Qt no dispara ninguna (pasa si
// se usa QKeySequence::FindNext, que incluye Ctrl+G, ya tomado por «Ir a
// encabezado»).
class TestShortcuts : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void closeTabAcceptsCtrlW();
    void findNextAndPreviousAreBound();
    void preferencesHasAShortcut();
    void noTwoActionsShareAShortcut();
    void f10OpensTheMenuBar();
    void documentedShortcutsOnEveryDesktop_data();
    void documentedShortcutsOnEveryDesktop();

private:
    // Busca una acción por su texto visible en todos los menús de la ventana.
    static QAction *actionNamed(const MainWindow &w, const QString &text);
    // Todas las acciones de la barra de menús, submenús incluidos.
    static QList<QAction *> allActions(const MainWindow &w);
};

void TestShortcuts::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("md-editor-test"));
}

QList<QAction *> TestShortcuts::allActions(const MainWindow &w)
{
    QList<QAction *> out;
    QList<QMenu *> pending;
    for (QAction *a : w.menuBar()->actions())
        if (a->menu())
            pending << a->menu();
    while (!pending.isEmpty()) {
        QMenu *menu = pending.takeFirst();
        for (QAction *a : menu->actions()) {
            if (a->menu())
                pending << a->menu();
            else if (!a->isSeparator())
                out << a;
        }
    }
    return out;
}

QAction *TestShortcuts::actionNamed(const MainWindow &w, const QString &text)
{
    for (QAction *a : allActions(w)) {
        QString plain = a->text();
        plain.remove(QLatin1Char('&'));  // «&Preferencias...» -> «Preferencias...»
        if (plain == text)
            return a;
    }
    return nullptr;
}

void TestShortcuts::closeTabAcceptsCtrlW()
{
    MainWindow w;
    QAction *close = actionNamed(w, QStringLiteral("Cerrar pestaña"));
    QVERIFY(close);
    QVERIFY2(close->shortcuts().contains(QKeySequence(Qt::CTRL | Qt::Key_W)),
             "Ctrl+W debe cerrar la pestaña (la ayuda lo documenta)");
}

void TestShortcuts::findNextAndPreviousAreBound()
{
    MainWindow w;
    QAction *next = actionNamed(w, QStringLiteral("Buscar siguiente"));
    QAction *prev = actionNamed(w, QStringLiteral("Buscar anterior"));
    QVERIFY(next);
    QVERIFY(prev);
    QCOMPARE(next->shortcut(), QKeySequence(Qt::Key_F3));
    QCOMPARE(prev->shortcut(), QKeySequence(Qt::SHIFT | Qt::Key_F3));
}

void TestShortcuts::preferencesHasAShortcut()
{
    MainWindow w;
    QAction *prefs = actionNamed(w, QStringLiteral("Preferencias..."));
    QVERIFY(prefs);
    QVERIFY2(!prefs->shortcut().isEmpty(),
             "QKeySequence::Preferences viene vacío fuera de macOS: hay que suplirlo");
}

void TestShortcuts::noTwoActionsShareAShortcut()
{
    MainWindow w;
    QHash<QString, QString> owner;  // atajo -> primera acción que lo declaró
    for (QAction *a : allActions(w)) {
        for (const QKeySequence &seq : a->shortcuts()) {
            if (seq.isEmpty())
                continue;
            const QString key = seq.toString();
            const QString previous = owner.value(key);
            QVERIFY2(previous.isEmpty(),
                     qPrintable(QStringLiteral("Atajo ambiguo %1: «%2» y «%3»")
                                    .arg(key, previous, a->text())));
            owner.insert(key, a->text());
        }
    }
}

// El manual lo promete, y Qt por sí solo no lo hace en Linux.
void TestShortcuts::f10OpensTheMenuBar()
{
    MainWindow w;
    if (w.menuBar()->isNativeMenuBar())
        QSKIP("En macOS la barra de menús es del sistema");
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    QTest::keyClick(&w, Qt::Key_F10);
    QAction *first = w.menuBar()->actions().constFirst();
    QCOMPARE(w.menuBar()->activeAction(), first);
    QVERIFY(first->menu()->isVisible());
    first->menu()->close();

    // Oculta (modo sin distracciones), no se abre un menú suelto.
    w.menuBar()->hide();
    QTest::keyClick(&w, Qt::Key_F10);
    QVERIFY(!first->menu()->isVisible());
}

void TestShortcuts::documentedShortcutsOnEveryDesktop_data()
{
    QTest::addColumn<int>("scheme");
    QTest::newRow("Windows") << int(QPlatformTheme::WindowsKeyboardScheme);
    QTest::newRow("X11") << int(QPlatformTheme::X11KeyboardScheme);
    QTest::newRow("KDE") << int(QPlatformTheme::KdeKeyboardScheme);
    QTest::newRow("GNOME") << int(QPlatformTheme::GnomeKeyboardScheme);
}

// Lo que promete la tabla del manual. Con las constantes de Qt a secas, Ctrl+H no hacía nada en
// algunos escritorios, y Ctrl+Y en ninguno de Linux.
void TestShortcuts::documentedShortcutsOnEveryDesktop()
{
    QFETCH(int, scheme);
    DesktopTheme theme{QPlatformTheme::KeyboardSchemes(scheme)};
    const QScopedValueRollback<QPlatformTheme *> restore(QGuiApplicationPrivate::platform_theme,
                                                         &theme);
    MainWindow w;
    const QList<QPair<QString, QString>> documented{
        {QStringLiteral("Nuevo"), QStringLiteral("Ctrl+N")},
        {QStringLiteral("Abrir..."), QStringLiteral("Ctrl+O")},
        {QStringLiteral("Guardar"), QStringLiteral("Ctrl+S")},
        {QStringLiteral("Guardar como..."), QStringLiteral("Ctrl+Shift+S")},
        {QStringLiteral("Imprimir..."), QStringLiteral("Ctrl+P")},
        {QStringLiteral("Salir"), QStringLiteral("Ctrl+Q")},
        {QStringLiteral("Cerrar pestaña"), QStringLiteral("Ctrl+W")},
        {QStringLiteral("Deshacer"), QStringLiteral("Ctrl+Z")},
        {QStringLiteral("Rehacer"), QStringLiteral("Ctrl+Y")},
        {QStringLiteral("Rehacer"), QStringLiteral("Ctrl+Shift+Z")},
        {QStringLiteral("Buscar..."), QStringLiteral("Ctrl+F")},
        {QStringLiteral("Reemplazar..."), QStringLiteral("Ctrl+H")},
        {QStringLiteral("Negrita"), QStringLiteral("Ctrl+B")},
        {QStringLiteral("Cursiva"), QStringLiteral("Ctrl+I")},
        {QStringLiteral("Subrayado"), QStringLiteral("Ctrl+U")},
        {QStringLiteral("Superíndice"), QStringLiteral("Ctrl+Shift+E")},
        {QStringLiteral("Aumentar letra"), QStringLiteral("Ctrl++")},
        {QStringLiteral("Reducir letra"), QStringLiteral("Ctrl+-")},
        {QStringLiteral("Manual"), QStringLiteral("F1")},
    };
    for (const auto &[name, keys] : documented) {
        const QAction *action = actionNamed(w, name);
        QVERIFY2(action, qPrintable(name));
        QVERIFY2(action->shortcuts().contains(QKeySequence(keys)),
                 qPrintable(name + QStringLiteral(": ")
                            + QKeySequence::listToString(action->shortcuts())));
    }
    // El «+» del zoom está en la tecla del «=», con Mayús o sin ella: nadie más puede usarla.
    for (const QAction *a : allActions(w))
        for (const QKeySequence &seq : a->shortcuts())
            QVERIFY2(seq != QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Equal)
                         && seq != QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Plus),
                     qPrintable(a->text()));
    noTwoActionsShareAShortcut();
}

QTEST_MAIN(TestShortcuts)
#include "tst_shortcuts.moc"
