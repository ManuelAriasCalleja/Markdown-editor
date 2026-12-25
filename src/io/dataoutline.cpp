/// \file
/// \brief Implementación del esquema de los archivos de datos.

#include "dataoutline.h"

#include "datasyntax.h"
#include "xmlmarkup.h"

#include <QRegularExpression>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <array>
#include <utility>

namespace mddataoutline {

namespace {

using mdsyntax::Kind;
using mdsyntax::Token;

// Más anidado no lo lee nadie, y el árbol se recorre con recursión.
constexpr int kMaxLevel = 100;

// Una línea, y corta: es para reconocerla.
QString shortened(QStringView text)
{
    constexpr int kMaxLength = 60;
    const bool cut = text.size() > kMaxLength;
    QString result = text.left(kMaxLength).toString().simplified();
    if (cut)
        result += QChar(0x2026);
    return result;
}

QString unquoted(QStringView text)
{
    text = text.trimmed();
    if (text.size() >= 2 && (text.first() == QLatin1Char('"') || text.first() == QLatin1Char('\''))
        && text.last() == text.first())
        text = text.mid(1, text.size() - 2);
    return shortened(text);
}

// Las entradas que se van encontrando, con lo que distingue a cada una.
class Items
{
public:
    // Devuelve su índice, o -1 si está demasiado dentro.
    int add(int level, const QString &name, qsizetype line, qsizetype column)
    {
        if (level > kMaxLevel) {
            m_partial = true;
            return -1;
        }
        m_items.append({level, name, int(line), int(column)});
        return int(m_items.size()) - 1;
    }
    // Solo cuenta el primero.
    void label(int item, const QString &text)
    {
        if (item >= 0 && !text.isEmpty() && !m_labelled.contains(item)) {
            m_labelled.insert(item);
            m_items[item].text += QStringLiteral(" · ") + text;
        }
    }
    // Si hay demasiadas, se quitan niveles enteros empezando por el más profundo.
    Result take()
    {
        if (m_items.size() > kMaxItems) {
            m_partial = true;
            std::array<int, kMaxLevel + 1> perLevel{};
            for (const OutlineHeading &h : std::as_const(m_items))
                ++perLevel.at(size_t(h.level));
            int levels = 1;
            int total = perLevel.at(1);
            while (levels < kMaxLevel && total + perLevel.at(size_t(levels) + 1) <= kMaxItems)
                total += perLevel.at(size_t(++levels));
            m_items.removeIf([levels](const OutlineHeading &h) { return h.level > levels; });
            m_items.resize(qMin(m_items.size(), qsizetype(kMaxItems)));
        }
        return {m_items, m_partial};
    }

private:
    QList<OutlineHeading> m_items;
    QSet<int> m_labelled;
    bool m_partial = false;
};

// Línea y columna de posiciones crecientes.
class Places
{
public:
    explicit Places(const QString &text) : m_text(text) {}
    void moveTo(qsizetype position)
    {
        for (; m_at < position; ++m_at) {
            if (m_text.at(m_at) == QLatin1Char('\n')) {
                ++m_line;
                m_lineStart = m_at + 1;
            }
        }
    }
    qsizetype line() const { return m_line; }
    qsizetype column() const { return m_at - m_lineStart; }

private:
    const QString &m_text;
    qsizetype m_at = 0;
    qsizetype m_line = 0;
    qsizetype m_lineStart = 0;
};

Result jsonOutline(const QString &text)
{
    struct Open {
        bool object;
        int level;             // el de lo que hay dentro
        int item;              // su propia entrada, si tiene
        bool inList;           // es un elemento de una lista
        int index = 0;         // en una lista, por cuál va
        bool wantsKey = true;  // en un objeto, si toca una clave
    };
    Items items;
    Places places(text);
    QList<Open> open;
    int lastKey = -1;

    const auto value = [&](QStringView scalar) {
        if (!open.isEmpty() && open.last().object && open.last().inList)
            items.label(open.last().item, unquoted(scalar));
    };
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c.isSpace())
            continue;
        if (c == QLatin1Char('{') || c == QLatin1Char('[')) {
            const bool inList = !open.isEmpty() && !open.last().object;
            int level = 1;
            int item = -1;
            if (inList) {
                places.moveTo(i);
                item = items.add(open.last().level,
                                 QStringLiteral("[%1]").arg(open.last().index),
                                 places.line(), places.column());
                level = open.last().level + 1;
            } else if (!open.isEmpty()) {
                item = lastKey;
                level = open.last().level + 1;
            }
            open.append({c == QLatin1Char('{'), level, item, inList});
        } else if (c == QLatin1Char('}') || c == QLatin1Char(']')) {
            // Un cierre que no toca no saca de donde se está.
            if (!open.isEmpty() && open.last().object == (c == QLatin1Char('}')))
                open.removeLast();
        } else if (c == QLatin1Char(',')) {
            if (!open.isEmpty()) {
                ++open.last().index;
                open.last().wantsKey = true;
            }
        } else if (c == QLatin1Char('"')) {
            const qsizetype start = i++;
            while (i < text.size() && text.at(i) != QLatin1Char('"')
                   && text.at(i) != QLatin1Char('\n'))
                i += text.at(i) == QLatin1Char('\\') ? 2 : 1;
            const QStringView quoted =
                QStringView(text).mid(start, qMin(i + 1, text.size()) - start);
            const bool closed = i < text.size() && text.at(i) == QLatin1Char('"');
            // Si falta la coma de antes, los dos puntos de después dicen que es una clave.
            qsizetype next = i + 1;
            while (next < text.size() && text.at(next).isSpace())
                ++next;
            const bool named = closed && next < text.size() && text.at(next) == QLatin1Char(':');
            if (!open.isEmpty() && open.last().object && (open.last().wantsKey || named)) {
                places.moveTo(start);
                lastKey = items.add(open.last().level, unquoted(closed ? quoted : quoted.mid(1)),
                                    places.line(), places.column());
                open.last().wantsKey = !closed;
            } else {
                value(quoted);
            }
        } else if (c != QLatin1Char(':')) {
            const qsizetype start = i;
            while (i + 1 < text.size() && !text.at(i + 1).isSpace()
                   && !QStringLiteral(",:[]{}\"").contains(text.at(i + 1)))
                ++i;
            value(QStringView(text).mid(start, i + 1 - start));
        }
    }
    return items.take();
}

// Fin de una etiqueta, que puede estar a medio escribir: la siguiente no se da por suya.
qsizetype tagEnd(const QString &text, qsizetype start)
{
    for (qsizetype i = start + 1; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c == QLatin1Char('>'))
            return i + 1;
        if (c == QLatin1Char('<'))
            return i;
        if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            i = text.indexOf(c, i + 1);
            if (i < 0)
                break;
        }
    }
    return text.size();
}

// El atributo que mejor identifica al elemento.
QString xmlLabel(QStringView tag)
{
    static const QRegularExpression attribute(
        QStringLiteral("\\s(?:xml:)?(id|name|key)\\s*=\\s*(\"[^\"]*\"|'[^']*')"));
    QString found;
    for (auto it = attribute.globalMatchView(tag); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        if (m.capturedView(1) == QLatin1String("id"))
            return unquoted(m.capturedView(2));
        if (found.isEmpty())
            found = unquoted(m.capturedView(2));
    }
    return found;
}

Result xmlOutline(const QString &text)
{
    struct Open {
        QStringView name;
        int item;
        qsizetype inside;   // dónde empieza su contenido
        int children = 0;
    };
    constexpr int kMaxLookBack = 50;
    static const QRegularExpression namePattern(QStringLiteral("^</?([^\\s/><]+)"));
    Items items;
    Places places(text);
    QList<Open> open;
    for (qsizetype i = text.indexOf(QLatin1Char('<')); i >= 0; i = text.indexOf(QLatin1Char('<'), i)) {
        const QChar next = i + 1 < text.size() ? text.at(i + 1) : QChar();
        if (next == QLatin1Char('!') || next == QLatin1Char('?')) {
            i = mdxml::markupEnd(text, i);
            continue;
        }
        const qsizetype end = tagEnd(text, i);
        const QStringView tag = QStringView(text).mid(i, end - i);
        const QStringView name = namePattern.matchView(tag).capturedView(1);
        if (name.isEmpty()) {
            i = end;
            continue;
        }
        if (next == QLatin1Char('/')) {
            // Si falta algún cierre, se busca el suyo un poco más arriba; si no está, sobra.
            qsizetype at = open.size() - 1;
            while (at >= 0 && open.size() - at <= kMaxLookBack && open.at(at).name != name)
                --at;
            if (at >= 0 && open.at(at).name == name) {
                const Open closed = open.at(at);
                open.resize(at);
                // Sin `id` ni nombre, al padre lo distingue el texto de su primer hijo.
                const QStringView inside =
                    QStringView(text).mid(closed.inside, i - closed.inside).trimmed();
                if (!open.isEmpty() && open.last().children == 1
                    && !inside.contains(QLatin1Char('<')))
                    items.label(open.last().item, shortened(inside));
            }
        } else {
            places.moveTo(i);
            const int item = items.add(int(qMin<qsizetype>(open.size(), kMaxLevel)) + 1,
                                       name.toString(), places.line(), places.column());
            items.label(item, xmlLabel(tag));
            if (!open.isEmpty())
                ++open.last().children;
            if (!tag.endsWith(QLatin1String("/>")))
                open.append({name, item, end});
        }
        i = end;
    }
    return items.take();
}

qsizetype firstNonBlank(const QString &line, qsizetype from = 0)
{
    while (from < line.size() && line.at(from).isSpace())
        ++from;
    return from;
}

// Lo que hay entre `from` y el comentario, si es un valor sencillo.
QString simpleValue(const QString &line, qsizetype from, const QList<Token> &tokens)
{
    qsizetype end = line.size();
    for (const Token &t : tokens)
        if (t.kind == Kind::Comment)
            end = t.start;
    const QStringView value = QStringView(line).mid(from, qMax<qsizetype>(0, end - from)).trimmed();
    if (value.isEmpty() || QStringLiteral("[{|>&*!").contains(value.first()))
        return {};
    return unquoted(value);
}

Result yamlOutline(const QString &text)
{
    struct Open {
        qsizetype column;  // el doble, más uno si es un guion: `- a` puede ir bajo su clave
        bool dash;
        int item = -1;
        int index = 0;
        qsizetype line = 0;
    };
    Items items;
    QList<Open> open;
    const auto closeUntil = [&open](qsizetype column) {
        while (!open.isEmpty() && open.last().column > column)
            open.removeLast();
    };
    int state = 0;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (qsizetype n = 0; n < lines.size(); ++n) {
        const QString &line = lines.at(n);
        const int before = state;
        QList<Token> tokens;
        state = mddatasyntax::scanYaml(line, state, &tokens);
        qsizetype i = firstNonBlank(line);
        if (i == line.size() || line.at(i) == QLatin1Char('#'))
            continue;
        if (before > 0 && !tokens.isEmpty() && tokens.constFirst().kind == Kind::String
            && tokens.constFirst().start <= i)
            continue;  // sigue un texto de varias líneas
        if (i == 0 && !tokens.isEmpty() && tokens.constFirst().kind == Kind::Keyword
            && (line.startsWith(QLatin1String("---")) || line.startsWith(QLatin1String("...")))) {
            open.clear();  // otro documento en el mismo archivo
            continue;
        }
        while (i < line.size() && line.at(i) == QLatin1Char('-')
               && (i + 1 == line.size() || line.at(i + 1).isSpace())) {
            const qsizetype column = i * 2 + 1;
            closeUntil(column);
            int index = 0;
            if (!open.isEmpty() && open.last().column == column) {
                index = open.last().index + 1;
                open.removeLast();
            }
            open.append({column, true, -1, index, n});
            i = firstNonBlank(line, i + 1);
        }
        const auto key = std::find_if(tokens.cbegin(), tokens.cend(), [i](const Token &t) {
            return t.kind == Kind::Attribute && t.start == i;
        });
        if (key == tokens.cend())
            continue;
        closeUntil(i * 2 - 1);
        // Los elementos de lista solo se apuntan cuando se ve que tienen algo dentro.
        int level = 1;
        for (Open &o : open) {
            if (o.item < 0)
                o.item = items.add(level, QStringLiteral("[%1]").arg(o.index), o.line,
                                   (o.column - 1) / 2);
            ++level;
        }
        const qsizetype keyEnd = key->start + key->length;
        const int item = items.add(level, unquoted(QStringView(line).mid(i, key->length)), n, i);
        if (!open.isEmpty() && open.last().dash)
            items.label(open.last().item,
                        simpleValue(line, line.indexOf(QLatin1Char(':'), keyEnd) + 1, tokens));
        open.append({i * 2, false, item, 0, n});
    }
    return items.take();
}

Result iniOutline(const QString &text)
{
    Items items;
    QList<std::pair<QString, int>> sections;  // `[a]` contiene a `[a.b]`
    bool repeated = false;                    // `[[a]]`, elemento de una lista
    int state = 0;
    int brackets = 0;  // lista de varias líneas sin cerrar
    static const QRegularExpression section(QStringLiteral("^\\s*\\[[^\\[\\]\",]*[^\\[\\]\",\\d\\s.]"));
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (qsizetype n = 0; n < lines.size(); ++n) {
        const QString &line = lines.at(n);
        const int before = state;
        QList<Token> tokens;
        state = mddatasyntax::scanIni(line, state, &tokens);
        const qsizetype i = firstNonBlank(line);
        if (i == line.size() || tokens.isEmpty())
            if (brackets == 0)
                continue;
        if (before > 0)
            continue;  // sigue un texto de varias líneas
        const Token first = tokens.isEmpty() ? Token() : tokens.constFirst();
        const bool starts = !tokens.isEmpty() && first.start == i;
        if (starts && first.kind == Kind::Tag
            && (brackets == 0 || (i == 0 && section.match(line).hasMatch()))) {
            brackets = 0;
            QString name = line.mid(i, first.length);
            repeated = name.startsWith(QLatin1String("[[")) && name.endsWith(QLatin1String("]]"));
            name = name.mid(repeated ? 2 : 1).chopped(repeated ? 2 : 1).trimmed();
            while (!sections.isEmpty()
                   && !name.startsWith(sections.constLast().first + QLatin1Char('.')))
                sections.removeLast();
            const int item = items.add(int(qMin<qsizetype>(sections.size(), kMaxLevel)) + 1,
                                       shortened(name), n, i);
            sections.append({name, item});
            continue;
        }
        qsizetype from = i;
        if (brackets == 0) {
            if (!starts || first.kind != Kind::Attribute)
                continue;
            const qsizetype keyEnd = first.start + first.length;
            items.add(int(qMin<qsizetype>(sections.size(), kMaxLevel)) + 1,
                      unquoted(QStringView(line).mid(i, first.length)), n, i);
            from = firstNonBlank(line, keyEnd) + 1;
            if (repeated)
                items.label(sections.constLast().second, simpleValue(line, from, tokens));
            from = firstNonBlank(line, from);
            if (from >= line.size() || line.at(from) != QLatin1Char('['))
                continue;
        }
        // Lo que siga hasta cerrar la lista no son claves ni secciones.
        qsizetype t = 0;
        for (qsizetype k = from; k < line.size(); ++k) {
            while (t < tokens.size() && tokens.at(t).start + tokens.at(t).length <= k)
                ++t;
            if (t < tokens.size() && tokens.at(t).start <= k
                && (tokens.at(t).kind == Kind::String || tokens.at(t).kind == Kind::Comment))
                continue;
            if (line.at(k) == QLatin1Char('['))
                ++brackets;
            else if (line.at(k) == QLatin1Char(']'))
                brackets = qMax(0, brackets - 1);
        }
    }
    return items.take();
}

}  // namespace

bool supports(mdformat::Syntax syntax)
{
    using mdformat::Syntax;
    return syntax == Syntax::Json || syntax == Syntax::Xml || syntax == Syntax::Yaml
           || syntax == Syntax::Ini;
}

Result outlineOf(const QString &text, mdformat::Syntax syntax)
{
    switch (syntax) {
    case mdformat::Syntax::Json: return jsonOutline(text);
    case mdformat::Syntax::Xml: return xmlOutline(text);
    case mdformat::Syntax::Yaml: return yamlOutline(text);
    case mdformat::Syntax::Ini: return iniOutline(text);
    default: return {};
    }
}

}  // namespace mddataoutline
