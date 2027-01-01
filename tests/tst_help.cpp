#include <QtTest>


#include <QAction>
#include <QApplication>
#include <QListWidget>
#include <QPalette>
#include <QScopeGuard>
#include <QTextBlock>
#include <QTextBrowser>
#include <algorithm>
#include <QFile>
#include <QHash>
#include <QMenu>
#include <QMenuBar>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTranslator>
#include <QXmlStreamReader>

#include "helpdialog.h"
#include "mainwindow.h"

// La ayuda son 20 archivos Markdown (dos documentos × diez idiomas) que nadie
// compila: un enlace del índice que no cae en ningún encabezado, o una sección
// que se añade en español y se olvida en las traducciones, no da ningún error —
// simplemente el usuario pulsa y no pasa nada, o lee un manual incompleto.
// Estas pruebas son el único sitio donde eso se nota.
class TestHelp : public QObject
{
    Q_OBJECT

private slots:
    void codeFollowsTheFont();
    void linksFollowTheTheme();
    void slugMatchesTheIndexConvention();
    void suffixPicksTheManualOfTheLanguage_data();
    void suffixPicksTheManualOfTheLanguage();
    void everyIndexLinkResolves_data();
    void everyIndexLinkResolves();
    void translationsHaveTheSameSections_data();
    void translationsHaveTheSameSections();
    void commandNamesMatchTheMenus_data();
    void commandNamesMatchTheMenus();
    void menuLettersAreUnique_data();
    void menuLettersAreUnique();

private:
    static QString readHelp(const QString &resource);
    static QStringList headings(const QString &markdown);
    static QStringList indexAnchors(const QString &markdown);
};

// Los diez idiomas con manual: el español es la base (sufijo vacío).
static const char *const kSuffixes[] = {"", "_en", "_de", "_fr", "_it",
                                        "_pt", "_pl", "_nl", "_ro", "_zh_CN"};
static const char *const kDocuments[] = {"help-app", "help-markdown"};

QString TestHelp::readHelp(const QString &resource)
{
    QFile f(QStringLiteral(":/help/") + resource + QStringLiteral(".md"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(f.readAll());
}

// Texto de cada encabezado ATX (`# …`, `## …`), en orden.
QStringList TestHelp::headings(const QString &markdown)
{
    static const QRegularExpression re(QStringLiteral("^(#{1,6})\\s+(.+?)\\s*$"),
                                       QRegularExpression::MultilineOption);
    QStringList out;
    auto it = re.globalMatch(markdown);
    while (it.hasNext())
        out << it.next().captured(2);
    return out;
}

// Destinos internos de los enlaces del índice: `[Texto](#ancla)` -> «ancla».
QStringList TestHelp::indexAnchors(const QString &markdown)
{
    static const QRegularExpression re(QStringLiteral("\\]\\(#([^)]+)\\)"));
    QStringList out;
    auto it = re.globalMatch(markdown);
    while (it.hasNext())
        out << it.next().captured(1);
    return out;
}

void TestHelp::slugMatchesTheIndexConvention()
{
    QCOMPARE(mdhelp::headingSlug(QStringLiteral("Enlaces e imágenes")),
             QStringLiteral("enlaces-e-imagenes"));
    QCOMPARE(mdhelp::headingSlug(QStringLiteral("Snippets (fragmentos reutilizables)")),
             QStringLiteral("snippets-fragmentos-reutilizables"));
    QCOMPARE(mdhelp::headingSlug(QStringLiteral("Extensiones que admite md-editor")),
             QStringLiteral("extensiones-que-admite-md-editor"));
}

// Qué manual abre cada idioma. Antes era un `switch` sobre `QLocale::Language`, que
// no podía distinguir el chino simplificado del tradicional (`QLocale::Chinese` vale
// para los dos) y había que ampliar a mano con cada manual nuevo. Ahora sale de la
// etiqueta canónica y de que el recurso exista, así que este test es lo que vigila
// las dos reglas: el idioma con manual abre el SUYO y el que no lo tiene cae al
// inglés, nunca a un visor vacío.
void TestHelp::suffixPicksTheManualOfTheLanguage_data()
{
    QTest::addColumn<QString>("code");
    QTest::addColumn<QString>("suffix");

    // El español es la base: sin sufijo. Vacío = «sin preferencia», que en el
    // diálogo llega solo si el locale del sistema tampoco dice nada.
    QTest::newRow("es") << QStringLiteral("es") << QString();
    QTest::newRow("es_ES") << QStringLiteral("es_ES") << QString();
    QTest::newRow("es-MX") << QStringLiteral("es-MX") << QString();
    QTest::newRow("vacio") << QString() << QString();

    // Los nueve traducidos, en cualquiera de sus formas.
    QTest::newRow("de") << QStringLiteral("de") << QStringLiteral("_de");
    QTest::newRow("de_AT") << QStringLiteral("de_AT") << QStringLiteral("_de");
    QTest::newRow("en_US") << QStringLiteral("en_US") << QStringLiteral("_en");
    QTest::newRow("fr") << QStringLiteral("fr") << QStringLiteral("_fr");
    QTest::newRow("it") << QStringLiteral("it") << QStringLiteral("_it");
    QTest::newRow("pt-BR") << QStringLiteral("pt-BR") << QStringLiteral("_pt");
    QTest::newRow("pl") << QStringLiteral("pl") << QStringLiteral("_pl");
    QTest::newRow("nl") << QStringLiteral("nl") << QStringLiteral("_nl");
    QTest::newRow("ro") << QStringLiteral("ro") << QStringLiteral("_ro");
    // El chino simplificado ya tiene manual; el sufijo lleva la región porque
    // `zh_TW` es otro recurso, no una variante del mismo (de ahí que las formas de
    // abajo, que canonizan a simplificado, abran las tres el mismo manual).
    QTest::newRow("zh_CN") << QStringLiteral("zh_CN") << QStringLiteral("_zh_CN");
    QTest::newRow("zh") << QStringLiteral("zh") << QStringLiteral("_zh_CN");
    QTest::newRow("zh-Hans") << QStringLiteral("zh-Hans") << QStringLiteral("_zh_CN");
    QTest::newRow("zh_SG") << QStringLiteral("zh_SG") << QStringLiteral("_zh_CN");

    // Sin manual traducido → inglés. El chino tradicional sigue aquí: canoniza a
    // `zh_TW`, para el que no hay `help-app_zh_TW.md`, así que cae al inglés en vez
    // de abrir el simplificado.
    QTest::newRow("zh_TW") << QStringLiteral("zh_TW") << QStringLiteral("_en");
    QTest::newRow("zh_HK") << QStringLiteral("zh_HK") << QStringLiteral("_en");
    QTest::newRow("ja") << QStringLiteral("ja") << QStringLiteral("_en");
    QTest::newRow("desconocido") << QStringLiteral("qqq_XX") << QStringLiteral("_en");
}

void TestHelp::suffixPicksTheManualOfTheLanguage()
{
    QFETCH(QString, code);
    QFETCH(QString, suffix);
    QCOMPARE(mdhelp::helpSuffixForLanguage(code), suffix);
    // El sufijo que devuelva tiene que llevar a un manual que se pueda leer: es la
    // única forma de que el diálogo no se abra en blanco.
    for (const char *doc : kDocuments)
        QVERIFY(!readHelp(QString::fromLatin1(doc) + suffix).isEmpty());
}

void TestHelp::everyIndexLinkResolves_data()
{
    QTest::addColumn<QString>("resource");
    for (const char *doc : kDocuments)
        for (const char *suffix : kSuffixes) {
            const QString res = QString::fromLatin1(doc) + QString::fromLatin1(suffix);
            QTest::newRow(qPrintable(res)) << res;
        }
}

void TestHelp::everyIndexLinkResolves()
{
    QFETCH(QString, resource);
    const QString md = readHelp(resource);
    QVERIFY2(!md.isEmpty(), qPrintable(QStringLiteral("no se pudo leer %1").arg(resource)));

    QSet<QString> slugs;
    for (const QString &h : headings(md))
        slugs.insert(mdhelp::headingSlug(h));

    const QStringList anchors = indexAnchors(md);
    QVERIFY2(!anchors.isEmpty(), "el documento debería tener índice");
    for (const QString &anchor : anchors)
        QVERIFY2(slugs.contains(anchor),
                 qPrintable(QStringLiteral("%1: el índice apunta a «%2», que no es "
                                           "ningún encabezado del documento")
                                .arg(resource, anchor)));
}

void TestHelp::translationsHaveTheSameSections_data()
{
    QTest::addColumn<QString>("document");
    QTest::addColumn<QString>("suffix");
    for (const char *doc : kDocuments)
        for (const char *suffix : kSuffixes) {
            if (*suffix == '\0')
                continue;  // el español es la referencia
            QTest::newRow(qPrintable(QString::fromLatin1(doc) + QString::fromLatin1(suffix)))
                << QString::fromLatin1(doc) << QString::fromLatin1(suffix);
        }
}

void TestHelp::translationsHaveTheSameSections()
{
    QFETCH(QString, document);
    QFETCH(QString, suffix);
    // No se comparan los textos (están traducidos), sino la ESTRUCTURA: mismo
    // número de encabezados y mismo número de entradas de índice. Es lo que se
    // desincroniza al documentar algo nuevo y traducirlo solo a medias.
    const QStringList base = headings(readHelp(document));
    const QStringList other = headings(readHelp(document + suffix));
    QVERIFY2(base.size() == other.size(),
             qPrintable(QStringLiteral("%1%2 tiene %3 encabezados y el español %4: "
                                       "falta traducir alguna sección")
                            .arg(document, suffix)
                            .arg(other.size())
                            .arg(base.size())));
    QCOMPARE(indexAnchors(readHelp(document + suffix)).size(),
             indexAnchors(readHelp(document)).size());
}

void TestHelp::codeFollowsTheFont()
{
    HelpDialog dialog;
    int code = 0;
    const QTextDocument *doc = dialog.findChild<QTextBrowser *>()->document();
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            code += it.fragment().charFormat().fontFixedPitch();
            QVERIFY(!it.fragment().charFormat().hasProperty(QTextFormat::FontPointSize));
        }
    QVERIFY(code > 0);
}

void TestHelp::linksFollowTheTheme()
{
    HelpDialog dialog;
    dialog.show();
    const QTextDocument *doc = dialog.findChild<QTextBrowser *>()->document();
    const auto colors = [doc] {
        QSet<QRgb> out;
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
            for (auto it = b.begin(); !it.atEnd(); ++it)
                if (!it.fragment().charFormat().anchorHref().isEmpty())
                    out << it.fragment().charFormat().foreground().color().rgb();
        return out;
    };
    const QPalette before = QApplication::palette();
    const QScopeGuard restore([&before] { QApplication::setPalette(before); });
    for (const QColor &link : {QColor(1, 2, 3), QColor(90, 160, 255)}) {
        QPalette palette = before;
        palette.setColor(QPalette::Link, link);
        QApplication::setPalette(palette);
        QCoreApplication::processEvents();
        QCOMPARE(colors(), QSet<QRgb>{link.rgb()});
        dialog.findChild<QListWidget *>()->setCurrentRow(link.red() == 1 ? 1 : 0);
        QCOMPARE(colors(), QSet<QRgb>{link.rgb()});
    }
}

namespace {
// Traduce leyendo el .ts: los .qm van dentro del ejecutable, que aquí no está.
class TsTranslator : public QTranslator
{
public:
    explicit TsTranslator(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return;
        QXmlStreamReader xml(&f);
        QString context;
        QString source;
        while (!xml.atEnd()) {
            if (xml.readNext() != QXmlStreamReader::StartElement)
                continue;
            if (xml.name() == QLatin1String("name"))
                context = xml.readElementText();
            else if (xml.name() == QLatin1String("source"))
                source = xml.readElementText();
            else if (xml.name() == QLatin1String("translation"))
                m_texts.insert(context + QLatin1Char('\n') + source,
                               xml.readElementText(QXmlStreamReader::IncludeChildElements));
        }
    }
    bool isEmpty() const override { return m_texts.isEmpty(); }
    QString translate(const char *context, const char *source, const char *, int) const override
    {
        return m_texts.value(QString::fromUtf8(context) + QLatin1Char('\n')
                             + QString::fromUtf8(source));
    }

private:
    QHash<QString, QString> m_texts;
};

// Un nombre sin lo que el manual no pone: la tecla subrayada («&Ver», «视图(&V)»), los
// puntos suspensivos del final.
QString plainName(QString name)
{
    static const QRegularExpression mnemonic(QStringLiteral("\\(&\\w\\)"));
    static const QRegularExpression dots(QStringLiteral("(\\.\\.\\.|…)$"));
    name.remove(mnemonic).remove(QLatin1Char('&'));
    return name.simplified().remove(dots);
}

// Lo que va en negrita, fuera de los bloques de código.
QStringList boldTexts(QString markdown)
{
    static const QRegularExpression fence(QStringLiteral("^```.*?^```"),
                                          QRegularExpression::MultilineOption
                                              | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression bold(QStringLiteral("\\*\\*((?:(?!\\*\\*).)+)\\*\\*"),
                                         QRegularExpression::DotMatchesEverythingOption);
    markdown.remove(fence);
    QStringList out;
    auto it = bold.globalMatch(markdown);
    while (it.hasNext())
        out << it.next().captured(1);
    return out;
}

// ¿Existe esta ruta de menús? Cada paso tiene que estar dentro del anterior.
bool menuPathExists(const QMenuBar *bar, const QStringList &path)
{
    QList<QAction *> level = bar->actions();
    for (const QString &step : path) {
        const auto it = std::find_if(level.cbegin(), level.cend(), [&](const QAction *a) {
            return plainName(a->text()).compare(plainName(step), Qt::CaseInsensitive) == 0;
        });
        if (it == level.cend())
            return false;
        level = (*it)->menu() ? (*it)->menu()->actions() : QList<QAction *>();
    }
    return true;
}

// Los nombres de todas las órdenes de los menús, sin su sitio.
void collectNames(const QList<QAction *> &actions, QStringList *out)
{
    for (const QAction *a : actions) {
        *out << a->text();
        if (a->menu())
            collectNames(a->menu()->actions(), out);
    }
}
} // namespace

void TestHelp::commandNamesMatchTheMenus_data()
{
    QTest::addColumn<QString>("suffix");
    for (const char *suffix : kSuffixes)
        QTest::newRow(*suffix ? suffix + 1 : "es") << QString::fromLatin1(suffix);
}

// Quien lee «Ver → Tema» va a buscar exactamente eso. Las traducciones del manual y las de
// la interfaz se hacen por separado, y habían acabado usando palabras distintas.
void TestHelp::commandNamesMatchTheMenus()
{
    QFETCH(QString, suffix);
    // Las órdenes en español, en el mismo orden que las del idioma que se mira.
    QStringList spanish;
    {
        const MainWindow w;
        collectNames(w.menuBar()->actions(), &spanish);
    }
    const TsTranslator translator(QStringLiteral(TRANSLATIONS_DIR "/md-editor") + suffix
                                  + QStringLiteral(".ts"));
    if (!suffix.isEmpty()) {
        QVERIFY(!translator.isEmpty());
        QVERIFY(QCoreApplication::installTranslator(const_cast<TsTranslator *>(&translator)));
    }
    const MainWindow w;
    QStringList translated;
    collectNames(w.menuBar()->actions(), &translated);
    QCOMPARE(translated.size(), spanish.size());
    QHash<QString, QString> nameOf;
    for (int i = 0; i < spanish.size(); ++i)
        nameOf.insert(plainName(spanish.at(i)), plainName(translated.at(i)));

    static const QRegularExpression section(QStringLiteral("^(?=#+ )"),
                                            QRegularExpression::MultilineOption);
    QStringList wrong;
    for (const char *doc : kDocuments) {
        const QString resource = QString::fromLatin1(doc);
        const QString manual = readHelp(resource + suffix);
        int paths = 0;
        for (const QString &text : boldTexts(manual)) {
            if (!text.contains(QStringLiteral("→")))
                continue;
            ++paths;
            if (!menuPathExists(w.menuBar(), text.split(QStringLiteral("→"))))
                wrong << text.simplified();
        }
        QVERIFY(paths > 0);

        // Las órdenes que el manual en español cita sueltas, en la misma sección.
        const QStringList base = readHelp(resource).split(section);
        const QStringList other = manual.split(section);
        QCOMPARE(other.size(), base.size());
        for (int i = 0; i < base.size(); ++i) {
            QStringList cited;
            for (const QString &text : boldTexts(other.at(i)))
                cited << plainName(text);
            for (const QString &text : boldTexts(base.at(i))) {
                const QString name = nameOf.value(plainName(text));
                if (!name.isEmpty() && cited.filter(name, Qt::CaseInsensitive).isEmpty())
                    wrong << QStringLiteral("%1 (falta «%2»)").arg(text.simplified(), name);
            }
        }
    }
    QVERIFY2(wrong.isEmpty(),
             qPrintable(QStringLiteral("el manual nombra órdenes que no están en los menús: %1")
                            .arg(wrong.join(QStringLiteral(" | ")))));
}

void TestHelp::menuLettersAreUnique_data()
{
    commandNamesMatchTheMenus_data();
}

// Con dos entradas de la misma letra, la tecla solo selecciona: en francés, Alt+A eran dos menús.
void TestHelp::menuLettersAreUnique()
{
    QFETCH(QString, suffix);
    const TsTranslator translator(QStringLiteral(TRANSLATIONS_DIR "/md-editor") + suffix
                                  + QStringLiteral(".ts"));
    if (!suffix.isEmpty())
        QVERIFY(QCoreApplication::installTranslator(const_cast<TsTranslator *>(&translator)));
    const MainWindow w;
    QList<QList<QAction *>> levels{w.menuBar()->actions()};
    for (const QAction *top : w.menuBar()->actions())
        levels << top->menu()->actions();
    for (const QList<QAction *> &level : std::as_const(levels)) {
        QHash<QKeySequence, QString> owner;
        for (const QAction *a : level) {
            const QKeySequence key = QKeySequence::mnemonic(a->text());
            if (key.isEmpty())
                continue;
            QVERIFY2(!owner.contains(key),
                     qPrintable(owner.value(key) + QStringLiteral(" / ") + a->text()));
            owner.insert(key, a->text());
        }
    }
    // Ninguna se queda sin la suya en la barra, que es por donde se entra. En macOS no las hay.
    if (QKeySequence::mnemonic(QStringLiteral("&A")).isEmpty())
        return;
    for (const QAction *top : w.menuBar()->actions())
        QVERIFY2(!QKeySequence::mnemonic(top->text()).isEmpty(), qPrintable(top->text()));
}

QTEST_MAIN(TestHelp)
#include "tst_help.moc"
