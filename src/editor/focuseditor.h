#ifndef FOCUSEDITOR_H
#define FOCUSEDITOR_H

/// \file
/// \brief QTextEdit con columna de lectura centrada (modo sin distracciones) y handler de pegado/soltado.

#include <QColor>
#include <QTextEdit>

#include <functional>

#include "docclipboard.h"

class QResizeEvent;
class QPaintEvent;
class QDropEvent;
class QMimeData;
class QInputMethodEvent;

/// QTextEdit que puede centrar el texto en una columna de ancho máximo fijo,
/// dejando a los lados unos márgenes de un color oscuro y calmado (para el modo
/// sin distracciones). Con ancho 0 se comporta como un QTextEdit normal: el
/// texto ocupa todo el ancho disponible y los márgenes desaparecen.
///
/// El color del margen se consigue rellenando el fondo del marco (rol Window)
/// vía autoFillBackground; el fondo de la página (rol Base, en el viewport)
/// sigue al tema, así que la columna conserva el color claro/oscuro habitual.
class FocusEditor : public QTextEdit
{
public:
    explicit FocusEditor(QWidget *parent = nullptr);

    /// Ancho máximo de la columna de texto en píxeles; 0 = desactivado.
    void setReadingColumnWidth(int width);

    /// Alinea la columna al borde izquierdo (margen izquierdo 0, todo el sobrante
    /// a la derecha) en vez de centrarla. Se usa en el modo sin distracciones para
    /// que la columna quede pegada al panel de esquema. Por defecto, centrada.
    void setColumnLeftAligned(bool on);

    /// Muestra u oculta el margen con los números de línea. En el modo sin
    /// distracciones (columna de lectura activa) no se ve, aunque esté puesto.
    void setLineNumbersShown(bool on);

    /// Fondo y tinta con que se pinta la selección, en vez de los del tema. Con
    /// colores no válidos (el valor por defecto) vuelve a los del tema.
    void setSelectionColors(const QColor &background = QColor(), const QColor &text = QColor());

    /// Intercepta lo que se pega o se suelta en el editor. Si el handler está
    /// fijado y devuelve true, el contenido se considera ya gestionado (por
    /// ejemplo, una imagen del portapapeles guardada a disco) y no se inserta tal
    /// cual. Devuelve false para dejar que el QTextEdit lo pegue normalmente.
    void setMimeInsertHandler(std::function<bool(const QMimeData *)> handler);

    /// Se llama justo antes de insertar lo que se pega o se suelta, sea lo que sea.
    void setBeforeInsertHandler(std::function<void()> handler);

    /// Avisa de que el editor ha cambiado de tamaño, o su letra, con el texto ya recolocado. También
    /// al mostrarse por primera vez: hasta entonces no se sabe qué parte se ve.
    void setResizeHandler(std::function<void()> handler);

    /// Deja desplazar el texto media altura más allá de su final, para que la última línea pueda
    /// quedar en el centro. Es solo de la barra de desplazamiento: el documento no cambia.
    void setRoomBelow(bool on);

    /// ¿Se acaba de vaciar el documento, que tenía varios párrafos? El formato del que queda es entonces
    /// el de lo que se ha borrado, y no algo que se haya puesto después.
    bool justEmptied() const;

    /// Carga lo que cita el documento sin salir a la red ni quedarse colgado (`mdresource`).
    QVariant loadResource(int type, const QUrl &name) override;

protected:
    // Pinta la barra lateral de las citas (y admoniciones) sobre el texto ya trazado.
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    // Lo soltado deja el foco en este editor, que es el que ha cambiado.
    void dropEvent(QDropEvent *event) override;
    bool canInsertFromMimeData(const QMimeData *source) const override;
    void insertFromMimeData(const QMimeData *source) override;
    // Una letra con tilde muerta no llega como una tecla.
    void inputMethodEvent(QInputMethodEvent *event) override;
    // Lo copiado lleva también su Markdown: en el HTML de Qt se perdería casi todo.
    QMimeData *createMimeDataFromSelection() const override;
    // Reaplica el color de los márgenes cuando cambia la paleta (cambio de tema o
    // de luz cálida): así el surround sigue derivándose del tema vigente.
    void changeEvent(QEvent *event) override;

private:
    // Alarga el recorrido de la barra, que Qt acaba de ajustar al texto (ver setRoomBelow).
    void extendScrollRange();
    // Si la selección une un encabezado con otra cosa, la quita antes de que Qt escriba encima: él
    // dejaría en el texto la negrita del título.
    void removeAcrossHeadings();
    // Quita lo seleccionado, y lo que se escriba después no tendrá el formato de una fórmula.
    void removeSelectedFormulas();
    // Deja el cursor donde ha quedado lo pegado, a la vista.
    void showCursor(const QTextCursor &cursor);
    // Recalcula los márgenes laterales: los de la columna centrada o, sin ella, el
    // de los números de línea.
    void updateColumnMargins();
    // Fija (o quita) la paleta de la columna: parte del tema actual y solo tiñe
    // el rol Window (los márgenes) con un tono derivado del fondo de la página,
    // de modo que la columna y el texto conservan los colores del tema.
    void applyColumnPalette();
    // Paleta propia del editor: la de la columna, si la hay, y los colores de la
    // selección. Único sitio que la compone, para que un ajuste no borre el otro.
    void applyOwnPalette();

    std::function<bool(const QMimeData *)> m_mimeInsertHandler;
    std::function<void()> m_beforeInsertHandler;
    std::function<void()> m_resizeHandler;
    bool m_emptied = false;  // ver justEmptied()
    // Lo último que se ha copiado, si se ha cortado y no ha cambiado nada más.
    mutable mdclip::Cut m_cut;
    mutable QPair<QString, QByteArray> m_copied;  // ver mdclip::contentOf
    mutable bool m_justCut = false;
    int m_blockCount = 1;    // antes del último cambio
    QWidget *m_lineNumbers = nullptr;  // margen de los números; se crea al pedirlo
    bool m_showLineNumbers = false;
    bool m_roomBelow = false;
    bool m_extendingRange = false;
    int m_textScrollMax = 0;  // el recorrido que le da Qt, sin alargar
    int m_columnWidth = 0;
    QColor m_selectionBackground;
    QColor m_selectionText;
    bool m_columnLeftAligned = false;  // columna pegada a la izquierda
    bool m_applyingPalette = false;    // evita recursión en changeEvent
};

#endif // FOCUSEDITOR_H
