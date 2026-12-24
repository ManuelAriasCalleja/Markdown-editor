/// \file
/// \brief Implementación del catálogo de formatos de documento.

#include "docformat.h"

#include <QCoreApplication>
#include <QFileInfo>

namespace mdformat {

const QList<Format> &all()
{
    static const QList<Format> formats = {
        {Id::Markdown, {QStringLiteral("md"), QStringLiteral("markdown"),
                        QStringLiteral("mdown"), QStringLiteral("mkd")},
         QT_TRANSLATE_NOOP("MainWindow", "Archivos Markdown (%1)"), /*literal=*/false,
         /*prose=*/true, /*webPage=*/false},
        {Id::PlainText, {QStringLiteral("txt")},
         QT_TRANSLATE_NOOP("MainWindow", "Texto plano (%1)"), /*literal=*/true, /*prose=*/true,
         /*webPage=*/false},
        {Id::Html, {QStringLiteral("html"), QStringLiteral("htm")},
         QT_TRANSLATE_NOOP("MainWindow", "Páginas HTML (%1)"), /*literal=*/true,
         /*prose=*/false, /*webPage=*/true},
        {Id::OtherText, {},
         QT_TRANSLATE_NOOP("MainWindow", "Texto plano (%1)"), /*literal=*/true, /*prose=*/false,
         /*webPage=*/false},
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
    return byId(suffix.isEmpty() ? Id::Markdown : Id::OtherText);
}

bool isKnown(const QString &path)
{
    return forPath(path).extensions.contains(QFileInfo(path).suffix().toLower());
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
        if (!f.extensions.isEmpty())
            globs << patterns(f);
    return globs.join(QLatin1Char(' '));
}

}  // namespace mdformat
