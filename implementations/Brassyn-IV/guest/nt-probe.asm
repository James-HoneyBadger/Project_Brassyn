; SPDX-License-Identifier: GPL-3.0-or-later
; Original synthetic x86 test sector: no Microsoft or third-party guest code.
; Requires a BIOS boot, checks ring-0 protected mode + 4 KiB paging + CPUID.
bits 16
org 0x7c00
start:
    cli
    xor ax,ax
    mov ds,ax
    mov ss,ax
    mov sp,0x7000
    mov dx,0x3fb
    mov al,0x80
    out dx,al
    mov dx,0x3f8
    mov al,1
    out dx,al
    inc dx
    xor al,al
    out dx,al
    mov dx,0x3fb
    mov al,3
    out dx,al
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
%ifndef P1_INTEGER_ONLY
    mov eax,1
    cpuid
    test edx,1 << 24
    jz fail
    test edx,1 << 25
    jz fail
%endif
    mov esi,success
    call puts
    mov al,0x10
    jmp finish
fail:
    mov esi,failure
    call puts
    mov al,0x11
finish:
    mov dx,0xf4
    out dx,al
    cli
    hlt
    jmp $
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
%ifdef P1_INTEGER_ONLY
success db "BRASSYN III X86: PM PAGING INTEGER PASS",13,10,0
%else
success db "BRASSYN III X86: PM PAGING FXSR SSE PASS",13,10,0
%endif
failure db "BRASSYN III X86: FAIL",13,10,0
times 510-($-$$) db 0
dw 0xaa55
