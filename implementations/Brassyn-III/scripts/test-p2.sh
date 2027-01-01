#!/bin/bash
set -euo pipefail
cd "${1:?P2 build job}"
python3 - <<'PY'
from pathlib import Path
import subprocess
p=subprocess.Popen(['qemu-system-aarch64','-M','raspi3ap','-kernel','probe/kernel8.img','-display','none','-serial','stdio','-monitor','none'],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
try: out,_=p.communicate(timeout=10)
except subprocess.TimeoutExpired:
    p.terminate();out,_=p.communicate(timeout=5)
Path('p2-proxy.log').write_bytes(out)
print(out.decode(errors='replace'))
assert b'P2 BIOS ATA PM PAGING X87 FXSR SSE SSE2 PASS' in out
assert b'P2 TINY386 BARE-METAL BIOS ATA FPU PASS' in out
assert b'ATA reads=2' in out
assert b'x87=00000002 SSE=40400000 SSE2=40080000:00000000' in out
PY
