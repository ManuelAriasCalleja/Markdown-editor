/// \file
/// \brief Implementación de la clasificación de lenguaje de diagrama (`kindForLanguage`).

#include "diagram.h"

#include <QHash>
#include <QRegularExpression>
#include <QStringList>

namespace mddiagram {

Kind kindForLanguage(const QString &lang)
{
    const QString l = lang.trimmed().toLower();
    if (l == QLatin1String("mermaid"))
        return Kind::Mermaid;
    if (l == QLatin1String("plantuml") || l == QLatin1String("puml")
        || l == QLatin1String("uml"))
        return Kind::PlantUml;
    return Kind::None;
}

namespace {

constexpr auto kAnyCase = QRegularExpression::CaseInsensitiveOption;

// Una búsqueda que se abandona por larga cuenta como encontrada: si no, bastaría con provocarla.
bool finds(const QRegularExpression &re, const QString &s)
{
    const QRegularExpressionMatch match = re.match(s);
    return match.hasMatch() || !match.isValid();
}

// Una barra al final une la línea con la siguiente.
QString plantUmlLines(QString source)
{
    source.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    return source.remove(QStringLiteral("\\\n"));
}

// Comienzo de una línea de PlantUML; delante puede acabar un comentario.
const QString kLineStart = QStringLiteral("^(?:.*'/)?[^\\S\\n]*+");

// ¿Es `value`, el valor de un atributo, algo que no está en el equipo?
bool isRemote(const QString &value)
{
    static const QRegularExpression re(QStringLiteral("^\\s*(?:https?:|data:|#|$)"), kAnyCase);
    return re.match(value).hasMatch();
}

// ¿Hay una etiqueta de HTML o SVG con un atributo que abre un archivo del equipo? Se leen como las
// lee un navegador: un `>` entre comillas no la acaba. Se mira desde cada `<`, aunque esté dentro
// de otra, porque Mermaid parte el texto por su cuenta.
bool tagOpensFiles(const QString &s)
{
    static const QStringList kOpening = {QStringLiteral("src"),  QStringLiteral("background"),
                                         QStringLiteral("href"), QStringLiteral("xlink:href"),
                                         QStringLiteral("data"), QStringLiteral("poster")};
    qsizetype steps = 20'000'000;  // muchas sin cerrar costarían el cuadrado
    const auto skip = [&s, &steps](qsizetype i, auto &&inside) {
        const qsizetype from = i;
        while (i < s.size() && inside(s.at(i)))
            ++i;
        steps -= i - from;
        return i;
    };
    const auto isSpace = [](QChar c) { return c.isSpace(); };
    for (qsizetype i = s.indexOf(QLatin1Char('<')); i >= 0; i = s.indexOf(QLatin1Char('<'), i + 1)) {
        if (i + 1 >= s.size() || !s.at(i + 1).isLetter())
            continue;
        qsizetype at = skip(i + 1, [](QChar c) {
            return !c.isSpace() && c != QLatin1Char('/') && c != QLatin1Char('>');
        });
        const bool link = s.mid(i + 1, at - i - 1).compare(QLatin1String("a"), Qt::CaseInsensitive) == 0;
        while (steps > 0) {
            at = skip(at, [](QChar c) { return c.isSpace() || c == QLatin1Char('/'); });
            if (at >= s.size() || s.at(at) == QLatin1Char('>'))
                break;
            const qsizetype start = at;
            at = skip(at + 1, [](QChar c) {
                return !c.isSpace() && c != QLatin1Char('/') && c != QLatin1Char('>')
                    && c != QLatin1Char('=');
            });
            const QString name = s.mid(start, at - start).toLower();
            const qsizetype equals = skip(at, isSpace);
            if (equals >= s.size() || s.at(equals) != QLatin1Char('='))
                continue;
            at = skip(equals + 1, isSpace);
            const QChar quote = at < s.size() ? s.at(at) : QChar();
            const bool quoted = quote == QLatin1Char('"') || quote == QLatin1Char('\'');
            const qsizetype value = quoted ? at + 1 : at;
            at = skip(value, [quote, quoted](QChar c) {
                return quoted ? c != quote : !c.isSpace() && c != QLatin1Char('>');
            });
            if (name == QLatin1String("srcset")
                || (kOpening.contains(name) && !(link && name.endsWith(QLatin1String("href")))
                    && !isRemote(s.mid(value, at - value))))
                return true;
            if (quoted && at < s.size())
                ++at;
        }
        if (steps <= 0)
            return true;
    }
    return false;
}

// Lo que abre archivos en Mermaid fuera de las etiquetas: CSS, los nodos y participantes con
// imagen, y cambiar lo que deja pasar.
bool mermaidOpensFiles(const QString &s)
{
    const QString local = QStringLiteral("\\s*+(?:[\"']|&quot;)?+\\s*+(?!https?:|data:");
    static const QRegularExpression css(
        QStringLiteral("\\burl\\(") + local
            + QStringLiteral("|#)|\\bimage-set\\(|@import\\s*(?:/\\*(?:[^*]|\\*(?!/))*+\\*/\\s*+)*+(?:[\"']|&quot;|url)"
                             "|\\bdompurifyConfig\\b"),
        kAnyCase);
    static const QRegularExpression image(
        QStringLiteral("\\bimg[\"']?\\s*(?:#[^\\n]*+\\s*+)*+:") + local + QLatin1Char(')'));
    static const QRegularExpression icon(
        QStringLiteral("\\bicon[\"']\\s*:") + local + QStringLiteral("|@)"));
    return finds(css, s)
        || (s.contains(QLatin1String("@{")) && finds(image, s))
        || (s.contains(QLatin1String("properties"), Qt::CaseInsensitive) && finds(icon, s));
}

// Quita un nivel de disfraz: las entidades de HTML (y las de Mermaid, `#40;`) y los escapes con
// barra de CSS, JSON y YAML.
QString unescaped(const QString &s)
{
    static const QRegularExpression re(
        QStringLiteral("&#(?:x([0-9a-f]{1,6})|([0-9]{1,7}));?|#([0-9]{1,7});|[&#]([a-z]{2,7});"
                       "|\\\\(?:u([0-9a-f]{4})|x([0-9a-f]{2})|([0-9a-f]{1,6})\\s?|\\n|([^\\n]))"),
        kAnyCase);
    static const QHash<QString, QString> names = {
        {QStringLiteral("quot"), QStringLiteral("\"")},  {QStringLiteral("apos"), QStringLiteral("'")},
        {QStringLiteral("lt"), QStringLiteral("<")},     {QStringLiteral("gt"), QStringLiteral(">")},
        {QStringLiteral("amp"), QStringLiteral("&")},    {QStringLiteral("num"), QStringLiteral("#")},
        {QStringLiteral("lpar"), QStringLiteral("(")},   {QStringLiteral("rpar"), QStringLiteral(")")},
        {QStringLiteral("colon"), QStringLiteral(":")},  {QStringLiteral("equals"), QStringLiteral("=")},
        {QStringLiteral("sol"), QStringLiteral("/")},    {QStringLiteral("bsol"), QStringLiteral("\\")},
        {QStringLiteral("commat"), QStringLiteral("@")}, {QStringLiteral("period"), QStringLiteral(".")},
        {QStringLiteral("tab"), QStringLiteral("\t")},   {QStringLiteral("newline"), QStringLiteral("\n")}};
    QString out;
    qsizetype from = 0;
    for (auto it = re.globalMatch(s); it.hasNext();) {
        const QRegularExpressionMatch m = it.next();
        out += QStringView(s).mid(from, m.capturedStart() - from);
        from = m.capturedEnd();
        char32_t code = 0;
        for (const int hex : {1, 5, 6, 7})
            if (m.hasCaptured(hex))
                code = m.captured(hex).toUInt(nullptr, 16);
        for (const int decimal : {2, 3})
            if (m.hasCaptured(decimal))
                code = m.captured(decimal).toUInt();
        if (m.hasCaptured(4))
            out += names.value(m.captured(4).toLower(), m.captured());
        else if (m.hasCaptured(8))
            out += m.captured(8);
        else if (code > 0 && code <= 0x10FFFF)
            out += QString::fromUcs4(&code, 1);
    }
    out += QStringView(s).mid(from);
    return out;
}

} // namespace

bool opensOtherFiles(Kind kind, const QString &source)
{
    if (kind == Kind::PlantUml) {
        static const QRegularExpression re(
            kLineStart + QStringLiteral("!\\s*(?:(?:include\\w*|import)\\s++(?!<)|theme\\s.*\\sfrom\\s)")
                + QStringLiteral("|<\\s*img[\\s:]+[^\\s:]"
                                 "|%(?:load_?json|load_?data|getenv)\\s*\\("
                                 "|\\\\includegraphics\\b|")
                + kLineStart
                + QStringLiteral("sprite\\s+\\$?(?=[-.]*\\w)[-.\\w]++\\s++(?![\\[{<]|jar:).*[./\\\\]\\w"),
            kAnyCase | QRegularExpression::MultilineOption
                | QRegularExpression::UseUnicodePropertiesOption);
        return finds(re, plantUmlLines(source));
    }
    if (kind == Kind::Mermaid) {
        // Las directivas se quitan antes de leer lo demás, y lo que las rodea se une. Es la
        // expresión que usa Mermaid.
        static const QRegularExpression directive(
            QStringLiteral("%%\\{\\s*(?:\\w+\\s*:|\\w+)\\s*(?:\\w+|(?:[^}]|\\}(?!%%))*+)?\\s*(?:\\}%%)?"));
        QString text = source;
        for (int level = 0; level < 10; ++level) {
            const QString joined = QString(text).remove(directive);
            for (const QString &s : {text, joined})
                // Mermaid cambia las comillas de los atributos por las sencillas.
                if (mermaidOpensFiles(s) || tagOpensFiles(s)
                    || tagOpensFiles(QString(s).replace(QLatin1Char('"'), QLatin1Char('\''))))
                    return true;
            const QString next = unescaped(text);
            if (next == text)
                return false;
            text = next;
        }
        return true;  // nadie escribe así un diagrama
    }
    return false;
}

bool usesPreprocessor(const QString &plantUml)
{
    static const QRegularExpression re(
        kLineStart + QStringLiteral("!\\s*(?!pragma\\b)[\\w$]|%\\w+\\s*\\("),
        kAnyCase | QRegularExpression::MultilineOption
            | QRegularExpression::UseUnicodePropertiesOption);
    return finds(re, plantUmlLines(plantUml));
}

Failure failureIn(Kind kind, const QString &errors)
{
    QStringList lines;
    for (const QString &line : errors.split(QLatin1Char('\n')))
        // Java anuncia las opciones que se le pasan.
        if (!line.trimmed().isEmpty() && !line.startsWith(QLatin1String("Picked up ")))
            lines << line.trimmed();
    if (lines.isEmpty())
        return {};
    // PlantUML escribe «ERROR», el número de línea y el motivo, cada uno en la suya.
    if (kind == Kind::PlantUml && lines.size() >= 3 && lines.at(0) == QLatin1String("ERROR"))
        return {lines.at(2), lines.at(1).toInt()};
    return {lines.at(0), 0};
}

} // namespace mddiagram
