#!/usr/bin/env bash
#
# Prueba de los guiones de compilar, instalar y empaquetar (CTest: 'tst_scripts').
# Los ejecuta sobre una copia, con cmake, curl y lupdate de pega: ni compila, ni usa la
# red, ni escribe fuera de su carpeta temporal.
#
# Uso: check-scripts.sh <raíz-del-repositorio>
set -eu

ROOT="$1"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

fail=0
bad() { echo "FALLO: $1"; fail=1; }

mkdir -p "$tmp/repo/src" "$tmp/bin"
cp "$ROOT/build.sh" "$ROOT/install.sh" "$ROOT/md-editor.desktop" "$tmp/repo/"
cp -r "$ROOT/src/icons" "$tmp/repo/src/icons"
export CALLS="$tmp/calls"

# cmake de pega: anota cómo se le llama y, al compilar, deja un ejecutable.
cat > "$tmp/bin/cmake" <<'EOF'
#!/usr/bin/env bash
echo "$*" >> "$CALLS"
if [ "$1" = "--build" ]; then
    printf '#!/bin/sh\n' > "$2/md-editor"
    chmod +x "$2/md-editor"
else
    while [ "$1" != "-B" ]; do shift; done
    mkdir -p "$2"
fi
EOF
# curl de pega: la API contesta (o no, con NO_API) y lo demás se «descarga».
cat > "$tmp/bin/curl" <<'EOF'
#!/usr/bin/env bash
out=""; url=""
while [ $# -gt 0 ]; do
    case "$1" in
        -o) out="$2"; shift ;;
        http*) url="$1" ;;
    esac
    shift
done
case "$url" in
    https://api.*) [ -z "${NO_API:-}" ] || exit 22
                   echo '{ "name": "README_x.txt" }' ;;
    *) echo x > "$out" ;;
esac
EOF
chmod +x "$tmp/bin/cmake" "$tmp/bin/curl"
PATH="$tmp/bin:$PATH"

# --- build.sh sin argumentos ---
if ! "$BASH" "$tmp/repo/build.sh" > "$tmp/out" 2>&1; then
    bad "build.sh sin argumentos no termina bien"; cat "$tmp/out"
fi
grep -q 'CMAKE_BUILD_TYPE=Release' "$CALLS" || bad "build.sh compila sin optimizar"

# Un array que puede estar vacío da error con «set -u» en el bash 3.2 de macOS. Aquí el
# bash suele ser más nuevo y no se vería al ejecutar, así que se mira en el texto.
for f in "$ROOT"/*.sh "$ROOT"/scripts/*.sh; do
    for name in $(sed -n 's/^ *\([a-zA-Z_]*\)=() *$/\1/p' "$f"); do
        if sed "s/\${$name\[@\]+\"\${$name\[@\]}\"}//g" "$f" | grep -qF "\"\${$name[@]}\""; then
            bad "$(basename "$f"): \"\${$name[@]}\" falla en macOS si está vacío"
        fi
    done
done

# --- install.sh en una carpeta con signos raros ---
# (Solo Linux: usa «install -D», que en macOS no existe.)
if [ "$(uname -s)" = "Linux" ]; then
    : > "$CALLS"
    prefix="$tmp/Mis programas & 100% \$x|y\\z"
    if ! PREFIX="$prefix" "$BASH" "$tmp/repo/install.sh" > "$tmp/out" 2>&1; then
        bad "install.sh no termina bien"; cat "$tmp/out"
    fi
    grep -q 'CMAKE_BUILD_TYPE=Release' "$CALLS" || bad "install.sh instala un programa sin optimizar"
    [ -x "$prefix/bin/md-editor" ] || bad "install.sh no ha copiado el programa"
    expected="Exec=\"$tmp/Mis programas & 100%% \\\\\$x|y\\\\\\\\z/bin/md-editor\" %F"
    got="$(grep '^Exec=' "$prefix/share/applications/md-editor.desktop")"
    [ "$got" = "$expected" ] || bad "lanzador no válido: $got (se esperaba $expected)"

    # El nombre largo y el corto de la versión pequeña.
    for opt in -m --minimize; do
        : > "$CALLS"
        PREFIX="$tmp/min$opt" "$BASH" "$tmp/repo/install.sh" "$opt" > "$tmp/out" 2>&1 \
            || { bad "install.sh $opt no termina bien"; cat "$tmp/out"; }
        grep -q -- '-B build-min -DCMAKE_BUILD_TYPE=MinSizeRel' "$CALLS" \
            || bad "install.sh $opt no compila la versión pequeña"
    done
    "$BASH" "$tmp/repo/install.sh" --help | grep -q -- --minimize || bad "install.sh --help no dice --minimize"
    for arg in --otra minimize PREFIX=/opt; do
        if PREFIX="$tmp/no" "$BASH" "$tmp/repo/install.sh" "$arg" > /dev/null 2>&1; then
            bad "install.sh acepta «$arg», que no es una opción"
        fi
    done

    # Con sudo se compila con el usuario, no como root, y se le devuelven los archivos que
    # dejara root. Aquí no se puede ser root, así que las órdenes son de pega: los archivos
    # de root son los *.root, y devolvérselos al usuario les cambia el nombre.
    mkdir "$tmp/root"
    REAL_FIND="$(command -v find)"
    REAL_INSTALL="$(command -v install)"
    export REAL_FIND REAL_INSTALL
    cat > "$tmp/root/id" <<'EOF'
#!/bin/sh
[ "$1" = -u ] && echo "${FAKE_UID:-0}" || { [ "${FAKE_UID:-0}" = 0 ] && echo root || echo ana; }
EOF
    cat > "$tmp/root/runuser" <<'EOF'
#!/bin/sh
[ "$1 $2 $3" = "-u ana --" ] || exit 1
shift 3
PATH=/usr/bin:/bin FAKE_USER=ana exec "$@"  # como con ALWAYS_SET_PATH en login.defs
EOF
    cat > "$tmp/root/find" <<'EOF'
#!/usr/bin/env bash
args=()
while [ $# -gt 0 ]; do
    if [ "$1 ${2:-}" = "-user root" ]; then args+=(-name '*.root'); shift; else args+=("$1"); fi
    shift
done
exec "$REAL_FIND" "${args[@]}"
EOF
    cat > "$tmp/root/test" <<'EOF'
#!/bin/sh
[ "$1" = -w ] && [ "$2" != "${NOT_WRITABLE:-}" ]
EOF
    cat > "$tmp/root/chown" <<'EOF'
#!/bin/sh
[ "$1 $2" = "-h ana:" ] && [ -z "${NO_CHOWN:-}" ] || exit 1
shift 2
for f in "$@"; do mv "$f" "${f%.root}.ana"; done
EOF
    cat > "$tmp/root/install" <<'EOF'
#!/bin/sh
echo "${FAKE_USER:-root} copia" >> "$CALLS"
exec "$REAL_INSTALL" "$@"
EOF
    printf '#!/bin/sh\necho "${FAKE_OWNER:-ana}"\n' > "$tmp/root/stat"
    printf '#!/bin/sh\necho "ana:x:1000:1000::/home/ana:/bin/sh"\n' > "$tmp/root/getent"
    printf '#!/bin/sh\necho "${FAKE_USER:-root} $HOME" >> "$CALLS"\n[ "$1" != "${FAILS:-}" ] || exit 7\nexec "%s" "$@"\n' "$tmp/bin/cmake" > "$tmp/root/cmake"
    chmod +x "$tmp/root/"*
    unset FAKE_USER
    install_as() {
        : > "$CALLS"
        PATH="$tmp/root:$PATH" PREFIX="$tmp/sudo" "$BASH" "$tmp/repo/install.sh" "$@" > "$tmp/out" 2>&1
    }
    # Quién ha configurado y compilado: «ana» o «root», las dos veces.
    built_by() { [ "$(grep -c "^$1 /" "$CALLS")" = 2 ] && [ "$(grep -c ' /' "$CALLS")" = 2 ]; }

    for opt in "" -m; do
        rm -rf "$tmp/sudo"
        touch "$tmp/repo/build/a b.root" "$tmp/repo/build-min/b.root"
        SUDO_USER=ana install_as $opt || { bad "install.sh $opt con sudo no termina bien"; cat "$tmp/out"; }
        built_by ana && grep -q '^ana /home/ana$' "$CALLS" || bad "install.sh $opt con sudo no compila con el usuario"
        [ -f "$tmp/repo/build/a b.ana" ] && [ -f "$tmp/repo/build-min/b.ana" ] \
            || bad "install.sh $opt con sudo no devuelve los archivos de root"
        [ -x "$tmp/sudo/bin/md-editor" ] && grep -q '^root copia$' "$CALLS" && ! grep -q '^ana copia$' "$CALLS" \
            || bad "install.sh $opt con sudo no copia el programa como root"
    done

    # Los casos en los que hay que compilar como root, como siempre.
    SUDO_USER=ana FAKE_OWNER=root install_as && built_by root || bad "con el código de otro no se compila como root"
    SUDO_USER= install_as && built_by root || bad "entrando como root, sin sudo, no se compila como root"
    touch "$tmp/repo/build/a.root"
    for dir in "" build; do
        SUDO_USER=ana NO_CHOWN=1 NOT_WRITABLE="$tmp/repo/$dir" install_as && built_by root \
            || bad "si el usuario no puede escribir en «$dir», no se compila como root"
    done
    SUDO_USER=ana NOT_WRITABLE="$tmp/repo/" install_as
    [ -f "$tmp/repo/build/a.root" ] || bad "se devuelven archivos a quien no puede trabajar en la carpeta"

    # Sin sudo no se pueden devolver, pero casi nunca estorban: se dice solo si falla.
    touch "$tmp/repo/build-min/a.root"
    FAKE_UID=1000 install_as || bad "install.sh no intenta compilar si hay archivos de root"
    for args in "-S" "--build" "-S -m" "--build -m"; do
        rc=0; FAKE_UID=1000 FAILS="${args% -m}" install_as ${args#"${args% -m}"} || rc=$?
        [ "$rc" = 7 ] && grep -q 'sudo chown -R' "$tmp/out" \
            || bad "si falla cmake $args, install.sh no dice cómo arreglar los archivos de root"
    done
    rm "$tmp/repo/build/a.root" "$tmp/repo/build-min/a.root"
    rc=0; FAKE_UID=1000 FAILS=--build install_as || rc=$?
    [ "$rc" = 7 ] && ! grep -q chown "$tmp/out" || bad "install.sh culpa a root de un fallo que no es suyo"
fi

# --- fetch-dictionaries.sh: sin ninguna licencia no hay paquete ---
unset GITHUB_TOKEN
if ! "$BASH" "$ROOT/scripts/fetch-dictionaries.sh" "$tmp/dicts" > "$tmp/out" 2>&1; then
    bad "fetch-dictionaries.sh no termina bien"; cat "$tmp/out"
fi
[ -s "$tmp/dicts/licenses/es_ES/README_x.txt" ] || bad "fetch-dictionaries.sh no trae las licencias"
if NO_API=1 "$BASH" "$ROOT/scripts/fetch-dictionaries.sh" "$tmp/dicts2" > /dev/null 2>&1; then
    bad "fetch-dictionaries.sh acepta quedarse sin ninguna licencia"
fi

# --- check-qt-plugins.sh ---
plugins="$tmp/plugins"
mkdir -p "$plugins/platforms" "$plugins/imageformats" "$plugins/iconengines"
touch "$plugins/platforms/libqxcb.so" "$plugins/imageformats/libqsvg.so" \
      "$plugins/imageformats/libqjpeg.so" "$plugins/iconengines/libqsvgicon.so"
"$BASH" "$ROOT/scripts/check-qt-plugins.sh" "$plugins" xcb > /dev/null \
    || bad "check-qt-plugins.sh rechaza un paquete completo"
rm "$plugins/imageformats/libqsvg.so"
if "$BASH" "$ROOT/scripts/check-qt-plugins.sh" "$plugins" xcb > /dev/null 2>&1; then
    bad "check-qt-plugins.sh no ve que falta el plugin de SVG"
fi

# Las herramientas de despliegue solo copian el plugin de SVG si el módulo Svg está entre lo
# que se enlaza (macOS) o se les pide aparte (Linux).
awk '/^if\(APPLE\)/ { mac = 1 } /^endif/ { mac = 0 }
     mac && /target_link_libraries\(md-editor PRIVATE Qt6::Svg\)/ { ok = 1 } END { exit !ok }' \
    "$ROOT/CMakeLists.txt" || bad "en macOS no se enlaza QtSvg: el DMG saldría sin su plugin"
grep -q 'EXTRA_QT_MODULES="svg"' "$ROOT/.github/workflows/release.yml" \
    || bad "release.yml no pide el módulo svg a linuxdeploy"

# --- check-translations.sh: un lupdate que no comprueba nada no puede darse por bueno ---
mkdir "$tmp/ts"
echo '<TS/>' > "$tmp/ts/md-editor_en.ts"
printf '#!/bin/sh\necho otra cosa\n' > "$tmp/bin/mudo"
printf '#!/bin/sh\necho "    Found 3 source text(s) (0 new and 3 already existing)"\n' > "$tmp/bin/bueno"
chmod +x "$tmp/bin/mudo" "$tmp/bin/bueno"
for lupdate in "$tmp/no-existe" "$tmp/bin/mudo"; do
    if "$BASH" "$ROOT/tests/check-translations.sh" "$lupdate" "$ROOT/src" "$tmp/ts" > /dev/null 2>&1; then
        bad "check-translations.sh da por bueno $(basename "$lupdate")"
    fi
done
"$BASH" "$ROOT/tests/check-translations.sh" "$tmp/bin/bueno" "$ROOT/src" "$tmp/ts" > /dev/null \
    || bad "check-translations.sh rechaza unas traducciones al día"

[ "$fail" -eq 0 ] && echo "Guiones OK."
exit "$fail"
