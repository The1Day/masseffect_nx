#!/bin/sh
# Bundled Droid Sans assets for the 64-bit launcher NRO.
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
copy_if_changed "$FONT_DIR/LICENSE.txt" "$ROMFS/me_DroidSans_LICENSE.txt"
copy_if_changed "$FONT_DIR/NOTICE.md" "$ROMFS/me_DroidSans_NOTICE.md"

# GitHub's connected file upload has a per-blob size limit. The original
# fallback TTF is kept as ordered Base64 source parts and assembled byte-for-
# byte here; the ROMFS entry is the normal binary TTF the setup code expects.
encoded_tmp="$ROMFS/.DroidSansFallback.b64.part"
fallback_tmp="$ROMFS/me_DroidSansFallback.ttf.part"
cat "$FONT_DIR"/DroidSansFallback.ttf.b64.* > "$encoded_tmp" || {
    rm -f "$encoded_tmp" "$fallback_tmp"
    echo "could not assemble Droid Sans Fallback Base64 source parts" >&2
    exit 1
}
if ! base64 -d "$encoded_tmp" > "$fallback_tmp"; then
    rm -f "$encoded_tmp" "$fallback_tmp"
    echo "could not decode Droid Sans Fallback TTF" >&2
    exit 1
fi
rm -f "$encoded_tmp"

fallback_size="$(wc -c < "$fallback_tmp" | tr -d '[:space:]')"
if [ "$fallback_size" != "3133274" ]; then
    rm -f "$fallback_tmp"
    echo "Droid Sans Fallback size mismatch: expected 3133274 bytes, got $fallback_size" >&2
    exit 1
fi
if ! cmp -s "$fallback_tmp" "$ROMFS/me_DroidSansFallback.ttf"; then
    mv "$fallback_tmp" "$ROMFS/me_DroidSansFallback.ttf"
    changed=1
else
    rm -f "$fallback_tmp"
fi

# launcher.mk's NRO target depends on the ELF, not arbitrary ROMFS files.
# Remove the previous NRO when any extra changes so make repacks its ROMFS.
if [ "$changed" -eq 1 ]; then
    rm -f "$HERE/masseffect_nx.nro"
fi
