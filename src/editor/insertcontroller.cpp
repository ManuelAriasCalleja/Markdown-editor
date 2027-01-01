/// \file
/// \brief Implementación de InsertController: inserción de enlaces, imágenes, tablas, notas al pie y símbolos.

#include "insertcontroller.h"

#include <QApplication>
#include <QBuffer>
#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QLocale>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QSpinBox>
#include <QTextBlock>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTextList>
#include <QTextTable>
#include <QVBoxLayout>

#include <functional>

#include "admonitions.h"
#include "codeblock.h"
#include "diskfile.h"
#include "docclipboard.h"
#include "documentio.h"
#include "fileerrors.h"
#include "footnotes.h"
#include "linktargets.h"
#include "listprefix.h"
#include "markdownrender.h"
#include "mathblocks.h"
#include "outline.h"
#include "quotes.h"
#include "rawhtml.h"
#include "symbolpicker.h"
#include "urldetect.h"

// Los textos visibles de las acciones conservan el contexto de traducción
// "MainWindow" (QCoreApplication::translate) para no re-hogar las cadenas ya
// traducidas en los .ts al moverlas desde MainWindow. La excepción es
// twoFieldDialog, que ya usaba QObject::tr (contexto "QObject"): se conserva tal
// cual. Ver la nota de i18n en CLAUDE.md.

namespace {

// Diálogo de dos campos de texto. Con `browseV2`, el segundo campo lleva un
// botón "..." para elegir un archivo. Devuelve true si el usuario acepta.
bool twoFieldDialog(QWidget *parent, const QString &title,
                    const QString &label1, QString &value1,
                    const QString &label2, QString &value2,
                    bool browseV2 = false)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    auto *form = new QFormLayout(&dialog);

    auto *edit1 = new QLineEdit(value1, &dialog);
    const QString shown1 = edit1->text();  // puede no ser idéntico
    form->addRow(label1, edit1);

    auto *edit2 = new QLineEdit(value2, &dialog);
    if (browseV2) {
        auto *row = new QWidget(&dialog);
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 0, 0, 0);
        h->addWidget(edit2);
        // Al envolver el campo en un contenedor, addRow asocia la etiqueta al
        // contenedor, no al QLineEdit; le damos nombre accesible para que el lector
        // siga leyendo la etiqueta al enfocar el campo (reusa la cadena, sin nueva).
        edit2->setAccessibleName(label2);
        auto *browse = new QPushButton(QObject::tr("..."), row);
        QObject::connect(browse, &QPushButton::clicked, [parent, edit2] {
            const QString f = QFileDialog::getOpenFileName(
                parent, QObject::tr("Elegir imagen"), QString(),
                QObject::tr("Imágenes (*.png *.jpg *.jpeg *.gif *.bmp *.svg);;Todos (*)"));
            if (!f.isEmpty())
                edit2->setText(f);
        });
        h->addWidget(browse);
        form->addRow(label2, row);
    } else {
        form->addRow(label2, edit2);
    }

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return false;
    if (edit1->text() != shown1)
        value1 = edit1->text();
    value2 = edit2->text();
    return true;
}

// Lo que se guarda tal cual: un enlace, una imagen o una fórmula serían ahí su texto.
bool isVerbatim(const QTextBlock &block)
{
    return mdcodeblock::isCode(block.blockFormat()) || mdhtml::isBlock(block);
}

// Cambia el texto de la selección por `text`, sin tocar lo que coincide por delante y por detrás: ahí
// puede haber fórmulas, imágenes y negritas. Lo nuevo queda seleccionado.
void replaceText(QTextCursor &cursor, const QString &text, const QString &url)
{
    const QString before = cursor.selectedText();
    const int start = cursor.selectionStart();
    const int end = cursor.selectionEnd();
    const int most = int(qMin(before.size(), text.size()));
    int head = 0;
    while (head < most && before.at(head) == text.at(head))
        ++head;
    int tail = 0;
    while (tail < most - head
           && before.at(before.size() - 1 - tail) == text.at(text.size() - 1 - tail))
        ++tail;
    QTextCursor changed = cursor;
    if (before != text) {
        changed.setPosition(start + head);
        changed.setPosition(end - tail, QTextCursor::KeepAnchor);
        // Una fórmula no se cambia a medias.
        if (changed.hasSelection()) {
            changed = mdmath::wholeFormulas(changed);
            head = changed.selectionStart() - start;
            tail = end - changed.selectionEnd();
        }
        // Lo que se corrige en un texto sigue como él. Uno que es todo nuevo va sin formato: el del de
        // al lado sería de otra cosa (un código, un subíndice), y solo conserva el título del enlace.
        QTextCharFormat format;
        if (end > start) {
            QTextCursor probe = changed;
            probe.setPosition(head > 0 ? changed.selectionStart() : start + 1);
            format = head > 0 || tail > 0 ? mdmath::plainFormat(probe.charFormat())
                                          : mdlink::linkOnly(probe.charFormat());
        }
        // La letra de un título y de una cabecera la pone el sitio.
        const int level = changed.blockFormat().headingLevel();
        const QTextTable *table = changed.currentTable();
        if (level > 0)
            format.setProperty(QTextFormat::FontSizeAdjustment, 4 - level);
        if (level > 0 || (table && table->cellAt(changed).row() == 0))
            format.setFontWeight(QFont::Bold);
        // Ya con el enlace: si se le pone después, al rehacer Qt suma los dos cambios y manda el cursor
        // más allá de lo escrito.
        changed.insertText(text.mid(head, text.size() - head - tail), mdlink::linkedTo(format, url));
    }
    cursor.setPosition(start);
    cursor.setPosition(start + int(text.size()), QTextCursor::KeepAnchor);
}

int quotesOf(const QTextBlock &block)
{
    return block.blockFormat().intProperty(QTextFormat::BlockQuoteLevel);
}

bool inList(const QTextBlock &block)
{
    return block.isValid() && (block.textList() || block.blockFormat().indent() > 0);
}

// La lista de fuera de todas en la que está `block`.
QTextList *outerList(const QTextBlock &block)
{
    for (QTextBlock b = block; inList(b); b = b.previous())
        if (b.textList() && b.textList()->format().indent() == 1)
            return b.textList();
    return nullptr;
}

// El primer y el último bloque de lo que contiene a `block`: la lista entera, la cita entera o el bloque
// de código. Si no está en nada, él mismo.
QPair<QTextBlock, QTextBlock> containerOf(const QTextBlock &block)
{
    std::function<bool(const QTextBlock &, const QTextBlock &)> together;  // dos seguidos
    const QTextList *list = outerList(block);
    if (inList(block) && (quotesOf(block) == 0 || (list && quotesOf(list->item(0)) == 0))) {
        together = [list](const QTextBlock &a, const QTextBlock &b) {
            return inList(a) && inList(b) && outerList(a) == list && outerList(b) == list;
        };
    } else if (quotesOf(block) > 0) {
        together = [](const QTextBlock &a, const QTextBlock &b) {
            return quotesOf(a) > 0 && quotesOf(b) > 0
                   && mdquote::splitLevel(a.blockFormat(), b.blockFormat()) != 0;
        };
    } else {
        const QTextDocument *doc = block.document();
        const mdcodeblock::Group code = mdcodeblock::groupAt(doc, block.blockNumber());
        if (!code.valid)
            return {block, block};
        return {doc->findBlockByNumber(code.firstBlock), doc->findBlockByNumber(code.lastBlock)};
    }
    QTextBlock first = block;
    while (first.previous().isValid() && together(first.previous(), first))
        first = first.previous();
    QTextBlock last = block;
    while (last.next().isValid() && together(last, last.next()))
        last = last.next();
    return {first, last};
}

// Un párrafo vacío y sin formato para lo que no puede ir dentro de otro: delante del bloque del cursor
// si está al principio, y si no, detrás. Una lista, una cita o un código no se parten: va fuera. Lo que
// había se queda como estaba.
void openOwnBlock(QTextCursor &cursor)
{
    cursor.setPosition(cursor.selectionStart());
    const QTextBlock block = cursor.block();
    const auto [first, last] = containerOf(block);
    if (block.length() == 1 && block == last && !isVerbatim(block)) {
        cursor.setBlockFormat(QTextBlockFormat());
        cursor.setBlockCharFormat(QTextCharFormat());
    } else if (cursor.atBlockStart() && block == first) {
        cursor.insertBlock(cursor.blockFormat(), cursor.blockCharFormat());
        cursor.movePosition(QTextCursor::PreviousBlock);
        cursor.setBlockFormat(QTextBlockFormat());
        cursor.setBlockCharFormat(QTextCharFormat());
    } else {
        cursor.setPosition(last.position() + last.length() - 1);
        cursor.insertBlock(QTextBlockFormat(), QTextCharFormat());
    }
}

// La lista que va de `from` a `to`, con una viñeta distinta de las de las listas que tenga pegadas y una
// línea en blanco por medio: con la misma, al reabrir el documento serían una sola.
void separateList(const QTextBlock &from, const QTextBlock &to)
{
    QTextList *list = outerList(to);
    if (!list)
        return;
    QList<QTextListFormat::Style> free{QTextListFormat::ListDisc, QTextListFormat::ListCircle,
                                       QTextListFormat::ListSquare};
    for (const QTextBlock &neighbour : {from.previous(), to.next()})
        if (const QTextList *other = outerList(neighbour); other && quotesOf(neighbour) == 0)
            free.removeAll(other->format().style());
    QTextBlockFormat loose;
    loose.setProperty(mdlistprefix::LooseProperty, true);
    if (outerList(from.previous()))
        QTextCursor(from).mergeBlockFormat(loose);
    if (to.next().textList())
        QTextCursor(to.next()).mergeBlockFormat(loose);
    QTextListFormat format = list->format();
    if (free.contains(format.style()))
        return;
    format.setStyle(free.constFirst());
    list->setFormat(format);
}

}  // namespace

InsertController::InsertController(QTextEdit *editor, DocumentIo *documentIo, QWidget *parent)
    : QObject(parent)
    , m_editor(editor)
    , m_documentIo(documentIo)
    , m_parent(parent)
{
    connect(m_editor, &QTextEdit::cursorPositionChanged, this, &InsertController::leaveLinkFormat);
    // Borrar hacia delante no mueve el cursor, pero puede dejarlo pegado a un enlace.
    connect(m_editor, &QTextEdit::currentCharFormatChanged, this, &InsertController::leaveLinkFormat);
}

void InsertController::leaveLinkFormat()
{
    // Lo que se escribe detrás de un enlace, o delante si abre el párrafo, no es parte de él.
    const QTextCursor cursor = m_editor->textCursor();
    const QTextCharFormat format = m_editor->currentCharFormat();
    if (cursor.hasSelection() || !format.isAnchor())
        return;
    const QTextCursor link = mdlink::wholeLink(cursor);
    if (cursor.position() <= link.selectionStart() || cursor.position() >= link.selectionEnd())
        m_editor->setCurrentCharFormat(mdlink::withoutLink(format));
}

void InsertController::insertLink()
{
    // Sin selección, el enlace en el que esté el cursor.
    const auto target = [this] { return mdlink::wholeLink(mdmath::wholeFormulas(m_editor->textCursor())); };
    QTextCursor cursor = target();
    if (isVerbatim(cursor.block())) {  // se guardaría solo el texto; la acción está desactivada
        emit formatActionsShouldRefresh();
        return;
    }
    const QString before = cursor.selectedText();
    QString text = before;
    QString url = mdlink::firstTarget(cursor);

    if (!twoFieldDialog(m_parent, QCoreApplication::translate("MainWindow", "Enlace"),
                        QCoreApplication::translate("MainWindow", "Texto:"), text,
                        QCoreApplication::translate("MainWindow", "URL:"), url)
        || (text.isEmpty() && url.isEmpty())) {
        emit formatActionsShouldRefresh();  // el clic ya ha marcado el botón
        return;
    }

    emit aboutToInsert();
    cursor = target();
    cursor.beginEditBlock();
    if (!cursor.hasComplexSelection())  // en unas celdas sueltas, solo el enlace
        replaceText(cursor, text.isEmpty() ? url : text, url);
    // Sin URL se quita el enlace que hubiera: uno sin destino, [texto](), no lleva a ninguna parte.
    mdlink::setLink(cursor, url);
    cursor.endEditBlock();
    cursor.setPosition(cursor.selectionEnd());
    m_editor->setTextCursor(cursor);
    leaveLinkFormat();
    m_editor->setFocus();
    emit formatActionsShouldRefresh();
}

void InsertController::insertImage()
{
    QString alt = QCoreApplication::translate("MainWindow", "imagen");
    QString path;
    if (!twoFieldDialog(m_parent, QCoreApplication::translate("MainWindow", "Insertar imagen"),
                        QCoreApplication::translate("MainWindow", "Texto alternativo:"), alt,
                        QCoreApplication::translate("MainWindow", "Ruta o URL:"), path,
                        /*browseV2=*/true))
        return;
    if (path.isEmpty())
        return;

    // Si el documento está guardado y la imagen es local, usar ruta relativa
    // para que el Markdown sea portable.
    const QString currentFile = m_documentIo->currentFile();
    // Solo una ruta: a una dirección (`data:…`) le cambiaría las barras.
    if (!currentFile.isEmpty() && QFileInfo(path).isAbsolute()) {
        const QDir docDir(QFileInfo(currentFile).absolutePath());
        const QString rel = docDir.relativeFilePath(path);
        if (!rel.startsWith(QLatin1String("..")))
            path = rel;
    }

    // Un archivo que existe con ese nombre, letra a letra, no es una dirección ya codificada.
    const QDir base = currentFile.isEmpty() ? QDir() : QFileInfo(currentFile).absoluteDir();
    if (!path.contains(QLatin1String("://")) && QFileInfo::exists(base.absoluteFilePath(path))) {
        // El alternativo que se ponga solo se lee: va con el nombre tal cual.
        if (alt.isEmpty())
            alt = mdrender::imageAltFallback(path);
        path = mdrender::encodedPath(path);
    }

    placeImage(path, alt);
}

void InsertController::placeImage(const QString &path, const QString &alt)
{
    emit aboutToInsert();
    QTextCursor cursor = m_editor->textCursor();
    // Sin texto alternativo, el lector de Markdown de Qt la descartaría al reabrir el documento.
    const QString text = alt.isEmpty() ? mdrender::imageAltFallback(path) : alt;
    if (mdhtml::isBlock(cursor.block())) {
        cursor.insertText(QStringLiteral("<img src=\"%1\" alt=\"%2\">")
                              .arg(path.toHtmlEscaped(), text.toHtmlEscaped()));
    } else if (mdcodeblock::isCode(cursor.blockFormat())) {
        cursor.insertText(mdrender::imageMarkdown(path, text));
    } else {
        // Directamente, y no leyendo su Markdown: Qt inserta una imagen por cada trozo del texto
        // alternativo, y con un `*` o un corchete son varios.
        QTextImageFormat image;
        image.setName(path);
        image.setProperty(QTextFormat::ImageAltText, text);
        image.setProperty(mdlink::LiteralAltProperty, true);
        cursor.insertImage(image);
    }
    m_editor->setFocus();
}

void InsertController::pasteImageFromClipboard()
{
    const QMimeData *mime = QApplication::clipboard()->mimeData();
    if (!mime || !handlePastedImage(mime))
        QMessageBox::information(
            m_parent, QCoreApplication::translate("MainWindow", "Pegar imagen"),
            QCoreApplication::translate("MainWindow",
                "El portapapeles no contiene ninguna imagen."));
}

bool InsertController::handlePastedImage(const QMimeData *source, QTextEdit *sourceEditor)
{
    if (!source || !source->hasImage())
        return false;
    const QImage image = qvariant_cast<QImage>(source->imageData());
    if (image.isNull())
        return false;

    // Texto alternativo de la imagen (puede dejarse vacío). Si se cancela, no se
    // inserta nada pero el evento se considera gestionado (no incrustar la imagen).
    bool ok = false;
    QString alt = QInputDialog::getText(
        m_parent, QCoreApplication::translate("MainWindow", "Pegar imagen"),
        QCoreApplication::translate("MainWindow", "Texto alternativo:"),
        QLineEdit::Normal, QCoreApplication::translate("MainWindow", "imagen pegada"), &ok);
    if (!ok)
        return true;

    // Nombre con marca de tiempo para evitar colisiones; si aun así existe (mismo
    // segundo), se añade un sufijo incremental.
    const QString stamp =
        QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    const auto fileNameFor = [&stamp](int n) {
        return n == 0 ? QStringLiteral("imagen-%1.png").arg(stamp)
                      : QStringLiteral("imagen-%1-%2.png").arg(stamp).arg(n);
    };

    QString savePath;  // ruta absoluta donde se escribe el PNG
    QString mdPath;    // lo que va dentro de ![](...)

    const QString currentFile = m_documentIo->currentFile();
    if (!currentFile.isEmpty()) {
        // Documento guardado: junto al .md, con ruta relativa para que sea
        // portable (igual criterio que insertImage()).
        const QDir dir(QFileInfo(currentFile).absolutePath());
        int n = 0;
        do {
            savePath = dir.filePath(fileNameFor(n++));
        } while (QFileInfo::exists(savePath));
        mdPath = dir.relativeFilePath(savePath);
    } else {
        // Documento sin guardar: no hay carpeta de referencia; se pide dónde
        // guardarla y se inserta la ruta elegida.
        savePath = QFileDialog::getSaveFileName(
            m_parent, QCoreApplication::translate("MainWindow", "Guardar imagen pegada"),
            QDir::home().filePath(fileNameFor(0)),
            QCoreApplication::translate("MainWindow", "Imagen PNG (*.png)"));
        if (savePath.isEmpty())
            return true;  // cancelado: gestionado (no incrustar la imagen)
        mdPath = mdrender::encodedPath(savePath);
        if (alt.isEmpty())
            alt = mdrender::imageAltFallback(savePath);
    }

    // A memoria y de ahí al disco: QImage::save no se entera de que el disco esté lleno.
    QByteArray bytes;
    QBuffer buffer(&bytes);
    QString error;
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")
        || !mdfile::write(savePath, bytes, &error)) {
        // La imagen no se inserta: con un enlace a un archivo que no existe, el
        // documento la perdería al reabrirlo sin que nadie lo notara.
        mdfileerr::showError(
            m_parent, QCoreApplication::translate("MainWindow", "Pegar imagen"),
            QCoreApplication::translate("MainWindow",
                "No se pudo guardar la imagen pegada en «%1», así que no se ha "
                "insertado.").arg(QDir::toNativeSeparators(savePath)),
            savePath, error, mdfileerr::Op::Write);
        return true;
    }

    if (sourceEditor) {
        sourceEditor->insertPlainText(mdrender::imageMarkdown(mdPath, alt));
        return true;
    }
    placeImage(mdPath, alt);
    return true;
}

bool InsertController::refusesTable()
{
    // Las tablas no se anidan: insertar una dentro de la celda de otra crea una
    // QTextTable anidada que corrompe la serialización Markdown de AMBAS. Si el
    // cursor está dentro de una tabla, se avisa y no se inserta.
    if (!m_editor->textCursor().currentTable())
        return false;
    QMessageBox::information(
        m_parent, QCoreApplication::translate("MainWindow", "Insertar tabla"),
        QCoreApplication::translate("MainWindow",
            "No se puede insertar una tabla dentro de otra. Coloca el cursor "
            "fuera de la tabla."));
    return true;
}

bool InsertController::refusesBlock(const QString &title)
{
    if (!m_editor->textCursor().currentTable())
        return false;
    QMessageBox::information(
        m_parent, title,
        QCoreApplication::translate("MainWindow",
            "En la celda de una tabla solo cabe texto. Coloca el cursor fuera de la tabla."));
    return true;
}

void InsertController::insertTable()
{
    if (refusesTable())
        return;

    // Un solo diálogo con columnas y filas a la vez (más legible que dos seguidos).
    QDialog dlg(m_parent);
    dlg.setWindowTitle(QCoreApplication::translate("MainWindow", "Insertar tabla"));
    auto *colsSpin = new QSpinBox(&dlg);
    colsSpin->setRange(1, 20);
    colsSpin->setValue(2);
    auto *rowsSpin = new QSpinBox(&dlg);
    rowsSpin->setRange(1, 100);
    rowsSpin->setValue(2);
    auto *form = new QFormLayout;
    form->addRow(QCoreApplication::translate("MainWindow", "Columnas:"), colsSpin);
    form->addRow(QCoreApplication::translate("MainWindow", "Filas de datos:"), rowsSpin);
    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    auto *layout = new QVBoxLayout(&dlg);
    layout->addLayout(form);
    layout->addWidget(buttons);
    if (dlg.exec() != QDialog::Accepted)
        return;
    const int cols = colsSpin->value();
    const int rows = rowsSpin->value();

    QString header = QStringLiteral("|");
    QString separator = QStringLiteral("|");
    for (int c = 0; c < cols; ++c) {
        header += QStringLiteral("   |");
        separator += QStringLiteral("---|");
    }
    QString row = QStringLiteral("|");
    for (int c = 0; c < cols; ++c)
        row += QStringLiteral("   |");

    QString md = header + QLatin1Char('\n') + separator + QLatin1Char('\n');
    for (int r = 0; r < rows; ++r)
        md += row + QLatin1Char('\n');

    emit aboutToInsert();
    QTextCursor cursor = m_editor->textCursor();
    mdclip::insert(cursor, mdclip::fromMarkdown(md));
    m_editor->setTextCursor(cursor);
    m_editor->setFocus();
}

void InsertController::insertTableOfContents()
{
    if (refusesBlock(QCoreApplication::translate("MainWindow", "Insertar índice")))
        return;
    const QList<OutlineHeading> headings = mdoutline::headingsOf(m_editor->document());
    if (headings.isEmpty()) {
        QMessageBox::information(
            m_parent, QCoreApplication::translate("MainWindow", "Insertar índice"),
            QCoreApplication::translate("MainWindow",
                "El documento no tiene encabezados."));
        return;
    }

    emit aboutToInsert();
    QTextCursor cursor = m_editor->textCursor();
    cursor.beginEditBlock();
    openOwnBlock(cursor);
    const int start = cursor.position();
    cursor.insertFragment(mdoutline::tableOfContents(headings));
    // Un elemento de lista no ocupa el párrafo vacío en el que se inserta: queda delante, y sobra.
    QTextCursor empty(m_editor->document());
    empty.setPosition(start);
    if (empty.block().length() == 1 && empty.block().next().isValid())
        empty.deleteChar();
    separateList(empty.block(), cursor.block());
    cursor.endEditBlock();
    m_editor->setFocus();
}

void InsertController::insertFootnote()
{
    QTextDocument *doc = m_editor->document();
    // El id se calcula sobre el texto plano: las referencias `[^id]` siguen ahí
    // literalmente (el superíndice no cambia el texto), así que nextId las ve.
    const QString id = mdfootnote::nextId(doc->toPlainText());

    emit aboutToInsert();
    QTextCursor cursor = m_editor->textCursor();
    cursor.beginEditBlock();

    // 1) Referencia `[^id]` en el cursor, con estilo de superíndice. Con una
    //    selección activa, insertText reemplaza desde selectionStart, así que el
    //    inicio real de la referencia es ahí (no position(), que puede ser el fin
    //    de la selección: el formato caería sobre el texto siguiente).
    const int refStart = cursor.selectionStart();
    const QString ref = QStringLiteral("[^%1]").arg(id);
    mdclip::insertText(cursor, ref);
    QTextCursor refFmt(doc);
    refFmt.setPosition(refStart);
    refFmt.setPosition(refStart + ref.length(), QTextCursor::KeepAnchor);
    refFmt.mergeCharFormat(mdfootnote::refFormat(id));

    // 2) Definición `[^id]: ` en un bloque nuevo al final del documento, con
    //    formato limpio (ni superíndice ni el del bloque anterior).
    QTextCursor end(doc);
    end.movePosition(QTextCursor::End);
    end.insertBlock(QTextBlockFormat(), QTextCharFormat());
    end.insertText(QStringLiteral("[^%1]: ").arg(id));
    const int defPos = end.position();
    cursor.endEditBlock();

    // 3) Lleva el cursor a la definición para teclear la nota.
    QTextCursor place(doc);
    place.setPosition(defPos);
    m_editor->setTextCursor(place);
    m_editor->setFocus();
}

void InsertController::insertAdmonition(const QString &keyword)
{
    if (refusesBlock(QCoreApplication::translate("MainWindow", "Admonición")))
        return;
    // Formato de cita canónico (el mismo que produce Qt para "> x"), para que la
    // admonición serialice como cita y round-tripee.
    static const QTextBlockFormat quoteFmt = [] {
        QTextDocument tmp;
        tmp.setMarkdown(QStringLiteral("> x"));
        return tmp.firstBlock().blockFormat();
    }();

    QTextCursor cursor = m_editor->textCursor();
    cursor.beginEditBlock();
    // La admonición empieza en su propio bloque: si el actual tiene texto, abre uno.
    if (!cursor.block().text().isEmpty()) {
        cursor.movePosition(QTextCursor::EndOfBlock);
        cursor.insertBlock(QTextBlockFormat(), QTextCharFormat());
    }
    cursor.setBlockFormat(quoteFmt);
    cursor.setCharFormat(QTextCharFormat());
    cursor.insertText(QStringLiteral("[!%1]").arg(keyword));  // marcador literal
    cursor.insertBlock(quoteFmt, QTextCharFormat());          // línea de contenido (cita)
    const int contentPos = cursor.position();
    // Estiliza el callout dentro del mismo paso de deshacer, y deja el cursor en la línea de contenido.
    mdadmonition::renderAdmonitionsInDocument(m_editor->document());
    cursor.endEditBlock();
    QTextCursor place(m_editor->document());
    place.setPosition(contentPos);
    m_editor->setTextCursor(place);
    m_editor->setFocus();
}

bool InsertController::handlePastedUrl(const QMimeData *source)
{
    if (!source || !source->hasText())
        return false;
    QTextCursor cursor = mdmath::wholeFormulas(m_editor->textCursor());
    if (!cursor.hasSelection() || cursor.hasComplexSelection() || isVerbatim(cursor.block()))
        return false;
    // Selección multibloque: se deja el pegado normal.
    if (cursor.selectedText().contains(QChar::ParagraphSeparator))
        return false;
    const QString url = source->text().trimmed();
    if (!mdurl::looksLikeUrl(url))
        return false;
    mdlink::setLink(cursor, url);
    cursor.setPosition(cursor.selectionEnd());
    m_editor->setTextCursor(cursor);
    leaveLinkFormat();
    emit formatActionsShouldRefresh();
    return true;
}

void InsertController::insertText(const QString &text)
{
    emit aboutToInsert();
    QTextCursor cursor = m_editor->textCursor();
    mdclip::insertText(cursor, text);
    m_editor->setTextCursor(cursor);
    m_editor->setFocus();
}

void InsertController::insertDate()
{
    insertText(QLocale::system().toString(QDate::currentDate(), QLocale::LongFormat));
}

void InsertController::insertDateTime()
{
    const QLocale loc = QLocale::system();
    const QDateTime now = QDateTime::currentDateTime();
    insertText(loc.toString(now.date(), QLocale::LongFormat) + QStringLiteral(", ")
               + loc.toString(now.time(), QLocale::ShortFormat));
}

void InsertController::insertHorizontalRule()
{
    if (refusesBlock(QCoreApplication::translate("MainWindow", "Regla horizontal")))
        return;
    QTextCursor cursor = m_editor->textCursor();
    cursor.beginEditBlock();
    cursor.movePosition(QTextCursor::EndOfBlock);
    cursor.insertBlock();
    // La regla horizontal es un bloque con esta propiedad (lo que produce el
    // lector de Markdown de Qt y exporta como '- - -').
    QTextBlockFormat hr;
    hr.setProperty(QTextFormat::BlockTrailingHorizontalRulerWidth,
                   QTextLength(QTextLength::PercentageLength, 100));
    cursor.setBlockFormat(hr);
    // Bloque normal a continuación para seguir escribiendo.
    cursor.insertBlock(QTextBlockFormat(), QTextCharFormat());
    cursor.endEditBlock();
    m_editor->setFocus();
}
