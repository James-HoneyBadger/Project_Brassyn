; Original BIOS EDD test: high LBA, crossing 64KiB sparse blocks, read/write.
bits 16
org 0x7c00
cli
xor ax,ax
mov ds,ax
mov es,ax
mov ss,ax
mov sp,0x7c00
sti
cld
mov [drive],dl
mov si,dap
mov ah,0x42
int 0x13
jc fail
cmp word [0x8000],0x55aa
jne fail
cmp word [0x8200],0
jne fail
; Two previously unmapped blocks; allocate on write.
mov dword [dap+8],0x0100017f
mov word [dap+2],2
mov di,0x8000
mov ax,0xbeef
mov cx,256
rep stosw
mov ax,0xcafe
mov cx,256
rep stosw
mov si,dap
mov dl,[drive]
mov ax,0x4300
int 0x13
jc fail
mov di,0x8000
xor ax,ax
mov cx,512
rep stosw
mov word [dap+2],2
mov si,dap
mov dl,[drive]
mov ah,0x42
int 0x13
jc fail
mov si,0x8000
mov cx,256
check1:
lodsw
cmp ax,0xbeef
jne fail
loop check1
mov cx,256
check2:
lodsw
cmp ax,0xcafe
jne fail
loop check2
mov si,pass
jmp print
fail:
mov si,bad
print:
lodsb
test al,al
jz stop
mov ah,0x0e
xor bh,bh
int 0x10
jmp print
stop:
sti
hlt
jmp stop
drive: db 0
align 4
dap: db 16,0
dw 2,0x8000,0
dq 0x0100007f
pass: db 'P6 SPARSE HIGH LBA READ WRITE PASS',13,10,0
bad: db 'P6 SPARSE HIGH LBA FAIL',13,10,0
times 510-($-$$) db 0
dw 0xaa55
