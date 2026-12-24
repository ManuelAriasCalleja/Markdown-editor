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
#include <QSaveFile>
#include <QFileInfo>
#include <QInputDialog>
#include <QLocale>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QGuiApplication>
#include <QPrinter>
#include <QScreen>
#include <QStringConverter>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTextStream>

#include "appsettings.h"
#include "documentio.h"
#include "exporters.h"
#include "fileerrors.h"
#include "htmlpage.h"
#include "focuseditor.h"
#include "richpaste.h"
#include "splitviewcontroller.h"
#include "tableedit.h"

// Los textos visibles conservan el contexto de traducción "MainWindow": se usan
// con QCoreApplication::translate("MainWindow", ...) en vez de tr() (cuyo contexto
// sería "ExportController") para no re-hogar en los 8 .ts las cadenas ya
// traducidas al moverlas desde MainWindow. lupdate las atribuye a "MainWindow" al
// ver el literal. Ver la nota de i18n en CLAUDE.md.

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
    return info.absolutePath() + QLatin1Char('/') + info.completeBaseName()
           + QLatin1Char('.') + ext;
}

QString ExportController::promptSavePath(const QString &title, const QString &filter,
                                         const QString &ext)
{
    QString path = QFileDialog::getSaveFileName(
        m_parent, title, suggestedExportPath(ext), filter);
    if (path.isEmpty())
        return QString();
    if (QFileInfo(path).suffix().isEmpty())
        path += QLatin1Char('.') + ext;
    return path;
}

bool ExportController::writeUtf8File(const QString &path, const QString &contents,
                                    QString *error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << contents;
    out.flush();
    // Comprueba el volcado antes de anunciar «Exportado»: un fallo de disco no
    // debe reportarse como éxito con un archivo truncado.
    if (out.status() != QTextStream::Ok || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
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

bool ExportController::checkWritable(const QString &path) const
{
    // QPrinter no avisa si no puede crear el PDF: pinta sobre nada y el programa
    // anunciaba «Exportado a PDF» sin que existiera archivo alguno. Se prueba antes a
    // abrirlo (en modo añadir, para no truncar uno que ya estuviera ahí).
    const bool existed = QFileInfo::exists(path);
    QFile probe(path);
    if (!probe.open(QIODevice::WriteOnly | QIODevice::Append)) {
        mdfileerr::showError(m_parent,
                             QCoreApplication::translate("MainWindow", "No se pudo exportar"),
                             QCoreApplication::translate("MainWindow",
                                 "No se pudo exportar a PDF «%1».")
                                 .arg(QDir::toNativeSeparators(path)),
                             path, probe.errorString(), mdfileerr::Op::Write);
        return false;
    }
    probe.close();
    if (!existed)
        QFile::remove(path);
    return true;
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
    // Una imagen más ancha que la página (un gantt apaisado) salía TRUNCADA: la
    // maqueta recorta en el borde en vez de escalar. Se encogen al ancho imprimible
    // antes de maquetar, en las dos ramas (afecta a PDF, impresión, selección y
    // vista previa, que pasan todas por aquí). El factor: la maqueta pinta una
    // imagen sin tamaño explícito a razón de dpi-del-dispositivo / dpi lógico de
    // la pantalla (el «96» de qt_defaultDpi, salvo escritorios con fuentes a otra
    // densidad, de ahí leerlo de la pantalla real).
    const QScreen *screen = QGuiApplication::primaryScreen();
    const qreal screenDpi = screen ? screen->logicalDotsPerInchX() : 96.0;
    const qreal dpiScale = printer->logicalDpiX() / qMax<qreal>(1.0, screenDpi);
    mdexport::clampImagesToWidth(doc, printer->pageRect(QPrinter::DevicePixel).width(),
                                 dpiScale);
    // Y se fijan los recursos resueltos: doc->print() clona por dentro y el clon
    // pierde baseUrl y caché — sin esto, las imágenes relativas desaparecían de la
    // rama sin números de página.
    mdexport::bakeImageResources(doc);

    if (AppSettings::printPageNumbers())
        mdexport::paintPaginated(printer, doc, /*footerPageNumbers=*/true);
    else
        doc->print(printer);  // conducta original: paginación de Qt, sin pie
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

namespace {
// Documento listo para exportar/imprimir con SOLO la selección del editor, o
// nullptr si no hay selección. Pasa por cloneForExport (limpia las propiedades
// de math, conserva el formato visible).
std::unique_ptr<QTextDocument> selectionExportDocument(QTextEdit *editor, bool literal)
{
    const QTextCursor cursor = editor->textCursor();
    if (!cursor.hasSelection())
        return nullptr;
    QTextDocument selection;
    // Hereda la baseUrl del documento para que las imágenes de ruta relativa de la
    // selección se resuelvan también al exportar/imprimir solo la selección.
    selection.setBaseUrl(editor->document()->baseUrl());
    if (literal)  // la letra de ancho fijo no va en el fragmento, sino en el documento
        selection.setDefaultFont(editor->document()->defaultFont());
    QTextCursor into(&selection);
    into.insertFragment(cursor.selection());
    return std::unique_ptr<QTextDocument>(mdexport::cloneForExport(&selection));
}
}  // namespace

bool ExportController::printSelection()
{
    m_split->commitSourceToDocument();
    std::unique_ptr<QTextDocument> doc =
        selectionExportDocument(m_split->primaryEditor(), m_split->isLiteral());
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
    std::unique_ptr<QTextDocument> doc =
        selectionExportDocument(m_split->primaryEditor(), m_split->isLiteral());
    if (!doc) {
        emit statusMessage(QCoreApplication::translate("MainWindow", "No hay texto seleccionado."), 4000);
        return false;
    }
    const QString path = promptSavePath(
        QCoreApplication::translate("MainWindow", "Exportar selección a PDF"),
        QCoreApplication::translate("MainWindow", "PDF (*.pdf)"), QStringLiteral("pdf"));
    if (path.isEmpty() || !checkWritable(path))
        return false;
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    applyPdfMetadata(&printer);
    renderToPrinter(doc.get(), &printer);
    emit statusMessage(QCoreApplication::translate("MainWindow", "Exportado a PDF: %1").arg(path), 4000);
    return true;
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
    std::unique_ptr<QTextDocument> flat(
        exportClone());
    auto *mime = new QMimeData;
    // Con las imágenes embebidas: el destino del pegado (correo, procesador de
    // textos) no tiene forma de resolver una ruta relativa como `imagen.png`, así
    // que sin esto se pegaba el texto y las imágenes se perdían por el camino.
    mime->setHtml(mdexport::toHtmlDocument(flat.get(), mdexport::Language{}, QString()));
    mime->setText(flat->toPlainText());  // reserva para destinos sin formato
    setClipboardMime(mime, QT_TRANSLATE_NOOP("MainWindow", "Copiado como HTML al portapapeles."));
}

void ExportController::copyMarkdownToClipboard()
{
    m_split->commitSourceToDocument();  // en modo fuente, copia lo último
    const QTextCursor cursor = m_editor->textCursor();
    // Con selección, solo el fragmento; sin ella, el documento entero por la ruta
    // canónica directa (la probada para guardar). El Markdown va como texto plano:
    // es lo que se pega en otro editor de Markdown o en un campo de código.
    const QString md = cursor.hasSelection()
        ? mdrichpaste::fragmentToMarkdown(cursor.selection())
        : mdtable::documentMarkdown(m_editor->document());
    auto *mime = new QMimeData;
    mime->setText(md);
    setClipboardMime(mime, QT_TRANSLATE_NOOP("MainWindow", "Copiado como Markdown al portapapeles."));
}

bool ExportController::exportPdf()
{
    m_split->commitSourceToDocument();
    const QString path = promptSavePath(QCoreApplication::translate("MainWindow", "Exportar a PDF"), QCoreApplication::translate("MainWindow", "PDF (*.pdf)"),
                                        QStringLiteral("pdf"));
    if (path.isEmpty() || !checkWritable(path))
        return false;

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    applyPdfMetadata(&printer);
    std::unique_ptr<QTextDocument> flat(
        exportClone());
    renderToPrinter(flat.get(), &printer);

    emit statusMessage(QCoreApplication::translate("MainWindow", "Exportado a PDF: %1").arg(path), 4000);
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
        // Clon plano: expande las fórmulas 2D a runs, así toPlainText() recoge su texto.
        /*needsLanguage=*/false, /*useFlatClone=*/true, /*needsBaseUrl=*/false,
        [](const QTextDocument *doc, const QString &path, const mdexport::Language &,
           const QString &, QString *error) {
            return writeUtf8File(path, doc->toPlainText(), error);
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
            // Se pasa `path` para que las imágenes que pdflatex no soporta (SVG…) se
            // rasterizen a un PNG junto al .tex.
            mdexport::LatexIssues issues;
            const QString tex = mdexport::toLatex(doc, lang, title, path, &issues);
            if (!writeUtf8File(path, tex, error))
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
            "El documento contiene texto en chino, japonés o coreano. El archivo ya "
            "incluye la configuración necesaria, pero hay que compilarlo con «xelatex» "
            "o «lualatex»: «pdflatex» no puede componer esas escrituras.");
    }
    if (issues.droppedSymbols > 0) {
        notes << QCoreApplication::translate(
            "MainWindow",
            "Se ha omitido %n carácter sin equivalente en LaTeX (símbolos o emoji).",
            nullptr, issues.droppedSymbols);
    }
    if (notes.isEmpty())
        return;
    QMessageBox::information(m_parent,
                             QCoreApplication::translate("MainWindow", "Exportar a LaTeX"),
                             notes.join(QStringLiteral("\n\n")));
}
