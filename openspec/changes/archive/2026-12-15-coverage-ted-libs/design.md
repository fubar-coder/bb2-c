# Design

## Context

- The coverage configuration (preset `amiga-cov`, test preset
  `coverage`) and the tools `covmap`/`covsel` exist: the compilers record
  called functions in a bitmap (`shared/cov/`), the runners collect the
  files of `TEST:cov` per test, `covmap` writes one lcov tracefile per
  test and `covsel` selects tests for a `git diff`. Their design is in
  the archived change `test-coverage`.
- `tools/covsel/rules.txt` selects every emulator test for a change of
  `libs/` and of TED's Amiga side, because neither is measured.
- **TED** has no libnix startup and is base-relative (data + bss below
  64 KB). `--coverage` adds counters and file names to data/bss.
- **Blitz libraries** are one hunk each (`libs/blitzlib.ld`,
  `-ffixed-a3/a4/a5`, freestanding). blitz2 copies a used library as a
  whole into the program (`asmlibs.c` `uselib3`); `libs_tests` loads
  library files itself.
- A study of 2026-11-05 found that `debuglib.c` has an inline asm that
  conflicts with the instrumentation (`debuglib.c:502`).

## Goals / Non-Goals

**Goals:**
- Line and branch coverage of TED and the Blitz libraries in the
  coverage configuration, as lcov tracefiles per test.
- Changes of `programs/ted/` and `libs/` select tests by coverage.
- No change to the normal configuration or to any result.

**Non-Goals:**
- Coverage of the Blitz source of compiled programs (change
  `blitz-coverage`).
- Replacing the full runs as acceptance.

## Decisions

### D1 gcov for TED
TED is compiled with `--coverage` and `-fprofile-dir`/
`-fprofile-prefix-path`, so that the `.gcda` names are flat names in
`TEST:cov`. TED's quit path calls the freestanding
`__gcov_info_to_gcda()` with own write callbacks (dos.library) for the
`gcov_info` objects of its sources, found through a table kept by the
linker script. If the data and bss growth breaks TED's base-relative
64 KB, the coverage configuration builds TED without baserel; its byte
checks against the reference (`checkdata`) are skipped only there.

### D2 gcov for the Blitz libraries, after a spike
Each library is compiled with `--coverage` and keeps a table of its
`gcov_info` objects behind a magic marker in its single hunk. First a
spike: whether the pointers inside the gcov data (counters, file names)
are relocated when blitz2 copies a library into a program and when
`libs_tests` loads it. If not, the libraries fall back to the function
bitmap of the compilers' coverage variant.
- `libs_tests` finds the markers in the loaded libraries and writes
  their `.gcda`.
- In compiled programs a coverage library's finit routine finds the
  markers and writes the `.gcda`; a compiler option of the coverage
  configuration links it into every program.
- `debuglib.c` stays out of the instrumentation.

### D3 Several runs in one session
Each run writes its own `.gcda` set (the freestanding writer does not
merge); the host merges them with `m68k-amigaos-gcov-tool merge` before
`covmap` reads them with the coverage build's `.gcno`.

### D4 Selection
Once TED and the libraries have tracefiles, the rules of
`tools/covsel/rules.txt` that select every emulator test for
`programs/ted/` and `libs/` are replaced by selection through the map.
Files of those directories that no tracefile names (data, headers) keep
their rules.

## Risks / Trade-offs

- [The gcov data are not relocated in a copied library] → The spike
  comes first; the fallback is the function bitmap, which needs no
  pointers.
- [The instrumentation changes register use of library routines that
  rely on gcc's register choice (see #1015)] → The coverage
  configuration's library tests run the register checks of
  `libs_emulator` as well.
- [TED without baserel behaves differently] → Only in the coverage
  configuration; `ted_ab` runs there as well.

## Findings (implementation, 2026-12-14)

### Spike (task 1.1): the gcov data are relocated
A library compiled with `--coverage -fprofile-info-section` keeps its
gcov data (the `gcov_info` objects, their function records, the file
name, the counters) in its one hunk, and every pointer in it is a
HUNK_RELOC32 entry of the library file: linked once at 0 and once at
$10000, every long that moved with the base has a relocation, and no
relocation points elsewhere (`banklib`, 183 relocations, none missing).
The pointers lie before the error check area and are small offsets (no
bit 15 in their high word, so no relocation is taken for a tokejsr), so
`uselib3a` (blitz2, `asmlibs.c`) applies them when it copies the
library into a program, as LoadSeg (`libtest.c`) and the loader of
`sysload.h` do. The fallback of D2 (the function bitmap) is not needed.

### What the implementation changes in the design
- **Stream files instead of flat `.gcda` names (D1, D3).** Every run
  writes one stream (`__gcov_info_to_gcda` with
  `__gcov_filename_to_gcfn`, gcc's freestanding format) to
  `TEST:cov/NAME-N.gcs`; the `.gcda` names inside are the objects' build
  paths. The host makes each stream into `.gcda` files of their own
  (`gcov-tool merge-stream` under a `GCOV_PREFIX`) and adds them up with
  `gcov-tool merge`, as D3 planned (`cmake/coverage-map.cmake`).
  Findings: `merge-stream` into an existing `.gcda` of these big-endian
  data replaces the counts instead of adding them (on the host's own
  data it adds), a concatenation of streams that names one file twice is
  not merged right either, and the m68k-amigaos `gcov-tool` makes no
  directories (its libgcov code has no mkdir for that target:
  `profiling:...:Skip`), so the script makes them from the names in the
  streams first.
- **The table (D2) for TED and the libraries alike.** gcc's pointers go
  to the section `.list__0gcov_2`; `shared/cov/gcovtab.c` puts a head
  (magic, its own address, the end) into `.list__0gcov_1` and a NULL into
  `.list__0gcov_3`. In TED the toolchain's `SORT_BY_NAME(.list_*)` keeps
  them in order (the names sort before libnix's lists, which end at
  `.end_of_lists`); in a library `libs/blitzlib.ld` places them after the
  constants (a rule that matches nothing in the normal configuration).
  `gcovtab.c` also has the `__gcov_merge_add` the data name (libgcov's
  would bring its file code).
- **TED (D1).** TED had libnix's startup by then (`blitz2_program`), so
  the data are written from libnix's destructor list
  (`shared/cov/gcovprog.c`), not from the quit path. The counters and
  data (about 35 KB) do not fit into ted's a4 area (54.5 KB of 61.4 KB
  used), which TED shares with the compiler's core, so the coverage
  configuration builds all programs on the compiler without `-fbaserel`
  (`BLITZ2_BASEREL`, `TED_BASEREL`; `runtheprog`'s `__saveds` only with
  it). TED's core is linked into `blitz2-compiler` too: it is measured
  there as well (`TEST:cov/blitz2-compiler-N.gcs`), so that a change of
  the core can select the tests that run it through the compiler.
- **The coverage library (D2)** is `libs/covlib`, system library 65531
  (its finit runs after memlib's and before wbstartuplib's and
  varslib's, `makefinits` goes by number), joined into
  `compilerlib.big` in the coverage configuration only; the compiler of
  that configuration uses it in every pass (`compile.c`). Its finit
  finds the program's hunk in the segment list (the CLI's module, else
  the Workbench start's) and writes every table found in it. A program
  run in the compiler's memory is in no segment list and writes nothing.
  The writer and libgcov take their arguments on the stack: in covlib
  they are compiled with `-mregparm=0` and called as `stkparm`.
- **What the instrumentation must not touch in a library.** The
  assembler routines (`BL_ASM_FUNC_`: thunks, `BLITZ_ASM_ROUTINE`) get
  `no_profile_instrument_function` (counter code in front of their text
  changed their input registers), and so do the error checks
  (`BLITZ_ERRCHK`: they keep the registers of the code around them).
  The libraries with `__entrypoint` routines (`BLITZ_ENTRYPOINT`: 2dlib,
  audiolib, bblitlib, blitlib, blitzcoplib, collslib, displaylib,
  linklistlib, palettelib, qblitlib, stencillib, stringfunclib, vallib,
  bb_blitlib, ricopperfxlib) are not instrumented for now (#1414 tracks measuring them), as debuglib: such a
  routine saves no register, and the counter code took a6 there
  (`blitzlib entrypoints` refused it). Tried and dropped: plain functions
  instead (Volume, Sound and LoopSound hand a changed a2 back and broke),
  `-ffixed-a6` (too few address registers for the inline assembler of
  fontlib and polylib, and vallib's `doval` reloads its a6 argument),
  `no_profile_instrument_function` on the routines (the instrumented
  functions inlined into them bring their counter code) and `-fno-inline`
  (inline assembler with constant operands no longer compiles). None of
  this changes the normal configuration (`BLITZLIB_GCOV` is defined only
  there).
- **A program started from the Workbench without `WBStartup`** keeps
  the WBStartup message in its process's port; a DOS call would take it
  for a packet's reply, so covlib's finit writes nothing while a message
  waits there (`regression_wbstartuplib_without_wbstartup_end`).
- **Register contracts kept by chance (risk of the design).** A library
  routine whose contract keeps more than gcc's calling convention (an
  init or finit that keeps d0/d1, ...) and that has no thunk keeps it
  only as long as gcc's code does not use the register; the counter
  code uses d0/d1. In the coverage configuration the register checks of
  `libs_emulator` find these routines (the #1015 kind of port defect,
  latent in the normal build): init/finit of riarrayslib, ribbmaplib,
  ridebuglib, ridisasmlib, rievallib, rifnslib (finit), rigfxlib,
  ripacklib, rishapezlib, rianimlib, sortlib (init), varslib (finit),
  runerrlib (finit); ridebuglib's seven RTS routines; RemapMapShape
  (rimapshapeslib); intlib's oldint; and banklib's internal AllocMem,
  whose Z flag (its result) the counter code after the call changes.

### The coverage run (2026-12-14, commit 067980675 and the working tree)
2674 tests of the preset `coverage` (with the site tests, which it
leaves out from 067980675 on). Besides the open bug-orig tests, these
fail in the coverage configuration only:
- `libs_emulator`: the register contracts above (37 cases in 14
  programs).
- `examples_a500`: "Out of Memory" on the 1 MB A500: the instrumented
  libraries are three times as large.
- `debugger_*` (10 tests): TED's Compile & Run asks "INCREASE 150% -
  RECOMPILE": the object buffer of the default settings is too small for
  the instrumented libraries.
- `bug_orig_compiler_exe_pad_word__pad_word` (reads at most 12000 bytes
  of the executable) and `bug_orig_freqlib_file_name_unbounded__long_name`
  (finds freqlib's data block by its layout): they depend on the size
  and layout of the libraries.
- `host`: its test `libs_qutofl` was stopped (all 2^32 values,
  unoptimised and instrumented; being reworked elsewhere).
- `userlib_literallib_same`, `variant_selftest_same`,
  `variant_rwe_1999_ahi`: two builds of the same library are not the same
  file there (each holds the paths of its own objects in its gcov data);
  the coverage configuration registers none of them.

Decision of 2026-12-15: the first three kinds above (and the two bug-orig
tests) do not fail the preset `coverage` any more. `libs_emulator` keeps its
coverage: its 37 register-check cases (#1413, a latent port defect, to be
fixed after the release) are listed in `libs/tests/coverage-tolerated.txt`
and not judged in this configuration (`emulator.cmake`, `TOLERATED`; a
case is taken as equal only with exactly the value named there). The preset
leaves out by name `examples_a500`, the 10 `debugger_*` tests and the two
bug-orig tests (`CMakePresets.json`, `filter.exclude.name`). The 15
libraries with `__entrypoint` routines stay unmeasured for now (#1414).
