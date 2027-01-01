/// \file
/// \brief Implementación de DocumentIo: carga/guardado, front matter y línea base.

#include "documentio.h"

#include "diskfile.h"
#include "legacytext.h"
#include "markdownrender.h"
#include "tableedit.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QUrl>

#include <algorithm>

namespace {

QUrl folderUrl(const QString &path)
{
    return QUrl::fromLocalFile(QFileInfo(path).absolutePath() + QLatin1Char('/'));
}

} // namespace

// Si `content` empieza por un bloque de front matter en su propia línea
// (--- … --- de YAML o +++ … +++ de TOML), lo separa: devuelve el bloque
// (delimitadores incluidos) y deja en `content` solo el cuerpo. Si no hay front
// matter, devuelve "" y no toca `content`. Así setMarkdown() no lo malinterpreta
// como una regla horizontal y los metadatos se conservan tal cual.
// En YAML también lo cierran tres puntos: sin contarlos, se tomaba por metadatos todo lo que
// hubiera hasta la siguiente raya del documento, que no llegaba a verse. Por lo mismo, una raya
// seguida de una línea en blanco es una regla horizontal (como en Pandoc), salvo que lo de
// debajo sean metadatos sin duda: empieza por una clave y va pegado al cierre.
QString DocumentIo::takeFrontMatter(QString &content)
{
    static const QRegularExpression key(QStringLiteral("^[\\w-]+[ \\t]*:(?:\\s|$)"));
    qsizetype next = 0;
    const auto takeLine = [&content, &next] {
        const qsizetype start = next;
        const qsizetype end = content.indexOf(QLatin1Char('\n'), start);
        next = end < 0 ? content.size() : end + 1;
        qsizetype last = next;
        while (last > start && content.at(last - 1).isSpace())
            --last;
        return QStringView(content).mid(start, last - start);
    };

    const QStringView opening = takeLine();
    const bool yaml = opening == QLatin1String("---");
    if (!yaml && opening != QLatin1String("+++"))
        return QString();
    bool rule = false;         // empieza como una regla horizontal
    bool blankBefore = false;  // la línea anterior está en blanco
    bool sawText = false;
    for (bool first = true; next < content.size(); first = false) {
        const QStringView line = takeLine();
        if (line == opening || (yaml && line == QLatin1String("..."))) {
            if (rule && blankBefore)
                return QString();
            const QString frontMatter = content.left(next);
            content.remove(0, next);
            return frontMatter;
        }
        blankBefore = line.isEmpty();
        if (first)
            rule = yaml && blankBefore;
        if (rule && !sawText && !blankBefore && !key.matchView(line).hasMatch())
            return QString();
        sawText = sawText || !blankBefore;
    }
    return QString();
}

QString DocumentIo::withFrontMatter(const QString &body) const
{
    if (m_frontMatter.isEmpty())
        return body;
    QString text = m_frontMatter;
    if (!text.endsWith(QLatin1Char('\n')))
        text += QLatin1Char('\n');
    if (!body.isEmpty())
        text += QLatin1Char('\n') + body;
    return text;
}

void DocumentIo::setFrontMatter(const QString &frontMatter)
{
    if (frontMatter == m_frontMatter)
        return;
    m_frontMatter = frontMatter;
    markDifferentFromDisk();
}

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
    return m_missingOnDisk || !m_legacyEncoding.isEmpty() || hasUserChanges();
}

bool DocumentIo::hasUserChanges() const
{
    return m_differsFromDisk || currentContent() != m_baseline;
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

void DocumentIo::setCurrentFile(const QString &path, const QByteArray &bytes)
{
    m_currentFile = path;
    m_diskBytes = bytes;
    m_differsFromDisk = false;
    m_missingOnDisk = false;
    m_legacyEncoding.clear();
    // Fija la línea base con el contenido ya cargado/guardado: a partir de aquí
    // "modificado" significa que el usuario lo cambió respecto a esto.
    m_baseline = currentContent();
    m_editor->document()->setModified(false);
    emit currentFileChanged(path);
}

void DocumentIo::reset(mdformat::Id format)
{
    setFormat(format);
    m_bom = false;
    m_mixedEol = false;
    m_eol = isLiteral() ? mdliteral::Eol::Lf : mdliteral::nativeEol();
    if (isLiteral())
        m_literalEditor->clear();
    m_editor->clear();
    m_editor->document()->setBaseUrl(QUrl());  // aún no tiene carpeta
    // clear() no reinicia el formato de inserción del cursor: lo restablecemos
    // para que el documento nuevo empiece sin formato heredado.
    m_editor->setCurrentCharFormat(QTextCharFormat());
    m_frontMatter.clear();  // documento nuevo: sin front matter
    setCurrentFile(QString(), QByteArray());
}

void DocumentIo::loadFromString(const QString &content, bool asModified)
{
    setFormat(mdformat::Id::Markdown);
    m_bom = false;
    m_mixedEol = false;
    m_eol = mdliteral::nativeEol();
    QString body = content;
    // Mismo tratamiento que load(): el front matter se conserva verbatim (no se
    // renderiza) y las fórmulas/notas al pie se protegen del re-parseo.
    m_frontMatter = takeFrontMatter(body);
    m_editor->document()->setBaseUrl(QUrl());  // documento sin ubicación en disco

    mdrender::setMarkdownWithExtensions(m_editor, body);
    m_editor->moveCursor(QTextCursor::Start);  // como en load()

    // Sin archivo asociado. Con `asModified` (plantillas), la línea base vacía hace
    // que cuente como modificado —así cerrar sin guardar pregunta, porque es trabajo
    // que se perdería—. Sin él (documento de bienvenida), la línea base es el propio
    // contenido: no ensucia el documento y cerrar no da la lata.
    m_currentFile.clear();
    m_diskBytes.clear();
    m_differsFromDisk = false;
    m_missingOnDisk = false;
    m_legacyEncoding.clear();
    m_baseline = asModified ? QString() : mdtable::documentMarkdown(m_editor->document());
    emit currentFileChanged(QString());
    emit documentLoaded();
}

bool DocumentIo::loadLiteral(const QString &path, const mdformat::Format &fmt,
                             QString *errorString, const QString &legacyEncoding)
{
    QByteArray bytes;
    if (!mdfile::read(path, &bytes, errorString))
        return false;
    const QByteArray onDisk = bytes;
    if (!legacyEncoding.isEmpty()) {
        QString text = mdlegacy::decode(bytes, legacyEncoding);
        text = mdlegacy::withUtf8Charset(text, fmt.charset, fmt.check == mdformat::Check::Xml);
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
    m_editor->document()->setBaseUrl(folderUrl(path));
    m_literalEditor->setPlainText(decoded.text);

    setCurrentFile(path, onDisk);
    m_legacyEncoding = legacyEncoding;  // en disco sigue como estaba: falta guardarlo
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

    QByteArray bytes;
    if (!mdfile::read(path, &bytes, errorString))
        return false;
    const QByteArray onDisk = bytes;
    if (!legacyEncoding.isEmpty())
        bytes = mdlegacy::decode(bytes, legacyEncoding).toUtf8();
    const mdliteral::Decoded decoded = mdliteral::decode(bytes, /*allowSeparators=*/true);
    if (!decoded.ok) {
        m_decodeFailed = true;  // como en loadLiteral: guardar haría definitiva la pérdida
        return false;
    }
    QString content = decoded.text;
    setFormat(fmt.literal ? mdformat::Id::Markdown : fmt.id);
    m_bom = decoded.bom;
    m_eol = decoded.eol;
    m_mixedEol = decoded.mixedEol;

    // Separa el front matter (si lo hay) antes de renderizar: se conserva
    // verbatim y se reescribe al guardar, en vez de dejarlo a merced de
    // setMarkdown() (que lo tomaría por una regla horizontal y texto suelto).
    m_frontMatter = takeFrontMatter(content);

    // Resuelve imágenes y enlaces relativos respecto al directorio del archivo
    // (debe fijarse antes de setMarkdown para que se carguen al maquetar).
    m_editor->document()->setBaseUrl(folderUrl(path));

    // Protege las extensiones del re-parseo de setMarkdown() (fórmulas, notas al
    // pie), carga y aplica las pasadas de render (fórmulas como fragmentos, notas
    // al pie en superíndice, admoniciones estilizadas). mdtable::documentMarkdown
    // deshace las protecciones al serializar, así que el round-trip es transparente.
    mdrender::setMarkdownWithExtensions(m_editor, content);
    // Queda al final, y ahí iría lo primero que se tecleara.
    m_editor->moveCursor(QTextCursor::Start);

    setCurrentFile(path, onDisk);
    m_legacyEncoding = legacyEncoding;  // en disco sigue como estaba: falta guardarlo
    emit documentLoaded();
    return true;
}

void DocumentIo::declareUtf8()
{
    // En código solo se corrige al convertirlo: un comentario puede hablar de otra cosa.
    if (format().charset == mdformat::Charset::None
        || format().charset == mdformat::Charset::Source)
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

QByteArray DocumentIo::fileBytes()
{
    if (isLiteral()) {
        declareUtf8();
        return mdliteral::encode(literalText(), m_bom, m_eol);
    }
    // Qt cierra cada párrafo con dos saltos, y empieza por uno si lo primero es una tabla: un
    // archivo de texto acaba en uno solo y no empieza por ninguno.
    const QString markdown = mdtable::documentMarkdown(m_editor->document());
    qsizetype start = 0;
    qsizetype end = markdown.size();
    while (start < end && markdown.at(start) == QLatin1Char('\n'))
        ++start;
    while (end > start && markdown.at(end - 1) == QLatin1Char('\n'))
        --end;
    const QString body =
        start < end ? markdown.mid(start, end - start) + QLatin1Char('\n') : QString();
    return mdliteral::encode(withFrontMatter(body), m_bom, m_eol);
}

void DocumentIo::moveToFolderOf(const QString &path)
{
    QTextDocument *doc = m_editor->document();
    const QUrl folder = folderUrl(path);
    if (doc->baseUrl() == folder)
        return;
    doc->setBaseUrl(folder);
    // Las imágenes relativas son ahora otras: hay que medirlas y pintarlas de nuevo.
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next())
        for (auto it = block.begin(); !it.atEnd(); ++it)
            if (const QTextFragment piece = it.fragment(); piece.charFormat().isImageFormat())
                doc->markContentsDirty(piece.position(), piece.length());
    emit folderChanged();
}

bool DocumentIo::write(const QString &path, QString *errorString)
{
    // La línea base no se actualiza hasta saber que el archivo ha quedado entero en disco.
    const QByteArray bytes = fileBytes();
    if (!mdfile::write(path, bytes, errorString))
        return false;
    m_mixedEol = false;
    moveToFolderOf(path);
    setCurrentFile(path, bytes);
    return true;
}
