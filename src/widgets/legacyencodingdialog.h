#ifndef LEGACYENCODINGDIALOG_H
#define LEGACYENCODINGDIALOG_H

/// \file
/// \brief Diálogo que ofrece convertir a UTF-8 un texto en una codificación antigua.

#include <QByteArray>
#include <QDialog>
#include <QList>

#include "legacytext.h"

class QComboBox;
class QPlainTextEdit;

/// \brief Explica por qué hay que convertir el archivo y deja elegir la codificación
/// original viendo cómo queda el texto con cada una.
class LegacyEncodingDialog : public QDialog
{
    Q_OBJECT

public:
    /// `candidates`: las de mdlegacy::candidates(), no vacía.
    LegacyEncodingDialog(const QString &path, const QByteArray &bytes,
                         const QList<mdlegacy::Encoding> &candidates,
                         QWidget *parent = nullptr);

    /// \brief Codificación elegida (para mdlegacy::decode).
    QString encoding() const;

private:
    void updateSample();

    QByteArray m_bytes;
    QComboBox *m_choice = nullptr;
    QPlainTextEdit *m_sample = nullptr;
};

#endif // LEGACYENCODINGDIALOG_H
