#!/bin/sh
# Reuse the canonical Project:Brassyn SP7 source, never a physical drive.
set -eu
if [ "$#" -ne 3 ]; then
    echo "Usage: $0 INPUT_ARCHIVE_DIR SP6_BUILD_DIR OUTPUT_ISO" >&2
    exit 2
fi
root=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
case "$3" in /dev/*) echo "Only a new regular-file ISO is allowed" >&2; exit 1;; esac
if [ -e "$3" ] || [ -L "$3" ]; then
    echo "Choose a new regular-file ISO output" >&2; exit 1
fi
[ -f "$root/sp7/build-local.sh" ] || { echo "Use the unified Project:Brassyn checkout" >&2; exit 1; }
exec sh "$root/sp7/build-local.sh" "$1" "$2" "$3"
