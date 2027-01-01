/// \file
/// \brief Implementación de DiskWatcher: vigilancia con debounce e instantánea de bytes.

#include "diskwatcher.h"

#include "diskfile.h"

#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QTimer>

DiskWatcher::DiskWatcher(QObject *parent)
    : QObject(parent)
{
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::fileChanged,
            this, &DiskWatcher::onWatchedFileChanged);
    // El aviso se agrupa con un pequeño retardo para sortear los guardados atómicos
    // (escribir-temporal-y-renombrar), que disparan varios eventos y dejan el
    // archivo un instante inexistente.
    m_debounce = new QTimer(this);
    m_debounce->setSingleShot(true);
    m_debounce->setInterval(300);
    connect(m_debounce, &QTimer::timeout, this, &DiskWatcher::checkChange);

    m_missing = new QTimer(this);
    m_missing->setInterval(1000);
    connect(m_missing, &QTimer::timeout, this, [this] {
        if (m_gone && !QFileInfo::exists(m_path))
            return;
        m_missing->stop();
        m_debounce->start();  // quien lo recrea puede estar escribiéndolo todavía
    });
}

void DiskWatcher::watch(const QString &path, const QByteArray &bytes)
{
    // Deja de vigilar lo anterior y vigila el archivo actual (si lo hay en disco).
    const QStringList watched = m_watcher->files();
    if (!watched.isEmpty())
        m_watcher->removePaths(watched);
    m_path = path;
    m_missing->stop();
    m_gone = false;
    m_snapshot = bytes;
    if (path.isEmpty()) {
        m_debounce->stop();
        return;
    }
    if (QFileInfo::exists(path))
        m_watcher->addPath(path);
    // Entre leer el archivo y empezar a vigilarlo (interpretar uno grande tarda) otro
    // programa puede haber escrito, y de eso no llega ningún aviso.
    m_debounce->start();
}

bool DiskWatcher::differsFromDisk() const
{
    QByteArray disk;
    return !m_path.isEmpty() && QFileInfo::exists(m_path) && mdfile::read(m_path, &disk)
           && disk != m_snapshot;
}

void DiskWatcher::onWatchedFileChanged(const QString &path)
{
    if (path == m_path)
        m_debounce->start();  // (re)arranca el debounce
}

void DiskWatcher::setSuspended(bool suspended)
{
    m_suspended = suspended;
    // Al reanudar, procesa el cambio que hubiera llegado mientras el diálogo estaba
    // abierto (si no, se perdería y el archivo quedaría sin re-vigilar).
    if (!suspended && m_pendingCheck) {
        m_pendingCheck = false;
        checkChange();
    }
}

void DiskWatcher::checkChange()
{
    if (m_path.isEmpty())
        return;

    // Un guardado atómico recrea el archivo y rompe la vigilancia: hay que volver a
    // añadirlo si volvió a existir. Se hace SIEMPRE (incluso suspendidos), para no
    // quedar ciegos ante los cambios posteriores tras cerrar el diálogo.
    if (QFileInfo::exists(m_path) && !m_watcher->files().contains(m_path))
        m_watcher->addPath(m_path);

    if (m_suspended) {
        m_pendingCheck = true;  // ya hay un diálogo abierto: reintenta al reanudar
        return;
    }

    if (!QFileInfo::exists(m_path)) {
        m_missing->start();
        if (!m_gone) {
            m_gone = true;
            emit vanished();
        }
        return;
    }
    if (m_gone) {
        m_gone = false;
        emit returned();
    }

    QByteArray disk;
    if (!mdfile::read(m_path, &disk)) {
        // Sin permiso, o un disco de red que falla: no se sabe si ha cambiado.
        m_missing->start();
        return;
    }
    if (disk == m_snapshot)
        return;  // sin cambios reales (o fue nuestro propio guardado)

    emit externalChange(disk);
}
