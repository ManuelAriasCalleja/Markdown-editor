/// \file
/// \brief Implementación de ExportController: diálogos de exportación/impresión y escritura a disco.

#include "exportcontroller.h"

#include <memory>

#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMimeData>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFileInfo>
#include <QInputDialog>
#include <QLocale>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QPrinter>
#include <QTemporaryDir>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextEdit>

#include "appsettings.h"
#include "codehighlighter.h"
#include "diskfile.h"
#include "documentio.h"
#include "exporters.h"
#include "fileerrors.h"
#include "htmlpage.h"
#include "literaltext.h"
#include "markdownrender.h"
#include "focuseditor.h"
#include "docclipboard.h"
#include "savepath.h"
#include "splitviewcontroller.h"
#include "tableedit.h"
#include "typography.h"

// Los textos visibles conservan el contexto de traducción "MainWindow": se usan
// con QCoreApplication::translate("MainWindow", ...) en vez de tr() (cuyo contexto
// sería "ExportController") para no re-hogar en los 8 .ts las cadenas ya
// traducidas al moverlas desde MainWindow. lupdate las atribuye a "MainWindow" al
// ver el literal. Ver la nota de i18n en CLAUDE.md.

namespace {

// El texto seleccionado en un editor de código, tal cual.
QString selectedSource(const QTextCursor &cursor)
{
    return cursor.selectedText().replace(QChar::ParagraphSeparator, QLatin1Char('\n'));
}

}  // namespace

ExportController::ExportController(QTextEdit *editor, DocumentIo *documentIo,
                                   SplitViewController *split, QWidget *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_documentIo(documentIo)
    , m_split(split)
    , m_parent(parent)
{
}

QString ExportController::exportTitle() const
{
    if (m_documentIo->format().webPage) {
        const mdhtmlpage::Document page(m_documentIo->literalText(),
                                        m_editor->document()->baseUrl(), QFont());
        return page.metaInformation(QTextDocument::DocumentTitle);  // su <title>
    }
    return mdexport::frontMatterValue(m_documentIo->frontMatter(),
                                      QStringLiteral("title"));
}

bool ExportController::chooseExportLanguage(mdexport::Language *out)
{
    // Idioma por defecto: `lang`/`language` del front matter; si no, el de la
    // app; si tampoco, el del sistema.
    const QString fm = m_documentIo->frontMatter();
    QString code = mdexport::frontMatterValue(fm, QStringLiteral("lang"));
    if (code.isEmpty())
        code = mdexport::frontMatterValue(fm, QStringLiteral("language"));
    if (code.isEmpty())
        code = AppSettings::language();
    if (code.isEmpty())
        code = QLocale::system().name();  // p. ej. "es_ES"
    const mdexport::Language def = mdexport::languageForCode(code);

    const QList<mdexport::Language> langs = mdexport::languages();
    QStringList names;
    int current = 0;
    for (int i = 0; i < langs.size(); ++i) {
        names << langs.at(i).name;
        if (langs.at(i).code == def.code)
            current = i;
    }

    bool ok = false;
    const QString chosen = QInputDialog::getItem(
        m_parent, QCoreApplication::translate("MainWindow", "Idioma del documento"),
        QCoreApplication::translate("MainWindow", "Idioma para la exportación:"),
        names, current, /*editable=*/false, &ok);
    if (!ok)
        return false;
    *out = langs.at(names.indexOf(chosen));
    return true;
}

QString ExportController::suggestedExportPath(const QString &ext) const
{
    const QString currentFile = m_documentIo->currentFile();
    if (currentFile.isEmpty())
        return QDir::homePath() + QStringLiteral("/documento.") + ext;
    const QFileInfo info(currentFile);
    const QString base = info.absolutePath() + QLatin1Char('/') + info.completeBaseName();
    const QString path = base + QLatin1Char('.') + ext;
    // De un .tex a LaTeX: no se propone pisar el propio documento.
    return QFileInfo(path) == info ? base + QStringLiteral("-export.") + ext : path;
}

QString ExportController::promptSavePath(const QString &title, const QString &filter,
                                         const QString &ext)
{
    QString path = mdsavepath::withExtension(
        m_parent,
        QFileDialog::getSaveFileName(m_parent, title, suggestedExportPath(ext), filter), ext);
    const QString currentFile = m_documentIo->currentFile();
    if (path.isEmpty() || currentFile.isEmpty() || QFileInfo(path) != QFileInfo(currentFile))
        return path;
    // Lo exportado sustituiría al original, y el editor lo recargaría sin poder deshacerlo.
    QMessageBox::warning(m_parent,
                         QCoreApplication::translate("MainWindow", "No se pudo exportar"),
                         QCoreApplication::translate(
                             "MainWindow",
                             "«%1» es el documento abierto, y la exportación lo sustituiría. "
                             "Elige otro nombre.")
                             .arg(QDir::toNativeSeparators(path)));
    return QString();
}

bool ExportController::writeUtf8File(const QString &path, const QString &contents,
                                    QString *error)
{
    return mdfile::write(
        path, mdliteral::encode(contents, /*bom=*/false, mdliteral::nativeEol()), error);
}

const QTextDocument *ExportController::sourceDocument()
{
    if (!m_split->isLiteral())
        return m_editor->document();
    // Con su letra de ancho fijo, para que sigan cuadrando las columnas alineadas con
    // espacios.
    if (m_documentIo->format().webPage) {
        // La página, no su código: como se ve en la vista previa.
        m_literalDocument = std::make_unique<mdhtmlpage::Document>(
            m_documentIo->literalText(), m_editor->document()->baseUrl(),
            m_editor->document()->defaultFont());
        return m_literalDocument.get();
    }
    m_literalDocument = std::make_unique<QTextDocument>();
    m_literalDocument->setDefaultFont(m_split->sourceEditor()->document()->defaultFont());
    m_literalDocument->setPlainText(m_documentIo->literalText());
    return m_literalDocument.get();
}

QTextDocument *ExportController::exportClone()
{
    return mdexport::cloneForExport(sourceDocument(), m_documentIo->format().webPage);
}

bool ExportController::runExport(const FileExporter &exp)
{
    m_split->commitSourceToDocument();

    mdexport::Language language;
    if (exp.needsLanguage && !chooseExportLanguage(&language))
        return false;

    const QString path = promptSavePath(
        QCoreApplication::translate("MainWindow", exp.title),
        QCoreApplication::translate("MainWindow", exp.filter), exp.ext);
    if (path.isEmpty())
        return false;

    // Documento a serializar: el clon «plano» (limpio de propiedades de math) para
    // casi todos; el original para LaTeX, que emite las fórmulas verbatim.
    const QTextDocument *source = sourceDocument();
    const QTextDocument *doc = source;
    std::unique_ptr<QTextDocument> flat;
    if (exp.useFlatClone) {
        flat.reset(mdexport::cloneForExport(source, m_documentIo->format().webPage));
        if (exp.needsBaseUrl)  // resolver imágenes de ruta relativa al embeberlas
            flat->setBaseUrl(source->baseUrl());
        doc = flat.get();
    }

    QString error;
    if (!exp.write(doc, path, language, exportTitle(), &error)) {
        mdfileerr::showError(m_parent,
                             QCoreApplication::translate("MainWindow", "No se pudo exportar"),
                             QCoreApplication::translate("MainWindow", exp.errorMsg)
                                 .arg(QDir::toNativeSeparators(path)),
                             // Los escritores (puros) no traducen: marcan sus
                             // mensajes con QT_TRANSLATE_NOOP y se traducen aquí. Un
                             // errorString() del sistema no está en el catálogo y
                             // pasa tal cual.
                             path, QCoreApplication::translate("MainWindow",
                                                               error.toUtf8().constData()),
                             mdfileerr::Op::Write);
        return false;
    }
    emit statusMessage(QCoreApplication::translate("MainWindow", exp.okMsg).arg(path), 4000);
    return true;
}

bool ExportController::writePdf(QTextDocument *doc, const QString &path)
{
    // QPrinter escribe encima de lo que haya, y no avisa ni si no puede crear el archivo ni si
    // el disco se llena a la mitad. Se hace en una carpeta temporal, se mira si llega al final y
    // solo entonces se pone en su sitio.
    const QTemporaryDir dir;
    const QString draft = dir.filePath(QStringLiteral("export.pdf"));
    QString error = dir.errorString();
    if (dir.isValid()) {
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(draft);
        applyPdfMetadata(&printer);
        renderToPrinter(doc, &printer);
    }
    QByteArray pdf;
    if (mdexport::isCompletePdf(draft) && mdfile::read(draft, &pdf, &error)
        && mdfile::write(path, pdf, &error)) {
        emit statusMessage(
            QCoreApplication::translate("MainWindow", "Exportado a PDF: %1").arg(path), 4000);
        return true;
    }
    mdfileerr::showError(m_parent,
                         QCoreApplication::translate("MainWindow", "No se pudo exportar"),
                         QCoreApplication::translate("MainWindow",
                             "No se pudo exportar a PDF «%1».")
                             .arg(QDir::toNativeSeparators(path)),
                         path, error, mdfileerr::Op::Write);
    return false;
}

void ExportController::applyPdfMetadata(QPrinter *printer) const
{
    const mdexport::PdfInfo info = mdexport::pdfDocumentInfo(m_documentIo->frontMatter());
    if (!info.title.isEmpty())
        printer->setDocName(info.title);
    if (!info.creator.isEmpty())
        printer->setCreator(info.creator);  // Qt6 no tiene setAuthor; el autor va a «Creator»
}

void ExportController::renderToPrinter(QTextDocument *doc, QPrinter *printer) const
{
    mdexport::bakeImageResources(doc);
    mdtypography::frameCells(doc);
    mdexport::paintPaginated(printer, doc, AppSettings::printPageNumbers());
}

bool ExportController::print()
{
    m_split->commitSourceToDocument();  // en modo fuente, imprime el contenido al día
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, m_parent);
    dialog.setWindowTitle(QCoreApplication::translate("MainWindow", "Imprimir"));
    if (dialog.exec() != QDialog::Accepted)
        return false;
    std::unique_ptr<QTextDocument> flat(
        exportClone());
    renderToPrinter(flat.get(), &printer);
    emit statusMessage(QCoreApplication::translate("MainWindow", "Documento enviado a la impresora."), 4000);
    reportMissingCjkFont(flat.get());  // el papel sufre lo mismo que el PDF
    return true;
}

std::unique_ptr<QTextDocument> ExportController::selectionClone()
{
    const QTextEdit *active = m_split->activeEditor();
    const QTextCursor cursor = active->textCursor();
    if (!cursor.hasSelection())
        return nullptr;
    if (m_split->isLiteral() || active == m_editor)
        return std::unique_ptr<QTextDocument>(
            mdexport::cloneForExport(active->document(), false, cursor));

    // Lo seleccionado es código Markdown: se da por el documento que sería, con el aspecto que
    // tendría en el otro editor.
    QTextDocument doc;
    doc.setBaseUrl(m_editor->document()->baseUrl());
    doc.setDefaultFont(m_editor->document()->defaultFont());
    doc.setMarkdown(mdrender::protect(selectedSource(cursor)), mdrender::kMarkdownFeatures);
    mdrender::renderPasses(&doc);
    mdtypography::frameTables(&doc, m_editor->palette().color(QPalette::Mid));
    mdtypography::apply(&doc);
    new CodeBlockHighlighter(&doc);  // para que cloneForExport le dé color al código
    return std::unique_ptr<QTextDocument>(mdexport::cloneForExport(&doc));
}

bool ExportController::printSelection()
{
    m_split->commitSourceToDocument();
    std::unique_ptr<QTextDocument> doc = selectionClone();
    if (!doc) {
        emit statusMessage(QCoreApplication::translate("MainWindow", "No hay texto seleccionado."), 4000);
        return false;
    }
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, m_parent);
    dialog.setWindowTitle(QCoreApplication::translate("MainWindow", "Imprimir selección"));
    if (dialog.exec() != QDialog::Accepted)
        return false;
    renderToPrinter(doc.get(), &printer);
    emit statusMessage(QCoreApplication::translate("MainWindow", "Selección enviada a la impresora."), 4000);
    return true;
}

bool ExportController::exportSelectionPdf()
{
    m_split->commitSourceToDocument();
    std::unique_ptr<QTextDocument> doc = selectionClone();
    if (!doc) {
        emit statusMessage(QCoreApplication::translate("MainWindow", "No hay texto seleccionado."), 4000);
        return false;
    }
    const QString path = promptSavePath(
        QCoreApplication::translate("MainWindow", "Exportar selección a PDF"),
        QCoreApplication::translate("MainWindow", "PDF (*.pdf)"), QStringLiteral("pdf"));
    return !path.isEmpty() && writePdf(doc.get(), path);
}

bool ExportController::printPreview()
{
    m_split->commitSourceToDocument();  // en modo fuente, previsualiza lo último
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog dialog(&printer, m_parent);
    dialog.setWindowTitle(
        QCoreApplication::translate("MainWindow", "Vista previa de impresión"));
    // El render se pide cada vez que la vista lo necesita (zoom, cambio de página…).
    connect(&dialog, &QPrintPreviewDialog::paintRequested, this, [this](QPrinter *p) {
        std::unique_ptr<QTextDocument> flat(
            exportClone());
        renderToPrinter(flat.get(), p);
    });
    return dialog.exec() == QDialog::Accepted;
}

void ExportController::setClipboardMime(QMimeData *mime, const char *statusMsg)
{
    QApplication::clipboard()->setMimeData(mime);  // toma propiedad de `mime`
    emit statusMessage(QCoreApplication::translate("MainWindow", statusMsg), 4000);
}

void ExportController::copyHtmlToClipboard()
{
    m_split->commitSourceToDocument();  // en modo fuente, copia lo último
    std::unique_ptr<QTextDocument> flat;
    if (const QTextCursor cursor = m_split->activeEditor()->textCursor();
        m_documentIo->format().webPage && cursor.hasSelection()) {
        // El trozo de página que describe, como al copiarla entera; no su código.
        const mdhtmlpage::Document part(selectedSource(cursor), m_editor->document()->baseUrl(),
                                        m_editor->document()->defaultFont());
        flat.reset(mdexport::cloneForExport(&part, true));
    } else {
        flat = selectionClone();
    }
    if (!flat)
        flat.reset(exportClone());
    auto *mime = new QMimeData;
    // Con las imágenes embebidas: el destino del pegado (correo, procesador de
    // textos) no tiene forma de resolver una ruta relativa como `imagen.png`, así
    // que sin esto se pegaba el texto y las imágenes se perdían por el camino.
    mime->setHtml(mdexport::toHtmlDocument(flat.get(), mdexport::Language{}, QString()));
    mime->setText(mdexport::toPlainText(flat.get()));  // reserva para destinos sin formato
    setClipboardMime(mime, QT_TRANSLATE_NOOP("MainWindow", "Copiado como HTML al portapapeles."));
}

void ExportController::copyMarkdownToClipboard()
{
    m_split->commitSourceToDocument();  // en modo fuente, copia lo último
    // Con selección, solo el fragmento; sin ella, el documento entero por la ruta
    // canónica directa (la probada para guardar). El Markdown va como texto plano:
    // es lo que se pega en otro editor de Markdown o en un campo de código.
    const QTextEdit *active = m_split->activeEditor();
    const QTextCursor cursor = active->textCursor();
    QString md;
    if (active != m_editor)  // en la vista de código ya es Markdown: tal cual
        md = cursor.hasSelection() ? selectedSource(cursor) : mdliteral::textOf(active->document());
    else if (cursor.hasSelection())
        md = mdclip::markdownOf(cursor);
    else
        md = mdtable::documentMarkdown(m_editor->document());
    auto *mime = new QMimeData;
    mime->setText(md);
    setClipboardMime(mime, QT_TRANSLATE_NOOP("MainWindow", "Copiado como Markdown al portapapeles."));
}

bool ExportController::exportPdf()
{
    m_split->commitSourceToDocument();
    const QString path = promptSavePath(QCoreApplication::translate("MainWindow", "Exportar a PDF"), QCoreApplication::translate("MainWindow", "PDF (*.pdf)"),
                                        QStringLiteral("pdf"));
    if (path.isEmpty())
        return false;
    std::unique_ptr<QTextDocument> flat(
        exportClone());
    if (!writePdf(flat.get(), path))
        return false;
    reportMissingCjkFont(flat.get());  // el PDF ya está escrito: esto solo informa
    return true;
}

bool ExportController::exportHtml()
{
    return runExport({
        QT_TRANSLATE_NOOP("MainWindow", "Exportar a HTML"),
        QT_TRANSLATE_NOOP("MainWindow", "HTML (*.html *.htm)"),
        QStringLiteral("html"),
        QT_TRANSLATE_NOOP("MainWindow", "No se pudo exportar a HTML «%1»."),
        QT_TRANSLATE_NOOP("MainWindow", "Exportado a HTML: %1"),
        // Idioma: va en `<html lang>`, como en los demás formatos. baseUrl: hace
        // falta para resolver las imágenes de ruta relativa y embeberlas.
        /*needsLanguage=*/true, /*useFlatClone=*/true, /*needsBaseUrl=*/true,
        [](const QTextDocument *doc, const QString &path, const mdexport::Language &lang,
           const QString &title, QString *error) {
            return writeUtf8File(path, mdexport::toHtmlDocument(doc, lang, title), error);
        },
    });
}

bool ExportController::exportOdf()
{
    return runExport({
        QT_TRANSLATE_NOOP("MainWindow", "Exportar a ODF"),
        QT_TRANSLATE_NOOP("MainWindow", "Documento ODF (*.odt)"),
        QStringLiteral("odt"),
        QT_TRANSLATE_NOOP("MainWindow", "No se pudo exportar a ODF «%1»."),
        QT_TRANSLATE_NOOP("MainWindow", "Exportado a ODF: %1"),
        /*needsLanguage=*/true, /*useFlatClone=*/true, /*needsBaseUrl=*/false,
        &mdexport::writeOdf,
    });
}

bool ExportController::exportDocx()
{
    return runExport({
        QT_TRANSLATE_NOOP("MainWindow", "Exportar a DOCX"),
        QT_TRANSLATE_NOOP("MainWindow", "Documento Word (*.docx)"),
        QStringLiteral("docx"),
        QT_TRANSLATE_NOOP("MainWindow", "No se pudo exportar a DOCX «%1»."),
        QT_TRANSLATE_NOOP("MainWindow", "Exportado a DOCX: %1"),
        /*needsLanguage=*/true, /*useFlatClone=*/true, /*needsBaseUrl=*/true,
        &mdexport::writeDocx,
    });
}

bool ExportController::exportEpub()
{
    return runExport({
        QT_TRANSLATE_NOOP("MainWindow", "Exportar a EPUB"),
        QT_TRANSLATE_NOOP("MainWindow", "Libro EPUB (*.epub)"),
        QStringLiteral("epub"),
        QT_TRANSLATE_NOOP("MainWindow", "No se pudo exportar a EPUB «%1»."),
        QT_TRANSLATE_NOOP("MainWindow", "Exportado a EPUB: %1"),
        /*needsLanguage=*/true, /*useFlatClone=*/true, /*needsBaseUrl=*/true,
        &mdexport::writeEpub,
    });
}

bool ExportController::exportPlainText()
{
    return runExport({
        QT_TRANSLATE_NOOP("MainWindow", "Exportar a texto plano"),
        QT_TRANSLATE_NOOP("MainWindow", "Texto plano (*.txt)"),
        QStringLiteral("txt"),
        QT_TRANSLATE_NOOP("MainWindow", "No se pudo exportar a texto plano «%1»."),
        QT_TRANSLATE_NOOP("MainWindow", "Exportado a texto plano: %1"),
        // Clon plano: expande las fórmulas 2D a runs, así se recoge su texto.
        /*needsLanguage=*/false, /*useFlatClone=*/true, /*needsBaseUrl=*/false,
        [](const QTextDocument *doc, const QString &path, const mdexport::Language &,
           const QString &, QString *error) {
            return writeUtf8File(path, mdexport::toPlainText(doc), error);
        },
    });
}

bool ExportController::exportLatex()
{
    return runExport({
        QT_TRANSLATE_NOOP("MainWindow", "Exportar a LaTeX"),
        QT_TRANSLATE_NOOP("MainWindow", "Documento LaTeX (*.tex)"),
        QStringLiteral("tex"),
        QT_TRANSLATE_NOOP("MainWindow", "No se pudo exportar a LaTeX «%1»."),
        QT_TRANSLATE_NOOP("MainWindow", "Exportado a LaTeX: %1"),
        // LaTeX usa el documento ORIGINAL (no el clon plano): toLatex emite las
        // fórmulas verbatim desde sus propiedades de math.
        /*needsLanguage=*/true, /*useFlatClone=*/false, /*needsBaseUrl=*/false,
        [this](const QTextDocument *doc, const QString &path, const mdexport::Language &lang,
               const QString &title, QString *error) {
            mdexport::LatexIssues issues;
            if (!mdexport::writeLatex(doc, path, lang, title, error, &issues))
                return false;
            reportLatexIssues(issues);  // el archivo ya está escrito: esto solo informa
            return true;
        },
    });
}

void ExportController::reportMissingCjkFont(const QTextDocument *doc) const
{
    const mdexport::CjkScripts used = mdexport::cjkScriptsIn(doc);
    if (!used.any())
        return;

    // Se pregunta por cada escritura que el documento use, no por «CJK» en bloque:
    // tener instalada una fuente china no salva al hangul de un documento coreano.
    // Basta con que a UNA le falte fuente para que se pierda ese texto.
    const auto noFontFor = [](QFontDatabase::WritingSystem ws) {
        return QFontDatabase::families(ws).isEmpty();
    };
    const bool missing =
        (used.han && noFontFor(QFontDatabase::SimplifiedChinese)
         && noFontFor(QFontDatabase::TraditionalChinese) && noFontFor(QFontDatabase::Japanese))
        || (used.kana && noFontFor(QFontDatabase::Japanese))
        || (used.hangul && noFontFor(QFontDatabase::Korean));
    if (!missing)
        return;

    // Qt recurre por su cuenta a cualquier otra fuente instalada que tenga los
    // glifos, así que llegar aquí significa que no hay ninguna en todo el sistema: no
    // es cosa de la fuente elegida en el editor y cambiarla no arregla nada.
    QMessageBox::warning(
        m_parent, QCoreApplication::translate("MainWindow", "Fuente no disponible"),
        QCoreApplication::translate(
            "MainWindow",
            "El documento tiene texto en chino, japonés o coreano y en este sistema no "
            "hay ninguna fuente instalada que sepa dibujarlo: ese texto NO aparecerá en "
            "el resultado (ni siquiera como recuadros vacíos). El resto del documento "
            "sale correctamente.\n\n"
            "Instala una fuente con esas escrituras —por ejemplo «Noto Sans CJK»— y "
            "vuelve a exportar."));
}

void ExportController::reportLatexIssues(const mdexport::LatexIssues &issues) const
{
    QStringList notes;
    if (issues.needsUnicodeEngine) {
        // Es la única incidencia que cambia lo que el usuario tiene que HACER: el
        // .tex lleva ya la configuración, pero pdflatex no le servirá.
        notes << QCoreApplication::translate(
            "MainWindow",
            "El documento tiene letras que «pdflatex» no puede componer (chino, cirílico, "
            "griego…). El archivo ya incluye la configuración necesaria, pero hay que "
            "compilarlo con «xelatex» o «lualatex».");
    }
    if (issues.droppedSymbols > 0) {
        notes << QCoreApplication::translate(
            "MainWindow",
            "Se ha omitido %n carácter sin equivalente en LaTeX (símbolos o emoji).",
            nullptr, issues.droppedSymbols);
    }
    if (issues.missingImages > 0) {
        notes << QCoreApplication::translate(
            "MainWindow",
            "No se ha podido incluir %n imagen; en su lugar va su descripción.",
            nullptr, issues.missingImages);
    }
    if (notes.isEmpty())
        return;
    QMessageBox::information(m_parent,
                             QCoreApplication::translate("MainWindow", "Exportar a LaTeX"),
                             notes.join(QStringLiteral("\n\n")));
}
