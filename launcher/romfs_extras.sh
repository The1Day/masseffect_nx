#!/bin/sh
# Optional port-owned ROMFS resources.
# Sourced by android32's launcher/build.sh with HERE, PORT and ROMFS set.
set -eu

# No copyrighted game data or third-party font binaries are bundled here.
# Add only resources whose redistribution terms are documented and approved.
mkdir -p "$ROMFS"
