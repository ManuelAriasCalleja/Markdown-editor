#ifndef DISKWATCHER_H
#define DISKWATCHER_H

/// \file
/// \brief Vigila el archivo abierto en disco para detectar cambios externos.

#include <QByteArray>
#include <QObject>
#include <QString>

class QFileSystemWatcher;
class QTimer;

/// \brief Vigila el archivo abierto para detectar cambios hechos por otra herramienta
/// (git, otro editor…). Posee el QFileSystemWatcher, el temporizador de debounce y
/// la instantánea de bytes que distingue el propio guardado de un cambio externo.
///
/// No decide qué hacer ante el cambio (recargar, preguntar): solo lo señala. La
/// reacción —que toca los editores y puede mostrar un diálogo— vive en MainWindow.
class DiskWatcher : public QObject
{
    Q_OBJECT

public:
    explicit DiskWatcher(QObject *parent = nullptr);

    /// \brief Empieza a vigilar `path` (deja de vigilar el anterior). `bytes` es lo que se
    /// acaba de leer o escribir (DocumentIo::diskBytes), para que un guardado o una carga
    /// propios no se confundan luego con un cambio externo. path vacío = no vigilar nada.
    /// Llámalo en DocumentIo::currentFileChanged (se emite también al guardar).
    void watch(const QString &path, const QByteArray &bytes);
    /// \brief Fija la instantánea de referencia a estos bytes: tras decidir conservar los
    /// cambios locales ante un conflicto, para no volver a avisar del mismo cambio.
    void setSnapshot(const QByteArray &bytes) { m_snapshot = bytes; }
    /// \brief Suspende/reactiva la comprobación mientras hay un diálogo de conflicto
    /// abierto, para no apilar otro (su exec corre un bucle de eventos anidado). Al
    /// reactivar, procesa cualquier comprobación que llegó durante la suspensión.
    void setSuspended(bool suspended);
    /// \brief Fuerza una comprobación inmediata del disco: re-añade la vigilancia si
    /// el archivo reapareció y compara con la instantánea (emite externalChange/
    /// vanished si procede). La llama MainWindow al activar una pestaña que estuvo en
    /// segundo plano (cuyos avisos no se atendieron) y al recrear la vigilancia.
    void recheck() { checkChange(); }

    /// \brief ¿Hay ahora mismo en disco algo distinto de lo último que se cargó o guardó? Mira
    /// el archivo, sin esperar al aviso: es la última comprobación antes de sobrescribirlo. Si no
    /// se puede leer, no hay cambio del que hablar.
    bool differsFromDisk() const;

signals:
    /// \brief El archivo vigilado cambió en disco respecto a la instantánea; `diskBytes` es
    /// su contenido actual.
    void externalChange(const QByteArray &diskBytes);
    /// \brief El archivo vigilado se eliminó o movió.
    void vanished();
    /// \brief El archivo que faltaba vuelve a estar. Si trae otro contenido, sigue externalChange.
    void returned();

private:
    void onWatchedFileChanged(const QString &path);
    void checkChange();

    QString m_path;                         // archivo vigilado actualmente
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer *m_debounce = nullptr;           // agrupa los eventos de un guardado atómico
    // Un archivo borrado no se puede vigilar: mientras falta, o no se deja leer, se mira si
    // ha vuelto.
    QTimer *m_missing = nullptr;
    bool m_gone = false;                    // falta, y ya se ha avisado
    QByteArray m_snapshot;                  // últimos bytes en disco (cargados/guardados)
    bool m_suspended = false;               // hay un diálogo de conflicto abierto
    bool m_pendingCheck = false;            // llegó un cambio mientras estaba suspendido
};

#endif // DISKWATCHER_H
