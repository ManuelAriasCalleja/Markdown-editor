/// \file
/// \brief Implementación de la conversión sin pérdidas de archivos de texto.

#include "literaltext.h"

#include <QStringDecoder>
#include <QSysInfo>
#include <QTextDocument>

namespace mdliteral {

namespace {
const QByteArray kBom = QByteArrayLiteral("\xEF\xBB\xBF");

// Caracteres que QTextDocument usa como separadores internos: los convertiría en saltos.
bool isSeparator(QChar c)
{
    const char16_t u = c.unicode();
    return u == QChar::ParagraphSeparator || u == 0xFDD0 || u == 0xFDD1;
}
}  // namespace

Decoded decode(const QByteArray &bytes, bool allowSeparators)
{
    Decoded d;
    d.bom = bytes.startsWith(kBom);
    const QByteArray body = d.bom ? bytes.mid(kBom.size()) : bytes;

    // ConvertInitialBom: el BOM ya está apartado; si hubiera otro, es contenido.
    QStringDecoder decoder(QStringConverter::Utf8,
                           QStringConverter::Flag::Stateless
                               | QStringConverter::Flag::ConvertInitialBom);
    const QString raw = decoder.decode(body);
    if (decoder.hasError())
        return d;

    qsizetype crlf = 0;
    qsizetype lf = 0;
    qsizetype cr = 0;
    d.text.reserve(raw.size());
    for (qsizetype i = 0; i < raw.size(); ++i) {
        const QChar c = raw.at(i);
        // El NUL delata un archivo binario (o UTF-16 sin marca).
        if (c.isNull() || (!allowSeparators && isSeparator(c))) {
            d.text.clear();
            return d;
        }
        if (c == QLatin1Char('\r')) {
            if (i + 1 < raw.size() && raw.at(i + 1) == QLatin1Char('\n')) {
                ++crlf;
                ++i;
            } else {
                ++cr;
            }
            d.text += QLatin1Char('\n');
        } else {
            if (c == QLatin1Char('\n'))
                ++lf;
            d.text += c;
        }
    }
    if (crlf > lf && crlf >= cr)
        d.eol = Eol::CrLf;
    else if (cr > lf)
        d.eol = Eol::Cr;
    d.mixedEol = int(crlf > 0) + int(lf > 0) + int(cr > 0) > 1;
    d.ok = true;
    return d;
}

QByteArray encode(const QString &text, bool bom, Eol eol)
{
    QByteArray out = text.toUtf8();
    if (eol == Eol::CrLf)
        out.replace('\n', QByteArrayLiteral("\r\n"));
    else if (eol == Eol::Cr)
        out.replace('\n', '\r');
    return bom ? kBom + out : out;
}

Eol nativeEol()
{
    return QSysInfo::kernelType() == QLatin1String("winnt") ? Eol::CrLf : Eol::Lf;
}

QString textOf(const QTextDocument *doc)
{
    QString text = doc->toRawText();
    text.replace(QChar(QChar::ParagraphSeparator), QLatin1Char('\n'));
    return text;
}

}  // namespace mdliteral
