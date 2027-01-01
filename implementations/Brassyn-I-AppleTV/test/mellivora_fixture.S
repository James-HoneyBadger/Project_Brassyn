/* SPDX-License-Identifier: GPL-3.0-only */
/* Synthetic guarded-entry test, not the real Mellivora kernel. */
.section .text,"ax",@progbits
.code32
.global _start
_start:
    .byte 0xeb,8
    .ascii "MVATV1G1"
    cli
    cld
    cmpl $0x31565441,%eax
    jne 1f
    cmpl $0x007f0000,%esi
    jne 1f
    cmpl %esi,%esp
    jne 1f
    cmpl $0x31565441,44(%esi)
    jne 1f
    cmpl $0x00800000,16(%esi)
    jne 1f
    cmpl $0x5241564d,0x00800000
    jne 1f
    cmpl $0,68(%esi)
    jne 1f
    movl 72(%esi),%edi
    cmpl $0x03400000,%edi
    jb 1f
    addl $0x1000,%edi
    cmpl %edi,8(%esi)
    jne 1f
    movl $0x80000a04,%eax
    movw $0xcf8,%dx
    outl %eax,%dx
    movw $0xcfc,%dx
    inl %dx,%eax
    testl $4,%eax
    jnz 1f
    movl $0x4b4f3156,68(%esi)
    movl 48(%esi),%edi
    movl $0x0000a000,(%edi)
1:  hlt
    jmp 1b
.section .note.GNU-stack,"",@progbits
