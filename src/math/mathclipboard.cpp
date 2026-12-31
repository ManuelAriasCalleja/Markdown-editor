/// \file
/// \brief Implementación de copiar y pegar fórmulas.

#include "mathclipboard.h"

#include <memory>

#include <QDataStream>
#include <QIODevice>
#include <QMimeData>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextFragment>

#include "emphasis.h"
#include "htmlanchors.h"
#include "mathblocks.h"

namespace mdmath {

namespace {

const QString &mimeType()
{
    static const QString type = QStringLiteral("application/x-md-editor-formulas");
    return type;
}

bool hasOwnContent(const QTextCursor &selection)
{
    const QTextDocument *doc = selection.document();
    if (!doc || !selection.hasSelection())
        return false;
    const int end = selection.selectionEnd();
    for (QTextBlock b = doc->findBlock(selection.selectionStart());
         b.isValid() && b.position() < end; b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QTextFragment f = it.fragment();
            if (f.position() < end && f.position() + f.length() > selection.selectionStart()
                && (f.charFormat().boolProperty(IsMathProperty)
                    || f.charFormat().objectType() == mdanchor::AnchorObjectType))
                return true;
        }
    }
    return false;
}

}  // namespace

void addFormulasTo(QMimeData *data, const QTextCursor &selection)
{
    if (!data || !hasOwnContent(selection))
        return;
    // En una copia del documento entero: de un trozo suelto se perdería, por ejemplo, la lista en
    // la que está la primera línea.
    const std::unique_ptr<QTextDocument> clone(selection.document()->clone());
    int start = selection.selectionStart();
    int end = selection.selectionEnd();
    mdanchor::restoreSource(clone.get(), &start, &end);
    const QList<QPair<int, int>> groups = mathGroupBounds(clone.get());
    int startShift = 0;  // lo que se mueven al cambiar las fórmulas por marcas
    int endShift = 0;
    for (qsizetype i = 0; i < groups.size(); ++i) {
        const int first = groups.at(i).first;
        const int last = groups.at(i).second;
        if (first < start && start < last)
            start = first;  // una fórmula se copia entera
        if (first < end && end < last)
            end = last;
        const int growth = int(QString::number(i).size()) + 2 - (last - first);
        startShift += last <= start ? growth : 0;
        endShift += last <= end ? growth : 0;
    }
    const MathSentinelTable table = replaceMathWithSentinels(clone.get());
    QTextCursor part(clone.get());
    part.setPosition(start + startShift);
    part.setPosition(end + endShift, QTextCursor::KeepAnchor);
    const QTextDocumentFragment fragment(part);

    QByteArray bytes;
    QDataStream out(&bytes, QIODevice::WriteOnly);
    out << fragment.toHtml() << table.entries;
    // Qt rellena sus formatos la primera vez que se le pide uno, y pisaría los de aquí.
    data->data(QStringLiteral("text/html"));
    data->setData(mimeType(), bytes);
    data->setText(restoreMathFromSentinels(fragment.toPlainText(), table));
}

bool pasteWithFormulas(QTextCursor &cursor, const QMimeData *data)
{
    if (!data || !data->hasFormat(mimeType()))
        return false;
    QString html;
    MathSentinelTable table;
    QDataStream in(data->data(mimeType()));
    in >> html >> table.entries;
    if (in.status() != QDataStream::Ok)
        return false;

    static const QRegularExpression re(QStringLiteral("[\\x{FDD7}]([0-9]+)[\\x{FDD8}]"));
    QTextDocument *doc = cursor.document();
    cursor.beginEditBlock();
    const int start = cursor.selectionStart();
    cursor.insertFragment(QTextDocumentFragment::fromHtml(html, doc));
    for (QTextCursor c = doc->find(re, start); !c.isNull(); c = doc->find(re, c)) {
        const int index = QStringView{c.selectedText()}.mid(1).chopped(1).toInt();
        const QTextCharFormat format = c.charFormat();
        const int style =
            mdemphasis::styleOf(format, c.blockFormat().headingLevel() > 0);
        c.removeSelectedText();
        if (index >= table.entries.size())
            continue;
        const auto &entry = table.entries.at(index);
        const QList<MathRun> runs = renderFormulaRuns(entry.first, entry.second);
        for (const MathRun &run : runs) {
            QTextCharFormat runFormat = run.fmt;
            if (style != 0)
                runFormat.setProperty(mdemphasis::StyleProperty, style);
            c.insertText(run.text, runFormat);
        }
    }
    mdanchor::renderInDocument(doc, start, cursor.position());
    cursor.endEditBlock();
    return true;
}

}  // namespace mdmath
