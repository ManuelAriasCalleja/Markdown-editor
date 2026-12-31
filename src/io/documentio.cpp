/// \file
/// \brief Implementación de DocumentIo: carga/guardado, front matter y línea base.

#include "documentio.h"

#include "legacytext.h"
#include "markdownrender.h"
#include "tableedit.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringConverter>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextStream>
#include <QUrl>

#include <algorithm>

namespace {

// Si `content` empieza por un bloque de front matter en su propia línea
// (--- … --- de YAML o +++ … +++ de TOML), lo separa: devuelve el bloque
// (delimitadores incluidos) y deja en `content` solo el cuerpo. Si no hay front
// matter, devuelve "" y no toca `content`. Así setMarkdown() no lo malinterpreta
// como una regla horizontal y los metadatos se conservan tal cual.
// En YAML también lo cierran tres puntos: sin contarlos, se tomaba por metadatos todo lo que
// hubiera hasta la siguiente raya del documento, que no llegaba a verse.
QString takeFrontMatter(QString &content)
{
    static const QRegularExpression re(
        QStringLiteral("\\A(?:---[ \\t]*\\r?\\n.*?\\r?\\n(?:---|\\.\\.\\.)|\\+\\+\\+[ \\t]*\\r?\\n.*?\\r?\\n\\+\\+\\+)"
                       "[ \\t]*\\r?(?:\\n|\\z)"),
        QRegularExpression::DotMatchesEverythingOption);
    const QRegularExpressionMatch m = re.match(content);
    if (!m.hasMatch())
        return QString();
    const QString frontMatter = m.captured(0);
    content.remove(0, frontMatter.length());
    return frontMatter;
}

} // namespace

DocumentIo::DocumentIo(QTextEdit *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
}

QString DocumentIo::currentFile() const
{
    return m_currentFile;
}

bool DocumentIo::isModified() const
{
    return currentContent() != m_baseline;
}

QString DocumentIo::literalText() const
{
    return mdliteral::textOf(m_literalEditor->document());
}

QString DocumentIo::currentContent() const
{
    return isLiteral() ? literalText() : mdtable::documentMarkdown(m_editor->document());
}

void DocumentIo::setFormat(mdformat::Id id)
{
    if (id == m_format)
        return;
    m_format = id;
    m_mixedEol = false;
    emit formatChanged(format());
}

bool DocumentIo::hasFrontMatter() const
{
    return !m_frontMatter.isEmpty();
}

QString DocumentIo::frontMatter() const
{
    return m_frontMatter;
}

void DocumentIo::setCurrentFile(const QString &path)
{
    m_currentFile = path;
    // Fija la línea base con el contenido ya cargado/guardado: a partir de aquí
    // "modificado" significa que el usuario lo cambió respecto a esto.
    m_baseline = currentContent();
    m_editor->document()->setModified(false);
    emit currentFileChanged(path);
}

void DocumentIo::reset(mdformat::Id format)
{
    setFormat(format);
    if (isLiteral()) {
        m_literalEditor->clear();
        m_bom = false;
        m_eol = mdliteral::Eol::Lf;
        m_mixedEol = false;
    }
    m_editor->clear();
    // clear() no reinicia el formato de inserción del cursor: lo restablecemos
    // para que el documento nuevo empiece sin formato heredado.
    m_editor->setCurrentCharFormat(QTextCharFormat());
    m_frontMatter.clear();  // documento nuevo: sin front matter
    setCurrentFile(QString());
}

void DocumentIo::loadFromString(const QString &content, bool asModified)
{
    setFormat(mdformat::Id::Markdown);
    QString body = content;
    // Mismo tratamiento que load(): el front matter se conserva verbatim (no se
    // renderiza) y las fórmulas/notas al pie se protegen del re-parseo.
    m_frontMatter = takeFrontMatter(body);
    m_editor->document()->setBaseUrl(QUrl());  // documento sin ubicación en disco

    mdrender::setMarkdownWithExtensions(m_editor, body);

    // Sin archivo asociado. Con `asModified` (plantillas), la línea base vacía hace
    // que cuente como modificado —así cerrar sin guardar pregunta, porque es trabajo
    // que se perdería—. Sin él (documento de bienvenida), la línea base es el propio
    // contenido: no ensucia el documento y cerrar no da la lata.
    m_currentFile.clear();
    m_baseline = asModified ? QString() : mdtable::documentMarkdown(m_editor->document());
    emit currentFileChanged(QString());
    emit documentLoaded();
}

bool DocumentIo::loadLiteral(const QString &path, const mdformat::Format &fmt,
                             QString *errorString, const QString &legacyEncoding)
{
    // Sin QIODevice::Text: los finales de línea se detectan para reescribirlos igual.
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorString)
            *errorString = file.errorString();
        return false;
    }
    QByteArray bytes = file.readAll();
    if (!legacyEncoding.isEmpty()) {
        QString text = mdlegacy::decode(bytes, legacyEncoding);
        text = mdlegacy::withUtf8Charset(text, fmt.charset);
        bytes = text.toUtf8();
    }
    const mdliteral::Decoded decoded = mdliteral::decode(bytes);
    if (!decoded.ok) {
        // Abrirlo de todos modos cambiaría por U+FFFD lo que no se entiende, y al
        // guardar esa pérdida sería definitiva.
        m_decodeFailed = true;
        return false;
    }

    setFormat(fmt.id);
    m_frontMatter.clear();
    m_bom = decoded.bom;
    m_eol = decoded.eol;
    m_mixedEol = decoded.mixedEol;
    m_editor->clear();
    m_editor->document()->setBaseUrl(
        QUrl::fromLocalFile(QFileInfo(path).absolutePath() + QLatin1Char('/')));
    m_literalEditor->setPlainText(decoded.text);

    setCurrentFile(path);
    if (!legacyEncoding.isEmpty())
        m_baseline = QString();  // en disco sigue como estaba: falta guardarlo
    emit documentLoaded();
    return true;
}

bool DocumentIo::load(const QString &path, QString *errorString,
                      const QString &legacyEncoding)
{
    m_decodeFailed = false;
    const mdformat::Format &fmt = mdformat::forPath(path);
    if (fmt.literal && m_literalEditor)
        return loadLiteral(path, fmt, errorString, legacyEncoding);

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorString)
            *errorString = file.errorString();
        return false;
    }

    QByteArray bytes = file.readAll();
    file.close();
    if (!legacyEncoding.isEmpty())
        bytes = mdlegacy::decode(bytes, legacyEncoding).toUtf8();
    if (!mdliteral::isUnicodeText(bytes)) {
        m_decodeFailed = true;  // como en loadLiteral: guardar haría definitiva la pérdida
        return false;
    }
    QTextStream in(bytes);
    in.setEncoding(QStringConverter::Utf8);
    QString content = in.readAll();
    setFormat(fmt.literal ? mdformat::Id::Markdown : fmt.id);

    // Separa el front matter (si lo hay) antes de renderizar: se conserva
    // verbatim y se reescribe al guardar, en vez de dejarlo a merced de
    // setMarkdown() (que lo tomaría por una regla horizontal y texto suelto).
    m_frontMatter = takeFrontMatter(content);

    // Resuelve imágenes y enlaces relativos respecto al directorio del archivo
    // (debe fijarse antes de setMarkdown para que se carguen al maquetar).
    const QFileInfo info(path);
    m_editor->document()->setBaseUrl(
        QUrl::fromLocalFile(info.absolutePath() + QLatin1Char('/')));

    // Protege las extensiones del re-parseo de setMarkdown() (fórmulas, notas al
    // pie), carga y aplica las pasadas de render (fórmulas como fragmentos, notas
    // al pie en superíndice, admoniciones estilizadas). mdtable::documentMarkdown
    // deshace las protecciones al serializar, así que el round-trip es transparente.
    mdrender::setMarkdownWithExtensions(m_editor, content);

    setCurrentFile(path);
    if (!legacyEncoding.isEmpty())
        m_baseline = QString();  // en disco sigue como estaba: falta guardarlo
    emit documentLoaded();
    return true;
}

void DocumentIo::declareUtf8()
{
    if (format().charset == mdformat::Charset::None)
        return;
    const QString text = literalText();
    if (std::all_of(text.cbegin(), text.cend(), [](QChar c) { return c.unicode() < 0x80; }))
        return;
    const auto spans = mdlegacy::foreignCharsets(text, format().charset);
    QTextCursor cursor(m_literalEditor->document());
    cursor.beginEditBlock();
    for (const auto &[start, length] : spans) {
        cursor.setPosition(int(start));
        cursor.setPosition(int(start + length), QTextCursor::KeepAnchor);
        cursor.insertText(QStringLiteral("utf-8"));
    }
    cursor.endEditBlock();
}

void DocumentIo::markDifferentFromDisk()
{
    m_baseline = QString();
}

bool DocumentIo::write(const QString &path, QString *errorString)
{
    // QSaveFile escribe a un temporal y lo renombra atómicamente en commit(): si
    // el volcado falla (disco lleno, corte de energía), el archivo original queda
    // intacto en vez de truncarse. Y comprobamos el estado antes de dar por bueno
    // el guardado, para no actualizar la línea base sobre un archivo corrupto.
    QSaveFile file(path);
    const QIODevice::OpenMode mode = isLiteral()
        ? QIODevice::OpenMode(QIODevice::WriteOnly)  // los saltos los pone encode()
        : QIODevice::WriteOnly | QIODevice::Text;
    if (!file.open(mode)) {
        if (errorString)
            *errorString = file.errorString();
        return false;
    }

    if (isLiteral()) {
        declareUtf8();
        const QByteArray bytes = mdliteral::encode(literalText(), m_bom, m_eol);
        if (file.write(bytes) != bytes.size() || !file.commit()) {
            if (errorString)
                *errorString = file.errorString();
            return false;
        }
        m_mixedEol = false;
        setCurrentFile(path);
        return true;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    // Reescribe el front matter conservado delante del cuerpo, con una línea en
    // blanco de separación.
    if (!m_frontMatter.isEmpty()) {
        QString fm = m_frontMatter;
        if (!fm.endsWith(QLatin1Char('\n')))
            fm += QLatin1Char('\n');
        out << fm << '\n';
    }
    out << mdtable::documentMarkdown(m_editor->document());
    out.flush();
    if (out.status() != QTextStream::Ok || !file.commit()) {
        if (errorString)
            *errorString = file.errorString();
        return false;
    }

    setCurrentFile(path);
    return true;
}
