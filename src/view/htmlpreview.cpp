/// \file
/// \brief Implementación de la vista previa de HTML y SVG.

#include "htmlpreview.h"

#include "htmlpage.h"
#include "localresource.h"
#include "svgimage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>

namespace {

class LocalBrowser : public QTextBrowser
{
public:
    using QTextBrowser::QTextBrowser;

    QVariant loadResource(int type, const QUrl &name) override
    {
        QVariant resource = mdresource::load(type, name, document()->baseUrl());
        // Vacío pero no nulo: con un nulo, QTextDocument lo intentaría cargar por su cuenta.
        if (!resource.isNull() && resource != QVariant(QByteArray("")))
            return resource;
        return type == QTextDocument::ImageResource ? QVariant(mdhtmlpage::blockedImage())
                                                    : QVariant(QByteArray(""));
    }
};

}  // namespace

// El dibujo, ajustado al panel sobre un damero que deja ver lo transparente.
class SvgPane : public QWidget
{
public:
    explicit SvgPane(QWidget *parent) : QWidget(parent)
    {
        // Al arrastrar el divisor se estira la imagen que hay y se redibuja al parar.
        m_redraw.setSingleShot(true);
        m_redraw.setInterval(150);
        QObject::connect(&m_redraw, &QTimer::timeout, this, [this] { draw(m_source, m_image.size()); });
    }

    bool show(const QString &svg)
    {
        if (!draw(svg, QSize()))
            return false;
        m_source = svg;
        return true;
    }

    void clear()
    {
        m_redraw.stop();
        m_source.clear();
        m_image = QImage();
        update();
    }

    bool isEmpty() const { return m_image.isNull(); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (m_image.isNull())
            return;
        QRect area(QPoint(), m_image.size().scaled(room(), Qt::KeepAspectRatio));
        area.moveCenter(rect().center());
        QPainter p(this);
        constexpr int kSquare = 8;
        p.fillRect(area, Qt::white);
        p.setClipRect(area);
        for (int y = 0; y < area.height(); y += kSquare)
            for (int x = (y / kSquare % 2) * kSquare; x < area.width(); x += 2 * kSquare)
                p.fillRect(area.x() + x, area.y() + y, kSquare, kSquare, QColor(0xee, 0xee, 0xee));
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(area, m_image);
    }

    void resizeEvent(QResizeEvent *) override
    {
        if (!m_source.isEmpty())
            m_redraw.start();
    }

private:
    QSize room() const { return (size() - QSize(16, 16)).expandedTo(QSize(1, 1)); }

    // Si al tamaño del panel costaría demasiado, se estira un dibujo más pequeño: el que ya hay, de
    // tamaño `current`, si no sale uno mayor.
    bool draw(const QString &svg, const QSize &current)
    {
        for (int part = 1; part <= 4; part *= 2) {
            const QImage image = mdsvg::render(svg, room() * devicePixelRatioF() / part);
            if (image.isNull())
                continue;
            if (part == 1 || image.width() > current.width())
                m_image = image;
            update();
            return true;
        }
        return false;
    }

    QTimer m_redraw;
    QString m_source;
    QImage m_image;
};

HtmlPreview::HtmlPreview(QWidget *parent)
    : QWidget(parent)
    , m_view(new LocalBrowser(this))
    , m_svg(new SvgPane(this))
    , m_pages(new QStackedWidget(this))
    , m_note(new QLabel(this))
{
    m_view->setOpenLinks(false);
    m_view->setAccessibleName(tr("Vista previa de la página"));
    // Como en un navegador, tinta negra sobre blanco aunque el tema sea oscuro: la página
    // da por hecho ese fondo cuando solo fija el color del texto.
    QPalette page = m_view->palette();
    page.setColor(QPalette::Base, Qt::white);
    page.setColor(QPalette::Text, Qt::black);
    m_view->setPalette(page);
    // El color de los enlaces lo saca Qt de la paleta de la aplicación, no de esta.
    m_view->document()->setDefaultStyleSheet(QStringLiteral("a { color: #0000ee }"));

    m_svg->setAccessibleName(tr("Vista previa del dibujo"));
    m_note->setMinimumWidth(1);  // que un aviso largo no impida estrechar el panel
    auto *browser = new QPushButton(tr("Abrir en el navegador"));
    browser->setToolTip(tr("Abre el archivo guardado en tu navegador, tal como es"));
    connect(browser, &QPushButton::clicked, this, &HtmlPreview::browserRequested);

    auto *bar = new QHBoxLayout;
    bar->setContentsMargins(6, 2, 2, 2);
    bar->addWidget(m_note, 1);
    bar->addWidget(browser);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(bar);
    m_pages->addWidget(m_view);
    m_pages->addWidget(m_svg);
    layout->addWidget(m_pages, 1);

    connect(m_view, &QTextBrowser::anchorClicked, this, [this](const QUrl &url) {
        if (url.path().isEmpty() && url.host().isEmpty() && url.hasFragment())
            m_view->scrollToAnchor(url.fragment(QUrl::FullyDecoded));
        else
            emit linkActivated(m_baseUrl.resolved(url));
    });
}

void HtmlPreview::setContent(const QString &html, const QUrl &baseUrl)
{
    m_pages->setCurrentWidget(m_view);
    m_note->setText(tr("Vista previa simplificada"));
    m_note->setToolTip(tr("Muestra HTML y CSS básicos, sin JavaScript ni contenido de Internet"));
    const int scroll = m_view->verticalScrollBar()->value();
    m_baseUrl = baseUrl;
    m_view->document()->setBaseUrl(baseUrl);
    m_view->setHtml(mdhtmlpage::prepared(html));
    m_view->verticalScrollBar()->setValue(scroll);
}

void HtmlPreview::setSvg(const QString &svg)
{
    m_pages->setCurrentWidget(m_svg);
    if (m_svg->show(svg)) {
        m_note->setText(tr("Vista previa simplificada"));
        m_note->setToolTip(tr("Muestra lo básico de SVG, sin animaciones ni otros archivos"));
        return;
    }
    m_note->setText(m_svg->isEmpty() ? tr("No se puede dibujar")
                                     : tr("No se puede dibujar: esta es la versión anterior"));
    m_note->setToolTip(tr("El dibujo tiene errores, está vacío o es demasiado complejo para "
                          "la vista previa"));
}

void HtmlPreview::clear()
{
    m_view->clear();
    m_svg->clear();
}
