#!/bin/sh
# Build the 64-bit NRO launcher with the runtime's shared launcher build.
set -eu
HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
LAUNCHER_DIR="$HERE" PAYLOAD=meinfiltrator_nx exec "$HERE/../runtime/launcher/build.sh" "$@"
