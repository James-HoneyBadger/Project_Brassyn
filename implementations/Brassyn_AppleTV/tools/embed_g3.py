#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import hashlib, pathlib, sys
k,a,out=map(pathlib.Path,sys.argv[1:])
kb,ab=k.read_bytes(),a.read_bytes()
assert kb.startswith(b'\xeb\x08MVATV1G3') and len(kb)<=4*1024*1024
assert ab.startswith(b'MVAR') and len(ab)<=12*1024*1024
with out.open('w') as f:
    f.write('.section .rodata.payload,"a",@progbits\n')
    for name,p in [('g3_kernel',k),('g3_archive',a)]:
        f.write(f'.global {name}, {name}_end\n{name}:\n.incbin "{p.resolve()}"\n{name}_end:\n')
    f.write('.global g3_hashes\ng3_hashes:\n.byte '+','.join(str(n) for n in hashlib.sha256(kb).digest()+hashlib.sha256(ab).digest())+'\n.section .note.GNU-stack,"",@progbits\n')
