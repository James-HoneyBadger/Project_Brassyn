bits 16
org 0x7c00
cli
xor ax,ax
mov ds,ax
mov ss,ax
mov sp,0x7c00
sti
cld
in al,0xa1
or al,1
out 0xa1,al
mov al,0x0a
out 0x70,al
mov al,0x2f
out 0x71,al
mov al,0x0b
out 0x70,al
mov al,0x42
out 0x71,al
mov al,0x0c
out 0x70,al
in al,0x71
.wait1:
in al,0x71
test al,0x40
jz .wait1
and al,0xc0
cmp al,0xc0
jne fail
in al,0x71
test al,0xc0
jnz fail
mov al,0x0b
out 0x70,al
mov al,0x02
out 0x71,al
mov al,0x0c
out 0x70,al
.wait2:
in al,0x71
test al,0x40
jz .wait2
and al,0xc0
cmp al,0x40
jne fail
mov si,passmsg
jmp print
fail:
mov si,failmsg
print:
lodsb
test al,al
jz halt
mov ah,0x0e
xor bx,bx
int 0x10
jmp print
halt:
sti
hlt
jmp halt
passmsg db 'P9 RTC STATUS ACK PASS',13,10,0
failmsg db 'P9 RTC STATUS ACK FAIL',13,10,0
times 510-($-$$) db 0
dw 0xaa55
