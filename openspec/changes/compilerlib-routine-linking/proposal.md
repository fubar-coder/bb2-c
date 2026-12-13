# Proposal

## Why

blitz2 copies a library whole into every program that uses one of its
routines. For compilerlib (system library 64030, the port's own, embedded
in blitz2) that is 2,682 bytes (2,702 with runtime error checking) in
every program that multiplies or divides a Quick or converts a Float,
while a program calls 3 to 6 of its 28 routines: about 2 KB of the
+3.8 to +4.4 KB by which five CD programs outgrew the original
(decisions repository, `tasks/cd-size-top5-report.md`; #1330). Linking
only the used routines of a library (#1196, lever L7 of the memory
analysis) is the only lever that brings the port's library area below
the original's (`tasks/lib-size-and-linking-analysis.md`, section 3). The
user chose compilerlib as the trial of L7 instead of splitting it into
several libraries (round issues-2026-12, "2026-12-12 L6 items: answers",
(c): "OK, dann können wir das mal als Versuchsballon für L7 verwenden.").

The user's question of L7 ("Kann man aus den Blitzlibs/Hunks/Relocations
vielleicht auch Rückschlüsse ziehen über die Funktionen in den Libraries
und deren Abhängigkeiten?") is answered by that analysis: from a library
file alone only for the simple libraries, and a wrong guess is a crash
in the user's program; for the port's own libraries the build knows
every routine and its references. This change takes the routine
boundaries from the build.

## What Changes

- compilerlib is built with one section per routine group; a new host
  tool step (C, rule 6) writes a **unit table** for it,
  `compilerlib.lunits`: the ranges of the library's code that can be
  linked on their own and, from the objects' relocations, the references
  between them, with the library's number, code length and CRC-32. It is
  checked in the same build step (with tests of deliberately broken
  input). The format holds nothing only GCC can give, so that blitz2 can
  write the same table for a library assembled from BB2 source (#1372).
- blitz2 links a unit with its **closure**: the units it references,
  each once, cycles included, with the references between them relocated
  to the copies. compilerlib has no such references; a **test library**
  (`libs/tests/unitlib`, GCC output with its table written by the same
  tool) has them and proves the closure and the relocations in host
  tests (the user's answers of 2026-12-13: Q1 "F1: (b)", Q4 "F4 (b)").
  No compiler of the tree links it; relocated cross-unit code first runs
  on the 68000 with the first real library that has such references.
- A table that does not match its library (number, code length, CRC-32)
  is ignored and the library linked whole; for the embedded compilerlib
  the build refuses a mismatching pair.
- compilerlib's assembler blocks are re-cut so that a block holds only
  entries that share code (same instructions, other places in the
  library; D-052). compilerlib's library file changes (intended).
- blitz2 embeds the table beside `compilerlib.big` and links a unit of
  compilerlib at the first call of an entry in it, instead of the whole
  library at its first use. Error check routines are units of their own,
  linked only with runtime error checking (as now).
- Every other library (`acidlibs`, `deflibs`, the CD's, RWE, AmiBlitz3,
  userlibs) has no table and is linked whole, byte for byte as before.
- A direct mode line after a compile that calls a compilerlib routine the
  program did not link runs it from blitz2's resident copy, as it ran the
  program's copy before.
- **Intended change of results:** every executable that uses a compilerlib
  routine gets smaller (only the used units); its program code and data
  keep their bytes apart from the addresses into the library area. Every
  executable that uses none, and every library file except compilerlib's,
  stays byte-identical. Named with `PREV_INTENDED`; no executable may
  grow (`PREV_NOTLARGER`).
- The trial is measured: the five CD programs of cd-size-top5-report,
  `memory_a500` and the compile times of the memory test, against the
  prev build. It succeeds (the user's answer Q2, "F2: Wie empfohlen")
  when no result changes in `all`, `bug-orig` and `originals`, no
  executable is larger, each of the five programs is at least 1.3 KB
  smaller, the compile time is within noise and `memory_a500` is not
  worse.

Not in scope: a unit table for any other real library (the port's or
foreign); a unit table inside a library file or a change of the library
file format; units with token calls (`tokejsr`) into other libraries,
init/finit, max-block or `!libfin` handlers, inline (`$A000`/`$A001`)
code, or PC-relative references between units (compilerlib and the test
library have none; the table check refuses them until an extension
handles them); splitting the 48.16 division helpers off (design D2); AB3
mode (suspended; it links compilerlib too, its executables are not
checked until it is taken up again); the decision whether L7 is
extended.

## Capabilities

### New Capabilities

- `compiler/routine-linking`: which parts of a library blitz2 links into
  a program when the library carries a unit table (compilerlib; the test
  library in tests), the closure and the references between units, what
  stays whole, and what the size, runtime error checking, "make smallest
  code" and direct mode guarantee.

### Modified Capabilities

- `compiler/library-loading`: the requirement "The results do not depend
  on where the code comes from" compares with the previous blitz2 byte
  for byte without an exception; it gets "apart from the differences a
  change names as intended (`PREV_INTENDED`)" (the user's answer Q3,
  "F3: (a)").

## Impact

- `libs/compilerlib/compilerlib.c` (block re-cut), `libs/compilerlib/CMakeLists.txt`,
  `cmake/BlitzLibrary.cmake` (an option for per-routine sections and the
  unit table, off by default).
- `tools/blitzlib/` (a subcommand) and its logic in `tools/lib/`, tests in
  `tools/tests/`; `tools/blitzlib/README.md`.
- `shared/libunits.h`, `shared/libunits.c` (the table and the placement
  of a closure, used by blitz2, the tool and the host tests).
- `programs/blitz2/src/asmlibs.c` (`uselib3a`, `loadlibs`/`linklibgroup`,
  `resetlibs`, `tokecode`), `libcall.c` (`doajsr2`), `structs.h`,
  `programs/blitz2/CMakeLists.txt` (the embed and its match check).
- `libs/tests/unitlib/` (the test library, for host tests only) and its registration in
  `libs/tests/CMakeLists.txt`.
- Tests: host tests of the tool, of the table check and of the placement
  (on the built test library and on constructed tables, also with
  `HOST_SANITIZE`); BASIC tests of the model for compilerlib's routines
  alone, with runtime error checking, with "make smallest code" and in
  direct mode; the prev comparison with `PREV_INTENDED` and
  `PREV_NOTLARGER`.
- Docs: `docs/formats.md` (the `.lunits` format), `docs/structure.md` or `docs/libs/bb2-readme.md` (compilerlib's
  section), `docs/development.md` (the check), `tests/README.md` if a test
  is added there.
- Overlaps with open work: `cmake/BlitzLibrary.cmake` with #1371
  (`-mregparm=2`, in progress) and the paused `ab3-libs-variant`;
  `libcall.c` with `console-break-option` (`makelsub3`, not `doajsr2`);
  `asmlibs.c` with `compiler-function-optimizer` (the inline assembler,
  another part); `tools/blitzlib/` with `ab3-libs-variant` (another
  subcommand); `libs/tests/` with `coverage-ted-libs`. Order: design.md
  D10.
