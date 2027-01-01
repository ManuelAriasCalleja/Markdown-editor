/// \file
/// \brief Implementación de `mdlinksafety`.

#include "linksafety.h"

#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QUrl>

#include "docformat.h"
#include "htmlpage.h"

namespace mdlinksafety {

namespace {

// El equipo de un archivo de red. Qt lo deja en el nombre del servidor o al principio de la ruta.
QString serverOf(const QUrl &url)
{
    if (!url.host().isEmpty())
        return url.host().toLower();
    const QString path = QDir::fromNativeSeparators(url.toLocalFile());
    return path.section(QLatin1Char('/'), 0, 0, QString::SectionSkipEmpty).toLower();
}

}  // namespace

bool isNetworkFile(const QUrl &url)
{
    return url.isLocalFile()
           && (!url.host().isEmpty() || mdhtmlpage::isNetworkPath(url.toLocalFile()));
}

bool needsConfirmation(const QUrl &url, const QUrl &base)
{
    static const QStringList schemes = {QStringLiteral("http"), QStringLiteral("https"),
                                        QStringLiteral("mailto")};
    if (!url.isLocalFile())
        return !schemes.contains(url.scheme());
    if (isNetworkFile(url) && !(isNetworkFile(base) && serverOf(base) == serverOf(url)))
        return true;
    // Sin la barra final: con ella, `x.app/` no tendría extensión.
    const QFileInfo info(QDir::cleanPath(url.toLocalFile()));
    if (info.isDir())
        return !info.suffix().isEmpty();  // un programa de macOS es una carpeta `x.app`
    static const QStringList readOnly = {
        QStringLiteral("pdf"),  QStringLiteral("png"),  QStringLiteral("jpg"),
        QStringLiteral("jpeg"), QStringLiteral("gif"),  QStringLiteral("webp"),
        QStringLiteral("bmp"),  QStringLiteral("tif"),  QStringLiteral("tiff"),
        QStringLiteral("odt"),  QStringLiteral("ods"),  QStringLiteral("odp"),
        QStringLiteral("docx"), QStringLiteral("xlsx"), QStringLiteral("pptx"),
        QStringLiteral("epub"), QStringLiteral("csv"),  QStringLiteral("mp3"),
        QStringLiteral("ogg"),  QStringLiteral("wav"),  QStringLiteral("mp4"),
        QStringLiteral("webm")};
    return !info.isFile()
           || !(readOnly.contains(info.suffix().toLower()) || mdformat::isKnown(info.filePath()));
}

QString displayed(const QUrl &url)
{
    if (!url.isLocalFile())
        return url.toString(QUrl::FullyEncoded);
    QString path = QDir::toNativeSeparators(url.toLocalFile());
    for (QChar &c : path)
        if (!c.isPrint() || c.category() == QChar::Other_Format)
            c = QChar::ReplacementCharacter;
    return path;
}

}  // namespace mdlinksafety
