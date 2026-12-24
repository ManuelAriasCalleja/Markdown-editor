#ifndef HTMLPREVIEW_H
#define HTMLPREVIEW_H

/// \file
/// \brief Panel de vista previa de una página HTML o un dibujo SVG.

#include <QUrl>
#include <QWidget>

class QLabel;
class QStackedWidget;
class QTextBrowser;
class SvgPane;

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

    /// \brief Muestra un dibujo SVG. Si a medio escribir no se puede dibujar, se queda el
    /// último que sí.
    void setSvg(const QString &svg);
    /// \brief Vacía el panel.
    void clear();

signals:
    /// \brief Se pulsó un enlace a otra página (los internos los atiende el panel).
    void linkActivated(const QUrl &url);
    /// \brief Se pulsó «Abrir en el navegador».
    void browserRequested();

private:
    QTextBrowser *m_view = nullptr;
    SvgPane *m_svg = nullptr;
    QStackedWidget *m_pages = nullptr;
    QLabel *m_note = nullptr;
    QUrl m_baseUrl;
};

#endif // HTMLPREVIEW_H
