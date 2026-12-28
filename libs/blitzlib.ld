/* Linker script for Blitz Basic 2 libraries (see include/blitzlib.h).
   Everything goes into ONE code hunk, like a library built by Blitz2:
     header + token table      (.blitzlib.head, definition order)
     code, constants, data     (.text, .rodata, .data, .bss)
     error check routines      (.blitzlib.errchk; header field `error`;
                               .blitzlib.errchk.NAME in a library linked
                               by units, BLITZLIB_UNITS in blitzlib.h)
   The coverage configuration's table of the gcov data (.list__0gcov_*,
   shared/cov/gcovw.h) comes after the constants; a library of the normal
   configuration has none.  */
OUTPUT_FORMAT("amiga")
OUTPUT_ARCH(m68k)
SECTIONS
{
  . = 0x0;
  .text :
  {
    _blitz_tok = .;           /* base for ALibJsr placeholders (blitzlib.h) */
    KEEP(*(.blitzlib.head))
    *(.text) *(.text.*)
    *(.rodata) *(.rodata.*)
    KEEP(*(SORT_BY_NAME(.list__0gcov_*)))
    *(.data) *(.data.*)
    *(.bss) *(.bss.*) *(COMMON)
    . = ALIGN(2);
    _blitz_errchk_start = .;
    KEEP(*(.blitzlib.errchk .blitzlib.errchk.*))
    . = ALIGN(4);
  }
  /DISCARD/ : { *(.comment) *(.stab) *(.stabstr) *(.debug*) }
}
