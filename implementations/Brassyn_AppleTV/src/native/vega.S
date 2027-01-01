/* SPDX-License-Identifier: GPL-3.0-only */
.section .text,"ax",@progbits
.code32
/* Relocated, no dependencies on overwritten image or old stack.
 * ESI points to { verified source, size, original boot-args address }. */
.global hb_vega_start,hb_vega_end
hb_vega_start:
    cli
    cld
    movl %esi,%ebp
    movl 0(%ebp),%esi
    movl 4(%ebp),%ecx
    movl $0x00100000,%edi
    rep movsb
    movl 8(%ebp),%eax
    movl 4(%ebp),%edx
    movl %edx,1080(%eax)
    movl $0x00101000,%edx
    jmp *%edx
hb_vega_end:
/* NTATV PE-file segment is already laid out in the on-disk Mach-O.
 * ESI -> source, bytes, vmaddr, vmsize, EIP, bootargs.
 * No storage access; the QEMU harness stops before executing FreeLoader. */
.global hb_ntatv_start,hb_ntatv_end
hb_ntatv_start:
    cli
    cld
    movl %esi,%ebp
    movl 0(%ebp),%esi
    movl 4(%ebp),%ecx
    movl 8(%ebp),%edi
    rep movsb
    movl 12(%ebp),%ecx
    subl 4(%ebp),%ecx
    xorl %eax,%eax
    rep stosb
    movl 20(%ebp),%eax
    movl 8(%ebp),%edx
    movl %edx,1076(%eax)
    movl 12(%ebp),%edx
    movl %edx,1080(%eax)
    jmp *16(%ebp)
hb_ntatv_end:
.section .note.GNU-stack,"",@progbits
