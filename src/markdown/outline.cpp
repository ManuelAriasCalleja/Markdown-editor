/// \file
/// \brief Implementación de las funciones puras de `mdoutline`.

#include "outline.h"

#include <algorithm>
#include <memory>

#include <QFileInfo>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextFragment>
#include <QVector>

#include "blockseparators.h"
#include "literalescapes.h"
#include "mathblocks.h"
#include "sentinels.h"
#include "tableedit.h"
#include "texttransform.h"

namespace {

// Lo que se lee en un encabezado: una fórmula en dos dimensiones y una imagen son en el
// documento un solo carácter, que no dice nada.
QString titleOf(const QTextBlock &block)
{
    QString text = block.text();
    if (!text.contains(QChar::ObjectReplacementCharacter))
        return text.trimmed();
    text.clear();
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        const QTextCharFormat format = fragment.charFormat();
        if (!fragment.text().startsWith(QChar::ObjectReplacementCharacter)) {
            text += fragment.text();
        } else if (format.objectType() == mdmath::MathObjectType) {
            text += mdmath::texToUnicode(format.stringProperty(mdmath::MathTexProperty));
        } else if (format.isImageFormat()) {
            const QString alt = format.stringProperty(QTextFormat::ImageAltText);
            const QString name = format.toImageFormat().name();
            if (!alt.trimmed().isEmpty())
                text += alt;
            else if (!name.startsWith(QLatin1String("data:")))
                text += QFileInfo(name).fileName();
        }
    }
    return text.remove(QChar::ObjectReplacementCharacter).trimmed();
}

// Que ningún signo del título sea Markdown: `1. Introducción` abriría otra lista y
// `vector<T>`, una etiqueta. Lo tecleado como texto ya se escapa al guardar, si hace falta.
QString escaped(const QString &title)
{
    QString out;
    for (const QChar c : title) {
        const char16_t u = c.unicode();
        if (u > 0x20 && u < 0x7F && !c.isLetterOrNumber())
            out += QLatin1Char('\\');
        out += c == QChar::LineSeparator ? QChar(QLatin1Char(' ')) : c;
    }
    return out;
}

}  // namespace

QList<OutlineHeading> mdoutline::headingsOf(const QTextDocument *doc)
{
    QList<OutlineHeading> headings;
    if (!doc)
        return headings;

    for (QTextBlock block = doc->begin(); block != doc->end(); block = block.next()) {
        const int level = block.blockFormat().headingLevel();
        if (level > 0)
            headings.append({level, titleOf(block), block.blockNumber()});
    }
    return headings;
}

int mdoutline::shiftedLevel(int current, int delta)
{
    if (current < 1)
        return 0;  // no es un encabezado: sin cambio
    return std::clamp(current + delta, 1, 6);
}

QSet<int> mdoutline::visibleOrdinals(const QList<OutlineHeading> &headings,
                                     const QString &filter)
{
    QSet<int> visible;
    const QString f = mdtext::folded(filter.trimmed());
    if (f.isEmpty()) {
        for (int i = 0; i < headings.size(); ++i)
            visible.insert(i);
        return visible;
    }
    for (int j = 0; j < headings.size(); ++j) {
        if (!mdtext::folded(headings.at(j).text).contains(f))
            continue;
        visible.insert(j);
        // Ancestros: hacia atrás, cada nivel estrictamente menor cuelga a este.
        int needLevel = headings.at(j).level;
        for (int i = j - 1; i >= 0 && needLevel > 1; --i) {
            if (headings.at(i).level < needLevel) {
                visible.insert(i);
                needLevel = headings.at(i).level;
            }
        }
    }
    return visible;
}

QString mdoutline::tableOfContentsMarkdown(const QList<OutlineHeading> &headings)
{
    QString md;
    QVector<int> stack;  // niveles de los ancestros vigentes (misma idea que rebuild)
    for (const OutlineHeading &h : headings) {
        while (!stack.isEmpty() && stack.last() >= h.level)
            stack.removeLast();
        const int depth = stack.size();  // 0 = raíz
        md += QString(qsizetype(depth) * 2, QLatin1Char(' '));
        md += QStringLiteral("- ") + escaped(h.text) + QLatin1Char('\n');
        stack.append(h.level);
    }
    return md;
}

QTextDocumentFragment mdoutline::tableOfContents(const QList<OutlineHeading> &headings)
{
    QTextDocument doc;
    doc.setMarkdown(tableOfContentsMarkdown(headings));
    QTextCharFormat literal;
    literal.setProperty(mdescape::LiteralMarkerProperty, true);
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        const QString text = b.text();
        // Una barra del texto se guarda doble, y deja de proteger el signo que lleva detrás.
        const bool math =
            !mdmath::findMath(QString(text).replace(QLatin1Char('\\'), QLatin1Char('.'))).isEmpty();
        const bool script = text.count(QLatin1Char('^')) > 1;
        for (int i = 0; i < text.size(); ++i) {
            const QChar ch = text.at(i);
            if (ch != QLatin1Char('<') && !(math && ch == QLatin1Char('$'))
                && !(script && ch == QLatin1Char('^')
                     && (i == 0 || text.at(i - 1) != QLatin1Char('['))))  // una nota al pie
                continue;
            QTextCursor c(&doc);
            c.setPosition(b.position() + i);
            c.setPosition(b.position() + i + 1, QTextCursor::KeepAnchor);
            c.mergeCharFormat(literal);
        }
    }
    return QTextDocumentFragment(&doc);
}

QList<int> mdoutline::headingLines(const QTextDocument *doc)
{
    QList<int> out;
    if (!doc)
        return out;
    // Se busca cada encabezado por una marca puesta en él, y no por su aspecto en el
    // Markdown: los que van en una lista o en una cita (`- # Título`) no empiezan la línea.
    std::unique_ptr<QTextDocument> clone(doc->clone());
    mdseparator::restoreFirstItem(doc, clone.get());
    int headings = 0;
    for (QTextBlock b = clone->begin(); b.isValid(); b = b.next()) {
        if (b.blockFormat().headingLevel() < 1)
            continue;
        QTextCursor(b).insertText(QString(mdsentinel::kOutlineMark), QTextCharFormat());
        ++headings;
    }
    const QStringList lines = mdtable::documentMarkdown(clone.get()).split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i)
        if (lines.at(i).contains(mdsentinel::kOutlineMark))
            out.append(lines.at(i).startsWith(QLatin1Char('#')) ? i : -1);
    if (out.size() != headings)
        out.clear();
    return out;
}

QString mdoutline::moveSection(const QString &markdown, const QList<int> &headings,
                               int fromOrdinal, int toOrdinal, bool placeAfter)
{
    if (fromOrdinal == toOrdinal && !placeAfter)
        return markdown;
    if (fromOrdinal < 0 || fromOrdinal >= headings.size() || headings.at(fromOrdinal) < 0
        || toOrdinal < 0 || toOrdinal >= headings.size() || headings.at(toOrdinal) < 0)
        return markdown;
    QStringList lines = markdown.split(QLatin1Char('\n'));
    const auto levelAt = [&lines](int line) {
        const QString &text = lines.at(line);
        int level = 0;
        while (level < text.size() && text.at(level) == QLatin1Char('#'))
            ++level;
        return level;
    };

    // Fin (exclusivo, en líneas) de la sección del ordinal k: el siguiente encabezado de
    // nivel igual o menor, o el final del documento. Los de dentro de una lista o una cita
    // son contenido.
    const auto sectionEnd = [&](int k) {
        const int level = levelAt(headings.at(k));
        for (int m = k + 1; m < headings.size(); ++m)
            if (headings.at(m) >= 0 && levelAt(headings.at(m)) <= level)
                return headings.at(m);
        return int(lines.size());
    };

    const int sStart = headings.at(fromOrdinal);
    const int sEnd = sectionEnd(fromOrdinal);

    // No mover una sección dentro de sí misma.
    const int destLine = headings.at(toOrdinal);
    if (destLine >= sStart && destLine < sEnd)
        return markdown;

    int insertLine = placeAfter ? sectionEnd(toOrdinal) : destLine;

    const QStringList moved = lines.mid(sStart, sEnd - sStart);
    lines.erase(lines.begin() + sStart, lines.begin() + sEnd);
    if (insertLine >= sEnd)
        insertLine -= (sEnd - sStart);  // las líneas tras el hueco se desplazaron

    for (int j = 0; j < moved.size(); ++j)
        lines.insert(insertLine + j, moved.at(j));

    return lines.join(QLatin1Char('\n'));
}
