#ifndef FORMULACONTROLLER_H
#define FORMULACONTROLLER_H

/// \file
/// \brief Inserción y edición de fórmulas TeX en el editor WYSIWYG y su protección frente al teclado.

#include <QObject>
#include <QString>

class MathObject;
class QKeyEvent;
class QPoint;
class QTextEdit;
class QWidget;

/// \brief Inserción y edición de fórmulas TeX (`$...$` / `$$...$$`) renderizadas en el
/// editor WYSIWYG, y su protección frente a la edición accidental con el teclado.
///
/// Las fórmulas se insertan como secuencias de runs (super/subíndices reales de
/// Qt) que comparten el TeX en una propiedad, lo que permite reconocerlas como
/// grupo (ver mdmath). Las operaciones de teclado/pegado las invoca el filtro de
/// eventos de MainWindow. Los mensajes de estado van por señal; los diálogos usan
/// `parent` como padre.
class FormulaController : public QObject
{
    Q_OBJECT

public:
    /// \brief Construye el controlador sobre `editor`; `parent` es el padre de los diálogos.
    FormulaController(QTextEdit *editor, QWidget *parent);

    /// \brief Doble clic sobre una fórmula: si en `viewportPos` (coords del viewport del
    /// editor) hay una fórmula, abre el diálogo precargado y la sustituye.
    /// \return true si actuó (atendió el clic, aunque el usuario cancele).
    bool editFormulaAt(const QPoint &viewportPos);
    /// \brief Intercepta teclas cerca o dentro de una fórmula: bloquea el tecleo de
    /// imprimibles dentro (se editan con doble clic), convierte Backspace/Delete en
    /// el borde en borrado atómico del grupo y no deja partirla.
    /// \return true si consumió el evento.
    bool handleMathKeyPress(QKeyEvent *event);
    /// \brief Si la selección toca o atraviesa fórmulas, la extiende a los grupos enteros
    /// (para que un pegado reemplace la fórmula completa, no la parta).
    void guardPasteAgainstMath();

public slots:
    /// \brief Diálogo (Ctrl+Shift+F) e inserción de la fórmula en el cursor.
    void insertFormula();

signals:
    /// \brief Justo antes de insertar en el cursor, que aún se puede mover.
    void aboutToInsert();
    /// \brief Emite un mensaje para la barra de estado.
    void statusMessage(const QString &text, int timeoutMs);

private:
    // Junto a una fórmula, o en el párrafo que se abre tras ella, el editor escribiría con su
    // formato, y lo escrito, pegado o insertado pasaría a ser parte de ella.
    void leaveFormulaFormat();

    // Lo que borra o sustituye una selección con fórmulas se las lleva enteras.
    bool handleSelectionKeyPress(QKeyEvent *event);

    // Diálogo de fórmula con previsualización en vivo, precargado con
    // `initialTex`/`initialBlock`. Escribe en *tex/*block y devuelve true si se
    // acepta con TeX no vacío.
    bool askFormula(QString *tex, bool *block,
                    const QString &initialTex = QString(), bool initialBlock = false);

    QTextEdit *m_editor = nullptr;
    QWidget *m_parent = nullptr;  // padre del diálogo de fórmula
    MathObject *m_mathObject = nullptr;  // handler 2D registrado en el documento
};

#endif // FORMULACONTROLLER_H
