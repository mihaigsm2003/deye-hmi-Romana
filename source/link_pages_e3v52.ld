SECTIONS {
  .pages 0x080623C0 : { KEEP(*(.pages)) *(.text*) *(.rodata*) }
  /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) *(.ARM*) }
}
