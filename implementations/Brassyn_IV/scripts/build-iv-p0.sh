#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-IV}"
src="$(cd "$(dirname "$0")/.." && pwd)"
seed="${1:?Path to verified Circle source checkout}"
pin=20bc3101116de089a9a6deb6d5d909725cbf26be
[[ "$(git -C "$seed" rev-parse HEAD)" == "$pin" ]]
cd "$HB_JOB_DIR"
git clone --no-hardlinks --no-tags "$seed" circle
git -C circle checkout --detach "$pin"
(cd circle && ./configure -r 5 -p aarch64-elf- && make -C tools && make -C lib -j4)
mkdir probe
cp "$src/firmware/iv-p0/"{main.cpp,Makefile} probe/
make -C probe -j4
test -s probe/kernel_2712.img
aarch64-elf-readelf -h probe/kernel_2712.elf > ELF-header.txt
shasum -a 256 probe/kernel_2712.img > KERNEL-SHA256.txt
printf 'IV_P0_BUILD_PASS %s\n' "$HB_JOB_DIR"
