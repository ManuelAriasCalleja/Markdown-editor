/// \file
/// \brief Implementación de las funciones puras de `mdoutline`.

#include "outline.h"

#include <algorithm>
#include <memory>

#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QVector>

#include "sentinels.h"
#include "tableedit.h"

QList<OutlineHeading> mdoutline::headingsOf(const QTextDocument *doc)
{
    QList<OutlineHeading> headings;
    if (!doc)
        return headings;

    for (QTextBlock block = doc->begin(); block != doc->end(); block = block.next()) {
        const int level = block.blockFormat().headingLevel();
        if (level > 0)
            headings.append({level,
                             block.text().remove(QChar::ObjectReplacementCharacter).trimmed(),
                             block.blockNumber()});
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
    const QString f = filter.trimmed();
    if (f.isEmpty()) {
        for (int i = 0; i < headings.size(); ++i)
            visible.insert(i);
        return visible;
    }
    for (int j = 0; j < headings.size(); ++j) {
        if (!headings.at(j).text.contains(f, Qt::CaseInsensitive))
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
        md += QStringLiteral("- ") + h.text + QLatin1Char('\n');
        stack.append(h.level);
    }
    return md;
}

QList<int> mdoutline::headingLines(const QTextDocument *doc)
{
    QList<int> out;
    if (!doc)
        return out;
    // Se busca cada encabezado por una marca puesta en él, y no por su aspecto en el
    // Markdown: los que van en una lista o en una cita (`- # Título`) no empiezan la línea.
    std::unique_ptr<QTextDocument> clone(doc->clone());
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
