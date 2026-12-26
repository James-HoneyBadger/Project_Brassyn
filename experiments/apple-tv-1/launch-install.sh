#!/bin/bash
# Launch a private, file-backed Windows 2000 installation VM.
# Requires already prepared regular image and caller-supplied licensed ISO.
set -euo pipefail
umask 077
if [ "$#" -ne 4 ]; then
    echo "Usage: $0 INSTALL.img WINDOWS2000.iso NTATV-v1.1.iso session-directory" >&2
    exit 2
fi
image=$(realpath -e -- "$1")
winiso=$(realpath -e -- "$2")
ntatv=$(realpath -e -- "$3")
session=$(realpath -e -- "$4")
for p in "$image" "$winiso" "$ntatv"; do
    [[ -f "$p" && ! -b "$p" && "$p" != *,* ]] || { echo "Expected a regular file, no commas" >&2; exit 2; }
done
[[ "$image" == *-INSTALL.img && "$winiso" == *.iso && "$ntatv" == *.iso ]] || { echo "Use a dedicated INSTALL.img copy and ISOs" >&2; exit 2; }
[[ "$image" != "$winiso" && "$image" != "$ntatv" && "$winiso" != "$ntatv" && -d "$session" && "$session" != *,* ]]
[[ $(stat -c %s "$image") -eq 16106127360 ]] || { echo "Unexpected image size" >&2; exit 2; }
[[ $(sha256sum "$ntatv" | cut -d ' ' -f 1) == bfabc3b50b048594aa3ea0f927352767d7a5c51ed2d35da1fd2374eac82719ed ]] || {
    echo "NTATV package is not the pinned v1.1 release" >&2
    exit 2
}
[[ ! -e "$session/atv-qmp.sock" && ! -e "$session/atv-qemu.pid" ]] || { echo "Session path already in use" >&2; exit 2; }
boot_order=${HB_ATV_BOOT_ORDER:-dc}
[[ "$boot_order" == dc || "$boot_order" == c ]] || { echo "Boot order must be dc (installer) or c (hard disk)" >&2; exit 2; }
exec qemu-system-i386 -name Brassyn-ATV1-SP4 -enable-kvm -machine pc,usb=off \
    -cpu pentium3 -m 512 \
    -drive "file=$image,format=raw,if=ide,index=0" \
    -drive "file=$winiso,media=cdrom,readonly=on,if=ide,index=2" \
    -drive "file=$ntatv,media=cdrom,readonly=on,if=ide,index=3" \
    -boot "order=$boot_order" -device piix3-usb-uhci,id=uhci -vga std -nic none \
    -display none -monitor none -qmp "unix:$session/atv-qmp.sock,server=on,wait=off" \
    -pidfile "$session/atv-qemu.pid" -daemonize
