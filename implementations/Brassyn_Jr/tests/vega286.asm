bits 16
org 0x7c00
cli
xor ax, ax
mov ds, ax
mov es, ax
mov ss, ax
mov sp, 0x7c00
sti
cld
mov ax, 3
int 0x10
mov si, banner
.loop:
lodsb
test al, al
jz .wait
mov ah, 0x0e
mov bx, 7
int 0x10
jmp .loop
.wait:
cli
hlt
jmp .wait
banner db "VEGA I - HONEY BADGER 286 LAB", 13, 10, "BIOS floppy boot and VGA text path reached.", 13, 10, 0
times 510-($-$$) db 0
dw 0xaa55
