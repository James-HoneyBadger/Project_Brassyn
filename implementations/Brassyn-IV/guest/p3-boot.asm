; SPDX-License-Identifier: GPL-3.0-or-later
bits 16
org 0x7c00
 cmp dl,0x80
 jne fail
 mov bx,0x8000
 mov ax,0x0201
 mov cx,2
 mov dx,0x0080
 int 0x13
 jc fail
 mov bx,0x8200
 mov ax,0x0201
 mov cx,3
 mov dx,0x0080
 int 0x13
 jc fail
 cmp word [0x83fe],0xaa55
 jne fail
 jmp 0:0x8000
fail:
 mov al,0x13
 out 0xf4,al
 hlt
 jmp $
times 510-($-$$) db 0
dw 0xaa55
