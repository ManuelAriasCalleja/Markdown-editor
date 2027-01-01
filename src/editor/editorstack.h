#ifndef EDITORSTACK_H
#define EDITORSTACK_H

/// \file
/// \brief Conjunto completo de un documento abierto (editor y sus colaboradores): la unidad por pestaña.

#include <QTextCursor>
#include <QWidget>
#include <QColor>
#include <QString>
#include <QList>
#include <utility>
#include <QTextEdit>  // para QTextEdit::ExtraSelection en las firmas de las capas

#include "find.h"  // mdfind::Match (capa de coincidencias de búsqueda)
#include "moveline.h"  // mdmoveline::Result (comandos de línea)

class QByteArray;
class QTextDocument;
class QKeyEvent;
class FocusEditor;
class ImageObject;
class CodeBlockHighlighter;
class LiteralHighlighter;
class SourceHighlighter;
class HtmlPreview;
class QSplitter;
class QTimer;
class QUrl;
class CodeBlockOverlay;
class TableToolbar;
class DocumentIo;
class ThemeController;
class SpellController;
class DiagramController;
class SplitViewController;
class FormatController;
class TableController;
class FormulaController;
class InsertController;
class ExportController;
class RecoveryManager;
class FileController;
class DiskWatcher;
class FindReplaceBar;
class OutlinePanel;

/// Conjunto completo de un documento abierto: el editor WYSIWYG, su editor de
/// fuente (en `SplitViewController`) y los 15 colaboradores que operan sobre ese
/// documento (E/S, formato, inserción, tablas, fórmulas, exportación, corrector,
/// diagramas, tema, autoguardado, vigilancia de disco…). Es la unidad que, en la
/// edición por pestañas, se multiplica: una instancia por documento abierto.
///
/// `MainWindow` (el *shell*) posee lo que es de ventana —menús, barra de formato,
/// zoom, barra de estado, modo sin distracciones— y habla con el documento activo
/// a través de estos accesores. La barra de búsqueda y el panel de esquema, hoy
/// compartidos por la ventana, se le inyectan en el constructor (los usa
/// `SplitViewController`).
///
/// Las señales reenvían al shell lo que necesita para la ventana (mensajes de
/// estado, marca «modificado», archivo actual, recuentos…); el cableado interno
/// entre colaboradores vive aquí.
class EditorStack : public QWidget
{
    Q_OBJECT

    friend class TestTabLifecycle;

public:
    /// El widget contiene la vista (editor WYSIWYG + fuente). `findBar` y `outline`
    /// son los compartidos de la ventana (los usa SplitViewController). Los
    /// colaboradores se parentan a este widget: así sus diálogos se centran sobre
    /// la ventana y se destruyen al cerrar la pestaña.
    /// `theme` es el control de tema ÚNICO de la ventana (paleta y tinte cálido son
    /// globales): se comparte entre pestañas y no lo posee este widget; se reapunta
    /// a este editor cuando la pestaña se activa.
    EditorStack(FindReplaceBar *findBar, OutlinePanel *outline, ThemeController *theme,
                QWidget *parent = nullptr);
    ~EditorStack() override;

    FocusEditor *editor() const { return m_editor; }
    CodeBlockHighlighter *highlighter() const { return m_highlighter; }
    DocumentIo *documentIo() const { return m_documentIo; }
    ThemeController *theme() const { return m_theme; }
    SpellController *spell() const { return m_spell; }
    DiagramController *diagrams() const { return m_diagrams; }
    SplitViewController *split() const { return m_split; }
    FormatController *format() const { return m_format; }
    TableController *table() const { return m_table; }
    FormulaController *formula() const { return m_formula; }
    InsertController *insert() const { return m_insert; }
    ExportController *exporter() const { return m_export; }
    RecoveryManager *recovery() const { return m_recovery; }
    FileController *file() const { return m_file; }
    DiskWatcher *diskWatcher() const { return m_diskWatcher; }

    /// \brief ¿Hay cambios sin guardar? Cuenta también lo escrito en la vista de código que aún no
    /// se ha volcado al documento, que `DocumentIo::isModified()` no ve.
    bool hasChanges() const;

    /// Editor visible ahora mismo (WYSIWYG o fuente); delega en el split.
    QTextEdit *activeEditor() const;
    /// \brief Pone al día el estado de las acciones de formato con lo que hay bajo el
    /// cursor, salvo que el WYSIWYG esté oculto (ahí van deshabilitadas).
    void refreshFormatActions();

    /// \brief ¿Es la pestaña que se está viendo? Las acciones de formato y de tabla son de la
    /// ventana: las demás, aunque su documento cambie, no las tocan.
    void setActive(bool active) { m_active = active; }

    /// Muestra el overlay del bloque de código (etiqueta de lenguaje + copiar) si
    /// `viewportPos` cae sobre un fence; si no, lo oculta. Lo llama el filtro de
    /// eventos de la ventana al mover el ratón sobre el editor visual.
    void updateCodeBlockOverlay(const QPoint &viewportPos);
    /// Oculta el overlay del bloque de código.
    void hideCodeBlockOverlay();

    /// Si el cursor está en una tabla, salta a la celda siguiente (`forward`) o
    /// anterior seleccionando su contenido, como una hoja de cálculo; en la última
    /// celda, `forward` añade una fila. Devuelve false si no hay tabla bajo el cursor
    /// (para que Tab siga su curso normal). Lo llama el manejador de teclas Tab.
    bool navigateTableCell(bool forward);
    /// Reemplaza el cuerpo Markdown del documento WYSIWYG dejando el modelo al día
    /// (protege/renderiza fórmulas, da borde a tablas y reconstruye el índice). Único punto por el que pasa toda sustitución del
    /// cuerpo (volcado del fuente, recuperación, reordenado del esquema).
    void setBodyMarkdown(const QString &body);

    /// Lo mismo, pero como una edición del usuario: se deshace de una vez. Es lo que usan las
    /// órdenes que reescriben el documento (mover una sección, limpiar el Markdown).
    void replaceBody(const QString &body);

    /// Cambia cada vez que el documento se reescribe entero. Los QTextCursor de antes se quedan al
    /// principio o al final, y no donde estaba lo que señalaban.
    int contentRevision() const { return m_contentRevision; }

    /// Modo «máquina de escribir»: mantiene la línea del cursor centrada en
    /// vertical mientras se escribe. Lo activa/desactiva la ventana por ajuste; al
    /// activarlo, centra ya el editor activo.
    void setTypewriterMode(bool on);

    /// \brief Error del JSON o XML con su línea, para la barra de estado; vacío si no hay.
    QString problemText() const;
    /// \brief Lleva el cursor a ese error.
    void goToProblem();

    /// Resaltado de la línea actual: pinta un fondo sutil a todo el ancho de la
    /// línea del cursor (presentación pura, capa del compositor de extraSelections).
    /// Lo activa/desactiva la ventana por ajuste.
    void setCurrentLineHighlight(bool on);

    /// Resalta todas las coincidencias de la búsqueda en `editor`, que es donde se ha
    /// buscado (nulo = el activo), con los colores que da el tema; la que esté
    /// seleccionada va con los suyos. Lista vacía = sin resaltado. Las posiciones son
    /// del texto plano (1:1 con las del documento). Lo alimenta la barra de búsqueda a
    /// través de la ventana.
    void setSearchMatches(const QList<mdfind::Match> &matches, QTextEdit *editor = nullptr);

    /// Interlineado del editor en porcentaje de la altura natural (100 = sencillo).
    /// Es presentación pura: ni se serializa ni entra en el historial.
    void setLineSpacing(int percent);

    /// Factor de escala del zoom de la interfaz (1.0 = 100 %) para las imágenes del
    /// documento (diagramas y `![]()`), que Qt no escala con la fuente. Lo aplica el
    /// handler `ImageObject` al medir cada imagen; aquí solo se le pasa el factor y se
    /// fuerza un re-maquetado. Presentación pura (no edita el documento): no afecta al
    /// round-trip, ni a «modificado», ni al historial de deshacer. Lo fija MainWindow
    /// al aplicar el zoom y al activar la pestaña.
    void setContentScale(qreal scale);
    /// \brief Abre la página web del documento en el navegador. Este lee del disco, así
    /// que antes ofrece guardar los cambios.
    void openInBrowser();

    /// Inserta texto tal cual en el editor activo.
    void insertPlainText(const QString &text);

    /// Inserta Markdown en el editor activo: crudo en la vista de fuente (es texto
    /// Markdown) y renderizado como fragmento en WYSIWYG. Base de insertSnippet y de
    /// «Insertar → Tabla desde portapapeles».
    void insertMarkdown(const QString &markdown);

    /// Inserta el cuerpo Markdown de un snippet en el editor activo (vía insertMarkdown).
    void insertSnippet(const QString &body);

    /// Limpia/normaliza el Markdown del documento (`mdtidy::tidy`): en la vista de
    /// fuente, sobre su texto; en WYSIWYG, re-serializa, limpia y recarga.
    void cleanMarkdown();

    /// Comandos de línea de la vista de código (sin efecto si el editor activo no es
    /// el de fuente): mover la línea del cursor arriba/abajo, duplicarla, borrarla o
    /// unirla con la siguiente. La lógica pura vive en `mdmoveline`.
    void moveLineUp();
    void moveLineDown();
    void duplicateLine();
    void deleteLine();
    void joinLines();
    /// \brief Ayudas al teclear código (`mdcode`): Intro, Tab, Mayús+Tab y signos que se
    /// cierran solos. En prosa y en Markdown no hace nada.
    /// \return true si se ha ocupado de la tecla.
    bool handleCodeKey(const QKeyEvent *event);
    /// \brief Comenta o descomenta las líneas seleccionadas, si el formato lo permite.
    void toggleComment();
    /// \brief Da formato al JSON o al XML, o lo compacta. Si tiene un error va a él, sin
    /// tocar nada.
    void layOutData(bool compact);

signals:
    /// \brief Apareció, cambió o se corrigió el error de JSON o XML (problemText()).
    void problemChanged();
    /// Mensaje para la barra de estado de la ventana (texto, ms).
    void statusMessage(const QString &text, int timeout);
    /// El contenido difiere (o no) del guardado: la ventana marca el título.
    void windowModifiedChanged(bool modified);
    /// Cambió el archivo asociado (título + recientes + vigilancia de disco).
    void currentFileChanged(const QString &path);
    /// Terminó de cargarse un documento (reconstruir esquema, etc.).
    void documentLoaded();
    /// Hay que recalcular el contador de palabras de la barra de estado.
    void wordCountShouldUpdate();
    /// \brief Se pulsó un enlace en la vista previa de una página web.
    void previewLinkActivated(const QUrl &url);
    /// El cursor del editor activo se movió (para el indicador Ln/Col). Señal
    /// explícita en vez de colgarse de `wordCountShouldUpdate` (que solo salta al
    /// cambiar texto/selección, no al mover el cursor en el editor WYSIWYG).
    void cursorMoved();
    /// Hay que refrescar el estado de las acciones de formato (bajo el cursor).
    void formatActionsShouldUpdate();
    /// No se pudo cargar `path` (quitar de recientes).
    void loadFailed(const QString &path);
    /// El archivo abierto cambió/desapareció en disco (recargar o avisar).
    void diskExternalChange(const QByteArray &diskBytes);
    /// El archivo abierto desapareció del disco.
    void diskVanished();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // Deja el cursor del WYSIWYG donde se pueda insertar: fuera de la imagen de un diagrama, y con las
    // fórmulas enteras en la selección.
    void prepareInsertion();
    // Compara el documento con lo guardado, y avisa a la ventana.
    void checkModified();
    // Ha cambiado: lo compara ya si es pequeño y, si no, en una pausa.
    void scheduleModifiedCheck();
    QTimer *m_modifiedTimer = nullptr;
    int m_modifiedPause = 400;     // ms; crece con lo que cueste comparar
    bool m_shownModified = false;  // lo último que se dijo
    void refreshTableActions();
    bool m_active = true;
    bool m_mousePressed = false;      // sobre uno de los dos editores
    QTimer *m_centerTimer = nullptr;  // centra la línea un rato después de un clic

    // El interlineado y el borde de las tablas (mdtypography::styleFormats). true si cambian.
    bool styleDocument();

    void refreshPreview();
    void setPreviewShown(bool shown);
    // Si el cursor del editor WYSIWYG está sobre una fórmula, anuncia su TeX (vía
    // statusMessage → QAccessibleAnnouncementEvent) una sola vez al entrar: una
    // fórmula 2D es un único ObjectReplacementCharacter opaco para los lectores,
    // y las inline son glifos Unicode sin estructura; el TeX es lo legible.
    void announceFormulaUnderCursor();
    // TeX de la fórmula bajo el cursor (vacío si no hay); deja en *start la
    // posición de inicio de su grupo, para no repetir el anuncio al moverse dentro.
    QString formulaAtCursor(int *start) const;
    int m_lastFormulaStart = -1;

    // Si el modo máquina de escribir está activo, desplaza `ed` para que la línea
    // del cursor quede a media altura (lógica pura en `mdtypewriter`).
    void centerCursorLine(QTextEdit *ed);
    // Compositor de QTextEdit::extraSelections: el ÚNICO que llama setExtraSelections.
    // Fusiona en una sola lista las capas independientes (proveedores) y la aplica de
    // una vez. Añadir una capa nueva = otro proveedor sumado aquí, NO otro
    // setExtraSelections que se pisaría con este. Capas actuales: atenuación del modo
    // foco. Recalcúlalo cuando cambie cualquier entrada de una capa (cursor, tema…).
    void rebuildExtraSelections(FocusEditor *ed);
    // Capa del error de JSON o XML: un subrayado ondulado donde está.
    QList<QTextEdit::ExtraSelection> problemSelections(QTextEdit *ed) const;
    QList<QTextEdit::ExtraSelection> bracketSelections(QTextEdit *ed) const;
    // ¿Es un documento de código o datos (literal y sin ser prosa)?
    bool isCode() const;
    // Comprueba el texto (mdcheck) si su formato lo pide, y avisa si cambia el resultado.
    void checkSyntax();
    // Capa del modo foco: atenúa todo `ed` salvo el párrafo del cursor (tramos de
    // `mdtypewriter`). Vacía si el modo está apagado.
    QList<QTextEdit::ExtraSelection> focusDimSelections(QTextEdit *ed) const;
    bool m_typewriter = false;

    // Capa de la línea actual: un fondo a todo el ancho en la línea del cursor.
    // Vacía si el resaltado está apagado (color en `mdlinehighlight`).
    QList<QTextEdit::ExtraSelection> currentLineSelections(QTextEdit *ed) const;
    bool m_currentLineHighlight = false;
    int m_contentRevision = 0;

    // Capa de coincidencias de búsqueda: fondo y tinta del tema en cada una, solo en
    // el editor al que pertenecen (`m_matchEditor`). Se guardan como cursores para que
    // sigan en su sitio al editar, hasta que la barra las recalcula. Solo van las que se
    // ven (con margen): Qt las recorre todas en cada línea que pinta, y con miles en una
    // sola línea (un JSON compactado) tardaría medio minuto.
    QList<QTextEdit::ExtraSelection> matchSelections(QTextEdit *ed);
    // Al desplazar o cambiar de tamaño: rehace la capa si asoma texto que no cubría.
    void refreshVisibleMatches(FocusEditor *ed);
    std::pair<int, int> m_drawnMatches{0, 0};  // tramo del documento que cubre la capa
    // La coincidencia actual es la selección del editor, que Qt pinta encima de las
    // extraSelections con los colores de la paleta: se le cambian mientras lo sea.
    void updateSelectionColors(FocusEditor *ed);
    QList<mdfind::Match> m_searchMatches;
    QMetaObject::Connection m_matchEdits;  // las recoloca al editar, hasta que se recuente
    QTextEdit *m_matchEditor = nullptr;

    // Aplica un comando de línea (mdmoveline) al editor de código si es el activo:
    // toma sus líneas y la del cursor, ejecuta `op` y reescribe el texto, dejando el
    // cursor en la línea resultante (misma columna, acotada). No-op en WYSIWYG.
    void applyLineOp(mdmoveline::Result (*op)(const QStringList &, int));

    qreal m_contentScale = 1.0;  // factor del zoom aplicado a las imágenes del documento

    // Muestra/oculta y posiciona la barra flotante de tabla según el cursor esté o no
    // dentro de una tabla del editor visual. Se llama al mover el cursor.
    void updateTableToolbar();
    int m_lineSpacing = 100;  // porcentaje; 100 = sencillo

    FocusEditor *m_editor = nullptr;
    ImageObject *m_imageObject = nullptr;  // handler que escala las imágenes al zoom (registrado en el doc)
    CodeBlockHighlighter *m_highlighter = nullptr;
    LiteralHighlighter *m_literalHighlighter = nullptr;  // documentos literales de prosa
    SourceHighlighter *m_sourceHighlighter = nullptr;    // código: HTML, XML, JSON…
    HtmlPreview *m_preview = nullptr;                    // páginas y dibujos
    QTimer *m_checkTimer = nullptr;                      // debounce de la comprobación
    QString m_problem;                                   // error del JSON o XML, o vacío
    QTextCursor m_problemAt;                             // dónde; se mueve con las ediciones
    QSplitter *m_previewSplitter = nullptr;              // código | vista previa
    bool m_previewSized = false;                         // ya se repartió el ancho
    QTimer *m_previewTimer = nullptr;                    // debounce de la vista previa
    CodeBlockOverlay *m_codeOverlay = nullptr;  // etiqueta lenguaje + copiar (al pasar el ratón)
    int m_codeOverlayFirstBlock = -1;           // primer bloque del fence bajo el ratón
    TableToolbar *m_tableBar = nullptr;         // fila de herramientas, visible dentro de una tabla
    QColor m_tableBarInk;                       // último color de icono aplicado (tema)
    int m_tableBarIconPx = 0;                   // último tamaño de icono aplicado (zoom)
    DocumentIo *m_documentIo = nullptr;
    ThemeController *m_theme = nullptr;
    SpellController *m_spell = nullptr;
    DiagramController *m_diagrams = nullptr;
    SplitViewController *m_split = nullptr;
    FormatController *m_format = nullptr;
    TableController *m_table = nullptr;
    FormulaController *m_formula = nullptr;
    InsertController *m_insert = nullptr;
    ExportController *m_export = nullptr;
    RecoveryManager *m_recovery = nullptr;
    FileController *m_file = nullptr;
    DiskWatcher *m_diskWatcher = nullptr;

    // Compartidos con la ventana (no los posee): los usa el split.
    FindReplaceBar *m_findBar = nullptr;
    OutlinePanel *m_outline = nullptr;
};

#endif // EDITORSTACK_H
