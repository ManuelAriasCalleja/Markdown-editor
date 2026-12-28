/// \file
/// \brief Implementación de DiskWatcher: vigilancia con debounce e instantánea de bytes.

#include "diskwatcher.h"

#include <QFile>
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
        if (!QFileInfo::exists(m_path))
            return;
        m_missing->stop();
        m_debounce->start();  // quien lo recrea puede estar escribiéndolo todavía
    });
}

void DiskWatcher::watch(const QString &path)
{
    // Deja de vigilar lo anterior y vigila el archivo actual (si lo hay en disco).
    const QStringList watched = m_watcher->files();
    if (!watched.isEmpty())
        m_watcher->removePaths(watched);
    m_path = path;
    m_missing->stop();
    if (!path.isEmpty() && QFileInfo::exists(path))
        m_watcher->addPath(path);
    // La instantánea se pone al día con lo que acabamos de cargar/guardar, de modo
    // que nuestro propio guardado no se confunda luego con un cambio externo.
    updateSnapshot();
}

void DiskWatcher::updateSnapshot()
{
    m_snapshot = readDisk();
}

QByteArray DiskWatcher::readDisk() const
{
    QFile file(m_path);
    return !m_path.isEmpty() && file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool DiskWatcher::differsFromDisk() const
{
    return !m_path.isEmpty() && QFileInfo::exists(m_path) && readDisk() != m_snapshot;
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
        if (!m_missing->isActive()) {
            m_missing->start();
            emit vanished();
        }
        return;
    }

    const QByteArray disk = readDisk();
    if (disk == m_snapshot)
        return;  // sin cambios reales (o fue nuestro propio guardado)

    emit externalChange(disk);
}
