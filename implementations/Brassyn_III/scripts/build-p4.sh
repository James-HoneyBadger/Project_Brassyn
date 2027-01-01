#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
circle="${1:?P3 Circle build}"
newlib="${2:?Newlib build}"
tiny="${3:?Tiny386 checkout}"
[[ "$(git -C "$circle" rev-parse HEAD)" = 20bc3101116de089a9a6deb6d5d909725cbf26be ]]
[[ "$(git -C "$tiny" rev-parse HEAD)" = 10003c36b948662e5851cff5ca448aaeea78c207 ]]
[[ "$(git -C "$newlib/newlib" rev-parse HEAD)" = 26f7004bf73c421c3fd5e5a6ccf470d05337b435 ]]
cd "$HB_JOB_DIR"
cp -R "$circle" circle
circle="$HB_JOB_DIR/circle"
make -C "$circle/lib/usb" -j4
make -C "$circle/lib/input" -j4
mkdir probe
cp "$tiny"/*.{h,def,inc} probe/
cp "$tiny"/{i386,fpu,pc,i8259,i8254,ide,vga,vgafont,i8042,misc,adlib,ne2000,i8257,sb16,pcspk,pci}.c probe/
cp -R "$src/firmware/p4/." probe/
cd probe
python3 "$src/scripts/patch-p4.py"
python3 "$src/scripts/patch-nt.py"
python3 "$src/scripts/patch-p9.py"
make CIRCLEHOME="$circle" NEWLIB="$newlib" kernel8.img -j4
printf 'P4_BUILD_PASS %s\n' "$HB_JOB_DIR"
