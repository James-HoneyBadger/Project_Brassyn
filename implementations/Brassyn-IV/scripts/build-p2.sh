#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
circle="${1:?Circle build}"
newlib="${2:?Newlib build}"
tiny="${3:?Tiny386 checkout}"
[[ "$(git -C "$circle" rev-parse HEAD)" = 20bc3101116de089a9a6deb6d5d909725cbf26be ]]
[[ "$(git -C "$tiny" rev-parse HEAD)" = 10003c36b948662e5851cff5ca448aaeea78c207 ]]
[[ "$(git -C "$newlib/newlib" rev-parse HEAD)" = 26f7004bf73c421c3fd5e5a6ccf470d05337b435 ]]
cd "$HB_JOB_DIR"
mkdir -p probe
cp -R "$src/firmware/p2/." probe/
cp "$tiny"/{i386.c,i386.h,i386ins.def,fpu.c,fpu.h,simd.inc} probe/
nasm -f bin "$src/guest/p2-bios.asm" -o bios.bin
nasm -f bin "$src/guest/p2-boot.asm" -o boot.bin
nasm -f bin "$src/guest/p2-stage2.asm" -o stage2.bin
python3 - <<'PY'
from pathlib import Path
rom=Path('bios.bin').read_bytes(); disk=Path('boot.bin').read_bytes()+Path('stage2.bin').read_bytes()
assert len(rom)==65536 and len(disk)==1024 and disk[510:512]==disk[1022:1024]==b'\x55\xaa'
Path('probe/p2-payload.h').write_text('static const unsigned char p2_bios[]={'+','.join(map(str,rom))+'};\nstatic const unsigned char p2_disk[]={'+','.join(map(str,disk))+'};\n')
PY
make -C probe CIRCLEHOME="$circle" NEWLIB="$newlib" kernel8.img -j4
printf 'P2_BUILD_PASS %s\n' "$HB_JOB_DIR"
