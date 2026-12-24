/// \file
/// \brief Implementación del catálogo de formatos de documento.

#include "docformat.h"

#include <QCoreApplication>
#include <QFileInfo>

namespace mdformat {

const QList<Format> &all()
{
    static const QList<Format> formats = {
        {Id::Markdown, {QStringLiteral("md"), QStringLiteral("markdown")},
         QT_TRANSLATE_NOOP("MainWindow", "Archivos Markdown (%1)"), /*literal=*/false},
        {Id::PlainText, {QStringLiteral("txt")},
         QT_TRANSLATE_NOOP("MainWindow", "Texto plano (%1)"), /*literal=*/true},
    };
    return formats;
}

const Format &byId(Id id)
{
    for (const Format &f : all())
        if (f.id == id)
            return f;
    return all().constFirst();
}

const Format &forPath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    for (const Format &f : all())
        if (f.extensions.contains(suffix))
            return f;
    return all().constFirst();
}

QString patterns(const Format &format)
{
    QStringList globs;
    for (const QString &ext : format.extensions)
        globs << QStringLiteral("*.") + ext;
    return globs.join(QLatin1Char(' '));
}

QString allPatterns()
{
    QStringList globs;
    for (const Format &f : all())
        globs << patterns(f);
    return globs.join(QLatin1Char(' '));
}

}  // namespace mdformat
