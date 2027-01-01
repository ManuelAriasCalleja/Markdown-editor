/// \file
/// \brief Implementación de la normalización de códigos de idioma.

#include "langtag.h"

#include <QCoreApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

namespace {

// Botones estándar de Qt. Están aquí para que lupdate los lleve a nuestras traducciones: Qt no
// está en rumano, y en los demás idiomas valen si faltan las suyas. El segundo grupo es el que
// usa Qt en los escritorios con GTK.
[[maybe_unused]] constexpr const char *kStandardButtons[] = {
    QT_TRANSLATE_NOOP("QPlatformTheme", "OK"),
    QT_TRANSLATE_NOOP("QPlatformTheme", "Save"),
    QT_TRANSLATE_NOOP("QPlatformTheme", "Discard"),
    QT_TRANSLATE_NOOP("QPlatformTheme", "Cancel"),
    QT_TRANSLATE_NOOP("QPlatformTheme", "Close"),
    QT_TRANSLATE_NOOP("QPlatformTheme", "&Yes"),
    QT_TRANSLATE_NOOP("QPlatformTheme", "&No"),
    QT_TRANSLATE_NOOP("QGnomeTheme", "&OK"),
    QT_TRANSLATE_NOOP("QGnomeTheme", "&Save"),
    QT_TRANSLATE_NOOP("QGnomeTheme", "&Cancel"),
    QT_TRANSLATE_NOOP("QGnomeTheme", "&Close"),
    QT_TRANSLATE_NOOP("QGnomeTheme", "Close without Saving"),
};

}  // namespace

bool mdlang::loadQtTranslation(QTranslator &translator, const QLocale &locale)
{
    const QString tag = canonicalTag(locale.name());
    const QString name = QStringLiteral("qtbase");
    for (const QString &dir : {QStringLiteral(":/i18n"),
                               QLibraryInfo::path(QLibraryInfo::TranslationsPath)}) {
        if (translator.load(locale, name, QStringLiteral("_"), dir)
            || translator.load(name + QLatin1Char('_') + tag, dir)
            || (locale.language() == QLocale::Portuguese
                && translator.load(name + QStringLiteral("_pt_BR"), dir)))
            return true;
    }
    return false;
}

QString mdlang::canonicalTag(const QString &code)
{
    if (code.isEmpty())
        return {};

    QString norm = code;
    norm.replace(QLatin1Char('-'), QLatin1Char('_'));

    // Solo el chino se consulta a QLocale, y solo para leer su sistema de escritura.
    // Para los demás vale el prefijo de la cadena: pasar por QLocale un código que no
    // reconoce devuelve el locale «C», y de ahí saldría un idioma que nadie pidió.
    const QLocale loc(norm);
    if (loc.language() == QLocale::Chinese) {
        return loc.script() == QLocale::TraditionalHanScript ? QStringLiteral("zh_TW")
                                                             : QStringLiteral("zh_CN");
    }
    return norm.section(QLatin1Char('_'), 0, 0).toLower();
}
