ENTRY(_start)

SECTIONS
{
  /* ------------------------------------------------------------------
   * Code and Data sections
   * ------------------------------------------------------------------ */
  . = 0x80000000;            /* Load address for QEMU virt */
  _start = .;

  .text : ALIGN(4)
  {
    *(.init)
    *(.text*)
  }

  . = ALIGN(0x1000);
  .tohost : { *(.tohost) }

  .rodata : ALIGN(4)
  {
    *(.rodata*)
  }

  .data : ALIGN(4)
  {
    *(.data*)
  }

  .bss (NOLOAD) : ALIGN(4)
  {
    _bss_start = .;
    *(.bss*)
    *(COMMON)
    _bss_end = .;
  }

  /* ------------------------------------------------------------------
   * Define heap and stack regions
   * ------------------------------------------------------------------ */
  _end = .;                  /* End of program data (heap starts here) */
  PROVIDE(end = _end);

  /* Heap region (grows upward) */
  _heap_start = ALIGN(4K);
  _heap_size  = 0x00100000;  /* 2 MB heap */
  _heap_end   = _heap_start + _heap_size;

  /* GPPN region (grows upward) */
  _gppn_region_start = _heap_end;
  _gppn_region_size  = 0x00100000;  /* 2 MB heap */
  _gppn_region_end   = _gppn_region_start + _gppn_region_size;

  /* MSI region (grows upward) */
  _msi_region_start = _gppn_region_end;
  _msi_region_size  = 0x00100000;  /* 1 MB heap */
  _msi_region_end   = _msi_region_start + _msi_region_size;

  /* Stack region (grows downward from top of memory) */
  _stack_size = 0x00008000;  /* 16 KB stack */
  _stack_top  = 0xC0000000;  /* Example: top of 1 GB RAM */
  _stack_bottom = _stack_top - _stack_size;
}
