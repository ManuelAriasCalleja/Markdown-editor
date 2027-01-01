/// \file
/// \brief Implementación del render asíncrono de diagramas vía QProcess (plantuml/mmdc).

#include "diagramrenderer.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>

#include <memory>

namespace {

QString toolName(mddiagram::Kind kind)
{
    switch (kind) {
    case mddiagram::Kind::PlantUml: return QStringLiteral("plantuml");
    case mddiagram::Kind::Mermaid:  return QStringLiteral("mmdc");
    case mddiagram::Kind::None:     break;
    }
    return QString();
}

QString cacheKey(mddiagram::Kind kind, const QString &source)
{
    QCryptographicHash h(QCryptographicHash::Sha1);
    h.addData(QByteArray::number(static_cast<int>(kind)));
    h.addData(source.toUtf8());
    return QString::fromLatin1(h.result().toHex());
}

// PlantUML necesita los delimitadores @startuml/@enduml; muchos bloques de
// Markdown los omiten, así que los añadimos si faltan.
QString wrapPlantUml(const QString &source)
{
    // Lo que sigue a `@startuml` es el nombre del archivo que escribiría, en cualquier carpeta.
    static const QRegularExpression name(QStringLiteral("(@start[a-z]+)[^\\n]*"),
                                         QRegularExpression::CaseInsensitiveOption);
    if (source.contains(name))
        return QString(source).replace(name, QStringLiteral("\\1"));
    return QStringLiteral("@startuml\n") + source + QStringLiteral("\n@enduml\n");
}

constexpr int kMaxProcesses = 2;
constexpr int kCacheKiB = 64 * 1024;
constexpr int kGraceMs = 3000;

// Entorno de PlantUML. Las versiones nuevas tienen un modo sin acceso a nada; a las que no lo
// conocen se les da un proxy que no existe, y lo demás lo mira `opensOtherFiles`. De las imágenes
// de un `digraph` se encarga Graphviz, que con SERVER_NAME no abre ninguna.
QProcessEnvironment plantUmlEnvironment()
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("PLANTUML_SECURITY_PROFILE"), QStringLiteral("SANDBOX"));
    env.insert(QStringLiteral("SERVER_NAME"), QStringLiteral("md-editor"));
    const QString name = QStringLiteral("JAVA_TOOL_OPTIONS");
    QString options = env.value(name);
    for (const char *scheme : {"http", "https", "ftp"})
        options += QStringLiteral(" -D%1.proxyHost=127.0.0.1 -D%1.proxyPort=1")
                       .arg(QLatin1String(scheme));
    options += QStringLiteral(" -Dhttp.nonProxyHosts= -Dftp.nonProxyHosts=");
    env.insert(name, options.trimmed());
    return env;
}

}  // namespace

DiagramRenderer::DiagramRenderer(QObject *parent) : QObject(parent), m_cache(kCacheKiB) {}

DiagramRenderer::~DiagramRenderer()
{
    for (const Running &running : std::as_const(m_running))
        stop(running);
}

QString DiagramRenderer::toolPath(mddiagram::Kind kind)
{
    const QString name = toolName(kind);
    if (name.isEmpty())
        return QString();
    return QStandardPaths::findExecutable(name);
}

bool DiagramRenderer::isAvailable(mddiagram::Kind kind)
{
    return !toolPath(kind).isEmpty();
}

QString DiagramRenderer::citesOthers()
{
    return tr("cita otros archivos o direcciones de Internet, que la vista previa no abre");
}

void DiagramRenderer::render(mddiagram::Kind kind, const QString &source)
{
    if (kind == mddiagram::Kind::None)
        return;
    const QString key = cacheKey(kind, source);
    if (const QImage *cached = m_cache.object(key)) {
        emit rendered(kind, source, QImage(*cached));
        return;
    }
    if (m_inFlight.contains(key))
        return;  // ya en curso: el resultado llegará por la señal
    if (toolPath(kind).isEmpty()) {
        emit failed(kind, source, tr("herramienta no encontrada"));
        return;
    }
    if (mddiagram::opensOtherFiles(kind, source)) {
        emit failed(kind, source, citesOthers());
        return;
    }
    m_inFlight.insert(key);
    m_queue.append({kind, key, source});
    startNext();
}

void DiagramRenderer::startNext()
{
    while (!m_queue.isEmpty() && m_running.size() < kMaxProcesses) {
        const Job job = m_queue.takeFirst();
        if (job.kind == mddiagram::Kind::PlantUml)
            startPlantUml(job.key, job.source);
        else
            startMermaid(job.key, job.source);
    }
}

void DiagramRenderer::keepOnly(const QSet<QString> &sources)
{
    m_queue.removeIf([&](const Job &job) {
        if (sources.contains(job.source))
            return false;
        m_inFlight.remove(job.key);
        return true;
    });
    for (qsizetype i = m_running.size() - 1; i >= 0; --i) {
        if (sources.contains(m_running.at(i).source))
            continue;
        const Running running = m_running.takeAt(i);
        m_inFlight.remove(running.key);
        stop(running);
    }
    startNext();
}

void DiagramRenderer::stop(const Running &running)
{
    delete running.timeout;
    QProcess *const process = running.process;
    disconnect(process, nullptr, this, nullptr);
    if (process->state() == QProcess::NotRunning) {
        process->deleteLater();
        return;
    }
    // Se le pide que acabe: matado sin más, mmdc deja abierto el navegador que ha lanzado. Por lo
    // mismo no puede ser hijo de nadie, porque el destructor de QProcess lo mata; si el programa
    // se está cerrando, acaba él solo.
    process->setParent(nullptr);
    connect(process, &QProcess::finished, process, &QObject::deleteLater);
    QTimer::singleShot(kGraceMs, process, &QProcess::kill);
    process->terminate();
}

void DiagramRenderer::settle(mddiagram::Kind kind, const QString &key, const QString &source,
                             const QImage &image, const QString &error)
{
    m_inFlight.remove(key);
    if (image.isNull()) {
        emit failed(kind, source, error);
        return;
    }
    // Una mayor que la caché entera no cabría, y se dibujaría otra vez cada vez.
    m_cache.insert(key, new QImage(image),
                   int(qBound(qsizetype(1), image.sizeInBytes() / 1024, qsizetype(kCacheKiB))));
    emit rendered(kind, source, image);
}

void DiagramRenderer::run(mddiagram::Kind kind, const QString &key, const QString &source,
                          const QStringList &arguments, const QByteArray &input,
                          const std::function<void(QProcess *)> &done)
{
    auto *proc = new QProcess(this);
    auto *timeout = new QTimer(proc);
    m_running.append({proc, timeout, source, key});
    // Un proceso que crashea emite AMBAS señales (errorOccurred + finished): solo cuenta la
    // primera, la que lo quita de los que están en curso.
    const auto isFirst = [this, proc] {
        return m_running.removeIf([proc](const Running &r) { return r.process == proc; }) > 0;
    };
    const auto fail = [this, isFirst, key, kind, source](const QString &error) {
        if (!isFirst())
            return;
        settle(kind, key, source, QImage(), error);
        startNext();
    };
    connect(proc, &QProcess::errorOccurred, this, [proc, fail](QProcess::ProcessError error) {
        fail(proc->errorString());
        if (error == QProcess::FailedToStart)
            proc->deleteLater();  // no habrá `finished`
    });
    connect(proc, &QProcess::finished, this, [this, proc, isFirst, done] {
        proc->deleteLater();
        if (!isFirst())
            return;
        done(proc);
        startNext();
    });
    // Una herramienta colgada dejaría el diagrama «en curso» para siempre, sin aviso y sin
    // volver a intentarlo.
    connect(timeout, &QTimer::timeout, this, [this, proc, timeout, fail] {
        stop({proc, nullptr, QString(), QString()});
        timeout->stop();
        fail(tr("sin respuesta en %1 s").arg(m_timeout / 1000));
    });
    timeout->setSingleShot(true);
    timeout->start(m_timeout);
    if (kind == mddiagram::Kind::PlantUml) {
        QProcessEnvironment env = plantUmlEnvironment();
        if (arguments.first() == QLatin1String("-preproc"))  // tiene que leer su archivo
            env.remove(QStringLiteral("PLANTUML_SECURITY_PROFILE"));
        proc->setProcessEnvironment(env);
    }
    proc->start(toolPath(kind), arguments);
    proc->write(input);
    proc->closeWriteChannel();
}

void DiagramRenderer::startPlantUml(const QString &key, const QString &source)
{
    if (!mddiagram::usesPreprocessor(source) || m_plantUmlHasSandbox.value_or(false)) {
        drawPlantUml(key, source, source);
        return;
    }
    if (m_plantUmlHasSandbox) {
        expandPlantUml(key, source);
        return;
    }
    // «PlantUML version 1.2020.02 (…)». El modo sin acceso a nada llegó a lo largo de 2020.
    run(mddiagram::Kind::PlantUml, key, source, {QStringLiteral("-version")}, QByteArray(),
        [this, key, source](QProcess *proc) {
            static const QRegularExpression year(QStringLiteral("\\bversion \\S*?\\b(20\\d\\d)\\."));
            m_plantUmlHasSandbox =
                year.match(QString::fromUtf8(proc->readAllStandardOutput())).captured(1).toInt() > 2020;
            startPlantUml(key, source);
        });
}

void DiagramRenderer::drawPlantUml(const QString &key, const QString &source, const QString &text)
{
    // -pipe: lee la fuente de stdin y escribe el PNG en stdout.
    const auto kind = mddiagram::Kind::PlantUml;
    run(kind, key, source,
        {QStringLiteral("-tpng"), QStringLiteral("-pipe"), QStringLiteral("-charset"),
         QStringLiteral("UTF-8")},
        wrapPlantUml(text).toUtf8(), [this, kind, key, source, text](QProcess *proc) {
            QString error = QString::fromUtf8(proc->readAllStandardError());
            if (text != source)  // la línea que dice no es la que ha escrito el usuario
                error.replace(QRegularExpression(QStringLiteral("^ERROR\\n\\d+")),
                              QStringLiteral("ERROR\n0"));
            settle(kind, key, source,
                   proc->exitCode() == 0
                       ? QImage::fromData(proc->readAllStandardOutput(), "PNG") : QImage(),
                   error);
        });
}

// Con una versión que no se sabe contener, las macros se expanden antes y se mira (y se dibuja) lo
// que sale de ellas.
void DiagramRenderer::expandPlantUml(const QString &key, const QString &source)
{
    const auto kind = mddiagram::Kind::PlantUml;
    const auto dir = std::make_shared<QTemporaryDir>();
    const QString path = dir->filePath(QStringLiteral("in.puml"));
    QFile in(path);
    if (!dir->isValid() || !in.open(QIODevice::WriteOnly)) {
        settle(kind, key, source, QImage(), dir->isValid() ? tr("no se pudo escribir la fuente")
                                                 : tr("no se pudo crear un directorio temporal"));
        return;
    }
    in.write(wrapPlantUml(source).toUtf8());
    in.close();
    run(kind, key, source,
        {QStringLiteral("-preproc"), QStringLiteral("-charset"), QStringLiteral("UTF-8"), path},
        QByteArray(), [this, kind, key, source, dir](QProcess *) {
            QFile out(dir->filePath(QStringLiteral("in.preproc")));
            const QString text = out.open(QIODevice::ReadOnly) ? QString::fromUtf8(out.readAll())
                                                               : QString();
            if (!text.contains(QLatin1String("@end"))) {
                // Hay un error en las macros. Al dibujarlo lo dice, pero la imagen no vale: nadie
                // ha mirado qué lleva.
                run(kind, key, source, {QStringLiteral("-tpng"), QStringLiteral("-pipe"),
                                        QStringLiteral("-charset"), QStringLiteral("UTF-8")},
                    wrapPlantUml(source).toUtf8(), [this, kind, key, source](QProcess *proc) {
                        settle(kind, key, source, QImage(),
                               QString::fromUtf8(proc->readAllStandardError()));
                    });
            } else if (mddiagram::opensOtherFiles(kind, text) || mddiagram::usesPreprocessor(text)) {
                settle(kind, key, source, QImage(), citesOthers());
            } else {
                drawPlantUml(key, source, text);
            }
        });
}

void DiagramRenderer::startMermaid(const QString &key, const QString &source)
{
    const auto kind = mddiagram::Kind::Mermaid;
    // mmdc trabaja con ficheros: fuente .mmd de entrada, .png de salida. La carpeta vive lo
    // que la función que lee el resultado, es decir, lo que el proceso.
    const auto dir = std::make_shared<QTemporaryDir>();
    const QString inPath = dir->filePath(QStringLiteral("in.mmd"));
    const QString outPath = dir->filePath(QStringLiteral("out.png"));
    QFile in(inPath);
    if (!dir->isValid() || !in.open(QIODevice::WriteOnly)) {
        m_inFlight.remove(key);
        emit failed(kind, source, dir->isValid() ? tr("no se pudo escribir la fuente")
                                                 : tr("no se pudo crear un directorio temporal"));
        return;
    }
    in.write(source.toUtf8());
    in.close();
    // Un Chrome que no encuentra ningún servidor: las imágenes que cite el diagrama no se piden.
    const QString browserPath = dir->filePath(QStringLiteral("browser.json"));
    QFile browser(browserPath);
    if (browser.open(QIODevice::WriteOnly))
        browser.write(R"({"args":["--host-resolver-rules=MAP * ~NOTFOUND"]})");
    browser.close();
    run(kind, key, source,
        {QStringLiteral("-p"), browserPath, QStringLiteral("-i"), inPath, QStringLiteral("-o"), outPath, QStringLiteral("-b"),
         QStringLiteral("white")},
        QByteArray(), [this, dir, outPath, kind, key, source](QProcess *proc) {
            settle(kind, key, source, proc->exitCode() == 0 ? QImage(outPath, "PNG") : QImage(),
                   QString::fromUtf8(proc->readAllStandardError()));
        });
}
