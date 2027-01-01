#ifndef DIAGRAMCONTROLLER_H
#define DIAGRAMCONTROLLER_H

#include <QImage>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>

#include <functional>

#include "diagram.h"

/// \file
/// \brief Controlador que orquesta la previsualización de diagramas en el editor WYSIWYG.

class DiagramRenderer;
class QKeyEvent;
class QTextEdit;
class QTimer;

/// Orquesta la previsualización de diagramas en el editor WYSIWYG (opción
/// «imagen bajo el bloque»): detecta los bloques de código `mermaid`/`plantuml`, los manda a
/// renderizar (async, DiagramRenderer) y coloca la imagen resultante en un bloque
/// de presentación justo debajo. Esos bloques se marcan (mddiagram::Preview*) y
/// `documentMarkdown` los quita al serializar, así que el round-trip no los ve.
///
/// Las actualizaciones van con debounce (no en cada tecla) y preservan el estado
/// «modificado»; un flag evita que los propios cambios de preview se realimenten.
class DiagramController : public QObject
{
    Q_OBJECT

    friend class TestDiagram;

public:
    DiagramController(QTextEdit *editor, QObject *parent = nullptr);

    /// Activa/desactiva la previsualización de diagramas. Persiste el ajuste
    /// (global) en AppSettings. Al desactivarla, retira las previews ya colocadas y
    /// deja los bloques como código; al activarla, vuelve a renderizarlos.
    /// Con `remember` a false solo vale para esta pestaña: el ajuste guardado no cambia.
    void setEnabled(bool on, bool remember = true);
    bool isEnabled() const { return m_enabled; }

    /// Las teclas junto a una preview o dentro de ella: su bloque no se guarda, así que en él no se
    /// puede escribir. \return true si la tecla ya está atendida.
    bool handleKeyPress(const QKeyEvent *event);

    /// Antes de insertar algo que no llega por el teclado (un método de entrada, pegar, soltar): si
    /// el cursor está en una preview, lo lleva a un párrafo detrás.
    void prepareInsertion();

    /// Antes de reescribir la selección: deja fuera las previews. \return false si no queda nada
    /// que reescribir, porque el cursor está en una. Quien la llame abre antes el paso de deshacer en
    /// el que va a reescribir, para que al deshacerlo vuelvan las previews.
    bool prepareRewrite();

    /// Cortar. \return true si ya está hecho, porque solo había una preview.
    bool handleCut();

    /// Deshacer o rehacer, sin que el cursor pase del código de un diagrama a su preview.
    void stepHistory(bool redo);

public slots:
    /// Programa un refresco (debounce): re-escanea y actualiza las previews.
    void scheduleRefresh();
    /// Re-escanea ya: pide renders de los diagramas y limpia previews huérfanas.
    void refresh();

signals:
    /// \brief Mensaje para la barra de estado de la ventana (texto, ms). Lo emite,
    /// p. ej., un fallo de render de diagrama; EditorStack lo relaya a MainWindow.
    void statusMessage(const QString &text, int timeout);

private:
    struct Region {
        int lastBlockPos;     // posición del último bloque de código del grupo
        int lastBlockNumber;  // su número de bloque
        QString source;       // fuente del diagrama (líneas unidas con \n)
        mddiagram::Kind kind;
    };
    QList<Region> scanRegions() const;
    // Saca de la selección las previews de sus extremos. true si las había.
    bool trimSelection();
    // Si la selección acaba en una preview y lleva su código entero, dónde empieza; si no, -1.
    int wholeDiagramStart() const;
    // Cambia esa selección por `text`, con la preview: sin el código no tiene sentido. true si lo
    // ha hecho.
    bool replaceWholeDiagram(const QString &text = QString());
    // Del cursor en una preview a un párrafo nuevo detrás, con `text`.
    bool leavePreview(const QString &text = QString());
    bool handleErase(const QKeyEvent *event);
    void onRendered(mddiagram::Kind kind, const QString &source, const QImage &image);
    /// Render fallido. NO avisa de inmediato: un diagrama a medio teclear falla todo
    /// el rato (sintaxis incompleta), y avisar en cada pausa sería molesto. Guarda el
    /// fallo y arranca/reinicia `m_failNotify`; solo si la fuente rota se queda quieta
    /// (sin más fallos) ~1,5 s salta el aviso, una sola vez por fuente (dedup con
    /// m_notifiedFailures, que se rearma al renderizar bien la misma fuente).
    void onFailed(mddiagram::Kind kind, const QString &source, const QString &error);
    void notifyPendingFailure();  // lo dispara m_failNotify cuando el fallo se asienta
    void removeOrphanPreviews(const QList<Region> &regions);
    // Hace un cambio en las previews sin que cuente como una edición del usuario: se apunta en
    // el mismo paso del historial que lo último que hizo, así que Ctrl+Z deshace eso.
    void editPreviews(const std::function<void()> &change);
    // Pone la misma preview bajo todos los diagramas con esa fuente.
    void setPreviews(const QString &source, bool placeholder, const QImage &image,
                     const QString &text);
    // Coloca/actualiza el bloque de preview bajo el grupo (imagen o marcador de
    // texto). No hace nada si ya está al día (mismo hash y mismo tipo).
    // ¿Lleva ya el diagrama su imagen, y sigue guardada?
    bool hasImage(const Region &region) const;
    // Guarda en el documento la imagen de una preview, y suelta las más antiguas que no se ven.
    void storeImage(const QString &hash, const QImage &image);
    // El documento ha cambiado sin ser por una preview: a lo mejor es que se ha deshecho algo.
    void followHistory();
    // Oculta sin tocar el historial las previews que este haya repuesto estando apagadas.
    void setPreviewsVisible(bool visible);
    void setPreviewBlock(int lastBlockNumber, const QString &hash, bool placeholder,
                         const QImage &image, const QString &text);
    // Texto del marcador «herramienta no instalada» con la orden de la plataforma.
    QString placeholderText(mddiagram::Kind kind) const;

    QTextEdit *m_editor = nullptr;
    DiagramRenderer *m_renderer = nullptr;
    QTimer *m_debounce = nullptr;
    bool m_updating = false;  // cambios propios: no re-disparar refresh
    bool m_enabled = true;    // previsualización activada (ajuste global de AppSettings)

    // Los cambios de las previews en el historial (dónde empieza y dónde acaba cada uno). Qt no
    // siempre puede unirlos a lo último que se escribió: una letra suelta no lo admite. Entonces
    // son un paso aparte, y al llegar a él se sigue hasta el siguiente.
    struct Step {
        int begin;
        int end;
    };
    QList<Step> m_steps;
    int m_undoSteps = 0;    // los que había tras el último cambio
    bool m_hidden = false;  // hay previews ocultas (ver setPreviewsVisible)

    struct Stored {
        QString hash;
        qsizetype bytes;
    };
    QList<Stored> m_stored;  // las imágenes guardadas en el documento, de la más antigua a la última

    // Aviso de fallo de render «asentado» (ver onFailed).
    QTimer *m_failNotify = nullptr;
    mddiagram::Kind m_pendingFailKind {};
    QString m_pendingFailSource;
    QString m_pendingFailError;
    QSet<QString> m_notifiedFailures;  // hashes ya avisados (dedup; se rearma al renderizar bien)
};

#endif // DIAGRAMCONTROLLER_H
