/// \file
/// \brief Implementación del controlador del corrector: idioma, resaltado y menú de sugerencias.

#include "spellcontroller.h"

#include <QAction>
#include <QCheckBox>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QDir>
#include <QFont>
#include <QKeyEvent>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QSysInfo>
#include <QTimer>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextEdit>

#include <memory>

#include "appsettings.h"
#include "dictionaryinstaller.h"
#include "codehighlighter.h"
#include "documentio.h"
#include "exporters.h"
#include "installcmd.h"
#include "literalhighlighter.h"
#include "rehighlight.h"
#include "spellblock.h"
#include "spellscan.h"

QList<SpellController *> SpellController::s_all;
QSet<QString> SpellController::s_ignoredWords;
QSet<QString> SpellController::s_warnedLanguages;

SpellController::SpellController(QTextEdit *editor, CodeBlockHighlighter *highlighter,
                                DocumentIo *documentIo, QObject *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_highlighter(highlighter)
    , m_documentIo(documentIo)
{
    m_enabled = AppSettings::spellCheck();
    m_highlighter->setSpellChecker(&m_checker);  // el resaltado consume el motor
    for (const QString &word : std::as_const(s_ignoredWords))
        m_checker.ignoreWord(word);
    s_all.append(this);
}

SpellController::~SpellController()
{
    s_all.removeOne(this);
}

void SpellController::setLiteralEditor(QTextEdit *editor, LiteralHighlighter *highlighter)
{
    m_literalEditor = editor;
    m_literalHighlighter = highlighter;
    m_literalHighlighter->setSpellChecker(&m_checker);
}

QTextEdit *SpellController::currentEditor() const
{
    return m_literalEditor && m_documentIo->isLiteral() ? m_literalEditor : m_editor;
}

void SpellController::rehighlight()
{
    if (currentEditor() == m_editor)
        rehighlightAll(*m_highlighter);
    else
        rehighlightAll(*m_literalHighlighter);  // no hace nada si no está enganchado
}

void SpellController::addWord(const QString &word)
{
    // La lista guardada y no la de una pestaña: otra, u otra ventana, pudo añadir más.
    const QString plain = mdspell::plainWord(word);
    QStringList words = AppSettings::personalDictionary();
    if (!words.contains(plain))
        words << plain;
    AppSettings::setPersonalDictionary(words);
    for (SpellController *c : std::as_const(s_all)) {
        c->m_checker.setPersonalWords(words);
        c->rehighlight();
    }
}

void SpellController::ignoreWord(const QString &word)
{
    s_ignoredWords.insert(word);
    for (SpellController *c : std::as_const(s_all)) {
        c->m_checker.ignoreWord(word);
        c->rehighlight();
    }
}

QString SpellController::languageLabel(const QString &code)
{
    const QLocale loc(code);
    QString name = loc.nativeLanguageName();
    if (name.isEmpty())
        return code;
    name[0] = name.at(0).toUpper();
    if (code.contains(QLatin1Char('_')) && !loc.nativeTerritoryName().isEmpty())
        return QStringLiteral("%1 (%2)").arg(name, loc.nativeTerritoryName());
    return name;
}

void SpellController::setEnabled(bool on, bool remember)
{
    m_enabled = on;
    if (remember)
        AppSettings::setSpellCheck(on);
    applyLanguage();  // carga/descarga el diccionario y rehace el resaltado
}

void SpellController::setLanguageOverride(const QString &code)
{
    AppSettings::setSpellLanguage(code);
    applyLanguage();
}

void SpellController::applyLanguage()
{
    // Desactivado: descarga el diccionario (sin subrayado y sin huella de
    // memoria) y rehace el resaltado para limpiar las erratas marcadas.
    // Lo mismo si el documento no es prosa (código): ni subrayado ni avisos.
    if (!m_enabled || !m_documentIo->format().prose) {
        m_checker.setLanguage(QString());
        rehighlight();
        return;
    }
    // Idioma: override manual (Ver → Idioma de corrección) si lo hay; si no,
    // automático, igual que la exportación: front matter › ajuste › locale.
    QString code = AppSettings::spellLanguage();
    if (code.isEmpty()) {
        const QString fm = m_documentIo->frontMatter();
        code = mdexport::frontMatterValue(fm, QStringLiteral("lang"));
        if (code.isEmpty())
            code = mdexport::frontMatterValue(fm, QStringLiteral("language"));
        if (code.isEmpty())
            code = AppSettings::language();
        if (code.isEmpty())
            code = QLocale::system().name();  // p. ej. "es_ES"
    }

    m_checker.setPersonalWords(AppSettings::personalDictionary());
    m_checker.setLanguage(code);
    rehighlight();  // re-subraya con el diccionario nuevo

    // Aviso visible SOLO si el problema está presente: el corrector está
    // activado pero no se cargó diccionario para el idioma pedido (degrada en
    // silencio, así que sin esto el usuario no sabría por qué no subraya).
    if (!m_checker.isAvailable()) {
        // Sin motor no hay diccionario que valga: el mensaje genérico de abajo
        // («instálalo») mandaba a instalar un diccionario que nada iba a leer.
        if (!SpellChecker::isEngineAvailable()) {
            emit statusMessage(
                QCoreApplication::translate("MainWindow",
                    "Corrector ortográfico no disponible: esta copia del programa se "
                    "compiló sin él."),
                8000);
            warnMissingDictionary(code);
            return;
        }
        // Idioma sin diccionario Hunspell en NINGUNA parte (chino, japonés,
        // coreano): se dice y se acaba ahí. El aviso normal mandaría a instalar un
        // paquete que no existe y ofrecería un botón de descarga sin nada que
        // descargar, que es el mismo callejón sin salida que ya se evita cuando la
        // build no trae motor.
        if (!mdspell::hasHunspellDictionary(code)) {
            emit statusMessage(
                QCoreApplication::translate("MainWindow",
                    "No hay corrección ortográfica para %1: Hunspell no tiene "
                    "diccionario de ese idioma.").arg(languageLabel(code)),
                8000);
            return;
        }
        emit statusMessage(
            QCoreApplication::translate("MainWindow",
                "Sin diccionario de corrección para «%1»: instálalo (Hunspell) o "
                "desactiva el corrector en «Ver».").arg(languageLabel(code)),
            8000);
        // Y, además del mensaje fugaz de la barra de estado, un aviso que se pueda
        // leer y que diga QUÉ hacer. Solo una vez por idioma y sesión: al abrir
        // varios documentos en el mismo idioma sería insufrible.
        warnMissingDictionary(code);
    }
}

void SpellController::warnMissingDictionary(const QString &code)
{
    // Sin motor el aviso es el mismo para todos los idiomas: una vez por sesión.
    const QString key = SpellChecker::isEngineAvailable() ? code : QStringLiteral("*");
    if (!AppSettings::spellMissingWarning() || s_warnedLanguages.contains(key))
        return;
    // Arranques automatizados (pruebas, paso de humo del empaquetado): el aviso es
    // una ventana que ahí no hay quien cierre, y además roba los atajos de la
    // principal mientras esté abierta. Se calla; el mensaje de la barra de estado
    // sigue saliendo.
    if (qEnvironmentVariableIsSet("MD_EDITOR_NO_POPUPS"))
        return;
    s_warnedLanguages.insert(key);

    // Diferido: esto se dispara al cargar un documento, y un diálogo modal en
    // mitad del trazado inicial del editor sale mal colocado (misma razón por la
    // que main.cpp difiere startSession).
    QTimer::singleShot(0, this, [this, code] { showMissingDictionaryDialog(code); });
}

void SpellController::showMissingDictionaryDialog(const QString &code)
{
    // NO se usa exec(): este aviso lo dispara la carga de un documento, y un
    // `exec()` ahí bloquea el hilo dentro de la ruta de apertura —en las pruebas
    // automáticas eso es un cuelgue (dos tests se quedaron colgados en el CI, sin
    // nadie que pulsara nada) y en la aplicación real congela la apertura de la
    // sesión—. Con `open()` el diálogo es modal para su ventana pero asíncrono: se
    // muestra y el programa sigue; la respuesta se atiende en `finished`. Y NO
    // modal para su ventana, sino suelto: es un aviso, no una pregunta que haya
    // que contestar para seguir editando, y un modal de ventana secuestra el
    // teclado de la principal (con él, un atajo tan normal como F6 dejaba de
    // llegar al editor).
    const QString label = languageLabel(code);
    auto *box = new QMessageBox(m_editor ? m_editor->window() : nullptr);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowModality(Qt::NonModal);
    // Y sin robar el foco: aparece mientras el usuario ya está escribiendo, así que
    // no debe quedarse con el teclado (además de ser molesto, dejaba sin efecto los
    // atajos de la ventana principal mientras estuviera abierto).
    box->setAttribute(Qt::WA_ShowWithoutActivating);
    box->setIcon(QMessageBox::Information);
    box->setWindowTitle(QCoreApplication::translate("MainWindow", "Corrección ortográfica"));
    auto *dontAsk = new QCheckBox(
        QCoreApplication::translate("MainWindow", "No volver a avisar"), box);
    box->setCheckBox(dontAsk);

    if (!SpellChecker::isEngineAvailable()) {
        // Ni motor: decirle que instale un diccionario sería mandarlo a un callejón
        // sin salida, porque no habría nada que lo leyera. Lo que arregla esto es
        // RECOMPILAR con Hunspell (o usar un paquete publicado, que ya lo trae), y
        // eso es lo que tiene que decir, con la orden de su sistema.
        const mdinstall::Platform platform = mdinstall::currentPlatform();
        QString command = mdinstall::hunspellEngineCommand(platform);
        const QString dictionary = mdspell::dictionaryInstallCommand(code, QSysInfo::productType());
        if (!dictionary.isEmpty() && mdspell::hasHunspellDictionary(code))
            command += QLatin1Char(' ') + mdspell::dictionaryPackage(code);
        box->setIcon(QMessageBox::Warning);
        box->setText(QCoreApplication::translate("MainWindow",
            "El corrector ortográfico no funciona en esta copia del programa."));
        box->setInformativeText(QCoreApplication::translate("MainWindow",
            "Se compiló sin Hunspell, el motor de corrección, así que no se subrayará "
            "ninguna falta. Instalar diccionarios no lo arregla.\n\n"
            "Cómo solucionarlo:\n"
            "• Usa una versión publicada (AppImage, ZIP o DMG), que ya lo incluye.\n"
            "• Si has compilado el programa tú, instala Hunspell y vuelve a compilarlo "
            "e instalarlo:\n\n    %1").arg(command));
        box->addButton(QMessageBox::Close);
        connect(box, &QMessageBox::finished, box, [dontAsk] {
            if (dontAsk->isChecked())
                AppSettings::setSpellMissingWarning(false);
        });
        box->show();
        return;
    }

    box->setText(QCoreApplication::translate("MainWindow",
        "No hay diccionario de %1, así que la corrección está desactivada en este "
        "documento.").arg(label));
    box->setInformativeText(manualInstallText(code));

    // Descarga directa: no pide contraseña, no depende del gestor de paquetes y
    // vale en las tres plataformas. Solo para los idiomas de los que se conoce el
    // origen (los nueve de la interfaz).
    QPushButton *install = nullptr;
    if (DictionaryInstaller::canInstall(code)) {
        install = box->addButton(QCoreApplication::translate("MainWindow",
                      "Descargar e instalar"), QMessageBox::AcceptRole);
    }
    box->addButton(QMessageBox::Close);

    // Es el único aviso de todas las pestañas: vale también si se cierra la que lo sacó.
    connect(box, &QMessageBox::finished, box, [self = QPointer(this), box, install, dontAsk, code] {
        if (dontAsk->isChecked())
            AppSettings::setSpellMissingWarning(false);
        SpellController *const target = self ? self.data() : s_all.value(0);
        if (target && install && box->clickedButton() == install)
            target->downloadDictionary(code);
    });
    box->show();
}

QString SpellController::manualInstallText(const QString &code)
{
    // Instrucciones para instalarlo a mano: en Linux, el paquete de la
    // distribución; en Windows y macOS no hay repositorio, así que se indica la
    // carpeta (que además es donde deja el diccionario el botón de descargar).
    const QString command =
        mdspell::dictionaryInstallCommand(code, QSysInfo::productType());
    QString how;
    if (!command.isEmpty()) {
        how = QCoreApplication::translate("MainWindow",
                  "Puedes instalarlo con tu gestor de paquetes:\n\n    %1").arg(command);
    } else {
        how = QCoreApplication::translate("MainWindow",
                  "Puedes instalarlo copiando los archivos .aff y .dic del idioma en "
                  "esta carpeta:\n\n    %1").arg(QDir::toNativeSeparators(
                      SpellChecker::userDictionaryDir()));
    }
    // Sin esto parecía que instalarlo no había servido: el idioma se elige al
    // cargar el documento, no al vuelo.
    return how + QStringLiteral("\n\n")
           + QCoreApplication::translate("MainWindow",
                 "Después, vuelve a abrir el documento para que se active.");
}

void SpellController::showDownloadFailedDialog(const QString &code, const QString &error)
{
    auto *box = new QMessageBox(m_editor ? m_editor->window() : nullptr);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowModality(Qt::NonModal);
    box->setIcon(QMessageBox::Warning);
    box->setWindowTitle(QCoreApplication::translate("MainWindow", "Corrección ortográfica"));
    box->setText(QCoreApplication::translate("MainWindow",
        "No se pudo descargar el diccionario de %1.").arg(languageLabel(code)));
    QString info = QCoreApplication::translate("MainWindow",
        "Comprueba la conexión a Internet y pulsa «Reintentar».")
        + QStringLiteral("\n\n") + manualInstallText(code);
    if (!error.trimmed().isEmpty())
        info += QStringLiteral("\n\n")
                + QCoreApplication::translate("MainWindow", "Motivo: %1").arg(error.trimmed());
    box->setInformativeText(info);
    QPushButton *retry = box->addButton(
        QCoreApplication::translate("MainWindow", "Reintentar"), QMessageBox::AcceptRole);
    box->addButton(QMessageBox::Close);
    connect(box, &QMessageBox::finished, this, [this, box, retry, code] {
        if (box->clickedButton() == retry)
            downloadDictionary(code);
    });
    box->show();
}

void SpellController::downloadDictionary(const QString &code)
{
    // Uno por descarga: así una que tarde no estorba a la de otro idioma.
    auto *installer = new DictionaryInstaller(this);
    connect(installer, &DictionaryInstaller::finished, this,
            [this, installer, code](bool ok, const QString &error) {
                installer->deleteLater();
                if (ok) {
                    // Recargar en todas las pestañas: ahora sí está.
                    for (SpellController *c : std::as_const(s_all))
                        c->applyLanguage();
                    emit statusMessage(QCoreApplication::translate("MainWindow",
                        "Diccionario instalado."), 5000);
                } else {
                    // Un aviso que se lee, no un mensaje fugaz: el usuario acaba
                    // de pedir la descarga y tiene que saber qué hacer ahora.
                    emit statusMessage(QString(), 0);
                    showDownloadFailedDialog(code, error);
                }
            });
    emit statusMessage(QCoreApplication::translate("MainWindow",
        "Descargando el diccionario…"), 0);
    installer->install(code);
}

bool SpellController::showContextMenu(QContextMenuEvent *event)
{
    QTextEdit *const editor = currentEditor();
    std::unique_ptr<QMenu> menu(editor->createStandardContextMenu());
    // Cortar, Eliminar, Deshacer y Rehacer hacen lo mismo que sus teclas: las del menú de Qt no saben de
    // encabezados, fórmulas ni diagramas.
    if (editor == m_editor) {
        const auto sendsKey = [&menu, editor](const QString &name, int key, Qt::KeyboardModifiers mods) {
            auto *action = menu->findChild<QAction *>(name);
            if (!action)
                return;
            action->disconnect(SIGNAL(triggered(bool)));
            connect(action, &QAction::triggered, editor, [editor, key, mods] {
                QKeyEvent press(QEvent::KeyPress, key, mods);
                QCoreApplication::sendEvent(editor, &press);
            });
        };
        sendsKey(QStringLiteral("edit-cut"), Qt::Key_X, Qt::ControlModifier);
        sendsKey(QStringLiteral("edit-delete"), Qt::Key_Delete, Qt::NoModifier);
        sendsKey(QStringLiteral("edit-undo"), Qt::Key_Z, Qt::ControlModifier);
        // Cuál es la de rehacer depende del sistema.
        const QList<QKeySequence> redo = QKeySequence::keyBindings(QKeySequence::Redo);
        if (!redo.isEmpty() && !redo.first().isEmpty())
            sendsKey(QStringLiteral("edit-redo"), redo.first()[0].key(), redo.first()[0].keyboardModifiers());
    }

    // Palabra bajo el clic (las mismas que mira el subrayado).
    const QTextCursor cursor = editor->cursorForPosition(event->pos());
    const QTextBlock block = cursor.block();
    const QString blockText = block.text();
    const int posInBlock = cursor.position() - block.position();
    int wordStart = -1;
    int wordLen = 0;
    for (const mdspell::Word &w : editor == m_editor ? mdspell::wordsIn(block)
                                                     : mdspell::tokenize(blockText)) {
        if (posInBlock >= w.start && posInBlock <= w.start + w.length) {
            wordStart = w.start;
            wordLen = w.length;
            break;
        }
    }

    if (wordStart >= 0 && m_checker.isAvailable()) {
        const QString word = blockText.mid(wordStart, wordLen);
        const int absStart = block.position() + wordStart;
        if (!m_checker.isCorrect(word)) {
            // Insertamos todo ANTES de la primera acción estándar (cortar/copiar…).
            QAction *before = menu->actions().value(0);
            const QStringList suggestions = m_checker.suggestions(word);
            if (suggestions.isEmpty()) {
                QAction *none = new QAction(QCoreApplication::translate("MainWindow", "(sin sugerencias)"), menu.get());
                none->setEnabled(false);
                menu->insertAction(before, none);
            } else {
                for (const QString &s : suggestions.mid(0, 8)) {  // hasta 8 sugerencias
                    QAction *act = new QAction(s, menu.get());
                    QFont f = act->font();
                    f.setBold(true);
                    act->setFont(f);
                    connect(act, &QAction::triggered, this, [editor, absStart, wordLen, s] {
                        QTextCursor c(editor->document());
                        c.setPosition(absStart);
                        c.setPosition(absStart + wordLen, QTextCursor::KeepAnchor);
                        c.insertText(s);
                    });
                    menu->insertAction(before, act);
                }
            }
            QAction *addAct =
                new QAction(QCoreApplication::translate("MainWindow", "Añadir «%1» al diccionario").arg(word), menu.get());
            connect(addAct, &QAction::triggered, this, [word] { addWord(word); });
            QAction *ignoreAct = new QAction(QCoreApplication::translate("MainWindow", "Ignorar «%1»").arg(word), menu.get());
            connect(ignoreAct, &QAction::triggered, this, [word] { ignoreWord(word); });
            menu->insertAction(before, addAct);
            menu->insertAction(before, ignoreAct);
            menu->insertSeparator(before);
        }
    }

    menu->exec(event->globalPos());
    return true;
}
