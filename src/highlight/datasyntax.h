#ifndef DATASYNTAX_H
#define DATASYNTAX_H

/// \file
/// \brief Análisis léxico de JSON, CSS, YAML e INI/TOML, línea a línea (lógica pura).

#include <QList>
#include <QString>

#include "syntaxtoken.h"

/// Mismo contrato que `mdhtmlsyntax::scanLine`: `state` es lo que devolvió la línea
/// anterior (0 o negativo para la primera) y se devuelve el de la siguiente. Son para
/// colorear, no para validar: ante algo mal escrito siguen adelante.
namespace mddatasyntax {

int scanJson(const QString &line, int state, QList<mdsyntax::Token> *tokens);
int scanCss(const QString &line, int state, QList<mdsyntax::Token> *tokens);
int scanYaml(const QString &line, int state, QList<mdsyntax::Token> *tokens);
/// \brief INI, TOML y los `.conf` de `clave = valor`.
int scanIni(const QString &line, int state, QList<mdsyntax::Token> *tokens);

/// \brief Sangría de la clave cuya lista de varias líneas sigue abierta en ese estado de
/// `scanIni`, o -1 si no hay ninguna.
int iniListIndent(int state);

}  // namespace mddatasyntax

#endif // DATASYNTAX_H
