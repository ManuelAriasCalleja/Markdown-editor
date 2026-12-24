#ifndef HTMLPREVIEW_H
#define HTMLPREVIEW_H

/// \file
/// \brief Panel de vista previa de un documento HTML.

#include <QUrl>
#include <QWidget>

class QTextBrowser;

/// \brief Página renderizada con el visor de Qt, de solo lectura: HTML y CSS básicos, sin
/// JavaScript. No sale a la red: solo carga recursos de disco. Para verla de verdad está
/// el botón de abrirla en el navegador.
class HtmlPreview : public QWidget
{
    Q_OBJECT

public:
    explicit HtmlPreview(QWidget *parent = nullptr);

    /// \brief Muestra `html` conservando el desplazamiento. `baseUrl`: carpeta del
    /// archivo, para las rutas relativas.
    void setContent(const QString &html, const QUrl &baseUrl);

signals:
    /// \brief Se pulsó un enlace a otra página (los internos los atiende el panel).
    void linkActivated(const QUrl &url);
    /// \brief Se pulsó «Abrir en el navegador».
    void browserRequested();

private:
    QTextBrowser *m_view = nullptr;
    QUrl m_baseUrl;
};

#endif // HTMLPREVIEW_H
