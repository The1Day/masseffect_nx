#!/bin/sh
# Generate the donor-specific import table, then build the 32-bit NSP.
set -eu
HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
PYTHON="${PYTHON:-python3}"

if [ ! -f "$HERE/tools/imports_needed.txt" ]; then
  echo "Missing tools/imports_needed.txt; audit the donor and populate the import cache first." >&2
  exit 1
fi
if [ ! -f "$HERE/runtime/tools/gen_imports.py" ]; then
  echo "Missing android32 submodule; run: git submodule update --init --recursive" >&2
  exit 1
fi

"$PYTHON" "$HERE/runtime/tools/gen_imports.py" --port "$HERE"
exec "$HERE/runtime/tools/docker_build.sh" "$@"
