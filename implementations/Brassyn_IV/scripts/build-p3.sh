#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
original="${1:?Circle tree}"
newlib="${2:?Newlib build}"
tiny="${3:?Tiny386 checkout}"
[[ "$(git -C "$original" rev-parse HEAD)" = 20bc3101116de089a9a6deb6d5d909725cbf26be ]]
[[ "$(git -C "$tiny" rev-parse HEAD)" = 10003c36b948662e5851cff5ca448aaeea78c207 ]]
[[ "$(git -C "$newlib/newlib" rev-parse HEAD)" = 26f7004bf73c421c3fd5e5a6ccf470d05337b435 ]]
cd "$HB_JOB_DIR"
cp -R "$original" circle
circle="$HB_JOB_DIR/circle"
# P3-specific SDHCI configuration, used by QEMU and supported by Pi hardware.
printf '\nDEFINE += -DNO_SDHOST\n' >> "$circle/Config.mk"
make -C "$circle/lib/fs" -j4
make -C "$circle/addon/SDCard" -j4
make -C "$circle/addon/fatfs" clean
make -C "$circle/addon/fatfs" libfatfs.a EXTRAINCLUDE="-I$newlib/build/aarch64-elf/newlib/targ-include -I$newlib/newlib/newlib/libc/include" -j4
mkdir -p probe
cp -R "$src/firmware/p3/." probe/
cp "$tiny"/{i386.c,i386.h,i386ins.def,fpu.c,fpu.h,simd.inc} probe/
nasm -f bin "$src/guest/p3-bios.asm" -o bios.bin
nasm -f bin "$src/guest/p3-boot.asm" -o boot.bin
nasm -f bin "$src/guest/p3-stage2.asm" -o stage2.bin
python3 - <<'PY'
from pathlib import Path
rom=Path('bios.bin').read_bytes(); disk=Path('boot.bin').read_bytes()+Path('stage2.bin').read_bytes()+bytes(512)
assert len(rom)==65536 and len(disk)==2048 and disk[510:512]==disk[1534:1536]==b'\x55\xaa'
Path('probe/p3-payload.h').write_text('static const unsigned char p3_bios[]={'+','.join(map(str,rom))+'};\n')
Path('p3disk.img').write_bytes(disk)
PY
make -C probe CIRCLEHOME="$circle" NEWLIB="$newlib" kernel8.img -j4
printf 'P3_BUILD_PASS %s\n' "$HB_JOB_DIR"
