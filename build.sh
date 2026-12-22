#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
PREFIX="${PREFIX:-/usr/local}"
BUILD_TYPE="${BUILD_TYPE:-Release}"

usage() {
    cat <<EOF
Usage: $(basename "$0") <command> [options]

Commands:
  build                 Configure and build JustPrint in '$BUILD_DIR'
  test                  Build and run unit tests (ctest)
  install               Build and install JustPrint (default prefix: $PREFIX)
  uninstall             Remove installed JustPrint files (default prefix: $PREFIX)
  deb                   Build a .deb package via dpkg-buildpackage
  clean                 Remove the build directory ('$BUILD_DIR')
  help                  Show this help message

Options:
  --prefix <dir>        Installation prefix (default: $PREFIX)
  --build-dir <dir>     CMake build directory (default: $BUILD_DIR)
EOF
}

run_privileged() {
    local target="$1"
    shift
    if [ -w "$target" ] || [ "$(id -u)" -eq 0 ]; then
        "$@"
    elif command -v sudo >/dev/null 2>&1; then
        sudo "$@"
    else
        echo "Error: '$target' is not writable and 'sudo' is not available." >&2
        exit 1
    fi
}

refresh_desktop_caches() {
    local prefix="$1"
    local apps_dir="$prefix/share/applications"
    local icons_dir="$prefix/share/icons/hicolor"

    if command -v update-desktop-database >/dev/null 2>&1 && [ -d "$apps_dir" ]; then
        run_privileged "$apps_dir" update-desktop-database -q "$apps_dir" || true
    fi
    if command -v gtk-update-icon-cache >/dev/null 2>&1 && [ -d "$icons_dir" ]; then
        run_privileged "$icons_dir" gtk-update-icon-cache -q -t -f "$icons_dir" || true
    fi
}

cmd_build() {
    cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
    cmake --build "$BUILD_DIR" -j"$(nproc 2>/dev/null || echo 4)"
}

cmd_test() {
    cmd_build
    ctest --test-dir "$BUILD_DIR" --output-on-failure
}

cmd_install() {
    cmd_build
    if [ -e "$BUILD_DIR/install_manifest.txt" ] && [ ! -w "$BUILD_DIR/install_manifest.txt" ]; then
        rm -f "$BUILD_DIR/install_manifest.txt"
    fi
    local check_dir="$PREFIX"
    while [ ! -d "$check_dir" ] && [ "$check_dir" != "/" ]; do
        check_dir="$(dirname "$check_dir")"
    done
    run_privileged "$check_dir" cmake --install "$BUILD_DIR" --prefix "$PREFIX"
    refresh_desktop_caches "$PREFIX"
    echo "JustPrint installed to '$PREFIX'."
}

cmd_uninstall() {
    local manifest="$BUILD_DIR/install_manifest.txt"
    local removed=0

    if [ -f "$manifest" ]; then
        while IFS= read -r file; do
            [ -n "$file" ] || continue
            if [ -e "$file" ] || [ -L "$file" ]; then
                run_privileged "$(dirname "$file")" rm -f "$file"
                echo "Removed: $file"
                removed=$((removed + 1))
            fi
        done < "$manifest"
    fi

    local known_files=(
        "$PREFIX/bin/justprint"
        "$PREFIX/share/applications/org.printlin.justprint.desktop"
        "$PREFIX/share/icons/hicolor/scalable/apps/org.printlin.justprint.svg"
        "$PREFIX/share/metainfo/org.printlin.justprint.metainfo.xml"
    )
    for file in "${known_files[@]}"; do
        if [ -e "$file" ] || [ -L "$file" ]; then
            run_privileged "$(dirname "$file")" rm -f "$file"
            echo "Removed: $file"
            removed=$((removed + 1))
        fi
    done

    refresh_desktop_caches "$PREFIX"
    if [ "$removed" -eq 0 ]; then
        echo "No installed JustPrint files found under '$PREFIX'."
    else
        echo "JustPrint uninstalled ($removed file(s) removed)."
    fi
}

cmd_deb() {
    (
        cd "$ROOT_DIR"
        dpkg-buildpackage -us -uc -b
        dh clean --buildsystem=cmake
    )
}

cmd_clean() {
    rm -rf "$BUILD_DIR"
    echo "Cleaned '$BUILD_DIR'."
}

if [ $# -eq 0 ]; then
    usage
    exit 0
fi

COMMAND="$1"
shift

while [ $# -gt 0 ]; do
    case "$1" in
        --prefix)
            PREFIX="$2"
            shift 2
            ;;
        --build-dir)
            BUILD_DIR="$2"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1" >&2
            usage
            exit 1
            ;;
    esac
done

case "$COMMAND" in
    build)     cmd_build ;;
    test)      cmd_test ;;
    install)   cmd_install ;;
    uninstall) cmd_uninstall ;;
    deb)       cmd_deb ;;
    clean)     cmd_clean ;;
    help|-h|--help) usage ;;
    *)
        echo "Unknown command: $COMMAND" >&2
        usage
        exit 1
        ;;
esac
