#include <QtTest>

#include "singleinstance.h"

#include <QLocalServer>

#include <atomic>
#include <future>
#include <memory>

// Pruebas de la coordinación entre instancias: el protocolo y la línea de comandos
// (puros), el registro por orden de creación y la entrega real por socket entre
// servidores y clientes del mismo proceso.
class TestSingleInstance : public QObject
{
    Q_OBJECT

private slots:
    void encodeDecodeRoundTrips();
    void decodeRejectsGarbage();
    void parsesCommandLine();
    void noInstanceMeansNoDelivery();
    void deliversToTheLatestInstance();
    void fallsBackWhenTheLatestCloses();
    void prunesDeadEntries();
    void adoptedReachesTheOrigin();
    void detectsEarlierLiveInstances();
    void isFoundWithAnotherTemporaryFolder_data();
    void isFoundWithAnotherTemporaryFolder();
    void knowsWhatAnotherHasOpen();
    void hungLatestIsSkipped();
    void busyOwnerKeepsItsFile_data();
    void busyOwnerKeepsItsFile();
    void busyInstanceSaysWhatItHas();
    void loneBusyInstanceIsWaitedFor();
    void loneHungInstanceGivesThePathsBack();
    void thousandsOfPathsArrive();
    void registryIsNeverSeenHalfWritten();
    void stoppingCollectsWhatHadArrived();
    void launchWithoutPathsIsNotLost();
    void registryIsPrivateToTheUser();
    void openFilesGoToTheirOwner();
    void asyncSendDoesNotBlockAndDelivers();
    void hungInstancesDoNotMultiplyTheWait();
    void nothingOpenGoesToTheLatest();
    void noInstancesLeavesThePathsToTheCaller();

private:
    static QString uniq(const char *tag)
    {
        return QStringLiteral("md-editor-test-%1-%2").arg(QLatin1String(tag)).arg(
            QCoreApplication::applicationPid());
    }
    QString registry() const { return m_dir.filePath(QStringLiteral("reg.instances")); }
    QTemporaryDir m_dir;
};

void TestSingleInstance::encodeDecodeRoundTrips()
{
    const SingleInstance::Message in{SingleInstance::kOpen,
                                     {QStringLiteral("/tmp/a b.md"), QStringLiteral("/tmp/ñ\nx.md")}};
    SingleInstance::Message out;
    QVERIFY(SingleInstance::decode(SingleInstance::encode(in), out));
    QCOMPARE(out.command, in.command);
    QCOMPARE(out.args, in.args);
    QVERIFY(SingleInstance::decode(SingleInstance::encode({SingleInstance::kOpen, {}}), out));
    QVERIFY(out.args.isEmpty());
}

void TestSingleInstance::decodeRejectsGarbage()
{
    SingleInstance::Message out;
    QVERIFY(!SingleInstance::decode({}, out));
    QVERIFY(!SingleInstance::decode("basura", out));
    QByteArray truncated = SingleInstance::encode({SingleInstance::kOpen, {QStringLiteral("/x.md")}});
    truncated.chop(2);
    QVERIFY(!SingleInstance::decode(truncated, out));
}

void TestSingleInstance::parsesCommandLine()
{
    const QString root = QDir::rootPath();
    auto a = SingleInstance::parseArguments(
        {QStringLiteral("--new-window"), QStringLiteral("--cursor=42"),
         QStringLiteral("--handoff-from=md-editor-x-1"), root + QStringLiteral("a.md"),
         QStringLiteral("--desconocida"), root + QStringLiteral("b.md")});
    QVERIFY(a.newWindow);
    QCOMPARE(a.cursor, 42);
    QCOMPARE(a.handoffFrom, QStringLiteral("md-editor-x-1"));
    QCOMPARE(a.paths, (QStringList{root + QStringLiteral("a.md"), root + QStringLiteral("b.md")}));

    // Relativa → absoluta; tras «--» todo son rutas; cursor inválido → -1.
    a = SingleInstance::parseArguments(
        {QStringLiteral("--cursor=zz"), QStringLiteral("--"), QStringLiteral("--raro.md")});
    QCOMPARE(a.cursor, -1);
    QVERIFY(!a.newWindow);
    QCOMPARE(a.paths.size(), 1);
    QVERIFY(QFileInfo(a.paths.first()).isAbsolute());
    QVERIFY(a.paths.first().endsWith(QStringLiteral("--raro.md")));
}

void TestSingleInstance::noInstanceMeansNoDelivery()
{
    QVERIFY(!SingleInstance::sendToLatest({SingleInstance::kOpen, {}}, registry(), 200));
    QVERIFY(!SingleInstance::sendTo(uniq("nadie"), {SingleInstance::kOpen, {}}, 200));
}

void TestSingleInstance::deliversToTheLatestInstance()
{
    SingleInstance first, second;
    QVERIFY(first.listen(uniq("a"), registry()));
    QVERIFY(second.listen(uniq("b"), registry()));
    QCOMPARE(SingleInstance::registeredNames(registry()), (QStringList{uniq("a"), uniq("b")}));
    QSignalSpy spyFirst(&first, &SingleInstance::messageReceived);
    QSignalSpy spySecond(&second, &SingleInstance::messageReceived);

    // El cliente bloquea (waitFor*): va en otro hilo, como en producción (otro
    // proceso), para que el bucle de eventos de los servidores siga atendiendo.
    const QStringList paths{QStringLiteral("/tmp/uno.md"), QStringLiteral("/tmp/dos.md")};
    auto sent = std::async(std::launch::async, [&] {
        return SingleInstance::sendToLatest({SingleInstance::kOpen, paths}, registry(), 3000);
    });
    QVERIFY(spySecond.wait(5000));
    QVERIFY(sent.get());
    QCOMPARE(spySecond.first().first().value<SingleInstance::Message>().args, paths);
    QCOMPARE(spyFirst.count(), 0);
}

void TestSingleInstance::fallsBackWhenTheLatestCloses()
{
    SingleInstance first;
    QVERIFY(first.listen(uniq("c"), registry()));
    {
        SingleInstance second;
        QVERIFY(second.listen(uniq("d"), registry()));
    }  // al cerrar se da de baja
    QCOMPARE(SingleInstance::registeredNames(registry()), (QStringList{uniq("c")}));
    QSignalSpy spy(&first, &SingleInstance::messageReceived);
    auto sent = std::async(std::launch::async, [&] {
        return SingleInstance::sendToLatest({SingleInstance::kOpen, {}}, registry(), 3000);
    });
    QVERIFY(spy.wait(5000));
    QVERIFY(sent.get());
}

void TestSingleInstance::prunesDeadEntries()
{
    // Una entrada huérfana (cierre anómalo) al final: se salta, se retira del
    // registro y la entrega llega a la anterior.
    SingleInstance live;
    QVERIFY(live.listen(uniq("e"), registry()));
    QFile f(registry());
    QVERIFY(f.open(QIODevice::Append | QIODevice::Text));
    f.write(("\n" + uniq("muerta")).toUtf8());
    f.close();
    QSignalSpy spy(&live, &SingleInstance::messageReceived);
    auto sent = std::async(std::launch::async, [&] {
        return SingleInstance::sendToLatest({SingleInstance::kOpen, {}}, registry(), 3000);
    });
    QVERIFY(spy.wait(5000));
    QVERIFY(sent.get());
    QCOMPARE(SingleInstance::registeredNames(registry()), (QStringList{uniq("e")}));
}

void TestSingleInstance::adoptedReachesTheOrigin()
{
    SingleInstance origin;
    QVERIFY(origin.listen(uniq("f"), registry()));
    QSignalSpy spy(&origin, &SingleInstance::messageReceived);
    auto sent = std::async(std::launch::async, [&] {
        return SingleInstance::sendTo(origin.name(),
                                      {SingleInstance::kAdopted, {QStringLiteral("/x.md")}}, 3000);
    });
    QVERIFY(spy.wait(5000));
    QVERIFY(sent.get());
    const auto msg = spy.first().first().value<SingleInstance::Message>();
    QCOMPARE(msg.command, SingleInstance::kAdopted);
    QCOMPARE(msg.args, (QStringList{QStringLiteral("/x.md")}));
}

void TestSingleInstance::detectsEarlierLiveInstances()
{
    SingleInstance me, later;
    QVERIFY(me.listen(uniq("g"), registry()));
    // Solo yo (más una entrada huérfana de un cierre anómalo): no hay otra viva.
    QFile f(registry());
    QVERIFY(f.open(QIODevice::Append | QIODevice::Text));
    f.write(("\n" + uniq("huerfana")).toUtf8());
    f.close();
    QVERIFY(!SingleInstance::earlierInstancesAlive(me.name(), registry(), 300));
    QCOMPARE(SingleInstance::registeredNames(registry()), (QStringList{me.name(), uniq("huerfana")}));
    // De dos que arrancan a la vez, solo la segunda ve a otra: la primera se queda la sesión.
    // (La conexión se acepta a nivel de sistema: no hace falta bucle.)
    QVERIFY(later.listen(uniq("h"), registry()));
    QVERIFY(!SingleInstance::earlierInstancesAlive(me.name(), registry(), 300));
    QVERIFY(SingleInstance::earlierInstancesAlive(later.name(), registry(), 300));
    QCOMPARE(SingleInstance::registeredNames(registry()),  // y la huérfana se retira
             (QStringList{me.name(), later.name()}));
    // Registro inutilizable (vacío): sin otras, sin error.
    QVERIFY(!SingleInstance::earlierInstancesAlive(later.name(), QString(), 100));
}

void TestSingleInstance::isFoundWithAnotherTemporaryFolder_data()
{
    QTest::addColumn<QByteArray>("runtime");
    QTest::newRow("la del entorno") << qgetenv("XDG_RUNTIME_DIR");
    QTest::newRow("sin carpeta de ejecución") << QByteArray();
    QDir(m_dir.path()).mkdir(QString(100, QLatin1Char('x')));
    const QString tooLong = m_dir.filePath(QString(100, QLatin1Char('x')));
    QFile::setPermissions(tooLong, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                       | QFileDevice::ExeOwner);
    QTest::newRow("no cabe el socket") << QFile::encodeName(tooLong);
}

// Con el socket o el registro en la carpeta temporal, otro TMPDIR hacía dar por muerta a la que vive.
void TestSingleInstance::isFoundWithAnotherTemporaryFolder()
{
    if (QSysInfo::kernelType() == QLatin1String("winnt"))
        QSKIP("en Windows los sockets no son archivos");
    QFETCH(QByteArray, runtime);
    const QByteArray ownRuntime = qgetenv("XDG_RUNTIME_DIR");
    const auto restore = qScopeGuard([&] {
        ownRuntime.isNull() ? qunsetenv("XDG_RUNTIME_DIR") : qputenv("XDG_RUNTIME_DIR", ownRuntime);
    });
    runtime.isNull() ? qunsetenv("XDG_RUNTIME_DIR") : qputenv("XDG_RUNTIME_DIR", runtime);
    SingleInstance first, second;
    const QString name = SingleInstance::instanceName(QCoreApplication::applicationPid());
    const QString registryFile = SingleInstance::registryFile();
    QVERIFY2(QFileInfo(name).isAbsolute(), qPrintable(name));
    QVERIFY(first.listen(name, registry()));
    QVERIFY(second.listen(uniq("p"), registry()));
    const QByteArray before = qgetenv("TMPDIR");
    QTemporaryDir another;
    qputenv("TMPDIR", QFile::encodeName(another.path()));
    const bool found = SingleInstance::earlierInstancesAlive(second.name(), registry(), 300);
    const QString registryFromThere = SingleInstance::registryFile();
    if (before.isNull())
        qunsetenv("TMPDIR");
    else
        qputenv("TMPDIR", before);
    QVERIFY(found);
    QCOMPARE(registryFromThere, registryFile);
    QCOMPARE(SingleInstance::registeredNames(registry()), (QStringList{name, uniq("p")}));
}

void TestSingleInstance::knowsWhatAnotherHasOpen()
{
    SingleInstance self, other;
    QVERIFY(other.listen(uniq("o1"), registry()));
    QVERIFY(self.listen(uniq("o2"), registry()));
    other.setOpenFilesProvider([](const QStringList &paths) {
        return paths.filter(QStringLiteral("/a.md"));
    });
    self.setOpenFilesProvider([](const QStringList &paths) { return paths; });  // no cuenta
    for (const bool open : {true, false}) {
        const QString path = open ? QStringLiteral("/a.md") : QStringLiteral("/b.md");
        auto done = std::async(std::launch::async, [&] {
            return SingleInstance::isOpenInAnother(path, self.name(), registry(), 3000);
        });
        QTRY_VERIFY(done.wait_for(std::chrono::seconds(0)) == std::future_status::ready);
        QCOMPARE(done.get(), open);
    }
}

// Un servidor que acepta la conexión y nunca lee: lo que hace el sistema por un proceso colgado.
static void addHung(QLocalServer &server, const QString &name, const QString &registry)
{
    QVERIFY(server.listen(name));
    QFile f(registry);
    QVERIFY(f.open(QIODevice::Append | QIODevice::Text));
    f.write(("\n" + name).toUtf8());
}

void TestSingleInstance::hungLatestIsSkipped()
{
    SingleInstance alive;
    QVERIFY(alive.listen(uniq("q"), registry()));
    QLocalServer hung;
    addHung(hung, uniq("r"), registry());
    QSignalSpy spy(&alive, &SingleInstance::messageReceived);
    for (const QStringList &paths : {QStringList{QStringLiteral("/b.md")}, QStringList()}) {
        spy.clear();
        auto done = std::async(std::launch::async, [&] {
            return SingleInstance::deliverPaths(paths, nullptr, registry(), 3000);
        });
        QVERIFY(spy.wait(5000));
        QVERIFY(done.get());
        QCOMPARE(spy.first().first().value<SingleInstance::Message>().args, paths);
    }
}

void TestSingleInstance::busyOwnerKeepsItsFile_data()
{
    QTest::addColumn<bool>("busyIsLatest");
    QTest::addColumn<bool>("owns");
    QTest::newRow("la última, que lo tiene") << true << true;
    QTest::newRow("la última, que no lo tiene") << true << false;
    QTest::newRow("una anterior, que lo tiene") << false << true;
}

// Cargando un documento grande no atiende a nada: si es ese mismo, no puede ir a otra; y si no lo es, no
// hay por qué esperarla.
void TestSingleInstance::busyOwnerKeepsItsFile()
{
    QFETCH(bool, busyIsLatest);
    QFETCH(bool, owns);
    const QStringList paths{QStringLiteral("/grande.md")};
    std::atomic_int idleGot = 0;
    std::atomic_bool ready = false;
    // La que está libre, en su propio hilo; la ocupada es este.
    const auto startIdle = [&] {
        std::unique_ptr<QThread> thread(QThread::create([&] {
            SingleInstance idle;
            idle.listen(uniq("libre"), registry());
            connect(&idle, &SingleInstance::messageReceived, &idle, [&] { ++idleGot; });
            ready = true;
            QEventLoop loop;
            while (!QThread::currentThread()->isInterruptionRequested())
                loop.processEvents(QEventLoop::AllEvents, 20);
        }));
        thread->start();
        while (!ready)
            QThread::msleep(5);
        return thread;
    };
    SingleInstance busy;
    std::unique_ptr<QThread> idle;
    if (busyIsLatest)
        idle = startIdle();
    QVERIFY(busy.listen(uniq("ocupada"), registry()));
    if (!busyIsLatest)
        idle = startIdle();
    if (owns)
        busy.setOpenFiles(paths);
    QSignalSpy spy(&busy, &SingleInstance::messageReceived);
    auto done = std::async(std::launch::async, [&] {
        return SingleInstance::deliverPaths(paths, nullptr, registry(), 5000);
    });
    // Este hilo no atiende a nadie mientras espera: está ocupado.
    const bool soon = done.wait_for(std::chrono::milliseconds(1500)) == std::future_status::ready;
    const bool delivered = done.get();
    if (owns)
        QVERIFY(spy.wait(5000));
    QThread::msleep(100);
    idle->requestInterruption();
    idle->wait();
    QVERIFY(delivered);
    QVERIFY(soon);
    QCoreApplication::processEvents();
    QCOMPARE(spy.count(), owns ? 1 : 0);
    QCOMPARE(idleGot.load(), owns ? 0 : 1);
}

void TestSingleInstance::busyInstanceSaysWhatItHas()
{
    SingleInstance self, busy;
    QVERIFY(busy.listen(uniq("x1"), registry()));
    QVERIFY(self.listen(uniq("x2"), registry()));
    busy.setOpenFiles({QStringLiteral("/a.md")});
    QVERIFY(SingleInstance::isOpenInAnother(QStringLiteral("/a.md"), self.name(), registry(), 3000));
    QVERIFY(!SingleInstance::isOpenInAnother(QStringLiteral("/b.md"), self.name(), registry(), 3000));
    // Lo que se le ha pedido abrir y aún no ha visto también cuenta.
    QVERIFY(SingleInstance::sendTo(busy.name(), {SingleInstance::kOpen, {QStringLiteral("/b.md")}}, 1000));
    QVERIFY(SingleInstance::isOpenInAnother(QStringLiteral("/b.md"), self.name(), registry(), 3000));
}

// Si no hay otra, se la espera; y si no vuelve en sí, lo abre quien llama y ella ya no.
void TestSingleInstance::loneBusyInstanceIsWaitedFor()
{
    const QStringList paths{QStringLiteral("/n.md")};
    for (const bool wakes : {true, false}) {
        SingleInstance busy;
        QVERIFY(busy.listen(uniq("y"), registry()));
        QSignalSpy spy(&busy, &SingleInstance::messageReceived);
        QStringList leftover;
        auto done = std::async(std::launch::async, [&] {
            return SingleInstance::deliverPaths(paths, &leftover, registry(), wakes ? 5000 : 1500);
        });
        if (wakes)
            QThread::msleep(1000);
        else
            done.wait();
        QTRY_VERIFY(done.wait_for(std::chrono::seconds(0)) == std::future_status::ready);
        QCOMPARE(done.get(), wakes);
        QTest::qWait(100);
        QCOMPARE(spy.count(), wakes ? 1 : 0);
        QCOMPARE(leftover, wakes ? QStringList() : paths);
    }
}

void TestSingleInstance::loneHungInstanceGivesThePathsBack()
{
    QFile::remove(registry());
    QLocalServer hung;
    addHung(hung, uniq("s"), registry());
    QStringList leftover;
    QVERIFY(!SingleInstance::deliverPaths({QStringLiteral("/b.md")}, &leftover, registry(), 900));
    QCOMPARE(leftover, QStringList{QStringLiteral("/b.md")});
    QFile::remove(registry());
}

void TestSingleInstance::thousandsOfPathsArrive()
{
    SingleInstance server;
    QVERIFY(server.listen(uniq("t"), registry()));
    QSignalSpy spy(&server, &SingleInstance::messageReceived);
    QStringList paths;
    for (int i = 0; i < 8000; ++i)
        paths << QStringLiteral("/%1/%2.md").arg(QString(80, QLatin1Char('x'))).arg(i);
    auto done = std::async(std::launch::async, [&] {
        return SingleInstance::deliverPaths(paths, nullptr, registry(), 5000);
    });
    QVERIFY(spy.wait(8000));
    QVERIFY(done.get());
    QCOMPARE(spy.first().first().value<SingleInstance::Message>().args, paths);
}

void TestSingleInstance::registryIsNeverSeenHalfWritten()
{
    SingleInstance fixed;
    QVERIFY(fixed.listen(uniq("u"), registry()));
    std::atomic_bool finished = false;
    const std::unique_ptr<QThread> writer(QThread::create([&] {
        while (!finished) {
            SingleInstance passing;
            passing.listen(uniq("v"), registry());
        }
    }));
    writer->start();
    int missing = 0;
    for (int i = 0; i < 3000; ++i)
        if (!SingleInstance::registeredNames(registry()).contains(fixed.name()))
            ++missing;
    // Con el equipo muy cargado se lee sin haber conseguido el cerrojo. En Windows, eso impediría
    // sustituirlo.
    int torn = 0;
    if (QSysInfo::kernelType() != QLatin1String("winnt"))
        for (int i = 0; i < 20000; ++i) {
            QFile file(registry());
            if (!file.open(QIODevice::ReadOnly) || !file.readAll().contains(fixed.name().toUtf8()))
                ++torn;
        }
    finished = true;
    writer->wait();
    QCOMPARE(missing, 0);
    QCOMPARE(torn, 0);
}

void TestSingleInstance::stoppingCollectsWhatHadArrived()
{
    SingleInstance server;
    QVERIFY(server.listen(uniq("w"), registry()));
    QSignalSpy spy(&server, &SingleInstance::messageReceived);
    auto sent = std::async(std::launch::async, [&] {
        return SingleInstance::sendTo(uniq("w"),
                                      {SingleInstance::kOpen, {QStringLiteral("/x.md")}}, 1000);
    });
    QVERIFY(sent.get());  // aceptado por el sistema; el servidor aún no lo ha mirado
    QCOMPARE(spy.count(), 0);
    server.stop();
    QCOMPARE(spy.count(), 1);
    QVERIFY(SingleInstance::registeredNames(registry()).isEmpty());
    QVERIFY(!SingleInstance::sendTo(uniq("w"), {SingleInstance::kOpen, {}}, 200));
}

void TestSingleInstance::launchWithoutPathsIsNotLost()
{
    const QString open = SingleInstance::kOpen;
    QVERIFY(!SingleInstance::relaunchArguments({}));
    QVERIFY(!SingleInstance::relaunchArguments({{SingleInstance::kAdopted, {QStringLiteral("/a.md")}}}));
    const auto blank = SingleInstance::relaunchArguments({{open, {}}});
    QVERIFY(blank.has_value());
    QVERIFY(SingleInstance::parseArguments(*blank).paths.isEmpty());
    const auto files = SingleInstance::relaunchArguments(
        {{open, {}}, {open, {QStringLiteral("/a.md")}}, {open, {QStringLiteral("/--b.md")}}});
    QVERIFY(files.has_value());
    QCOMPARE(*files, (QStringList{QStringLiteral("--"), QStringLiteral("/a.md"),
                                  QStringLiteral("/--b.md")}));
}

void TestSingleInstance::registryIsPrivateToTheUser()
{
    const QString file = SingleInstance::registryFile();
    if (file.isEmpty())
        QSKIP("sin directorio privado en este entorno (válido: no hay registro)");
    // Los bits de grupo/otros son semántica POSIX: en Windows los permisos van por ACL y
    // Qt informa todos los bits aunque el directorio sea del usuario.
    if (QSysInfo::kernelType() == QLatin1String("winnt"))
        QSKIP("permisos POSIX: no aplican en Windows");
    const QFileInfo dir(QFileInfo(file).absolutePath());
    QVERIFY(dir.isDir());
    QVERIFY(!(dir.permissions() & (QFileDevice::ReadGroup | QFileDevice::WriteGroup
                                   | QFileDevice::ReadOther | QFileDevice::WriteOther)));
}

void TestSingleInstance::openFilesGoToTheirOwner()
{
    // A (antigua) ya tiene /a.md abierto; B es la última. Pedir /a.md y /b.md: el
    // primero va a A (no se duplica en B) y el segundo a la última.
    SingleInstance a, b;
    QVERIFY(a.listen(uniq("i"), registry()));
    QVERIFY(b.listen(uniq("j"), registry()));
    a.setOpenFilesProvider([](const QStringList &p) {
        return p.contains(QStringLiteral("/a.md")) ? QStringList{QStringLiteral("/a.md")} : QStringList();
    });
    QSignalSpy spyA(&a, &SingleInstance::messageReceived);
    QSignalSpy spyB(&b, &SingleInstance::messageReceived);
    auto done = std::async(std::launch::async, [&] {
        return SingleInstance::deliverPaths({QStringLiteral("/a.md"), QStringLiteral("/b.md")},
                                            nullptr, registry(), 3000);
    });
    QVERIFY(spyA.wait(5000));
    QVERIFY(spyB.count() > 0 || spyB.wait(5000));
    QVERIFY(done.get());
    QCOMPARE(spyA.first().first().value<SingleInstance::Message>().args,
             QStringList{QStringLiteral("/a.md")});
    QCOMPARE(spyB.first().first().value<SingleInstance::Message>().args,
             QStringList{QStringLiteral("/b.md")});
}

void TestSingleInstance::nothingOpenGoesToTheLatest()
{
    SingleInstance a, b;
    QVERIFY(a.listen(uniq("k"), registry()));
    QVERIFY(b.listen(uniq("l"), registry()));
    QSignalSpy spyA(&a, &SingleInstance::messageReceived);
    QSignalSpy spyB(&b, &SingleInstance::messageReceived);
    auto done = std::async(std::launch::async, [&] {
        return SingleInstance::deliverPaths({QStringLiteral("/n.md")}, nullptr, registry(), 3000);
    });
    QVERIFY(spyB.wait(5000));
    QVERIFY(done.get());
    QCOMPARE(spyA.count(), 0);
}

void TestSingleInstance::noInstancesLeavesThePathsToTheCaller()
{
    QStringList leftover;
    QVERIFY(!SingleInstance::deliverPaths({QStringLiteral("/x.md"), QStringLiteral("/y.md")},
                                          &leftover, registry(), 200));
    QCOMPARE(leftover, (QStringList{QStringLiteral("/x.md"), QStringLiteral("/y.md")}));
}

void TestSingleInstance::asyncSendDoesNotBlockAndDelivers()
{
    SingleInstance server;
    QVERIFY(server.listen(uniq("m"), registry()));
    QSignalSpy spy(&server, &SingleInstance::messageReceived);
    QElapsedTimer t;
    t.start();
    SingleInstance::sendAsync(server.name(), {SingleInstance::kAdopted, {QStringLiteral("/q.md")}});
    QVERIFY(t.elapsed() < 100);  // vuelve ya, sin esperar al servidor (que está en ESTE hilo)
    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.first().first().value<SingleInstance::Message>().args,
             QStringList{QStringLiteral("/q.md")});
}

void TestSingleInstance::hungInstancesDoNotMultiplyTheWait()
{
    // Dos instancias que aceptan la conexión pero no contestan (su bucle no corre
    // mientras este hilo duerme): el reparto del presupuesto acota la espera total.
    SingleInstance a, b;
    QVERIFY(a.listen(uniq("n"), registry()));
    QVERIFY(b.listen(uniq("o"), registry()));
    QElapsedTimer t;
    t.start();
    auto done = std::async(std::launch::async, [&] {
        QStringList leftover;
        const bool ok = SingleInstance::deliverPaths({QStringLiteral("/z.md")}, &leftover,
                                                     registry(), 800);
        return std::make_pair(ok, t.elapsed());
    });
    QTest::qSleep(2500);  // el hilo principal no atiende a nadie
    const auto [ok, elapsed] = done.get();
    Q_UNUSED(ok)
    // Con 2 instancias a 1,5 s por paso eran >4 s; ahora ronda el presupuesto.
    QVERIFY2(elapsed < 1800, qPrintable(QString::number(elapsed)));
}

QTEST_MAIN(TestSingleInstance)
#include "tst_singleinstance.moc"
