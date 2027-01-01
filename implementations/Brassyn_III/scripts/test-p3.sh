#!/bin/bash
set -euo pipefail
src="$(cd "$(dirname "$0")/.." && pwd)"
payload="${1:?P3 build job}"
package="${2:?P3 raw image job}"
cd "$package"
cp Brassyn-III-P3.img proxy-test-sd.img
python3 - "$payload" <<'PY'
from pathlib import Path
import hashlib,sys,struct,subprocess
payload=Path(sys.argv[1]); disk=(payload/'p3disk.img').read_bytes()
assert len(disk)==2048 and disk[1536:]==bytes(512)
expected=hashlib.sha256(disk[:1536]+struct.pack('<I',0x33424850)*128).hexdigest()
lines=(payload/'SD-SHA256.txt').read_text().splitlines()
Path('P3-AFTER-WRITE-SHA256.txt').write_text('\n'.join(expected+'  P3DISK.IMG' if s.endswith('  P3DISK.IMG') else s for s in lines)+'\n')
for boot in (1,2):
    p=subprocess.Popen(['qemu-system-aarch64','-M','raspi3ap','-kernel',str(payload/'probe/kernel8.img'),'-drive','file=proxy-test-sd.img,if=sd,format=raw','-display','none','-serial','stdio','-monitor','none'],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    try: out,_=p.communicate(timeout=8)
    except subprocess.TimeoutExpired:
        p.terminate();out,_=p.communicate(timeout=5)
    Path(f'p3-proxy-boot{boot}.log').write_bytes(out)
    print(out.decode(errors='replace'))
    assert b'P3 TINY386 BARE-METAL SD ATA PASS' in out
    assert b'ATA reads=4 writes=1' in out
PY
python3 "$src/scripts/verify-fat-image.py" proxy-test-sd.img P3-AFTER-WRITE-SHA256.txt
shasum -a 256 -c IMAGE-SHA256.txt
