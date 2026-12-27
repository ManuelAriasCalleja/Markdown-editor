#include <QtTest>

#include <QSet>

#include "admonitions.h"
#include "themespec.h"
#include "typography.h"

using namespace mdtheme;

// Pruebas del catálogo de temas. La prueba estrella es la de contraste: cada
// tema debe garantizar legibilidad fondo/texto. Si alguien añade un tema con
// una combinación de bajo contraste (un gris medio sobre fondo oscuro, p. ej.),
// esta prueba falla y lo impide.
class TestThemeSpec : public QObject
{
    Q_OBJECT

private slots:
    void contrastRatioIsSymmetricAndBounded();
    void everyThemeHasReadableText();
    void everyThemeHasReadableUiElements();
    void everyThemeHasReadableSyntax();
    void everyThemeHasContrastingSearchColors();
    void catalogIsWellFormed();
    void keyRoundTrip();
    void unknownKeyFallsBack();
    void legacyDarkKeyMapsToDark();
};

void TestThemeSpec::contrastRatioIsSymmetricAndBounded()
{
    // Negro sobre blanco: el máximo de WCAG, 21:1.
    const double bw = contrastRatio(Qt::black, Qt::white);
    QVERIFY(qAbs(bw - 21.0) < 0.1);
    QCOMPARE(contrastRatio(Qt::white, Qt::black), bw);  // simétrico
    QCOMPARE(contrastRatio(Qt::white, Qt::white), 1.0); // mismo color: 1:1
}

void TestThemeSpec::everyThemeHasReadableText()
{
    // Texto de cuerpo: exigimos nivel AAA (>= 7:1), que es el objetivo de
    // legibilidad del proyecto, en sus dos fondos (documento y cromo).
    for (const ThemeSpec &t : allThemes()) {
        const QByteArray name = t.key.toUtf8();
        QVERIFY2(contrastRatio(t.text, t.base) >= 7.0, name + " text/base");
        QVERIFY2(contrastRatio(t.windowText, t.window) >= 7.0,
                 name + " windowText/window");
    }
}

void TestThemeSpec::everyThemeHasReadableUiElements()
{
    // Resto de elementos de interfaz: nivel AA (>= 4.5:1). Cada color se mide
    // contra el fondo sobre el que se dibuja realmente.
    for (const ThemeSpec &t : allThemes()) {
        const QByteArray name = t.key.toUtf8();
        QVERIFY2(contrastRatio(t.textSecondary, t.base) >= 4.5,
                 name + " textSecondary/base");
        QVERIFY2(contrastRatio(t.textSecondary, t.window) >= 4.5,
                 name + " textSecondary/window");
        QVERIFY2(contrastRatio(t.link, t.base) >= 4.5, name + " link/base");
        QVERIFY2(contrastRatio(t.buttonText, t.button) >= 4.5,
                 name + " buttonText/button");
        QVERIFY2(contrastRatio(t.highlightedText, t.highlight) >= 4.5,
                 name + " highlightedText/highlight");
        QVERIFY2(contrastRatio(t.tooltipText, t.tooltipBase) >= 4.5,
                 name + " tooltipText/tooltipBase");
    }
}

void TestThemeSpec::everyThemeHasReadableSyntax()
{
    // El resaltado de código y las fórmulas son tinta que se dibuja sobre la
    // página (rol Base): exigimos AA (>= 4.5:1) para cada color en cada tema. Es
    // la garantía, verificada en compilación, de que ningún color de tinta queda
    // de bajo contraste sobre el fondo (independiente del sistema operativo).
    for (const ThemeSpec &t : allThemes()) {
        const QByteArray name = t.key.toUtf8();
        const struct { const char *label; QColor color; } inks[] = {
            {"keyword", t.syntax.keyword}, {"string", t.syntax.string},
            {"comment", t.syntax.comment}, {"number", t.syntax.number},
            {"math", t.syntax.math},
        };
        for (const auto &ink : inks)
            QVERIFY2(contrastRatio(ink.color, t.base) >= 4.5,
                     name + " syntax." + ink.label + "/base");
    }
}

void TestThemeSpec::everyThemeHasContrastingSearchColors()
{
    // Lo encontrado al buscar tiene que verse sobre cualquier fondo que pueda tener
    // debajo, no solo sobre la página limpia: también con la luz cálida al máximo
    // (azul −16 %, verde −5 %) y en código, citas y admoniciones (tintes translúcidos).
    const auto over = [](const QColor &tint, const QColor &base) {
        const double a = tint.alphaF();
        return QColor(qRound(tint.red() * a + base.red() * (1 - a)),
                      qRound(tint.green() * a + base.green() * (1 - a)),
                      qRound(tint.blue() * a + base.blue() * (1 - a)));
    };
    for (const ThemeSpec &t : allThemes()) {
        const SearchColors &s = t.search;
        const QColor warm(t.base.red(), qRound(t.base.green() * 0.95),
                          qRound(t.base.blue() * 0.84));
        QList<QPair<QByteArray, QColor>> grounds;
        for (const QColor &page : {t.base, warm}) {
            grounds.append({"página", page});
            grounds.append({"código", over(mdtypography::codeBackground(), page)});
            grounds.append({"cita", over(mdtypography::quoteBackground(), page)});
            for (const char *kind : {"NOTE", "TIP", "IMPORTANT", "WARNING", "CAUTION"}) {
                QColor tint = mdadmonition::accentFor(QString::fromLatin1(kind));
                tint.setAlpha(28);
                grounds.append({kind, over(tint, page)});
            }
        }
        const auto check = [&t](double ratio, double wanted, const QByteArray &what) {
            const QByteArray text = t.key.toUtf8() + ": " + what + " = "
                                    + QByteArray::number(ratio, 'f', 2);
            QVERIFY2(ratio >= wanted, text);
        };
        // 3:1 es lo que pide WCAG (1.4.11) a lo que se distingue por su color. Sobre los
        // tintes se admite algo menos: un naranja más oscuro emborrona la tinta negra.
        for (const auto &ground : std::as_const(grounds)) {
            check(contrastRatio(s.match, ground.second), ground.first == "página" ? 3.0 : 2.5,
                  "coincidencia/" + ground.first);
            check(contrastRatio(s.current, ground.second), 3.0, "actual/" + ground.first);
        }
        check(contrastRatio(s.matchText, s.match), 4.5, "tinta/coincidencia");
        check(contrastRatio(s.currentText, s.current), 4.5, "tinta/actual");
        // La actual se distingue de las demás también sin ver los colores.
        check(contrastRatio(s.current, s.match), 2.0, "actual/coincidencia");
    }
}

void TestThemeSpec::catalogIsWellFormed()
{
    const QList<ThemeSpec> &themes = allThemes();
    QCOMPARE(themes.size(), 8);

    QSet<QString> keys;
    for (const ThemeSpec &t : themes) {
        QVERIFY2(!t.key.isEmpty(), "clave vacía");
        QVERIFY2(!t.displayName.isEmpty(), "nombre vacío");
        QVERIFY2(!keys.contains(t.key), t.key.toUtf8());  // claves únicas
        keys.insert(t.key);
    }

    // Los temas oscuros declarados como tal y los claros como tal.
    QVERIFY(specFor(ThemeId::Light).isDark == false);
    QVERIFY(specFor(ThemeId::GitHubLight).isDark == false);
    QVERIFY(specFor(ThemeId::Dark).isDark);
    QVERIFY(specFor(ThemeId::GitHubDark).isDark);
    QVERIFY(specFor(ThemeId::Monokai).isDark);
    QVERIFY(specFor(ThemeId::HighContrast).isDark);
    QVERIFY(specFor(ThemeId::SolarizedLight).isDark == false);
    QVERIFY(specFor(ThemeId::SolarizedDark).isDark);
}

void TestThemeSpec::keyRoundTrip()
{
    for (const ThemeSpec &t : allThemes()) {
        QCOMPARE(keyForId(t.id), t.key);
        QCOMPARE(idFromKey(t.key, ThemeId::Light), t.id);
    }
}

void TestThemeSpec::unknownKeyFallsBack()
{
    QCOMPARE(idFromKey(QStringLiteral("no-existe"), ThemeId::Monokai),
             ThemeId::Monokai);
    QCOMPARE(idFromKey(QString(), ThemeId::Dark), ThemeId::Dark);
}

void TestThemeSpec::legacyDarkKeyMapsToDark()
{
    // La migración de AppSettings reutilizará estas claves: "dark"/"light".
    QCOMPARE(idFromKey(QStringLiteral("dark"), ThemeId::Light), ThemeId::Dark);
    QCOMPARE(idFromKey(QStringLiteral("light"), ThemeId::Dark), ThemeId::Light);
}

QTEST_APPLESS_MAIN(TestThemeSpec)
#include "tst_themespec.moc"
