#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
payload="${1:?Path to verified payload build job}"
phase="${2:?P0, P1, P2, P3 or P4}"
case "$phase" in P0|P1|P2|P3) size=128m;; P4) size=1g;; *) exit 2;; esac
(cd "$payload/sd" && shasum -a 256 -c ../SD-SHA256.txt)
cd "$HB_JOB_DIR"
name="Brassyn-III-$phase"
/usr/bin/hdiutil create -size "$size" -layout MBRSPUD -fs "MS-DOS FAT32" -volname BRASSYN3 -srcfolder "$payload/sd" -format UDTO "$name"
python3 "$src/scripts/verify-fat-image.py" "$name.cdr" "$payload/SD-SHA256.txt"
mv "$name.cdr" "$name.img"
shasum -a 256 "$name.img" > IMAGE-SHA256.txt
cat IMAGE-SHA256.txt
printf "IMAGE_READY %s/%s.img\n" "$HB_JOB_DIR" "$name"
