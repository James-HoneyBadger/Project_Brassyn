#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build the fixed-address emulator module in isolated temporary storage only.
set -eu
umask 077
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/hb-freeldr-console.XXXXXX")
printf 'Private module work directory: %s\n' "$work"
cp -R "$root/src" "$work/"
cp "$here/console.cpp" "$here/guard.cpp" "$here/link.ld" "$work/"
cd "$work"
patch -p1 <"$here/drivers.patch"
F="-m32 -march=pentium-m -Os -ffreestanding -fno-builtin -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-sse -mno-mmx -msoft-float -Wall -Wextra -Werror"
CPP="-std=c++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics -Isrc"
g++ $F $CPP -DHB_FREELDR_MODULE -c src/input.cpp -o input.o
g++ $F $CPP -DHB_BOOT_QEMU -c src/uhci.cpp -o uhci.o
g++ $F $CPP -DHB_BOOT_EHCI_QEMU -c src/ehci.cpp -o ehci.o
g++ $F $CPP -c console.cpp -o console.o
g++ $F $CPP -c guard.cpp -o guard.o
gcc $F -Datv_dma_check=original_dma_check -Datv_dma_owned=original_dma_owned -c src/bootargs.c -o bootargs.o
gcc $F -c src/runtime.c -o runtime.o
ld -m elf_i386 -T link.ld --build-id=none -o console.elf bootargs.o console.o ehci.o guard.o input.o runtime.o uhci.o
objcopy -O binary console.elf console.bin
nm console.elf | grep -E 'hb_console_|atv_image_end'
sha256sum console.bin
