#!/bin/sh
# Build the 32-bit NSP payload in the android32 toolchain container.
set -eu
HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
exec "$HERE/runtime/tools/docker_build.sh" "$@"
