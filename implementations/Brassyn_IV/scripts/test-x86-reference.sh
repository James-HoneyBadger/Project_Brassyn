#!/bin/bash
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="$(cd "$(dirname "$0")/.." && pwd)"
nasm -f bin "$src/guest/nt-probe.asm" -o "$HB_JOB_DIR/boot.bin"
python3 - "$HB_JOB_DIR" <<'PY'
from pathlib import Path
import sys,subprocess
p=Path(sys.argv[1])
sector=(p/'boot.bin').read_bytes()
assert len(sector)==512 and sector[-2:]==b'\x55\xaa'
(p/'reference.img').write_bytes(sector + bytes(1474560-512))
args=['qemu-system-i386','-accel','tcg','-M','pc','-cpu','pentium3','-m','128','-drive',f'file={p}/reference.img,format=raw,if=floppy,readonly=on','-boot','a','-display','none','-serial','stdio','-monitor','none','-device','isa-debug-exit,iobase=0xf4,iosize=0x04','-no-reboot']
run=subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=30)
text=run.stdout.decode(errors='replace')
(p/'x86-reference.log').write_text(text)
print(text)
assert run.returncode==33 and 'PM PAGING FXSR SSE PASS' in text,(run.returncode,text)
print('X86_REFERENCE_PASS',p)
PY
