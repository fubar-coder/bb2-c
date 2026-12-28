# The licences of the code linked into the programs (task 1.4, D9)

2026-12-14, build `build/amiga` of main `dc4dce411`, toolchain
`m68k-amigaos-gcc (AmigaDev 16.2-rc28) 16.2.1b` in
`/opt/m68k-amigaos-gcc-16.2-rc28`. The programs in the release packages
(`cmake/release/pack.cmake`, inputs `blitz2`, `ted`, `defaultdbug` on the
work disk, `blitz2-compiler` on the Extras disk and in the LHA) are read
from their link maps `build/amiga/programs/ted/ted.map`,
`build/amiga/programs/blitz2/blitz2-compiler.map` and
`build/amiga/programs/defaultdbug/defaultdbug.map` (the `LOAD` lines and
the section "Archive member included"); `blitz2` (the launcher) has no
map. The other files of the packages (`acidlibs`, `deflibs`, userlibs)
are data made from this repository's sources, not linked programs.
`tedstub-c`, a test program, is not staged.

Checked again on 2026-12-15 against the maps of the state after the removal
of AB3 mode: the same toolchain members, 31 members of the repository's
archives, `defaultdbug` still without any archive member.

## The inputs of the links

`ted` and `blitz2-compiler` have the same inputs from the toolchain
(paths shortened: `LIBNIX` = `.../m68k-amigaos/libnix/lib`, `GCCLIB` =
`.../lib/gcc/m68k-amigaos/16`):

| Input | Members linked | Origin | Licence |
|---|---|---|---|
| `LIBNIX/nbcrt0.o` | (the startup object) | libnix | public domain |
| `LIBNIX/libb/libnix13.a` | `__nocommandline.o`, `__stdiowin.o`, `allocdosobject.o`, `prgname.o` | libnix | public domain |
| `LIBNIX/libb/libnix.a` | `bcopy.o`, `__initcpp.o`, `__initlibraries.o`, `longjmp.o`, `memcpy.o`, `memset.o`, `setjmp.o`, `strcat.o`, `strcmp.o`, `strlen.o`, `strncat.o`, `strncpy.o` | libnix | public domain |
| `LIBNIX/libb/libstubs.a` | `dos.o` (the library base of `dos.library`) | libnix (its stubs) | public domain |
| `GCCLIB/libb/libgcc.a` | `_amigaos_udivmodsi4.o`, `_amigaos_udivmodsi.o`, `_amigaos_udivsi3.o`, `_amigaos_umodsi3.o`, `_ashldi3.o`, `_ashrdi3.o`, `_lshrdi3.o`, `_muldi3.o`, `_mulsi3.o` | GCC | GPL-3.0-or-later with the GCC Runtime Library Exception 3.1 |
| `LIBNIX/libb/libnix20.a`, `LIBNIX/libb/libnixmain.a`, `.../lib/libb/libamiga.a`, `GCCLIB/libb/libatomic.a` | none (searched, no member taken) | | not in the programs |

Every other input is this repository's code (GPL-3.0-or-later with
`RUNTIME-LIBRARY-EXCEPTION`): the objects of `programs/ted`,
`programs/blitz2`, `shared/edstub`, `shared/xtra`, `shared/cmdline`,
`shared/filereq`, the archives `programs/blitz2/libblitz2_core.a` and
`programs/ted/libtedcore.a` (31 members taken in `ted` and in `blitz2-compiler`: 21 of the first, 10 of the second), and the LTO
partitions `/tmp/cc*.ltrans*.o` (the link-time optimised code of those
objects).

`defaultdbug` (the C debugger module, `programs/defaultdbug`, change
`debugger-c-port`) is linked with `-nostdlib -nostartfiles`
(`programs/defaultdbug/CMakeLists.txt`) and `-lgcc`. Its map has the
`LOAD` lines of two objects (`programs/defaultdbug/src/main.c`,
`src/core/dbgcore.c`) and of `libgcc.a`, and no section "Archive member
included": the linker took no member of any archive. Every input section
of `.text`, `.data` and `.bss` in the map belongs to one of the two
objects. Both are this repository's code, so the 12164 bytes of
`defaultdbug` contain no toolchain code at all (the `memset` and `memcpy`
in its map are defined in `main.c`). `libgcc.a` is searched for the
multiply and divide helpers but supplies nothing now; should a later
change pull a member in, it is under the GCC Runtime Library Exception
like the `libgcc` members of `ted` (below), and the map would then show
it.

`blitz2` (the launcher, `programs/blitz2/launcher/`) is linked with
`-nostartfiles -nostdlib` (`programs/blitz2/CMakeLists.txt`): only
`launcher/start.c` and `launcher/launcher.c`, no toolchain library (a
helper it needed would make the link fail).

## The licences

* **libnix** (Matthias Fleischer, Gunther Nikl; the toolchain's version
  by Stefan "Bebbo" Franke and others): its repository
  (`https://franke.ms/git/bebbo/libnix`, README, section "License"):
  "This is Public Domain." The original distribution
  (`https://github.com/adtools/libnix`, `Product-Info`: ".distribution
  Public Domain"; `libnix.texi`, "Disclaimer": "This package is public
  domain. That means that you can copy, use and modify it without any
  problems"). Public domain code may be combined with GPL-3 code.
* **libgcc**: part of GCC, GPL-3.0-or-later with the GCC Runtime Library
  Exception 3.1, which allows the object code of a program compiled by
  GCC to be distributed under the program's own terms; the programs are
  GPL-3.0-or-later anyway. The `_amigaos_*` members are the toolchain's
  additions to libgcc (the m68k-amigaos port of GCC), under the same
  licence as libgcc.

No input is GPL-3-incompatible or of unclear licence.

## A note for the coordinator (not a linked object)

The programs call the AmigaOS libraries through the inline headers of
the toolchain's NDK (`ndk-include/inline/*.h`, `ndk13-include`): macros
that put the library base and the arguments into registers and jump to
the library's offset. They are compile-time interface definitions (the
function offsets and registers of the OS), not code of a linked library;
they are named here so that the user can see they were looked at. Nothing
of the NDK's link libraries (`libamiga.a`) is linked.

`defaultdbug` is not compiled from `dhandler.bb2` any more (the report of
2026-12-13 assumed that); the release stages the C module (`cmake/release.cmake`,
`release_dbug` = `$<TARGET_FILE:defaultdbug>`). `dhandler.bb2` is only
compiled by the test `dhandler_bb2_compile`.

## How the members were determined

`ted.map` and `blitz2-compiler.map` have the section "Archive member
included" (the `-Wl,-Map` of `programs/blitz2/CMakeLists.txt`); the
members above are its lines, the count of the repository's own archives
is the number of distinct `libblitz2_core.a(...)` and `libtedcore.a(...)`
entries. The toolchain members are the same as in the report of
2026-12-13. `defaultdbug.map` has no such section, which `ld` omits when
no archive member is taken. To make sure, a one-off link with the command
of `ninja -t commands programs/defaultdbug/defaultdbug` plus
`-Wl,--trace` was run into the scratchpad (the build was not changed):
`--trace` named only the two objects and `libgcc.a` as opened files and no
`libgcc.a(member.o)`, and the result was byte-identical (`cmp`) to
`build/amiga/programs/defaultdbug/defaultdbug`.

## Result

Nothing linked into any program of the release packages is
GPL-3-incompatible or of unclear licence. Open: the licence texts of the
toolchain were not re-read for this update; the statements are those of
the report of 2026-12-13 (libnix README and `Product-Info`, GCC Runtime
Library Exception 3.1), applied to unchanged member lists.
