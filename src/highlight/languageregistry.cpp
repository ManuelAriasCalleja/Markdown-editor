/// \file
/// \brief Implementación del registro de lenguajes: tabla alias -> LangSpec.

#include "languageregistry.h"

#include <QHash>

namespace {

// Palabras clave de la familia C (válidas en buena medida para C/C++, Java,
// C#, Go, Rust, Swift, PHP...).
const QStringList cKeywords = {
    "auto", "bool", "break", "case", "catch", "char", "class", "const",
    "constexpr", "continue", "default", "delete", "do", "double", "else",
    "enum", "explicit", "export", "extern", "false", "final", "float",
    "for", "friend", "func", "go", "goto", "if", "import", "inline", "int",
    "interface", "let", "long", "namespace", "new", "noexcept", "nullptr",
    "operator", "override", "package", "private", "protected", "public",
    "return", "short", "signed", "sizeof", "static", "struct", "switch",
    "template", "this", "throw", "true", "try", "typedef", "typename",
    "union", "unsigned", "using", "var", "virtual", "void", "volatile",
    "while"};
const QStringList jsKeywords = {
    "async", "await", "break", "case", "catch", "class", "const",
    "continue", "debugger", "default", "delete", "do", "else", "export",
    "extends", "false", "finally", "for", "from", "function", "if",
    "import", "in", "instanceof", "let", "new", "null", "of", "return",
    "super", "switch", "this", "throw", "true", "try", "typeof",
    "undefined", "var", "void", "while", "yield"};
const QStringList pyKeywords = {
    "and", "as", "assert", "async", "await", "break", "class", "continue",
    "def", "del", "elif", "else", "except", "False", "finally", "for",
    "from", "global", "if", "import", "in", "is", "lambda", "None",
    "nonlocal", "not", "or", "pass", "raise", "return", "True", "try",
    "while", "with", "yield"};

// Familias de sintaxis. Varios alias comparten familia (y por tanto spec).
enum class Family { C, CText, Go, Php, Shell, Js, Python, Hash, HashAnywhere, Perl, Ruby, Css, Scss, Generic };

// Alias de lenguaje → familia. Lo que no esté aquí cae en Generic.
const QHash<QString, Family> &aliasTable()
{
    static const QHash<QString, Family> table = {
        // Familia C y afines (comentarios // y /* */).
        {"cpp", Family::C}, {"c", Family::C}, {"c++", Family::C},
        {"cc", Family::C}, {"cxx", Family::C}, {"h", Family::C},
        {"hpp", Family::C}, {"java", Family::C}, {"cs", Family::C},
        {"csharp", Family::C}, {"go", Family::Go}, {"golang", Family::Go},
        {"rust", Family::C}, {"rs", Family::C}, {"swift", Family::C},
        {"kotlin", Family::C}, {"kt", Family::C}, {"scala", Family::C},
        // Ídem, con textos entre comillas simples.
        {"php", Family::Php}, {"dart", Family::CText},
        // Familia JavaScript/TypeScript/JSON.
        {"js", Family::Js}, {"javascript", Family::Js}, {"ts", Family::Js},
        {"typescript", Family::Js}, {"jsx", Family::Js}, {"tsx", Family::Js},
        {"json", Family::Js},
        // Python.
        {"python", Family::Python}, {"py", Family::Python},
        // Lenguajes con comentarios # (sin lista de palabras clave).
        {"bash", Family::Shell}, {"sh", Family::Shell}, {"shell", Family::Shell},
        {"zsh", Family::Shell}, {"yaml", Family::Hash}, {"yml", Family::Hash},
        {"perl", Family::Perl}, {"pl", Family::Perl}, {"ini", Family::Hash},
        {"conf", Family::Hash},
        // En estos el # no necesita un espacio delante.
        {"ruby", Family::Ruby}, {"rb", Family::Ruby},
        {"r", Family::HashAnywhere}, {"toml", Family::HashAnywhere},
        {"makefile", Family::HashAnywhere},
        // Hojas de estilo: # es un selector.
        {"css", Family::Css}, {"scss", Family::Scss}, {"less", Family::Scss},
    };
    return table;
}

} // namespace

LangSpec LanguageRegistry::specFor(const QString &language)
{
    const QString key = language.trimmed().toLower();
    // LangSpec: {keywords, slash, hash, block, hashAnywhere, quoteIsChar, quotes,
    // triple, regex, rawTicks, longQuotes, perlQuotes}.
    const QString both = QStringLiteral("\"'");
    switch (aliasTable().value(key, Family::Generic)) {
    case Family::C:
        return {cKeywords, true, false, true, false, true, both, QStringLiteral("\"")};
    case Family::CText:
        return {cKeywords, true, false, true, false, false, both, both};
    case Family::Go:
        return {cKeywords, true, false, true, false, true, QStringLiteral("\"'`"), {}, false, true};
    case Family::Php:
        return {cKeywords, true, false, true, false, false, both, both, false, false, true};
    case Family::Shell:
        return {{}, false, true, false, false, false, both, {}, false, false, true};
    case Family::Js:
        return {jsKeywords, true, false, true, false, false, QStringLiteral("\"'`"), {}, true};
    case Family::Python:
        return {pyKeywords, false, true, false, true, false, both, both};
    case Family::Hash:
        return {{}, false, true, false};
    case Family::HashAnywhere:
        return {{}, false, true, false, true, false, both, both};
    case Family::Perl:
        return {{}, false, true, false, false, false, both, {}, true, false, true, true};
    case Family::Ruby:
        return {{}, false, true, false, true, false, both, {}, true, false, true};
    case Family::Css:
        return {{}, false, false, true};
    case Family::Scss:
        return {{}, true, false, true};
    case Family::Generic:
        break;
    }
    // Desconocido: sin palabras clave, pero resaltamos cadenas, números y los
    // tres estilos de comentario habituales para que algo se vea.
    return {{}, true, true, true};
}
