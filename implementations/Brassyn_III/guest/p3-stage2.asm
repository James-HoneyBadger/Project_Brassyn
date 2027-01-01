; SPDX-License-Identifier: GPL-3.0-or-later
; Original synthetic x86 test sector: no Microsoft or third-party guest code.
; Requires a BIOS boot, checks ring-0 protected mode + 4 KiB paging + CPUID.
bits 16
org 0x8000
start:
    cli
    xor ax,ax
    mov ds,ax
    mov ss,ax
    mov sp,0x7000
    in al,0x92
    or al,2
    and al,0xfe
    out 0x92,al
    lgdt [gdtptr]
    mov eax,cr0
    or eax,1
    mov cr0,eax
    jmp 8:pm
bits 32
pm:
    mov ax,16
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov esp,0x7000
    cld
    xor eax,eax
    mov edi,0x9000
    mov ecx,1024
    rep stosd
    mov dword [0x9000],0xa003
    mov edi,0xa000
    mov eax,3
    mov ecx,1024
.pte:
    stosd
    add eax,4096
    loop .pte
    mov eax,0x9000
    mov cr3,eax
    mov eax,cr0
    or eax,0x80000000
    mov cr0,eax
    jmp short .paging
.paging:
    mov dword [0xb000],0xb3a55eed
    cmp dword [0xb000],0xb3a55eed
    jne fail
    mov eax,1
    cpuid
    and edx,0x07000001
    cmp edx,0x07000001
    jne fail
    mov al,1
    out 0xf5,al
    fninit
    fld1
    fld1
    faddp st1,st0
    fistp dword [0xb004]
    cmp dword [0xb004],2
    jne fail
    mov al,2
    out 0xf5,al
    fld dword [four]
    fsqrt
    fistp dword [0xb004]
    cmp dword [0xb004],2
    jne fail
    mov al,3
    out 0xf5,al
    movss xmm0,[single]
    addss xmm0,xmm0
    movss [0xb00c],xmm0
    cmp dword [0xb00c],0x40400000
    jne fail
    mov al,4
    out 0xf5,al
    movsd xmm1,[double]
    addsd xmm1,xmm1
    movsd [0xb018],xmm1
    cmp dword [0xb01c],0x40080000
    jne fail
    cmp dword [0xb018],0
    jne fail
    mov al,5
    out 0xf5,al
    fxsave [0xc000]
    xorps xmm0,xmm0
    fxrstor [0xc000]
    movss [0xb00c],xmm0
    cmp dword [0xb00c],0x40400000
    jne fail

    ; ATA PIO: write a complete scratch sector, then read it back.
    mov al,6
    out 0xf5,al
    mov edi,0xd000
    mov eax,0x33424850
    mov ecx,128
    rep stosd
    call select_scratch
    mov al,0x30
    out dx,al
    call wait_drq
    mov dx,0x1f0
    mov esi,0xd000
    mov ecx,256
    rep outsw
    call select_scratch
    mov al,0x20
    out dx,al
    call wait_drq
    mov dx,0x1f0
    mov edi,0xe000
    mov ecx,256
    rep insw
    mov esi,0xd000
    mov edi,0xe000
    mov ecx,128
    repe cmpsd
    jne fail
    mov esi,success
    call puts
    mov al,0x10
    jmp finish
fail:
    mov al,0x11
finish:
    mov dx,0xf4
    out dx,al
    cli
    hlt
    jmp $
select_scratch:
    mov dx,0x1f2
    mov al,1
    out dx,al
    inc dx
    mov al,3
    out dx,al
    inc dx
    xor al,al
    out dx,al
    inc dx
    out dx,al
    inc dx
    mov al,0xe0
    out dx,al
    inc dx
    ret
wait_drq:
    mov ecx,0xffff
.poll:
    in al,dx
    test al,1
    jnz fail
    test al,0x80
    jnz .again
    test al,8
    jnz .ready
.again:
    loop .poll
    jmp fail
.ready:
    ret
puts:
    lodsb
    test al,al
    jz .done
    mov bl,al
.wait:
    mov dx,0x3fd
    in al,dx
    test al,0x20
    jz .wait
    mov dx,0x3f8
    mov al,bl
    out dx,al
    jmp puts
.done:
    ret
align 8
gdt:
    dq 0
    dq 0x00cf9a000000ffff
    dq 0x00cf92000000ffff
gdtptr:
    dw gdtptr-gdt-1
    dd gdt
success db "P3 BIOS ATA SD WRITE READBACK FPU PASS",13,10,0
four dd 0x40800000
single dd 0x3fc00000
double dq 0x3ff8000000000000

times 1022-($-$$) db 0
dw 0xaa55
