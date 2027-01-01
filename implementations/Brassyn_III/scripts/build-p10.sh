#!/bin/bash
set -euo pipefail
export LC_ALL=C
src=$(cd "$(dirname "$0")/.." && pwd)
for tool in git python3 make patch curl clang shasum aarch64-elf-{gcc,g++,ld,objcopy,readelf,ar} i686-elf-{gcc,cpp,ld,objcopy}; do
    command -v "$tool" >/dev/null || { echo "Missing $tool" >&2; exit 1; }
done
cd "${TMPDIR:-/tmp}"
work=$(mktemp -d "$PWD/brassyn-p10.XXXXXXXX")
echo "Workspace: $work"
cd "$work"
case "$work" in *[[:space:]]*) echo "Set TMPDIR to a path without spaces" >&2; exit 1;; esac
mkdir nl nl/build firmware bios staging
fetch() {
    git init -q "$1"
    git -C "$1" fetch -q --depth=1 "https://github.com/$2.git" "$3"
    git -C "$1" checkout -q --detach "$3"
    test "$(git -C "$1" rev-parse HEAD)" = "$3"
}
fetch nl/newlib mirror/newlib-cygwin 26f7004bf73c421c3fd5e5a6ccf470d05337b435
(
    cd nl/build
    ../newlib/configure --target=aarch64-elf --disable-multilib \
        --disable-newlib-supplied-syscalls --disable-nls --disable-gdb \
        --disable-sim --disable-werror \
        'CFLAGS_FOR_TARGET=-O2 -std=gnu17 -ffunction-sections -fdata-sections'
    make -j8 all-target-newlib
    # Match the linked Newlib members in the P10 reference map. Filesystem
    # traversal order differs between APFS and ext4 and changes link layout.
    cd aarch64-elf/newlib
    aarch64-elf-ar m libm.a \
        libm_a-{e_rem_pio2,w_atan2,exp_data,math_err,log,log_data}.o \
        libm_a-{k_rem_pio2,k_cos,k_sin,k_tan,e_atan2,pow,pow_log_data}.o \
        libm_a-{w_sqrt,s_atan,s_cos,s_frexp,s_sin,s_tan,e_sqrt}.o \
        libm_a-{s_ceil,s_fabs,s_floor,s_nearbyint,s_trunc,sf_nearbyint,s_copysign,s_scalbn}.o
    aarch64-elf-ar m libc.a \
        libc_a-{abs,atol,freer,mallocr,mlock,strtol,fclose,fflush,stdio,findfp,fwalk}.o \
        libc_a-{gmtime_r,closer,reent,impure,lseekr,readr,sbrkr,writer,syswrite,ctype_}.o
)
fetch circle rsta2/circle 20bc3101116de089a9a6deb6d5d909725cbf26be
fetch tiny hchunhui/tiny386 10003c36b948662e5851cff5ca448aaeea78c207
(
    cd circle
    ./configure -r 3 -p aarch64-elf-
    make -C tools
    make -C lib -j4
    printf '\nDEFINE += -DNO_SDHOST\n' >> Config.mk
    make -C lib/fs -j4
    make -C addon/SDCard -j4
    make -C addon/fatfs clean
    make -C addon/fatfs libfatfs.a -j4 \
        EXTRAINCLUDE="-I$work/nl/build/aarch64-elf/newlib/targ-include -I$work/nl/newlib/newlib/libc/include"
)
HB_JOB_DIR="$work/firmware" bash "$src/scripts/build-p4.sh" "$work/circle" "$work/nl" "$work/tiny"
cp firmware/probe/kernel8.img staging/
shasum -a 256 staging/kernel8.img
P10_FIXED_VERSION=1 HB_JOB_DIR="$work/bios" bash "$src/scripts/build-p4-bios.sh" "$work/tiny"
test "$(git -C bios/seabios rev-parse HEAD)" = 28aa46349b97ef0ebf742ae4fb9f9fad03578670
cp bios/seabios/out/bios.bin staging/BIOS.BIN
cp bios/seabios/out/vgabios.bin staging/VGABIOS.BIN
cp -R "$src/LICENSES" staging/
cp "$src/LICENSE" "$src/docs/UPSTREAM.md" staging/
cd staging
pi=0641c5bf25d185d5bf25d8dcafd1da6dc8fdbf68
for file in bootcode.bin start.elf fixup.dat bcm2710-rpi-zero-2-w.dtb LICENCE.broadcom COPYING.linux; do
    curl -fsSL --retry 3 "https://raw.githubusercontent.com/raspberrypi/firmware/$pi/boot/$file" -o "$file"
    test -s "$file"
done
printf 'arm_64bit=1\nkernel=kernel8.img\nkernel_address=0x80000\nenable_uart=1\ngpu_mem=64\n' > config.txt
shasum -a 256 -c "$src/scripts/p10-boot.sha256"
shasum -a 256 bootcode.bin *.elf *.dat *.dtb *.img *.BIN config.txt LICENSE LICENSES/* LICENCE.broadcom COPYING.linux UPSTREAM.md > ../SHA256SUMS
mv ../SHA256SUMS .
shasum -a 256 -c SHA256SUMS
echo '89a8e1ad92b52172c3f11d726d436ecc90f437bec09b64b5dfb3122c4df8e88e  kernel8.img' | shasum -a 256 -c -
cd ..
mv staging output
echo "P10 kernel verified: $work/output"
