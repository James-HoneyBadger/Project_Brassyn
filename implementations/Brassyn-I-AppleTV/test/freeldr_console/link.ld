OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386)
ENTRY(hb_console_hit)
SECTIONS {
  . = 0x05400000;
  .text : { *(.text .text.*) }
  .rodata : { *(.rodata .rodata.*) }
  . = ALIGN(4096);
  .data : { *(.data .data.*) *(.bss .bss.*) *(COMMON) BYTE(0) }
  atv_image_end = ALIGN(4096);
  ASSERT(atv_image_end < 0x05500000, "console module overflow")
  /DISCARD/ : { *(.eh_frame*) *(.note*) *(.comment*) }
}
