# mathffplib: the port's mathffp.library

The C FFP of [`tools/lib/ffp`](../lib/ffp/ffp.h), which gives every result
and condition code of the Kickstart ROM's `mathffp.library` 40.1 on the
reference data `tests/data/ffp-rom-reference.bin`
([`tools/ffpref`](../ffpref/README.md)), built for the 68000 as an Amiga
shared library. Every host compile of the tests under volamos loads it in
place of volamos' built-in mathffp, whose results differ from the ROM's
(`tools/lib/volamos`, `--libs-dir`), so that a Float value the compiler
computes through mathffp is the same under volamos as in the emulator
(OpenSpec change `constant-fold-pass-values`, design D4; spec
`testing/host-compile`). The compiler `blitz2-compiler` keeps calling the
mathffp of the system it runs on; nothing of this is linked into it.

## Build

A target of the `amiga` preset (`CMakeLists.txt` here, part of ALL):
`build/<preset>/tools/mathffplib/libs/mathffp.library`, the directory the
host side's `VOLAMOS_LIBS_DIR` names. `-Os`, no C runtime
(`-nostartfiles -nostdlib`), libgcc for the 32-bit division and the
64-bit multiplication of the 68000; 4,012 bytes (one code hunk of 2,912
bytes). After the link `hunkcheck start` checks the first bytes: `moveq
#-1,d0; rts` (run as a program it ends) and the resident tag's match word
at +4; a library that fails it does not count as built.

## The library

* Resident tag: `RTF_AUTOINIT`, `NT_LIBRARY`, version 40, name
  `mathffp.library`, id string `mathffp 40.1 (7.12.2026) bb2-c port: ...`;
  the base is a plain `struct Library` (revision 1).
* Vectors: Open, Close, Expunge (never expunges: the library holds no
  memory of its own), Reserved, then mathffp's twelve functions at their
  LVOs with mathffp's registers (NDK `mathffp_lib.sfd`):

  | LVO | Function | Registers | Result |
  |---:|---|---|---|
  | -30 | SPFix | d0 | d0 whole number |
  | -36 | SPFlt | d0 | d0 |
  | -42 | SPCmp | d1, d0 | d0 1/0/-1 (d1 against d0) |
  | -48 | SPTst | d1 | d0 1/0/-1 |
  | -54 | SPAbs | d0 | d0 |
  | -60 | SPNeg | d0 | d0 |
  | -66 | SPAdd | d1, d0 | d0 = d1 + d0 |
  | -72 | SPSub | d1, d0 | d0 = d0 - d1 |
  | -78 | SPMul | d1, d0 | d0 = d1 * d0 |
  | -84 | SPDiv | d1, d0 | d0 = d0 / d1 |
  | -90 | SPFloor | d0 | d0 |
  | -96 | SPCeil | d0 | d0 |

  Each returns the ROM's condition codes N, Z, V, C (X clear); d1, a0 and
  a1 are scratch, the other registers are kept. A division by 0, where
  the ROM traps, gives the overflow (`$FFFFFF7F` with the quotient's
  sign, V set).

Each vector is a stub in assembler: it pushes the registers as C
arguments, calls the C function (the result in d0, the condition codes
in d1) and sets the CCR from d1 (`mathffplib.c`).

## Checks

The C source is the host-tested FFP (`tools/tests/test_ffp.cpp`: every
reference result and condition code). The library itself is checked by
the test `ffp_library` (`ffpref check-library`, `tools/ffpref/README.md`,
"Checking the port's library"): the generator `ffpgen` loads this file
itself and its 45,023 lines, results and condition codes, equal the
reference data, under volamos or, without it, in the emulator; the test
`ffp_library_broken` shows that another file is refused. The tests of the
host compiles: `volamos` (the argument, the missing library;
`tools/tests/test_volamos.cpp`).
