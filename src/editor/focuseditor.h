#ifndef FOCUSEDITOR_H
#define FOCUSEDITOR_H

/// \file
/// \brief QTextEdit con columna de lectura centrada (modo sin distracciones) y handler de pegado/soltado.

#include <QColor>
#include <QTextEdit>

#include <functional>

class QResizeEvent;
class QPaintEvent;
class QMimeData;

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
    using QTextEdit::QTextEdit;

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

    /// Avisa de que el editor ha cambiado de tamaño, con el texto ya recolocado. También al
    /// mostrarse por primera vez: hasta entonces no se sabe qué parte se ve.
    void setResizeHandler(std::function<void()> handler);

protected:
    // Pinta la barra lateral de las citas (y admoniciones) sobre el texto ya trazado.
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool canInsertFromMimeData(const QMimeData *source) const override;
    void insertFromMimeData(const QMimeData *source) override;
    // Lo copiado lleva también las fórmulas, que en el HTML de Qt se perderían.
    QMimeData *createMimeDataFromSelection() const override;
    // Reaplica el color de los márgenes cuando cambia la paleta (cambio de tema o
    // de luz cálida): así el surround sigue derivándose del tema vigente.
    void changeEvent(QEvent *event) override;

private:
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
    std::function<void()> m_resizeHandler;
    QWidget *m_lineNumbers = nullptr;  // margen de los números; se crea al pedirlo
    bool m_showLineNumbers = false;
    int m_columnWidth = 0;
    QColor m_selectionBackground;
    QColor m_selectionText;
    bool m_columnLeftAligned = false;  // columna pegada a la izquierda
    bool m_applyingPalette = false;    // evita recursión en changeEvent
};

#endif // FOCUSEDITOR_H
