/// \file
/// \brief Implementación de la descarga de diccionarios a la carpeta del usuario.

#include "dictionaryinstaller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QUrl>

#include "spellchecker.h"
#include "spellscan.h"

DictionaryInstaller::DictionaryInstaller(QObject *parent)
    : QObject(parent)
    , m_net(new QNetworkAccessManager(this))
{
}

bool DictionaryInstaller::canInstall(const QString &lang)
{
    return !mdspell::dictionaryUrls(lang).first.isEmpty();
}

void DictionaryInstaller::fetch(const QString &url,
                                const std::function<void(const QByteArray &)> &done)
{
    QNetworkRequest request{QUrl(url)};
    // Sin límite, una conexión que se queda muda dejaba la descarga en curso para siempre.
    request.setTransferTimeout(m_timeout);
    QNetworkReply *const reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, done] {
        reply->deleteLater();
        if (reply->error() == QNetworkReply::NoError) {
            done(reply->readAll());
            return;
        }
        m_busy = false;
        // Nadie más la cancela, así que es que ha vencido el plazo.
        emit finished(false, reply->error() == QNetworkReply::OperationCanceledError
                                 ? QCoreApplication::translate(
                                       "DiagramRenderer", "sin respuesta en %1 s")
                                       .arg(m_timeout / 1000)
                                 : reply->errorString());
    });
}

void DictionaryInstaller::install(const QString &lang)
{
    if (m_busy)
        return;
    const auto urls = mdspell::dictionaryUrls(lang);
    if (urls.first.isEmpty()) {
        emit finished(false, tr("No hay descarga disponible para ese idioma."));
        return;
    }
    m_busy = true;

    // Se piden los dos y se guardan al final, juntos: un .dic sin su .aff no es
    // un diccionario y el motor lo ignoraría sin decir por qué.
    const QString name = mdspell::downloadName(lang);
    fetch(urls.first, [this, urls, name](const QByteArray &aff) {
        fetch(urls.second, [this, name, aff](const QByteArray &dic) {
            m_busy = false;
            QString error;
            const bool saved = save(name, aff, dic, &error);
            emit finished(saved, error);
        });
    });
}

bool DictionaryInstaller::save(const QString &name, const QByteArray &aff, const QByteArray &dic,
                               QString *error)
{
    const QString dir = SpellChecker::userDictionaryDir();
    if (!QDir().mkpath(dir)) {
        *error = tr("No se pudo crear la carpeta %1.").arg(dir);
        return false;
    }
    // Con el disco lleno, write() escribe lo que cabe y no da error: a su sitio solo pasa lo que
    // se ha escrito entero.
    const QString base = dir + QLatin1Char('/') + name;
    QSaveFile affFile(base + QStringLiteral(".aff"));
    QSaveFile dicFile(base + QStringLiteral(".dic"));
    const auto write = [](QSaveFile &file, const QByteArray &bytes) {
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size()
               && file.flush();
    };
    if (write(affFile, aff) && write(dicFile, dic) && affFile.commit()) {
        if (dicFile.commit())
            return true;
        QFile::remove(affFile.fileName());
    }
    *error = tr("No se pudo escribir en %1.").arg(dir);
    return false;
}
