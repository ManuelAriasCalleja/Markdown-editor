#ifndef SIGNS_H
#define SIGNS_H

/// \file
/// \brief Signos que, al abrir, Qt no debe interpretar: viajan disfrazados de letras.

#include <QString>
#include <QTextCursor>
#include <QTextDocument>

#include "sentinels.h"

/// Un signo viaja como una letra detrás de una marca. Es la de los encabezados (mdoutline), que
/// solo existe al guardar. Los disfraces de caracteres de control hacen de señales.
namespace mdsigns {

constexpr QChar kSign = mdsentinel::kOutlineMark;
constexpr ushort kShift = 0x100;

inline void append(QString &out, QChar c)
{
    out += kSign;
    out += QChar(ushort(c.unicode() + kShift));
}

/// \brief La señal número `n` (menor que 32, y no la de un tabulador o un salto).
inline QString signal(ushort n)
{
    return QString(kSign) + QChar(ushort(n + kShift));
}

/// \brief Cada signo, de vuelta. Las señales desaparecen.
inline QString decoded(const QString &text)
{
    if (!text.contains(kSign))
        return text;
    QString out;
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text.at(i) != kSign || i + 1 >= text.size()) {
            out += text.at(i);
            continue;
        }
        const QChar c(ushort(text.at(++i).unicode() - kShift));
        if (c.unicode() >= 0x20 || c == QLatin1Char('\n') || c == QLatin1Char('\t'))
            out += c;
    }
    return out;
}

/// \brief La señal siguiente. Con mayúsculas y minúsculas: para Qt, unas señales son otras (Ĉ y ĉ).
inline QTextCursor find(const QTextDocument *doc, const QString &signal,
                        const QTextCursor &from = QTextCursor())
{
    return doc->find(signal, from, QTextDocument::FindCaseSensitively);
}

// El punto de algunas es puntuación, para que unas marcas de énfasis de al lado valgan lo mismo.
inline const QString kRawBlock = signal(1);     ///< empieza un bloque de HTML (mdhtml)
inline const QString kLinkedImage = signal(2);  ///< delante de una imagen que está en un enlace
inline const QString kNoAltText = signal(3);    ///< una imagen sin texto, que Qt no insertaría
inline const QString kUnderlined = QChar(0xB7) + signal(4);  ///< delante de un enlace que está entre `_`
inline const QString kNothing = signal(7);          ///< solo separa
inline const QString kLikeLetter = signal(20);      ///< también, y para unas marcas de énfasis es una letra
inline const QString kImageStyle = QChar(0xB7) + signal(21);  ///< delante de una imagen: lleva el énfasis en el que está
inline const QString kNextLink = signal(22) + QChar(0xB7);     ///< empieza el texto de un enlace pegado a otro
inline const QString kUnderlineStart = signal(8);   ///< un `_…_` dentro del texto de un enlace
inline const QString kUnderlineEnd = signal(11);
inline const QString kBreakSpaces = signal(12);     ///< un salto de línea (mdhardbreak)
inline const QString kBreakBackslash = signal(14);
inline const QString kBreakTitle = signal(23);      ///< el que separa el título de un aviso de Obsidian de su texto
inline const QString kEmptyLink = signal(15);       ///< el texto de un enlace que no lo tiene
inline const QString kStrongStart = signal(16) + QChar(0xB7);  ///< una negrita escrita con `__`, o de una cabecera de tabla
inline const QString kStrongEnd = QChar(0xB7) + signal(17);
inline const QString kStrongBefore = QChar(0xB7) + signal(18);  ///< entre un `_` y la negrita que lo sigue, o entre unas marcas y un signo disfrazado
inline const QString kStrongAfter = signal(19) + QChar(0xB7);   ///< y entre la negrita (o el signo) y las marcas de detrás
inline const QString kLooseItem = signal(5) + QChar(0xB7);   ///< elemento tras una línea en blanco

}  // namespace mdsigns

#endif  // SIGNS_H
