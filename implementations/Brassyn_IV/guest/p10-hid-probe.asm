bits 16
org 0x7c00
cli
xor ax,ax
mov ds,ax
mov ss,ax
mov sp,0x7c00
cld
; Poll the emulated controller directly. Disable interrupt delivery during probe.
mov al,0xad
call cmd
mov al,0xa7
call cmd
flush:
in al,0x64
test al,1
jz config
in al,0x60
jmp flush
config:
mov al,0x60
call cmd
mov al,0x40 ; translate keyboard scancodes, IRQs masked, ports enabled
call dat
mov al,0xa8
call cmd
mov al,0xae
call cmd
mov al,0xd4
call cmd
mov al,0xf4
call dat
.ack:
in al,0x64
test al,1
jz .ack
test al,0x20
jz .skip
in al,0x60
cmp al,0xfa
jne fail
jmp ready
.skip:
in al,0x60
jmp .ack
ready:
mov si,msg
call puts
poll:
in al,0x64
test al,1
jz poll
test al,0x20
jnz aux
in al,0x60
cmp al,0x1e ; A make
jne poll
or byte [flags],1
jmp check
aux:
in al,0x60
mov bl,[idx]
cmp bl,0
jne payload1
test al,8
jz poll
mov [hdr],al
inc byte [idx]
jmp poll
payload1:
cmp bl,1
jne payload2
mov [delta_x],al
inc byte [idx]
jmp poll
payload2:
mov byte [idx],0
or al,[delta_x]
jz button
or byte [flags],2
button:
test byte [hdr],1
jz up
or byte [flags],4
jmp check
up:
test byte [flags],4
jz check
or byte [flags],8
check:
cmp byte [flags],15
jne poll
mov si,pass
call puts
jmp halt
fail:
mov si,bad
call puts
halt:
hlt
jmp halt
cmd:
push ax
.wait:
in al,0x64
test al,2
jnz .wait
pop ax
out 0x64,al
ret
dat:
push ax
.wait:
in al,0x64
test al,2
jnz .wait
pop ax
out 0x60,al
ret
puts:
lodsb
test al,al
jz .end
mov ah,0x0e
xor bx,bx
int 0x10
jmp puts
.end:
ret
idx db 0
hdr db 0
delta_x db 0
flags db 0
msg db 'P10 HID PROBE READY',13,10,0
pass db 'P10 HUB KBD MOUSE MOVE CLICK RELEASE PASS',13,10,0
bad db 'P10 PS2 MOUSE ENABLE FAIL',13,10,0
times 510-($-$$) db 0
dw 0xaa55
