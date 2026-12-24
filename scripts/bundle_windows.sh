#!/usr/bin/env bash
#
# Edition:
##  24/12/2026 by Tsukini
#
# File Name:
##  bundle_windows.sh
#
# File Description:
##  Cross compile xtty.exe (MinGW-w64), pack it with every dll it needs (stripped): dist/xtty-windows-x64.zip,
##  and with --installer the setup: dist/xtty-windows-x64-setup.exe (NSIS, LZMA). Fails on a dll found nowhere
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SYSROOT="${MINGW_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"
BUILD="$ROOT/build-windows"
PROGRAM="${PROGRAM:-$ROOT/xtty.exe}"
OUTPUT="${OUTPUT:-$ROOT/dist}"
DIST="$OUTPUT/xtty-windows-x64"
ZIP="$OUTPUT/xtty-windows-x64.zip"
SETUP="$OUTPUT/xtty-windows-x64-setup.exe"
OBJDUMP="${OBJDUMP:-x86_64-w64-mingw32-objdump}"
STRIP="${STRIP:-x86_64-w64-mingw32-strip}"
MAKENSIS="${MAKENSIS:-makensis}" # (mingw32-nsis)
BUILD_EXE=1
INSTALLER=0

usage() {
    echo "Usage: scripts/bundle_windows.sh [--no-build] [--installer]"
    echo "  --no-build   pack the xtty.exe already built at the root (PROGRAM=<file> for another one)"
    echo "  --installer  also build the setup (NSIS: mingw32-nsis, MAKENSIS=<command> for another makensis)"
    exit 1
}

for arg in "$@"; do
    case "$arg" in
        --no-build) BUILD_EXE=0 ;;
        --installer) INSTALLER=1 ;;
        -h|--help) usage ;;
        *) echo "Error: unknown argument '$arg'" >&2; usage ;;
    esac
done

die() { echo "bundle_windows: $*" >&2; exit 1; }
[[ -d "$SYSROOT/bin" ]] || die "MinGW sysroot not found ($SYSROOT)"
[[ -f "$SYSROOT/lib/qt6/plugins/platforms/qwindows.dll" ]] || die "Qt 6 for MinGW missing: sudo dnf install mingw64-gcc-c++ mingw64-qt6-qtbase mingw64-openssl (+ mingw64-libx from the mirror)"
command -v "$OBJDUMP" > /dev/null || die "$OBJDUMP missing (mingw64-binutils)"
command -v zip > /dev/null || die "zip missing"
command -v "$STRIP" > /dev/null || die "$STRIP missing (mingw64-binutils)"
if [[ "$INSTALLER" -eq 1 ]]; then
    command -v "${MAKENSIS%% *}" > /dev/null || die "makensis missing (sudo dnf install mingw32-nsis)"
fi

# Build
if [[ "$BUILD_EXE" -eq 1 ]]; then
    cmake -S "$ROOT" -B "$BUILD" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain/mingw-w64.cmake" -DCMAKE_BUILD_TYPE=Optimized
    cmake --build "$BUILD" --target xtty --parallel "${JOBS:-$(nproc)}"
fi
[[ -f "$PROGRAM" ]] || die "$PROGRAM not built"

# The exe, the Qt plugins it loads at run time, then every dll they import (recursively, from the sysroot)
rm -rf "$DIST"
mkdir -p "$DIST/platforms" "$DIST/tls" "$DIST/styles" "$DIST/imageformats" "$DIST/iconengines"
cp "$PROGRAM" "$DIST/xtty.exe"
QT_PLUGINS="$SYSROOT/lib/qt6/plugins"
cp "$QT_PLUGINS/platforms/qwindows.dll" "$DIST/platforms/"
cp "$QT_PLUGINS/tls/qopensslbackend.dll" "$DIST/tls/" 2> /dev/null || cp "$QT_PLUGINS"/tls/*openssl*.dll "$DIST/tls/" 2> /dev/null || true
cp "$QT_PLUGINS"/styles/*.dll "$DIST/styles/" 2> /dev/null || true
cp "$QT_PLUGINS/imageformats/qsvg.dll" "$DIST/imageformats/" 2> /dev/null || true
cp "$QT_PLUGINS"/iconengines/*.dll "$DIST/iconengines/" 2> /dev/null || true
# OpenSSL is loaded at run time by the tls plugin (not imported)
cp "$SYSROOT"/bin/libssl-*.dll "$SYSROOT"/bin/libcrypto-*.dll "$DIST/" 2> /dev/null || true
find "$DIST" -mindepth 1 -type d -empty -delete

# A Windows system dll has an import library in the sysroot and no dll there
is_system() {
    local name="${1,,}"
    case "$name" in
        api-ms-win-*|ext-ms-*) return 0 ;;
    esac
    [[ -f "$SYSROOT/lib/lib${name%.*}.a" ]]
}

declare -A seen=()
missing=()
mapfile -t queue < <(find "$DIST" \( -name '*.dll' -o -name '*.exe' \) | sort) # every plugin, whatever it imports
while [[ ${#queue[@]} -gt 0 ]]; do
    file="${queue[0]}"
    queue=("${queue[@]:1}")
    # Kept in a variable: a failure of objdump stops the script instead of hiding the imports
    headers="$("$OBJDUMP" -p "$file")" || die "$OBJDUMP cannot read $file"
    while IFS= read -r dll; do
        [[ -z "$dll" || -n "${seen[$dll]:-}" ]] && continue
        seen[$dll]=1
        if [[ -f "$DIST/$dll" ]]; then
            continue
        elif [[ -f "$SYSROOT/bin/$dll" ]]; then
            cp "$SYSROOT/bin/$dll" "$DIST/"
            queue+=("$DIST/$dll")
        elif ! is_system "$dll"; then
            missing+=("$dll (imported by ${file##*/})")
        fi
    done < <(sed -n 's/^\s*DLL Name: //p' <<< "$headers" | tr -d '\r')
done
if [[ ${#missing[@]} -gt 0 ]]; then
    printf 'bundle_windows: unresolved dll: %s\n' "${missing[@]}" >&2
    exit 1
fi

# Licences of what is shipped: every package owning a shipped dll, its licence texts when the package has them
command -v rpm > /dev/null || die "rpm missing (licences of the shipped dlls)"
mkdir -p "$DIST/licenses"
declare -A packages=()
while IFS= read -r dll; do
    origin="$(find "$SYSROOT/bin" "$SYSROOT/lib/qt6/plugins" -name "$dll" -print -quit)"
    package="$(rpm -qf --qf '%{NAME}' "$origin")" || die "no package owns $dll: licence unknown"
    packages[$package]=1
done < <(find "$DIST" -name '*.dll' -printf '%f\n')
for package in "${!packages[@]}"; do
    rpm -q --qf '%{NAME} %{VERSION}: %{LICENSE} (%{URL})\n' "$package" >> "$DIST/licenses/THIRD_PARTY.txt"
    # A MinGW package without a licence file (openssl, zlib): the text of the native one is the same
    texts=""
    for owner in "$package" "${package#mingw64-}-libs" "${package#mingw64-}"; do
        texts="$(rpm -qL "$owner" 2> /dev/null)" && [[ -n "$texts" ]] && break
        texts=""
    done
    while IFS= read -r text; do
        if [[ -f "$text" ]]; then
            mkdir -p "$DIST/licenses/$package"
            cp "$text" "$DIST/licenses/$package/"
        fi
    done <<< "$texts"
done
sort -o "$DIST/licenses/THIRD_PARTY.txt" "$DIST/licenses/THIRD_PARTY.txt"
cp "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$DIST/"
printf '[Paths]\nPlugins = .\n' > "$DIST/qt.conf"

# No debug symbols in what is shipped
find "$DIST" \( -name "*.dll" -o -name "*.exe" \) -exec "$STRIP" --strip-unneeded {} +

rm -f "$ZIP"
(cd "$OUTPUT" && zip -qr "$ZIP" xtty-windows-x64)
echo "bundle_windows: $ZIP ($(du -h "$ZIP" | cut -f1))"

# Installer: the same files, LZMA solid
if [[ "$INSTALLER" -eq 1 ]]; then
    VERSION="$(sed -n 's/^project(${TARGET} VERSION \([0-9.]*\) .*/\1/p' "$ROOT/CMakeLists.txt")"
    [[ -n "$VERSION" ]] || die "version not found in CMakeLists.txt"
    # shellcheck disable=SC2086 # MAKENSIS may be a command with its arguments (a wrapper)
    # What the uninstaller removes: these files only, then the folders left empty (the deepest first)
    FILES="$OUTPUT/xtty-uninstall.nsh"
    {
        (cd "$DIST" && find . ! -type d -printf '%P\n' | sort) | sed 's/\$/$$/g; s|/|\\|g; s/.*/Delete "$INSTDIR\\&"/'
        (cd "$DIST" && find . -mindepth 1 -type d -printf '%P\n' | sort -r) | sed 's/\$/$$/g; s|/|\\|g; s/.*/RMDir "$INSTDIR\\&"/'
    } > "$FILES"
    $MAKENSIS -V2 -DVERSION="$VERSION" -DSOURCE="$DIST" -DFILES="$FILES" -DOUTFILE="$SETUP" "$ROOT/packaging/windows/xtty.nsi"
    echo "bundle_windows: $SETUP ($(du -h "$SETUP" | cut -f1))"
fi
