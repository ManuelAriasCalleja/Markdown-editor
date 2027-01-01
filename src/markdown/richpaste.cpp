/// \file
/// \brief Implementación de la conversión HTML→Markdown del portapapeles.

#include "richpaste.h"

#include "codeblock.h"
#include "htmlpage.h"
#include "literalescapes.h"
#include "supsub.h"
#include "tableedit.h"

#include <QFontDatabase>
#include <QFontInfo>
#include <QMimeData>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextList>
#include <QTextTable>
#include <QUrl>
#include <QVariant>

#include <utility>

namespace mdrichpaste {

namespace {

// Lo pegado puede citar cualquier archivo, y aquí no hace falta ninguno: no se dibuja.
class Pasted : public QTextDocument
{
protected:
    QVariant loadResource(int, const QUrl &) override { return QByteArray(""); }
};

// Qt solo entiende `<s>`.
QString withStrikes(QString html)
{
    static const QRegularExpression re(QStringLiteral("<(/?)(?:del|strike)(?=[\\s>])[^>]*>"),
                                       QRegularExpression::CaseInsensitiveOption);
    return html.replace(re, QStringLiteral("<\\1s>"));
}

// Un texto elevado (`10<sup>6</sup>`) se guardaba como uno cualquiera: cambiaba la cifra. Sus marcas no
// admiten espacios, así que va palabra a palabra.
void markSupSub(QTextDocument &doc)
{
    static const QRegularExpression wordRe(QStringLiteral("[^\\s^~\\x{FFFC}]+"));
    QList<std::pair<int, int>> words;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            const auto align = f.charFormat().verticalAlignment();
            if ((align != QTextCharFormat::AlignSuperScript && align != QTextCharFormat::AlignSubScript)
                || f.charFormat().fontFixedPitch())
                continue;
            for (auto word = wordRe.globalMatch(f.text()); word.hasNext();) {
                const QRegularExpressionMatch m = word.next();
                words << std::pair(f.position() + int(m.capturedStart()), int(m.capturedLength()));
            }
        }
    }
    QTextCharFormat mark;
    mark.setProperty(mdsupsub::SupSubProperty, true);
    QTextCursor c(&doc);
    for (const auto &[position, length] : std::as_const(words)) {
        c.setPosition(position);
        c.setPosition(position + length, QTextCursor::KeepAnchor);
        c.mergeCharFormat(mark);
    }
}

// Las líneas de cada `<pre>`, como las de un bloque de código del editor: Qt las escribía separadas, y
// con los asteriscos de su formato dentro. En una celda no cabe un bloque: cada línea va como código
// en línea. Un `<pre>` con una imagen no es código.
void markCode(QTextDocument &doc)
{
    for (QTextBlock b = doc.begin(); b.isValid();) {
        if (!isCode(b)) {
            b = b.next();
            continue;
        }
        QList<QTextBlock> lines{b};
        bool hasImage = false;
        for (b = b.next(); isCode(b) && !startsCode(b); b = b.next())
            lines << b;
        for (const QTextBlock &line : std::as_const(lines))
            hasImage = hasImage || line.text().contains(QChar::ObjectReplacementCharacter);
        const bool inCell = QTextCursor(lines.constFirst()).currentTable() != nullptr;
        // Qt deja al final el espacio que hubiera detrás del `</pre>`.
        QTextCursor end(lines.constLast());
        end.movePosition(QTextCursor::EndOfBlock);
        while (!hasImage && !end.atBlockStart() && doc.characterAt(end.position() - 1) == QLatin1Char(' '))
            end.deletePreviousChar();
        // El salto con el que acaba un `<pre>` no es otra línea.
        if (lines.size() > 1 && lines.constLast().text().isEmpty()) {
            QTextCursor extra(lines.takeLast());
            extra.deletePreviousChar();
        }
        // Lo primero de un elemento de lista: Qt hace un elemento de cada línea. Va dentro de uno vacío,
        // como al abrir un archivo.
        int indent = 0;
        if (const QTextList *list = lines.constFirst().textList(); list && !hasImage && !inCell) {
            indent = list->format().indent();
            QTextCursor c(lines.constFirst());
            c.insertBlock();
            lines.first() = c.block();
            QTextBlockFormat item = c.block().previous().blockFormat();
            item.clearProperty(QTextFormat::BlockNonBreakableLines);
            QTextCursor(c.block().previous()).setBlockFormat(item);
        }
        const int id = mdcodeblock::nextFenceId();
        for (const QTextBlock &line : std::as_const(lines)) {
            QTextCursor c(line);
            QTextBlockFormat format = line.blockFormat();
            if (hasImage || inCell) {
                format.clearProperty(QTextFormat::BlockNonBreakableLines);
            } else {
                format.setProperty(QTextFormat::BlockCodeFence, QStringLiteral("`"));
                format.setProperty(QTextFormat::BlockCodeLanguage, QString());
                format.setProperty(mdcodeblock::FenceIdProperty, id);
                if (indent > 0) {
                    format.clearProperty(QTextFormat::ObjectIndex);
                    format.clearProperty(QTextFormat::BlockMarker);
                    format.setIndent(indent);
                }
            }
            c.setBlockFormat(format);
            if (hasImage)
                continue;
            QTextCharFormat plain;  // como el de un archivo abierto
            plain.setFontFixedPitch(true);
            plain.setFontFamilies({QFontDatabase::systemFont(QFontDatabase::FixedFont).family()});
            c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            c.setCharFormat(plain);
        }
    }
}

// Pone `format` en cada tramo. En un solo paso y de atrás adelante: con muchos en un párrafo, de otra
// forma el tiempo es cuadrático.
void mark(QTextDocument &doc, const QList<QPair<int, int>> &runs, const QTextCharFormat &format)
{
    QTextCursor c(&doc);
    c.beginEditBlock();
    for (auto run = runs.crbegin(); run != runs.crend(); ++run) {
        c.setPosition(run->first);
        c.setPosition(run->second, QTextCursor::KeepAnchor);
        c.mergeCharFormat(format);
    }
    c.endEditBlock();
}

// Qt pone el nombre de un ancla solo en la primera letra de lo que sigue: un código en línea quedaba en
// dos, y al escribirlo salían acentos graves en medio.
void dropAnchorNames(QTextDocument &doc)
{
    QList<std::pair<QPair<int, int>, QTextCharFormat>> changes;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next())
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            QTextCharFormat format = it.fragment().charFormat();
            if (!format.hasProperty(QTextFormat::AnchorName))
                continue;
            format.clearProperty(QTextFormat::AnchorName);
            if (format.anchorHref().isEmpty())
                format.clearProperty(QTextFormat::IsAnchor);
            const int start = it.fragment().position();
            changes.append({{start, start + it.fragment().length()}, format});
        }
    QTextCursor c(&doc);
    c.beginEditBlock();
    for (auto change = changes.crbegin(); change != changes.crend(); ++change) {
        c.setPosition(change->first.first);
        c.setPosition(change->first.second, QTextCursor::KeepAnchor);
        c.setCharFormat(change->second);
    }
    c.endEditBlock();
}

// El código en línea, con la misma propiedad que al abrir un archivo. Del HTML llega solo con su tipo
// de letra: lo escribía Qt, que le pone barras delante de los signos, y ahí dentro se quedan.
void markInlineCode(QTextDocument &doc)
{
    // «Mono» como palabra: «Monotype Corsiva» no es de ancho fijo.
    static const QRegularExpression monoRe(
        QStringLiteral("mono(?:\\b|_|space|lisa)|monaco|courier|consolas|menlo"),
        QRegularExpression::CaseInsensitiveOption);
    QList<QPair<int, int>> found;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        if (mdcodeblock::isCode(b.blockFormat()))
            continue;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextCharFormat format = it.fragment().charFormat();
            if (!format.hasProperty(QTextFormat::FontFamilies) || format.fontFixedPitch()
                || format.objectType() != QTextFormat::NoObject)
                continue;
            if (format.fontFamilies().toStringList().join(QLatin1Char(' ')).contains(monoRe)
                || QFontInfo(format.font()).fixedPitch())
                found << qMakePair(it.fragment().position(),
                                   it.fragment().position() + it.fragment().length());
        }
    }
    QTextCharFormat code;
    code.setFontFixedPitch(true);
    mark(doc, found, code);
}

// El sangrado de la primera línea que pone `prepareHtml` a cada `<pre>` de un HTML de Qt: con su etiqueta
// `qrichtext`, Qt no dice qué bloques lo son. Quitársela no vale: sin ella no conserva los espacios
// seguidos, y toma por texto los saltos de línea que él mismo escribe entre los bloques.
constexpr int kCodeIndent = 20000;

void restoreCodeLines(QTextDocument &doc)
{
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        QTextBlockFormat format = b.blockFormat();
        if (qRound(format.textIndent()) != kCodeIndent)
            continue;
        format.clearProperty(QTextFormat::TextIndent);
        format.setNonBreakableLines(true);
        QTextCursor(b).setBlockFormat(format);
    }
}

// Lo que `prepareHtml` suma al margen por cada cita. Ninguna página pone uno así, y Qt va sumando los de
// lo que hay dentro: del total sale en cuántas está.
constexpr int kQuoteMargin = 10000;

int quotesIn(qreal left, qreal right)
{
    return qMax(0, qRound(qMin(left, right) / kQuoteMargin));
}

template <typename Format>
void restoreMargins(Format &format, int quotes)
{
    constexpr qreal kUsual = 40;  // el que da Qt a cada nivel
    format.setLeftMargin(format.leftMargin() - quotes * (kQuoteMargin - kUsual));
    format.setRightMargin(format.rightMargin() - quotes * (kQuoteMargin - kUsual));
}

// Qt solo señala como cita el primer bloque de cada `<blockquote>`. Los demás se conocen por el margen
// que pone `prepareHtml`, y las rayas, que no tienen, por su anchura.
void markQuotes(QTextDocument &doc)
{
    QList<QTextTable *> tables;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        QTextCursor c(b);
        QTextTable *table = c.currentTable();
        if (table && !tables.contains(table))
            tables << table;
        const QTextBlockFormat before = b.blockFormat();
        QTextBlockFormat format = before;
        int level = quotesIn(format.leftMargin(), format.rightMargin());
        if (level > 0)
            restoreMargins(format, level);
        const QTextLength rule = format.lengthProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
        if (rule.type() == QTextLength::FixedLength && rule.rawValue() >= kQuoteMargin) {
            level = qRound(rule.rawValue() / kQuoteMargin);
            format.setProperty(QTextFormat::BlockTrailingHorizontalRulerWidth,
                               QTextLength(QTextLength::PercentageLength, 100));
        }
        if (level > 0 && !table)  // en una celda no cabe una cita
            format.setProperty(QTextFormat::BlockQuoteLevel, level);
        else
            format.clearProperty(QTextFormat::BlockQuoteLevel);
        if (format != before)
            c.setBlockFormat(format);
    }
    for (QTextTable *table : std::as_const(tables)) {
        QTextTableFormat format = table->format();
        const int level = quotesIn(format.leftMargin(), format.rightMargin());
        if (level == 0)
            continue;
        restoreMargins(format, level);
        table->setFormat(format);
        if (!qobject_cast<QTextTable *>(table->parentFrame()))
            mdtable::setQuoteLevel(table, level);
    }
}

// Una etiqueta que se lee en la página es texto: sin una barra, en el Markdown sería una de verdad.
void markLiteralTags(QTextDocument &doc)
{
    const auto opensTag = [](QChar next) {
        return (next.unicode() < 128 && next.isLetter()) || next == QLatin1Char('/')
               || next == QLatin1Char('!') || next == QLatin1Char('?');
    };
    QList<QPair<int, int>> found;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        if (isCode(b))
            continue;
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.charFormat().fontFixedPitch())
                continue;
            const QString text = f.text();
            for (qsizetype at = text.indexOf(QLatin1Char('<')); at >= 0;
                 at = text.indexOf(QLatin1Char('<'), at + 1)) {
                const int position = f.position() + int(at);
                // Lo que sigue puede estar en otro formato.
                if (opensTag(at + 1 < text.size() ? text.at(at + 1) : doc.characterAt(position + 1)))
                    found << qMakePair(position, position + 1);
            }
        }
    }
    QTextCharFormat literal;
    literal.setProperty(mdescape::LiteralMarkerProperty, true);
    mark(doc, found, literal);
}

// Una etiqueta `<pre>` con el sangrado que la señala.
QString markedPre(QString tag)
{
    static const QRegularExpression styleRe(QStringLiteral("\\bstyle\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)')"),
                                            QRegularExpression::CaseInsensitiveOption);
    const QString indent = QStringLiteral(";text-indent:%1px;").arg(kCodeIndent);
    const QRegularExpressionMatch m = styleRe.match(tag);
    if (m.hasMatch())
        return tag.insert(m.hasCaptured(2) ? m.capturedEnd(2) : m.capturedEnd(1), indent);
    return tag.insert(4, QStringLiteral(" style=\"%1\"").arg(indent));
}

// El HTML ajeno, listo para que lo lea Qt: cada `<blockquote>` con un margen enorme, y cada raya de dentro
// con una anchura igual, que es por lo que luego `markQuotes` sabe qué hay en cada cita.
QString prepareHtml(const QString &html)
{
    // Lo que no acaba llega hasta el final, como en HTML.
    static const QRegularExpression tagRe(
        QStringLiteral("<!--.*?(?:-->|$)|<(/?blockquote|hr|meta|pre)\\b(?:\"[^\"]*\"|'[^']*'|[^'\">])*>"),
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    QString out;
    qsizetype done = 0;
    int level = 0;
    bool fromQt = false;
    for (auto it = tagRe.globalMatch(html); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        const QString tag = m.captured(1).toLower();
        QString changed;
        if (tag == QLatin1String("blockquote")) {
            ++level;
            changed = QStringLiteral("<blockquote style=\"margin-left:%1px;margin-right:%1px\">")
                          .arg(kQuoteMargin);
        } else if (tag == QLatin1String("hr") && level > 0) {
            changed = QStringLiteral("<hr width=\"%1\">").arg(level * kQuoteMargin);
        } else if (tag == QLatin1String("pre") && fromQt) {
            changed = markedPre(m.captured());
            // De lo copiado, Qt une el primer bloque a lo que haya donde se pega. Si es la primera de
            // varias líneas de código, se quedaba fuera de las demás.
            static const QString start = QStringLiteral("<!--StartFragment-->");
            const QStringView rest = QStringView{html}.mid(m.capturedEnd());
            if (rest.startsWith(start)
                && !rest.left(rest.indexOf(QLatin1String("</pre"))).contains(QLatin1String("<!--EndFragment-->"))) {
                out += QStringView{html}.mid(done, m.capturedStart() - done);
                out += changed;
                done = m.capturedEnd() + start.size();
                continue;
            }
        } else {
            if (tag == QLatin1String("/blockquote"))
                level = qMax(0, level - 1);
            else if (tag == QLatin1String("meta"))
                fromQt = fromQt || m.captured().contains(QLatin1String("qrichtext"));
            continue;
        }
        out += QStringView{html}.mid(done, m.capturedStart() - done);
        out += changed;
        done = m.capturedEnd();
    }
    return out + html.mid(done);
}

}  // namespace

bool isCode(const QTextBlock &block)
{
    return block.isValid() && block.blockFormat().nonBreakableLines();
}

bool startsCode(const QTextBlock &block)
{
    // Solo la primera línea lleva el margen de arriba, y solo la última el de abajo.
    return isCode(block)
           && (!isCode(block.previous()) || block.blockFormat().hasProperty(QTextFormat::BlockTopMargin)
               || block.previous().blockFormat().hasProperty(QTextFormat::BlockBottomMargin));
}

QString htmlToMarkdown(const QString &html, const std::function<void(QTextDocument &)> &prepare)
{
    if (html.isEmpty())
        return QString();

    // El parser de HTML de Qt llena un QTextDocument con formatos de carácter y
    // de bloque; serializarlo a Markdown descarta lo que Markdown no expresa
    // (colores, fuentes, spans) y deja solo negrita/cursiva/listas/enlaces/etc.
    Pasted doc;
    doc.setHtml(prepareHtml(mdhtmlpage::prepared(withStrikes(html))));
    restoreCodeLines(doc);
    markInlineCode(doc);
    markLiteralTags(doc);  // antes de `prepare`, que puede poner etiquetas de verdad
    if (prepare)
        prepare(doc);
    dropAnchorNames(doc);
    markCode(doc);
    markSupSub(doc);
    markQuotes(doc);

    // Ruta de serialización canónica del proyecto (reinyecta alineación de tablas
    // y fórmulas), no `toMarkdown()` directo.
    QString md = mdtable::documentMarkdown(&doc);

    // `toMarkdown()` cierra siempre con un salto de línea; al insertar en el punto
    // del cursor no queremos forzar un párrafo extra. Delante lo hay si empieza por una tabla.
    while (md.endsWith(u'\n'))
        md.chop(1);
    while (md.startsWith(u'\n'))
        md.remove(0, 1);
    return md;
}

bool prefersPlainText(const QMimeData *source)
{
    // Con text/markdown viene de un editor de Qt (este mismo), cuyo HTML es fiel.
    if (!source || !source->hasHtml() || !source->hasText()
        || source->hasFormat(QStringLiteral("text/markdown"))
        || !source->text().trimmed().contains(QLatin1Char('\n')))
        return false;
    static const QRegularExpression formatting(
        QStringLiteral("<(?:p|h[1-6]|b|strong|i|em|u|s|strike|del|ins|mark|sup|sub|a|code|kbd"
                       "|samp|tt|ul|ol|li|dl|table|img|blockquote|hr)\\b"
                       "|font-weight:\\s*(?:bold|[6-9]00)|font-style:\\s*italic"
                       "|text-decoration[\\w-]*:\\s*(?:underline|line-through)"
                       "|vertical-align:\\s*su[bp]"),
        QRegularExpression::CaseInsensitiveOption);
    return !source->html().contains(formatting);
}

bool prefersHtml(const QMimeData *source)
{
    if (!source || !source->hasImage() || !source->hasHtml())
        return false;
    Pasted doc;
    doc.setHtml(source->html());
    QString text = doc.toPlainText();
    return !text.remove(QChar::ObjectReplacementCharacter).trimmed().isEmpty();
}

bool hasBlocks(const QTextDocument &doc)
{
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        const QTextBlockFormat format = b.blockFormat();
        if (b.textList() || format.headingLevel() > 0 || QTextCursor(b).currentTable()
            || format.hasProperty(QTextFormat::BlockCodeFence)
            || format.hasProperty(QTextFormat::BlockCodeLanguage)
            || format.hasProperty(QTextFormat::BlockQuoteLevel)
            || format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth))
            return true;
    }
    return false;
}

void insertInline(QTextCursor &cursor, const QTextDocument &doc)
{
    cursor.beginEditBlock();
    cursor.removeSelectedText();
    bool first = true;
    for (QTextBlock b = doc.begin(); b.isValid(); b = b.next()) {
        if (b.text().trimmed().isEmpty())
            continue;
        if (!first)
            cursor.insertText(QStringLiteral(" "), QTextCharFormat());
        first = false;
        // La negrita de un título o de la primera fila de una tabla no es del texto.
        const QTextTable *table = QTextCursor(b).currentTable();
        const bool heading = b.blockFormat().headingLevel() > 0
                             || (table && table->cellAt(b.position()).row() == 0);
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            QTextCharFormat format = it.fragment().charFormat();
            format.clearProperty(QTextFormat::FontSizeAdjustment);
            if (heading)
                format.clearProperty(QTextFormat::FontWeight);
            cursor.insertText(it.fragment().text(), format);
        }
    }
    cursor.endEditBlock();
}

}  // namespace mdrichpaste
