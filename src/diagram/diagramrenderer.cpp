/// \file
/// \brief Implementación del render asíncrono de diagramas vía QProcess (plantuml/mmdc).

#include "diagramrenderer.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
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
    if (source.contains(QStringLiteral("@start")))
        return source;
    return QStringLiteral("@startuml\n") + source + QStringLiteral("\n@enduml\n");
}

}  // namespace

DiagramRenderer::DiagramRenderer(QObject *parent) : QObject(parent) {}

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

void DiagramRenderer::render(mddiagram::Kind kind, const QString &source)
{
    if (kind == mddiagram::Kind::None)
        return;
    const QString key = cacheKey(kind, source);
    const auto cached = m_cache.constFind(key);
    if (cached != m_cache.constEnd()) {
        emit rendered(kind, source, cached.value());
        return;
    }
    if (m_inFlight.contains(key))
        return;  // ya en curso: el resultado llegará por la señal
    if (toolPath(kind).isEmpty()) {
        emit failed(kind, source, tr("herramienta no encontrada"));
        return;
    }
    m_inFlight.insert(key);
    if (kind == mddiagram::Kind::PlantUml)
        startPlantUml(key, source);
    else
        startMermaid(key, source);
}

void DiagramRenderer::run(mddiagram::Kind kind, const QString &key, const QString &source,
                          const QStringList &arguments, const QByteArray &input,
                          const std::function<QImage(QProcess *)> &result)
{
    auto *proc = new QProcess(this);
    // Un proceso que crashea emite AMBAS señales (errorOccurred + finished), y uno al que se
    // mata por tardar, también: `done` garantiza un solo `failed`/`rendered`.
    auto done = std::make_shared<bool>(false);
    const auto fail = [this, done, key, kind, source](const QString &error) {
        if (*done)
            return;
        *done = true;
        m_inFlight.remove(key);
        emit failed(kind, source, error);
    };
    connect(proc, &QProcess::errorOccurred, this, [proc, fail](QProcess::ProcessError error) {
        fail(proc->errorString());
        if (error == QProcess::FailedToStart)
            proc->deleteLater();  // no habrá `finished`
    });
    connect(proc, &QProcess::finished, this,
            [this, proc, done, fail, result, key, kind, source](int code) {
                const QImage image = code == 0 && !*done ? result(proc) : QImage();
                if (image.isNull()) {
                    fail(QString::fromUtf8(proc->readAllStandardError()));
                } else {
                    *done = true;
                    m_inFlight.remove(key);
                    m_cache.insert(key, image);
                    emit rendered(kind, source, image);
                }
                proc->deleteLater();
            });
    // Una herramienta colgada dejaría el diagrama «en curso» para siempre, sin aviso y sin
    // volver a intentarlo.
    QTimer::singleShot(m_timeout, proc, [this, proc, fail] {
        fail(tr("sin respuesta en %1 s").arg(m_timeout / 1000));
        proc->kill();
    });
    proc->start(toolPath(kind), arguments);
    proc->write(input);
    proc->closeWriteChannel();
}

void DiagramRenderer::startPlantUml(const QString &key, const QString &source)
{
    // -pipe: lee la fuente de stdin y escribe el PNG en stdout.
    run(mddiagram::Kind::PlantUml, key, source,
        {QStringLiteral("-tpng"), QStringLiteral("-pipe"), QStringLiteral("-charset"),
         QStringLiteral("UTF-8")},
        wrapPlantUml(source).toUtf8(), [](QProcess *proc) {
            return QImage::fromData(proc->readAllStandardOutput(), "PNG");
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
    run(kind, key, source,
        {QStringLiteral("-i"), inPath, QStringLiteral("-o"), outPath, QStringLiteral("-b"),
         QStringLiteral("white")},
        QByteArray(), [dir, outPath](QProcess *) { return QImage(outPath, "PNG"); });
}
