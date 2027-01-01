/// \file
/// \brief Implementación de SingleInstance.

#include "singleinstance.h"

#include <QDataStream>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QMutex>
#include <QPointer>
#include <QSaveFile>
#include <QSemaphore>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>

#include <algorithm>
#include <map>
#include <memory>

#include "diskfile.h"

namespace {
constexpr quint32 kMagic = 0x4D44454Du;  // "MDEM"
// Tope defensivo, con sitio para todas las rutas que quepan en una línea de órdenes.
constexpr int kMaxMessage = 1 << 26;

QString userName()
{
    QString user = qEnvironmentVariable("USER");
    if (user.isEmpty())
        user = qEnvironmentVariable("USERNAME");
    return user;
}

QStringList readNames(const QString &registry)
{
    QFile f(registry);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

/// Consigue el cerrojo en `timeoutMs` como mucho. QLockFile::tryLock() con un plazo espera cada vez el
/// doble, desde 100 ms: si otras lo cogen y lo sueltan sin parar, puede no conseguirlo nunca.
bool acquire(QLockFile &lock, int timeoutMs)
{
    constexpr int kPauseMs = 3;
    lock.setStaleLockTime(5000);
    QElapsedTimer clock;
    clock.start();
    while (!lock.tryLock(0)) {
        if (clock.elapsed() >= timeoutMs)
            return false;
        QThread::msleep(kPauseMs);
    }
    return true;
}

/// Aplica `edit` a la lista del registro bajo un cerrojo (varias instancias pueden
/// arrancar o cerrar a la vez).
template <typename F>
void editRegistry(const QString &registry, F edit)
{
    if (registry.isEmpty())
        return;
    QLockFile lock(registry + QStringLiteral(".lock"));
    if (!acquire(lock, 2000))
        return;
    QStringList names = readNames(registry);
    edit(names);
    const QByteArray text = names.join(QLatin1Char('\n')).toUtf8();
    // De una vez: quien no consiga el cerrojo a tiempo lo lee de todos modos, y no puede verlo a medias.
    if (QSaveFile f(registry); f.open(QIODevice::WriteOnly | QIODevice::Text)
                               && f.write(text) == text.size() && f.commit())
        return;
    // En Windows no se puede sustituir mientras alguien lo lee.
    if (QFile f(registry); f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        f.write(text);
}

void removeNames(const QString &registry, const QStringList &dead)
{
    if (!dead.isEmpty())
        editRegistry(registry, [&dead](QStringList &names) {
            names.removeIf([&dead](const QString &n) { return dead.contains(n); });
        });
}

enum class SendResult { Ok, NoServer, Failed };

/// En Windows los sockets no son archivos, y no dependen de ninguna carpeta.
bool socketsAreFiles()
{
    return QSysInfo::kernelType() != QLatin1String("winnt");
}

QString socketName(qint64 pid)
{
    return QStringLiteral("md-editor-%1-%2").arg(userName()).arg(pid);
}

/// ¿Cabe en `dir` el socket de cualquier instancia? Sus rutas tienen un límite de unos cien bytes.
bool fitsSockets(const QString &dir)
{
    constexpr qsizetype kLongestPath = 90;
    constexpr qint64 kLongestPid = 9999999999;
    return !socketsAreFiles()
           || QFile::encodeName(dir + QLatin1Char('/') + socketName(kLongestPid)).size()
                  <= kLongestPath;
}

/// Carpeta privada del usuario para el registro y los sockets, o vacío si no hay garantías. Tiene
/// que salirles la misma a todas las instancias, también a las que tengan otro TMPDIR.
QString privateRegistryDir()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    // Sin XDG_RUNTIME_DIR, Qt puede dar una de la carpeta temporal.
    const bool madeUp = dir != qEnvironmentVariable("XDG_RUNTIME_DIR")
                        && dir.startsWith(QDir::tempPath() + QLatin1Char('/'));
    if (!dir.isEmpty() && !madeUp && fitsSockets(dir) && QFileInfo(dir).isDir()
        && QFileInfo(dir).isWritable())
        return dir;
    // Sin directorio de ejecución por usuario (otros sistemas, o un entorno mínimo), o con uno
    // demasiado largo: una carpeta propia bajo la temporal del sistema, que es compartida. Solo
    // vale si la creamos nosotros, o ya era nuestra, y sin acceso para nadie más.
    const QFileInfo shared(QStringLiteral("/tmp"));
    const QString temp = socketsAreFiles() && shared.isDir() && shared.isWritable()
                             ? shared.filePath()
                             : QDir::tempPath();
    dir = temp + QStringLiteral("/md-editor-%1").arg(userName());
    if (!QDir().mkpath(dir))
        return {};
    const QFileInfo info(dir);
    if (info.isSymLink() || !info.isDir() || info.owner() != QFileInfo(QDir::homePath()).owner())
        return {};
    QFile::setPermissions(dir, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                   | QFileDevice::ExeOwner);
    return dir;
}

// Tope por instancia: una que no contesta (colgada, parada en un depurador) no debe
// gastar el presupuesto entero. Una viva contesta en milisegundos.
constexpr int kPerInstanceMs = 500;
// A partir de cuánto sin atender a la pregunta se da por ocupada la ventana. Menos que el de arriba.
constexpr int kBusyMs = 300;
// Lo que se espera a una que no dice nada: ni ocupada deja de contestar, así que está parada.
constexpr int kSilentMs = 1500;

/// Ejecuta `task` en el hilo de `object`, que es otro, y espera a que acabe.
void runIn(QObject *object, const std::function<void()> &task)
{
    QSemaphore done;
    QTimer::singleShot(0, object, [&] {
        task();
        done.release();
    });
    done.acquire();
}

/// Saca de `buffer` el primer mensaje entero.
bool takeMessage(QByteArray &buffer, SingleInstance::Message &message)
{
    quint32 size = 0;
    QDataStream in(buffer);
    in >> size;
    const qsizetype length = qsizetype(sizeof(quint32)) + qsizetype(size);
    if (in.status() != QDataStream::Ok || buffer.size() < length)
        return false;
    const bool ok = SingleInstance::decode(buffer.left(length), message);
    buffer.remove(0, length);
    return ok;
}

/// Una pregunta enviada y lo que va llegando de su respuesta, que puede venir troceada.
struct Query {
    QLocalSocket socket;
    QByteArray buffer;

    /// Espera la respuesta como mucho `timeoutMs`. Se puede volver a llamar si no llega.
    bool wait(int timeoutMs, SingleInstance::Message &reply)
    {
        QElapsedTimer clock;
        clock.start();
        while (!takeMessage(buffer, reply)) {
            if (clock.elapsed() >= timeoutMs || buffer.size() > kMaxMessage
                || !socket.waitForReadyRead(qMax(1, timeoutMs - int(clock.elapsed()))))
                return false;
            buffer.append(socket.readAll());
        }
        return reply.command == SingleInstance::kReply || reply.command == SingleInstance::kBusy;
    }
};

/// Conecta con `name` y le envía `data`. Con `reply`, espera además su contestación; la
/// pregunta se hace con `query`, si se da, para poder seguir esperándola después.
SendResult trySend(const QString &name, const QByteArray &data, int timeoutMs,
                   SingleInstance::Message *reply = nullptr, Query *query = nullptr)
{
    if (data.size() > kMaxMessage)
        return SendResult::Failed;  // al otro lado lo descartarían
    // `timeoutMs` es el total: cada espera usa lo que queda, no el valor entero (antes
    // conectar, escribir y cerrar podían sumar el triple).
    QElapsedTimer clock;
    clock.start();
    const auto left = [&] { return qMax(1, timeoutMs - int(clock.elapsed())); };
    Query own;
    Query &used = query ? *query : own;
    QLocalSocket &socket = used.socket;
    socket.connectToServer(name);
    if (!socket.waitForConnected(left()))
        return socket.error() == QLocalSocket::ServerNotFoundError
                       || socket.error() == QLocalSocket::ConnectionRefusedError
                   ? SendResult::NoServer
                   : SendResult::Failed;
    const bool ok = socket.write(data) == data.size()
                    && (socket.bytesToWrite() == 0 || socket.waitForBytesWritten(left()));
    if (reply)
        return ok && used.wait(left(), *reply) ? SendResult::Ok : SendResult::Failed;
    socket.disconnectFromServer();
    if (socket.state() != QLocalSocket::UnconnectedState)
        socket.waitForDisconnected(left());
    return ok ? SendResult::Ok : SendResult::Failed;
}
}  // namespace

// Lo que comparten la ventana y el hilo que contesta por ella.
struct SingleInstance::Shared {
    QMutex mutex;
    QStringList open;
    QStringList received;  // pedidos que la ventana aún no ha visto
};

// El servidor. Todo lo suyo corre en su hilo; lo de la ventana se le pide con un mensaje.
class SingleInstance::Server : public QObject
{
public:
    Server(SingleInstance *owner, std::shared_ptr<Shared> shared)
        : m_owner(owner), m_shared(std::move(shared)), m_server(this)
    {
        connect(&m_server, &QLocalServer::newConnection, this, &Server::onNewConnection);
    }

    bool listen(const QString &name)
    {
        // El socket, solo para el usuario: por defecto otros usuarios podrían conectarse.
        m_server.setSocketOptions(QLocalServer::UserAccessOption);
        if (m_server.listen(name))
            return true;
        // Un cierre anómalo deja el fichero del socket: sin servidor detrás, se retira.
        QLocalServer::removeServer(name);
        return m_server.listen(name);
    }

    // Recoge lo que ya hubiera llegado y deja de escuchar.
    void stop()
    {
        constexpr int kDrainMs = 100;  // aceptar y leer son varias vueltas
        QCoreApplication::processEvents(QEventLoop::AllEvents, kDrainMs);
        m_server.close();
    }

private:
    static void reply(const QPointer<QLocalSocket> &socket, const QString &command,
                      const QStringList &args = {})
    {
        if (!socket)
            return;
        socket->write(encode({command, args}));
        socket->flush();
    }

    // De `paths`, los que están abiertos según lo último que dijo la ventana.
    QStringList knownOpen(const QStringList &paths) const
    {
        QStringList open;
        {
            const QMutexLocker lock(&m_shared->mutex);
            open = m_shared->open + m_shared->received;
        }
        QStringList found;
        for (const QString &path : paths)
            if (std::any_of(open.cbegin(), open.cend(),
                            [&path](const QString &o) { return mdfile::sameFile(o, path); }))
                found << path;
        return found;
    }

    void answerQuery(const QPointer<QLocalSocket> &socket, const QStringList &paths)
    {
        const auto answered = std::make_shared<bool>(false);
        QTimer::singleShot(0, m_owner, [this, owner = m_owner, socket, paths, answered] {
            const QStringList open = owner->m_openFiles ? owner->m_openFiles(paths) : QStringList();
            QTimer::singleShot(0, this, [socket, open, answered] {
                *answered = true;
                reply(socket, kReply, open);
            });
        });
        QTimer::singleShot(kBusyMs, this, [this, socket, paths, answered] {
            if (!*answered && socket)
                reply(socket, kBusy, knownOpen(paths));
        });
    }

    void deliver(const QPointer<QLocalSocket> &socket, const Message &message)
    {
        if (message.command == kOpen) {
            const QMutexLocker lock(&m_shared->mutex);
            m_shared->received << message.args;
        }
        QTimer::singleShot(0, m_owner, [this, owner = m_owner, socket, message] {
            QTimer::singleShot(0, this, [socket] { reply(socket, kReply); });
            owner->receive(message);
        });
    }

    void onNewConnection()
    {
        while (QLocalSocket *socket = m_server.nextPendingConnection()) {
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            // El mensaje es pequeño y se escribe de una vez, pero puede llegar troceado:
            // se acumula hasta tenerlo completo (o hasta que el cliente cierre).
            const auto buffer = std::make_shared<QByteArray>();
            const auto tryDecode = [this, socket, buffer] {
                buffer->append(socket->readAll());
                Message message;
                if (decode(*buffer, message)) {
                    buffer->clear();
                    if (message.command == kQueryOpen)  // se contesta por este mismo socket
                        answerQuery(socket, message.args);
                    else
                        deliver(socket, message);
                } else if (buffer->size() > kMaxMessage) {
                    socket->abort();
                }
            };
            connect(socket, &QLocalSocket::readyRead, this, tryDecode);
            tryDecode();  // por si ya llegó antes de conectar la señal
        }
    }

    SingleInstance *m_owner;
    std::shared_ptr<Shared> m_shared;
    QLocalServer m_server;
};

SingleInstance::SingleInstance(QObject *parent) : QObject(parent), m_shared(std::make_shared<Shared>())
{
    qRegisterMetaType<SingleInstance::Message>();
}

SingleInstance::~SingleInstance()
{
    if (!m_name.isEmpty())
        editRegistry(m_registry, [this](QStringList &names) { names.removeAll(m_name); });
    m_thread.quit();
    m_thread.wait();
}

void SingleInstance::setOpenFiles(const QStringList &paths)
{
    const QMutexLocker lock(&m_shared->mutex);
    m_shared->open = paths;
}

void SingleInstance::receive(const Message &message)
{
    emit messageReceived(message);
    if (message.command != kOpen)
        return;
    // Quien lo ha recibido ya lo cuenta entre los abiertos.
    const QMutexLocker lock(&m_shared->mutex);
    for (const QString &path : message.args)
        m_shared->received.removeOne(path);
}

void SingleInstance::stop()
{
    if (m_name.isEmpty())
        return;
    removeNames(m_registry, {m_name});  // primero, para que nadie más la elija
    m_name.clear();
    runIn(m_server, [this] { m_server->stop(); });
    QCoreApplication::sendPostedEvents(this);  // lo que acaba de recoger
}

SingleInstance::LaunchArgs SingleInstance::parseArguments(const QStringList &args)
{
    LaunchArgs out;
    bool onlyPaths = false;
    for (const QString &arg : args) {
        if (arg.isEmpty())
            continue;
        if (onlyPaths || !arg.startsWith(QLatin1String("--"))) {
            out.paths << QFileInfo(arg).absoluteFilePath();
        } else if (arg == QLatin1String("--")) {
            onlyPaths = true;
        } else if (arg == QLatin1String("--new-window")) {
            out.newWindow = true;
        } else if (arg.startsWith(QLatin1String("--cursor="))) {
            bool ok = false;
            const int n = arg.mid(9).toInt(&ok);
            out.cursor = ok && n >= 0 ? n : -1;
        } else if (arg.startsWith(QLatin1String("--handoff-from="))) {
            out.handoffFrom = arg.mid(15);
        }
    }
    return out;
}

std::optional<QStringList> SingleInstance::relaunchArguments(const QList<Message> &messages)
{
    QStringList paths;
    bool asked = false;
    for (const Message &message : messages) {
        if (message.command != kOpen)
            continue;
        asked = true;
        paths << message.args;
    }
    if (!asked)
        return std::nullopt;
    return QStringList{QStringLiteral("--")} + paths;
}

QString SingleInstance::instanceName(qint64 pid)
{
    QString name = socketName(pid);
    if (!socketsAreFiles())
        return name;
    const QString dir = privateRegistryDir();
    return dir.isEmpty() || !fitsSockets(dir) ? name : dir + QLatin1Char('/') + name;
}

QString SingleInstance::registryFile()
{
    const QString dir = privateRegistryDir();
    return dir.isEmpty() ? QString() : dir + QStringLiteral("/md-editor.instances");
}

QByteArray SingleInstance::encode(const Message &message)
{
    QByteArray body;
    QDataStream out(&body, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_6_0);
    out << kMagic << message.command << message.args;
    QByteArray framed;
    QDataStream f(&framed, QIODevice::WriteOnly);
    f.setVersion(QDataStream::Qt_6_0);
    f << quint32(body.size());
    framed.append(body);
    return framed;
}

bool SingleInstance::decode(const QByteArray &data, Message &message)
{
    QDataStream in(data);
    in.setVersion(QDataStream::Qt_6_0);
    quint32 size = 0;
    in >> size;
    if (in.status() != QDataStream::Ok || size > quint32(kMaxMessage)
        || data.size() != qsizetype(sizeof(quint32)) + qsizetype(size))
        return false;
    quint32 magic = 0;
    Message m;
    in >> magic >> m.command >> m.args;
    if (in.status() != QDataStream::Ok || magic != kMagic || !in.atEnd())
        return false;
    message = m;
    return true;
}

QStringList SingleInstance::registeredNames(const QString &registry)
{
    if (registry.isEmpty())
        return {};
    // Con el cerrojo: en Windows, leerlo impide a otra instancia sustituirlo.
    QLockFile lock(registry + QStringLiteral(".lock"));
    (void)acquire(lock, 1000);
    return readNames(registry);
}

bool SingleInstance::earlierInstancesAlive(const QString &self, const QString &registry,
                                           int timeoutMs)
{
    QStringList dead;
    bool alive = false;
    for (const QString &name : registeredNames(registry)) {
        if (name == self)
            break;
        QLocalSocket socket;
        socket.connectToServer(name);
        if (socket.waitForConnected(timeoutMs))
            alive = true;
        else if (socket.error() == QLocalSocket::ServerNotFoundError
                 || socket.error() == QLocalSocket::ConnectionRefusedError)
            dead << name;
        socket.abort();
    }
    removeNames(registry, dead);
    return alive;
}

bool SingleInstance::isOpenInAnother(const QString &path, const QString &self,
                                     const QString &registry, int timeoutMs)
{
    QElapsedTimer clock;
    clock.start();
    const QByteArray question = encode({kQueryOpen, {path}});
    const QStringList names = registeredNames(registry);
    for (const QString &name : names) {
        const int left = timeoutMs - int(clock.elapsed());
        if (left <= 0)
            break;
        Message reply;
        if (name != self
            && trySend(name, question, qMin(left, kPerInstanceMs), &reply) == SendResult::Ok
            && !reply.args.isEmpty())
            return true;
    }
    return false;
}

void SingleInstance::sendAsync(const QString &name, const Message &message, int timeoutMs)
{
    auto *socket = new QLocalSocket(QCoreApplication::instance());
    const QByteArray data = encode(message);
    connect(socket, &QLocalSocket::connected, socket, [socket, data] {
        socket->write(data);
        socket->disconnectFromServer();  // espera a escribir lo pendiente antes de cerrar
    });
    connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
    connect(socket, &QLocalSocket::errorOccurred, socket, &QObject::deleteLater);
    QTimer::singleShot(timeoutMs, socket, &QObject::deleteLater);  // por si nunca contesta
    socket->connectToServer(name);
}

bool SingleInstance::deliverPaths(const QStringList &paths, QStringList *leftover,
                                  const QString &registry, int timeoutMs)
{
    QElapsedTimer clock;
    clock.start();
    // Lo que queda del presupuesto, acotado por instancia.
    const auto slice = [&] { return qBound(1, timeoutMs - int(clock.elapsed()), kPerInstanceMs); };
    QStringList remaining = paths;
    QString latest;  // la última creada de las que contestan
    qsizetype latestIndex = -1;
    QStringList dead;
    const QStringList names = registeredNames(registry);
    const auto answered = [&](qsizetype index, const Message &reply) {
        if (reply.command == kReply && index > latestIndex) {
            latestIndex = index;
            latest = names.at(index);
        }
        QStringList owned = reply.args;
        owned.removeIf([&remaining](const QString &p) { return !remaining.contains(p); });
        if (owned.isEmpty() || !sendTo(names.at(index), {kOpen, owned}, slice()))
            return;
        for (const QString &p : std::as_const(owned))
            remaining.removeAll(p);
    };
    std::map<qsizetype, std::unique_ptr<Query>> silent;  // existen, pero no han contestado
    std::map<qsizetype, std::unique_ptr<Query>> busy;    // han dicho lo que tienen, y nada más
    for (qsizetype i = names.size() - 1;
         i >= 0 && (latest.isEmpty() || !remaining.isEmpty()) && clock.elapsed() < timeoutMs; --i) {
        Message reply;
        auto query = std::make_unique<Query>();
        const SendResult asked = trySend(names.at(i), encode({kQueryOpen, remaining}), slice(),
                                         &reply, query.get());
        if (asked == SendResult::NoServer)
            dead << names.at(i);
        else if (asked == SendResult::Ok) {
            answered(i, reply);
            if (reply.command == kBusy)
                busy.emplace(i, std::move(query));
        } else if (query->socket.state() == QLocalSocket::ConnectedState)
            silent.emplace(i, std::move(query));
    }
    // Una callada podría tener ya lo que falta: se la espera un poco. A las ocupadas, solo si no hay
    // nadie más, y dejando tiempo para la entrega.
    constexpr int kTurnMs = 50;
    const int end = timeoutMs - kPerInstanceMs;
    const auto waitFor = [&](std::map<qsizetype, std::unique_ptr<Query>> &queries) {
        for (auto it = queries.begin(); it != queries.end();) {
            Message reply;
            const bool ok = it->second->wait(kTurnMs, reply);
            if (ok)
                answered(it->first, reply);
            const bool gone = it->second->socket.state() != QLocalSocket::ConnectedState;
            if (ok && reply.command == kBusy)
                busy.emplace(it->first, std::move(it->second));
            it = ok || gone ? queries.erase(it) : std::next(it);
        }
    };
    while (!silent.empty() && !remaining.isEmpty() && clock.elapsed() < qMin(end, kSilentMs))
        waitFor(silent);
    while (!busy.empty() && latest.isEmpty() && !remaining.isEmpty() && clock.elapsed() < end)
        waitFor(busy);
    removeNames(registry, dead);
    // Todo lo pedido ya lo tenía alguien: esa instancia lo trajo al frente.
    if (remaining.isEmpty() && !paths.isEmpty())
        return true;
    const int left = qMax(100, timeoutMs - int(clock.elapsed()));
    // A una que no puede abrirlo ahora no se le deja pedido: lo va a abrir quien llama, y al volver en
    // sí quedaría abierto en las dos.
    const bool stuck = latest.isEmpty() && !paths.isEmpty() && (!silent.empty() || !busy.empty());
    const bool ok = !stuck && (latest.isEmpty() ? sendToLatest({kOpen, remaining}, registry, left)
                                                 : sendTo(latest, {kOpen, remaining}, left));
    if (!ok && leftover)
        *leftover = remaining;
    return ok;
}

bool SingleInstance::sendTo(const QString &name, const Message &message, int timeoutMs)
{
    return trySend(name, encode(message), timeoutMs) == SendResult::Ok;
}

bool SingleInstance::sendToLatest(const Message &message, const QString &registry, int timeoutMs)
{
    const QByteArray data = encode(message);
    QStringList dead;
    bool delivered = false;
    bool found = false;  // la que hay no contesta: insistir con otra lo abriría dos veces
    QElapsedTimer clock;
    clock.start();
    const QStringList names = registeredNames(registry);
    for (auto it = names.crbegin();
         it != names.crend() && !found && clock.elapsed() < timeoutMs; ++it) {
        Message reply;
        const SendResult result =
            trySend(*it, data, qMax(1, timeoutMs - int(clock.elapsed())), &reply);
        if (result == SendResult::NoServer)
            dead << *it;  // solo se retira la que no existe; una lenta sigue viva
        else
            found = true;
        delivered = result == SendResult::Ok;
    }
    removeNames(registry, dead);
    return delivered;
}

bool SingleInstance::listen(const QString &name, const QString &registry)
{
    if (!m_server) {
        m_server = new Server(this, m_shared);
        m_server->moveToThread(&m_thread);
        connect(&m_thread, &QThread::finished, m_server, &QObject::deleteLater);
        m_thread.start();
    }
    bool listening = false;
    runIn(m_server, [&] { listening = m_server->listen(name); });
    if (!listening)
        return false;
    m_name = name;
    m_registry = registry;
    editRegistry(registry, [&name](QStringList &names) {
        names.removeAll(name);
        names << name;  // la última creada va al final
    });
    return true;
}
