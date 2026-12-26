; HB Brassyn Apple TV experiment: VM-only MBR chainloader.
; Apple TV EFI uses NTATV, not this BIOS compatibility stub.
; Load the active partition's volume boot record via BIOS EDD.
bits 16
org 0x0600

start:
    cli
    xor ax,ax
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov sp,0x7c00
    cld
    mov si,0x7c00
    mov di,0x0600
    mov cx,256
    rep movsw
    jmp 0:relocated

relocated:
    sti
    mov [drive],dl
    mov si,0x0600+446
    mov cx,4
.find:
    cmp byte [si],0x80
    je .found
    add si,16
    loop .find
    jmp fail

.found:
    mov [entry],si
    mov eax,[si+8]       ; starting LBA
    mov [dap_lba],eax
    mov bx,0x55aa
    mov ah,0x41
    mov dl,[drive]
    int 0x13
    jc fail
    cmp bx,0xaa55
    jne fail
    test cx,1
    jz fail
    mov si,dap
    mov ah,0x42
    mov dl,[drive]
    int 0x13
    jc fail
    cmp word [0x7dfe],0xaa55
    jne fail
    mov dl,[drive]
    mov si,[entry]       ; DS:SI points to relocated partition entry
    jmp 0:0x7c00

fail:
    mov si,msg
.print:
    lodsb
    or al,al
    jz .halt
    mov ah,0x0e
    mov bx,7
    int 0x10
    jmp .print
.halt:
    cli
    hlt
    jmp .halt

drive db 0
entry dw 0
align 4
dap:
    db 16,0
    dw 1
    dw 0x7c00,0
dap_lba:
    dq 0
msg db "No bootable active partition",0
times 440-($-$$) db 0
