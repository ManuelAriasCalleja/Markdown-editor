/// \file
/// \brief Implementación del shell MainWindow: constructor, pestañas, zoom y glue de colaboradores.

#include "mainwindow.h"

#include "appsettings.h"
#include "closedtabs.h"
#include "blockconstructs.h"
#include "chromezoom.h"
#include "footnotes.h"
#include "tasklist.h"
#include "diskfile.h"
#include "diskwatcher.h"
#include "distractionfreecontroller.h"
#include "dataoutline.h"
#include "docformat.h"
#include "documentio.h"
#include "editorstack.h"
#include "exportcontroller.h"
#include "exporters.h"
#include "filecontroller.h"
#include "fileerrors.h"
#include "formatcontroller.h"
#include "formulacontroller.h"
#include "insertcontroller.h"
#include "tablecontroller.h"
#include "findreplacebar.h"
#include "focuseditor.h"
#include "helpdialog.h"
#include "docstats.h"
#include "epubimport.h"
#include "htmlimport.h"
#include "legacyencodingdialog.h"
#include "markdownrender.h"
#include "pandocimport.h"
#include "diagramcontroller.h"
#include "mathblocks.h"
#include "outlinepanel.h"
#include "recentfilesmanager.h"
#include "recoverymanager.h"
#include "settingsmerge.h"
#include "spellcontroller.h"
#include "symbolpicker.h"
#include "splitviewcontroller.h"
#include "tableedit.h"
#include "tabmenu.h"
#include "texttransform.h"
#include "themecontroller.h"
#include "usertemplatesdialog.h"


#include <QClipboard>
#include <QSplitter>
#include <QStatusBar>
#include <QAccessible>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QProcess>
#include <QTabBar>
#include <QTabWidget>
#include <QFont>
#include <QFormLayout>
#include <QKeySequence>
#include <QShortcut>
#include <QLocale>
#include <QPixmap>
#include <QResizeEvent>
#include <QShowEvent>
#include <QFontMetrics>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>

#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStringList>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QUrl>
#include <QWheelEvent>

namespace {
// Formatea un entero con el separador de millares del locale, agrupando SIEMPRE en
// grupos de 3. QLocale::toString() y `%Ln` siguen la regla CLDR
// «minimumGroupingDigits» (2 en español y casi todos los locales europeos), que NO
// agrupa los números de 4 cifras: «1234» pero «12.345». Como los caracteres suelen
// pasar de 10 000 y las palabras quedar en 1000–9999, unos salían con separador y
// otras no; aquí ambos se agrupan igual («1.234», «12.345»). Los 9 idiomas de la
// interfaz usan dígitos occidentales y grupos de 3, así que basta con insertar el
// separador del locale cada tres cifras.
QString groupedNumber(int n)
{
    const QLocale loc;
    QString digits = QString::number(qAbs(static_cast<qlonglong>(n)));
    const QString sep = loc.groupSeparator();
    for (int i = digits.size() - 3; i > 0; i -= 3)
        digits.insert(i, sep);
    return (n < 0 ? loc.negativeSign() : QString()) + digits;
}
}  // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // --- Superficies compartidas de la ventana (las usa el documento activo) ---
    // Panel de esquema (índice de encabezados). Vive siempre pegado a la izquierda
    // (ni flota ni va a otra zona). Se crea antes del menú porque su acción de
    // mostrar/ocultar (toggleViewAction) se añade a Ver.
    m_outline = new OutlinePanel(this);
    m_outline->setAllowedAreas(Qt::LeftDockWidgetArea);
    m_outline->setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable);
    addDockWidget(Qt::LeftDockWidgetArea, m_outline);

    // Barra inferior de buscar/reemplazar. Su editor objetivo lo fija el documento
    // activo (abajo y al cambiar de foco).
    m_findBar = new FindReplaceBar(nullptr, this);
    addToolBar(Qt::BottomToolBarArea, m_findBar);
    connect(m_findBar, &FindReplaceBar::statusMessage,
            this, &MainWindow::showStatusMessage);
    // Resalta las coincidencias en el documento ACTIVO (se lee m_stack al emitir), y
    // en el panel donde busca la barra: en vista dividida, activeEditor() no sirve
    // mientras el foco esté en la barra.
    connect(m_findBar, &FindReplaceBar::highlightMatches, this,
            [this](const QList<mdfind::Match> &matches) {
                if (m_stack)
                    m_stack->setSearchMatches(matches, m_findBar->editor());
            });

    // --- Documentos en pestañas: uno por archivo abierto ---
    m_tabs = new QTabWidget(this);
    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(true);
    setAcceptDrops(true);  // pestañas arrastradas desde otra ventana (dropEvent)
    m_tabs->setDocumentMode(true);
    // Sin esto, una sola pestaña se estira hasta llenar todo el ancho (el defecto
    // de QTabBar es expandir): se vería desproporcionada, sobre todo en el modo
    // sin distracciones. Con expanding=false cada pestaña se dimensiona a su texto.
    m_tabs->tabBar()->setExpanding(false);
    // Menú contextual (clic derecho) sobre la pestaña: abrir carpeta / copiar
    // nombre / copiar ruta. La política va en la propia QTabBar (no en el
    // QTabWidget) porque es ahí donde se recibe el clic sobre el rótulo.
    m_tabs->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tabs->tabBar(), &QWidget::customContextMenuRequested,
            this, &MainWindow::showTabContextMenu);
    setCentralWidget(m_tabs);
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (EditorStack *s = stackAt(index))
            setActiveStack(s);
    });
    connect(m_tabs, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);

    // Navegación de pestañas por teclado (sin entrada de menú): siguiente/anterior
    // con Ctrl+AvPág/RePág y, como alternativa habitual, Ctrl+Tab/Ctrl+Shift+Tab.
    const auto addTabShortcut = [this](const QKeySequence &seq, int delta) {
        auto *sc = new QShortcut(seq, this);
        connect(sc, &QShortcut::activated, this, [this, delta] { cycleTab(delta); });
    };
    addTabShortcut(QKeySequence(Qt::CTRL | Qt::Key_PageDown), +1);
    addTabShortcut(QKeySequence(Qt::CTRL | Qt::Key_PageUp), -1);
    addTabShortcut(QKeySequence(Qt::CTRL | Qt::Key_Tab), +1);
    addTabShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+Tab")), -1);
    // Alterna el foco entre el esquema y el editor (mostrando el esquema si hace
    // falta). F6 es la convención de «mover el foco entre paneles»; Ctrl+Shift+O ya
    // lo usa la lista numerada (colisionaba: atajo ambiguo, no disparaba ninguno).
    auto *outlineFocus = new QShortcut(QKeySequence(Qt::Key_F6), this);
    connect(outlineFocus, &QShortcut::activated, this, &MainWindow::toggleOutlineFocus);

    // Esquema: mostrar/ocultar (F9) recoloca la columna sin distracciones; clic
    // lleva el cursor al encabezado; arrastre reordena la sección. Operan sobre el
    // documento ACTIVO (m_stack). Su reconstrucción la conduce setActiveStack.
    connect(m_outline, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (m_distraction && m_distraction->isActive())
            m_distraction->updateLayout();
        else if (visible)
            QTimer::singleShot(0, this, &MainWindow::normalizeOutlineWidth);
        if (visible && m_stack && m_stack->split()->isLiteral())
            refreshOutline();  // oculto no se ponía al día
    });
    connect(m_outline, &OutlinePanel::headingActivated, this, [this](int blockNumber, int column) {
        FocusEditor *ed = m_stack->split()->isLiteral() ? m_stack->split()->sourceEditor()
                                                        : m_stack->editor();
        const QTextBlock block = ed->document()->findBlockByNumber(blockNumber);
        if (!block.isValid())
            return;
        QTextCursor cursor(block);
        cursor.setPosition(block.position() + qMin(column, block.length() - 1));
        ed->setTextCursor(cursor);
        ed->ensureCursorVisible();
        ed->setFocus();
    });
    connect(m_outline, &OutlinePanel::sectionMoveRequested, this,
            [this](int from, int to, bool placeAfter) {
        if (m_stack->split()->sourceMode())
            return;
        QTimer::singleShot(0, this, [this, from, to, placeAfter] {
            const QTextDocument *doc = m_stack->editor()->document();
            const QString body = mdtable::documentMarkdown(doc);
            const QString moved = mdoutline::moveSection(
                body, mdoutline::headingLines(doc), from, to, placeAfter);
            if (moved == body)
                return;
            m_stack->replaceBody(moved);
            m_outline->rebuild(doc);
            setWindowModified(true);
        });
    });
    m_wordCountTimer = new QTimer(this);
    m_wordCountTimer->setSingleShot(true);
    m_wordCountTimer->setInterval(0);
    connect(m_wordCountTimer, &QTimer::timeout, this, &MainWindow::updateWordCount);
    // El índice se reconstruye al editar (con debounce). La conexión al documento
    // activo la (re)hace setActiveStack; este timer es de la ventana.
    m_outlineTimer = new QTimer(this);
    m_outlineTimer->setSingleShot(true);
    m_outlineTimer->setInterval(300);
    connect(m_outlineTimer, &QTimer::timeout, this, &MainWindow::refreshOutline);

    // Control del tema: ÚNICO de la ventana. La paleta y el tinte cálido nocturno son
    // de la aplicación (globales); una sola instancia con un solo temporizador los
    // lleva, en vez de uno por pestaña peleándose por la paleta global. Se crea antes
    // que las pestañas; setActiveStack lo reapunta al editor de la activa.
    m_theme = new ThemeController(nullptr, nullptr, this);

    // Primer documento. addTab lo crea, lo cablea y lo hace activo (setActiveStack,
    // que de momento omite lo dependiente de los menús, aún por crear).
    addTab();
    FocusEditor *editor = m_stack->editor();
    m_baseFontPointSize = editor->font().pointSizeF();
    m_baseSourceFontPointSize = m_stack->split()->sourceEditor()->font().pointSizeF();

    // --- Zoom de toda la interfaz y construcción de menús ---
    // El nivel de zoom de los menús debe estar fijado ANTES de crearlos (Qt 6.8 +
    // gtk3 cachea anchuras de QAction en la primera medición; ver applyMenuFontScale).
    m_zoomDelta = AppSettings::zoomLevel();
    static const qreal s_baseMenuPointSize = QApplication::font("QMenuBar").pointSizeF();
    m_baseMenuPointSize = s_baseMenuPointSize;
    applyMenuFontScale();

    createMenusAndActions();
    createFormatToolBar();
    // Ya existen las acciones compartidas: entrégaselas al primer documento (el
    // resto las recibe en addTab) y refresca su estado para el documento activo.
    configureStack(m_stack);
    setActiveStack(m_stack);

    // Tamaños base del resto de la interfaz, para escalar con el zoom.
    m_baseToolBarPointSize = m_formatToolBar->font().pointSizeF();
    m_baseFindBarPointSize = m_findBar->font().pointSizeF();
    m_baseStatusBarPointSize = statusBar()->font().pointSizeF();
    m_baseOutlinePointSize = m_outline->font().pointSizeF();
    // La barra de pestañas (los nombres de los documentos abiertos) se toma de la
    // QTabBar, no del QTabWidget: fijarle la fuente al contenedor se propagaría a
    // los editores de cada pestaña, que llevan su propio tamaño.
    m_baseTabBarPointSize = m_tabs->tabBar()->font().pointSizeF();
    applyZoom();

    // Filtro a nivel de aplicación: sirve para escalar con el zoom la fuente de los
    // diálogos —de cualquiera, los abra quien los abra— en cuanto se pulen, antes de
    // mostrarse (ver el bloque de QEvent::Polish en eventFilter). El resto del filtro
    // sigue despachando por objeto vigilado, así que no le afecta.
    qApp->installEventFilter(this);

    // En el modo sin distracciones se ocultan menú y barras; registra sus atajos a
    // nivel de ventana para que sigan funcionando.
    const auto allActions = findChildren<QAction *>();
    for (QAction *a : allActions)
        if (!a->shortcut().isEmpty())
            addAction(a);

    // Modo sin distracciones (pantalla completa, columna centrada).
    m_distraction = new DistractionFreeController(
        this, editor, m_stack->split(), m_outline, m_formatToolBar, m_findBar,
        m_tabs->tabBar(), this);
    connect(m_distractionAction, &QAction::toggled,
            m_distraction, &DistractionFreeController::setActive);
    connect(m_distraction, &DistractionFreeController::activeChanged,
            m_distractionAction, &QAction::setChecked);
    m_distraction->setUiScale(uiScaleFactor());  // zoom guardado ya aplicado arriba

    // Error del JSON o el XML que se edita; al pulsarlo se va a él.
    m_problemButton = new QPushButton(this);
    m_problemButton->setFlat(true);
    m_problemButton->setFocusPolicy(Qt::TabFocus);
    m_problemButton->setMinimumWidth(1);  // un mensaje largo no ensancha la ventana
    m_problemButton->hide();
    connect(m_problemButton, &QPushButton::clicked, this, [this] { m_stack->goToProblem(); });
    statusBar()->addPermanentWidget(m_problemButton);

    // Contador de palabras/caracteres, anclado a la derecha de la barra de estado.
    m_countLabel = new QLabel(this);
    m_countLabel->setAccessibleName(tr("Contador de palabras"));
    m_countLabel->setVisible(AppSettings::showWordCount());
    statusBar()->addPermanentWidget(m_countLabel);

    // Indicador de línea y columna del cursor (a la derecha del contador).
    m_lineColLabel = new QLabel(this);
    m_lineColLabel->setAccessibleName(tr("Línea y columna"));
    m_lineColLabel->setVisible(AppSettings::showLineColumn());
    statusBar()->addPermanentWidget(m_lineColLabel);

    // Documento inicial (nuevo) e idioma del corrector. Tras conectar el stack para
    // que el esquema se reconstruya y el título se fije.
    m_stack->documentIo()->reset();
    m_stack->spell()->applyLanguage();

    // Restaura tamaño/posición y disposición de barras de la sesión anterior.
    const QByteArray geometry = AppSettings::windowGeometry();
    if (geometry.isEmpty())
        resize(900, 700);
    else
        restoreGeometry(geometry);
    restoreState(AppSettings::windowState());
    // restoreState puede reponer el esquema flotante o en otra zona; re-anclar.
    if (m_outline->isFloating() || dockWidgetArea(m_outline) != Qt::LeftDockWidgetArea) {
        m_outline->setFloating(false);
        addDockWidget(Qt::LeftDockWidgetArea, m_outline);
    }
    // Arranca siempre como ventana normal (descarta pantalla completa/maximizado).
    setWindowState(windowState() & ~(Qt::WindowFullScreen | Qt::WindowMaximized));
    m_findBar->hide();  // la barra de búsqueda siempre arranca oculta

    statusBar()->showMessage(
        tr("Editor Markdown WYSIWYG — escribe y da formato con la barra superior"));
    m_stack->format()->updateActions();
    updateWordCount();
    updateLineColumn();

    // Restaura el tema de la sesión anterior (la señal themeChanged marca la acción
    // del menú). Si se sigue el SO, se deriva de su esquema actual.
    m_theme->applyTheme(
        m_theme->followsSystem()
            ? m_theme->systemTheme()
            : mdtheme::idFromKey(AppSettings::themeKey(), mdtheme::ThemeId::Light));
}

void MainWindow::connectStack(EditorStack *stack)
{
    // La mayoría de señales solo afectan a la VENTANA cuando provienen del
    // documento activo (título, modificado, recuento, esquema, disco): los demás
    // documentos viven en segundo plano sin tocar el cromo de la ventana.
    connect(stack, &EditorStack::statusMessage, this, &MainWindow::showStatusMessage);
    connect(stack, &EditorStack::windowModifiedChanged, this, [this, stack](bool m) {
        // Un cambio en el WYSIWYG no quita lo que esté escrito en el código y sin volcar.
        if (stack == m_stack)
            setWindowModified(m || stack->split()->isSourceDirty());
        // El [*] de la pestaña, venga del activo o no. Sin volver a mirarlo: es guardar el
        // documento entero, y esto pasa mientras se escribe.
        updateTabLabel(stack, m || stack->split()->isSourceDirty());
    });
    connect(stack, &EditorStack::currentFileChanged, this, &MainWindow::onCurrentFileChanged);
    // Después, y no dentro del aviso: a mitad de deshacer, la selección puede ser de unas celdas que
    // ya no existen, y pedirle su texto cerraba el programa.
    connect(stack, &EditorStack::wordCountShouldUpdate, this, [this, stack] {
        if (stack == m_stack)
            m_wordCountTimer->start();
    });
    connect(stack, &EditorStack::cursorMoved, this, [this, stack] {
        if (stack == m_stack)
            updateLineColumn();
    });
    connect(stack, &EditorStack::problemChanged, this, [this, stack] {
        if (stack == m_stack)
            updateProblem();
    });
    stack->file()->setOpenElsewhere(
        [this, stack](const QString &path) { return isOpenElsewhere(path, stack); });
    connect(stack, &EditorStack::loadFailed, this, [this](const QString &path) {
        if (m_recentFiles)
            m_recentFiles->removeFile(path);  // ya no accesible: quitar de recientes
    });
    // Abrir una página web enseña su vista previa, pero ese modo es de una sola columna.
    connect(stack->documentIo(), &DocumentIo::formatChanged, this, [this, stack] {
        if (stack == m_stack && m_distraction && m_distraction->isActive()
            && stack->split()->isLiteral() && stack->split()->hasSidePanel())
            stack->split()->toggleSplitView(false);
    });
    connect(stack, &EditorStack::previewLinkActivated, this, &MainWindow::openPreviewLink);
    connect(stack, &EditorStack::diskExternalChange, this, [this, stack](const QByteArray &b) {
        if (stack == m_stack)
            onDiskExternalChange(b);
    });
    connect(stack, &EditorStack::diskVanished, this, [this, stack] {
        if (stack == m_stack)
            warnIfMissing();
    });
    connect(stack, &EditorStack::documentLoaded, this, [this, stack] {
        if (stack == m_stack)
            refreshOutline();
    });
}


void MainWindow::setLanguage(const QString &code)
{
    if (code == AppSettings::language())
        return;
    // Cambiar de idioma recrea la ventana (la UI se construye a mano, sin un
    // retranslateUi() que reasigne cada cadena). Antes de descartarla, ofrece
    // guardar los cambios pendientes de CADA pestaña; si alguna cancela, no
    // cambiamos nada.
    QWidget *const active = m_tabs->currentWidget();
    for (int i = 0; i < m_tabs->count(); ++i) {
        EditorStack *s = stackAt(i);
        if (!s)
            continue;
        m_tabs->setCurrentIndex(i);
        if (!s->file()->maybeSave()) {
            // El menú ya ha marcado el idioma pulsado: que vuelva a decir el que hay.
            for (QAction *action : m_languageGroup->actions())
                action->setChecked(action->data().toString() == AppSettings::language());
            m_tabs->setCurrentWidget(active);
            return;
        }
    }
    m_tabs->setCurrentWidget(active);

    AppSettings::setLanguage(code);

    // Persistimos el estado de ventana para que la ventana recreada arranque con
    // el mismo tamaño/posición y disposición; main() lee estas mismas claves al
    // construirla. En modo sin distracciones se llega aquí por la paleta: como al cerrar, vale
    // el estado de antes de entrar, o la ventana nueva saldría sin barras.
    AppSettings::setWindowGeometry(m_distraction->sessionGeometry());
    AppSettings::setWindowState(m_distraction->sessionState());
    AppSettings::setSplitterState(m_stack->split()->splitView()->saveState());

    // Sesión de pestañas + cursores, para que la ventana recreada reabra todos los
    // documentos donde se dejaron.
    QStringList openFiles;
    for (int i = 0; i < m_tabs->count(); ++i) {
        EditorStack *s = stackAt(i);
        if (!s)
            continue;
        s->recovery()->clearDraft();  // guardado o descartado, como al cerrar
        s->file()->rememberCursorPosition();
        const QString f = s->documentIo()->currentFile();
        if (!f.isEmpty())
            openFiles << f;
    }
    // Como al cerrar: quien arrancó en blanco no pisa la sesión de otra ventana. Las pestañas
    // viajan en la señal, así que la recreada tampoco reabre las de esa sesión.
    if (!m_keepSessionIfEmpty)
        AppSettings::setOpenFiles(openFiles);

    // main() intercambia los traductores y recrea la ventana, que reabrirá la
    // sesión (ver relaunchSession) y volverá al documento activo.
    emit languageChangeRequested(m_stack->documentIo()->currentFile(), openFiles,
                                 m_keepSessionIfEmpty);
}

// relaunchSession vive en mainwindowsession.cpp.

void MainWindow::showSymbolPicker()
{
    // No modal y uno para toda la ventana: se queda abierto para insertar varios símbolos, y
    // cada uno va al documento que se esté viendo en ese momento, no al de cuando se abrió.
    if (!m_symbolPicker) {
        m_symbolPicker = new SymbolPicker(this);
        connect(m_symbolPicker, &SymbolPicker::symbolChosen, this, [this](const QString &symbol) {
            // Con el diálogo delante, el panel de la vista dividida en el que se escribía ya
            // no tiene el foco, pero la ventana lo recuerda.
            QTextEdit *source = m_stack->split()->sourceEditor();
            QTextEdit *editor = focusWidget() == source ? source : m_stack->activeEditor();
            if (editor != source)
                m_stack->insertPlainText(symbol);
            else
                source->insertPlainText(symbol);
        });
    }
    m_symbolPicker->show();
    m_symbolPicker->raise();
    m_symbolPicker->activateWindow();
}

void MainWindow::showHelpDialog()
{
    // Único y no modal: si ya existe, solo lo trae al frente. Así el usuario
    // puede dejarlo abierto a un lado mientras escribe.
    if (!m_helpDialog)
        m_helpDialog = new HelpDialog(this);
    m_helpDialog->show();
    m_helpDialog->raise();
    m_helpDialog->activateWindow();
}

void MainWindow::showAboutDialog()
{
    const QString version = tr("Versión %1").arg(QStringLiteral(APP_VERSION));
    const QString author = tr("Desarrollado por Manuel Arias Calleja");
    const QString summary = tr("Editor WYSIWYG de Markdown en Qt6 + C++17.");

    QMessageBox box(this);
    // El zoom de la interfaz le fija la fuente al pulirlo (filtro de MainWindow), y
    // eso no pasa hasta mostrarlo. Se adelanta aquí porque abajo se mide el texto con
    // la fuente de la caja: si no, se mediría con la base y saldría estrecha.
    box.ensurePolished();
    box.setWindowTitle(tr("Acerca de"));
    // La foto tampoco sigue a la fuente por sí sola: se escala al mismo factor que
    // el texto para que no se quede diminuta al lado con el zoom subido.
    const QPixmap photo =
        QPixmap(QStringLiteral(":/icons/manuel-arias-calleja.jpg"))
            .scaledToWidth(qRound(160 * uiScaleFactor()), Qt::SmoothTransformation);
    box.setIconPixmap(photo);
    box.setTextFormat(Qt::RichText);
    box.setText(QStringLiteral("<h3>md-editor</h3>")
                + QStringLiteral("<p>") + version + QStringLiteral("</p>")
                + QStringLiteral("<p>") + author + QStringLiteral("</p>")
                + QStringLiteral("<p>") + summary + QStringLiteral("</p>"));
    box.setStandardButtons(QMessageBox::Ok);
    // El ancho del texto lo decide QMessageBox, y a la medida de la fuente base: con
    // el zoom subido, en esos píxeles cabe menos y las frases se partían por donde no
    // toca. No sirve quitarle el ajuste de línea al rótulo (QMessageBox se lo vuelve
    // a poner al mostrarse); lo que sí respeta es el mínimo de su rejilla, así que se
    // le mete un espaciador del ancho que piden las frases medidas con la fuente
    // real. Son tres líneas cortas: no hay riesgo de salirse de la pantalla.
    if (auto *grid = qobject_cast<QGridLayout *>(box.layout())) {
        const QFontMetrics fm(box.font());
        int text = 0;
        for (const QString &line : {version, author, summary})
            text = qMax(text, fm.horizontalAdvance(line));
        grid->addItem(new QSpacerItem(photo.width() + text + fm.height() * 4, 0,
                                      QSizePolicy::Minimum, QSizePolicy::Fixed),
                      grid->rowCount(), 0, 1, grid->columnCount());
    }
    box.exec();
}


void MainWindow::showStatusMessage(const QString &text, int timeout)
{
    statusBar()->showMessage(text, timeout);
    // Un lector de pantalla no lee la barra de estado cuando cambia, así que el
    // mensaje pasaría desapercibido. QAccessibleAnnouncementEvent (Qt 6.8+) lo
    // anuncia sin mover el foco. En Qt < 6.8 no existe el evento: degrada a solo
    // visual (el mensaje sigue saliendo en la barra). Solo si hay un lector activo.
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (!text.isEmpty() && QAccessible::isActive()) {
        QAccessibleAnnouncementEvent ev(this, text);
        QAccessible::updateAccessibility(&ev);
    }
#endif
}

void MainWindow::updateWordCount()
{
    if (!m_countLabel)
        return;

    QTextEdit *ed = m_stack->activeEditor();
    const QTextCursor cursor = ed->textCursor();
    const bool hasSelection = cursor.hasSelection();

    const QString text = hasSelection ? cursor.selectedText() : ed->toPlainText();
    const mdstats::DocStats st = mdstats::analyze(text);

    // El count de numerus produce el plural correcto en cada idioma (relevante en
    // polaco/rumano, de reglas complejas, y evita el «1 palabra(s)»); el número lo
    // pone `groupedNumber` en `%1` para que palabras y caracteres se agrupen igual
    // (%Ln heredaba la regla CLDR que no agrupa los 4 dígitos: «1234» vs «12.345»).
    QString count = tr("%1 palabra(s)", nullptr, st.words).arg(groupedNumber(st.words))
                    + QStringLiteral(" · ")
                    + tr("%1 carácter(es)", nullptr, st.chars).arg(groupedNumber(st.chars));
    // Tiempo de lectura estimado: cualquier texto cuenta al menos como 1 min.
    const int minutes =
        st.words > 0 ? std::max(1, static_cast<int>(std::ceil(st.readingMinutes))) : 0;
    if (minutes > 0)
        count += QStringLiteral(" · ") + formatReadingTime(minutes);
    if (hasSelection)
        count.prepend(tr("Selección: "));
    m_countLabel->setText(count);
}

void MainWindow::updateLineColumn()
{
    // isHidden() y no !isVisible(): al arrancar, la ventana aún no se ve, pero el rótulo saldrá.
    if (!m_lineColLabel || m_lineColLabel->isHidden())
        return;  // oculto: no malgastar trabajo en cada movimiento del cursor
    const QTextCursor cursor = m_stack->activeEditor()->textCursor();
    // 1-based para el usuario; «línea» = bloque (en fuente, la línea del Markdown).
    m_lineColLabel->setText(tr("Ln %1, Col %2")
                                .arg(cursor.blockNumber() + 1)
                                .arg(cursor.positionInBlock() + 1));
}

void MainWindow::updateProblem()
{
    if (!m_problemButton)
        return;
    const QString problem = m_stack->problemText();
    m_problemButton->setVisible(!problem.isEmpty());
    constexpr int kMaxShown = 80;
    QString shown = problem.left(kMaxShown);
    if (shown.size() < problem.size())
        shown += QChar(0x2026);
    m_problemButton->setText(QStringLiteral("⚠ ") + mdtext::escapeMnemonic(shown));
    m_problemButton->setAccessibleName(problem);
    // La etiqueta <a> del mensaje no es formato.
    m_problemButton->setToolTip(QStringLiteral("<p>%1</p>").arg(
        tr("%1. Pulsa para ir ahí.").arg(problem).toHtmlEscaped()));
}

void MainWindow::showDocumentStatistics()
{
    const mdstats::DocStats st = mdstats::analyze(m_stack->activeEditor()->toPlainText());
    const int minutes =
        st.words > 0 ? std::max(1, static_cast<int>(std::ceil(st.readingMinutes))) : 0;

    // groupedNumber agrupa las cifras según el idioma (12.345) igual que la barra de
    // estado, sin la excepción CLDR que dejaba los 4 dígitos sin separador.
    QDialog dlg(this);
    dlg.setWindowTitle(tr("Estadísticas del documento"));
    auto *form = new QFormLayout(&dlg);
    form->addRow(tr("Palabras:"), new QLabel(groupedNumber(st.words), &dlg));
    form->addRow(tr("Caracteres:"), new QLabel(groupedNumber(st.chars), &dlg));
    form->addRow(tr("Caracteres (sin espacios):"),
                 new QLabel(groupedNumber(st.charsNoSpaces), &dlg));
    form->addRow(tr("Párrafos:"), new QLabel(groupedNumber(st.paragraphs), &dlg));
    form->addRow(tr("Frases:"), new QLabel(groupedNumber(st.sentences), &dlg));
    form->addRow(tr("Tiempo de lectura:"),
                 new QLabel(formatReadingTime(minutes), &dlg));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    form->addRow(buttons);

    dlg.exec();
}

QString MainWindow::formatReadingTime(int minutes) const
{
    // Menos de una hora: minutos con plural localizado, como antes.
    if (minutes < 60)
        return tr("~%n min", nullptr, minutes);
    // A partir de 60 min se reparte en horas + minutos («~1 h 15 min», «~2 h»).
    // «h»/«min» son símbolos internacionales; groupedNumber agrupa las horas si
    // llegaran a miles. Se separan las horas de los minutos para poder omitir el
    // «0 min» cuando el tiempo es un número entero de horas.
    const int h = minutes / 60;
    const int m = minutes % 60;
    const QString hours = groupedNumber(h);
    if (m == 0)
        return tr("~%1 h").arg(hours);
    return tr("~%1 h %2 min").arg(hours).arg(m);
}

// El zoom/escalado de toda la interfaz (zoomInText/applyZoom/applyChromeZoom/…)
// vive en mainwindowzoom.cpp para aligerar este fichero.

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    // m_distraction puede no existir aún durante la construcción.
    if (m_distraction && m_distraction->isActive())
        m_distraction->updateLayout();  // el tamaño en pantalla completa llega aquí
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    // Ya con la ventana en su pantalla, regenera los iconos a la dpr real (ver el
    // comentario de la declaración). Es idempotente y barato (7 pixmaps pequeños),
    // así que rehacerlo en cada show también cubre mover la ventana a un monitor
    // de distinta densidad y reaparecer tras minimizar.
    updateToolBarIcons();
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    // Los iconos de la barra van horneados con un color e impresos a una dpr
    // concretos, así que hay que rehacerlos cuando cambia cualquiera de los dos.
    // Punto ÚNICO y robusto (independiente de qué pestaña/controlador disparó el
    // tema): el texto de la barra sigue la paleta solo; los iconos, no, y aquí
    // `qApp->palette()` ya está actualizada, de modo que la tinta vuelve a
    // contrastar con el fondo de la barra. Cubre cambio de tema, de esquema del
    // SO y luz cálida (y la dpr, en Qt 6.6+).
    const QEvent::Type t = event->type();
    if (t == QEvent::ApplicationPaletteChange || t == QEvent::PaletteChange
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        || t == QEvent::DevicePixelRatioChange
#endif
    )
        updateToolBarIcons();
}



// startSession vive en mainwindowsession.cpp.

EditorStack *MainWindow::stackAt(int index) const
{
    if (!m_tabs)
        return nullptr;
    if (index < 0)
        index = m_tabs->currentIndex();
    return qobject_cast<EditorStack *>(m_tabs->widget(index));
}

EditorStack *MainWindow::addTab()
{
    auto *stack = new EditorStack(m_findBar, m_outline, m_theme, this);
    // El filtro de eventos de la ventana consulta m_stack; fíjalo ya (aún antes de
    // añadir la pestaña) para que ningún evento de layout llegue con m_stack a un
    // documento previo o nulo. setActiveStack lo reconfirmará al activarse.
    m_stack = stack;
    connectStack(stack);
    // El filtro de eventos de la ventana opera sobre los editores de cada documento
    // (zoom con Ctrl+rueda, enlaces, fórmulas atómicas, listas en el fuente).
    stack->editor()->viewport()->installEventFilter(this);
    stack->editor()->viewport()->setMouseTracking(true);
    stack->editor()->installEventFilter(this);
    stack->split()->sourceEditor()->installEventFilter(this);
    if (m_sourceModeAction)        // si los menús ya existen, dale las acciones
        configureStack(stack);
    if (m_autosaving)
        stack->file()->startAutosave();
    const int idx = m_tabs->addTab(stack, tr("Sin título"));
    m_tabs->setCurrentIndex(idx);  // dispara setActiveStack
    return stack;
}

void MainWindow::setActiveStack(EditorStack *stack)
{
    if (!stack)
        return;
    m_stack = stack;
    for (int i = 0; i < m_tabs->count(); ++i)
        if (EditorStack *other = stackAt(i))
            other->setActive(other == stack);

    // El control del tema (único de la ventana) se reapunta al editor/resaltador de
    // la pestaña activa: recolorea sus enlaces y fija su resaltado al tema vigente.
    if (m_theme)
        m_theme->retarget(stack->editor(), stack->highlighter());

    // «Editar → reconstruir esquema» se reengancha al documento activo (solo él
    // alimenta el esquema compartido).
    disconnect(m_outlineEditConn);
    m_outlineEditConn = connect(stack->editor()->document(),
                                &QTextDocument::contentsChanged, this, [this] {
        if (!m_stack->split()->sourceMode())
            m_outlineTimer->start();
    });
    // El temporizador de contexto, y nada de m_stack dentro: al cerrar la ventana llega un
    // último aviso con la pestaña a medio destruir.
    disconnect(m_outlineSourceConn);
    m_outlineSourceConn = connect(stack->split()->sourceEditor(), &QTextEdit::textChanged,
                                  m_outlineTimer, qOverload<>(&QTimer::start));

    // Aplica el zoom actual a los editores de este documento (las otras pestañas
    // mantienen su fuente hasta que se activan).
    if (m_baseFontPointSize > 0) {
        QFont ef = stack->editor()->font();
        ef.setPointSizeF(chromezoom::scaledPointSize(m_baseFontPointSize, m_zoomDelta));
        stack->editor()->setFont(ef);
        QFont sf = stack->split()->sourceEditor()->font();
        sf.setPointSizeF(chromezoom::scaledPointSize(m_baseSourceFontPointSize, m_zoomDelta));
        stack->split()->sourceEditor()->setFont(sf);
        // Y las imágenes del documento al mismo factor (Qt no las escala con la fuente).
        stack->setContentScale(uiScaleFactor());
    }

    // Barra de búsqueda al editor activo (oculta al cambiar); esquema del activo.
    if (m_findBar) {
        m_findBar->setEditor(stack->activeEditor());
        m_findBar->hide();
        // Limpia el resaltado de coincidencias que hubiera en cualquier pestaña: la
        // barra se ha ocultado y sus posiciones eran del documento anterior.
        for (int i = 0; i < m_tabs->count(); ++i)
            if (EditorStack *s = stackAt(i))
                s->setSearchMatches({});
    }
    refreshOutline();

    // Estado de las acciones dependientes del documento (si ya hay menús).
    if (m_sourceModeAction) {
        m_sourceModeAction->setChecked(stack->split()->sourceMode()
                                       && !stack->split()->isLiteral());
        m_splitAction->setChecked(stack->split()->hasSidePanel());
        // Las acciones WYSIWYG son únicas y compartidas: re-sincroniza su estado
        // habilitado con el modo de ESTA pestaña (la anterior pudo dejarlas
        // deshabilitadas en modo fuente y nadie las re-habilitaba).
        stack->split()->syncActionsToMode();
        stack->refreshFormatActions();
        stack->table()->updateActions();
    }
    // El modo sin distracciones es de la ventana pero opera sobre el editor de una
    // pestaña: al cambiar de documento se traslada al editor/split del activo en
    // vez de salirse (si está activo lo mantiene; si no, solo recuerda el destino).
    if (m_distraction)
        m_distraction->retarget(stack->editor(), stack->split());

    // Una pestaña en segundo plano pudo cambiar en disco sin que se atendiera el
    // aviso (solo se procesa para la activa). Al activarla, re-comprueba el disco;
    // diferido, para no abrir un diálogo modal dentro del propio cambio de pestaña.
    if (stack->diskWatcher())
        QTimer::singleShot(0, stack->diskWatcher(), [w = stack->diskWatcher()] { w->recheck(); });

    // Título, indicador de modificado y recuento del documento activo.
    setWindowModified(stack->hasChanges());
    const QString file = stack->documentIo()->currentFile();
    setWindowTitle(tr("%1[*] — md-editor")
                       .arg(file.isEmpty() ? tr("Sin título") : QFileInfo(file).fileName()));
    updateWordCount();
    updateLineColumn();
    updateProblem();
    warnIfMissing();  // de una pestaña en segundo plano no se avisa cuando pasa
}

void MainWindow::warnIfMissing()
{
    if (m_stack->documentIo()->isMissingOnDisk())
        showStatusMessage(tr("El archivo se eliminó o movió en disco."), 6000);
}

void MainWindow::newTab()
{
    // documento nuevo vacío en una pestaña nueva
    addTab()->spell()->applyLanguage();  // no hay documentLoaded que lo haga
}

void MainWindow::newPlainTextTab()
{
    EditorStack *stack = addTab();
    stack->documentIo()->reset(mdformat::Id::PlainText);
    stack->spell()->applyLanguage();
}

void MainWindow::cycleTab(int delta)
{
    const int n = m_tabs->count();
    if (n <= 1)
        return;  // una sola pestaña: nada que rotar
    const int idx = (m_tabs->currentIndex() + delta % n + n) % n;
    m_tabs->setCurrentIndex(idx);  // dispara setActiveStack
}

void MainWindow::showTabContextMenu(const QPoint &pos)
{
    QTabBar *bar = m_tabs->tabBar();
    const int index = bar->tabAt(pos);
    if (index < 0)
        return;  // clic derecho en zona vacía de la barra: sin menú
    // Con el menú abierto la pestaña puede pasar a otra ventana y cerrarse.
    const QPointer<EditorStack> stack = stackAt(index);
    if (!stack)
        return;
    // Datos derivados de la ruta (lógica pura, sin GUI): qué copiar y qué carpeta
    // abrir. Si el documento aún no está en disco, las acciones van deshabilitadas.
    const tabmenu::FileInfo info =
        tabmenu::infoForPath(stack->documentIo()->currentFile());

    QMenu menu(this);
    QAction *openFolder = menu.addAction(tr("Abrir carpeta contenedora"));
    QAction *copyName = menu.addAction(tr("Copiar nombre del archivo"));
    QAction *copyPath = menu.addAction(tr("Copiar ruta completa"));
    openFolder->setEnabled(info.hasFile);
    copyName->setEnabled(info.hasFile);
    copyPath->setEnabled(info.hasFile);
    // Con una sola pestaña no tiene sentido (quedaría la ventana de origen vacía).
    QAction *newWindow = nullptr;
    if (m_tabs->count() > 1) {
        menu.addSeparator();
        newWindow = menu.addAction(tr("Abrir en una nueva ventana"));
        newWindow->setEnabled(info.hasFile);
    }

    const QAction *chosen = menu.exec(bar->mapToGlobal(pos));
    if (chosen == openFolder)
        QDesktopServices::openUrl(QUrl::fromLocalFile(info.containingFolder));
    else if (chosen == copyName)
        QApplication::clipboard()->setText(info.fileName);
    else if (chosen == copyPath)
        QApplication::clipboard()->setText(info.fullPath);
    else if (newWindow && chosen == newWindow && stack)
        openInNewWindow(stack);
}

int MainWindow::handoffCursor(const EditorStack *stack)
{
    const QTextEdit *primary = stack->split()->primaryEditor();
    return stack->activeEditor() == primary ? primary->textCursor().position() : -1;
}

void MainWindow::openInNewWindow(EditorStack *stack)
{
    const QString path = stack->documentIo()->currentFile();
    if (path.isEmpty())
        return;
    // Lo que la ventana nueva cargue es lo que hay en disco: los cambios pendientes
    // se guardan (o descartan) antes, con la pregunta de siempre; cancelar aborta.
    m_tabs->setCurrentWidget(stack);
    if (!stack->file()->maybeHandOver())
        return;
    launchNewWindow(stack);
}

void MainWindow::launchNewWindow(EditorStack *stack)
{
    const QString path = stack->documentIo()->currentFile();
    QStringList args{QStringLiteral("--new-window")};
    if (const int cursor = handoffCursor(stack); cursor >= 0)
        args << QStringLiteral("--cursor=%1").arg(cursor);
    if (!m_instanceName.isEmpty())
        args << QStringLiteral("--handoff-from=") + m_instanceName;
    args << QStringLiteral("--") << path;
    if (!QProcess::startDetached(QCoreApplication::applicationFilePath(), args))
        showStatusMessage(tr("No se pudo abrir una nueva ventana."));
}

void MainWindow::refreshOutline()
{
    m_outlineTimer->stop();
    const SplitViewController *split = m_stack->split();
    const mdformat::Syntax syntax = m_stack->documentIo()->format().syntax;
    if (!split->isLiteral() || !mddataoutline::supports(syntax)) {
        // En un literal sin esquema el documento WYSIWYG está vacío: así se vacía el panel en
        // vez de dejar a la vista los encabezados de la pestaña anterior.
        if (!split->sourceMode() || split->isLiteral())
            m_outline->rebuild(m_stack->editor()->document());
        m_outlineTimer->setInterval(300);
        return;
    }
    if (!m_outline->isVisible())
        return;
    QElapsedTimer spent;
    spent.start();
    m_outline->rebuild(mddataoutline::outlineOf(m_stack->documentIo()->literalText(), syntax));
    // Como la comprobación de errores: con un archivo enorme se espera a una pausa más larga.
    m_outlineTimer->setInterval(int(qBound(qint64(300), spent.elapsed() * 4, qint64(3000))));
}

void MainWindow::toggleOutlineFocus()
{
    // Si el esquema ya tiene el foco, devuélvelo al editor activo (alternancia).
    if (m_outline->treeHasFocus()) {
        m_stack->activeEditor()->setFocus(Qt::TabFocusReason);
        return;
    }
    // Si está oculto, muéstralo (toggleViewAction sincroniza su marca con la
    // visibilidad del dock, así que F9 sigue reflejando el estado).
    if (m_outline->isHidden())
        m_outline->show();
    m_outline->focusTree();
}

QString MainWindow::dialogStartDir() const
{
    // Preferimos la carpeta del documento activo (donde probablemente esté el
    // siguiente); luego la del último documento abierto (sobrevive a un documento
    // nuevo sin guardar); por último, la carpeta personal.
    const QString current = m_stack ? m_stack->documentIo()->currentFile() : QString();
    if (!current.isEmpty())
        return QFileInfo(current).absolutePath();
    const QString last = AppSettings::lastFile();
    if (!last.isEmpty())
        return QFileInfo(last).absolutePath();
    return QDir::homePath();
}

void MainWindow::openInTab()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Abrir"), dialogStartDir(),
        tr("Documentos compatibles (%1);;Todos los archivos (*)").arg(mdformat::allPatterns()));
    if (!path.isEmpty())
        openPathInTab(path);
}

void MainWindow::importHtml()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Importar HTML"), dialogStartDir(),
        tr("Páginas HTML (*.html *.htm);;Todos los archivos (*)"));
    if (path.isEmpty())
        return;

    QByteArray bytes;
    if (QString error; !mdfile::read(path, &bytes, &error)) {
        mdfileerr::showError(this, tr("No se pudo importar"),
                             tr("No se pudo leer «%1».").arg(QDir::toNativeSeparators(path)),
                             path, error, mdfileerr::Op::Read);
        return;
    }
    QString language = AppSettings::language();
    if (language.isEmpty())
        language = QLocale::system().name();
    QString html = mdimport::decodeHtml(bytes, language);
    // Una página antigua que no dice en qué está escrita: lo decide el usuario, como al abrirla.
    const QList<mdlegacy::Encoding> encodings = mdimport::doubtfulEncodings(bytes, language);
    if (!encodings.isEmpty()) {
        LegacyEncodingDialog dialog(path, bytes, encodings, this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        html = mdlegacy::decode(bytes, dialog.encoding());
    }
    const QString markdown =
        mdimport::htmlFileToMarkdown(html, QFileInfo(path).absolutePath());

    // Documento nuevo sin título en una pestaña nueva (como «Nuevo desde plantilla»):
    // no pisa el HTML de origen y cuenta como modificado para que no se pierda sin avisar.
    addTab();
    m_stack->file()->newFromTemplate(markdown);
}

void MainWindow::importEpub()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Importar EPUB"), dialogStartDir(),
        tr("Libros EPUB (*.epub);;Todos los archivos (*)"));
    if (path.isEmpty())
        return;

    QByteArray bytes;
    if (QString error; !mdfile::read(path, &bytes, &error)) {
        mdfileerr::showError(this, tr("No se pudo importar"),
                             tr("No se pudo leer «%1».").arg(QDir::toNativeSeparators(path)),
                             path, error, mdfileerr::Op::Read);
        return;
    }
    const QString mediaDir = mdimport::freeMediaDirFor(path);
    mdimport::EpubReport report;
    const QString markdown = mdimport::epubToMarkdown(bytes, mediaDir, &report);
    if (report.tooBig) {
        QMessageBox box(QMessageBox::Warning, tr("No se pudo importar"),
                        tr("«%1» ocupa demasiado al descomprimirlo.")
                            .arg(QFileInfo(path).fileName()),
                        QMessageBox::Ok, this);
        box.setInformativeText(tr(
            "Su texto es mucho más grande que el de cualquier libro, y leerlo podría dejar el "
            "equipo sin memoria. Seguramente el archivo está dañado o preparado a propósito."));
        box.exec();
        return;
    }
    if (markdown.isEmpty()) {
        QMessageBox box(QMessageBox::Warning, tr("No se pudo importar"),
                        tr("No se pudo sacar texto de «%1».")
                            .arg(QFileInfo(path).fileName()),
                        QMessageBox::Ok, this);
        // El DRM es la causa más común con diferencia: casi todo libro comprado lo
        // lleva, y desde fuera es un EPUB como cualquier otro.
        box.setInformativeText(tr(
            "Puede que el libro esté protegido con DRM (los comprados en tiendas "
            "suelen estarlo), que esté dañado o que no sea realmente un EPUB. Prueba "
            "con una copia sin DRM o ábrelo y vuelve a exportarlo desde un programa "
            "como Calibre."));
        box.exec();
        return;
    }
    addTab();
    m_stack->file()->newFromTemplate(markdown);
    if (report.lostImages > 0)
        showStatusMessage(tr("No se han podido sacar %n imagen(es) del libro.", nullptr,
                             report.lostImages), 8000);
    else if (report.images > 0)
        showStatusMessage(tr("Imágenes extraídas a: %1").arg(mediaDir), 8000);
}

void MainWindow::importWithPandoc()
{
    if (!mdimport::pandocAvailable()) {
        QMessageBox box(QMessageBox::Information, tr("Falta Pandoc"),
                        tr("Para importar DOCX, ODT, RTF, LaTeX y otros formatos hace "
                           "falta Pandoc, un programa aparte que no está instalado."),
                        QMessageBox::Ok, this);
        box.setInformativeText(
            tr("Instálalo con:\n\n    %1\n\no descárgalo de "
               "https://pandoc.org/installing.html. No hace falta reiniciar md-editor: "
               "basta con volver a importar.")
                .arg(mdimport::pandocInstallCommand()));
        box.setTextInteractionFlags(Qt::TextSelectableByMouse);
        box.exec();
        return;
    }

    const QString path = QFileDialog::getOpenFileName(
        this, tr("Importar con Pandoc"), dialogStartDir(),
        tr("Documentos compatibles (%1);;Todos los archivos (*)")
            .arg(mdimport::pandocFilePattern()));
    if (path.isEmpty())
        return;

    // Las imágenes incrustadas se extraen a `<nombre>-media`, junto al documento de
    // origen; sin eso se pierden (Pandoc las referenciaría por una ruta que solo
    // existe DENTRO del paquete).
    const QString mediaDir = mdimport::freeMediaDirFor(path);

    QProcess pandoc;
    pandoc.setWorkingDirectory(QFileInfo(path).absolutePath());  // las rutas relativas son de ahí
    const auto run = [&](bool sandbox) {
        pandoc.start(QStringLiteral("pandoc"),
                     mdimport::pandocArguments(path, mediaDir, sandbox));
        // Síncrono: la importación es una acción puntual y el resultado se necesita ya.
        return pandoc.waitForFinished(30000);
    };
    bool finished = run(true);
    QString errors = QString::fromUtf8(pandoc.readAllStandardError()).trimmed();
    // Lo que el documento necesita para convertirse y la protección no deja leer.
    QString needed = finished && pandoc.exitCode() != 0 ? mdimport::neededFile(errors) : QString();
    const bool isRemote = needed.contains(QLatin1String("://"));
    const bool isThere =
        !needed.isEmpty() && (isRemote || QFileInfo(QFileInfo(path).absoluteDir(), needed).isFile());
    if (finished && pandoc.exitCode() != 0 && (isThere || mdimport::lacksSandbox(errors))) {
        QMessageBox box(QMessageBox::Warning, tr("Importar con Pandoc"),
                        tr("¿Confías en «%1»?").arg(QFileInfo(path).fileName()),
                        QMessageBox::NoButton, this);
        box.setInformativeText(isThere
            ? tr("Para convertirlo hay que leer también «%1». Si sigues, Pandoc podrá leer "
                 "cualquier archivo de tu equipo y conectarse a internet si el documento lo "
                 "pide. Impórtalo solo si sabes de dónde viene.").arg(needed)
            : tr("Tu versión de Pandoc es anterior a la 2.15 y no se le puede impedir que, al "
            "convertir el documento, lea otros archivos de tu equipo o se conecte a internet "
            "si el documento lo pide. Impórtalo solo si sabes de dónde viene."));
        QPushButton *import = box.addButton(tr("Importar de todos modos"), QMessageBox::AcceptRole);
        box.setDefaultButton(box.addButton(QMessageBox::Cancel));
        box.exec();
        if (box.clickedButton() != import)
            return;
        finished = run(false);
        errors = QString::fromUtf8(pandoc.readAllStandardError()).trimmed();
        needed = mdimport::neededFile(errors);
    }
    if (!finished || pandoc.exitStatus() != QProcess::NormalExit || pandoc.exitCode() != 0) {
        QMessageBox box(QMessageBox::Warning, tr("No se pudo importar"),
                        tr("Pandoc no pudo convertir «%1».").arg(QFileInfo(path).fileName()),
                        QMessageBox::Ok, this);
        QString info = !finished && pandoc.error() == QProcess::Timedout
            ? tr("La conversión tardó más de 30 segundos y se canceló. Si el documento "
                 "es muy grande, conviértelo desde una terminal, sin límite de tiempo:"
                 "\n\n    pandoc \"%1\" -t gfm -o documento.md")
                  .arg(QDir::toNativeSeparators(path))
            : !needed.isEmpty()
            ? tr("Necesita otro archivo que no se encuentra: «%1».").arg(needed)
            : tr("Puede que el archivo esté dañado, protegido con contraseña, o que su "
                 "extensión no corresponda a su formato real. Prueba a abrirlo con su "
                 "programa original y guardarlo de nuevo.");
        if (!errors.isEmpty())
            info += QStringLiteral("\n\n") + tr("Motivo que da Pandoc: %1").arg(errors);
        box.setInformativeText(info);
        box.setTextInteractionFlags(Qt::TextSelectableByMouse);
        box.exec();
        return;
    }
    QStringList folders;
    if (QByteArray latex; path.endsWith(QLatin1String(".tex"), Qt::CaseInsensitive)
                          && mdfile::read(path, &latex, nullptr))
        folders = mdimport::graphicsFolders(QString::fromUtf8(latex));
    // Lo que GFM no sabe expresar, Pandoc lo emite como HTML crudo; y el editor
    // carga sin HTML, así que se vería como texto literal. Se rescatan las
    // cosas que importan: las imágenes con tamaño (`<img>`), las tablas con
    // celdas combinadas, multipárrafo o anidadas (`<table>`) y los subíndices.
    // Las tablas, antes: una imagen ya convertida dentro de una no dejaría leer su HTML.
    QStringList missingImages;
    const QString markdown = mdimport::inlineTagsToMarkdown(mdimport::repairImages(
        mdimport::htmlTablesToMarkdown(QString::fromUtf8(pandoc.readAllStandardOutput())),
        mediaDir, QFileInfo(path).absolutePath(), folders, &missingImages));
    if (markdown.trimmed().isEmpty()) {
        QMessageBox box(QMessageBox::Information, tr("No se pudo importar"),
                        tr("«%1» no contiene texto que importar.")
                            .arg(QFileInfo(path).fileName()),
                        QMessageBox::Ok, this);
        box.setInformativeText(tr(
            "Pandoc lo leyó sin errores, pero el resultado está vacío. Suele pasar con "
            "documentos que solo tienen imágenes (por ejemplo, páginas escaneadas), "
            "cuyo texto no se puede extraer."));
        box.exec();
        return;
    }
    addTab();
    m_stack->file()->newFromTemplate(markdown);
    // Pandoc solo crea la carpeta si había imágenes: si existe, avisamos de dónde
    // quedaron (son ficheros nuevos en la carpeta del usuario, y las rutas del
    // Markdown apuntan ahí).
    if (QFileInfo::exists(mediaDir))
        showStatusMessage(tr("Imágenes extraídas a: %1").arg(mediaDir), 8000);
    if (const QStringList skipped = mdimport::skippedIncludes(errors); !skipped.isEmpty()) {
        QMessageBox box(QMessageBox::Information, tr("Importar con Pandoc"),
                        tr("Falta el contenido de otros archivos que el documento incluye."),
                        QMessageBox::Ok, this);
        box.setInformativeText(
            tr("Por seguridad, al importar solo se lee el archivo elegido. No se ha incluido:"
               "\n\n%1\n\nSi los necesitas, impórtalos por separado.")
                .arg(skipped.mid(0, 10).join(QLatin1Char('\n'))));
        box.exec();
    }
    if (!missingImages.isEmpty()) {
        QMessageBox box(QMessageBox::Information, tr("Importar con Pandoc"),
                        tr("Faltan imágenes que el documento cita."), QMessageBox::Ok, this);
        box.setInformativeText(
            tr("No están en la carpeta de «%1»:\n\n%2\n\nCópialas ahí, con ese nombre, y vuelve a "
               "importarlo para verlas.")
                .arg(QFileInfo(path).fileName(),
                     missingImages.mid(0, 10).join(QLatin1Char('\n'))));
        box.exec();
    }
}

void MainWindow::saveAsTemplate()
{
    // Cuerpo actual con su front matter delante (como al guardar), para que la
    // plantilla conserve los metadatos (title, date…).
    const QString body = m_stack->file()->draftText();

    runTemplatesDialog(&body);
}

void MainWindow::manageTemplates()
{
    runTemplatesDialog(nullptr);
}

void MainWindow::runTemplatesDialog(const QString *newBody)
{
    const QList<mdusertemplate::UserTemplate> before = AppSettings::userTemplates();
    UserTemplatesDialog dialog(before, this);
    if (newBody)
        dialog.startNewFromBody(*newBody);
    if (dialog.exec() != QDialog::Accepted)
        return;
    // Otra ventana ha podido guardar las suyas con el diálogo abierto.
    AppSettings::setUserTemplates(
        mdsettings::merged(before, dialog.templates(), AppSettings::userTemplates()));
    rebuildTemplateMenu();
}

MainWindow::~MainWindow()
{
    // El filtro está también en QApplication: mientras se destruyen los hijos
    // (m_tabs incluido) aún le llegarían eventos y tocaría punteros ya liberados.
    qApp->removeEventFilter(this);
}

void MainWindow::closeTab(int index)
{
    closeTabImpl(index, true);
}

void MainWindow::closeTabImpl(int index, bool remember)
{
    EditorStack *stack = stackAt(index);
    if (!stack)
        return;
    QWidget *const previous = m_tabs->currentWidget();
    // Al pasarlo a otra ventana ya se preguntó, y lo que entonces se descartó no se vuelve a
    // ofrecer: guardarlo ahora pisaría el archivo que la otra tiene abierto.
    if (stack->hasChanges() && (remember || !stack->file()->handedOverAsIs())) {
        m_tabs->setCurrentWidget(stack);  // que se vea por qué documento se pregunta
        if (!stack->file()->maybeSave())
            return;  // el usuario canceló
    }
    // La pestaña se cierra limpiamente (guardada o descartada): su borrador de
    // recuperación es basura. Sin esto, reaparecería como falso «documento con
    // cambios sin guardar» en el siguiente arranque.
    if (stack->recovery())
        stack->recovery()->clearDraft();
    // Recuerda su ruta para poder reabrirla (solo documentos con archivo en disco).
    if (remember) {
        stack->file()->rememberCursorPosition();
        closedtabs::push(m_closedTabs, stack->documentIo()->currentFile());
    }
    if (m_tabs->count() == 1) {
        stack->documentIo()->reset();  // última pestaña: queda como documento nuevo
        // Si estaba en modo fuente, el panel de fuente conservaba el texto del
        // documento cerrado (reset solo toca el WYSIWYG): refréscalo para que no
        // muestre —ni permita resucitar— el documento ya cerrado.
        stack->split()->refreshSourceFromDocument();
        stack->spell()->applyLanguage();  // el formato cerrado pudo ir sin corrector
        return;
    }
    // Si se ha cerrado otra que la que se estaba viendo, se sigue en esta.
    m_tabs->setCurrentWidget(previous);
    m_tabs->removeTab(m_tabs->indexOf(stack));
    stack->deleteLater();
    emit openFilesChanged();
}

void MainWindow::reopenClosedTab()
{
    const QString path = closedtabs::pop(m_closedTabs);
    if (path.isEmpty()) {
        showStatusMessage(tr("No hay pestañas cerradas para reabrir."));
        return;
    }
    openPathInTab(path);  // si ya está abierta, salta a ella; si no existe, avisa al cargar
}

void MainWindow::updateTabLabel(EditorStack *stack, bool modified)
{
    if (!m_tabs)
        return;
    const int idx = m_tabs->indexOf(stack);
    if (idx < 0)
        return;
    const QString file = stack->documentIo()->currentFile();
    const QString name = mdtext::escapeMnemonic(
        file.isEmpty() ? tr("Sin título") : QFileInfo(file).fileName());
    // Un punto delante marca los cambios sin guardar (las pestañas no soportan [*]).
    m_tabs->setTabText(idx, modified ? QStringLiteral("• %1").arg(name) : name);
}

// onCurrentFileChanged / onDiskExternalChange / reloadFromDisk viven en
// mainwindowsession.cpp (sesión + recarga de disco).

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Pregunta por CADA documento con cambios sin guardar; si alguno se cancela, no
    // se cierra la ventana. Se muestra cada pestaña antes de su diálogo.
    for (int i = 0; i < m_tabs->count(); ++i) {
        EditorStack *s = stackAt(i);
        if (!s)
            continue;
        m_tabs->setCurrentIndex(i);
        if (!s->file()->maybeSave()) {
            event->ignore();
            return;
        }
    }

    // Cierre limpio: limpia borradores, recuerda cursores y guarda la sesión de
    // pestañas (rutas abiertas) para reabrirla la próxima vez.
    QStringList openFiles;
    for (int i = 0; i < m_tabs->count(); ++i) {
        EditorStack *s = stackAt(i);
        if (!s)
            continue;
        s->recovery()->clearDraft();
        s->file()->rememberCursorPosition();
        const QString f = s->documentIo()->currentFile();
        if (!f.isEmpty())
            openFiles << f;
    }
    // Una ventana que se vació porque su documento pasó a otra, o que arrancó en blanco por
    // haber otra, no tiene sesión que contar: guardaría una lista vacía encima de la suya.
    if (!m_keepSessionIfEmpty || !openFiles.isEmpty())
        AppSettings::setOpenFiles(openFiles);
    // Tamaño/posición y disposición de barras (si se cierra sin distracciones, el
    // controlador devuelve el estado previo a entrar, no la pantalla completa).
    AppSettings::setWindowGeometry(m_distraction->sessionGeometry());
    AppSettings::setWindowState(m_distraction->sessionState());
    AppSettings::setSplitterState(m_stack->split()->splitView()->saveState());
    event->accept();
}
