#!/usr/bin/env bash
# Comprueba que un paquete lleva dentro los plugins de Qt que el programa necesita.
# Arrancarlo no basta: los de imágenes se cargan al usarse, y sin ellos arranca igual.
#
# Uso:  scripts/check-qt-plugins.sh <carpeta-de-plugins> <plataforma>
#       (la plataforma es xcb, windows o cocoa)
set -euo pipefail

DIR="${1:?Uso: $0 <carpeta-de-plugins> <plataforma>}"
PLATFORM="${2:?Uso: $0 <carpeta-de-plugins> <plataforma>}"

missing=0
for plugin in "platforms/q$PLATFORM" imageformats/qsvg imageformats/qjpeg iconengines/qsvgicon; do
  found=""
  for file in "$DIR/${plugin%/*}/lib${plugin##*/}.so" \
              "$DIR/${plugin%/*}/lib${plugin##*/}.dylib" \
              "$DIR/$plugin.dll"; do
    if [ -f "$file" ]; then found="$file"; fi
  done
  if [ -z "$found" ]; then
    echo "Falta en el paquete el plugin de Qt $plugin (en $DIR)" >&2
    missing=1
  fi
done

[ "$missing" -eq 0 ] && echo "OK: el paquete lleva los plugins de Qt"
exit "$missing"
