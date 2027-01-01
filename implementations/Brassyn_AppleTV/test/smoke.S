/* SPDX-License-Identifier: GPL-3.0-only */
/* Synthetic firmware for a diskless QEMU-only handoff test.
 * Not Apple firmware and not an Apple TV hardware emulator.
 */
.section .multiboot,"a",@progbits
.balign 4
.long 0x1BADB002, 0, -(0x1BADB002)

.section .text,"ax",@progbits
.code32
.global smoke_start
smoke_start:
    cli
    cld
    lgdt smoke_gdtr
    ljmp $0x08, $smoke_flat
smoke_flat:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss
    movl $smoke_stack_top, %esp

    /* Our test image lives at 192 MiB, outside all live/scratch writes.
     * The Mach-O packer maps file offsets linearly from its 1 MiB base.
     */
    movl $smoke_macho, %esi
    movl $0x00100000, %edi
    movl $(smoke_macho_end - smoke_macho), %ecx
    rep movsb
    movl $smoke_args, %esi
    movl $0x0F001000, %edi
    movl $(smoke_args_end - smoke_args), %ecx
    rep movsb
    movl $smoke_map, %esi
    movl $0x0F002000, %edi
    movl $(smoke_map_end - smoke_map), %ecx
    rep movsb
    movl $smoke_system, %esi
    movl $0x0F003000, %edi
    movl $(smoke_system_end - smoke_system), %ecx
    rep movsb
    /* Adapt SeaBIOS ACPI discovery for the EFI-only test loader.
     * Scan the BIOS ROM for a checksum-valid ACPI 1+ RSDP. The
     * EFI ACPI 2 GUID is a test compatibility alias; do not alter
     * the firmware RSDP or any tables. A missing RSDP leaves a null entry.
     */
    movl $0x000e0000, %esi
rsdp_scan:
    cmpl $0x20445352, (%esi)
    jne rsdp_next
    cmpl $0x20525450, 4(%esi)
    jne rsdp_next
    movl %esi, %edi
    xorl %eax, %eax
    movl $20, %ecx
rsdp_sum:
    addb (%edi), %al
    incl %edi
    loop rsdp_sum
    testb %al, %al
    jne rsdp_next
    cmpl $0, 16(%esi)
    je rsdp_next
    movl %esi, 0x0f003090
    movl $0x8868e871, 0x0f003080
    movl $0x11d3e4f1, 0x0f003084
    movl $0x800022bc, 0x0f003088
    movl $0x81883cc7, 0x0f00308c
    jmp rsdp_done
rsdp_next:
    addl $16, %esi
    cmpl $0x000fffe0, %esi
    jbe rsdp_scan
rsdp_done:
    movl $0x0F001000, %eax
    movl $0x00101000, %edx
    jmp *%edx

.balign 8
smoke_gdt:
    .quad 0
    .quad 0x00CF9A000000FFFF
    .quad 0x00CF92000000FFFF
smoke_gdtr:
    .word 23
    .long smoke_gdt

.section .data,"aw",@progbits
.balign 16
smoke_stack:
.space 4096, 0
smoke_stack_top:
smoke_args:
.incbin "args.bin"
smoke_args_end:
smoke_map:
.incbin "map.bin"
smoke_map_end:
smoke_system:
.incbin "system.bin"
smoke_system_end:
smoke_macho:
.incbin "macho.bin"
smoke_macho_end:
.section .note.GNU-stack,"",@progbits
