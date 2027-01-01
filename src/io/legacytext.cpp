/// \file
/// \brief Implementación del reconocimiento de codificaciones antiguas.

#include "legacytext.h"

#include <QCoreApplication>
#include <QHash>
#include <QRegularExpression>
#include <QStringConverter>

#include <algorithm>
#include <array>
#include <initializer_list>

namespace mdlegacy {

namespace {

const QString kWestern = QStringLiteral("windows-1252");
const QString kLatin9 = QStringLiteral("ISO-8859-15");
const QString kLatin2 = QStringLiteral("ISO-8859-2");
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

// 0xA0–0xFF de ISO-8859-2. Es la de varios diccionarios de Europa central, y sin ella el
// corrector los daría por inservibles donde Qt va sin ICU.
constexpr std::array<char16_t, 96> kLatin2High = {
    0x00A0, 0x0104, 0x02D8, 0x0141, 0x00A4, 0x013D, 0x015A, 0x00A7,
    0x00A8, 0x0160, 0x015E, 0x0164, 0x0179, 0x00AD, 0x017D, 0x017B,
    0x00B0, 0x0105, 0x02DB, 0x0142, 0x00B4, 0x013E, 0x015B, 0x02C7,
    0x00B8, 0x0161, 0x015F, 0x0165, 0x017A, 0x02DD, 0x017E, 0x017C,
    0x0154, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x0139, 0x0106, 0x00C7,
    0x010C, 0x00C9, 0x0118, 0x00CB, 0x011A, 0x00CD, 0x00CE, 0x010E,
    0x0110, 0x0143, 0x0147, 0x00D3, 0x00D4, 0x0150, 0x00D6, 0x00D7,
    0x0158, 0x016E, 0x00DA, 0x0170, 0x00DC, 0x00DD, 0x0162, 0x00DF,
    0x0155, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x013A, 0x0107, 0x00E7,
    0x010D, 0x00E9, 0x0119, 0x00EB, 0x011B, 0x00ED, 0x00EE, 0x010F,
    0x0111, 0x0144, 0x0148, 0x00F3, 0x00F4, 0x0151, 0x00F6, 0x00F7,
    0x0159, 0x016F, 0x00FA, 0x0171, 0x00FC, 0x00FD, 0x0163, 0x02D9};

QString decodeLatin2(const QByteArray &bytes)
{
    QString text = QString::fromLatin1(bytes);
    for (QChar &c : text)
        if (c.unicode() >= 0xA0)
            c = QChar(kLatin2High.at(c.unicode() - 0xA0));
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
        {kLatin2,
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

// El nombre con el que se conoce aquí la codificación que declara un archivo; "" si no es
// otro nombre de ninguna.
QString canonicalName(const QString &charset)
{
    static const QHash<QString, QString> aliases = [] {
        const std::initializer_list<std::pair<QString, QLatin1String>> groups = {
            {kWestern, QLatin1String("iso-8859-1 latin1 latin-1 us-ascii ascii cp1252 ansinew "
                                     "x-cp1252")},
            {kLatin9, QLatin1String("latin-9 latin9")},
            {kLatin2, QLatin1String("latin-2 latin2")},
            {kDos, QLatin1String("cp850")},
            {QStringLiteral("windows-1250"), QLatin1String("cp1250 x-cp1250")},
            {QStringLiteral("windows-1251"), QLatin1String("cp1251 x-cp1251")},
            {QStringLiteral("GB18030"), QLatin1String("gb2312 gbk x-gbk gb_2312-80")},
            {QStringLiteral("Big5"), QLatin1String("big5-hkscs x-x-big5")},
            {QStringLiteral("Shift_JIS"),
             QLatin1String("shift-jis sjis x-sjis ms_kanji windows-31j cp932")},
            {QStringLiteral("EUC-KR"),
             QLatin1String("ks_c_5601-1987 ksc5601 ks_c_5601 windows-949 cp949")},
            {QStringLiteral("macintosh"), QLatin1String("applemac x-mac-roman")},
        };
        QHash<QString, QString> byAlias;
        for (const auto &[name, others] : groups)
            for (const QString &other : QString(others).split(QLatin1Char(' ')))
                byAlias.insert(other, name);
        return byAlias;
    }();
    const QString c = charset.trimmed().toLower();
    if (const auto it = aliases.constFind(c); it != aliases.cend())
        return *it;
    for (const Encoding &e : known())
        if (e.name.compare(c, Qt::CaseInsensitive) == 0)
            return e.name;
    return QString();
}

bool isCharset(const QString &name)
{
    return !canonicalName(name).isEmpty() || QStringDecoder(name.toLatin1().constData()).isValid();
}

// ¿Se puede leer `bytes` con una codificación que no está en known()? La declaración se ha
// leído como ASCII, así que tiene que contenerlo: una página de un byte por letra que dice ser
// UTF-16 se leería entera, y mal.
bool canDecode(const QByteArray &bytes, const QString &name)
{
    const QByteArray ascii = QByteArrayLiteral("<Az09=\"-\">");
    if (QStringConverter::encodingForName(name.toLatin1().constData())
        || decode(ascii, name) != QLatin1String(ascii))
        return false;
    bool ok = false;
    decode(bytes, name, &ok);
    return ok;
}

QString preferredFor(const QString &language)
{
    if (language.startsWith(QLatin1String("pl")) || language.startsWith(QLatin1String("ro")))
        return QStringLiteral("windows-1250");
    if (language.startsWith(QLatin1String("zh")))
        return QStringLiteral("GB18030");
    return kWestern;
}

using Span = std::pair<qsizetype, qsizetype>;

const QString kCharsetName = QStringLiteral("[\\w.:-]+");

// El final de una etiqueta que empieza en `from`. Un `>` entre comillas no la cierra, y las
// comillas solo cuentan detrás de un `=`.
qsizetype tagEnd(const QString &html, qsizetype from)
{
    QChar quote;
    QChar previous;
    for (qsizetype i = from; i < html.size(); ++i) {
        const QChar c = html.at(i);
        if (!quote.isNull()) {
            if (c == quote)
                quote = QChar();
        } else if (c == QLatin1Char('>')) {
            return i + 1;
        } else if ((c == QLatin1Char('"') || c == QLatin1Char('\'')) && previous == QLatin1Char('=')) {
            quote = c;
        }
        if (!c.isSpace())
            previous = c;
    }
    return html.size();
}

// La codificación que declara una etiqueta `<meta>`: en su atributo `charset`, o en el
// `content` si es la que sustituye a la cabecera Content-Type. En cualquier otra (una
// descripción que hable de codificaciones) es texto del usuario.
void addMetaCharset(const QString &html, qsizetype from, qsizetype to, QList<Span> *found)
{
    static const QRegularExpression attribute(QStringLiteral(
        "([^\\s\"'>/=]+)\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)'|([^\\s\"'>]+))"));
    static const QRegularExpression whole(
        QStringLiteral("^\\s*(") + kCharsetName + QStringLiteral(")\\s*$"));
    static const QRegularExpression inContent(
        QStringLiteral("\\bcharset\\s*=\\s*[\"']?\\s*(") + kCharsetName + QLatin1Char(')'),
        QRegularExpression::CaseInsensitiveOption);
    const QString tag = html.mid(from, to - from);
    bool contentType = false;
    Span content(-1, 0);
    const auto add = [&](const QRegularExpression &pattern, const Span &value) {
        const QRegularExpressionMatch m = pattern.match(tag.mid(value.first, value.second));
        if (m.hasMatch())
            found->append({from + value.first + m.capturedStart(1), m.capturedLength(1)});
    };
    for (QRegularExpressionMatchIterator it = attribute.globalMatch(tag); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        const QString name = m.captured(1).toLower();
        const int group = m.lastCapturedIndex();
        const Span value(m.capturedStart(group), m.capturedLength(group));
        if (name == QLatin1String("charset"))
            add(whole, value);
        else if (name == QLatin1String("content"))
            content = value;
        else if (name == QLatin1String("http-equiv"))
            contentType = m.captured(group).trimmed().compare(QLatin1String("content-type"),
                                                              Qt::CaseInsensitive) == 0;
    }
    if (contentType && content.first >= 0)
        add(inContent, content);
}

// ¿Dice esta etiqueta, la primera de la página, su DOCTYPE o su `<html>`, que es XHTML?
bool declaresXhtml(QStringView tag)
{
    return tag.contains(QLatin1String("xhtml"), Qt::CaseInsensitive);
}

bool hasXmlDeclaration(const QString &html)
{
    return QStringView(html).trimmed().startsWith(QLatin1String("<?xml "));
}

// Las etiquetas de la cabecera de una página, sin entrar en comentarios ni en lo que no son
// etiquetas (scripts, estilos, el título). Llama a `visit(nombre, principio, final)`.
template <typename Visit>
void forEachHeadTag(const QString &html, Visit visit)
{
    qsizetype at = 0;
    bool xhtml = hasXmlDeclaration(html);
    const auto skipPast = [&](const QString &mark, qsizetype from) {
        const qsizetype end = html.indexOf(mark, from, Qt::CaseInsensitive);
        at = end < 0 ? html.size() : end + mark.size();
    };
    while ((at = html.indexOf(QLatin1Char('<'), at)) >= 0) {
        const qsizetype start = at;
        if (QStringView(html).mid(at).startsWith(QLatin1String("<!--"))) {
            skipPast(QStringLiteral("-->"), at + 4);
            continue;
        }
        if (at + 1 < html.size() && html.at(at + 1) == QLatin1Char('?')) {
            skipPast(QStringLiteral("?>"), at + 2);
            continue;
        }
        qsizetype nameEnd = at + 1;
        while (nameEnd < html.size()
               && (html.at(nameEnd).isLetterOrNumber() || html.at(nameEnd) == QLatin1Char('/')
                   || html.at(nameEnd) == QLatin1Char('!'))
               && (nameEnd == at + 1 || html.at(nameEnd) != QLatin1Char('/')))
            ++nameEnd;
        if (nameEnd == at + 1) {
            ++at;  // un «<» suelto
            continue;
        }
        const QString name = html.mid(at + 1, nameEnd - at - 1).toLower();
        if (name == QLatin1String("/head") || name == QLatin1String("body"))
            return;
        at = tagEnd(html, nameEnd);
        visit(name, start, at);
        const QStringView tag = QStringView(html).mid(start, at - start);
        if (name == QLatin1String("!doctype") || name == QLatin1String("html"))
            xhtml = xhtml || declaresXhtml(tag);
        if (name == QLatin1String("script") || name == QLatin1String("style")
            || name == QLatin1String("title")) {
            // `<script src="a.js"/>` ya está cerrado en XHTML. En HTML no, pero si nada lo
            // cierra después, saltárselo sería dejar de mirar la página entera.
            const QString close = QStringLiteral("</") + name;
            if (!tag.endsWith(QLatin1String("/>"))
                || (!xhtml && html.indexOf(close, at, Qt::CaseInsensitive) >= 0))
                skipPast(close, at);
        }
    }
}

// Dónde está el nombre de la codificación en cada declaración del archivo, en orden.
QList<Span> declarations(const QString &text, mdformat::Charset where)
{
    // En XML solo vale esta: un `<meta>` ahí es contenido (la página que genera una hoja XSLT).
    static const QRegularExpression xml(
        QStringLiteral("\\A\\s*<\\?xml\\b[^>]*?\\bencoding\\s*=\\s*[\"'](") + kCharsetName
        + QLatin1Char(')'));
    static const QRegularExpression css(
        QStringLiteral("\\A@charset \"(") + kCharsetName + QStringLiteral(")(?=\";)"));
    // Python, Ruby y Emacs la miran solo en las dos primeras líneas.
    static const QRegularExpression coding(
        QStringLiteral("\\A(?:[^\\n]*\\n)?[ \\t]*(?:#|%|;|//|/\\*)[^\\n]*?coding[:=][ \\t]*"
                       "([\\w.:-]+?)(?:-(?:unix|dos|mac))?(?![\\w.:-])"));
    static const QRegularExpression inputenc(
        QStringLiteral("^[^%\\n]*\\\\(?:usepackage|RequirePackage)\\s*\\[\\s*(") + kCharsetName
            + QStringLiteral(")\\s*\\]\\s*\\{inputenc\\}"),
        QRegularExpression::MultilineOption);

    QList<Span> found;
    const auto add = [&](const QRegularExpression &pattern) {
        const QRegularExpressionMatch m = pattern.match(text);
        if (m.hasMatch())
            found.append({m.capturedStart(1), m.capturedLength(1)});
    };
    switch (where) {
    case mdformat::Charset::Html:
        add(xml);
        forEachHeadTag(text, [&](const QString &name, qsizetype from, qsizetype to) {
            if (name == QLatin1String("meta"))
                addMetaCharset(text, from, to, &found);
        });
        break;
    case mdformat::Charset::Xml: add(xml); break;
    case mdformat::Charset::Css: add(css); break;
    case mdformat::Charset::Source:
        add(coding);
        if (!found.isEmpty() && !isCharset(text.mid(found.first().first, found.first().second)))
            found.clear();  // un comentario que habla de otra cosa
        add(inputenc);
        break;
    case mdformat::Charset::None: break;
    }
    return found;
}

// Sin declaración, el navegador supone una codificación antigua. Va al principio de la
// cabecera; delante del DOCTYPE cambiaría cómo se muestra la página. En XML, que sin
// declaración ya es UTF-8, no puede ir fuera del elemento raíz.
QString withMetaCharset(const QString &html, bool xml)
{
    qsizetype at = 0;
    bool done = false;
    bool first = true;
    bool inside = false;
    xml = xml || hasXmlDeclaration(html);
    forEachHeadTag(html, [&](const QString &name, qsizetype from, qsizetype to) {
        if (done)
            return;
        if (first || name == QLatin1String("html"))
            xml = xml || declaresXhtml(QStringView(html).mid(from, to - from));
        first = false;
        inside = inside || name == QLatin1String("head") || name == QLatin1String("html");
        done = name == QLatin1String("head");
        if (done || name == QLatin1String("html") || name == QLatin1String("!doctype"))
            at = to;
    });
    if (xml && !inside)
        return html;
    QString out = html;
    return out.insert(at, xml ? QStringLiteral("<meta charset=\"utf-8\"/>")
                              : QStringLiteral("<meta charset=\"utf-8\">"));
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
    } else if (encoding == kLatin2) {
        text = decodeLatin2(bytes);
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

QString alphabet(const QString &encoding)
{
    QString name = encoding.trimmed().toLower();
    name.replace(QLatin1String("iso8859"), QLatin1String("iso-8859"));
    name.remove(QLatin1String("microsoft-"));
    if (name.startsWith(QLatin1String("cp125")))
        name.replace(0, 2, QStringLiteral("windows-"));
    if (const QString known = canonicalName(name); !known.isEmpty())
        name = known;
    QByteArray bytes(256, '\0');
    for (int i = 0; i < bytes.size(); ++i)
        bytes[i] = char(i);
    const QString text = decode(bytes, name);
    return text.size() == bytes.size() ? text : QString();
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
        first = declared.trimmed();
    const auto isFirst = [&first](const Encoding &e) { return e.name == first; };
    if (!declared.isEmpty() && std::none_of(known().cbegin(), known().cend(), isFirst)) {
        // Sin sitio en la lista, pero lo dice el propio archivo y Qt sabe leerla.
        if (canDecode(bytes, first))
            found.prepend({first, QT_TRANSLATE_NOOP("MainWindow", "La que declara el archivo (%1)")});
        else
            first.clear();
    }
    if (first.isEmpty())
        first = preferredFor(language);
    if (first == kWestern && declared.isEmpty() && dos > western)
        first = kDos;
    std::stable_partition(found.begin(), found.end(), isFirst);
    return found;
}

bool readsAs(const QByteArray &bytes, const QString &declared)
{
    const QString name = canonicalName(declared);
    if (name.isEmpty())
        return !declared.trimmed().isEmpty() && canDecode(bytes, declared.trimmed());
    bool ok = false;
    decode(bytes, name, &ok);
    return ok;
}

QString sample(const QString &text)
{
    constexpr int kLines = 8;
    constexpr int kWidth = 100;
    QStringList lines;
    QStringList plain;  // por si no hay ninguna dudosa (un UTF-16 que solo tiene ASCII)
    const QStringList all = text.split(QLatin1Char('\n'));
    for (const QString &raw : all) {
        const QString line = raw.trimmed();
        const auto it = std::find_if(line.cbegin(), line.cend(),
                                     [](QChar c) { return c.unicode() >= 0x80; });
        if (it == line.cend()) {
            if (!line.isEmpty() && plain.size() < kLines)
                plain << line.left(kWidth);
            continue;
        }
        const qsizetype from = qMax<qsizetype>(0, (it - line.cbegin()) - kWidth / 2);
        lines << line.mid(from, kWidth);
        if (lines.size() == kLines)
            break;
    }
    return (lines.isEmpty() ? plain : lines).join(QLatin1Char('\n'));
}

QString declaredCharset(const QByteArray &bytes, mdformat::Charset where)
{
    const QString text = QString::fromLatin1(bytes);
    const QList<Span> found = declarations(text, where);
    return found.isEmpty() ? QString() : text.mid(found.first().first, found.first().second);
}

QList<std::pair<qsizetype, qsizetype>> foreignCharsets(const QString &text,
                                                       mdformat::Charset where)
{
    QList<Span> spans;
    for (const Span &span : declarations(text, where)) {
        QString name = text.mid(span.first, span.second).toLower();
        name.remove(QLatin1Char('-')).remove(QLatin1Char('_'));
        if (!name.startsWith(QLatin1String("utf8")))  // también utf8x, utf-8-sig, utf-8-unix
            spans.prepend(span);
    }
    return spans;
}

QString withUtf8Charset(const QString &text, mdformat::Charset where, bool xml)
{
    if (where == mdformat::Charset::Html && declarations(text, where).isEmpty())
        return withMetaCharset(text, xml);
    QString out = text;
    const auto spans = foreignCharsets(text, where);
    for (const auto &[start, length] : spans) {
        // La opción de inputenc se llama así, sin guion.
        const bool latex = where == mdformat::Charset::Source
                           && QStringView(text).left(start).trimmed().endsWith(QLatin1Char('['));
        out.replace(start, length, latex ? QStringLiteral("utf8") : QStringLiteral("utf-8"));
    }
    return out;
}

}  // namespace mdlegacy
