/// \file
/// \brief Implementación de la lectura y escritura de archivos enteros.

#include "diskfile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QUuid>

#include <filesystem>
#include <system_error>

namespace mdfile {

namespace {

bool fail(QString *error, const QString &reason)
{
    if (error)
        *error = reason;
    return false;
}

/// Cómo ha acabado una escritura con temporal. `NotReplaced`: el contenido nuevo cabía, pero el
/// sistema no deja poner otro archivo en el sitio del que había.
enum class Saved { Yes, No, NotReplaced };

Saved saveAtomically(const QString &path, const QByteArray &bytes, QString *error)
{
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit())
        return Saved::Yes;
    fail(error, file.errorString());
    return file.error() == QFileDevice::RenameError ? Saved::NotReplaced : Saved::No;
}

bool writeInPlace(const QString &path, const QByteArray &bytes, QString *error)
{
    QByteArray before;
    const bool restorable = read(path, &before);
    QFile file(path);
    // Sin truncarlo: el sitio que ya ocupa sigue siendo suyo, y con el disco lleno se puede
    // volver a poner lo que había.
    if (!file.open(QIODevice::ReadWrite | QIODevice::ExistingOnly | QIODevice::Unbuffered))
        return fail(error, file.errorString());
    const auto put = [&file](const QByteArray &content) {
        return file.seek(0) && file.write(content) == content.size()
               && file.resize(content.size());
    };
    if (put(bytes))
        return true;
    fail(error, file.errorString());
    if (restorable)
        put(before);
    return false;
}

// Para la biblioteca estándar, una ruta de Windows que pase de 260 caracteres necesita el prefijo que Qt
// pone por su cuenta.
std::filesystem::path systemPath(const QFileInfo &file)
{
    QString path = QDir::toNativeSeparators(file.absoluteFilePath());
    if (QDir::separator() != QLatin1Char('\\') || path.startsWith(QLatin1String("\\\\?\\")))
        return file.filesystemFilePath();
    if (path.startsWith(QLatin1String("\\\\")))  // de otro equipo
        path.replace(0, 2, QStringLiteral("\\\\?\\UNC\\"));
    else
        path.prepend(QLatin1String("\\\\?\\"));
    return std::filesystem::path(path.toStdU16String());
}

// QSaveFile le añade siete letras al nombre para el temporal, y con uno muy largo ya no cabe.
Saved saveWithShortTemporary(const QFileInfo &target, const QByteArray &bytes, QString *error)
{
    // Un renombrado pasaría por encima de un archivo protegido: QSaveFile también lo mira.
    if (QFile existing(target.filePath()); target.exists() && !target.isWritable()) {
        const bool opened = existing.open(QIODevice::ReadWrite | QIODevice::ExistingOnly);
        fail(error, opened ? QString() : existing.errorString());
        return Saved::No;
    }
    const QString temporary = target.absolutePath() + QStringLiteral("/.md-editor-")
                              + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (saveAtomically(temporary, bytes, error) != Saved::Yes)
        return Saved::No;
    if (target.exists())
        QFile::setPermissions(temporary, target.permissions());
    std::error_code failure;
    std::filesystem::rename(systemPath(QFileInfo(temporary)), systemPath(target), failure);
    if (!failure)
        return Saved::Yes;
    QFile::remove(temporary);
    fail(error, QString::fromLocal8Bit(failure.message()));
    return Saved::NotReplaced;
}

}  // namespace

bool sameFile(const QString &a, const QString &b)
{
    if (a.isEmpty() || b.isEmpty())
        return false;
    const QFileInfo one(a);
    const QFileInfo other(b);
    if (one.absoluteFilePath() == other.absoluteFilePath())
        return true;
    const QString real = one.canonicalFilePath();  // vacía si no existe
    return !real.isEmpty() && real == other.canonicalFilePath();
}

bool isSpecial(const QString &path)
{
    const QFileInfo info(path);
    // La tubería de una sustitución de procesos no tiene ruta propia en el disco.
    return info.exists() && !info.isFile() && !info.isDir()
           && !info.canonicalFilePath().isEmpty();
}

bool read(const QString &path, QByteArray *bytes, QString *error)
{
    bytes->clear();
    if (isSpecial(path))
        return fail(error, QString());
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return fail(error, file.errorString());
    QByteArray content = file.readAll();
    if (file.error() != QFileDevice::NoError)  // readAll() devuelve lo que haya podido leer
        return fail(error, file.errorString());
    *bytes = std::move(content);
    return true;
}

bool write(const QString &path, const QByteArray &bytes, QString *error)
{
    const QFileInfo named(path);
    const QFileInfo target(named.exists() ? named.canonicalFilePath() : path);
    const bool editable = target.isFile() && target.isWritable();
    if (editable) {
        std::error_code unknown;
        const auto links = std::filesystem::hard_link_count(target.filesystemFilePath(), unknown);
        if ((!unknown && links > 1) || !QFileInfo(target.absolutePath()).isWritable())
            return writeInPlace(target.filePath(), bytes, error);
    }
    constexpr qsizetype kLongName = 200;  // el límite habitual es de 255 bytes
    const Saved saved = QFile::encodeName(target.fileName()).size() > kLongName
                            ? saveWithShortTemporary(target, bytes, error)
                            : saveAtomically(path, bytes, error);
    // Un archivo montado suelto, o el de otro usuario en una carpeta con «sticky bit».
    if (saved == Saved::NotReplaced && editable)
        return writeInPlace(target.filePath(), bytes, error);
    return saved == Saved::Yes;
}

}  // namespace mdfile
