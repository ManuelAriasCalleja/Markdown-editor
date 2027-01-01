#ifndef RECOVERYMANAGER_H
#define RECOVERYMANAGER_H

/// \file
/// \brief Borrador de recuperación ante fallos del documento Markdown.

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>

/// \brief Gestiona el borrador de recuperación ante fallos: un volcado del cuerpo
/// Markdown del documento que se reescribe periódicamente mientras hay cambios
/// sin guardar y se borra al guardar o al cerrar limpiamente. Si la aplicación
/// termina de forma anómala, el borrador sobrevive y puede ofrecerse al arrancar.
///
/// El borrador se guarda bajo el directorio de datos de la aplicación
/// (QStandardPaths::AppDataLocation): el cuerpo en un archivo y la ruta del
/// documento original asociado en otro contiguo, de modo que la recuperación es
/// autocontenida (no depende de QSettings). Una ruta original vacía indica un
/// documento sin título.
///
/// **Una instancia por pestaña.** Cada documento abierto tiene su propio
/// RecoveryManager con un *slot* único (`recovery-draft-<uuid>.md`), de modo que
/// con varias pestañas abiertas los borradores no se pisan: si la app cae, todos
/// sobreviven. `leftoverDrafts()` (estático) los enumera al arrancar para
/// ofrecer recuperar **todos** los documentos con cambios, no solo el último.
class RecoveryManager : public QObject
{
    Q_OBJECT

public:
    explicit RecoveryManager(QObject *parent = nullptr);

    /// \brief ¿Existe un borrador recuperable de esta instancia?
    bool hasDraft() const;

    /// \brief Escribe/actualiza el borrador con el cuerpo Markdown dado y la ruta del
    /// documento original asociado ("" = sin título). `untitledText` marca un documento
    /// de texto plano sin título: sin ruta de la que deducirlo, se recuperaría como
    /// Markdown. Devuelve false si no se ha podido escribir.
    bool saveDraft(const QString &originalPath, const QString &body,
                   bool untitledText = false);

    /// \brief Borra el borrador (no falla si no existe).
    void clearDraft();

    /// \brief Contenido del borrador, o "" si no hay.
    QString draftBody() const;
    /// \brief Ruta del documento original asociado, o "" (sin título / sin borrador).
    QString draftOriginalPath() const;
    /// \brief ¿El borrador es un texto plano sin título?
    bool draftIsUntitledText() const;
    /// \brief ¿Lleva el documento entero? (ver Draft::whole)
    bool draftIsWhole() const;
    /// \brief Momento del último guardado del borrador (para informar al recuperar).
    QDateTime draftTimestamp() const;

    /// \brief Un borrador huérfano encontrado al arrancar (de cualquier pestaña/sesión).
    struct Draft
    {
        QString body;          ///< el documento, con sus metadatos delante si los tiene
        QString originalPath;  ///< ruta del archivo asociado ("" = sin título)
        bool untitledText = false;  ///< texto plano sin título (ver saveDraft)
        /// Lleva el documento entero. Uno de una versión anterior, no: le faltan los metadatos.
        bool whole = false;
        QDateTime timestamp;   ///< último guardado del borrador
        /// El archivo se ha guardado después que el borrador: ponérselo encima taparía lo nuevo.
        bool outdated = false;
        QString bodyFile;      ///< ruta del .md del borrador (para borrarlo tras recuperar)
        QString metaFile;      ///< ruta del .path del borrador
    };

    /// \brief Enumera todos los borradores presentes en el directorio de datos (de
    /// cualquier slot, incluido el formato antiguo `recovery-draft.md`), ordenados
    /// del más reciente al más antiguo. Para ofrecer la recuperación al arrancar.
    static QList<Draft> leftoverDrafts();
    /// \brief Borra los ficheros de un borrador (cuerpo + meta). No falla si faltan.
    static void removeDraft(const Draft &draft);

private:
    QString draftFilePath() const;  // <AppData>/recovery-draft-<slot>.md
    QString metaFilePath() const;   // <AppData>/recovery-draft-<slot>.path
    static QString baseDir();

    // Lee el .path: la ruta, si era la marca de texto plano sin título y si el borrador va entero.
    static QString readMeta(const QString &path, bool *untitledText, bool *whole);
    static QString readFile(const QString &path);
    static bool writeFile(const QString &path, const QString &text);

    QString m_slot;  // identificador único de esta instancia (uuid), para su fichero
};

#endif // RECOVERYMANAGER_H
