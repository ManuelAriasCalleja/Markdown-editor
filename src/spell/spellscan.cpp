/// \file
/// \brief Implementación de la tokenización de palabras y la selección de diccionario.

#include "spellscan.h"

#include <QChar>
#include <QHash>

#include <algorithm>

#include "installcmd.h"

namespace mdspell {

namespace {
bool isApostrophe(QChar c)
{
    return c == QLatin1Char('\'') || c == QChar(0x2019);  // ' y ’ tipográfico
}
// Escrituras sin espacios entre palabras (ideogramas chinos, kana japonés, hangul
// coreano y su puntuación). Para `isLetterOrNumber` son letras, así que una frase
// china entera salía como UNA palabra de decenas de caracteres, que ningún
// diccionario reconoce: el párrafo aparecía subrayado de punta a punta. Aquí
// cuentan como separador, de modo que no se corrigen y las palabras latinas que
// haya entremedias (`混合español`) sí se siguen extrayendo.
// (`mdexport` tiene su propia copia de estos rangos para decidir el motor de LaTeX:
// el corrector es opcional y la exportación no puede depender de él.)
bool isUnsegmentedScript(char32_t c)
{
    return (c >= 0x1100 && c <= 0x11FF)     // jamo hangul
        || (c >= 0x3000 && c <= 0x303F)     // puntuación china/japonesa
        || (c >= 0x3040 && c <= 0x30FF)     // hiragana y katakana
        || (c >= 0x3100 && c <= 0x318F)     // bopomofo y jamo de compatibilidad
        || (c >= 0x3400 && c <= 0x4DBF)     // ideogramas, extensión A
        || (c >= 0x4E00 && c <= 0x9FFF)     // ideogramas, bloque principal
        || (c >= 0xAC00 && c <= 0xD7AF)     // sílabas hangul
        || (c >= 0xF900 && c <= 0xFAFF)     // ideogramas de compatibilidad
        || (c >= 0xFF00 && c <= 0xFFEF)     // formas de ancho completo
        || (c >= 0x20000 && c <= 0x3FFFF);  // ideogramas, extensión B en adelante
}
// El carácter que empieza en `i`, entero: los de fuera del plano básico ocupan dos.
char32_t charAt(const QString &text, int i)
{
    const QChar c = text.at(i);
    if (c.isHighSurrogate() && i + 1 < text.size() && text.at(i + 1).isLowSurrogate())
        return QChar::surrogateToUcs4(c, text.at(i + 1));
    return c.unicode();
}
// Lo que solo puede ir detrás de una letra: las tildes sueltas de un texto descompuesto (como los
// de macOS), el guion opcional y las marcas de unión de algunas escrituras.
bool continuesWord(char32_t c)
{
    const QChar::Category category = QChar::category(c);
    return category == QChar::Mark_NonSpacing || category == QChar::Mark_SpacingCombining
        || c == 0x00AD || c == 0x200C || c == 0x200D;
}
// El signo de los ordinales (1.º, 2.ª, nº), que para Unicode es una letra.
bool isOrdinal(QChar c)
{
    return c == QChar(0x00BA) || c == QChar(0x00AA);
}
bool isWordChar(char32_t c)
{
    return (QChar::isLetterOrNumber(c) || (c < 0x10000 && isApostrophe(QChar(char16_t(c)))))
        && !isUnsegmentedScript(c);
}
}  // namespace

QList<Word> tokenize(const QString &text)
{
    QList<Word> words;
    const int n = text.size();
    int i = 0;
    while (i < n) {
        if (const char32_t c = charAt(text, i); !isWordChar(c)) {
            i += QChar::requiresSurrogates(c) ? 2 : 1;
            continue;
        }
        const int start = i;
        bool hasDigit = false;
        bool hasLetter = false;
        bool hasSymbolLetter = false;
        while (i < n && (isWordChar(charAt(text, i)) || continuesWord(charAt(text, i)))) {
            const char32_t c = charAt(text, i);
            if (QChar::requiresSurrogates(c))
                hasSymbolLetter = true;
            else if (QChar::isNumber(c))
                hasDigit = true;
            else if (QChar::isLetter(c))
                hasLetter = true;
            i += QChar::requiresSurrogates(c) ? 2 : 1;
        }
        // Tokens con dígitos (h2o, v1), con letras matemáticas (𝒞, 𝔸) o sin letras (solo
        // apóstrofos) no son palabras de un idioma natural.
        if (hasDigit || hasSymbolLetter || !hasLetter)
            continue;
        int ws = start;
        int we = i;
        if (std::any_of(text.cbegin() + ws, text.cbegin() + we, isOrdinal)) {
            // Lo de delante del punto es de la misma abreviatura: n.º, M.ª
            if (isOrdinal(text.at(ws)) && ws > 0 && text.at(ws - 1) == QLatin1Char('.')
                && !words.isEmpty() && words.last().length <= 2
                && words.last().start + words.last().length == ws - 1)
                words.removeLast();
            continue;
        }
        while (ws < we && isApostrophe(text.at(ws)))
            ++ws;
        while (we > ws && isApostrophe(text.at(we - 1)))
            --we;
        if (we > ws)
            words.append({ws, we - ws});
    }
    return words;
}

QString plainWord(const QString &word)
{
    QString plain = word;
    plain.remove(QChar(0x00AD));
    return plain.normalized(QString::NormalizationForm_C);
}

QString pickDictionary(const QString &lang, const QStringList &available)
{
    if (available.isEmpty())
        return QString();
    QString normalized = lang;
    normalized.replace(QLatin1Char('-'), QLatin1Char('_'));
    const QStringList parts = normalized.split(QLatin1Char('_'), Qt::SkipEmptyParts);
    if (parts.isEmpty())
        return QString();
    const QString base = parts.at(0).toLower();
    const QString region = parts.size() > 1 ? parts.at(1).toUpper() : QString();

    const auto findCi = [&available](const QString &want) -> QString {
        for (const QString &a : available)
            if (a.compare(want, Qt::CaseInsensitive) == 0)
                return a;
        return QString();
    };

    // 1) variante regional exacta (es_ES), 2) idioma base (es).
    if (!region.isEmpty()) {
        const QString hit = findCi(base + QLatin1Char('_') + region);
        if (!hit.isEmpty())
            return hit;
    }
    QString baseHit = findCi(base);  // no const: permite mover en el return
    if (!baseHit.isEmpty())
        return baseHit;

    // 3) cualquier variante regional del idioma (pt → pt_BR/pt_PT), determinista.
    QStringList variants;
    for (const QString &a : available)
        if (a.toLower().startsWith(base + QLatin1Char('_')))
            variants.append(a);
    variants.sort();
    return variants.isEmpty() ? QString() : variants.first();
}

bool hasHunspellDictionary(const QString &lang)
{
    // Lista corta y cerrada a propósito: solo las lenguas cuya escritura no separa
    // palabras con espacios, que es lo que Hunspell necesita para corregir. No es
    // una lista de «idiomas que no empaquetamos» —para esos sí existe diccionario y
    // sí hay que decirle al usuario que lo instale—, sino de los que no existen.
    static const QStringList kNoDictionary = {
        QStringLiteral("zh"),  // chino
        QStringLiteral("ja"),  // japonés
        QStringLiteral("ko"),  // coreano
    };
    QString key = lang.toLower();
    key.replace(QLatin1Char('-'), QLatin1Char('_'));
    return !kNoDictionary.contains(key.section(QLatin1Char('_'), 0, 0));
}

QString dictionaryPackage(const QString &lang)
{
    // es → hunspell-es; en_US → hunspell-en-us. Debian, Fedora y Arch usan la
    // misma convención de nombre (cambia el gestor, no el paquete).
    QString code = lang;
    code.replace(QLatin1Char('_'), QLatin1Char('-'));
    return QStringLiteral("hunspell-") + code.toLower();
}

QString dictionaryInstallCommand(const QString &lang, const QString &productType)
{
    // macOS y Windows no tienen repositorio de diccionarios: sin orden que dar.
    const mdinstall::Platform platform = mdinstall::platformFor(productType);
    if (platform == mdinstall::Platform::MacOS || platform == mdinstall::Platform::Windows)
        return QString();
    return mdinstall::packageCommand(platform, dictionaryPackage(lang));
}

namespace {
// Un diccionario del repositorio: con qué nombre se guarda y dónde está allí.
struct Download {
    QString name;
    QString path;
};
// Cada idioma lleva a una variante (las de scripts/fetch-dictionaries.sh, ver el .h), que es la que
// reciben los países que no están.
Download downloadFor(const QString &lang)
{
    static const QHash<QString, Download> kDownloads = {
        {QStringLiteral("es"), {QStringLiteral("es_ES"), QStringLiteral("es/es_ES")}},
        {QStringLiteral("es_mx"), {QStringLiteral("es_MX"), QStringLiteral("es/es_MX")}},
        {QStringLiteral("es_ar"), {QStringLiteral("es_AR"), QStringLiteral("es/es_AR")}},
        {QStringLiteral("en"), {QStringLiteral("en_US"), QStringLiteral("en/en_US")}},
        {QStringLiteral("en_gb"), {QStringLiteral("en_GB"), QStringLiteral("en/en_GB")}},
        {QStringLiteral("en_au"), {QStringLiteral("en_AU"), QStringLiteral("en/en_AU")}},
        {QStringLiteral("en_ca"), {QStringLiteral("en_CA"), QStringLiteral("en/en_CA")}},
        {QStringLiteral("en_za"), {QStringLiteral("en_ZA"), QStringLiteral("en/en_ZA")}},
        {QStringLiteral("de"), {QStringLiteral("de_DE"), QStringLiteral("de/de_DE_frami")}},
        {QStringLiteral("de_at"), {QStringLiteral("de_AT"), QStringLiteral("de/de_AT_frami")}},
        {QStringLiteral("de_ch"), {QStringLiteral("de_CH"), QStringLiteral("de/de_CH_frami")}},
        {QStringLiteral("fr"), {QStringLiteral("fr_FR"), QStringLiteral("fr_FR/dictionaries/fr")}},
        {QStringLiteral("it"), {QStringLiteral("it_IT"), QStringLiteral("it_IT/it_IT")}},
        {QStringLiteral("pt"), {QStringLiteral("pt_BR"), QStringLiteral("pt_BR/pt_BR")}},
        {QStringLiteral("pt_pt"), {QStringLiteral("pt_PT"), QStringLiteral("pt_PT/pt_PT")}},
        {QStringLiteral("pl"), {QStringLiteral("pl_PL"), QStringLiteral("pl_PL/pl_PL")}},
        {QStringLiteral("nl"), {QStringLiteral("nl_NL"), QStringLiteral("nl_NL/nl_NL")}},
        {QStringLiteral("ro"), {QStringLiteral("ro_RO"), QStringLiteral("ro/ro_RO")}},
    };
    QString key = lang.toLower();
    key.replace(QLatin1Char('-'), QLatin1Char('_'));
    const auto exact = kDownloads.constFind(key.section(QLatin1Char('_'), 0, 1));
    return exact != kDownloads.cend() ? *exact
                                      : kDownloads.value(key.section(QLatin1Char('_'), 0, 0));
}
}  // namespace

QString downloadName(const QString &lang)
{
    return downloadFor(lang).name;
}

QPair<QString, QString> dictionaryUrls(const QString &lang)
{
    const QString path = downloadFor(lang).path;
    if (path.isEmpty())
        return {};

    const QString base = QStringLiteral(
        "https://raw.githubusercontent.com/LibreOffice/dictionaries/master/");
    return {base + path + QStringLiteral(".aff"), base + path + QStringLiteral(".dic")};
}

} // namespace mdspell
