/// \file
/// \brief Implementación de FormulaController: diálogo de fórmula, inserción y protección con el teclado.

#include "formulacontroller.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextTable>
#include <QVBoxLayout>

#include <algorithm>

#include "autopair.h"
#include "headingedit.h"
#include "hittest.h"
#include "linktargets.h"
#include "mathblocks.h"
#include "mathobject.h"
#include "rawhtml.h"

// Los textos visibles conservan el contexto de traducción "MainWindow"
// (QCoreApplication::translate) para no re-hogar las cadenas ya traducidas en los
// .ts al moverlas desde MainWindow. Ver la nota de i18n en CLAUDE.md.

FormulaController::FormulaController(QTextEdit *editor, QWidget *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_parent(parent)
    , m_mathObject(new MathObject(this))
{
    // Registra el pintor de fórmulas 2D en el documento del editor. El editor
    // conserva el mismo QTextDocument durante toda la sesión (setMarkdown lo
    // reusa), así que basta registrarlo una vez.
    MathObject::registerOn(m_editor->document(), m_mathObject);
    connect(m_editor, &QTextEdit::cursorPositionChanged, this,
            &FormulaController::leaveFormulaFormat);
}

void FormulaController::leaveFormulaFormat()
{
    const QTextCursor cursor = m_editor->textCursor();
    if (cursor.hasSelection()
        || !m_editor->currentCharFormat().boolProperty(mdmath::IsMathProperty))
        return;
    // charFormat() da el formato del carácter de delante de la posición.
    QTextCursor probe(m_editor->document());
    const auto formatOf = [&](int character) {
        probe.setPosition(character + 1);
        return probe.charFormat();
    };
    const int pos = cursor.position();
    const bool inside = !cursor.atBlockStart() && !cursor.atBlockEnd()
                        && mdmath::sameFormula(formatOf(pos - 1), formatOf(pos));
    if (!inside)
        m_editor->setCurrentCharFormat(QTextCharFormat());
}

bool FormulaController::askFormula(QString *tex, bool *block,
                                   const QString &initialTex, bool initialBlock)
{
    QDialog dlg(m_parent);
    // El zoom de la interfaz le fija la fuente al pulirlo (filtro de MainWindow), y
    // eso pasa al mostrarlo. Se adelanta aquí porque la vista previa deriva SU tamaño
    // del del diálogo (×1.25 abajo): sin esto se calcularía sobre la fuente base y la
    // fórmula se vería pequeña dentro de un diálogo ampliado.
    dlg.ensurePolished();
    dlg.setWindowTitle(QCoreApplication::translate("MainWindow", "Insertar fórmula"));
    auto *form = new QFormLayout;
    auto *edit = new QPlainTextEdit(&dlg);
    edit->setPlaceholderText(QCoreApplication::translate(
        "MainWindow", "Expresión TeX, p. ej. E = mc^2"));
    edit->setMinimumWidth(360);
    edit->setPlainText(initialTex);
    auto *combo = new QComboBox(&dlg);
    combo->addItem(QCoreApplication::translate("MainWindow", "En línea ($...$)"));
    combo->addItem(QCoreApplication::translate("MainWindow", "Bloque ($$...$$)"));
    combo->setCurrentIndex(initialBlock ? 1 : 0);
    // Vista previa en vivo: alimentamos un QTextEdit (no un QLabel) con los
    // runs que renderTexAsRuns produce, para que los super/subíndices de Qt
    // se vean tal cual aparecerán en el editor.
    auto *preview = new QTextEdit(&dlg);
    preview->setReadOnly(true);
    preview->setMinimumWidth(360);
    preview->setMaximumHeight(70);
    preview->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
    preview->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    preview->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // La vista previa es de solo lectura: fuera del recorrido del Tab (no tiene
    // sentido tabular a ella), pero sigue enfocable con clic por si se copia.
    preview->setFocusPolicy(Qt::ClickFocus);
    // Las fórmulas 2D del preview las pinta el mismo handler que el editor.
    MathObject::registerOn(preview->document(), m_mathObject);
    QFont previewFont = preview->font();
    previewFont.setPointSizeF(previewFont.pointSizeF() * 1.25);
    preview->setFont(previewFont);
    // Lo que no se podría volver a leer del archivo no se deja aceptar.
    auto *warning = new QLabel(&dlg);
    warning->setWordWrap(true);
    warning->setText(QCoreApplication::translate(
        "MainWindow", "Esta fórmula no se podría volver a abrir una vez guardada. No puede acabar en "
                      "una barra invertida, y un signo $ dentro de ella se escribe \\$."));
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    auto updatePreview = [edit, combo, preview, warning, buttons] {
        preview->clear();
        QString tex = edit->toPlainText();
        bool isBlock = combo->currentIndex() == 1;
        const bool readable = mdmath::normalizeInput(tex, isBlock) || tex.isEmpty();
        warning->setVisible(!readable);
        buttons->button(QDialogButtonBox::Ok)->setEnabled(readable);
        if (tex.isEmpty()) {
            preview->setPlainText(QStringLiteral("—"));
            return;
        }
        QTextCursor c(preview->document());
        // Mismo camino que la inserción real: 2D si la fórmula lo necesita
        // (objeto pintado), runs con super/subíndice si no.
        for (const mdmath::MathRun &r : mdmath::renderFormulaRuns(tex, /*block=*/false))
            c.insertText(r.text, r.fmt);
    };
    QObject::connect(edit, &QPlainTextEdit::textChanged, &dlg, updatePreview);
    QObject::connect(combo, &QComboBox::currentIndexChanged, &dlg, updatePreview);
    updatePreview();
    form->addRow(QCoreApplication::translate("MainWindow", "TeX:"), edit);
    form->addRow(QCoreApplication::translate("MainWindow", "Tipo:"), combo);
    form->addRow(QCoreApplication::translate("MainWindow", "Vista previa:"), preview);
    form->addRow(warning);
    auto *layout = new QVBoxLayout(&dlg);
    layout->addLayout(form);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() != QDialog::Accepted)
        return false;
    *tex = edit->toPlainText();
    *block = combo->currentIndex() == 1;
    return mdmath::normalizeInput(*tex, *block);
}

// Una celda o un encabezado son una sola línea del archivo.
static QString fitted(const QString &tex, const QTextCursor &cursor)
{
    return cursor.currentTable() || cursor.blockFormat().headingLevel() > 0
               ? mdmath::singleLine(tex)
               : tex;
}

void FormulaController::insertFormula()
{
    QString tex;
    bool block = false;
    if (!askFormula(&tex, &block))
        return;

    // Inserta la fórmula: 2D (un carácter objeto) si lleva fracciones o grandes
    // operadores con límites; si no, runs con super/subíndice reales. En ambos
    // casos comparten el TeX en MathTex, lo que permite agruparlos al serializar
    // y al editar con doble clic.
    emit aboutToInsert();
    QTextCursor cursor = mdmath::wholeFormulas(m_editor->textCursor());
    if (mdhtml::isBlock(cursor.block())) {  // ahí solo se guarda el texto
        const QString mark = block ? QStringLiteral("$$") : QStringLiteral("$");
        cursor.insertText(mark + mdmath::singleLine(tex) + mark, QTextCharFormat());
        m_editor->setFocus();
        return;
    }
    const QList<mdmath::MathRun> runs = mdmath::renderFormulaRuns(fitted(tex, cursor), block);
    cursor.beginEditBlock();
    if (block && !cursor.atBlockStart())
        cursor.insertText(QStringLiteral("\n"), mdmath::plainFormat(cursor.charFormat()));
    for (const mdmath::MathRun &r : runs)
        cursor.insertText(r.text, r.fmt);
    if (block)
        cursor.insertText(QStringLiteral("\n"), QTextCharFormat());
    cursor.endEditBlock();
    // Con varias celdas seleccionadas, seguirían estándolo, y lo de debajo le quitaría el formato.
    m_editor->setTextCursor(cursor);
    // Restaura el formato de inserción para que lo que el usuario teclee a
    // continuación no herede las propiedades de math.
    m_editor->setCurrentCharFormat(QTextCharFormat());
    m_editor->setFocus();
}

void FormulaController::guardPasteAgainstMath()
{
    QTextCursor cursor = m_editor->textCursor();
    const QList<QPair<int, int>> groups = mdmath::mathGroupBounds(m_editor->document());
    // Sin selección, dentro de un grupo: el grupo entero, para que el pegado lo reemplace en
    // bloque en vez de incrustarse a mitad de fórmula.
    for (const auto &g : groups) {
        if (cursor.hasSelection() || cursor.position() <= g.first || cursor.position() >= g.second)
            continue;
        cursor.setPosition(g.first);
        cursor.setPosition(g.second, QTextCursor::KeepAnchor);
        break;
    }
    const QTextCursor whole = mdmath::wholeFormulas(cursor);
    if (whole.hasSelection())
        m_editor->setTextCursor(whole);
}

bool FormulaController::handleSelectionKeyPress(QKeyEvent *event)
{
    const int key = event->key();
    const bool command =
        event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    const bool typing = !command && !event->text().isEmpty() && event->text().at(0).isPrint();
    const bool tab = key == Qt::Key_Tab && !command && !m_editor->textCursor().currentTable();
    const bool removing = key == Qt::Key_Backspace || key == Qt::Key_Delete || key == Qt::Key_Return
                          || key == Qt::Key_Enter || event->matches(QKeySequence::Cut);
    if ((!typing && !tab && !removing) || !mdmath::touchesFormula(m_editor->textCursor()))
        return false;
    // A una fórmula borrada en parte le queda su TeX, y al guardar reaparecía entera.
    guardPasteAgainstMath();
    const QList<mdautopair::Pair> &pairs = mdautopair::defaultPairs();
    const bool opens = typing
                       && std::any_of(pairs.begin(), pairs.end(), [&](const mdautopair::Pair &pair) {
                              return pair.open == event->text().at(0);
                          });
    // Si cruza un encabezado, la quita quien teclea en él, que le ajusta el formato.
    if (removing || opens || mdheading::joinsLevels(m_editor->textCursor()))
        return false;
    // Lo que escribe el editor sobre una selección lleva el formato de ella.
    QTextCursor cursor = m_editor->textCursor();
    cursor.insertText(tab ? QStringLiteral("\t") : event->text(), QTextCharFormat());
    m_editor->setTextCursor(cursor);
    m_editor->setCurrentCharFormat(QTextCharFormat());
    return true;
}

bool FormulaController::handleMathKeyPress(QKeyEvent *event)
{
    QTextCursor cursor = m_editor->textCursor();
    if (cursor.hasSelection())
        return handleSelectionKeyPress(event);

    QTextDocument *doc = m_editor->document();
    const int pos = cursor.position();

    // Rangos [inicio, fin) de cada fórmula, en índices de carácter — el mismo
    // primitivo canónico que usa la protección del pegado. Se trabaja con índices
    // de carácter directamente para NO depender de la semántica de
    // QTextCursor::charFormat() en los bordes (devuelve el formato del carácter
    // anterior, y en el inicio de bloque el del siguiente): esa ambigüedad
    // desfasaba en uno toda la detección de bordes.
    const QList<QPair<int, int>> groups = mdmath::mathGroupBounds(doc);
    auto groupContaining = [&groups](int charIndex) -> QPair<int, int> {
        for (const auto &g : groups)
            if (charIndex >= g.first && charIndex < g.second)
                return g;
        return {-1, -1};
    };

    // El carácter a la izquierda del cursor ocupa el índice pos-1; el de la
    // derecha, el índice pos.
    const QPair<int, int> groupBefore =
        pos > 0 ? groupContaining(pos - 1) : QPair<int, int>{-1, -1};
    const QPair<int, int> groupAfter = groupContaining(pos);
    const bool mathBefore = groupBefore.first >= 0;
    const bool mathAfter  = groupAfter.first >= 0;

    // Lo que se borra por palabras puede llegar a una fórmula que no toca: se para en ella.
    const bool backwards = event->matches(QKeySequence::DeleteStartOfWord);
    if ((backwards && !mathBefore) || (event->matches(QKeySequence::DeleteEndOfWord) && !mathAfter)) {
        QTextCursor word = cursor;
        word.movePosition(backwards ? QTextCursor::PreviousWord : QTextCursor::NextWord,
                          QTextCursor::KeepAnchor);
        int to = word.position();
        for (const auto &g : groups) {
            if (backwards && g.first < pos && g.second > to)
                to = g.second;
            else if (!backwards && g.first >= pos && g.first < to)
                to = g.first;
        }
        if (to == word.position())
            return false;
        cursor.setPosition(to, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
        m_editor->setTextCursor(cursor);
        return true;
    }

    if (!mathBefore && !mathAfter)
        return false;  // sin contacto con math: pasa al editor

    // Cursor estrictamente dentro de una misma fórmula (entre dos de sus caracteres).
    const bool insideMath = mathBefore && mathAfter
        && groupBefore.first == groupAfter.first;

    auto removeRange = [&](int start, int end) {
        QTextCursor c(doc);
        c.setPosition(start);
        c.setPosition(end, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        m_editor->setCurrentCharFormat(QTextCharFormat());
    };

    // Backspace tocando el borde derecho (o dentro): borra el grupo entero.
    if (event->key() == Qt::Key_Backspace && mathBefore) {
        removeRange(groupBefore.first, groupBefore.second);
        return true;
    }
    // Delete tocando el borde izquierdo (o dentro): borra el grupo entero.
    if (event->key() == Qt::Key_Delete && mathAfter) {
        removeRange(groupAfter.first, groupAfter.second);
        return true;
    }

    // Tecla imprimible dentro de la fórmula: se ignora y se avisa.
    if (insideMath && !event->text().isEmpty() && event->text().at(0).isPrint()) {
        emit statusMessage(QCoreApplication::translate("MainWindow",
            "Doble clic en la fórmula para editarla (Ctrl+Shift+F para insertar otra)."),
            3000);
        return true;
    }

    // Lo que parte el párrafo o escribe un tabulador lo hace el editor, pero detrás de la fórmula:
    // partida en dos, se guardaba dos veces.
    if (insideMath
        && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter
            || event->key() == Qt::Key_Tab || event->matches(QKeySequence::DeleteEndOfLine))) {
        cursor.setPosition(groupBefore.second);
        m_editor->setTextCursor(cursor);
        return false;
    }

    // En el BORDE de una fórmula, lo que se teclee es texto normal: con el formato del carácter
    // contiguo sería parte de ella. Se inserta como en cualquier otro sitio, para que valgan
    // también ahí las reglas de entrada (`- `, `# `), los shortcodes y las parejas.
    if (m_editor->currentCharFormat().boolProperty(mdmath::IsMathProperty))
        m_editor->setCurrentCharFormat(QTextCharFormat());
    return false;
}

bool FormulaController::editFormulaAt(const QPoint &viewportPos)
{
    QTextDocument *doc = m_editor->document();
    const int pos = m_editor->cursorForPosition(viewportPos).position();

    // Busca la fórmula tocada por el clic entre los grupos [inicio, fin) reales
    // (índices de carácter): el carácter a la derecha del punto (índice pos) o el
    // de la izquierda (índice pos-1). Usar los grupos canónicos evita el desfase
    // de charFormat() en los bordes.
    const QList<QPair<int, int>> groups = mdmath::mathGroupBounds(doc);
    QPair<int, int> hit{-1, -1};
    for (const auto &g : groups) {
        // El punto más cercano puede ser suyo aunque el clic caiga en el hueco de la derecha.
        if (pos >= g.first && pos <= g.second && mdhit::covers(m_editor, g.first, g.second, viewportPos)) {
            hit = g;
            break;
        }
    }
    if (hit.first < 0)
        return false;

    // Lee el TeX/estilo desde un punto interior del grupo (pos hit.first+1 está
    // dentro, así charFormat() da con seguridad el formato de la fórmula).
    QTextCursor probe(doc);
    probe.setPosition(hit.first + 1);
    const QTextCharFormat cf = probe.charFormat();
    const QString tex = cf.property(mdmath::MathTexProperty).toString();
    const bool block = cf.boolProperty(mdmath::MathBlockProperty);

    QString newTex;
    bool newBlock = block;
    if (!askFormula(&newTex, &newBlock, tex, block))
        return true;  // canceló pero atendimos el clic

    QTextCursor c(doc);
    c.setPosition(hit.first);
    const QList<mdmath::MathRun> runs = mdmath::renderFormulaRuns(fitted(newTex, c), newBlock);
    c.beginEditBlock();
    c.setPosition(hit.second, QTextCursor::KeepAnchor);
    c.removeSelectedText();
    for (const mdmath::MathRun &r : runs) {
        QTextCharFormat format = r.fmt;
        format.merge(mdlink::linkOnly(cf));  // sigue en el enlace en el que estaba
        c.insertText(r.text, format);
    }
    c.endEditBlock();
    m_editor->setCurrentCharFormat(QTextCharFormat());
    return true;
}
