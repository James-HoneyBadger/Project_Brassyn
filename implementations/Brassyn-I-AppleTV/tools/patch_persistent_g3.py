#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Apply QEMU-only disk callbacks to a disposable copy of the Apple TV G3 tree."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def edit(rel, old, new):
    p=root/rel;s=p.read_text()
    if s.count(old)!=1:raise ValueError(f"{rel}: expected one anchor: {old!r}")
    p.write_text(s.replace(old,new))
ata="kernel/ata.inc"
# All four entry points must route through the same bounded callback; no
# fallback to legacy raw ATA or RAM, no retry after error.
for label,target in [("ata_read_sectors_raw:","atv_disk_read"),("ata_write_sectors_raw:","atv_disk_write_raw"),
                     ("ata_read_sectors:","atv_disk_read"),("ata_write_sectors:","atv_disk_write")]:
    edit(ata,label+"\n",label+"\n%ifdef ATV1_PERSIST_QEMU\n        jmp "+target+"\n%endif\n")
edit(ata,"ata_init:\n","ata_init:\n%ifdef ATV1_PERSIST_QEMU\n        jmp atv_disk_setup\n%endif\n")
path=root/"Experiment/AppleTV1/boot/controlled/persistent.inc"
path.write_text("""; QEMU-only resident callback ABI. No direct hardware port access.
%ifndef ATV1_RESIDENT_G3
%error persistent build requires resident G3
%endif
%ifndef ATV1_QEMU_INPUT
%error persistent build requires QEMU input
%endif
atv_disk_setup:
        cmp dword [BOOTINFO_BASE+0xa0], 0x51544150
        jne atv1_fail
        mov eax,[BOOTINFO_BASE+0x98]
        cmp eax,0x101000
        jb atv1_fail
        cmp eax,[BOOTINFO_BASE+0x94]
        jae atv1_fail
        cmp dword [BOOTINFO_BASE+0x9c],1048576
        jne atv1_fail
        mov dword [ata_cur_dev],ATA_RAM_SLOT
        mov byte [ata_present],1
        mov dword [ata_total_sectors],1048576
        mov dword [ata_total_sectors+4],0
        ret
atv_disk_read:
        pushad
        mov ebx,edi
        xor edx,edx
        jmp atv_disk_transfer
atv_disk_write_raw:
        pushad
        mov ebx,esi
        mov edx,1
        jmp atv_disk_transfer
atv_disk_write:
        call fi_io_gate
        jc .fail
        call atv_disk_write_raw
        jc .fail
        call blk_cache_flush
        call pc_invalidate
        clc
        ret
.fail:
        stc
        ret
atv_disk_transfer:
        cmp dword [BOOTINFO_BASE+0xa0],0x51544150
        jne .bad
        test ecx,ecx
        jz .bad
        cmp eax,1048576
        jae .bad
        mov edi,eax
        add edi,ecx
        jc .bad
        cmp edi,1048576
        ja .bad
        mov edi,ecx
        shl edi,9
        add edi,ebx
        jc .bad
        push edx
        push ebx
        push ecx
        push eax
        call [BOOTINFO_BASE+0x98]
        add esp,16
        test eax,eax
        jz .bad
        popad
        clc
        ret
.bad:
        popad
        stc
        ret
""")
init="Experiment/AppleTV1/boot/controlled/init.inc"
edit(init,"        call ata_setup_live_device\n        call live_boot_init\n        jc atv1_fail\n",
"""%ifdef ATV1_PERSIST_QEMU
        call atv_disk_setup
%else
        call ata_setup_live_device
        call live_boot_init
        jc atv1_fail
%endif
""")
edit(init,"        call atv1_ram_magic\n", """%ifdef ATV1_PERSIST_QEMU
        mov ecx,1
        mov edi,hbfs_super_buf
        call ata_read_sectors
        jc atv1_fail
        mov eax,[hbfs_super_buf]
%else
        call atv1_ram_magic
%endif
""")
edit(init,"atv1_ram_magic:\n","%ifdef ATV1_PERSIST_QEMU\n%include \"Experiment/AppleTV1/boot/controlled/persistent.inc\"\n%endif\natv1_ram_magic:\n")
edit(init,'atv1_ready: db "CONTROLLED RAM BOOT READY",10,"HBFS LIVE ARCHIVE MOUNTED",10,"NO PHYSICAL DISK ACCESS",10,0','''%ifdef ATV1_PERSIST_QEMU
atv1_ready: db "QEMU DISK HBFS READY",10,"DISPOSABLE IDE PARTITION ONLY",10,0
%else
atv1_ready: db "CONTROLLED RAM BOOT READY",10,"HBFS LIVE ARCHIVE MOUNTED",10,"NO PHYSICAL DISK ACCESS",10,0
%endif''')

runtime="Experiment/AppleTV1/boot/controlled/runtime_g3.inc"
edit(runtime,'atv1_df_text: db "HBFS RAM volume: 32 MiB",10,"Free: ",0',"""%ifdef ATV1_PERSIST_QEMU
atv1_df_text: db "HBFS disk volume: 512 MiB",10,"Free: ",0
%else
atv1_df_text: db "HBFS RAM volume: 32 MiB",10,"Free: ",0
%endif""")
