#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
rev=9699ee87c7751a0ac78571cc2ee8e9862e6cc707
src="$root/vendor/FabGL2"
command -v idf.py >/dev/null || { echo 'Activate ESP-IDF v6.1.1 first.' >&2; exit 1; }
if [ -e "$src" ]; then echo 'Use a fresh checkout; vendor/FabGL2 already exists.' >&2; exit 1; fi
mkdir -p "$root/vendor"
git clone https://github.com/fdivitto/FabGL2.git "$src"
git -C "$src" checkout --detach "$rev"
git -C "$src" apply --check "$root/patches/0001-vega-i-reference.patch"
git -C "$src" apply "$root/patches/0001-vega-i-reference.patch"
app="$src/apps/Emulators/PCEmulator"
cp "$root/config/sdkconfig.esp32" "$app/sdkconfig"
(cd "$app" && idf.py -B "$root/build" build)
