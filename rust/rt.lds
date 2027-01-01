/* The runtime's object (bin/lib/k3.py's rt): core's function sections folded into the plain ones the kernel's linker script names. */
SECTIONS
{
  .text : { *(.text .text.*) }
  .rodata : { *(.rodata .rodata.*) }
  .data : { *(.data .data.*) }
  __bug_table : { KEEP(*(__bug_table)) }
  .bss : { *(.bss .bss.*) }
}
