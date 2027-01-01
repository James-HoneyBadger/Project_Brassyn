#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
img=HB-Anarchy-internal-readonly.img
hash=bf3e2ca408f2d1ec8cc5f01355bd8bf30d38a6cbdfc642dabbc6e3dbf0e46d8b
[[ -f "$img" && ! -L "$img" && $(stat -f %z "$img") == 134217728 ]]
echo "$hash  $img" | shasum -a 256 -c -
diskutil list external physical
if [[ "$#" -ne 0 ]]; then [[ "$1" == --check ]]; exit; fi
read -r -p 'Expendable USB stick only. Enter whole disk ID (diskN), or Return to cancel: ' id
[[ "$id" =~ ^disk[1-9][0-9]*$ ]] || exit 1
check() {
  diskutil info -plist "/dev/$id" | python3 -c '
import plistlib,sys
d=plistlib.loads(sys.stdin.buffer.read())
n=d.get("TotalSize",d.get("Size",0))
if not (d.get("DeviceIdentifier")==sys.argv[1] and d.get("WholeDisk",d.get("Whole")) is True
 and d.get("Internal") is False and d.get("BusProtocol")=="USB"
 and d.get("RemovableMedia") is True and d.get("Writable") is True
 and d.get("VirtualOrPhysical")=="Physical" and d.get("DeviceBlockSize")==512
 and 134217728<=n<=68000000000):
 sys.exit("Refusing target. Use a removable USB stick up to 64 GB.")
print(sys.argv[1],d.get("MediaName"),n,d.get("DeviceTreePath",""))' "$id"
}
fingerprint=$(check)
echo "$fingerprint"
diskutil list "/dev/$id"
echo "WARNING: All existing data on $id will be lost."
read -r -p "Type ERASE $id to confirm: " answer
[[ "$answer" == "ERASE $id" ]] || exit 1
sudo -v
[[ "$(check)" == "$fingerprint" ]]
diskutil unmountDisk "/dev/$id"
[[ "$(check)" == "$fingerprint" ]]
echo "$hash  $img" | shasum -a 256 -c -
sudo /bin/dd if="$img" of="/dev/r$id" bs=1m
sync
diskutil unmountDisk "/dev/$id"
[[ "$(check)" == "$fingerprint" ]]
actual=$(sudo /bin/dd if="/dev/r$id" bs=1m count=128 | shasum -a 256 | awk '{print $1}')
[[ "$actual" == "$hash" ]] || { echo 'Readback failed. Do not boot.'; exit 1; }
diskutil eject "/dev/$id"
echo "Verified and ejected. Read-only catalog diagnostic only."
