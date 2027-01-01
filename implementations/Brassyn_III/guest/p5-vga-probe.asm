; Original VGA diagnostic, no external guest software.
bits 16
org 0x7c00
cli
xor ax,ax
mov ds,ax
mov ss,ax
mov sp,0x7c00
sti
cld
mov ax,0x0013
int 0x10
; Program bright red, green and blue at palette indexes 1,2,3.
mov dx,0x3c8
mov al,1
out dx,al
inc dx
mov si,palette
mov cx,9
rep outsb
mov ax,0xa000
mov es,ax
xor di,di
mov al,1
mov cx,21333
rep stosb
mov al,2
mov cx,21333
rep stosb
mov al,3
mov cx,21334
rep stosb
xor ax,ax
int 0x16
; Standard 640x480x16 planar mode, use hardware sequencer map mask.
mov ax,0x0012
int 0x10
mov ax,0xa000
mov es,ax
mov dx,0x3c4
mov ax,0x0f02
out dx,ax
xor di,di
mov al,0xff
mov cx,12800
rep stosb
mov ax,0x0402
out dx,ax
mov al,0xff
mov cx,12800
rep stosb
mov dx,0x3c4
mov ax,0x0202
out dx,ax
mov al,0xff
mov cx,12800
rep stosb
xor ax,ax
int 0x16
mov ax,3
int 0x10
mov si,message
next:
lodsb
test al,al
jz done
mov ah,0x0e
xor bh,bh
int 0x10
jmp next
done:
sti
hlt
jmp done
palette: db 63,0,0,0,63,0,0,0,63
message: db 'P5 VGA MODE SWITCH PASS',13,10,0
times 510-($-$$) db 0
dw 0xaa55
