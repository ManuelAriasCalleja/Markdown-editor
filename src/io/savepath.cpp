/// \file
/// \brief Implementación de la extensión por defecto al guardar.

#include "savepath.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QMessageBox>

QString mdsavepath::withExtension(QWidget *parent, const QString &path, const QString &ext)
{
    if (path.isEmpty() || !QFileInfo(path).suffix().isEmpty())
        return path;
    QString full = path + QLatin1Char('.') + ext;
    if (!QFileInfo::exists(full))
        return full;
    const auto answer = QMessageBox::warning(
        parent, QCoreApplication::translate("MainWindow", "El archivo ya existe"),
        QCoreApplication::translate("MainWindow", "«%1» ya existe.\n¿Quieres reemplazarlo?")
            .arg(QFileInfo(full).fileName()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    return answer == QMessageBox::Yes ? full : QString();
}
