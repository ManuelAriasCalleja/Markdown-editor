/// \file
/// \brief Los bloques de previsualización de los diagramas: reconocerlos y quitarlos.

#include "diagramdoc.h"

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextFrame>
#include <QTextList>

#include "quotes.h"

namespace mddiagram {

namespace {

bool isPreviewImage(const QTextCharFormat &format)
{
    return format.isImageFormat()
           && format.toImageFormat().name().startsWith(QLatin1String(kPreviewImageScheme));
}

// Lo escrito al lado de la imagen o del marcador hereda su formato.
QTextCharFormat withoutPreview(QTextCharFormat format)
{
    if (format.stringProperty(QTextFormat::ImageName).startsWith(QLatin1String(kPreviewImageScheme))) {
        for (const int property : {int(QTextFormat::ObjectType), int(QTextFormat::ImageName),
                                   int(QTextFormat::ImageWidth), int(QTextFormat::ImageHeight)})
            format.clearProperty(property);
    }
    if (format.boolProperty(PreviewCharProperty)) {
        format.clearProperty(PreviewCharProperty);
        format.clearProperty(QTextFormat::FontItalic);
        format.clearForeground();
    }
    return format;
}

bool isSubsequence(QStringView part, QStringView whole)
{
    qsizetype found = 0;
    for (qsizetype i = 0; i < whole.size() && found < part.size(); ++i)
        found += whole.at(i) == part.at(found) ? 1 : 0;
    return found == part.size();
}

// Del texto del marcador, que ya no está entero, lo que queda. Lo que se haya escrito en medio
// hereda sus marcas: es lo que hay entre su principio y su final, si no sale de él.
void removeAlteredNotice(const QTextBlock &block, const QString &notice)
{
    QString text;
    QList<int> positions;
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment fragment = it.fragment();
        if (!fragment.charFormat().boolProperty(PreviewCharProperty))
            continue;
        text += fragment.text();
        for (int i = 0; i < fragment.length(); ++i)
            positions << fragment.position() + i;
    }
    const qsizetype common = qMin(text.size(), notice.size());
    qsizetype start = 0;
    while (start < common && text.at(start) == notice.at(start))
        ++start;
    qsizetype end = 0;
    while (end < common - start && text.at(text.size() - 1 - end) == notice.at(notice.size() - 1 - end))
        ++end;
    // Sin su principio ni un trozo largo no es un resto del aviso: unas pocas letras coinciden con
    // cualquier texto.
    constexpr qsizetype kEnough = 8;
    if (start < kEnough && end < kEnough && !notice.startsWith(text)
        && (text.size() < kEnough || !notice.contains(text)))
        return;
    qsizetype last = text.size() - end;  // detrás de lo que se queda
    if (isSubsequence(QStringView{text}.mid(start, last - start),
                      QStringView{notice}.mid(start, notice.size() - end - start)))
        last = start;
    QTextCursor c(block);
    for (qsizetype i = positions.size() - 1; i >= 0; --i) {
        if (i >= start && i < last)
            continue;
        c.setPosition(positions.at(i));
        c.deleteChar();
    }
}

// Quita la imagen o el marcador, y deja lo demás como texto corriente.
void removeContent(const QTextBlock &block)
{
    QTextCursor c(block);
    const QString notice = block.blockFormat().stringProperty(PreviewTextProperty);
    if (const qsizetype at = notice.isEmpty() ? -1 : block.text().indexOf(notice); at >= 0) {
        c.setPosition(block.position() + int(at));
        c.setPosition(block.position() + int(at + notice.size()), QTextCursor::KeepAnchor);
        c.removeSelectedText();
    } else {
        removeAlteredNotice(block, notice);
    }
    struct Piece {
        int start;
        QString text;
        QTextCharFormat format;
    };
    QList<Piece> pieces;
    for (auto it = block.begin(); !it.atEnd(); ++it)
        pieces << Piece{it.fragment().position(), it.fragment().text(), it.fragment().charFormat()};
    for (qsizetype i = pieces.size() - 1; i >= 0; --i) {
        const Piece &piece = pieces.at(i);
        const QTextCharFormat format = withoutPreview(piece.format);
        QString kept = piece.text;
        // Sin tipo de objeto, el de la imagen que alguna orden ha escrito como texto.
        if (format.objectType() == QTextFormat::NoObject)
            kept.remove(QChar::ObjectReplacementCharacter);
        if (format == piece.format && kept == piece.text)
            continue;
        c.setPosition(piece.start);
        c.setPosition(piece.start + int(piece.text.size()), QTextCursor::KeepAnchor);
        c.insertText(kept, format);
    }
}

}  // namespace

bool isPreview(const QTextBlock &block)
{
    return block.isValid() && block.blockFormat().boolProperty(PreviewBlockProperty);
}

bool isPreviewContent(const QTextCharFormat &format)
{
    return isPreviewImage(format) || format.boolProperty(PreviewCharProperty);
}

bool touchesPreview(const QTextDocument *doc, int start, int end)
{
    return isPreview(doc->findBlock(start)) || isPreview(doc->findBlock(end));
}

QTextBlockFormat paragraphAfter(const QTextBlock &block)
{
    QTextBlockFormat format;
    QTextBlock code = block;
    while (isPreview(code))  // si algo la ha partido, son varias
        code = code.previous();
    const QTextBlockFormat from = code.blockFormat();
    if (!code.isValid() || !from.hasProperty(QTextFormat::BlockCodeFence))
        return format;
    // Si el código es la viñeta, su sangría la lleva la lista.
    format.setIndent(code.textList() ? code.textList()->format().indent() : from.indent());
    for (const int property : {int(QTextFormat::BlockQuoteLevel), int(QTextFormat::BlockLeftMargin),
                               int(QTextFormat::BlockRightMargin), mdquote::PathProperty})
        if (from.hasProperty(property))
            format.setProperty(property, from.property(property));
    return format;
}

void removePreview(const QTextBlock &block)
{
    removeContent(block);
    QTextCursor c(block);
    c.setBlockFormat(block.text().isEmpty() ? QTextBlockFormat() : paragraphAfter(block));
    if (!block.text().isEmpty())
        return;
    // Con una tabla al lado, seleccionar hasta el bloque de al lado la seleccionaría entera.
    const auto beside = [&c](const QTextBlock &other) {
        return other.isValid() && QTextCursor(other).currentFrame() == c.currentFrame();
    };
    const QTextBlock next = block.next();
    const QTextBlock previous = block.previous();
    if (beside(next)) {
        c.setPosition(next.position(), QTextCursor::KeepAnchor);
        c.removeSelectedText();
    } else if (beside(previous)) {
        const QTextBlockFormat format = previous.blockFormat();
        c.setPosition(block.position() - 1, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        c.setBlockFormat(format);
    }
}

bool isPlaceholder(const QTextBlock &block)
{
    return isPreview(block) && block.blockFormat().boolProperty(PreviewPlaceholderProperty);
}

namespace {

void removeWhere(QTextDocument *doc, bool (*wanted)(const QTextBlock &))
{
    // De atrás hacia delante, para no invalidar las posiciones que faltan.
    QList<int> positions;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (wanted(b))
            positions.append(b.position());
    QTextCursor c(doc);
    c.beginEditBlock();
    for (auto it = positions.crbegin(); it != positions.crend(); ++it)
        removePreview(doc->findBlock(*it));
    c.endEditBlock();
}

}  // namespace

void removePreviewBlocks(QTextDocument *doc)
{
    removeWhere(doc, &isPreview);
}

bool markHiddenPreviews(const QTextDocument *doc, QTextDocument *clone)
{
    bool found = false;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (!isPreview(b) || b.isVisible())
            continue;
        found = true;
        if (!clone)
            break;
        QTextBlockFormat hidden;
        hidden.setProperty(PreviewPlaceholderProperty, true);
        QTextCursor(clone->findBlockByNumber(b.blockNumber())).mergeBlockFormat(hidden);
    }
    return found;
}

void removePlaceholders(QTextDocument *doc)
{
    removeWhere(doc, &isPlaceholder);
}

}  // namespace mddiagram
