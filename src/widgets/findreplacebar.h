#ifndef FINDREPLACEBAR_H
#define FINDREPLACEBAR_H

/// \file
/// \brief Barra inferior de buscar/reemplazar sobre un QTextEdit.

#include <QPointer>
#include <QTextCursor>
#include <QToolBar>

#include "find.h"  // mdfind::Match (señal highlightMatches)

class QTextEdit;
class QLineEdit;
class QLabel;
class QCheckBox;
class QRegularExpression;
class QShowEvent;
class QTextDocument;
class QTimer;

/// \brief Barra inferior de buscar/reemplazar. Encapsula sus propios campos y opera
/// sobre el QTextEdit que se le pasa. No conoce la ventana: reporta resultados
/// por la señal statusMessage() para que quien la aloje los muestre donde quiera.
class FindReplaceBar : public QToolBar
{
    Q_OBJECT

protected:
    void showEvent(QShowEvent *event) override;

public:
    explicit FindReplaceBar(QTextEdit *editor, QWidget *parent = nullptr);

    /// \brief Cambia el editor sobre el que actúa (p. ej. al pasar a la vista de fuente).
    void setEditor(QTextEdit *editor);
    /// \brief Editor sobre el que actúa: el de las coincidencias de highlightMatches().
    QTextEdit *editor() const { return m_editor; }

public slots:
    void showFind();      ///< muestra la barra y enfoca el campo de búsqueda
    void showReplace();   ///< como showFind() pero enfoca el campo de reemplazo
    /// \brief Repite la última búsqueda (F3 / Mayús+F3) sin pasar por la barra.
    /// Si aún no hay término que repetir, abre la barra en vez de no hacer nada.
    /// \param backward true para buscar hacia atrás.
    void findAgain(bool backward = false);

signals:
    /// \brief Reporta un mensaje de resultado para mostrar en la barra de estado.
    /// \param text texto del mensaje.
    /// \param timeout milisegundos que permanece visible.
    void statusMessage(const QString &text, int timeout);

    /// \brief Coincidencias actuales para resaltar en el editor (vacío = limpiar).
    /// Quien aloja la barra las inyecta en el editor activo.
    void highlightMatches(const QList<mdfind::Match> &matches);

private:
    friend class TestFind;  // caracterización del contador y de «Reemplazar todo»

    void buildUi();
    void doFind(bool backward);
    void findNext();
    void findPrev();
    void replaceOne();
    void replaceAll();
    void closeBar();
    // Construye y valida la regex del campo de búsqueda (con la sensibilidad a
    // mayúsculas del checkbox). false y avisa por statusMessage si es inválida.
    bool buildRegex(QRegularExpression *re);
    // Cuál de las coincidencias del término actual es la selección de `c`; -1 si ninguna.
    qsizetype selectedMatch(const QTextCursor &c) const;
    // Todas las coincidencias del término actual en el editor (vacío si no hay término).
    QList<mdfind::Match> currentMatches() const;
    // Las mismas, con las que caen en el aviso o la imagen de un diagrama.
    QList<mdfind::Match> allMatches() const;
    bool isInPreview(const mdfind::Match &match) const;
    // Lo que va en el sitio de cada una, en el mismo orden.
    QStringList currentReplacements() const;
    // Recalcula las coincidencias, actualiza el contador «N de M» y emite
    // highlightMatches. No mueve el cursor.
    void updateMatches();
    // Al cambiar el término o las opciones: selecciona la primera.
    void searchAsYouType();
    // Como updateMatches(), pero dejando seleccionada la primera coincidencia desde donde
    // estaba el cursor al empezar a buscar (si no hay más adelante, la primera del
    // documento). Devuelve si ha movido el cursor.
    bool selectFirstMatch();
    // ¿Sigue el cursor donde lo dejó selectFirstMatch()?
    bool cursorIsWherePlaced() const;
    void showMatches(const QList<mdfind::Match> &matches);
    void clearHighlight();  // quita el resaltado de coincidencias
    // El texto del editor ha cambiado: las coincidencias que se ven ya no valen.
    void onEditorTextChanged();

    QPointer<QTextEdit> m_editor;
    QMetaObject::Connection m_textConn;
    QTimer *m_refreshTimer = nullptr;
    bool m_highlighting = false;  // hay coincidencias resaltadas en el editor
    QTextCursor m_origin;  // dónde estaba el cursor antes de selectFirstMatch()
    // Dónde lo dejó, para saber si lo han movido. No es un QTextCursor porque ese avanza
    // con lo que se escribe, y parecería que sigue en su sitio.
    struct Place {
        const QTextDocument *document = nullptr;
        int anchor = 0;
        int position = 0;
    };
    Place m_placed;
    // Al abrir la barra con el término de antes se ha movido el cursor, y aún no se ha
    // buscado nada: al cerrarla vuelve a su sitio.
    bool m_movedByShowing = false;
    QLineEdit *m_findEdit = nullptr;
    QLineEdit *m_replaceEdit = nullptr;
    QLabel *m_countLabel = nullptr;
    QCheckBox *m_caseCheck = nullptr;
    QCheckBox *m_wholeWordCheck = nullptr;
    QCheckBox *m_regexCheck = nullptr;
};

#endif // FINDREPLACEBAR_H
