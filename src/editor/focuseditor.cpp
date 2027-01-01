/// \file
/// \brief Implementación de FocusEditor: columna de lectura centrada y handler de pegado/soltado.

#include "focuseditor.h"

#include <QTextTable>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QDropEvent>
#include <QEvent>
#include <QInputMethodEvent>
#include <QMimeData>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextLayout>
#include <QTextList>
#include <QtMath>


#include "docclipboard.h"
#include "headingedit.h"
#include "htmlpage.h"
#include <algorithm>
#include "localresource.h"
#include "mathblocks.h"
#include "quotes.h"
#include "richpaste.h"
#include "typography.h"
#include "tableedit.h"

namespace {
// Barra lateral de las citas: ancho del trazo y hueco entre la barra y el texto.
constexpr int kQuoteBarWidth = 3;
constexpr int kQuoteBarGap = 8;

// Lo que mueve a la derecha el texto de un bloque una lista que está dentro de su cita, en niveles. La
// barra no se mueve con él: caería sobre la viñeta. Una cita puede estar a su vez en un elemento, así
// que se mira hacia atrás, hasta lo que tenga menos sangría de la misma cita.
int listIndentInQuote(const QTextBlock &block)
{
    const auto depthOf = [](const QTextBlock &b) {
        return b.textList() ? qMax(0, b.textList()->format().indent() - 1) : b.blockFormat().indent();
    };
    const auto levelOf = [](const QTextBlock &b) {
        return b.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
    };
    const int level = levelOf(block);
    int outside = depthOf(block);
    for (QTextBlock b = block; outside > 0 && b.previous().isValid(); b = b.previous()) {
        const int split = mdquote::splitLevel(b.previous().blockFormat(), b.blockFormat());
        if (levelOf(b.previous()) < level || (split >= 0 && split < level))
            break;
        outside = qMin(outside, depthOf(b.previous()));
    }
    const int own = block.blockFormat().indent()
                    + (block.textList() ? block.textList()->format().indent() : 0);
    return own - outside;
}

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
        // la barra sigue a la sangría de la cita (más a la derecha si está anidada, sin la de
        // las listas que tenga dentro) y
        // a la columna del modo sin distracciones sin cálculos extra.
        QTextCursor cEnd(b);
        cEnd.setPosition(b.position() + qMax(0, b.length() - 1));
        const QRect bottom = cursorRect(cEnd);

        if (bottom.bottom() < band.top())
            continue;  // por encima de la zona a repintar

        const QBrush fill = mdtypography::tint(bf);
        const QColor bar = mdtypography::quoteBarColor(
            fill.style() != Qt::NoBrush ? fill.color() : QColor(), textColor);
        const int left = top.left() - qRound(listIndentInQuote(b) * doc->indentWidth());
        painter.fillRect(QRect(left - kQuoteBarGap, top.top(), kQuoteBarWidth,
                               bottom.bottom() - top.top()),
                         bar);
    }
}

FocusEditor::FocusEditor(QWidget *parent)
    : QTextEdit(parent)
{
    // Cualquier otro cambio, aunque sea solo de formato, es ya del usuario. Y borrar lo escrito en un
    // solo párrafo no es vaciar el documento: su formato puede ser el que se acaba de elegir.
    connect(document(), &QTextDocument::contentsChange, this, [this](int from, int removed, int added) {
        m_justCut = !m_justCut && m_cut.valid && removed - added == m_cut.length
                    && (!m_cut.cells.isEmpty()
                        || (from <= m_cut.start && from + removed >= m_cut.start + m_cut.length));
        if (!m_justCut)
            m_cut = {};
        m_emptied = m_blockCount > 1 && removed - added > 1 && document()->isEmpty();
        m_blockCount = document()->blockCount();
    });
}

bool FocusEditor::justEmptied() const
{
    return m_emptied && document()->isUndoAvailable();  // cargar un archivo no se puede deshacer
}

void FocusEditor::setMimeInsertHandler(std::function<bool(const QMimeData *)> handler)
{
    m_mimeInsertHandler = std::move(handler);
}

void FocusEditor::setBeforeInsertHandler(std::function<void()> handler)
{
    m_beforeInsertHandler = std::move(handler);
}

void FocusEditor::setResizeHandler(std::function<void()> handler)
{
    m_resizeHandler = std::move(handler);
}

void FocusEditor::setRoomBelow(bool on)
{
    if (on == m_roomBelow)
        return;
    m_roomBelow = on;
    QScrollBar *bar = verticalScrollBar();
    if (!on) {
        disconnect(bar, &QScrollBar::rangeChanged, this, nullptr);
        disconnect(document()->documentLayout(), nullptr, this, nullptr);
        bar->setMaximum(m_textScrollMax);
        return;
    }
    m_textScrollMax = bar->maximum();
    // Qt avisa antes de recortar la posición al recorrido nuevo: si se alarga aquí, no se mueve.
    connect(bar, &QScrollBar::rangeChanged, this, [this](int, int maximum) {
        if (m_extendingRange)
            return;
        m_textScrollMax = maximum;
        extendScrollRange();
    });
    // Mientras el texto cabe entero, al crecer no cambia el recorrido.
    connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this,
            [this] { extendScrollRange(); });
    extendScrollRange();
}

void FocusEditor::extendScrollRange()
{
    if (!m_roomBelow)
        return;
    const int half = viewport()->height() / 2;
    m_extendingRange = true;
    verticalScrollBar()->setMaximum(
        m_textScrollMax > 0 ? m_textScrollMax + half
                            : qMax(0, qCeil(document()->size().height()) - half));
    m_extendingRange = false;
}

QVariant FocusEditor::loadResource(int type, const QUrl &name)
{
    return mdresource::load(type, name, document()->baseUrl());
}

void FocusEditor::dropEvent(QDropEvent *event)
{
    // En la vista dividida, el panel sin foco se rehace a partir del otro. El foco va antes: al
    // recibirlo, este editor se pone al día.
    setFocus(Qt::OtherFocusReason);
    QTextEdit::dropEvent(event);
    // De un panel al otro se copia: para moverlo, Qt lo borraría después del de origen, que ya se
    // habría rehecho con lo soltado.
    const auto *from = qobject_cast<const QWidget *>(event->source());
    if (from && from != viewport() && from != this && from->window() == window()
        && event->isAccepted()) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    }
}

bool FocusEditor::canInsertFromMimeData(const QMimeData *source) const
{
    // Aceptar imágenes para que el pegado/soltado llegue a insertFromMimeData,
    // donde el handler las desvía a disco.
    return source->hasImage() || QTextEdit::canInsertFromMimeData(source);
}

QMimeData *FocusEditor::createMimeDataFromSelection() const
{
    // Una fórmula se copia, se corta y se arrastra entera. Se amplía la selección, y no solo lo
    // copiado: es lo que Qt borra después.
    if (acceptRichText() && textCursor().hasSelection()) {
        const QTextCursor cursor = textCursor();
        const QTextCursor whole = mdmath::wholeFormulas(cursor);
        if (whole.selectionStart() != cursor.selectionStart()
            || whole.selectionEnd() != cursor.selectionEnd())
            const_cast<FocusEditor *>(this)->setTextCursor(whole);
    }
    QMimeData *data = QTextEdit::createMimeDataFromSelection();
    if (acceptRichText()) {
        mdclip::addTo(data, textCursor());
        m_cut = mdclip::cutOf(textCursor());
        m_justCut = false;
        m_copied = mdclip::contentOf(data);
    }
    const QList<QTextFrame *> frames = document()->rootFrame()->childFrames();
    if (data && std::any_of(frames.cbegin(), frames.cend(), [this](const QTextFrame *frame) {
            return frame->firstPosition() <= textCursor().selectionEnd()
                   && frame->lastPosition() >= textCursor().selectionStart();
        })) {
        QString html = data->html();
        mdtypography::fixTableBorders(html);
        data->setHtml(html);
    }
    return data;
}

void FocusEditor::insertFromMimeData(const QMimeData *source)
{
    if (m_beforeInsertHandler)
        m_beforeInsertHandler();
    mdclip::Piece beside;
    if (acceptRichText()) {
        // Lo soltado no pasa por el teclado ni mueve antes el cursor: caería dentro de una
        // fórmula, o con el formato de la de al lado.
        QTextCursor cursor = mdmath::wholeFormulas(textCursor());
        if (!cursor.hasSelection())
            cursor.setCharFormat(mdmath::plainFormat(cursor.charFormat()));
        setTextCursor(cursor);
        const bool isText = source->hasText() || (source->hasHtml() && !source->hasImage());
        const auto isLeftover = [&] {
            const mdclip::Piece piece = justEmptied() ? mdclip::read(source) : mdclip::Piece();
            return piece.copied && mdrichpaste::hasBlocks(*piece.doc) && piece.doc->blockCount() > 1;
        };
        if (m_justCut && !cursor.hasSelection()
            && mdclip::isWhereCut(cursor, m_cut) && mdclip::contentOf(source) == m_copied
            && (!m_copied.second.isEmpty() || m_copied.first.trimmed().isEmpty())) {
            const mdclip::Cut cut = m_cut;  // pegar lo borra
            mdclip::restore(cursor, cut);
            showCursor(cursor);
            return;
        }
        beside = isText ? mdclip::besideHtml(cursor, source) : mdclip::Piece();
        if (mdclip::isLiteral(cursor) && isText && !beside.doc && !isLeftover()) {
            mdclip::insertLiteral(
                cursor, source->hasText()
                            ? source->text()
                            : QTextDocumentFragment::fromHtml(mdhtmlpage::prepared(source->html()))
                                  .toPlainText()
                                  .remove(QChar::ObjectReplacementCharacter));
            showCursor(cursor);
            return;
        }
    }
    if (m_mimeInsertHandler && m_mimeInsertHandler(source))
        return;
    if (beside.doc) {
        QTextCursor cursor = textCursor();
        mdclip::insert(cursor, beside, justEmptied());
        showCursor(cursor);
        return;
    }
    if (acceptRichText() && !mdrichpaste::prefersPlainText(source)) {
        if (const mdclip::Piece piece = mdclip::read(source); piece.doc) {
            QTextCursor cursor = textCursor();
            if (cursor.currentTable() && mdrichpaste::hasBlocks(*piece.doc))
                mdrichpaste::insertInline(cursor, *piece.doc);
            else
                mdclip::insert(cursor, piece, justEmptied());
            showCursor(cursor);
            return;
        }
    }
    if (!acceptRichText() || !source->hasText()) {
        QTextEdit::insertFromMimeData(source);
        ensureCursorVisible();
        return;
    }
    // Un texto no va por Qt: le quitaba el formato al primer bloque del documento (un título), le ponía
    // al texto el de la imagen de al lado y sacaba sus líneas de la lista o la cita.
    const QString text = source->text();
    QTextCursor cursor = textCursor();
    cursor.beginEditBlock();  // quitar la selección y pegar es un solo paso de deshacer
    // Un documento de un solo bloque sigue siendo el título, el elemento o la cita que era.
    const QTextBlockFormat block = cursor.blockFormat();
    const bool several = document()->blockCount() > 1
                         || (block.headingLevel() == 0 && !cursor.currentList()
                             && !block.hasProperty(QTextFormat::BlockQuoteLevel));
    const bool all = several && cursor.hasSelection() && cursor.selectionStart() == 0
                     && cursor.selectionEnd() == document()->characterCount() - 1;
    if (all || justEmptied()) {
        // De lo que había solo queda el formato del último párrafo, que no es de lo pegado.
        cursor.removeSelectedText();
        cursor.setBlockFormat(QTextBlockFormat());
        cursor.setBlockCharFormat(QTextCharFormat());
        cursor.insertText(text, QTextCharFormat());
    } else if (text == QLatin1String("\n") && !cursor.hasSelection() && mdheading::splitBlock(cursor)) {
        // Un salto de línea en un título es lo mismo que Intro.
    } else if (mdclip::needsBlocks(cursor, text)) {
        mdclip::insert(cursor, mdclip::fromText(text));
    } else {
        // Unos espacios copiados no llevan Markdown, pero sí su propio formato: detrás de un
        // superíndice o de un enlace no son parte de él.
        if (source->hasHtml() && text.trimmed().isEmpty()) {
            mdheading::removeSelection(cursor);
            QTextDocument blank;
            blank.setHtml(mdhtmlpage::prepared(source->html()));
            const auto first = blank.begin().begin();
            cursor.setCharFormat(first.atEnd() ? QTextCharFormat() : first.fragment().charFormat());
        }
        mdclip::insertText(cursor, text);
    }
    cursor.endEditBlock();
    showCursor(cursor);
}

void FocusEditor::removeAcrossHeadings()
{
    QTextCursor cursor = textCursor();
    if (!acceptRichText() || !mdheading::joinsLevels(cursor))
        return;
    mdheading::removeSelection(cursor);
    setTextCursor(cursor);
}

void FocusEditor::showCursor(const QTextCursor &cursor)
{
    setTextCursor(cursor);
    ensureCursorVisible();
}

void FocusEditor::removeSelectedFormulas()
{
    QTextCursor cursor = textCursor();
    cursor.removeSelectedText();
    cursor.setCharFormat(QTextCharFormat());
    setTextCursor(cursor);
}

void FocusEditor::inputMethodEvent(QInputMethodEvent *event)
{
    const QTextCursor cursor = textCursor();
    if (!acceptRichText() || isReadOnly()
        || (event->commitString().isEmpty() && event->preeditString().isEmpty())) {
        QTextEdit::inputMethodEvent(event);
        return;
    }
    // Como con las teclas: sobre una selección se lleva las fórmulas enteras, y dentro de una escribe
    // detrás de ella.
    const QTextCursor whole = mdmath::wholeFormulas(cursor);
    if (whole.anchor() != cursor.anchor() || whole.position() != cursor.position())
        setTextCursor(whole);
    QTextCursor step = whole;
    step.beginEditBlock();
    removeAcrossHeadings();
    if (textCursor().hasSelection() && mdmath::touchesFormula(textCursor()))
        removeSelectedFormulas();
    QTextEdit::inputMethodEvent(event);
    step.endEditBlock();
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
    if (m_resizeHandler)
        m_resizeHandler();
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
    extendScrollRange();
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
