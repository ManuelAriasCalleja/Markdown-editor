/// \file
/// \brief Implementación de la búsqueda de lo que no es prosa en un Markdown.

#include "sourcesyntax.h"

#include <QRegularExpression>
#include <QStringList>

#include "codespanfix.h"
#include "fencescan.h"
#include "linkscan.h"
#include "mathblocks.h"
#include "rawhtml.h"
#include "tablescan.h"

namespace mdsource {

namespace {

void appendMatches(QList<Syntax> &out, const QRegularExpression &re, const QString &text, bool shown)
{
    for (auto it = re.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        out << Syntax{m.capturedStart(), m.capturedEnd(), shown};
    }
}

// Las líneas que son sintaxis enteras.
void appendLines(QList<Syntax> &out, const QString &markdown)
{
    // Con la cita y las viñetas que lleven delante.
    static const QRegularExpression ruleRe(
        QStringLiteral("^(?:[>\\s]|[-+*]\\s|[0-9]{1,9}[.)]\\s)*(?:-[ \\t]*){3,}$"));
    static const QRegularExpression underlineRe(QStringLiteral("^[>\\s]*-+\\s*$"));
    static const QRegularExpression blankRe(QStringLiteral("^[>\\s]*$"));
    static const QRegularExpression separatorRe(QStringLiteral("^[>\\s|:-]*-[>\\s|:-]*$"));
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QList<mdfence::Place> places;
    const QList<bool> indented = mdfence::indentedCode(lines, nullptr, &places);
    const QList<int> columns = mdtablescan::columns(lines);
    qsizetype start = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);
        const bool code = places.at(i).kind != mdfence::LineKind::Text || indented.at(i);
        const bool separator = columns.at(i) > 0 && i > 0 && columns.at(i - 1) > 0
                               && (i < 2 || columns.at(i - 2) == 0);
        if (code || ruleRe.match(line).hasMatch()
            || (separator && separatorRe.match(line).hasMatch())
            || (i > 0 && underlineRe.match(line).hasMatch() && !blankRe.match(lines.at(i - 1)).hasMatch()))
            out << Syntax{start, start + line.size(), true};
        start += line.size() + 1;
    }
}

}  // namespace

QList<Syntax> syntaxIn(const QString &markdown)
{
    QList<Syntax> out;
    appendLines(out, markdown);
    const auto spans = mdcodespan::inlineCode(markdown);
    for (const mdcodespan::Range &span : spans)
        out << Syntax{span.start, span.end, true};
    const auto formulas = mdmath::findMath(markdown);
    for (const mdmath::Span &formula : formulas)
        out << Syntax{formula.start, formula.start + formula.length, true};

    const QString mask = mdlinkscan::masked(markdown);  // sin el código
    const auto tags = mdhtml::markupIn(mask);
    for (const auto &[start, length] : tags)
        out << Syntax{start, start + length, false};
    static const QRegularExpression htmlCodeRe(
        QStringLiteral("<(pre|code|kbd|samp)\\b[^>]*>.*?</\\1\\s*>"),
        QRegularExpression::DotMatchesEverythingOption
            | QRegularExpression::CaseInsensitiveOption);
    appendMatches(out, htmlCodeRe, mask, true);

    const auto links = mdlinkscan::links(markdown);
    for (const mdlinkscan::Link &link : links) {
        // En los que van solo por su rótulo, cambiarlo los dejaría sin dirección.
        const bool label = link.form == mdlinkscan::Link::Form::Shortcut
                           || link.form == mdlinkscan::Link::Form::Collapsed;
        out << Syntax{label ? link.start : link.textEnd, link.end, label};
    }
    const auto addresses = mdlinkscan::addresses(markdown, links);
    for (const mdlinkscan::Address &address : addresses)
        out << Syntax{address.start, address.end, true};
    const auto definitions = mdlinkscan::definitions(markdown);
    for (const mdlinkscan::Definition &definition : definitions)
        out << Syntax{definition.start, definition.end, false};
    static const QRegularExpression noteRe(QStringLiteral("\\[\\^[^\\]\\s]+\\]"));
    appendMatches(out, noteRe, mask, true);
    // Una barra delante dice que ese signo es él mismo.
    static const QRegularExpression escapedRe(QStringLiteral("\\\\(?:-+|\\.+|[\"'\\\\])"));
    appendMatches(out, escapedRe, mask, true);
    return out;
}

}  // namespace mdsource
