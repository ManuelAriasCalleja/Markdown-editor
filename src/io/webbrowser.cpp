/// \file
/// \brief Implementación de la apertura en el navegador.

#include "webbrowser.h"

#include <QDesktopServices>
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
    if (QSysInfo::kernelType() == QLatin1String("linux")
        && answerOf(QStringLiteral("xdg-mime"),
                    {QStringLiteral("query"), QStringLiteral("default"),
                     QStringLiteral("text/html")}).contains(self)) {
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
