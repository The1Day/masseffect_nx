#!/bin/sh
# Apache-2.0 Droid Sans assets for the 64-bit launcher NRO.
# Sourced by android32's launcher/build.sh with HERE, PORT and ROMFS set.
set -eu

FONT_DIR="$PORT/third_party/droid-sans"
changed=0

copy_if_changed() {
    src="$1"
    dst="$2"
    if [ ! -f "$src" ]; then
        echo "missing bundled font asset: $src" >&2
        exit 1
    fi
    if ! cmp -s "$src" "$dst"; then
        cp "$src" "$dst"
        changed=1
    fi
}

mkdir -p "$ROMFS"
copy_if_changed "$FONT_DIR/DroidSans.ttf" "$ROMFS/me_DroidSans.ttf"
copy_if_changed "$FONT_DIR/DroidSans-Bold.ttf" "$ROMFS/me_DroidSans-Bold.ttf"
copy_if_changed "$FONT_DIR/DroidSansFallback.ttf" "$ROMFS/me_DroidSansFallback.ttf"
copy_if_changed "$FONT_DIR/LICENSE.txt" "$ROMFS/me_DroidSans_LICENSE.txt"
copy_if_changed "$FONT_DIR/NOTICE.md" "$ROMFS/me_DroidSans_NOTICE.md"

# launcher.mk's NRO target depends on the ELF, not arbitrary ROMFS files.
# Remove the previous NRO when any extra changes so make repacks its ROMFS.
if [ "$changed" -eq 1 ]; then
    rm -f "$HERE/meinfiltrator_nx.nro"
fi
