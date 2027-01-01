#!/bin/bash
set -euo pipefail
job="${1:?Path to P1 build job}"
cd "$job"
python3 - <<'PY'
from pathlib import Path
import subprocess
args=['qemu-system-aarch64','-M','raspi3ap','-kernel','probe/kernel8.img','-display','none','-serial','stdio','-monitor','none']
p=subprocess.Popen(args,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
try: out,_=p.communicate(timeout=15)
except subprocess.TimeoutExpired:
    p.terminate(); out,_=p.communicate(timeout=5)
Path('p1-proxy.log').write_bytes(out)
print(out.decode(errors='replace'))
assert b'P1 TINY386 BARE-METAL INTEGER PASS' in out
assert b'CR0=80000001 CR3=00009000' in out
print('P1_PROXY_PASS')
PY
