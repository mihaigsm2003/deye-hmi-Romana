SECTIONS {
  . = 0x08016118;
  .text : { *(.text.panel) *(.text*) *(.rodata*) }
  /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) *(.ARM*) }
}
