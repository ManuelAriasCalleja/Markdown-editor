#ifndef INSERTCONTROLLER_H
#define INSERTCONTROLLER_H

/// \file
/// \brief Comandos de inserción del editor WYSIWYG: enlaces, imágenes, tablas, reglas, notas al pie, símbolos.

#include <QObject>

class QMimeData;
class QTextEdit;
class QWidget;
class DocumentIo;

/// Comandos de inserción del editor WYSIWYG: enlaces, imágenes (con diálogo o
/// pegadas del portapapeles), tablas y reglas horizontales. Las imágenes locales
/// se referencian con ruta relativa al .md cuando es posible; las pegadas se
/// guardan a disco como PNG (no se incrustan, para que el Markdown round-trip-ee).
///
/// Recibe el editor y el DocumentIo (para la ruta del documento); usa `parent`
/// como padre de los diálogos. Pide por señal los refrescos que tocan a otros
/// colaboradores (estado de las acciones de formato tras un enlace, borde de las
/// tablas recién insertadas).
class InsertController : public QObject
{
    Q_OBJECT

public:
    InsertController(QTextEdit *editor, DocumentIo *documentIo, QWidget *parent);

    /// Si los datos del portapapeles/arrastre traen una imagen, la guarda a disco e
    /// inserta `![](ruta)`. Devuelve true si la gestionó (para que el editor no la
    /// incruste). Lo invoca el handler de pegado/soltado de FocusEditor.
    /// Con `sourceEditor`, el de código, escribe ahí el Markdown de la imagen.
    bool handlePastedImage(const QMimeData *source, QTextEdit *sourceEditor = nullptr);

    /// Si se pega una sola URL habiendo una selección (de un único bloque), la
    /// enlaza a ella. Devuelve true si lo gestionó. Encadenado
    /// tras handlePastedImage en el handler de pegado.
    bool handlePastedUrl(const QMimeData *source);

    /// ¿Está el cursor en una tabla? Entonces avisa de que no puede llevar otra dentro.
    bool refusesTable();

public slots:
    void insertLink();
    void insertImage();
    void insertTable();
    void insertHorizontalRule();
    void insertTableOfContents();    // índice (TOC) con los encabezados del documento
    void insertFootnote();           // referencia `[^n]` + definición autonumeradas
    void insertAdmonition(const QString &keyword);  // callout `> [!TIPO]` estilizado
    void insertDate();               // fecha actual (formato largo localizado)
    void insertDateTime();           // fecha y hora actuales (localizadas)
    void pasteImageFromClipboard();  // acción del menú Insertar

signals:
    /// Justo antes de insertar en el cursor, que aún se puede mover.
    void aboutToInsert();
    /// Tras insertar un enlace: refrescar el estado de las acciones de formato.
    void formatActionsShouldRefresh();

private:
    // Escribe `text` en lugar de la selección.
    void insertText(const QString &text);
    // Inserta la imagen de `path`, que ya va escrita como una dirección.
    void placeImage(const QString &path, const QString &alt);
    // Junto a un enlace, lo que se escriba va fuera de él.
    void leaveLinkFormat();
    // ¿Está el cursor en una celda? Entonces avisa de que ahí no cabe lo de la orden `title`.
    bool refusesBlock(const QString &title);

    QTextEdit *m_editor = nullptr;
    DocumentIo *m_documentIo = nullptr;
    QWidget *m_parent = nullptr;  // padre de los diálogos
};

#endif // INSERTCONTROLLER_H
