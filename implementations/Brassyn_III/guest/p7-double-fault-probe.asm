; A 32-bit task gate must deliver #DF on a faulting current stack.
bits 16
org 0x7c00
cli
xor ax,ax
mov ds,ax
mov es,ax
mov ss,ax
mov sp,0x7c00
cld
; Clear IDT, two TSSs, page directory and one page table.
mov di,0x8000
mov cx,0x2000
rep stosw
lgdt [gdtr]
lidt [idtr]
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
mov fs,ax
mov gs,ax
mov esp,0x7000
; IDT[8] = task gate, TSS selector 0x20.
mov dword [0x8040],0x00200000
mov dword [0x8044],0x00008500
; IDT[14] = 32-bit interrupt gate, valid but original stack unavailable.
mov eax,fail
and eax,0xffff
or eax,0x80000
mov [0x8070],eax
mov dword [0x8074],0x00008e00
; TSS2 state, own stack at 0x15000 and same page directory.
mov dword [0x911c],0xa000
mov dword [0x9120],handler
mov dword [0x9124],2
mov dword [0x9138],0x15000
mov dword [0x9148],16
mov dword [0x914c],8
mov dword [0x9150],16
mov dword [0x9154],16
mov dword [0x9158],16
mov dword [0x915c],16
mov word [0x9166],104
mov ax,24
ltr ax
; Identity page directory/table, except deliberately absent stack page.
mov dword [0xa000],0xb003
mov edi,0xb000
mov eax,3
mov ecx,1024
.loop:
stosd
add eax,0x1000
loop .loop
mov dword [0xb000+0x11*4],0
mov eax,0xa000
mov cr3,eax
mov eax,cr0
or eax,0x80000000
mov cr0,eax
mov esp,0x12000
push eax
jmp fail
handler:
cmp dword [esp],0
jne fail
cmp word [0x9100],24
jne fail
mov eax,cr0
test eax,8
jz fail
pushfd
pop eax
test eax,0x4000
jz fail
str ax
cmp ax,32
jne fail
mov esi,passed
jmp show
fail:
mov esi,failed
show:
mov edi,0xb8000
mov ah,7
.next:
lodsb
test al,al
jz .done
stosw
jmp .next
.done:
cli
hlt
jmp .done
align 8
gdt:
dq 0
dq 0x00cf9a000000ffff
dq 0x00cf92000000ffff
; TSS1 at 0x9000, TSS2 at 0x9100, limit 0x67.
dq 0x0000890090000067
dq 0x0000890091000067
gdtr: dw $-gdt-1
dd gdt
idtr: dw 0x7ff
dd 0x8000
passed: db 'P7 DOUBLE FAULT TASK GATE PASS',0
failed: db 'P7 DOUBLE FAULT FAIL',0
times 510-($-$$) db 0
dw 0xaa55
