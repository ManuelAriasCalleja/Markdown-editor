#ifndef SPELLCONTROLLER_H
#define SPELLCONTROLLER_H

/// \file
/// \brief Integración del corrector ortográfico en el editor WYSIWYG (idioma y menú contextual).

#include <QList>
#include <QObject>
#include <QSet>
#include <QString>

#include "spellchecker.h"

class CodeBlockHighlighter;
class DocumentIo;
class LiteralHighlighter;
class QContextMenuEvent;
class QTextEdit;

/// Integración del corrector ortográfico en el editor WYSIWYG. Posee el motor
/// (SpellChecker), el interruptor activado/desactivado y la lógica de qué idioma
/// cargar y del menú contextual de sugerencias. Se lo extrajo de MainWindow para
/// no inflar el «God object»; el resaltado lo hace el CodeBlockHighlighter, al que
/// este controlador le pasa el motor.
///
/// El idioma se deduce del documento (front matter `lang` › ajuste › locale) salvo
/// que haya un override manual (Ver → Idioma de corrección). Si el corrector está
/// activo pero falta el diccionario, emite `statusMessage` (degrada en silencio si
/// no, y el usuario no sabría por qué no subraya).
class SpellController : public QObject
{
    Q_OBJECT

public:
    SpellController(QTextEdit *editor, CodeBlockHighlighter *highlighter,
                    DocumentIo *documentIo, QObject *parent = nullptr);
    ~SpellController() override;

    /// \brief Editor y resaltador de los documentos literales. Se corrigen los de prosa
    /// (mdformat::Format::prose); el resto va sin subrayado ni avisos.
    void setLiteralEditor(QTextEdit *editor, LiteralHighlighter *highlighter);

    /// \brief Activa/desactiva el corrector (persiste el ajuste y recarga/limpia).
    /// Con `remember` a false solo vale para esta pestaña: el ajuste guardado no cambia.
    void setEnabled(bool on, bool remember = true);
    bool isEnabled() const { return m_enabled; }
    /// \brief Fija el idioma de corrección (basename de diccionario); vacío = automático.
    void setLanguageOverride(const QString &code);
    /// (Re)carga el diccionario del idioma actual y rehace el resaltado. Llamar al
    /// arrancar y en cada documentLoaded (el front matter puede cambiar el idioma).
    void applyLanguage();
    /// Menú contextual del editor: sobre una errata, antepone sugerencias +
    /// «añadir al diccionario»/«ignorar». Devuelve true (siempre lo atiende).
    bool showContextMenu(QContextMenuEvent *event);

    /// \brief Nombre legible de un diccionario (basename como "en_US") para los menús.
    static QString languageLabel(const QString &code);

signals:
    /// \brief Solicita mostrar un mensaje en la barra de estado durante `timeoutMs` ms.
    void statusMessage(const QString &text, int timeoutMs);

private:
    /// Avisa (una vez por idioma y sesión) de que falta el diccionario, con las
    /// instrucciones de instalación de la plataforma. No hace nada si el usuario
    /// pidió no volver a avisar.
    void warnMissingDictionary(const QString &code);
    /// El diálogo en sí (se llama diferido: llega en mitad de la carga del
    /// documento y un modal ahí sale mal colocado).
    void showMissingDictionaryDialog(const QString &code);
    /// Descarga el diccionario a la carpeta del usuario y recarga el idioma.
    void downloadDictionary(const QString &code);
    // Cómo instalar a mano el diccionario de `code` (orden o carpeta), para los avisos.
    static QString manualInstallText(const QString &code);
    // Aviso de descarga fallida, con «Reintentar» y la vía manual.
    void showDownloadFailedDialog(const QString &code, const QString &error);

    QTextEdit *currentEditor() const;  // donde vive el documento actual
    void rehighlight();                // rehace el subrayado del documento actual
    static void addWord(const QString &word);     // al diccionario personal
    static void ignoreWord(const QString &word);  // hasta cerrar el programa

    QTextEdit *m_editor = nullptr;
    QTextEdit *m_literalEditor = nullptr;
    LiteralHighlighter *m_literalHighlighter = nullptr;
    CodeBlockHighlighter *m_highlighter = nullptr;
    DocumentIo *m_documentIo = nullptr;
    SpellChecker m_checker;       // motor; lo consume el highlighter
    bool m_enabled = true;        // interruptor del corrector (Ver → ...)

    // Las palabras añadidas o ignoradas, los avisos dados y los diccionarios son los mismos para
    // todas las pestañas, y hay un controlador en cada una.
    static QList<SpellController *> s_all;
    static QSet<QString> s_ignoredWords;     // en esta sesión
    static QSet<QString> s_warnedLanguages;  // ídem
};

#endif // SPELLCONTROLLER_H
