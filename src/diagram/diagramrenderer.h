#ifndef DIAGRAMRENDERER_H
#define DIAGRAMRENDERER_H

#include <QCache>
#include <QImage>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

#include "diagram.h"

class QProcess;
class QTimer;

/// \file
/// \brief Render asíncrono de diagramas Mermaid/PlantUML ejecutando la herramienta externa.

/// Renderiza diagramas Mermaid/PlantUML ejecutando la herramienta externa
/// correspondiente (degradación elegante: si no está instalada, no rompe nada,
/// solo no hay imagen). El render es ASÍNCRONO (QProcess) porque arrancar Java /
/// Node tarda; los resultados se cachean por (motor, fuente) para no re-renderizar
/// lo que no cambia.
///
/// Dependencia OPCIONAL en tiempo de ejecución (como el corrector con Hunspell):
///   - PlantUML: ejecutable `plantuml` (necesita Java).
///   - Mermaid:  ejecutable `mmdc` (mermaid-cli, necesita Node).
/// El núcleo no enlaza nada de terceros; solo lanza procesos si existen.
///
/// El documento puede ser de cualquiera: ninguna de las dos sale a la red ni abre otros archivos.
class DiagramRenderer : public QObject
{
    Q_OBJECT

public:
    explicit DiagramRenderer(QObject *parent = nullptr);
    ~DiagramRenderer() override;

    /// ¿Hay herramienta instalada para este motor? (cacheado tras la 1ª consulta).
    static bool isAvailable(mddiagram::Kind kind);
    /// Ruta del ejecutable de la herramienta, o vacío si no está.
    static QString toolPath(mddiagram::Kind kind);

    /// Lanza (async) el render de `source` con el motor `kind`. Si ya está en
    /// caché, emite `rendered` de inmediato; si ya hay una petición igual en
    /// vuelo, no duplica el proceso. Sin herramienta, emite `failed`. Se dibujan pocos a la
    /// vez (cada uno es un Java, o un Node con su Chrome); los demás esperan su turno.
    void render(mddiagram::Kind kind, const QString &source);

    /// Olvida las peticiones, en espera o en curso, cuya fuente no está entre `sources`.
    void keepOnly(const QSet<QString> &sources);

    /// Lo que se espera a la herramienta antes de darla por colgada (un minuto).
    void setTimeout(int ms) { m_timeout = ms; }

signals:
    /// Emitida con la imagen lista cuando el render termina con éxito (o desde caché).
    void rendered(mddiagram::Kind kind, const QString &source, const QImage &image);
    /// Emitida si el render falla (herramienta ausente, error de sintaxis o de proceso).
    void failed(mddiagram::Kind kind, const QString &source, const QString &error);

private:
    struct Job {
        mddiagram::Kind kind;
        QString key;
        QString source;
    };
    struct Running {
        QProcess *process;
        QTimer *timeout;
        QString source;
        QString key;
    };
    static QString citesOthers();
    void startNext();
    // Deja de atender un proceso y lo hace terminar.
    void stop(const Running &running);
    // Ejecuta la herramienta con `input` por la entrada estándar y le da a `done` el proceso
    // terminado. Si no llega a acabar, la petición falla.
    void run(mddiagram::Kind kind, const QString &key, const QString &source,
             const QStringList &arguments, const QByteArray &input,
             const std::function<void(QProcess *)> &done);
    // Acaba una petición: guarda y anuncia la imagen o, si no la hay, el error.
    void settle(mddiagram::Kind kind, const QString &key, const QString &source,
                const QImage &image, const QString &error);
    void startPlantUml(const QString &key, const QString &source);
    // Dibuja `text`, que es `source` o lo que queda de ella tras expandir sus macros.
    void drawPlantUml(const QString &key, const QString &source, const QString &text);
    void expandPlantUml(const QString &key, const QString &source);
    void startMermaid(const QString &key, const QString &source);

    QCache<QString, QImage> m_cache;  // clave: hash de (kind, source); coste en KiB
    QList<Job> m_queue;
    QList<Running> m_running;
    int m_timeout = 60000;
    std::optional<bool> m_plantUmlHasSandbox;  // sin valor: aún no se le ha preguntado
    QSet<QString> m_inFlight;        // peticiones en curso (evita duplicar procesos)
};

#endif // DIAGRAMRENDERER_H
