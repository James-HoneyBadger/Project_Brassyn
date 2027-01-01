#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$root/build"
nasm -f bin "$root/tests/vega286.asm" -o "$root/build/probe-sector.bin"
python3 - "$root/build" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); boot=(p/'probe-sector.bin').read_bytes(); assert len(boot)==512 and boot[-2:]==b'\x55\xaa'
with (p/'vega286.img').open('xb') as f:
    f.write(boot); f.truncate(1474560)
PY
