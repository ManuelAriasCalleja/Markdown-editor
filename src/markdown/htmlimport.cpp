/// \file
/// \brief Implementación de la decodificación de HTML para la importación.

#include "htmlimport.h"

#include <QByteArray>
#include <QStringConverter>
#include <QStringDecoder>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>

#include <algorithm>
#include <optional>
#include <utility>

#include "pandocimport.h"
#include "richpaste.h"

namespace mdimport {

QString charsetOf(const QByteArray &bytes)
{
    return mdlegacy::declaredCharset(bytes, mdformat::Charset::Html).toLower();
}

namespace {

// El texto si los bytes son Unicode, o si dicen ser de una codificación de las que no usan más que
// ASCII (ISO-2022-JP), que pasarían por UTF-8.
std::optional<QString> unicodeText(const QByteArray &bytes, const QString &declared)
{
    if (const auto enc = QStringConverter::encodingForData(bytes)) {
        QStringDecoder dec(*enc);
        return dec.decode(bytes);
    }
    if (declared.startsWith(QLatin1String("iso-2022"))) {
        QStringDecoder dec(declared.toLatin1().constData());
        if (dec.isValid())
            return dec.decode(bytes);
    }
    QStringDecoder dec(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    const QString text = dec.decode(bytes);
    return dec.hasError() ? std::nullopt : std::optional<QString>(text);
}

}  // namespace

QList<mdlegacy::Encoding> doubtfulEncodings(const QByteArray &bytes, const QString &language)
{
    const QString declared = charsetOf(bytes);
    if (unicodeText(bytes, declared))
        return {};
    if (mdlegacy::readsAs(bytes, declared))
        return {};  // lo dice la propia página
    return mdlegacy::candidates(bytes, language, declared);
}

QString decodeHtml(const QByteArray &bytes, const QString &language)
{
    const QString declared = charsetOf(bytes);
    if (const auto text = unicodeText(bytes, declared))
        return *text;
    const QList<mdlegacy::Encoding> found = mdlegacy::candidates(bytes, language, declared);
    QString utf8 = QString::fromUtf8(bytes);
    // Unas pocas letras estropeadas en un texto que sí es UTF-8 no lo hacen de otra codificación.
    const qsizetype broken = utf8.count(QChar::ReplacementCharacter);
    const qsizetype good = std::count_if(utf8.cbegin(), utf8.cend(), [](QChar c) {
        return c.unicode() >= 0x80 && c != QChar::ReplacementCharacter;
    });
    if (found.isEmpty() || (good > broken && declared.startsWith(QLatin1String("utf"))))
        return utf8;
    return mdlegacy::decode(bytes, found.first().name);
}

QString htmlFileToMarkdown(const QString &html, const QString &baseDir)
{
    return mdrichpaste::htmlToMarkdown(html, [&baseDir](QTextDocument &doc) {
        changeImages(doc, [&baseDir](const QString &name) { return resolvedImage(name, baseDir); });
    });
}

void changeImages(QTextDocument &doc, const std::function<QString(const QString &)> &change)
{
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        QList<std::pair<int, QTextImageFormat>> images;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (!f.charFormat().isImageFormat())
                continue;
            QTextImageFormat format = f.charFormat().toImageFormat();
            format.setName(change(format.name()));
            for (int i = 0; i < f.length(); ++i)
                images << std::pair(f.position() + i, format);
        }
        for (const auto &[position, format] : std::as_const(images)) {
            QTextCursor c(&doc);
            c.setPosition(position);
            c.setPosition(position + 1, QTextCursor::KeepAnchor);
            c.setCharFormat(format);
        }
    }
}

}  // namespace mdimport
