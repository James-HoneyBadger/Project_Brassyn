#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
tiny="${1:?Pinned Tiny386 checkout}"
[[ "$(git -C "$tiny" rev-parse HEAD)" = 10003c36b948662e5851cff5ca448aaeea78c207 ]]
cd "$HB_JOB_DIR"
git clone https://github.com/coreboot/seabios.git
cd seabios
git checkout --detach 28aa46349b97ef0ebf742ae4fb9f9fad03578670
patch -p1 < "$tiny/seabios/patch"
cp "$tiny/seabios/config" .config
make olddefconfig CROSS_PREFIX=i686-elf- HOSTCC=clang
make -j4 CROSS_PREFIX=i686-elf- CPP=i686-elf-cpp HOSTCC=clang PYTHON=python3
test "$(wc -c < out/bios.bin)" -eq 131072
test "$(wc -c < out/vgabios.bin)" -eq 39936
printf 'P4_SEABIOS_BUILD_PASS %s\n' "$HB_JOB_DIR"
