/// \file
/// \brief Implementación de la extensión por defecto al guardar.

#include "savepath.h"

#include "docformat.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QMessageBox>

QString mdsavepath::withExtension(QWidget *parent, const QString &path, const QString &ext)
{
    const QString suffix = QFileInfo(path).suffix();
    if (path.isEmpty()
        || (!suffix.isEmpty()
            && (suffix.compare(ext, Qt::CaseInsensitive) == 0 || mdformat::isKnown(path))))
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
