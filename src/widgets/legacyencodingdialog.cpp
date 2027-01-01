/// \file
/// \brief Implementación del diálogo de conversión a UTF-8.

#include "legacyencodingdialog.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

LegacyEncodingDialog::LegacyEncodingDialog(const QString &path, const QByteArray &bytes,
                                           const QList<mdlegacy::Encoding> &candidates,
                                           QWidget *parent)
    : QDialog(parent)
    , m_bytes(bytes)
{
    setWindowTitle(tr("Convertir a UTF-8"));

    auto *why = new QLabel(
        tr("«%1» está guardado con una codificación de texto antigua, no con UTF-8, que es "
           "la que se usa hoy. Para editarlo sin estropear los acentos y otros caracteres "
           "hay que convertirlo.").arg(QFileInfo(path).fileName()));
    why->setTextFormat(Qt::PlainText);
    why->setWordWrap(true);

    m_choice = new QComboBox;
    for (const mdlegacy::Encoding &e : candidates) {
        QString label = QCoreApplication::translate("MainWindow", e.label);
        m_choice->addItem(label.replace(QLatin1String("%1"), e.name), e.name);
    }
    auto *choiceLabel = new QLabel(tr("Codificación &original:"));
    choiceLabel->setBuddy(m_choice);

    m_sample = new QPlainTextEdit;
    m_sample->setReadOnly(true);
    m_sample->setTabChangesFocus(true);
    m_sample->setLineWrapMode(QPlainTextEdit::NoWrap);
    ensurePolished();  // con la fuente del zoom ya puesta, para medir con ella
    m_sample->setMinimumWidth(fontMetrics().averageCharWidth() * 64);
    auto *sampleLabel =
        new QLabel(tr("Así se lee. Si ves símbolos raros, prueba con otra codificación:"));
    sampleLabel->setWordWrap(true);
    sampleLabel->setBuddy(m_sample);

    auto *later = new QLabel(
        tr("El archivo no cambia hasta que lo guardes. Entonces quedará en UTF-8."));
    later->setWordWrap(true);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    QPushButton *convert =
        buttons->addButton(tr("Convertir y abrir"), QDialogButtonBox::AcceptRole);
    convert->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(why);
    layout->addWidget(choiceLabel);
    layout->addWidget(m_choice);
    layout->addWidget(sampleLabel);
    layout->addWidget(m_sample, 1);
    layout->addWidget(later);
    layout->addWidget(buttons);

    connect(m_choice, &QComboBox::currentIndexChanged, this,
            &LegacyEncodingDialog::updateSample);
    updateSample();
    convert->setFocus();
}

QString LegacyEncodingDialog::encoding() const
{
    return m_choice->currentData().toString();
}

void LegacyEncodingDialog::updateSample()
{
    m_sample->setPlainText(mdlegacy::sample(mdlegacy::decode(m_bytes, encoding())));
}
