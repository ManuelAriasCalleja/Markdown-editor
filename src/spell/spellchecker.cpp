/// \file
/// \brief Implementación del motor de corrección: carga de diccionarios y consulta a Hunspell.

#include "spellchecker.h"

#include "legacytext.h"
#include "spellscan.h"

#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QSet>

#ifdef HAVE_HUNSPELL
#include <optional>
#include <string>

#include <hunspell/hunspell.hxx>
#endif

namespace {

// Rutas donde buscar los .aff/.dic. Incluye las del sistema (Linux) y, para
// empaquetados portables, un directorio junto al binario; las que no existan se
// ignoran solas, así que no hace falta código por plataforma.
QStringList searchPaths()
{
    QStringList paths;
    const QString appDir = QCoreApplication::applicationDirPath();
    // La primera es la del usuario y va DELANTE a propósito: es la única en la que
    // se puede escribir (dentro de un AppImage, un .app o Archivos de programa no),
    // así que es donde caen los diccionarios que el propio programa descarga o que
    // el usuario copia a mano, y desde ahí puede sustituir al del sistema.
    paths << SpellChecker::userDictionaryDir()
          << appDir + QStringLiteral("/dictionaries")               // junto al .exe (Windows) / binario
          << appDir + QStringLiteral("/../Resources/dictionaries")  // dentro del .app (macOS)
          << appDir + QStringLiteral("/../share/hunspell")          // <prefix>/share/hunspell (instalación)
          << QStringLiteral("/usr/share/hunspell")                  // diccionarios del sistema (Linux)
          << QStringLiteral("/usr/share/myspell/dicts")
          << QStringLiteral("/usr/share/myspell");
    return paths;
}

// Basenames de diccionario disponibles (un .dic con su .aff al lado) → el
// directorio donde está cada uno. El primero gana si hay duplicados.
QHash<QString, QString> availableDictionaries()
{
    QHash<QString, QString> result;
    for (const QString &dirPath : searchPaths()) {
        QDir dir(dirPath);
        if (!dir.exists())
            continue;
        for (const QFileInfo &fi : dir.entryInfoList({QStringLiteral("*.dic")}, QDir::Files)) {
            const QString base = fi.completeBaseName();
            if (!result.contains(base)
                && QFileInfo::exists(dir.filePath(base + QStringLiteral(".aff"))))
                result.insert(base, dirPath);
        }
    }
    return result;
}

}  // namespace

struct SpellChecker::Impl {
    QString language;
    QSet<QString> ignored;
    QSet<QString> personal;
#ifdef HAVE_HUNSPELL
    std::unique_ptr<Hunspell> hunspell;
    // Un diccionario va en UTF-8 o en una codificación de un byte por letra, y espera las
    // palabras en la suya. `alphabet` son los caracteres de esa codificación.
    bool utf8 = true;
    QString alphabet;
    QHash<QChar, char> codes;

    void setEncoding(const QString &name)
    {
        utf8 = name.isEmpty() || name.compare(QLatin1String("UTF-8"), Qt::CaseInsensitive) == 0;
        alphabet = utf8 ? QString() : mdlegacy::alphabet(name);
        codes.clear();
        for (int i = 1; i < alphabet.size(); ++i)
            if (!alphabet.at(i).isNull())
                codes.insert(alphabet.at(i), char(i));
        if (codes.contains(QLatin1Char('\'')) && !codes.contains(QChar(0x2019)))
            codes.insert(QChar(0x2019), '\'');  // «l’amico», con el apóstrofo de imprenta
    }
    // Sin valor si la palabra lleva algo que esa codificación no tiene.
    std::optional<std::string> encode(const QString &word) const
    {
        if (utf8)
            return word.toStdString();
        std::string bytes;
        for (const QChar c : word) {
            const auto code = codes.constFind(c);
            if (code == codes.cend())
                return std::nullopt;
            bytes += *code;
        }
        return bytes;
    }
    QString decode(const std::string &s) const
    {
        if (utf8)
            return QString::fromStdString(s);
        QString word;
        for (const char c : s)
            if (const auto at = static_cast<unsigned char>(c); at < alphabet.size())
                word += alphabet.at(at);
        return word;
    }
    void add(const QString &word) const
    {
        if (const auto bytes = encode(word))
            hunspell->add(*bytes);
    }
#endif
};

SpellChecker::SpellChecker() : d(std::make_unique<Impl>()) {}
SpellChecker::~SpellChecker() = default;

bool SpellChecker::setLanguage(const QString &lang)
{
#ifdef HAVE_HUNSPELL
    const QHash<QString, QString> dicts = availableDictionaries();
    const QString pick = mdspell::pickDictionary(lang, dicts.keys());
    if (pick.isEmpty()) {
        d->hunspell.reset();
        d->language.clear();
        return false;
    }
    if (d->hunspell && d->language == pick)
        return true;  // ya cargado: no recargar (carga perezosa)

    const QDir dir(dicts.value(pick));
    const QString aff = dir.filePath(pick + QStringLiteral(".aff"));
    const QString dic = dir.filePath(pick + QStringLiteral(".dic"));
    d->hunspell = std::make_unique<Hunspell>(aff.toLocal8Bit().constData(),
                                             dic.toLocal8Bit().constData());
    d->setEncoding(QString::fromLatin1(d->hunspell->get_dic_encoding()));
    d->language = pick;
    // Repuebla el diccionario en memoria con las palabras personales.
    for (const QString &w : std::as_const(d->personal))
        d->add(w);
    return true;
#else
    Q_UNUSED(lang);
    return false;
#endif
}

bool SpellChecker::isAvailable() const
{
#ifdef HAVE_HUNSPELL
    return d->hunspell != nullptr;
#else
    return false;
#endif
}

bool SpellChecker::isCorrect(const QString &written) const
{
    const QString word = mdspell::plainWord(written);
    if (word.isEmpty() || d->ignored.contains(word) || d->personal.contains(word))
        return true;
#ifdef HAVE_HUNSPELL
    if (!d->hunspell)
        return true;
    if (!d->utf8 && d->alphabet.isEmpty())
        return true;  // no se sabe leer este diccionario: mejor callar que marcarlo todo
    const auto spelled = [this](const QString &form) {
        const auto bytes = d->encode(form);
        return bytes && d->hunspell->spell(*bytes);
    };
    if (spelled(word))
        return true;
    // Las marcas de unión se escriben en persa o en hindi; en los demás idiomas sobran.
    QString bare = word;
    bare.remove(QChar(0x200C)).remove(QChar(0x200D));
    return bare != word && spelled(bare);
#else
    return true;  // sin motor no marcamos nada
#endif
}

QStringList SpellChecker::suggestions(const QString &word) const
{
    QStringList out;
#ifdef HAVE_HUNSPELL
    if (const auto bytes = d->hunspell ? d->encode(mdspell::plainWord(word)) : std::nullopt) {
        for (const std::string &s : d->hunspell->suggest(*bytes))
            out << d->decode(s);
    }
#else
    Q_UNUSED(word);
#endif
    return out;
}

void SpellChecker::ignoreWord(const QString &word)
{
    if (!word.isEmpty())
        d->ignored.insert(mdspell::plainWord(word));
}

void SpellChecker::addToPersonal(const QString &written)
{
    const QString word = mdspell::plainWord(written);
    if (word.isEmpty())
        return;
    d->personal.insert(word);
#ifdef HAVE_HUNSPELL
    if (d->hunspell)
        d->add(word);
#endif
}

QStringList SpellChecker::personalWords() const
{
    return QStringList(d->personal.values());
}

void SpellChecker::setPersonalWords(const QStringList &words)
{
    d->personal = QSet<QString>(words.cbegin(), words.cend());
#ifdef HAVE_HUNSPELL
    if (d->hunspell)
        for (const QString &w : words)
            d->add(w);
#endif
}

QStringList SpellChecker::availableLanguages()
{
    QStringList langs = availableDictionaries().keys();
    langs.sort();
    return langs;
}

bool SpellChecker::isEngineAvailable()
{
#ifdef HAVE_HUNSPELL
    return true;
#else
    return false;
#endif
}

QString SpellChecker::userDictionaryDir()
{
    // AppLocalDataLocation es escribible en las tres plataformas (~/.local/share,
    // %LOCALAPPDATA%, ~/Library/Application Support) y sobrevive a actualizar el
    // programa, al contrario que la carpeta del ejecutable.
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
           + QStringLiteral("/dictionaries");
}
