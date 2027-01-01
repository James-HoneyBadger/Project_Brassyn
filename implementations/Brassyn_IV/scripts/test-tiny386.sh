#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
rev=10003c36b948662e5851cff5ca448aaeea78c207
cd "$HB_JOB_DIR"
git clone --no-checkout https://github.com/hchunhui/tiny386.git tiny386
git -C tiny386 checkout --detach "$rev"
nasm -f bin "$src/guest/nt-probe.asm" -o boot.bin
cc -O2 -DI386_ENABLE_FPU -DI386_ENABLE_MMX -DI386_ENABLE_SSE -DI386_ENABLE_SSE2 -I tiny386 "$src/tests/tiny386-probe.c" tiny386/i386.c tiny386/fpu.c -lm -o tiny386-probe
file tiny386-probe | tee engine-build.log
./tiny386-probe boot.bin | tee engine-probe.log
