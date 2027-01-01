/// \file
/// \brief Implementación de RecoveryManager: persistencia del borrador en AppDataLocation.

#include "recoverymanager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringConverter>
#include <QTextStream>
#include <QUuid>

namespace {
// En lugar de la ruta, que siempre es absoluta: no se puede confundir con ninguna.
constexpr char kUntitledTextMark[] = "text/plain";
// Detrás de la ruta: el borrador lleva el documento entero, con sus metadatos. Las versiones que no los
// guardaban no ponían el salto de línea, y al leerlo no hacen caso de él.
constexpr QLatin1Char kWholeMark('\n');
}  // namespace

RecoveryManager::RecoveryManager(QObject *parent)
    : QObject(parent)
    , m_slot(QUuid::createUuid().toString(QUuid::WithoutBraces))  // único por pestaña
{
}

QString RecoveryManager::baseDir()
{
    // AppDataLocation: ~/.local/share/md-editor en Linux. En tests, QStandardPaths
    // en modo de prueba lo redirige a un directorio temporal.
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString RecoveryManager::draftFilePath() const
{
    return baseDir() + QStringLiteral("/recovery-draft-") + m_slot + QStringLiteral(".md");
}

QString RecoveryManager::metaFilePath() const
{
    return baseDir() + QStringLiteral("/recovery-draft-") + m_slot + QStringLiteral(".path");
}

QList<RecoveryManager::Draft> RecoveryManager::leftoverDrafts()
{
    QList<Draft> drafts;
    const QString dir = baseDir();
    if (dir.isEmpty())
        return drafts;
    // recovery-draft-<uuid>.md (por pestaña) y el antiguo recovery-draft.md (de una
    // versión previa con borrador único); el patrón cubre ambos.
    const QStringList names = QDir(dir).entryList(
        {QStringLiteral("recovery-draft*.md")}, QDir::Files, QDir::Time);
    for (const QString &name : names) {
        Draft d;
        d.bodyFile = dir + QLatin1Char('/') + name;
        d.metaFile = d.bodyFile;
        d.metaFile.chop(3);  // ".md"
        d.metaFile += QStringLiteral(".path");
        d.body = readFile(d.bodyFile);
        d.originalPath = readMeta(d.metaFile, &d.untitledText, &d.whole);
        d.timestamp = QFileInfo(d.bodyFile).lastModified();
        const QFileInfo original(d.originalPath);
        d.outdated = !d.originalPath.isEmpty() && original.exists()
                     && original.lastModified() > d.timestamp;
        drafts.append(d);
    }
    return drafts;
}

void RecoveryManager::removeDraft(const Draft &draft)
{
    QFile::remove(draft.bodyFile);
    QFile::remove(draft.metaFile);
}

bool RecoveryManager::hasDraft() const
{
    return QFileInfo::exists(draftFilePath());
}

bool RecoveryManager::saveDraft(const QString &originalPath, const QString &body,
                                bool untitledText)
{
    const QString dir = baseDir();
    if (dir.isEmpty())
        return false;
    QDir().mkpath(dir);
    // El cuerpo primero: si fallara, no dejamos metadatos huérfanos. La meta se
    // escribe después para que hasDraft (que mira el cuerpo) sea consistente.
    return writeFile(draftFilePath(), body)
           && writeFile(metaFilePath(), (originalPath.isEmpty() && untitledText
                                             ? QString::fromLatin1(kUntitledTextMark)
                                             : originalPath) + kWholeMark);
}

void RecoveryManager::clearDraft()
{
    QFile::remove(draftFilePath());
    QFile::remove(metaFilePath());
}

QString RecoveryManager::draftBody() const
{
    return readFile(draftFilePath());
}

QString RecoveryManager::draftOriginalPath() const
{
    bool untitledText = false;
    bool whole = false;
    return readMeta(metaFilePath(), &untitledText, &whole);
}

bool RecoveryManager::draftIsUntitledText() const
{
    bool untitledText = false;
    bool whole = false;
    readMeta(metaFilePath(), &untitledText, &whole);
    return untitledText;
}

bool RecoveryManager::draftIsWhole() const
{
    bool untitledText = false;
    bool whole = false;
    readMeta(metaFilePath(), &untitledText, &whole);
    return whole;
}

QString RecoveryManager::readMeta(const QString &path, bool *untitledText, bool *whole)
{
    // La meta lleva la ruta en una sola línea; recortamos el salto final.
    QString original = readFile(path);
    *whole = original.endsWith(kWholeMark);
    while (original.endsWith(QLatin1Char('\n')) || original.endsWith(QLatin1Char('\r')))
        original.chop(1);
    *untitledText = original == QLatin1String(kUntitledTextMark);
    return *untitledText ? QString() : original;
}

QDateTime RecoveryManager::draftTimestamp() const
{
    return QFileInfo(draftFilePath()).lastModified();
}

QString RecoveryManager::readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    return in.readAll();
}

bool RecoveryManager::writeFile(const QString &path, const QString &text)
{
    // QSaveFile: escritura atómica (temporal + rename). Si el volcado falla a
    // medias (disco lleno, corte de energía), el borrador ANTERIOR se conserva
    // íntegro en vez de quedar truncado, y devolvemos false para no escribir la
    // meta sobre un cuerpo corrupto.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return false;
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << text;
    out.flush();
    return out.status() == QTextStream::Ok && file.commit();
}
