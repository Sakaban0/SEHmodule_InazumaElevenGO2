ENTRY(dispatch)
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS {
  . = 0x1000;
  .code : { KEEP(*(.entry)) *(.text*) *(.rodata*) } :code
  .data : { *(.data*) *(.sdata*) } :data
  .bss (NOLOAD) : { *(.bss*) *(COMMON) }
  . = ALIGN(8);
  end = .;
  ASSERT(end < 0x7c0000, "SEH module too large")
  /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment) *(.note*) }
}
