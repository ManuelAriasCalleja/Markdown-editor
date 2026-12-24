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
    const bool page = QFileInfo(file).suffix().toLower() != QLatin1String("svg");
    if (QSysInfo::kernelType() == QLatin1String("linux")
        && (!page
            || answerOf(QStringLiteral("xdg-mime"),
                        {QStringLiteral("query"), QStringLiteral("default"),
                         QStringLiteral("text/html")}).contains(self))) {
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
