/// \file
/// \brief Implementación del pipeline de carga de Markdown (protección y pasadas
///        de render de fórmulas, notas al pie y admoniciones).

#include "markdownrender.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextFragment>

#include "admonitions.h"
#include "blockseparators.h"
#include "charformatfix.h"
#include "codeblock.h"
#include "codespanfix.h"
#include "emphasis.h"
#include "footnotes.h"
#include "htmlanchors.h"
#include "hardbreaks.h"
#include "linktargets.h"
#include "listprefix.h"
#include "literalescapes.h"
#include "mathblocks.h"
#include "nestedheadings.h"
#include "quotes.h"
#include "rawhtml.h"
#include "sentinels.h"
#include "supsub.h"
#include "tableedit.h"
#include "tablescan.h"

namespace {

// Las marcas que hayan caído en la dirección de un enlace o en los datos de una imagen, donde
// `find` no llega.
void removeMarksFromFormats(QTextDocument *doc)
{
    static const QRegularExpression re(QStringLiteral("[\\x{FDEA}]\\x{B7}|\\x{B7}[\\x{FDE8}]"));
    QList<QPair<QPair<int, int>, QTextCharFormat>> changes;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment fragment = it.fragment();
            QTextCharFormat format = fragment.charFormat();
            if (!format.isAnchor() && !format.isImageFormat())
                continue;
            bool changed = false;
            const QMap<int, QVariant> properties = format.properties();
            for (auto p = properties.cbegin(); p != properties.cend(); ++p) {
                if (p.value().typeId() != QMetaType::QString)
                    continue;
                QString value = p.value().toString();
                if (!value.contains(re))
                    continue;
                format.setProperty(p.key(), value.remove(re));
                changed = true;
            }
            if (changed)
                changes << qMakePair(qMakePair(fragment.position(), fragment.length()), format);
        }
    }
    QTextCursor c(doc);
    for (const auto &change : std::as_const(changes)) {
        c.setPosition(change.first.first);
        c.setPosition(change.first.first + change.first.second, QTextCursor::KeepAnchor);
        c.setCharFormat(change.second);
    }
}

}  // namespace

QString mdrender::protect(const QString &markdown)
{
    // Notas al pie primero, luego fórmulas; el super/subíndice después (sus `^`/`~`
    // no interfieren con `$`/`[^id]`, y así sus centinelas ya no se ven como delimitadores).
    // Los encabezados anidados antes que nada, mientras las líneas son las del usuario. Las
    // barras de escape, cuando las de las fórmulas ya están a salvo; y lo último, el código en
    // línea, que para entonces incluye las fórmulas.
    QString out = mdmath::protectMath(
        mdfootnote::protectFootnotes(mdnestedheading::protect(
            mdlink::protect(
                mdquote::protect(mdadmonition::protect(mdhtml::protect(markdown)))))));
    out = mdemphasis::protect(mdsupsub::protect(mdescape::protect(out)));
    out = mdseparator::protectItemCode(mdseparator::joinBlankLines(out));
    out = mdtablescan::protect(mdcodeblock::protectAdjacentFences(out));
    out = mdhardbreak::protect(mdlistprefix::protectLoose(out));

    // Qt toma por metadatos, y descarta, lo que haya entre un `---` inicial y el siguiente.
    // Los metadatos de verdad ya los ha separado DocumentIo: aquí son dos rayas, con texto
    // del usuario entre ellas. La línea en blanco hace que no los reconozca.
    if (out.startsWith(QLatin1String("---")))
        out.prepend(QLatin1Char('\n'));

    // Salto de línea final: RODEO a un fallo de Qt, no una preferencia de estilo.
    // `QTextDocument::setMarkdown` **mata el proceso** en Windows (0xC0000005:
    // escritura fuera de rango en QUtf8::convertFromUnicode, vía
    // QTextMarkdownImporter) con un documento que empieza y acaba por una regla
    // temática `---` sin salto de línea final. El caso mínimo son seis
    // caracteres —`---\n\n---`— y basta un `\n` al final para esquivarlo. Que no
    // es cosa nuestra lo demuestra `tools/qtmdrepro`, que enlaza solo Qt y
    // revienta igual. Lo cazó tst_roundtripfuzz (caso 281), pero NO es entrada
    // sintética: cualquier `.md` que cierre con `---` sin salto final tumbaba el
    // editor al abrirlo.
    //
    // **Arreglado aguas arriba**: cae en Qt 6.8.2 y pasa en 6.9.3 y 6.10.3
    // (barrido de versiones en el job `qt-version-sweep`). El rodeo se queda
    // mientras se soporte Qt 6.8 o anterior; para retirarlo, ver a `qtmdrepro`
    // dejar de caer en el CI de Windows.
    //
    // Va aquí porque `protect()` es el embudo por el que pasa TODO lo que se
    // carga (DocumentIo::load, loadFromString y MainWindow::setBodyMarkdown), y
    // es inocuo por construcción: un salto de línea al final no cambia la
    // semántica del Markdown ni, por tanto, el documento resultante.
    if (!out.endsWith(QLatin1Char('\n')))
        out += QLatin1Char('\n');
    return out;
}

void mdrender::renderPasses(QTextDocument *doc)
{
    if (!doc)
        return;
    // Las tres pasadas reformatean fragmentos por todo el documento. Agruparlas en
    // un único edit block evita que cada una provoque un re-trazado intermedio
    // (parpadeo visible al cargar un archivo grande) y las fusiona en un solo undo.
    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    mdseparator::removeStrayCellBlocks(doc);
    mdtable::applyMarks(doc);  // antes de vaciar los rellenos, que son sus marcas
    mdquote::render(doc);  // las tablas ya dicen en qué cita están
    mdadmonition::applyMarks(doc);
    mdseparator::clearItemFillers(doc);
    removeMarksFromFormats(doc);
    mdlistprefix::renderLoose(doc);  // la señal va delante de lo que tenga el elemento
    mdhtml::render(doc);
    mdhardbreak::render(doc);
    mdlink::render(doc);
    mdescape::render(doc);
    mdemphasis::render(doc);
    mdcodespan::unescapeCellPipes(doc);
    mdcodeblock::numberFences(doc);
    mdnestedheading::render(doc);
    // Antes que las demás: reponer el formato de carácter que el importador de Qt deja
    // mal (encabezados cortados tras un span, tamaño de código clavado). Va primero
    // para que las demás pasadas partan del formato bueno: los runs de una fórmula
    // heredan el del code span protegido, que en un encabezado ya viene arreglado.
    mdcharfix::apply(doc);
    mdmath::renderMathInDocument(doc);
    mdfootnote::renderFootnotesInDocument(doc);
    mdadmonition::renderAdmonitionsInDocument(doc);
    mdsupsub::renderInDocument(doc);
    mdanchor::renderInDocument(doc);
    cursor.endEditBlock();
}

void mdrender::setMarkdownWithExtensions(QTextEdit *editor, const QString &markdown)
{
    if (!editor)
        return;
    // document()->setMarkdown (no editor->setMarkdown) para poder fijar las
    // features (NoHTML); el QTextEdit refleja el documento igual.
    editor->document()->setMarkdown(protect(markdown), kMarkdownFeatures);
    renderPasses(editor->document());
}

QString mdrender::imageAltFallback(const QString &destination)
{
    QString path = destination;
    if (path.startsWith(QLatin1Char('<')) && path.endsWith(QLatin1Char('>')))
        path = path.mid(1, path.size() - 2);
    const QString name = QFileInfo(path).completeBaseName();
    return name.isEmpty() ? QStringLiteral("imagen") : name;
}

QString mdrender::imageMarkdown(const QString &destination, const QString &alt)
{
    QString dest = destination;
    // Un `<`/`>` dentro de la propia ruta rompería el envoltorio `<...>`: se codifica.
    if (dest.contains(QLatin1Char('<')) || dest.contains(QLatin1Char('>'))) {
        dest.replace(QLatin1String("<"), QLatin1String("%3C"));
        dest.replace(QLatin1String(">"), QLatin1String("%3E"));
    }
    if (dest.contains(QLatin1Char(' ')) || dest.contains(QLatin1Char('('))
        || dest.contains(QLatin1Char(')')))
        dest = QLatin1Char('<') + dest + QLatin1Char('>');

    QString text = alt.isEmpty() ? imageAltFallback(destination) : alt;
    text.replace(QLatin1String("["), QLatin1String("\\["));  // cerrarían el rótulo
    text.replace(QLatin1String("]"), QLatin1String("\\]"));
    return QStringLiteral("![%1](%2)").arg(text, dest);
}
