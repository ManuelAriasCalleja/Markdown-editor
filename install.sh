#!/usr/bin/env bash
#
# install.sh — Compila md-editor (de forma incremental) e instala el ejecutable,
# el lanzador (.desktop) y los iconos.
#
# Dos modos, según el parámetro -m:
#   • sin -m: build normal en build/ (la misma que './build.sh').
#   • con -m (o --minimize): build de tamaño mínimo en build-min/, con los mismos
#     ajustes que './build.sh -m' (MinSizeRel + -Os + secciones por función/dato +
#     --gc-sections + strip).
#
# CMake/Make son incrementales: si no ha habido cambios desde la última
# compilación de este tipo, no se recompila; y si el binario resultante es
# idéntico al instalado, no se vuelve a copiar.
#
# Además del binario en $PREFIX/bin, instala:
#   • $PREFIX/share/applications/md-editor.desktop  (lanzador + asociación .md)
#   • $PREFIX/share/icons/hicolor/<n>x<n>/apps/md-editor.png  (+ scalable .svg)
#
# Destino configurable con PREFIX (por defecto /usr/local):
#   ./install.sh                 # -> /usr/local (sudo si hace falta)
#   ./install.sh --minimize      # build de tamaño mínimo
#   PREFIX="$HOME/.local" ./install.sh   # instalación de usuario, sin sudo
#
set -euo pipefail

# Trabaja siempre desde el directorio del script, venga de donde venga.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

usage() {
    cat <<'EOF'
Uso: ./install.sh [opciones]

Compila md-editor e instala el binario, el lanzador (.desktop) y los iconos.

Opciones:
  -m, --minimize   Instala la versión de tamaño mínimo (build-min/, MinSizeRel +
                   strip): ocupa un tercio menos en disco. La memoria que usa al
                   ejecutarse es casi la misma. Sin -m se instala la build normal
                   (build/).
  -h, --help       Muestra esta ayuda y sale.

Con «sudo ./install.sh», si el código fuente es tuyo, solo se copia como root: se
compila con tu usuario, para que build/ siga siendo tuya.

Variables de entorno:
  PREFIX   Destino de instalación (por defecto /usr/local). Se usa sudo solo si
           hace falta para escribir ahí. Ej.: PREFIX="$HOME/.local" ./install.sh
  SPELL_CHECK_REQUIRED
           ON por defecto: si falta Hunspell (libhunspell-dev), la instalación se
           detiene en vez de instalar un programa sin corrector ortográfico.
           Con OFF se instala igualmente sin él.
EOF
}

# Opciones largas a cortas, para que getopts las entienda (las mismas que en build.sh).
args=()
for a in "$@"; do
    case "$a" in
        --help)                args+=("-h") ;;
        --minimize|--min-size) args+=("-m") ;;
        *)                     args+=("$a") ;;
    esac
done
set -- ${args[@]+"${args[@]}"}

MINIMAL=0
while getopts ":mh" opt; do
    case "$opt" in
        m) MINIMAL=1 ;;
        h) usage; exit 0 ;;
        *) usage >&2; exit 2 ;;
    esac
done
shift $((OPTIND - 1))
# «install.sh minimize» o «install.sh PREFIX=…» instalarían otra cosa sin decirlo.
if [ $# -gt 0 ]; then
    echo "install.sh: no se entiende «$1»." >&2
    usage >&2
    exit 2
fi

TARGET="md-editor"

PREFIX="${PREFIX:-/usr/local}"
DEST="$PREFIX/bin/$TARGET"
APPS_DIR="$PREFIX/share/applications"
ICONS_DIR="$PREFIX/share/icons/hicolor"

# 1) Configura la build elegida. Lo que se INSTALA exige el corrector
#    (SPELL_CHECK_REQUIRED=ON): sin libhunspell-dev, CMake lo omitía en silencio
#    —su aviso iba a /dev/null— y el binario instalado arrancaba avisando de que
#    no tenía corrector. Así falla aquí, con el motivo y la orden para arreglarlo,
#    en vez de instalar un programa a medias (SPELL_CHECK_REQUIRED=OFF lo permite).
#    Es idempotente: si la caché ya tiene estos ajustes, CMake no hace nada.
SPELL_CHECK_REQUIRED="${SPELL_CHECK_REQUIRED:-ON}"
if [ "$MINIMAL" -eq 1 ]; then BUILD_DIR="build-min"; else BUILD_DIR="build"; fi

# Con sudo, lo que se compile como root deja en la carpeta archivos con los que después
# a veces no se puede compilar sin él. Así que se compila con el usuario que ha llamado a
# sudo, y se le devuelve lo que dejaran las instalaciones anteriores en cualquiera de las
# dos carpetas. Solo si el código fuente es suyo y puede trabajar en él: si no (es de root
# o de otra persona, o está en un disco sin dueños, como los de Windows), se compila como
# root. A runuser se le busca también en /usr/sbin, que puede no estar en el PATH que se le
# haya pasado a sudo.
as_user=()
runuser="$(PATH="$PATH:/usr/sbin:/sbin"; command -v runuser || true)"
if [ "$(id -u)" -eq 0 ] && [ -n "${SUDO_USER:-}" ] && [ "$SUDO_USER" != "root" ] \
    && [ -n "$runuser" ] && [ "$(stat -c %U .)" = "$SUDO_USER" ]; then
    # sudo cambia HOME por el de root, y ahí el usuario no puede escribir (ccache).
    user_home="$(getent passwd "$SUDO_USER" | cut -d: -f6 || true)"
    as_user=("$runuser" -u "$SUDO_USER" -- env HOME="${user_home:-$HOME}" PATH="$PATH")
    can_write() { ${as_user[@]+"${as_user[@]}"} test -w "$SCRIPT_DIR/$1"; }
    if can_write ""; then
        for dir in build build-min; do
            if [ -d "$dir" ] && [ -n "$(find "$dir/" -user root -print -quit)" ]; then
                echo "==> En $dir/ había archivos de root, de una instalación anterior: pasan a ser de $SUDO_USER."
                find "$dir/" -user root -exec chown -h "$SUDO_USER": {} + || true
            fi
        done
    fi
    if ! can_write "" || { [ -d "$BUILD_DIR" ] && ! can_write "$BUILD_DIR"; }; then as_user=(); fi
fi

# Sin sudo no se pueden devolver, y cmake muere con un «Cannot open file for write:
# CMakeCache.txt.tmp» que no dice nada útil. Se explica si la carpeta entera no es del
# usuario o, si es suya pero tiene dentro archivos de root, cuando falla: muchas veces
# no estorban.
explain_root_files() {
    echo "Error: en la carpeta $BUILD_DIR/ hay archivos que no son tuyos (probablemente" >&2
    echo "se crearon con sudo), y puede que por eso no se pueda compilar en ella." >&2
    echo "Devuélvelos a tu usuario con:" >&2
    echo "" >&2
    echo "    sudo chown -R \"\$(id -un)\": $BUILD_DIR/" >&2
    echo "" >&2
    echo "o vuelve a ejecutar la instalación con sudo." >&2
}
if [ -d "$BUILD_DIR" ] && [ ! -w "$BUILD_DIR" ]; then
    explain_root_files
    exit 1
fi
build_failed() {
    if [ "$(id -u)" -ne 0 ] && [ -n "$(find "$BUILD_DIR/" -user root -print -quit 2>/dev/null)" ]; then
        explain_root_files
    fi
    exit "$1"
}

if [ "$MINIMAL" -eq 1 ]; then
    echo "==> Configurando (tamaño mínimo) en $BUILD_DIR/"
    ${as_user[@]+"${as_user[@]}"} cmake -S . -B "$BUILD_DIR" \
        -DCMAKE_BUILD_TYPE=MinSizeRel \
        -DCMAKE_CXX_FLAGS="-Os -ffunction-sections -fdata-sections" \
        -DCMAKE_EXE_LINKER_FLAGS="-Wl,--gc-sections -s" \
        -DSPELL_CHECK_REQUIRED="$SPELL_CHECK_REQUIRED" >/dev/null || build_failed $?
else
    echo "==> Configurando (build normal) en $BUILD_DIR/"
    # Release: sin tipo de build, CMake compila sin optimizar.
    ${as_user[@]+"${as_user[@]}"} cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release \
        -DSPELL_CHECK_REQUIRED="$SPELL_CHECK_REQUIRED" >/dev/null || build_failed $?
fi
BIN="$BUILD_DIR/$TARGET"

# 2) Compila solo el ejecutable, de forma incremental.
echo "==> Compilando $TARGET..."
${as_user[@]+"${as_user[@]}"} cmake --build "$BUILD_DIR" --target "$TARGET" -j "$(nproc)" || build_failed $?
echo "==> Binario: $BIN ($(du -h "$BIN" | cut -f1))"

# ¿Hace falta sudo? Sí solo si el ancestro existente más cercano de $PREFIX no
# es escribible (así /usr/local pide sudo, pero un PREFIX en $HOME no).
probe="$PREFIX"
while [ ! -e "$probe" ]; do probe="$(dirname "$probe")"; done
SUDO=""
if [ ! -w "$probe" ]; then
    SUDO="sudo"
    echo "==> Se requiere sudo para escribir en $PREFIX."
fi

# 3) Copia el binario solo si difiere del ya instalado (evita un sudo inútil).
if [ -f "$DEST" ] && cmp -s "$BIN" "$DEST"; then
    echo "==> Binario sin cambios: $DEST ya está al día."
else
    $SUDO install -D -m 0755 "$BIN" "$DEST"
    echo "==> Instalado: $DEST"
fi

# 4) Lanzador .desktop (con Exec apuntando al binario instalado, sin depender
#    del PATH) e iconos en el tema hicolor. Idempotente.
echo "==> Instalando lanzador e iconos en $PREFIX/share..."
desktop_tmp="$(mktemp)"
# La ruta va entre comillas (puede llevar espacios) y con los escapes del formato
# .desktop: dos barras ante " ` $, cuatro por cada barra y %% por cada %. Se pasa por
# el entorno para que awk no interprete nada en ella.
exec_path="$(printf '%s' "$DEST" \
    | sed -e 's/\\/\\\\\\\\/g' -e 's/["`$]/\\\\&/g' -e 's/%/%%/g')"
EXEC_PATH="$exec_path" awk '/^Exec=/ { print "Exec=\"" ENVIRON["EXEC_PATH"] "\" %F"; next } { print }' \
    md-editor.desktop > "$desktop_tmp"
$SUDO install -D -m 0644 "$desktop_tmp" "$APPS_DIR/md-editor.desktop"
rm -f "$desktop_tmp"

for size in 16 24 32 48 64 128 256; do
    $SUDO install -D -m 0644 "src/icons/md-editor-$size.png" \
        "$ICONS_DIR/${size}x${size}/apps/md-editor.png"
done
$SUDO install -D -m 0644 "src/icons/md-editor.svg" \
    "$ICONS_DIR/scalable/apps/md-editor.svg"

# 5) Refresca las cachés del escritorio si las herramientas están disponibles
#    (mejor esfuerzo: que el lanzador y el icono aparezcan sin reiniciar sesión).
if command -v update-desktop-database >/dev/null 2>&1; then
    $SUDO update-desktop-database "$APPS_DIR" 2>/dev/null || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    $SUDO gtk-update-icon-cache -f -t "$ICONS_DIR" 2>/dev/null || true
fi

echo "==> Listo. md-editor instalado en $PREFIX (binario, lanzador e iconos)."
