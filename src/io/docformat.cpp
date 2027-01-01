/// \file
/// \brief Implementación del catálogo de formatos de documento.

#include "docformat.h"

#include <QCoreApplication>
#include <QFileInfo>

namespace mdformat {

const QList<Format> &all()
{
    static const QList<Format> formats = {
        {Id::Markdown, {QStringLiteral("md"), QStringLiteral("markdown"), QStringLiteral("mdown"), QStringLiteral("mkd")},
         QT_TRANSLATE_NOOP("MainWindow", "Archivos Markdown (%1)"), /*literal=*/false, /*prose=*/true},
        {Id::PlainText, {QStringLiteral("txt")},
         QT_TRANSLATE_NOOP("MainWindow", "Texto plano (%1)"), /*literal=*/true, /*prose=*/true},
        {Id::Html, {QStringLiteral("html"), QStringLiteral("htm")},
         QT_TRANSLATE_NOOP("MainWindow", "Páginas HTML (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Html, Check::None, Preview::Page, Charset::Html, /*webPage=*/true},
        {Id::Xhtml, {QStringLiteral("xhtml")},
         QT_TRANSLATE_NOOP("MainWindow", "Páginas XHTML (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Xhtml, Check::Xml, Preview::Page, Charset::Html, /*webPage=*/true},
        {Id::Svg, {QStringLiteral("svg")},
         QT_TRANSLATE_NOOP("MainWindow", "Dibujos SVG (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Xml, Check::Xml, Preview::Image, Charset::Xml},
        {Id::Xml, {QStringLiteral("xml"), QStringLiteral("xsd"), QStringLiteral("xsl"), QStringLiteral("xslt")},
         QT_TRANSLATE_NOOP("MainWindow", "Archivos XML (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Xml, Check::Xml, Preview::None, Charset::Xml},
        {Id::Dtd, {QStringLiteral("dtd")},
         QT_TRANSLATE_NOOP("MainWindow", "Definiciones DTD (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Dtd, Check::None, Preview::None, Charset::Xml},
        {Id::Json, {QStringLiteral("json")},
         QT_TRANSLATE_NOOP("MainWindow", "Archivos JSON (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Json, Check::Json},
        {Id::Css, {QStringLiteral("css")},
         QT_TRANSLATE_NOOP("MainWindow", "Hojas de estilo CSS (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Css, Check::None, Preview::None, Charset::Css},
        {Id::Yaml, {QStringLiteral("yaml"), QStringLiteral("yml")},
         QT_TRANSLATE_NOOP("MainWindow", "Archivos YAML (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Yaml},
        {Id::Config, {QStringLiteral("toml"), QStringLiteral("ini"), QStringLiteral("conf"), QStringLiteral("cfg")},
         QT_TRANSLATE_NOOP("MainWindow", "Configuración (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::Ini},
        {Id::OtherText, {},
         QT_TRANSLATE_NOOP("MainWindow", "Texto plano (%1)"), /*literal=*/true, /*prose=*/false,
         Syntax::None, Check::None, Preview::None, Charset::Source},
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
