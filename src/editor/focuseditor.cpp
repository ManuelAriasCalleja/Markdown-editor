/// \file
/// \brief Implementación de FocusEditor: columna de lectura centrada y handler de pegado/soltado.

#include "focuseditor.h"

#include <QTextTable>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QEvent>
#include <QMimeData>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextLayout>

#include "mathclipboard.h"
#include "typography.h"
#include "tableedit.h"

namespace {
// Barra lateral de las citas: ancho del trazo y hueco entre la barra y el texto.
constexpr int kQuoteBarWidth = 3;
constexpr int kQuoteBarGap = 8;

// Margen con los números de línea, a la izquierda del texto. Una línea del archivo es
// un bloque del documento: si no cabe y se parte, solo lleva número su primer tramo.
class LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(QTextEdit *editor) : QWidget(editor), m_editor(editor)
    {
        setObjectName(QStringLiteral("lineNumbers"));
    }

    // Ancho para el número más largo; dos cifras como poco, para que el texto no se
    // mueva al llegar a la línea 10.
    int neededWidth() const
    {
        const qsizetype digits =
            qMax(qsizetype(2), QString::number(m_editor->document()->blockCount()).size());
        const QFontMetrics fm(m_editor->font());
        return fm.horizontalAdvance(QString(digits, QLatin1Char('9'))) + 2 * padding();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        const QPalette pal = m_editor->viewport()->palette();
        const QColor text = pal.color(QPalette::Text);
        const QColor base = pal.color(QPalette::Base);
        constexpr qreal kStrength = 0.6;  // apagados, pero legibles en todos los temas
        const auto mix = [](int a, int b) { return qRound(a * kStrength + b * (1 - kStrength)); };
        const QColor muted(mix(text.red(), base.red()), mix(text.green(), base.green()),
                           mix(text.blue(), base.blue()));

        QPainter painter(this);
        painter.fillRect(event->rect(), base);
        painter.setFont(m_editor->font());
        const QFontMetrics fm(m_editor->font());
        const int right = width() - padding();
        const int current = m_editor->textCursor().blockNumber();
        const int scroll = m_editor->verticalScrollBar()->value();
        const QAbstractTextDocumentLayout *layout = m_editor->document()->documentLayout();

        // Solo lo visible: el coste no depende del tamaño del documento.
        for (QTextBlock b = m_editor->cursorForPosition(QPoint(0, event->rect().top())).block();
             b.isValid(); b = b.next()) {
            const qreal top = layout->blockBoundingRect(b).top() - scroll;
            if (top > event->rect().bottom())
                break;
            if (b.layout()->lineCount() == 0)
                continue;
            // Sobre la misma línea base que el texto, con cualquier interlineado.
            const QTextLine line = b.layout()->lineAt(0);
            const QString number = QString::number(b.blockNumber() + 1);
            painter.setPen(b.blockNumber() == current ? text : muted);
            painter.drawText(QPointF(right - fm.horizontalAdvance(number),
                                     top + line.y() + line.ascent()),
                             number);
        }
    }

    // La rueda sobre los números desplaza el texto (y con Ctrl hace zoom), como encima de él.
    void wheelEvent(QWheelEvent *event) override
    {
        QCoreApplication::sendEvent(m_editor->viewport(), event);
    }

private:
    int padding() const { return QFontMetrics(m_editor->font()).horizontalAdvance(QLatin1Char('9')); }

    QTextEdit *m_editor;
};
}  // namespace

void FocusEditor::setLineNumbersShown(bool on)
{
    if (on == m_showLineNumbers)
        return;
    m_showLineNumbers = on;
    if (on && !m_lineNumbers) {
        m_lineNumbers = new LineNumberArea(this);
        // Una cifra más (o menos) cambia el ancho del margen.
        connect(document(), &QTextDocument::blockCountChanged, this,
                [this] { updateColumnMargins(); });
    }
    updateColumnMargins();
}

void FocusEditor::paintEvent(QPaintEvent *event)
{
    QTextEdit::paintEvent(event);  // el texto primero; la barra va encima
    // Todo lo que mueve las líneas o el cursor repinta el texto: los números van detrás.
    if (m_lineNumbers && m_lineNumbers->isVisible())
        m_lineNumbers->update();

    QTextDocument *doc = document();
    if (!doc)
        return;

    const QRect band = event->rect();
    const QColor textColor = viewport()->palette().color(QPalette::Text);
    QPainter painter(viewport());

    // Arrancar en el bloque que cae al principio de la zona a repintar (no desde el
    // inicio del documento) mantiene el coste proporcional a lo visible, no al total.
    const QTextTable *lastTable = nullptr;
    for (QTextBlock b = cursorForPosition(QPoint(0, band.top())).block(); b.isValid();
         b = b.next()) {
        const QRect top = cursorRect(QTextCursor(b));
        if (top.top() > band.bottom())
            break;  // por debajo de la zona a repintar: los bloques siguientes también
        const QTextBlockFormat bf = b.blockFormat();
        if (bf.intProperty(QTextFormat::BlockQuoteLevel) <= 0)
            continue;
        if (mdtable::isTableFiller(b))
            continue;
        // Una tabla lleva una sola barra, de arriba abajo, y no una por celda.
        if (QTextTable *table = QTextCursor(b).currentTable()) {
            if (table == lastTable)
                continue;
            lastTable = table;
            const QRectF frame = doc->documentLayout()->frameBoundingRect(table);
            const int left = cursorRect(table->cellAt(0, 0).firstCursorPosition()).left()
                             - qRound(table->format().cellPadding() + table->format().border());
            const QBrush fill = mdtable::background(table);
            painter.fillRect(QRect(left - kQuoteBarGap,
                                   qRound(frame.top()) - verticalScrollBar()->value(),
                                   kQuoteBarWidth, qRound(frame.height())),
                             mdtypography::quoteBarColor(
                                 fill.style() != Qt::NoBrush ? fill.color() : QColor(), textColor));
            continue;
        }

        // Extensión vertical y borde izquierdo del texto en coordenadas de viewport:
        // cursorRect ya las da con el scroll y la columna centrada aplicados, así que
        // la barra sigue a la sangría de la cita (más a la derecha si está anidada) y
        // a la columna del modo sin distracciones sin cálculos extra.
        QTextCursor cEnd(b);
        cEnd.setPosition(b.position() + qMax(0, b.length() - 1));
        const QRect bottom = cursorRect(cEnd);

        if (bottom.bottom() < band.top())
            continue;  // por encima de la zona a repintar

        const QColor bar = mdtypography::quoteBarColor(
            bf.background().style() != Qt::NoBrush ? bf.background().color() : QColor(),
            textColor);
        painter.fillRect(QRect(top.left() - kQuoteBarGap, top.top(), kQuoteBarWidth,
                               bottom.bottom() - top.top()),
                         bar);
    }
}

void FocusEditor::setMimeInsertHandler(std::function<bool(const QMimeData *)> handler)
{
    m_mimeInsertHandler = std::move(handler);
}

void FocusEditor::setResizeHandler(std::function<void()> handler)
{
    m_resizeHandler = std::move(handler);
}

bool FocusEditor::canInsertFromMimeData(const QMimeData *source) const
{
    // Aceptar imágenes para que el pegado/soltado llegue a insertFromMimeData,
    // donde el handler las desvía a disco.
    return source->hasImage() || QTextEdit::canInsertFromMimeData(source);
}

QMimeData *FocusEditor::createMimeDataFromSelection() const
{
    QMimeData *data = QTextEdit::createMimeDataFromSelection();
    if (acceptRichText())
        mdmath::addFormulasTo(data, textCursor());
    return data;
}

void FocusEditor::insertFromMimeData(const QMimeData *source)
{
    if (acceptRichText()) {
        QTextCursor cursor = textCursor();
        if (mdmath::pasteWithFormulas(cursor, source)) {
            setTextCursor(cursor);
            ensureCursorVisible();
            return;
        }
    }
    if (m_mimeInsertHandler && m_mimeInsertHandler(source))
        return;
    QTextEdit::insertFromMimeData(source);
}

void FocusEditor::setReadingColumnWidth(int width)
{
    m_columnWidth = qMax(0, width);
    applyColumnPalette();
    updateColumnMargins();
}

void FocusEditor::applyColumnPalette()
{
    if (m_applyingPalette)
        return;

    // Con la columna, sin marco; sin ella, el aspecto normal: marco estándar.
    setFrameShape(m_columnWidth > 0 ? QFrame::NoFrame : QFrame::StyledPanel);
    setAutoFillBackground(m_columnWidth > 0);
    applyOwnPalette();
}

void FocusEditor::applyOwnPalette()
{
    m_applyingPalette = true;

    QPalette p;  // sin nada puesto, todo se hereda del tema
    if (m_columnWidth > 0) {
        // Partimos de la paleta del tema vigente (qApp) para que la columna (rol
        // Base) y el texto (rol Text) conserven SUS colores —si en su lugar
        // partiéramos de una QPalette por defecto, en el tema claro la página y el
        // texto quedarían con colores ajenos al tema y el texto se volvería
        // ilegible—. Las franjas laterales (rol Window) van en negro puro en todos
        // los temas, para que todo lo que no sea texto desaparezca.
        p = qApp->palette();
        p.setColor(QPalette::Window, Qt::black);
    }
    if (m_selectionBackground.isValid())
        p.setColor(QPalette::Highlight, m_selectionBackground);
    if (m_selectionText.isValid())
        p.setColor(QPalette::HighlightedText, m_selectionText);
    setPalette(p);

    m_applyingPalette = false;
}

void FocusEditor::setSelectionColors(const QColor &background, const QColor &text)
{
    if (background == m_selectionBackground && text == m_selectionText)
        return;
    m_selectionBackground = background;
    m_selectionText = text;
    applyOwnPalette();
}

void FocusEditor::changeEvent(QEvent *event)
{
    QTextEdit::changeEvent(event);
    // Al cambiar el tema (o la luz cálida), qApp reparte un PaletteChange. Si la
    // columna está activa, recalculamos su surround a partir del nuevo tema.
    if (event->type() == QEvent::PaletteChange && m_columnWidth > 0
        && !m_applyingPalette)
        applyColumnPalette();
    if (event->type() != QEvent::FontChange)
        return;
    // Un tabulador del código ocupa cuatro cifras, y no los 80 píxeles de Qt.
    if (acceptRichText())
        setTabStopDistance(4 * QFontMetricsF(font()).horizontalAdvance(QLatin1Char('0')));
    if (m_showLineNumbers)
        updateColumnMargins();  // el zoom cambia el ancho de las cifras
}

void FocusEditor::setColumnLeftAligned(bool on)
{
    if (m_columnLeftAligned == on)
        return;
    m_columnLeftAligned = on;
    updateColumnMargins();
}

void FocusEditor::resizeEvent(QResizeEvent *event)
{
    QTextEdit::resizeEvent(event);
    updateColumnMargins();  // los márgenes dependen del ancho actual
    if (m_resizeHandler)
        m_resizeHandler();
}

void FocusEditor::updateColumnMargins()
{
    const bool numbers = m_lineNumbers && m_showLineNumbers && m_columnWidth <= 0;
    if (m_lineNumbers)
        m_lineNumbers->setVisible(numbers);
    if (m_columnWidth <= 0) {
        const int gutter =
            numbers ? static_cast<LineNumberArea *>(m_lineNumbers)->neededWidth() : 0;
        setViewportMargins(gutter, 0, 0, 0);
        if (numbers) {
            const QRect text = viewport()->geometry();
            m_lineNumbers->setGeometry(text.left() - gutter, text.top(), gutter, text.height());
        }
        return;
    }
    // Espacio sobrante a repartir. Si la ventana es más estrecha que la columna,
    // no hay márgenes (texto al ancho).
    const int slack = qMax(0, width() - m_columnWidth);
    if (m_columnLeftAligned)
        setViewportMargins(0, 0, slack, 0);   // pegada a la izquierda
    else
        setViewportMargins(slack / 2, 0, slack / 2, 0);  // centrada
}
