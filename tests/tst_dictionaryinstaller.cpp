#include <QtTest>

#include <QNetworkProxy>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>

#include "dictionaryinstaller.h"
#include "spellchecker.h"

// La descarga de diccionarios, sin salir a la red.
class TestDictionaryInstaller : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void savesBothOrNone();
    void silentConnectionEnds();
};

void TestDictionaryInstaller::savesBothOrNone()
{
    const QDir dir(SpellChecker::userDictionaryDir());
    const auto remove = [&dir] {
        QFile::remove(dir.filePath("qz.aff"));
        QFile::remove(dir.filePath("qz.dic"));
        dir.rmdir("qz.dic");
    };
    remove();
    QString error;
    QVERIFY(DictionaryInstaller::save("qz", "SET UTF-8\n", "1\nuna\n", &error));
    QVERIFY(error.isEmpty());
    QVERIFY(SpellChecker::availableLanguages().contains("qz")
            || !SpellChecker::isEngineAvailable());
    remove();
    // El segundo no se puede escribir: no se queda el primero.
    QVERIFY(dir.mkpath("qz.dic"));
    QVERIFY(!DictionaryInstaller::save("qz", "SET UTF-8\n", "1\nuna\n", &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFile::exists(dir.filePath("qz.aff")));
    remove();
    QCOMPARE(dir.entryList({"qz*"}), QStringList());
}

void TestDictionaryInstaller::silentConnectionEnds()
{
    // Acepta la conexión y no contesta, como una red caída a medias.
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    QNetworkProxy::setApplicationProxy(
        QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", server.serverPort()));
    DictionaryInstaller installer;
    installer.setTimeout(300);
    QSignalSpy finished(&installer, &DictionaryInstaller::finished);
    installer.install("es");
    QVERIFY(finished.wait(10000));
    QVERIFY(!finished.takeFirst().at(0).toBool());
    installer.install("de");  // y se puede volver a pedir
    QVERIFY(finished.wait(10000));
    QVERIFY(server.hasPendingConnections());
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
}

QTEST_MAIN(TestDictionaryInstaller)
#include "tst_dictionaryinstaller.moc"
