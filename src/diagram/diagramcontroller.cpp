/// \file
/// \brief Implementación del controlador de previsualización de diagramas en el editor.

#include "diagramcontroller.h"

#include <QCryptographicHash>
#include <QPalette>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QUrl>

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
        if (!m_editor->document()->isRedoAvailable())
            refresh();
    });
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
    if (m_updating || !m_enabled)
        return;  // cambios provocados por nosotros, o preview apagada: no realimentar
    m_debounce->start();
}

void DiagramController::setEnabled(bool on)
{
    if (on == m_enabled)
        return;
    m_enabled = on;
    AppSettings::setDiagramPreview(on);
    if (on) {
        m_editor->document()->clearUndoRedoStacks(QTextDocument::RedoStack);  // ver onRendered
        refresh();  // vuelve a renderizar los bloques ya presentes
    } else {
        // Apagar: cancela lo pendiente y retira TODAS las previews (un conjunto de
        // regiones vacío deja huérfanas todas las que haya, y removeOrphanPreviews
        // las borra) para que los bloques queden solo como código.
        m_debounce->stop();
        m_failNotify->stop();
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
    const QList<Region> regions = scanRegions();
    removeOrphanPreviews(regions);

    QSet<QString> seen;  // dos diagramas iguales se piden una vez
    for (const Region &r : regions) {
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
        for (auto it = orphanPositions.crbegin(); it != orphanPositions.crend(); ++it) {
            QTextCursor del(doc);
            del.setPosition(*it);
            const QTextBlock block = del.block();
            del.movePosition(QTextCursor::StartOfBlock);
            if (block.next().isValid())
                del.setPosition(block.next().position(), QTextCursor::KeepAnchor);
            else {
                del.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
                if (block.position() > 0) {
                    del.setPosition(block.position() - 1);
                    del.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
                }
            }
            del.removeSelectedText();
        }
    });
}

void DiagramController::editPreviews(const std::function<void()> &change)
{
    QTextDocument *doc = m_editor->document();
    const bool wasModified = doc->isModified();
    const bool undoable = doc->isUndoAvailable();
    m_updating = true;
    QTextCursor cursor(doc);
    cursor.joinPreviousEditBlock();
    change();
    cursor.endEditBlock();
    if (!undoable)
        doc->clearUndoRedoStacks();  // recién abierto: no hay nada del usuario que deshacer
    doc->setModified(wasModified);
    m_updating = false;
}

void DiagramController::onRendered(mddiagram::Kind, const QString &source, const QImage &image)
{
    // Render OK: esta fuente ya no está en fallo. La saca del dedup (si vuelve a
    // romperse, se volverá a avisar) y cancela un aviso pendiente sobre ella.
    m_notifiedFailures.remove(sourceHash(source));
    if (m_pendingFailSource == source) {
        m_failNotify->stop();
        m_pendingFailSource.clear();
    }

    if (m_editor->document()->isRedoAvailable())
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
    if (m_notifiedFailures.contains(sourceHash(source)))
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
    m_notifiedFailures.insert(hash);
    // La herramienta vuelca en stderr trazas de decenas de líneas (mmdc, una pila de
    // Node entera): en la barra de estado solo cabe, y solo sirve, la primera.
    QString reason;
    for (const QString &line : m_pendingFailError.split(QLatin1Char('\n'))) {
        if (!line.trimmed().isEmpty()) {
            reason = line.trimmed().left(160);
            break;
        }
    }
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
        QTextCursor c(doc);
        if (hasPreview) {
            c.setPosition(after.position());
            c.movePosition(QTextCursor::StartOfBlock);
            c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            c.removeSelectedText();
        } else {
            c.setPosition(last.position());
            c.movePosition(QTextCursor::EndOfBlock);
            c.insertBlock();
        }
        QTextBlockFormat bf;
        bf.setProperty(mddiagram::PreviewBlockProperty, true);
        bf.setProperty(mddiagram::PreviewSourceProperty, hash);
        bf.setProperty(mddiagram::PreviewPlaceholderProperty, placeholder);
        bf.setAlignment(Qt::AlignHCenter);
        c.setBlockFormat(bf);

        if (placeholder) {
            // Marcador de texto atenuado (no parece contenido del documento) y
            // seleccionable, para poder copiar la orden.
            QTextCharFormat cf;
            cf.setFontItalic(true);
            cf.setForeground(m_editor->palette().placeholderText().color());
            c.insertText(text, cf);
        } else {
            const QString name = QStringLiteral("diagram://") + hash;
            doc->addResource(QTextDocument::ImageResource, QUrl(name), QVariant(image));
            QTextImageFormat img;
            img.setName(name);
            // El tamaño de presentación lo decide el handler de imágenes (ImageObject):
            // nativo · zoom, acotado a la vista. Aquí solo se referencia el recurso; el
            // ancho/alto del formato es indiferente (el handler los recalcula).
            c.insertImage(img);
        }
    });
}
