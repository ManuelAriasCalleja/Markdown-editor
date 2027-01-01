/// \file
/// \brief Implementación del controlador de previsualización de diagramas en el editor.

#include "diagramcontroller.h"

#include <QCryptographicHash>
#include <QKeyEvent>
#include <QPalette>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextList>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <utility>

#include "appsettings.h"
#include "codeblock.h"
#include "diagramdoc.h"
#include "diagramrenderer.h"
#include "installcmd.h"

namespace {
QString sourceHash(const QString &source)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(source.toUtf8(), QCryptographicHash::Sha1).toHex());
}

QUrl imageUrl(const QString &hash)
{
    return QUrl(QLatin1String(mddiagram::kPreviewImageScheme) + hash);
}

constexpr qsizetype kStoredBytes = qsizetype(64) * 1024 * 1024;

QString toolDisplayName(mddiagram::Kind kind)
{
    return kind == mddiagram::Kind::Mermaid ? QStringLiteral("Mermaid (mmdc)")
                                            : QStringLiteral("PlantUML");
}

// Orden de instalación según el sistema en EJECUCIÓN y su distribución (ver
// `mdinstall`). Mermaid va por npm en las tres plataformas; PlantUML cambia.
QString installCommand(mddiagram::Kind kind)
{
    if (kind == mddiagram::Kind::Mermaid)
        return QStringLiteral("npm install -g @mermaid-js/mermaid-cli");
    return mdinstall::plantUmlCommand(mdinstall::currentPlatform());
}
}  // namespace

DiagramController::DiagramController(QTextEdit *editor, QObject *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_renderer(new DiagramRenderer(this))
    , m_debounce(new QTimer(this))
{
    m_enabled = AppSettings::diagramPreview();
    m_debounce->setSingleShot(true);
    m_debounce->setInterval(600);  // no renderizar en cada tecla
    connect(m_debounce, &QTimer::timeout, this, [this] {
        // Recién deshecho algo, tocar el documento impediría rehacerlo. Las previews las ha
        // repuesto el propio historial; se pondrán al día con la próxima edición.
        // Las que ya no tengan su imagen (ver storeImage) sí la piden: eso no es una edición.
        const QTextDocument *doc = m_editor->document();
        if (!doc->isRedoAvailable()) {
            refresh();
        } else if (m_enabled) {
            for (const Region &r : scanRegions()) {
                const QTextBlock preview = doc->findBlockByNumber(r.lastBlockNumber).next();
                if (mddiagram::isPreview(preview) && !hasImage(r)
                    && preview.blockFormat().stringProperty(mddiagram::PreviewSourceProperty)
                           == sourceHash(r.source)
                    && DiagramRenderer::isAvailable(r.kind))
                    m_renderer->render(r.kind, r.source);
            }
        }
    });
    connect(m_editor->document(), &QTextDocument::contentsChanged,
            this, &DiagramController::followHistory);
    connect(m_renderer, &DiagramRenderer::rendered, this, &DiagramController::onRendered);

    // Aviso de fallo de render. Un diagrama a medio teclear falla todo el rato
    // (sintaxis incompleta), así que NO se avisa en crudo: el fallo se «asienta» en
    // m_failNotify y solo se avisa si la fuente rota se queda quieta este tiempo.
    // (El caso «falta la herramienta» no llega aquí: refresh pone un MARCADOR inline
    // y ni siquiera llama a render() — ver refresh.)
    m_failNotify = new QTimer(this);
    m_failNotify->setSingleShot(true);
    m_failNotify->setInterval(1500);
    connect(m_failNotify, &QTimer::timeout, this, &DiagramController::notifyPendingFailure);
    connect(m_renderer, &DiagramRenderer::failed, this, &DiagramController::onFailed);
}

void DiagramController::scheduleRefresh()
{
    if (m_updating || (!m_enabled && !m_hidden))
        return;  // cambios provocados por nosotros, o preview apagada: no realimentar
    m_debounce->start();
}

void DiagramController::setEnabled(bool on, bool remember)
{
    if (on == m_enabled)
        return;
    m_enabled = on;
    if (remember)
        AppSettings::setDiagramPreview(on);
    if (on) {
        m_editor->document()->clearUndoRedoStacks(QTextDocument::RedoStack);  // ver onRendered
        setPreviewsVisible(true);
        refresh();  // vuelve a renderizar los bloques ya presentes
    } else {
        // Apagar: cancela lo pendiente y retira TODAS las previews (un conjunto de
        // regiones vacío deja huérfanas todas las que haya, y removeOrphanPreviews
        // las borra) para que los bloques queden solo como código.
        m_debounce->stop();
        m_failNotify->stop();
        m_renderer->keepOnly({});
        removeOrphanPreviews({});
    }
}

QList<DiagramController::Region> DiagramController::scanRegions() const
{
    QList<Region> regions;
    const QTextDocument *doc = m_editor->document();
    QTextBlock b = doc->begin();
    while (b.isValid()) {
        const QTextBlockFormat bf = b.blockFormat();
        if (!bf.hasProperty(QTextFormat::BlockCodeFence)) {
            b = b.next();
            continue;
        }
        // Las líneas de un mismo bloque de código (un bloque vallado = un QTextBlock por
        // línea). Dos diagramas seguidos son dos regiones.
        const QString lang = bf.stringProperty(QTextFormat::BlockCodeLanguage);
        QStringList lines;
        QTextBlock last = b;
        QTextBlock n = b;
        while (n.isValid() && mdcodeblock::sameFence(n.blockFormat(), bf)) {
            lines << n.text();
            last = n;
            n = n.next();
        }
        const mddiagram::Kind kind = mddiagram::kindForLanguage(lang);
        if (kind != mddiagram::Kind::None)
            regions.append({last.position(), last.blockNumber(), lines.join(QLatin1Char('\n')), kind});
        b = n;
    }
    return regions;
}

QString DiagramController::placeholderText(mddiagram::Kind kind) const
{
    // El símbolo de aviso fuera del tr() para no obligar a traducirlo; la orden
    // tampoco se traduce. %1 = nombre de la herramienta, %2 = orden de instalación.
    // Mermaid se instala con npm, que viene con Node.js: sin decirlo, la orden falla
    // con «npm: orden no encontrada» a quien no lo tiene.
    const QString text = kind == mddiagram::Kind::Mermaid
        ? tr("%1 no está instalado, así que este diagrama no se puede previsualizar. "
             "Instálalo con «%2» (necesita Node.js) o desactiva «Ver → Previsualizar "
             "diagramas».")
        : tr("%1 no está instalado, así que este diagrama no se puede previsualizar. "
             "Instálalo con «%2» o desactiva «Ver → Previsualizar diagramas».");
    return QStringLiteral("⚠ ") + text.arg(toolDisplayName(kind), installCommand(kind));
}

void DiagramController::refresh()
{
    if (m_updating)
        return;
    if (!m_enabled) {
        removeOrphanPreviews({});  // las que hubiera repuesto el historial
        m_hidden = false;
        return;
    }
    const QList<Region> regions = scanRegions();
    removeOrphanPreviews(regions);

    QSet<QString> sources;
    for (const Region &r : regions)
        sources.insert(r.source);
    m_renderer->keepOnly(sources);  // lo que se siga dibujando de otras ya no sirve

    QSet<QString> seen;  // dos diagramas iguales se piden una vez
    QList<Region> pending = scanRegions();
    // Antes de poner ninguna, que mueve los números de bloque.
    pending.removeIf([this](const Region &r) { return hasImage(r); });
    for (const Region &r : std::as_const(pending)) {
        if (r.source.trimmed().isEmpty() || seen.contains(r.source))
            continue;
        seen.insert(r.source);
        if (DiagramRenderer::isAvailable(r.kind)) {
            m_renderer->render(r.kind, r.source);  // async → onRendered coloca la imagen
        } else {
            // Herramienta ausente: marcador inline con la orden de la plataforma.
            setPreviews(r.source, /*placeholder=*/true, QImage(), placeholderText(r.kind));
        }
    }
}

void DiagramController::setPreviews(const QString &source, bool placeholder,
                                    const QImage &image, const QString &text)
{
    // Los números de bloque solo valen hasta la primera inserción: se vuelven a mirar aquí,
    // y se va de abajo arriba para no mover los que faltan.
    const QList<Region> regions = scanRegions();
    for (qsizetype i = regions.size() - 1; i >= 0; --i)
        if (regions.at(i).source == source)
            setPreviewBlock(regions.at(i).lastBlockNumber, sourceHash(source), placeholder,
                            image, text);
}

void DiagramController::removeOrphanPreviews(const QList<Region> &regions)
{
    QTextDocument *doc = m_editor->document();
    // Preview válida = está justo tras el último bloque de un grupo de diagrama y
    // su hash coincide con la fuente de ese grupo (imagen al día).
    QHash<int, QString> expected;  // blockNumber del último bloque → hash de fuente
    for (const Region &r : regions)
        expected.insert(r.lastBlockNumber, sourceHash(r.source));

    QList<int> orphanPositions;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (!b.blockFormat().boolProperty(mddiagram::PreviewBlockProperty))
            continue;
        const QTextBlock prev = b.previous();
        const bool valid =
            prev.isValid() && expected.contains(prev.blockNumber())
            && expected.value(prev.blockNumber())
                   == b.blockFormat().stringProperty(mddiagram::PreviewSourceProperty);
        if (!valid)
            orphanPositions.append(b.position());
    }
    if (orphanPositions.isEmpty())
        return;

    editPreviews([&] {
        for (auto it = orphanPositions.crbegin(); it != orphanPositions.crend(); ++it)
            mddiagram::removePreview(doc->findBlock(*it));
    });
}

bool DiagramController::trimSelection()
{
    QTextCursor c = m_editor->textCursor();
    const QTextDocument *doc = m_editor->document();
    const QTextBlock first = doc->findBlock(c.selectionStart());
    const QTextBlock last = doc->findBlock(c.selectionEnd());
    if (!c.hasSelection() || (!mddiagram::isPreview(first) && !mddiagram::isPreview(last)))
        return false;
    int start = c.selectionStart();
    int end = c.selectionEnd();
    if (first == last) {
        start = end;
    } else {
        if (mddiagram::isPreview(first))
            start = first.next().position();
        if (mddiagram::isPreview(last))
            end = qMax(start, last.position() - 1);
    }
    c.setPosition(start);
    c.setPosition(end, QTextCursor::KeepAnchor);
    m_editor->setTextCursor(c);
    return true;
}

int DiagramController::wholeDiagramStart() const
{
    const QTextCursor c = m_editor->textCursor();
    const QTextDocument *doc = m_editor->document();
    const QTextBlock first = doc->findBlock(c.selectionStart());
    const QTextBlock preview = doc->findBlock(c.selectionEnd());
    if (!c.hasSelection() || first == preview || !mddiagram::isPreview(preview))
        return -1;
    const int start = mddiagram::isPreview(first) ? first.next().position() : c.selectionStart();
    QTextBlock code = preview.previous();
    const QTextBlockFormat fence = code.blockFormat();
    while (mdcodeblock::sameFence(code.previous().blockFormat(), fence))
        code = code.previous();
    return start <= code.position() ? start : -1;
}

bool DiagramController::replaceWholeDiagram(const QString &text)
{
    const int start = wholeDiagramStart();
    if (start < 0)
        return false;
    QTextCursor c = m_editor->textCursor();
    const QTextDocument *doc = m_editor->document();
    const QTextBlock first = doc->findBlock(start);
    const QTextBlock preview = doc->findBlock(c.selectionEnd());
    // Qt deja el formato de la preview, o el de un código que ya no está.
    const bool whole = start == first.position();
    QTextBlockFormat format = first.blockFormat();
    if (QTextCursor(first).currentTable())
        format = QTextBlockFormat();
    else if (whole && format.hasProperty(QTextFormat::BlockCodeFence))
        format = mddiagram::paragraphAfter(first);
    c.beginEditBlock();
    c.setPosition(start);
    c.setPosition(preview.position() + preview.length() - 1, QTextCursor::KeepAnchor);
    c.removeSelectedText();
    c.setBlockFormat(format);
    if (whole) {
        c.setBlockCharFormat(QTextCharFormat());
        c.setCharFormat(QTextCharFormat());
    }
    c.insertText(text);
    c.endEditBlock();
    m_editor->setTextCursor(c);
    return true;
}

bool DiagramController::leavePreview(const QString &text)
{
    QTextCursor c = m_editor->textCursor();
    if (c.hasSelection() || !mddiagram::isPreview(c.block()))
        return false;
    // Lo que ya se ha escrito ahí, con una orden que no pasa por aquí, se sigue en su sitio.
    if (!c.atBlockStart() && !mddiagram::isPreviewContent(c.charFormat()))
        return false;
    c.beginEditBlock();
    c.movePosition(QTextCursor::EndOfBlock);
    c.insertBlock(mddiagram::paragraphAfter(c.block()), QTextCharFormat());
    c.insertText(text);
    c.endEditBlock();
    m_editor->setTextCursor(c);
    return true;
}

void DiagramController::prepareInsertion()
{
    if (replaceWholeDiagram())
        return;
    trimSelection();
    leavePreview();
}

bool DiagramController::prepareRewrite()
{
    trimSelection();
    const QTextCursor c = m_editor->textCursor();
    if (!c.hasSelection())
        return !mddiagram::isPreview(c.block());
    QTextDocument *doc = m_editor->document();
    QList<int> positions;
    for (QTextBlock b = doc->findBlock(c.selectionStart()); b.isValid() && b.position() < c.selectionEnd();
         b = b.next())
        if (mddiagram::isPreview(b))
            positions << b.position();
    for (auto it = positions.crbegin(); it != positions.crend(); ++it)
        mddiagram::removePreview(doc->findBlock(*it));
    return true;
}

bool DiagramController::handleCut()
{
    const QTextCursor before = m_editor->textCursor();
    if (wholeDiagramStart() >= 0) {
        m_editor->copy();
        return replaceWholeDiagram();
    }
    if (!trimSelection() || m_editor->textCursor().hasSelection())
        return false;
    // Solo había una preview: se copia, pero no se puede quitar.
    m_editor->setTextCursor(before);
    m_editor->copy();
    return true;
}

void DiagramController::stepHistory(bool redo)
{
    const bool inCode =
        m_editor->textCursor().blockFormat().hasProperty(QTextFormat::BlockCodeFence);
    if (redo)
        m_editor->redo();
    else
        m_editor->undo();
    // El dibujo se apunta en el mismo paso que lo último que se tecleó, y el historial deja el
    // cursor en él.
    QTextCursor c = m_editor->textCursor();
    if (inCode && mddiagram::isPreview(c.block()) && c.block().position() > 0) {
        c.setPosition(c.block().position() - 1);
        m_editor->setTextCursor(c);
    }
}

bool DiagramController::handleErase(const QKeyEvent *event)
{
    if (replaceWholeDiagram())
        return true;
    if (trimSelection())
        return !m_editor->textCursor().hasSelection();
    QTextCursor c = m_editor->textCursor();
    if (c.hasSelection())
        return false;
    const bool back = event->key() == Qt::Key_Backspace;
    const QTextBlock block = c.block();
    if (mddiagram::isPreview(block)) {
        // Solo se borra lo que se haya escrito en ella.
        if (back ? c.atBlockStart() : c.atBlockEnd())
            return true;
        QTextCursor next(c);
        if (!back)
            next.movePosition(QTextCursor::NextCharacter);
        return mddiagram::isPreviewContent(next.charFormat())
               || (event->modifiers() & Qt::ControlModifier);
    }
    // Unir un bloque con la preview lo haría parte de ella.
    if (!back)
        return c.atBlockEnd() && mddiagram::isPreview(block.next());
    if (!c.atBlockStart() || !mddiagram::isPreview(block.previous()))
        return false;
    // En una lista o con sangría, Qt no los une: la quita.
    if (!(event->modifiers() & Qt::ControlModifier) && (block.textList() || block.blockFormat().indent() > 0))
        return false;
    if (block.text().isEmpty()) {
        const QTextBlockFormat format = block.previous().blockFormat();
        c.beginEditBlock();
        c.deletePreviousChar();
        c.setBlockFormat(format);
        c.endEditBlock();
        m_editor->setTextCursor(c);
    }
    return true;
}

bool DiagramController::handleKeyPress(const QKeyEvent *event)
{
    if (event->matches(QKeySequence::Undo) || event->matches(QKeySequence::Redo)) {
        stepHistory(event->matches(QKeySequence::Redo));
        return true;
    }
    if (event->matches(QKeySequence::Cut))
        return handleCut();
    if (event->key() == Qt::Key_Backspace || event->key() == Qt::Key_Delete)
        return handleErase(event);

    const Qt::KeyboardModifiers modifiers = event->modifiers();
    const bool command = modifiers & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    const bool enter = !command && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter);
    const bool tab = !command && (event->key() == Qt::Key_Tab || event->key() == Qt::Key_Backtab);
    // Lo mismo que escribe Qt: con Ctrl+Alt, que es AltGr en Windows, también.
    const QChar first = event->text().isEmpty() ? QChar() : event->text().at(0);
    const bool typing = (first.isPrint() || first.isHighSurrogate())
                        && modifiers != Qt::ControlModifier
                        && modifiers != (Qt::ControlModifier | Qt::ShiftModifier);
    if (!enter && !tab && !typing)
        return false;
    if (replaceWholeDiagram(typing ? event->text() : QString()))
        return typing;
    trimSelection();
    const QTextCursor c = m_editor->textCursor();
    if (c.hasSelection() || !mddiagram::isPreview(c.block()))
        return false;
    if (tab)
        return true;
    if (typing)
        return leavePreview(event->text());
    // Intro, también detrás de lo escrito en ella: no puede haber otra preview.
    QTextCursor end(c);
    end.movePosition(QTextCursor::EndOfBlock);
    end.insertBlock(mddiagram::paragraphAfter(c.block()), QTextCharFormat());
    m_editor->setTextCursor(end);
    return true;
}

void DiagramController::editPreviews(const std::function<void()> &change)
{
    QTextDocument *doc = m_editor->document();
    const bool wasModified = doc->isModified();
    const bool undoable = doc->isUndoAvailable();
    m_updating = true;
    // Al final del código, que es donde se está al escribirlo, la preview se inserta justo en el
    // cursor y se lo llevaba a su bloque: lo siguiente que se tecleaba no era del diagrama.
    // Uno para cada extremo: lo de no moverse no vale para el ancla.
    QTextCursor position(doc);
    position.setPosition(m_editor->textCursor().position());
    position.setKeepPositionOnInsert(true);
    QTextCursor anchor(doc);
    anchor.setPosition(m_editor->textCursor().anchor());
    anchor.setKeepPositionOnInsert(true);
    const int begin = doc->availableUndoSteps();
    QTextCursor cursor(doc);
    cursor.joinPreviousEditBlock();
    change();
    cursor.endEditBlock();
    if (QTextCursor now = m_editor->textCursor();
        now.position() != position.position() || now.anchor() != anchor.position()) {
        const int scroll = m_editor->verticalScrollBar()->value();
        now.setPosition(anchor.position());
        now.setPosition(position.position(), QTextCursor::KeepAnchor);
        m_editor->setTextCursor(now);
        m_editor->verticalScrollBar()->setValue(scroll);
    }
    if (!undoable)
        doc->clearUndoRedoStacks();  // recién abierto: no hay nada del usuario que deshacer
    m_undoSteps = doc->availableUndoSteps();
    m_steps.removeIf([begin](const Step &step) { return step.end > begin; });
    if (undoable && m_undoSteps > begin)
        m_steps.append({begin, m_undoSteps});
    doc->setModified(wasModified);
    m_updating = false;
}

void DiagramController::followHistory()
{
    if (m_updating)
        return;
    const QTextDocument *doc = m_editor->document();
    const int steps = doc->availableUndoSteps();
    const int before = std::exchange(m_undoSteps, steps);
    const bool redo = doc->isRedoAvailable();
    if (!redo)  // si no se ha llegado al final rehaciendo, lo de detrás ya no existe
        m_steps.removeIf([steps](const Step &step) { return step.end > steps; });

    if (!m_enabled && (redo || steps < before))
        QTimer::singleShot(0, this, [this] {
            if (!m_enabled)
                setPreviewsVisible(false);
        });

    // Parado donde empieza un cambio de las previews: lo que se acaba de deshacer es solo eso, o
    // falta rehacerlo.
    if (!redo || steps == before
        || std::none_of(m_steps.cbegin(), m_steps.cend(),
                        [steps](const Step &step) { return step.begin == steps; }))
        return;
    // Después, porque ahora Qt está a mitad de lo suyo.
    QTimer::singleShot(0, this, [this, steps, undo = steps < before] {
        if (m_editor->document()->availableUndoSteps() != steps)
            return;
        if (undo)
            m_editor->undo();
        else
            m_editor->redo();
    });
}

void DiagramController::setPreviewsVisible(bool visible)
{
    QTextDocument *doc = m_editor->document();
    m_updating = true;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        if (!mddiagram::isPreview(b) || b.isVisible() == visible)
            continue;
        b.setVisible(visible);
        doc->markContentsDirty(b.position(), b.length());
    }
    m_updating = false;
    m_hidden = !visible;
}

bool DiagramController::hasImage(const Region &region) const
{
    const QTextDocument *doc = m_editor->document();
    const QTextBlock preview = doc->findBlockByNumber(region.lastBlockNumber).next();
    if (!mddiagram::isPreview(preview)
        || preview.blockFormat().boolProperty(mddiagram::PreviewPlaceholderProperty))
        return false;
    const QString hash = sourceHash(region.source);
    return preview.blockFormat().stringProperty(mddiagram::PreviewSourceProperty) == hash
           && !doc->resource(QTextDocument::ImageResource, imageUrl(hash)).isNull();
}

void DiagramController::storeImage(const QString &hash, const QImage &image)
{
    QTextDocument *doc = m_editor->document();
    doc->addResource(QTextDocument::ImageResource, imageUrl(hash), QVariant(image));
    m_stored.removeIf([&hash](const Stored &stored) { return stored.hash == hash; });
    m_stored.append({hash, image.sizeInBytes()});

    // Cada pausa al escribir un diagrama deja aquí una imagen. Las que ya no se ven solo hacen
    // falta para deshacer, y se pueden volver a dibujar.
    qsizetype total = 0;
    for (const Stored &stored : std::as_const(m_stored))
        total += stored.bytes;
    if (total <= kStoredBytes)
        return;
    QSet<QString> shown{hash};
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next())
        if (mddiagram::isPreview(b))
            shown.insert(b.blockFormat().stringProperty(mddiagram::PreviewSourceProperty));
    m_stored.removeIf([&](const Stored &stored) {
        if (total <= kStoredBytes || shown.contains(stored.hash))
            return false;
        total -= stored.bytes;
        doc->addResource(QTextDocument::ImageResource, imageUrl(stored.hash), QVariant());
        return true;
    });
}

void DiagramController::onRendered(mddiagram::Kind, const QString &source, const QImage &image)
{
    if (!m_enabled)
        return;  // se apagó mientras se dibujaba
    // Render OK: esta fuente ya no está en fallo. La saca del dedup (si vuelve a
    // romperse, se volverá a avisar) y cancela un aviso pendiente sobre ella.
    m_notifiedFailures.remove(sourceHash(source));
    if (m_pendingFailSource == source) {
        m_failNotify->stop();
        m_pendingFailSource.clear();
    }

    // Una que ha repuesto el historial y ya no tenía su imagen.
    const QString hash = sourceHash(source);
    QTextDocument *doc = m_editor->document();
    if (doc->resource(QTextDocument::ImageResource, imageUrl(hash)).isNull()) {
        for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
            if (!mddiagram::isPreview(b)
                || b.blockFormat().boolProperty(mddiagram::PreviewPlaceholderProperty)
                || b.blockFormat().stringProperty(mddiagram::PreviewSourceProperty) != hash)
                continue;
            storeImage(hash, image);
            m_updating = true;
            doc->markContentsDirty(b.position(), b.length());
            m_updating = false;
        }
    }

    if (doc->isRedoAvailable())
        return;  // como en el temporizador; la imagen queda en la caché para la próxima
    // Bajo cada diagrama con esa fuente (el documento pudo cambiar desde que se pidió).
    setPreviews(source, /*placeholder=*/false, image, QString());
}

void DiagramController::onFailed(mddiagram::Kind kind, const QString &source,
                                 const QString &error)
{
    // No avisar de inmediato (ver la cabecera): un diagrama a medio teclear falla en
    // cada pausa. Guarda el fallo y (re)arranca el temporizador de «asentamiento»;
    // si esta misma fuente ya se avisó, no insiste.
    if (!m_enabled || m_notifiedFailures.contains(sourceHash(source)))
        return;
    m_pendingFailKind = kind;
    m_pendingFailSource = source;
    m_pendingFailError = error;
    m_failNotify->start();
}

void DiagramController::notifyPendingFailure()
{
    // La fuente rota lleva quieta el intervalo de m_failNotify: avisa una vez.
    if (m_pendingFailSource.isEmpty())
        return;
    const QString hash = sourceHash(m_pendingFailSource);
    if (m_notifiedFailures.contains(hash))
        return;
    // Entre tanto se ha podido corregir, y entonces ya no hay nada de lo que avisar.
    const QList<Region> regions = scanRegions();
    if (std::none_of(regions.cbegin(), regions.cend(),
                     [this](const Region &r) { return r.source == m_pendingFailSource; }))
        return;
    m_notifiedFailures.insert(hash);
    // La herramienta vuelca en stderr trazas de decenas de líneas (mmdc, una pila de
    // Node entera): en la barra de estado solo cabe, y solo sirve, una.
    const mddiagram::Failure failure = mddiagram::failureIn(m_pendingFailKind, m_pendingFailError);
    QString reason = failure.reason.left(160);
    if (failure.line > 0 && !reason.isEmpty())
        // Cuenta desde 0, y la 0 es `@startuml`, que se le añade a quien no la escribe.
        reason = tr("línea %1: %2")
                     .arg(failure.line + (m_pendingFailSource.contains(QLatin1String("@start"))))
                     .arg(reason);
    const QString text = reason.isEmpty()
        ? tr("No se pudo previsualizar el diagrama %1: revisa su sintaxis.")
              .arg(toolDisplayName(m_pendingFailKind))
        : tr("No se pudo previsualizar el diagrama %1: revisa su sintaxis (%2).")
              .arg(toolDisplayName(m_pendingFailKind), reason);
    emit statusMessage(text, 8000);
}

void DiagramController::setPreviewBlock(int lastBlockNumber, const QString &hash,
                                        bool placeholder, const QImage &image,
                                        const QString &text)
{
    QTextDocument *doc = m_editor->document();
    const QTextBlock last = doc->findBlockByNumber(lastBlockNumber);
    if (!last.isValid())
        return;
    const QTextBlock after = last.next();
    const bool hasPreview =
        after.isValid() && after.blockFormat().boolProperty(mddiagram::PreviewBlockProperty);
    // Ya al día si coincide el hash Y el tipo (imagen vs marcador): así, cuando
    // aparece la herramienta, la imagen reemplaza al marcador aunque el hash sea
    // el mismo.
    if (hasPreview
        && after.blockFormat().stringProperty(mddiagram::PreviewSourceProperty) == hash
        && after.blockFormat().boolProperty(mddiagram::PreviewPlaceholderProperty) == placeholder)
        return;

    editPreviews([&] {
        if (hasPreview)
            mddiagram::removePreview(after);
        QTextCursor c(doc->findBlockByNumber(lastBlockNumber));
        c.movePosition(QTextCursor::EndOfBlock);
        c.insertBlock();
        QTextBlockFormat bf;
        bf.setProperty(mddiagram::PreviewBlockProperty, true);
        bf.setProperty(mddiagram::PreviewSourceProperty, hash);
        bf.setProperty(mddiagram::PreviewPlaceholderProperty, placeholder);
        if (placeholder)
            bf.setProperty(mddiagram::PreviewTextProperty, text);
        bf.setAlignment(Qt::AlignHCenter);
        c.setBlockFormat(bf);

        if (placeholder) {
            // Marcador de texto atenuado (no parece contenido del documento) y
            // seleccionable, para poder copiar la orden.
            QTextCharFormat cf;
            cf.setProperty(mddiagram::PreviewCharProperty, true);
            cf.setFontItalic(true);
            cf.setForeground(m_editor->palette().placeholderText().color());
            c.insertText(text, cf);
        } else {
            storeImage(hash, image);
            QTextImageFormat img;
            img.setName(imageUrl(hash).toString());
            // El tamaño de presentación lo decide el handler de imágenes (ImageObject):
            // nativo · zoom, acotado a la vista. Aquí solo se referencia el recurso; el
            // ancho/alto del formato es indiferente (el handler los recalcula).
            c.insertImage(img);
        }
    });
}
