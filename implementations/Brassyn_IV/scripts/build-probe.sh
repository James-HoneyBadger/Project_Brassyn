#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
cd "$HB_JOB_DIR"
git clone --no-checkout https://github.com/rsta2/circle.git circle
git -C circle checkout --detach 20bc3101116de089a9a6deb6d5d909725cbf26be
cd circle
./configure -r 3 -p aarch64-elf-
make -C tools
make -C lib -j4
cd "$HB_JOB_DIR"
mkdir probe sd
cp "$src"/firmware/{main.cpp,Makefile} probe/
make -C probe -j4
cp probe/kernel8.img sd/
printf 'arm_64bit=1\nkernel=kernel8.img\nkernel_address=0x80000\nenable_uart=1\ngpu_mem=64\n' > sd/config.txt
firmware=0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68
for file in bootcode.bin start.elf fixup.dat bcm2710-rpi-zero-2-w.dtb LICENCE.broadcom COPYING.linux; do
  curl -fLsS --retry 2 "https://raw.githubusercontent.com/raspberrypi/firmware/$firmware/boot/$file" -o "sd/$file"
  test -s "sd/$file"
done
(cd sd && shasum -a 256 * > ../SD-SHA256.txt)
aarch64-elf-readelf -h probe/kernel8.elf > ELF-header.txt
printf 'P0_BUILD_PASS %s\n' "$HB_JOB_DIR"
