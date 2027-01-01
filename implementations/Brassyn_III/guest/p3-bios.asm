; SPDX-License-Identifier: GPL-3.0-or-later
; Minimal experimental PC ROM, read-only CHS INT 13h.
bits 16
org 0
start:
 cli
 xor ax,ax
 mov ss,ax
 mov sp,0x7000
 mov ds,ax
 mov es,ax
 mov word [0x4c],disk
 mov word [0x4e],0xf000
 mov bx,0x7c00
 mov ax,0x0201
 mov cx,1
 mov dx,0x0080
 int 0x13
 jc fail
 cmp word [0x7dfe],0xaa55
 jne fail
 jmp 0:0x7c00
fail:
 mov al,0x12
 out 0xf4,al
 hlt
 jmp $
disk:
 push bp
 mov bp,sp
 pusha
 cmp ax,0x0201
 jne .error
 cmp dx,0x0080
 jne .error
 cmp cx,1
 jb .error
 cmp cx,3
 ja .error
 mov si,cx
 dec si
 mov dx,0x1f2
 mov al,1
 out dx,al
 inc dx
 mov ax,si
 out dx,al
 inc dx
 xor ax,ax
 out dx,al
 inc dx
 out dx,al
 inc dx
 mov al,0xe0
 out dx,al
 inc dx
 mov al,0x20
 out dx,al
 mov cx,0xffff
.poll:
 in al,dx
 test al,1
 jnz .error
 test al,0x80
 jnz .again
 test al,8
 jnz .read
.again:
 loop .poll
 jmp .error
.read:
 mov di,bx
 mov dx,0x1f0
 mov cx,256
 cld
 rep insw
 and word [ss:bp+6],0xfffe
 popa
 pop bp
 iret
.error:
 or word [ss:bp+6],1
 popa
 pop bp
 iret
times 0xfff0-($-$$) db 0xff
jmp 0xf000:0
times 0x10000-($-$$) db 0xff
