/// \file
/// \brief Implementación de la pasada de tipografía del documento.

#include "typography.h"

#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextTable>

// La colección de formatos de un documento no tiene interfaz pública (ver styleFormats).
#include <private/qtextdocument_p.h>
#include <private/qtextformat_p.h>

#include "codeblock.h"
#include "tableedit.h"

namespace mdtypography {
namespace {

// Gris con alpha bajo: el tinte compone sobre el fondo del tema (claro u oscuro) y
// sigue legible sin necesidad de reaplicarlo al cambiar de tema. El código va algo
// más marcado que la cita para leerse como «panel».
constexpr int kGray = 128;
constexpr int kCodeAlpha = 30;
constexpr int kQuoteAlpha = 18;

// Sangría (px) del panel de código respecto al margen del texto.
constexpr qreal kCodeSideMargin = 12;
// Relleno vertical (px) en los bordes superior/inferior del grupo de código.
constexpr qreal kCodePadding = 8;

bool isCodeBlock(const QTextBlock &b)
{
    return b.blockFormat().hasProperty(QTextFormat::BlockCodeFence);
}

bool inTable(const QTextBlock &b)
{
    QTextCursor c(b);
    return c.currentTable() != nullptr;
}

// Las celdas, montadas un píxel una sobre otra para que entre ellas haya un solo trazo. Lo que Qt
// llama unir los bordes (setBorderCollapse) solo dibuja los que tenga puestos cada celda.
constexpr qreal kCellSpacing = -1;

QTextTableFormat framed(QTextTableFormat format, const QColor &color)
{
    format.setBorder(1);
    format.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
    format.setBorderBrush(color);
    format.setBorderCollapse(false);
    format.setCellPadding(4);
    format.setCellSpacing(kCellSpacing);
    return format;
}

bool isRule(const QTextBlockFormat &format)
{
    return format.hasProperty(QTextFormat::BlockTrailingHorizontalRulerWidth);
}

// Qt pinta una raya con el color del fondo de su bloque: con el tinte de una cita no se ve. El tinte
// se guarda aparte, para la barra y para el párrafo que salga de la raya.
// Devuelve si ha cambiado algo.
bool settleRuleTint(QTextBlockFormat &format)
{
    const bool quoted = format.intProperty(QTextFormat::BlockQuoteLevel) > 0;
    if (isRule(format) && quoted) {
        if (!format.hasProperty(QTextFormat::BackgroundBrush))
            return false;
        format.setProperty(RuleTintProperty, format.background());
        format.clearBackground();
        return true;
    }
    if (!format.hasProperty(RuleTintProperty))
        return false;
    if (quoted && !format.hasProperty(QTextFormat::BackgroundBrush))
        format.setBackground(format.brushProperty(RuleTintProperty));
    format.clearProperty(RuleTintProperty);
    return true;
}

// Cambia solo lo que no esté ya: lo demás no tiene que entrar en el historial.
void merge(const QTextBlock &block, const QTextBlockFormat &changes)
{
    QTextBlockFormat format = block.blockFormat();
    format.merge(changes);
    if (format != block.blockFormat())
        QTextCursor(block).mergeBlockFormat(changes);
}

}  // namespace

qreal headingTopMargin(int level)
{
    switch (level) {
    case 1:
        return 16;
    case 2:
        return 14;
    case 3:
        return 12;
    case 4:
        return 10;
    case 5:
        return 9;
    default:
        return 8;  // nivel 6 (y cualquier otro)
    }
}

qreal headingBottomMargin(int level)
{
    return level <= 2 ? 6 : 4;
}

qreal paragraphBottomMargin()
{
    return 5;
}

QColor codeBackground()
{
    return {kGray, kGray, kGray, kCodeAlpha};
}

QColor quoteBackground()
{
    return {kGray, kGray, kGray, kQuoteAlpha};
}

QBrush tint(const QTextBlockFormat &format)
{
    return format.hasProperty(QTextFormat::BackgroundBrush) ? format.background()
                                                            : format.brushProperty(RuleTintProperty);
}

QColor quoteBarColor(const QColor &blockBackground, const QColor &textColor)
{
    // Admonición: su fondo es el color de acento (con alpha bajo); una barra a todo
    // color completa el aspecto de «callout». Se reconoce por no ser un gris neutro
    // (el fondo inválido = sin fondo se trata como cita normal).
    const QColor &bg = blockBackground;
    if (bg.isValid() && !(bg.red() == bg.green() && bg.green() == bg.blue()))
        return {bg.red(), bg.green(), bg.blue()};  // acento, opaco

    // Cita normal: barra neutra derivada del color del texto, semitransparente.
    QColor c = textColor;
    c.setAlpha(110);
    return c;
}

void frameTables(QTextDocument *doc, const QColor &color)
{
    const QList<QTextFrame *> frames = doc->rootFrame()->childFrames();
    for (QTextFrame *frame : frames) {
        auto *table = qobject_cast<QTextTable *>(frame);
        if (table)
            table->setFormat(framed(table->format(), color));
    }
}

QColor paperBorder()
{
    return {0xc0, 0xc0, 0xc0};
}

bool styleFormats(QTextDocument *doc, int lineSpacing, const QColor &tableBorder)
{
    // Qt busca los formatos por un resumen que aquí se queda viejo. Lo peor que pasa es que no
    // encuentre uno y apunte otro igual: siempre compara también el contenido.
    QTextFormatCollection *formats = QTextDocumentPrivate::get(doc)->formatCollection();
    bool changed = false;
    for (qsizetype i = 0; i < formats->formats.size(); ++i) {
        const QTextFormat &format = std::as_const(formats->formats).at(i);
        if (format.isBlockFormat()) {
            QTextBlockFormat block = format.toBlockFormat();
            const bool spaced = block.lineHeightType() == QTextBlockFormat::ProportionalHeight
                                && qFuzzyCompare(block.lineHeight(), qreal(lineSpacing));
            if (!settleRuleTint(block) && spaced)
                continue;
            block.setLineHeight(lineSpacing, QTextBlockFormat::ProportionalHeight);
            formats->formats[i] = block;
            changed = true;
        } else if (format.isTableFormat()) {
            const QTextTableFormat table = format.toTableFormat();
            const QTextTableFormat wanted = framed(table, tableBorder);
            if (wanted == table)
                continue;
            formats->formats[i] = wanted;
            changed = true;
        }
    }
    return changed;
}

void frameCells(QTextDocument *doc)
{
    const QList<QTextFrame *> frames = doc->rootFrame()->childFrames();
    for (QTextFrame *frame : frames) {
        auto *table = qobject_cast<QTextTable *>(frame);
        if (!table || table->format().cellSpacing() != kCellSpacing)
            continue;  // no es de las del editor
        QTextTableFormat format = table->format();
        format.setBorderCollapse(true);
        format.setCellSpacing(0);
        table->setFormat(format);
        for (int row = 0; row < table->rows(); ++row)
            for (int column = 0; column < table->columns(); ++column) {
                QTextTableCell cell = table->cellAt(row, column);
                QTextTableCellFormat bordered = cell.format().toTableCellFormat();
                bordered.setBorder(format.border());
                bordered.setBorderStyle(format.borderStyle());
                bordered.setBorderBrush(format.borderBrush());
                cell.setFormat(bordered);
            }
    }
}

void fixTableBorders(QString &html)
{
    static const QRegularExpression tableRe(
        QStringLiteral("(<table\\b[^>]*\\bstyle=\"[^\"]*)(\"[^>]*\\bcellspacing=\")-1\""));
    html.replace(tableRe, QStringLiteral("\\1 border-collapse:collapse;\\20\""));
}

void apply(QTextDocument *doc)
{
    if (!doc)
        return;

    // Presentación pura: los márgenes y fondos no los serializa toMarkdown(), así que
    // ni el round-trip ni «modificado» se ven afectados. Preservamos la marca de Qt,
    // como recolorLinks().
    const bool wasModified = doc->isModified();
    QTextCursor guard(doc);
    guard.beginEditBlock();

    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        // Las tablas se dejan intactas (los márgenes hincharían las celdas).
        if (inTable(b)) {
            // El fondo de una tabla citada va en la tabla entera.
            QTextTable *table = QTextCursor(b).currentTable();
            if (b.position() == table->firstPosition()
                && b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel) > 0
                && mdtable::background(table).style() == Qt::NoBrush)
                mdtable::setBackground(table, quoteBackground());
            continue;
        }
        if (mdtable::isTableFiller(b) && b.blockFormat().hasProperty(QTextFormat::BlockQuoteLevel))
            continue;

        const QTextBlockFormat bf = b.blockFormat();
        QTextBlockFormat changes;

        if (isCodeBlock(b)) {
            changes.setBackground(codeBackground());
            changes.setLeftMargin(kCodeSideMargin);
            changes.setRightMargin(kCodeSideMargin);
            // Relleno vertical solo en los bordes del grupo de líneas de código.
            if (!isCodeBlock(b.previous()) || mdcodeblock::startsNextFence(b))
                changes.setTopMargin(kCodePadding);
            if (!isCodeBlock(b.next()) || mdcodeblock::startsNextFence(b.next()))
                changes.setBottomMargin(kCodePadding);
            merge(b, changes);
            continue;
        }

        if (bf.intProperty(QTextFormat::BlockQuoteLevel) > 0) {
            // Solo las citas normales: las admoniciones ya llevan su propio fondo
            // (mdadmonition), no las volvemos a tintar (se sumarían).
            if (tint(bf).style() == Qt::NoBrush) {
                changes.setBackground(quoteBackground());
                merge(b, changes);
            }
            continue;
        }

        const int level = bf.headingLevel();
        if (level > 0) {
            changes.setTopMargin(headingTopMargin(level));
            changes.setBottomMargin(headingBottomMargin(level));
            merge(b, changes);
            continue;
        }

        // Párrafo de cuerpo. Los ítems de lista se dejan compactos (tienen su propio
        // ritmo); solo separamos los párrafos sueltos.
        if (!b.textList()) {
            changes.setBottomMargin(paragraphBottomMargin());
            merge(b, changes);
        }
    }

    guard.endEditBlock();
    QTextFormatCollection *formats = QTextDocumentPrivate::get(doc)->formatCollection();
    for (qsizetype i = 0; i < formats->formats.size(); ++i) {
        if (!std::as_const(formats->formats).at(i).isBlockFormat())
            continue;
        QTextBlockFormat format = std::as_const(formats->formats).at(i).toBlockFormat();
        if (settleRuleTint(format))
            formats->formats[i] = format;
    }
    doc->setModified(wasModified);
}

}  // namespace mdtypography
