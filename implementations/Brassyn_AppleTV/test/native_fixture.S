/* SPDX-License-Identifier: GPL-3.0-only */
/* Synthetic executable for the native Mach-O handoff, not an OS. */
.section .text.entry,"ax",@progbits
.code32
.global _start
_start:
#ifdef HB_BASIC_FIXTURE
    .byte 0xeb,0x08
    .ascii "HBBATV1G"
#endif
    cli
    cld
    cmpl $0x0f001000,%eax
    jne 1f
    cmpl $0x00100000,1076(%eax)
    jne 1f
    cmpl $12288,1080(%eax)
    jne 1f
    movl 1044(%eax),%edi
    /* The synthetic pc's PIIX3 UHCI function: require DMA disabled. */
    movl $0x80000a04,%eax
    movw $0xcf8,%dx
    outl %eax,%dx
    movw $0xcfc,%dx
    inl %dx,%eax
    testl $4,%eax
    jnz 1f
#ifdef HB_BASIC_FIXTURE
    movl $0x00424153,(%edi) /* BAS, not a BASIC interpreter */
#else
    movl $0x0056e6a1,(%edi)
#endif
1:  hlt
    jmp 1b
.section .data,"aw",@progbits
.long 0x41424344
.section .note.GNU-stack,"",@progbits
