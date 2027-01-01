#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
circle="${1:?Path to previously built pinned Circle tree}"
[[ "$(git -C "$circle" rev-parse HEAD)" = 20bc3101116de089a9a6deb6d5d909725cbf26be ]]
cd "$HB_JOB_DIR"
git clone --no-checkout https://github.com/hchunhui/tiny386.git tiny386
git -C tiny386 checkout --detach 10003c36b948662e5851cff5ca448aaeea78c207
mkdir probe
cp -R "$src/firmware/p1/." probe/
cp tiny386/{i386.c,i386.h,i386ins.def} probe/
nasm -DP1_INTEGER_ONLY -f bin "$src/guest/nt-probe.asm" -o boot.bin
python3 - <<'PY'
from pathlib import Path
b=Path('boot.bin').read_bytes(); assert len(b)==512 and b[-2:]==b'\x55\xaa'
Path('probe/boot-sector.h').write_text('static const unsigned char boot_sector[]={'+','.join(map(str,b))+'};\n')
PY
make -C probe CIRCLEHOME="$circle" kernel8.img -j4
aarch64-elf-readelf -h probe/kernel8.elf > ELF-header.txt
printf 'P1_BUILD_PASS %s\n' "$HB_JOB_DIR"
