#include <QtTest>

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <filesystem>

#include "diskfile.h"

// Lectura y escritura de archivos enteros: ni se da por bueno lo que se queda a medias, ni se
// deja de poder guardar un archivo que admite escritura.
class TestDiskFile : public QObject
{
    Q_OBJECT

private slots:
    void readsAndWrites();
    void failedReadIsAFailure();
    void pipesAreNotOpened();
    void hardLinksStayTogether();
    void writableFileInAReadOnlyFolder();
    void longNames();
    void readOnlyFilesAreNotReplaced();
    void mountedFile();
    void symbolicLinksAreKept();

private:
    static QByteArray contents(const QString &path)
    {
        QByteArray bytes;
        return mdfile::read(path, &bytes) ? bytes : QByteArray("(no se pudo leer)");
    }
};

void TestDiskFile::readsAndWrites()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    QString error;
    QByteArray bytes("algo");
    QVERIFY(!mdfile::read(path, &bytes, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(bytes.isEmpty());
    QVERIFY(mdfile::write(path, "uno\r\ndos", &error));
    QCOMPARE(contents(path), QByteArray("uno\r\ndos"));
    QVERIFY(mdfile::write(path, "", &error));
    QCOMPARE(contents(path), QByteArray());
    QVERIFY(!mdfile::write(dir.filePath(QStringLiteral("no/a.md")), "x", &error));
}

void TestDiskFile::failedReadIsAFailure()
{
    // Se abre bien y falla al leer, como un disco dañado.
    const QString path = QStringLiteral("/proc/self/mem");
    if (!QFile::exists(path))
        QSKIP("Solo en Linux");
    QByteArray bytes;
    QString error;
    QVERIFY(!mdfile::read(path, &bytes, &error));
    QVERIFY(!error.isEmpty());
}

void TestDiskFile::pipesAreNotOpened()
{
    const QString mkfifo = QStandardPaths::findExecutable(QStringLiteral("mkfifo"));
    if (mkfifo.isEmpty() || QSysInfo::kernelType() == QLatin1String("winnt"))  // el de Git no las hace de verdad
        QSKIP("Sin mkfifo");
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("p.md"));
    QCOMPARE(QProcess::execute(mkfifo, {path}), 0);
    QVERIFY(mdfile::isSpecial(path));
    QByteArray bytes;
    QVERIFY(!mdfile::read(path, &bytes));  // sin comprobarlo, no volvería nunca
    QVERIFY(!mdfile::isSpecial(dir.path()));
    QVERIFY(!mdfile::isSpecial(dir.filePath(QStringLiteral("no"))));
}

void TestDiskFile::hardLinksStayTogether()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    const QString other = dir.filePath(QStringLiteral("b.md"));
    QVERIFY(mdfile::write(path, "un texto más largo"));
    std::error_code failure;
    std::filesystem::create_hard_link(QFileInfo(path).filesystemFilePath(),
                                      QFileInfo(other).filesystemFilePath(), failure);
    if (failure)
        QSKIP("Sin enlaces duros en esta carpeta");
    QVERIFY(mdfile::write(path, "corto"));
    QCOMPARE(contents(path), QByteArray("corto"));
    QCOMPARE(contents(other), QByteArray("corto"));
}

void TestDiskFile::writableFileInAReadOnlyFolder()
{
    QTemporaryDir dir;
    const QString folder = dir.filePath(QStringLiteral("ro"));
    QVERIFY(QDir().mkpath(folder));
    const QString path = folder + QStringLiteral("/a.md");
    QVERIFY(mdfile::write(path, "antes, y bastante más largo"));
    QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
    const bool writable = QFileInfo(folder).isWritable();
    QString error;
    const bool ok = mdfile::write(path, "después", &error);
    QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                      | QFileDevice::ExeOwner);  // que se pueda borrar
    if (writable)
        QSKIP("Se ejecuta como root: los permisos no impiden escribir");
    QVERIFY2(ok, qPrintable(error));
    QCOMPARE(contents(path), QByteArray("después"));
}

void TestDiskFile::longNames()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QString(124, QChar(u'ж')) + QStringLiteral(".md"));  // 251 bytes
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        QSKIP("El sistema de archivos no admite nombres tan largos");
    file.close();
    QVERIFY(file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner));
    const auto permissions = QFileInfo(path).permissions();
    QString error;
    QVERIFY2(mdfile::write(path, "texto", &error), qPrintable(error));
    QCOMPARE(contents(path), QByteArray("texto"));
    QCOMPARE(QFileInfo(path).permissions(), permissions);
    QVERIFY(!mdfile::write(dir.filePath(QString(300, QLatin1Char('x'))), "texto", &error));
    // Y no queda ningún temporal.
    QCOMPARE(QDir(dir.path()).entryList(QDir::Files | QDir::Hidden).size(), 1);
}

void TestDiskFile::readOnlyFilesAreNotReplaced()
{
    QTemporaryDir dir;
    for (const int length : {5, 210}) {
        const QString path = dir.filePath(QString(length, QLatin1Char('x')) + QStringLiteral(".md"));
        QVERIFY(mdfile::write(path, "antes"));
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner));
        if (QFileInfo(path).isWritable())
            QSKIP("Se ejecuta como root: los permisos no impiden escribir");
        QString error;
        QVERIFY(!mdfile::write(path, "después", &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(contents(path), QByteArray("antes"));
        QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }
    QCOMPARE(QDir(dir.path()).entryList(QDir::Files | QDir::Hidden).size(), 2);
}

void TestDiskFile::mountedFile()
{
    // Se puede escribir en él, pero no poner otro en su sitio.
    const QString mount = QStandardPaths::findExecutable(QStringLiteral("mount"));
    const QString umount = QStandardPaths::findExecutable(QStringLiteral("umount"));
    if (mount.isEmpty() || umount.isEmpty())
        QSKIP("Sin mount");
    QTemporaryDir dir;
    const QString source = dir.filePath(QStringLiteral("origen"));
    QVERIFY(mdfile::write(source, "antes, y bastante más largo"));
    for (const int length : {5, 210}) {
        const QString path = dir.filePath(QString(length, QLatin1Char('m')) + QStringLiteral(".md"));
        QVERIFY(mdfile::write(path, "tapado"));
        QProcess process;
        process.start(mount, {QStringLiteral("--bind"), source, path});
        if (!process.waitForFinished() || process.exitCode() != 0)
            QSKIP("Sin permiso para montar");
        QString error;
        const QByteArray content = QByteArray("nuevo ") + QByteArray::number(length);
        const bool ok = mdfile::write(path, content, &error);
        const QByteArray mounted = contents(path);
        QCOMPARE(QProcess::execute(umount, {path}), 0);
        QVERIFY2(ok, qPrintable(error));
        QCOMPARE(mounted, content);
        QCOMPARE(contents(source), content);
    }
    QCOMPARE(QDir(dir.path()).entryList(QDir::Files | QDir::Hidden).size(), 3);
}

void TestDiskFile::symbolicLinksAreKept()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("a.md"));
    const QString link = dir.filePath(QStringLiteral("enlace.md"));
    QVERIFY(mdfile::write(path, "uno"));
    if (!QFile::link(path, link) || !QFileInfo(link).isSymbolicLink())
        QSKIP("Sin enlaces simbólicos");
    QVERIFY(mdfile::write(link, "dos"));
    QVERIFY(QFileInfo(link).isSymbolicLink());
    QCOMPARE(contents(path), QByteArray("dos"));
}

QTEST_GUILESS_MAIN(TestDiskFile)
#include "tst_diskfile.moc"
