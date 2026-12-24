/// \file
/// \brief Implementación del reconocimiento de codificaciones antiguas.

#include "legacytext.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QStringConverter>

#include <algorithm>
#include <array>

namespace mdlegacy {

namespace {

const QString kWestern = QStringLiteral("windows-1252");
const QString kLatin9 = QStringLiteral("ISO-8859-15");
const QString kDos = QStringLiteral("IBM850");

// 0x80–0x9F de Windows-1252 (0 = sin asignar); el resto coincide con Latin-1. Va aquí,
// y no por QStringDecoder, porque sin ICU Qt no la conoce y es la más corriente.
constexpr std::array<char16_t, 32> kCp1252High = {
    0x20AC, 0,      0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
    0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0,      0x017D, 0,
    0,      0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0,      0x017E, 0x0178};

QString decodeCp1252(const QByteArray &bytes, bool *ok)
{
    QString text = QString::fromLatin1(bytes);
    for (QChar &c : text) {
        const char16_t u = c.unicode();
        if (u < 0x80 || u > 0x9F)
            continue;
        const char16_t mapped = kCp1252High.at(u - 0x80);
        if (mapped == 0)
            *ok = false;
        c = QChar(mapped);
    }
    return text;
}

// Latin-1 salvo ocho posiciones, entre ellas la del euro. También sin depender de ICU:
// hay páginas que la declaran, y leerlas como Windows-1252 cambia el € por ¤.
QString decodeLatin9(const QByteArray &bytes)
{
    static const QString from = QStringLiteral("¤¦¨´¸¼½¾");
    static const QString to = QStringLiteral("€ŠšŽžŒœŸ");
    QString text = QString::fromLatin1(bytes);
    for (QChar &c : text)
        if (const qsizetype at = from.indexOf(c); at >= 0)
            c = to.at(at);
    return text;
}

// Un carácter de control que ningún texto lleva: o es binario, o la codificación no es.
bool isImpossible(QChar c)
{
    const char16_t u = c.unicode();
    if (u < 0x20)
        return u != '\t' && u != '\n' && u != '\r' && u != '\f' && u != 0x1A;
    return (u >= 0x7F && u <= 0x9F) || u == QChar::ReplacementCharacter || u >= 0xFFFE;
}

// Letras no ASCII en mitad de una palabra. En la codificación equivocada, las vocales
// acentuadas suelen salir como símbolos («espa¤a»).
int lettersInsideWords(const QString &text)
{
    int count = 0;
    for (qsizetype i = 1; i + 1 < text.size(); ++i)
        if (text.at(i).unicode() >= 0x80 && text.at(i).isLetter()
            && text.at(i - 1).isLetter() && text.at(i + 1).isLetter())
            ++count;
    return count;
}

const QList<Encoding> &known()
{
    static const QList<Encoding> list = {
        {kWestern, QT_TRANSLATE_NOOP("MainWindow", "Europa occidental (Windows-1252, Latin-1)")},
        {kLatin9, QT_TRANSLATE_NOOP("MainWindow", "Europa occidental con euro (ISO-8859-15)")},
        {kDos, QT_TRANSLATE_NOOP("MainWindow", "Europa occidental, MS-DOS (CP850)")},
        {QStringLiteral("windows-1250"),
         QT_TRANSLATE_NOOP("MainWindow", "Europa central y oriental (Windows-1250)")},
        {QStringLiteral("ISO-8859-2"),
         QT_TRANSLATE_NOOP("MainWindow", "Europa central y oriental (ISO-8859-2)")},
        {QStringLiteral("windows-1251"),
         QT_TRANSLATE_NOOP("MainWindow", "Cirílico (Windows-1251)")},
        {QStringLiteral("GB18030"),
         QT_TRANSLATE_NOOP("MainWindow", "Chino simplificado (GB18030)")},
        {QStringLiteral("Big5"), QT_TRANSLATE_NOOP("MainWindow", "Chino tradicional (Big5)")},
        {QStringLiteral("Shift_JIS"), QT_TRANSLATE_NOOP("MainWindow", "Japonés (Shift_JIS)")},
        {QStringLiteral("EUC-KR"), QT_TRANSLATE_NOOP("MainWindow", "Coreano (EUC-KR)")},
    };
    return list;
}

// Los nombres con los que las páginas declaran las codificaciones de known().
QString canonicalName(const QString &charset)
{
    const QString c = charset.trimmed().toLower();
    if (c == QLatin1String("iso-8859-1") || c == QLatin1String("latin1")
        || c == QLatin1String("us-ascii"))
        return kWestern;
    if (c == QLatin1String("latin-9") || c == QLatin1String("latin9"))
        return kLatin9;
    if (c == QLatin1String("gb2312") || c == QLatin1String("gbk"))
        return QStringLiteral("GB18030");
    for (const Encoding &e : known())
        if (e.name.compare(c, Qt::CaseInsensitive) == 0)
            return e.name;
    return QString();
}

QString preferredFor(const QString &language)
{
    if (language.startsWith(QLatin1String("pl")) || language.startsWith(QLatin1String("ro")))
        return QStringLiteral("windows-1250");
    if (language.startsWith(QLatin1String("zh")))
        return QStringLiteral("GB18030");
    return kWestern;
}

// El nombre es siempre el segundo grupo. HTML: `<meta charset="x">`, `<meta …
// content="text/html; charset=x">` y `<?xml encoding="x"?>`. En XML solo vale esta última:
// un `<meta>` ahí es contenido (la página que genera una hoja XSLT).
const QRegularExpression &charsetPattern(mdformat::Charset where)
{
    static const QRegularExpression html(
        QStringLiteral("(<meta\\b[^>]*?\\bcharset\\s*=\\s*[\"']?\\s*"
                       "|\\A\\s*<\\?xml\\b[^>]*?\\bencoding\\s*=\\s*[\"'])([\\w.:-]+)"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression xml(QStringLiteral(
        "(\\A\\s*<\\?xml\\b[^>]*?\\bencoding\\s*=\\s*[\"'])([\\w.:-]+)"));
    static const QRegularExpression css(QStringLiteral("(\\A@charset \")([\\w.:-]+)(?=\";)"));
    static const QRegularExpression none(QStringLiteral("(?!)"));
    switch (where) {
    case mdformat::Charset::Html: return html;
    case mdformat::Charset::Xml: return xml;
    case mdformat::Charset::Css: return css;
    case mdformat::Charset::None: break;
    }
    return none;
}

// Hasta dónde puede estar la declaración: la cabecera, que a veces empieza por un script
// o un comentario muy largo.
qsizetype headLength(const QString &html)
{
    static const QRegularExpression end(QStringLiteral("</head\\b|<body\\b"),
                                        QRegularExpression::CaseInsensitiveOption);
    const qsizetype at = html.indexOf(end);
    return at < 0 ? html.size() : at;
}

bool isValidUtf8(const QByteArray &bytes)
{
    QStringDecoder decoder(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    const QString text = decoder.decode(bytes);
    Q_UNUSED(text)  // el error no se sabe hasta convertirlo
    return !decoder.hasError();
}

}  // namespace

QString decode(const QByteArray &bytes, const QString &encoding, bool *ok)
{
    bool fine = true;
    QString text;
    if (encoding == kWestern) {
        text = decodeCp1252(bytes, &fine);
    } else if (encoding == kLatin9) {
        text = decodeLatin9(bytes);
    } else {
        QStringDecoder decoder(encoding.toLatin1().constData());  // quita el BOM si lo hay (UTF-16)
        if (decoder.isValid())
            text = decoder.decode(bytes);
        fine = decoder.isValid() && !decoder.hasError();
    }
    if (ok)
        *ok = fine && std::none_of(text.cbegin(), text.cend(), isImpossible);
    return text;
}

QList<Encoding> candidates(const QByteArray &bytes, const QString &language,
                           const QString &declared)
{
    // Con BOM no hay nada que adivinar.
    const auto byBom = QStringConverter::encodingForData(bytes);
    if (byBom && *byBom != QStringConverter::Utf8) {
        const QString name = QString::fromLatin1(QStringConverter::nameForEncoding(*byBom));
        bool ok = false;
        decode(bytes, name, &ok);
        return ok ? QList<Encoding>{{name, QT_TRANSLATE_NOOP("MainWindow",
                                              "Unicode de 16 o 32 bits (UTF-16, UTF-32)")}}
                  : QList<Encoding>{};
    }

    // Ya es UTF-8: si no se ha podido abrir es por otra cosa (caracteres que Qt no puede
    // guardar), y «convertirlo» destrozaría los acentos.
    if (isValidUtf8(bytes))
        return {};

    QList<Encoding> found;
    int western = 0;
    int dos = 0;
    for (const Encoding &e : known()) {
        bool ok = false;
        const QString text = decode(bytes, e.name, &ok);
        if (!ok)
            continue;
        found << e;
        if (e.name == kWestern)
            western = lettersInsideWords(text);
        else if (e.name == kDos)
            dos = lettersInsideWords(text);
    }

    QString first = canonicalName(declared);
    if (first.isEmpty())
        first = preferredFor(language);
    if (first == kWestern && declared.isEmpty() && dos > western)
        first = kDos;
    std::stable_partition(found.begin(), found.end(),
                          [&first](const Encoding &e) { return e.name == first; });
    return found;
}

QString sample(const QString &text)
{
    constexpr int kLines = 8;
    constexpr int kWidth = 100;
    QStringList lines;
    const QStringList all = text.split(QLatin1Char('\n'));
    for (const QString &raw : all) {
        const QString line = raw.trimmed();
        const auto it = std::find_if(line.cbegin(), line.cend(),
                                     [](QChar c) { return c.unicode() >= 0x80; });
        if (it == line.cend())
            continue;
        const qsizetype from = qMax<qsizetype>(0, (it - line.cbegin()) - kWidth / 2);
        lines << line.mid(from, kWidth);
        if (lines.size() == kLines)
            break;
    }
    return lines.join(QLatin1Char('\n'));
}

QString declaredCharset(const QByteArray &bytes, mdformat::Charset where)
{
    const QString text = QString::fromLatin1(bytes);
    const QRegularExpressionMatch m = charsetPattern(where).match(text.left(headLength(text)));
    return m.hasMatch() ? m.captured(2) : QString();
}

QList<std::pair<qsizetype, qsizetype>> foreignCharsets(const QString &text,
                                                       mdformat::Charset where)
{
    QList<std::pair<qsizetype, qsizetype>> spans;
    QRegularExpressionMatchIterator it =
        charsetPattern(where).globalMatch(text.left(headLength(text)));
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const QString name = m.captured(2).toLower();
        if (name != QLatin1String("utf-8") && name != QLatin1String("utf8"))
            spans.prepend({m.capturedStart(2), m.capturedLength(2)});
    }
    return spans;
}

QString withUtf8Charset(const QString &text, mdformat::Charset where)
{
    QString out = text;
    const auto spans = foreignCharsets(text, where);
    for (const auto &[start, length] : spans)
        out.replace(start, length, QStringLiteral("utf-8"));
    return out;
}

}  // namespace mdlegacy
