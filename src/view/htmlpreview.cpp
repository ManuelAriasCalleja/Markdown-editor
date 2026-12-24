/// \file
/// \brief Implementación de la vista previa de HTML.

#include "htmlpreview.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace {

class LocalBrowser : public QTextBrowser
{
public:
    using QTextBrowser::QTextBrowser;

    QVariant loadResource(int type, const QUrl &name) override
    {
        // Un «file://servidor/…» sí saldría a la red en Windows. Vacío pero no nulo: con
        // un nulo, QTextDocument lo intentaría cargar por su cuenta.
        const bool local = name.isLocalFile() && name.host().isEmpty();
        if (!local && name.scheme() != QLatin1String("data"))
            return QByteArray("");
        return QTextBrowser::loadResource(type, name);
    }
};

}  // namespace

HtmlPreview::HtmlPreview(QWidget *parent)
    : QWidget(parent)
    , m_view(new LocalBrowser(this))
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

    auto *note = new QLabel(tr("Vista previa simplificada"));
    note->setToolTip(tr("Muestra HTML y CSS básicos, sin JavaScript ni contenido de Internet"));
    auto *browser = new QPushButton(tr("Abrir en el navegador"));
    browser->setToolTip(tr("Abre la página guardada en tu navegador, tal como es"));
    connect(browser, &QPushButton::clicked, this, &HtmlPreview::browserRequested);

    auto *bar = new QHBoxLayout;
    bar->setContentsMargins(6, 2, 2, 2);
    bar->addWidget(note, 1);
    bar->addWidget(browser);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(bar);
    layout->addWidget(m_view, 1);

    connect(m_view, &QTextBrowser::anchorClicked, this, [this](const QUrl &url) {
        if (url.path().isEmpty() && url.host().isEmpty() && url.hasFragment())
            m_view->scrollToAnchor(url.fragment(QUrl::FullyDecoded));
        else
            emit linkActivated(m_baseUrl.resolved(url));
    });
}

void HtmlPreview::setContent(const QString &html, const QUrl &baseUrl)
{
    const int scroll = m_view->verticalScrollBar()->value();
    m_baseUrl = baseUrl;
    m_view->document()->setBaseUrl(baseUrl);
    m_view->setHtml(html);
    m_view->verticalScrollBar()->setValue(scroll);
}
