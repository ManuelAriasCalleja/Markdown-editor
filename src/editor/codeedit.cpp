/// \file
/// \brief Implementación de las ayudas al escribir código y datos.

#include "codeedit.h"

#include <QList>
#include <QMap>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

#include "autopair.h"
#include "sourcehighlighter.h"

#include <algorithm>

namespace mdcode {

namespace {

// Agrupa los cambios en un solo paso de deshacer.
class EditBlock
{
public:
    explicit EditBlock(QTextCursor &cursor) : m_cursor(cursor) { m_cursor.beginEditBlock(); }
    ~EditBlock() { m_cursor.endEditBlock(); }
    Q_DISABLE_COPY_MOVE(EditBlock)

private:
    QTextCursor &m_cursor;
};

qsizetype blanksAtStart(const QString &line)
{
    qsizetype n = 0;
    while (n < line.size() && (line.at(n) == QLatin1Char(' ') || line.at(n) == QLatin1Char('\t')))
        ++n;
    return n;
}

// Líneas que abarca la selección. Si acaba justo al empezar una, esa no cuenta.
QList<QTextBlock> selectedLines(const QTextCursor &cursor)
{
    const QTextDocument *doc = cursor.document();
    QTextBlock block = doc->findBlock(cursor.selectionStart());
    QTextBlock last = doc->findBlock(cursor.selectionEnd());
    if (last != block && cursor.selectionEnd() == last.position())
        last = last.previous();
    QList<QTextBlock> lines;
    for (; block.isValid() && block.blockNumber() <= last.blockNumber(); block = block.next())
        lines << block;
    return lines;
}

// ¿Hay una cadena entre comillas dobles sin cerrar al final de `text`?
bool insideQuotes(const QString &text)
{
    bool open = false;
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (open && text.at(i) == QLatin1Char('\\'))
            ++i;
        else if (text.at(i) == QLatin1Char('"'))
            open = !open;
    }
    return open;
}

bool endsWithOpener(const QString &text)
{
    return text.endsWith(QLatin1Char('{')) || text.endsWith(QLatin1Char('['));
}

// Con qué empieza la línea que sigue a `before` en YAML. Nulo si no hay nada propio.
QString yamlPrefix(const QString &before, bool atEnd, const QString &unit)
{
    static const QRegularExpression parts(QStringLiteral("^([ \\t]*)((?:-[ ]+)*)(.*)$"));
    static const QRegularExpression opensBlock(QStringLiteral(":\\s*(?:[|>][+\\-0-9]*)?$"));
    static const QRegularExpression keyValue(
        QStringLiteral("^(?:\"[^\"]*\"|'[^']*'|[^\\s\"'#\\[{](?:[^#]|(?<!\\s)#)*?):\\s"));
    // El elemento entero es la cabecera de un texto en bloque: `- |`.
    static const QRegularExpression blockItem(QStringLiteral("^[|>][+\\-0-9]*$"));
    const QRegularExpressionMatch m = parts.match(before);
    QString blanks = m.captured(1);
    const QString marker = m.captured(2);
    const QString content = m.captured(3).trimmed();
    QString under = blanks + QString(marker.size(), QLatin1Char(' '));
    if (content.startsWith(QLatin1Char('#')))
        return blanks;
    if (insideQuotes(content))
        return blanks;
    if (opensBlock.match(content).hasMatch() || endsWithOpener(content)
        || (!marker.isEmpty() && blockItem.match(content).hasMatch()))
        return under + unit;
    if (marker.isEmpty())
        return QString();
    if (keyValue.match(content).hasMatch())
        return under;  // otra clave del mismo elemento
    return atEnd ? under.chopped(marker.trimmed().size() == 1 ? marker.size() : 2)
                       + QStringLiteral("- ")
                 : QString();
}

// Los signos de una línea que cuentan como código, con su posición en el documento.
QList<std::pair<int, QChar>> bracketsIn(const QTextBlock &block, Syntax syntax)
{
    const QString text = block.text();
    QList<mdsyntax::Token> tokens;
    SourceHighlighter::scan(syntax, text, block.previous().userState(), &tokens);
    QList<std::pair<int, QChar>> found;
    qsizetype t = 0;
    for (qsizetype i = 0; i < text.size(); ++i) {
        while (t < tokens.size() && tokens.at(t).start + tokens.at(t).length <= i)
            ++t;
        if (t < tokens.size() && tokens.at(t).start <= i) {
            const mdsyntax::Kind kind = tokens.at(t).kind;
            // Attribute: la clave de un JSON también es una cadena.
            if (kind == mdsyntax::Kind::String || kind == mdsyntax::Kind::Comment
                || kind == mdsyntax::Kind::Attribute)
                continue;
        }
        if (QStringLiteral("()[]{}").contains(text.at(i)))
            found.append({block.position() + int(i), text.at(i)});
    }
    return found;
}

}  // namespace

Comment commentFor(Syntax syntax, const QString &suffix)
{
    const QString open = QStringLiteral("<!--");
    const QString close = QStringLiteral("-->");
    switch (syntax) {
    case Syntax::Html: return {open, close, close};
    case Syntax::Xhtml:
    case Syntax::Xml:
    case Syntax::Dtd: return {open, close, QStringLiteral("--")};  // XML no admite ni eso
    case Syntax::Css: return {QStringLiteral("/*"), QStringLiteral("*/"), QStringLiteral("*/")};
    case Syntax::Yaml: return {QStringLiteral("#"), {}, {}};
    case Syntax::Ini:
        return {suffix.compare(QLatin1String("ini"), Qt::CaseInsensitive) == 0
                    ? QStringLiteral(";") : QStringLiteral("#"), {}, {}};
    case Syntax::Json:
    case Syntax::None: break;
    }
    return {};
}

QString indentUnit(const QTextDocument *document, Syntax syntax)
{
    // Se mira solo el principio de cada línea, sin copiarla: puede medir un mega.
    constexpr int kMaxLines = 1000;
    constexpr int kMaxStep = 8;
    QMap<int, int> steps;  // salto de sangría -> veces
    int previous = 0;
    int tabs = 0;
    int seen = 0;
    for (QTextBlock b = document->begin(); b.isValid() && seen < kMaxLines; b = b.next(), ++seen) {
        if (document->characterAt(b.position()) == QLatin1Char('\t')) {
            ++tabs;
            continue;
        }
        int blanks = 0;
        while (blanks < b.length() - 1
               && document->characterAt(b.position() + blanks) == QLatin1Char(' '))
            ++blanks;
        if (blanks == b.length() - 1)
            continue;  // en blanco
        if (blanks - previous > 1 && blanks - previous <= kMaxStep)  // 1: alineado de adorno
            ++steps[blanks - previous];
        previous = blanks;
    }
    int width = 0;
    int spaces = 0;
    for (auto it = steps.cbegin(); it != steps.cend(); ++it) {
        if (it.value() > spaces) {
            width = it.key();
            spaces = it.value();
        }
    }
    if (syntax != Syntax::Yaml && (tabs > spaces || (width == 0 && syntax == Syntax::None)))
        return QStringLiteral("\t");
    return QString(width > 0 ? width : 2, QLatin1Char(' '));
}

void newLine(QTextCursor &cursor, Syntax syntax, const QString &unit)
{
    const EditBlock step(cursor);
    cursor.removeSelectedText();
    const QString line = cursor.block().text();
    const QString before = line.left(cursor.positionInBlock());
    const QString after = line.mid(cursor.positionInBlock());
    const QString blanks = before.left(blanksAtStart(before));
    const QString content = before.trimmed();

    if (syntax == Syntax::Yaml) {
        if (content == QLatin1String("-") && before.endsWith(QLatin1Char(' '))
            && after.trimmed().isEmpty()) {
            // Elemento vacío: se sale de la lista, como en Markdown.
            cursor.movePosition(QTextCursor::StartOfBlock);
            cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            cursor.removeSelectedText();
            return;
        }
        const QString prefix = yamlPrefix(before, after.trimmed().isEmpty(), unit);
        if (!prefix.isNull() && !endsWithOpener(content)) {
            cursor.insertText(QLatin1Char('\n') + prefix);
            return;
        }
    }

    const bool brackets =
        syntax == Syntax::Json || syntax == Syntax::Css || syntax == Syntax::Yaml || syntax == Syntax::Ini;
    // En CSS, `#menu {` es un selector.
    const bool comment = content.startsWith(QLatin1Char('#'))
                         && (syntax == Syntax::Yaml || syntax == Syntax::Ini);
    if (!brackets || !endsWithOpener(content) || insideQuotes(before) || comment) {
        cursor.insertText(QLatin1Char('\n') + blanks);
        return;
    }
    cursor.insertText(QLatin1Char('\n') + blanks + unit);
    const QChar closer = content.endsWith(QLatin1Char('{')) ? QLatin1Char('}') : QLatin1Char(']');
    if (after.trimmed().startsWith(closer)) {
        // Entre `{` y `}`: el cierre baja a su propia línea y el cursor queda en medio.
        const int inside = cursor.position();
        cursor.setPosition(inside + int(blanksAtStart(after)), QTextCursor::KeepAnchor);
        cursor.insertText(QLatin1Char('\n') + blanks);
        cursor.setPosition(inside);
    }
}

void indent(QTextCursor &cursor, const QString &unit)
{
    const EditBlock step(cursor);
    const QList<QTextBlock> lines = selectedLines(cursor);
    const QTextBlock &first = lines.constFirst();
    // Si pasa de línea, aunque solo sea el salto: sustituir el texto por un tabulador es
    // para lo que se selecciona dentro de una.
    const bool whole = cursor.hasSelection()
        && (!first.contains(cursor.selectionEnd())
            || (cursor.selectionStart() <= first.position() + blanksAtStart(first.text())
                && cursor.selectionEnd() >= first.position() + first.length() - 1));
    if (whole) {
        QTextCursor edit(cursor.document());
        for (const QTextBlock &line : lines) {
            if (line.text().trimmed().isEmpty())
                continue;  // no dejar espacios sueltos
            edit.setPosition(line.position());
            edit.insertText(unit);
        }
        return;
    }
    cursor.removeSelectedText();
    if (unit == QLatin1String("\t"))
        cursor.insertText(unit);
    else
        cursor.insertText(QString(unit.size() - cursor.positionInBlock() % unit.size(),
                                  QLatin1Char(' ')));
}

void unindent(QTextCursor &cursor, const QString &unit)
{
    const EditBlock step(cursor);
    constexpr qsizetype kTabWidth = 4;  // si la línea va con espacios y el documento no
    const qsizetype width = unit == QLatin1String("\t") ? kTabWidth : unit.size();
    QTextCursor edit(cursor.document());
    const QList<QTextBlock> lines = selectedLines(cursor);
    for (const QTextBlock &line : lines) {
        const QString text = line.text();
        qsizetype count = 0;
        if (text.startsWith(QLatin1Char('\t')))
            count = 1;
        else
            while (count < width && count < text.size() && text.at(count) == QLatin1Char(' '))
                ++count;
        edit.setPosition(line.position());
        edit.setPosition(line.position() + int(count), QTextCursor::KeepAnchor);
        edit.removeSelectedText();
    }
}

bool toggleComment(QTextCursor &cursor, const Comment &comment)
{
    if (comment.open.isEmpty())
        return false;
    QList<QTextBlock> lines = selectedLines(cursor);
    const QTextBlock only = lines.constFirst();
    lines.removeIf([](const QTextBlock &b) { return b.text().trimmed().isEmpty(); });

    const EditBlock step(cursor);
    const QLatin1Char space(' ');
    if (lines.isEmpty()) {  // línea en blanco: un comentario listo para escribir
        cursor.setPosition(only.position() + only.length() - 1);
        cursor.insertText(comment.open + space);
        if (!comment.close.isEmpty()) {
            const int inside = cursor.position();
            cursor.insertText(space + comment.close);
            cursor.setPosition(inside);
        }
        return true;
    }

    QTextCursor edit(cursor.document());
    const auto remove = [&edit](int from, qsizetype length) {
        edit.setPosition(from);
        edit.setPosition(from + int(length), QTextCursor::KeepAnchor);
        edit.removeSelectedText();
    };

    if (comment.close.isEmpty()) {
        qsizetype column = blanksAtStart(lines.constFirst().text());
        bool commented = true;
        for (const QTextBlock &b : std::as_const(lines)) {
            const QString text = b.text();
            column = qMin(column, blanksAtStart(text));
            commented = commented && text.mid(blanksAtStart(text)).startsWith(comment.open);
        }
        for (const QTextBlock &b : std::as_const(lines)) {
            if (commented) {
                const QString text = b.text();
                const qsizetype at = blanksAtStart(text);
                const qsizetype end = at + comment.open.size();
                remove(b.position() + int(at),
                       comment.open.size() + (text.mid(end, 1) == space ? 1 : 0));
            } else {
                edit.setPosition(b.position() + int(column));
                edit.insertText(comment.open + space);
            }
        }
        return true;
    }

    // Un solo comentario alrededor de todas las líneas.
    const QTextBlock last = lines.constLast();
    const int start =
        lines.constFirst().position() + int(blanksAtStart(lines.constFirst().text()));
    QString lastText = last.text();
    while (lastText.back().isSpace())
        lastText.chop(1);
    const int end = last.position() + int(lastText.size());
    edit.setPosition(start);
    edit.setPosition(end, QTextCursor::KeepAnchor);
    const QString text = edit.selectedText();
    const qsizetype marks = comment.open.size() + comment.close.size();
    if (text.size() >= marks && text.startsWith(comment.open) && text.endsWith(comment.close)) {
        const QString inner = text.mid(comment.open.size(), text.size() - marks);
        if (inner.contains(comment.forbidden))
            return false;  // son varios, no uno
        const int back = inner.size() > 1 && inner.endsWith(space) ? 1 : 0;
        remove(end - int(comment.close.size()) - back, comment.close.size() + back);
        remove(start, comment.open.size() + (inner.startsWith(space) ? 1 : 0));
        return true;
    }
    if (text.contains(comment.forbidden) || text.contains(comment.open))
        return false;
    edit.setPosition(end);
    edit.insertText(space + comment.close);
    edit.setPosition(start);
    edit.insertText(comment.open + space);
    return true;
}

bool typePair(QTextCursor &cursor, QChar typed)
{
    static const QList<mdautopair::Pair> pairs = {
        {QLatin1Char('('), QLatin1Char(')')},
        {QLatin1Char('['), QLatin1Char(']')},
        {QLatin1Char('{'), QLatin1Char('}')},
        {QLatin1Char('"'), QLatin1Char('"')},
    };
    if (!cursor.hasSelection()) {
        const QString before = cursor.block().text().left(cursor.positionInBlock());
        const bool escaped = before.endsWith(QLatin1Char('\\'));
        if (typed == QLatin1Char('"')) {
            // Dentro de una cadena, unas comillas la cierran: solo se salta el cierre que
            // ya esté puesto. Escapadas o pegadas a una palabra, son texto.
            const bool atClose =
                cursor.document()->characterAt(cursor.position()) == QLatin1Char('"');
            const bool open = insideQuotes(before);
            if (escaped || open != atClose)
                return false;
            if (!open && !before.isEmpty() && before.back().isLetterOrNumber())
                return false;
        } else if (insideQuotes(before)) {
            return false;  // el texto de una cadena se escribe tal cual
        }
    }
    return mdautopair::apply(cursor, typed, pairs);
}

std::optional<std::pair<int, int>> matchingBrackets(const QTextDocument *document, int position,
                                                    Syntax syntax)
{
    // Se busca en cada movimiento del cursor: con un tope, para que no se note.
    constexpr int kMaxCharacters = 50000;
    const QString brackets = QStringLiteral("()[]{}");
    for (const int at : {position, position - 1}) {
        if (at < 0 || !brackets.contains(document->characterAt(at)))
            continue;
        const QChar mine = document->characterAt(at);
        const qsizetype index = brackets.indexOf(mine);
        const bool forward = index % 2 == 0;
        const QChar other = brackets.at(forward ? index + 1 : index - 1);
        int depth = 0;
        int budget = kMaxCharacters;
        for (QTextBlock b = document->findBlock(at); b.isValid();
             b = forward ? b.next() : b.previous()) {
            budget -= b.length();
            if (budget < 0)
                break;
            QList<std::pair<int, QChar>> found = bracketsIn(b, syntax);
            if (!forward)
                std::reverse(found.begin(), found.end());
            if (b.contains(at) && !found.contains(std::pair<int, QChar>(at, mine)))
                break;  // está en una cadena o en un comentario
            for (const auto &[where, sign] : std::as_const(found)) {
                if (forward ? where < at : where > at)
                    continue;
                if (sign == mine)
                    ++depth;
                else if (sign == other && --depth == 0)
                    return std::pair(at, where);
            }
        }
    }
    return std::nullopt;
}

}  // namespace mdcode
