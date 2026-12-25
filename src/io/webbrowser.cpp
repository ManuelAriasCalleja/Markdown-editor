/// \file
/// \brief Implementación de la apertura en el navegador.

#include "webbrowser.h"

#include <QDesktopServices>
#include <QFileInfo>
#include <QProcess>
#include <QSysInfo>
#include <QUrl>

namespace mdbrowser {

namespace {

// Salida de una orden breve del escritorio, o "" si falta o no contesta.
QString answerOf(const QString &program, const QStringList &arguments)
{
    constexpr int kTimeoutMs = 2000;
    QProcess process;
    process.start(program, arguments, QIODevice::ReadOnly);
    if (!process.waitForFinished(kTimeoutMs)) {
        process.kill();
        process.waitForFinished(kTimeoutMs);
        return QString();
    }
    return QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();
}

}  // namespace

bool open(const QString &file)
{
    const QUrl url = QUrl::fromLocalFile(file);
    const QLatin1String self("md-editor");
    // Un SVG se abriría con el visor de imágenes, o con este mismo programa.
    const QString suffix = QFileInfo(file).suffix().toLower();
    const bool page = suffix != QLatin1String("svg");
    // El XHTML tiene su propio programa predeterminado, que puede no ser el del HTML.
    const QString mimeType = suffix == QLatin1String("xhtml")
                                 ? QStringLiteral("application/xhtml+xml")
                                 : QStringLiteral("text/html");
    if (QSysInfo::kernelType() == QLatin1String("linux")
        && (!page
            || answerOf(QStringLiteral("xdg-mime"),
                        {QStringLiteral("query"), QStringLiteral("default"),
                         mimeType}).contains(self))) {
        const QString browser =
            answerOf(QStringLiteral("xdg-settings"),
                     {QStringLiteral("get"), QStringLiteral("default-web-browser")});
        return !browser.isEmpty() && !browser.contains(self)
               && QProcess::startDetached(QStringLiteral("gtk-launch"),
                                          {browser, url.toString(QUrl::FullyEncoded)});
    }
    return QDesktopServices::openUrl(url);
}

}  // namespace mdbrowser
