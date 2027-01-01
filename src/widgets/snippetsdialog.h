#ifndef SNIPPETSDIALOG_H
#define SNIPPETSDIALOG_H

/// \file
/// \brief Diálogo de gestión de los snippets de usuario.

#include <QDialog>
#include <QList>

#include "snippets.h"

class QListWidget;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

/// \brief Diálogo para gestionar los snippets de usuario: lista de nombres a la izquierda
/// y, a la derecha, el nombre y el cuerpo Markdown del seleccionado, más botones
/// para añadir/eliminar. Trabaja sobre una copia; el llamador recoge el resultado
/// con `snippets()` si el diálogo se acepta.
class SnippetsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SnippetsDialog(const QList<mdsnippet::Snippet> &initial, QWidget *parent = nullptr);

    /// \brief Lista de snippets editada; léela tras aceptar el diálogo.
    QList<mdsnippet::Snippet> snippets() const { return m_snippets; }

public slots:
    /// \brief No se cierra si alguna entrada con texto se ha quedado sin nombre: lo pide.
    void accept() override;

private:
    void loadSelectionIntoEditors();
    void addSnippet();
    void removeSelected();
    void rebuildList();
    int currentIndex() const;

    QList<mdsnippet::Snippet> m_snippets;
    QListWidget *m_list = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QPlainTextEdit *m_bodyEdit = nullptr;
    QPushButton *m_removeButton = nullptr;
    bool m_loading = false;  // evita realimentar al rellenar los editores
};

#endif // SNIPPETSDIALOG_H
