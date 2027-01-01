/* SPDX-License-Identifier: GPL-3.0-only */
.section .text,"ax",@progbits
.code32
.global g3_enter
g3_enter:
    cli
    cld
    lgdt g3_gdtr
    movw $0x10,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%fs
    movw %ax,%gs
    movw %ax,%ss
    movl $0x046f0000,%esp
    xorl %ebp,%ebp
    movl $0x31565441,%eax
    movl $0x046f0000,%esi
    ljmp $0x08,$0x04000000
.balign 8
g3_gdt:
    .quad 0
    .quad 0x00cf9a000000ffff
    .quad 0x00cf92000000ffff
g3_gdtr:
    .word 23
    .long g3_gdt
.section .note.GNU-stack,"",@progbits
