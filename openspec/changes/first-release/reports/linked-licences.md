# The licences of the code linked into the programs (task 1.4, D9)

2026-12-13, build `build/amiga` of the worktree of `first-release`
(main `e7dca146b` plus the hdftool commits, which do not touch the
programs), toolchain `m68k-amigaos-gcc (AmigaDev 16.2-rc28) 16.2.1b` in
`/opt/m68k-amigaos-gcc-16.2-rc28`. Read from the link maps
`build/amiga/programs/ted/ted.map` and
`build/amiga/programs/blitz2/blitz2-compiler.map` (sections `LOAD` and
"Archive member included"); `blitz2` (the launcher) has no map.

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
`programs/blitz2`, `shared/edstub`, `shared/xtra`, `shared/ab3job`,
`shared/filereq`, the archives `programs/blitz2/libblitz2_core.a` and
`programs/ted/libtedcore.a` (31 members taken in `ted`), and the LTO
partitions `/tmp/cc*.ltrans*.o` (the link-time optimised code of those
objects).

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

`defaultdbug` (task 2.5) is compiled by the port's `blitz2-compiler` from
`archive/sources/dhandler-2.10/` with the port's `acidlibs` and `deflibs`
(this repository's code, GPL-3.0-or-later with the runtime exception);
no toolchain code is in it.
