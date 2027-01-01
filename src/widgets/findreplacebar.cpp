/// \file
/// \brief Implementación de la barra de buscar/reemplazar (búsqueda con envoltura,
/// regex, reemplazar uno/todos).

#include "findreplacebar.h"

#include <QAction>
#include <QCheckBox>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QShortcut>
#include <QShowEvent>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>

#include "diagramdoc.h"
#include "find.h"
#include "mathblocks.h"
#include "sentinels.h"

#include <algorithm>

namespace {

// ¿El rango [start, start+length) solapa alguna fórmula? Las fórmulas son grupos
// atómicos: reemplazar dentro de una corrompe el TeX (la serialización reinyecta
// el original) o parte el grupo, así que esos aciertos se saltan al reemplazar.
bool overlapsMath(const QList<QPair<int, int>> &groups, int start, int length)
{
    const int end = start + length;
    for (const auto &g : groups)
        if (start < g.second && g.first < end)
            return true;
    return false;
}

// ¿Lleva el reemplazo (por un `$1`) una imagen o una fórmula? Como texto sería solo el
// carácter que la representa, y se perdería.
bool movesObject(const QString &replacement)
{
    return replacement.contains(QChar(QChar::ObjectReplacementCharacter));
}

// ¿Pasa de una línea o de una celda el texto de una selección?
bool hasBreaks(const QString &selected)
{
    return std::any_of(selected.cbegin(), selected.cend(), [](QChar c) {
        return c == QChar::ParagraphSeparator || c == QChar::LineSeparator
               || mdsentinel::isFrameMark(c);
    });
}

}  // namespace

FindReplaceBar::FindReplaceBar(QTextEdit *editor, QWidget *parent)
    : QToolBar(tr("Buscar"), parent)
{
    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setSingleShot(true);
    m_refreshTimer->setInterval(150);
    connect(m_refreshTimer, &QTimer::timeout, this, &FindReplaceBar::onEditorTextChanged);
    setObjectName(QStringLiteral("findBar"));  // para save/restoreState
    setMovable(false);
    buildUi();
    hide();  // oculta hasta que se pida (Ctrl+F / Ctrl+H)
    setEditor(editor);
}

void FindReplaceBar::buildUi()
{
    addWidget(new QLabel(tr("Buscar: "), this));
    m_findEdit = new QLineEdit(this);
    m_findEdit->setObjectName(QStringLiteral("findEdit"));
    m_findEdit->setAccessibleName(tr("Buscar"));  // sin esto, el campo no tiene nombre para el lector
    m_findEdit->setClearButtonEnabled(true);
    addWidget(m_findEdit);

    QAction *prev = addAction(tr("◀ Anterior"));
    connect(prev, &QAction::triggered, this, &FindReplaceBar::findPrev);
    QAction *next = addAction(tr("Siguiente ▶"));
    connect(next, &QAction::triggered, this, &FindReplaceBar::findNext);

    addSeparator();

    addWidget(new QLabel(tr("Reemplazar: "), this));
    m_replaceEdit = new QLineEdit(this);
    m_replaceEdit->setObjectName(QStringLiteral("replaceEdit"));
    m_replaceEdit->setAccessibleName(tr("Reemplazar"));
    m_replaceEdit->setClearButtonEnabled(true);
    addWidget(m_replaceEdit);

    QAction *repl = addAction(tr("Reemplazar"));
    connect(repl, &QAction::triggered, this, &FindReplaceBar::replaceOne);
    QAction *replAll = addAction(tr("Todo"));
    connect(replAll, &QAction::triggered, this, &FindReplaceBar::replaceAll);

    addSeparator();
    m_caseCheck = new QCheckBox(tr("May/min"), this);
    m_caseCheck->setToolTip(tr("Distinguir mayúsculas y minúsculas"));
    addWidget(m_caseCheck);

    m_wholeWordCheck = new QCheckBox(tr("Palabra completa"), this);
    m_wholeWordCheck->setToolTip(tr("Buscar solo palabras completas"));
    addWidget(m_wholeWordCheck);

    m_regexCheck = new QCheckBox(tr("Regex"), this);
    m_regexCheck->setToolTip(tr("Usar expresiones regulares"));
    addWidget(m_regexCheck);

    addSeparator();
    m_countLabel = new QLabel(this);
    m_countLabel->setAccessibleName(tr("Coincidencias"));
    addWidget(m_countLabel);

    QAction *close = addAction(tr("✕"));
    connect(close, &QAction::triggered, this, &FindReplaceBar::closeBar);

    // Enter busca / reemplaza; Esc cierra la barra.
    connect(m_findEdit, &QLineEdit::returnPressed, this, &FindReplaceBar::findNext);
    connect(m_replaceEdit, &QLineEdit::returnPressed, this, &FindReplaceBar::replaceOne);
    // Recalcular el contador y el resaltado al cambiar el término o las opciones.
    connect(m_findEdit, &QLineEdit::textChanged, this, &FindReplaceBar::searchAsYouType);
    connect(m_caseCheck, &QCheckBox::toggled, this, &FindReplaceBar::searchAsYouType);
    connect(m_wholeWordCheck, &QCheckBox::toggled, this, &FindReplaceBar::searchAsYouType);
    connect(m_regexCheck, &QCheckBox::toggled, this, &FindReplaceBar::searchAsYouType);

    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &FindReplaceBar::closeBar);
}

void FindReplaceBar::setEditor(QTextEdit *editor)
{
    disconnect(m_textConn);
    m_refreshTimer->stop();
    m_editor = editor;
    if (editor)
        m_textConn = connect(editor, &QTextEdit::textChanged, m_refreshTimer,
                             qOverload<>(&QTimer::start));
    // Si la barra está abierta, recuenta/re-resalta sobre el nuevo editor (cambio de
    // vista WYSIWYG↔fuente). Oculta: no hay resaltado que mantener.
    if (isVisible())
        updateMatches();
}

void FindReplaceBar::showEvent(QShowEvent *event)
{
    QToolBar::showEvent(event);
    // El modo sin distracciones la esconde y la vuelve a mostrar sin pasar por showFind(),
    // y entretanto el texto ha podido cambiar.
    if (!event->spontaneous())
        m_refreshTimer->start();
}

void FindReplaceBar::showFind()
{
    show();
    // Si hay texto seleccionado, lo usamos como término de búsqueda inicial, salvo que sea
    // lo que se acaba de encontrar: el término (una expresión regular) es otra cosa.
    const QTextCursor cursor = m_editor->textCursor();
    const QString sel = cursor.selectedText();
    if (!sel.isEmpty() && !hasBreaks(sel) && selectedMatch(cursor) < 0)
        m_findEdit->setText(sel);
    m_findEdit->setFocus();
    m_findEdit->selectAll();
    // Con el término de antes también hay una coincidencia actual.
    if (selectFirstMatch())
        m_movedByShowing = true;
}

void FindReplaceBar::showReplace()
{
    showFind();
    m_replaceEdit->setFocus();
}

void FindReplaceBar::closeBar()
{
    hide();
    clearHighlight();
    // Quien solo la ha abierto y cerrado sigue escribiendo donde estaba, y no encima de
    // una coincidencia.
    if (m_movedByShowing && cursorIsWherePlaced())
        m_editor->setTextCursor(m_origin);
    m_movedByShowing = false;
    m_placed = {};  // la próxima búsqueda parte de donde esté el cursor
    m_countLabel->clear();
    m_editor->setFocus();
}

void FindReplaceBar::findAgain(bool backward)
{
    // Sin término no hay nada que repetir: abrir la barra es lo útil (y lo que
    // espera quien pulsa F3 al llegar al documento). Con término se busca aunque
    // la barra esté oculta, sin robarle el foco al editor: el resultado se ve en
    // el propio documento y en el mensaje de estado.
    if (m_findEdit->text().isEmpty()) {
        showFind();
        return;
    }
    if (backward)
        findPrev();
    else
        findNext();
}

QList<mdfind::Match> FindReplaceBar::currentMatches() const
{
    if (!m_editor || m_findEdit->text().isEmpty())
        return {};
    QList<mdfind::Match> matches = allMatches();
    matches.removeIf([this](const mdfind::Match &m) { return isInPreview(m); });
    return matches;
}

QList<mdfind::Match> FindReplaceBar::allMatches() const
{
    return mdfind::findAll(m_editor->document()->toRawText(), m_findEdit->text(),
                           m_regexCheck->isChecked(), m_caseCheck->isChecked(),
                           m_wholeWordCheck->isChecked());
}

bool FindReplaceBar::isInPreview(const mdfind::Match &match) const
{
    return mddiagram::touchesPreview(m_editor->document(), match.start, match.start + match.length);
}

QStringList FindReplaceBar::currentReplacements() const
{
    const QStringList all =
        mdfind::replacements(m_editor->document()->toRawText(), m_findEdit->text(),
                             m_regexCheck->isChecked(), m_caseCheck->isChecked(),
                             m_wholeWordCheck->isChecked(), m_replaceEdit->text());
    // Uno por cada coincidencia de `currentMatches`, que se salta las de los diagramas.
    const QList<mdfind::Match> matches = allMatches();
    QStringList out;
    for (qsizetype i = 0; i < matches.size(); ++i)
        if (!isInPreview(matches.at(i)))
            out.append(all.at(i));
    return out;
}

void FindReplaceBar::updateMatches()
{
    showMatches(currentMatches());
}

void FindReplaceBar::searchAsYouType()
{
    selectFirstMatch();
    m_movedByShowing = false;
}

bool FindReplaceBar::cursorIsWherePlaced() const
{
    const QTextCursor now = m_editor->textCursor();
    return m_placed.document == now.document() && m_placed.position == now.position()
           && m_placed.anchor == now.anchor();
}

bool FindReplaceBar::selectFirstMatch()
{
    if (!m_editor)
        return false;
    // Se busca siempre desde el mismo sitio mientras se teclea: al corregir el término
    // no hay que quedarse más allá de lo que se había encontrado con el anterior. Si el
    // cursor no está donde se dejó, lo ha movido el usuario, y se parte de ahí.
    const QTextCursor now = m_editor->textCursor();
    if (!cursorIsWherePlaced())
        m_origin = now;

    const QList<mdfind::Match> matches = currentMatches();
    QTextCursor target = m_origin;  // sin coincidencias, de vuelta a donde estaba
    if (!matches.isEmpty()) {
        const mdfind::Match m = mdfind::firstFrom(matches, m_origin.selectionStart());
        target.setPosition(m.start);
        target.setPosition(m.start + m.length, QTextCursor::KeepAnchor);
    }
    // Solo si cambia: setTextCursor() lleva la vista al cursor.
    const bool moves =
        target.position() != now.position() || target.anchor() != now.anchor();
    if (moves)
        m_editor->setTextCursor(target);
    m_placed = {target.document(), target.anchor(), target.position()};
    showMatches(matches);
    return moves;
}

void FindReplaceBar::onEditorTextChanged()
{
    // Con la barra cerrada (F3) no hay de dónde quitar el resaltado: se va al editar.
    if (isVisible())
        updateMatches();
    else if (m_highlighting)
        clearHighlight();
}

void FindReplaceBar::clearHighlight()
{
    m_highlighting = false;
    emit highlightMatches({});
}

void FindReplaceBar::showMatches(const QList<mdfind::Match> &matches)
{
    m_refreshTimer->stop();
    if (m_findEdit->text().isEmpty()) {
        m_countLabel->clear();
    } else if (matches.isEmpty()) {
        m_countLabel->setText(tr("Sin coincidencias"));
    } else {
        // Si el cursor está justo sobre una coincidencia (tras buscar), «N de M»;
        // si no (recién escrito el término), el total.
        const int ord = mdfind::matchOrdinal(matches, m_editor->textCursor().selectionStart());
        m_countLabel->setText(ord > 0 ? tr("%1 de %2").arg(ord).arg(matches.size())
                                      : tr("%n coincidencia(s)", nullptr, int(matches.size())));
    }
    m_highlighting = !matches.isEmpty();
    emit highlightMatches(matches);
}

bool FindReplaceBar::buildRegex(QRegularExpression *re)
{
    QRegularExpression::PatternOptions opts = QRegularExpression::NoPatternOption;
    if (!m_caseCheck->isChecked())
        opts |= QRegularExpression::CaseInsensitiveOption;
    re->setPattern(m_findEdit->text());
    re->setPatternOptions(opts);
    if (!re->isValid()) {
        emit statusMessage(tr("Expresión regular no válida: %1").arg(re->errorString()),
                           4000);
        return false;
    }
    return true;
}

void FindReplaceBar::doFind(bool backward)
{
    if (!m_editor || m_findEdit->text().isEmpty())
        return;
    QRegularExpression re;
    if (m_regexCheck->isChecked() && !buildRegex(&re))
        return;  // patrón inválido: ya se avisó

    // Las mismas coincidencias que se cuentan y se resaltan, y no QTextEdit::find(), que
    // entiende a su manera las palabras completas y los saltos de línea.
    const QList<mdfind::Match> matches = currentMatches();
    if (matches.isEmpty()) {
        emit statusMessage(tr("No se encontró: %1").arg(m_findEdit->text()), 3000);
    } else {
        QTextCursor c = m_editor->textCursor();
        const mdfind::Match m = backward ? mdfind::lastBefore(matches, c.selectionStart())
                                         : mdfind::firstFrom(matches, c.selectionEnd());
        c.setPosition(m.start);
        c.setPosition(m.start + m.length, QTextCursor::KeepAnchor);
        m_editor->setTextCursor(c);
        m_placed = {};  // al seguir tecleando se parte de lo encontrado
        m_movedByShowing = false;
    }
    showMatches(matches);  // refresca «N de M» según la nueva posición del cursor
}

void FindReplaceBar::findNext()
{
    doFind(false);
}

void FindReplaceBar::findPrev()
{
    doFind(true);
}

qsizetype FindReplaceBar::selectedMatch(const QTextCursor &c) const
{
    if (!c.hasSelection())
        return -1;
    const QList<mdfind::Match> matches = currentMatches();
    const auto it = std::find_if(matches.cbegin(), matches.cend(), [&c](const mdfind::Match &m) {
        return m.start == c.selectionStart() && m.start + m.length == c.selectionEnd();
    });
    return it != matches.cend() ? it - matches.cbegin() : -1;
}

void FindReplaceBar::replaceOne()
{
    QTextCursor c = m_editor->textCursor();
    // Si la selección actual ya es la coincidencia, la reemplazamos, salvo que
    // caiga dentro de una fórmula (grupo atómico): en ese caso no se toca.
    const qsizetype match = selectedMatch(c);
    if (match >= 0
        && !overlapsMath(mdmath::mathGroupBounds(m_editor->document()),
                         c.selectionStart(), c.selectionEnd() - c.selectionStart())) {
        const QString replacement = currentReplacements().at(match);
        if (!movesObject(replacement))
            c.insertText(replacement);
    }
    findNext();
}

void FindReplaceBar::replaceAll()
{
    if (m_findEdit->text().isEmpty())
        return;

    // Camino ÚNICO de coincidencias (mdfind, el mismo que cuenta y resalta). Si el
    // patrón regex es inválido, buildRegex avisa; findAll ya devolvería vacío.
    if (m_regexCheck->isChecked()) {
        QRegularExpression re;
        if (!buildRegex(&re))
            return;  // patrón inválido: ya se avisó
    }
    const QList<mdfind::Match> matches = currentMatches();
    if (matches.isEmpty()) {
        emit statusMessage(tr("%n reemplazo(s)", nullptr, 0), 3000);
        return;
    }

    const QStringList replacements = currentReplacements();
    clearHighlight();  // que nadie recoloque las marcas en cada sustitución
    QTextDocument *doc = m_editor->document();
    // Aciertos que caen dentro de una fórmula: se omiten (reemplazarlos corrompería
    // el TeX o partiría el grupo). Se calcula una vez sobre el documento actual.
    const QList<QPair<int, int>> mathGroups = mdmath::mathGroupBounds(doc);
    QTextCursor group(doc);
    group.beginEditBlock();  // un solo paso de deshacer para todos los reemplazos
    // De atrás hacia adelante: así cada reemplazo no invalida las posiciones de los
    // anteriores (que están antes en el documento).
    int replaced = 0;
    for (int i = matches.size() - 1; i >= 0; --i) {
        if (overlapsMath(mathGroups, matches.at(i).start, matches.at(i).length)
            || movesObject(replacements.at(i)))
            continue;
        QTextCursor c(doc);
        c.setPosition(matches.at(i).start);
        c.setPosition(matches.at(i).start + matches.at(i).length, QTextCursor::KeepAnchor);
        c.insertText(replacements.at(i));
        ++replaced;
    }
    group.endEditBlock();

    emit statusMessage(tr("%n reemplazo(s)", nullptr, replaced), 3000);
    updateMatches();  // el documento cambió: recuenta y re-resalta
}
