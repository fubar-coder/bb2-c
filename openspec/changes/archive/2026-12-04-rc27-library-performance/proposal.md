# Proposal

## Why

With m68k-amigaos-gcc 16.2-rc27 several perf loops went over their budgets: at `-Os` the toolchain lays out the blocks with STC, the bfns benchmark held a wrapped 16-bit timer value, and code-generation idioms and a few routines (Instr, FNSPrint) cost more than they must. The follow-up work changes the optimisation profiles of the libraries, which `libs/performance` "The speed profile" does not describe (it lists only the acidlibs and says nothing about the block layout); this change keeps the specs in line with that work.

User decision (2026-12-04, `~/.local/share/bb2-c-work/decisions/rounds/rc27-toolchain/decisions.md`, entry "2026-12-04 An OpenSpec change for the rc27 performance work"): an OpenSpec change (option b), so that specs and code do not get out of sync. The other answers of the round are applied as recorded there (design.md, "Decisions by precedent").

## What Changes

Every step keeps what every command returns, draws and reports; code, sizes and cycles change. The commits made before this change are its first tasks (tasks.md, group 1).

- **Done:** the gcc code-generation reports (`docs/external-bugs/`, filed upstream); the bfns benchmark with 200 FNSPrint calls per loop, so its timer value no longer wraps (target and budget corrected); the NDK header compile tests with the size profile's options; the size profile with the simple block layout (2dlib, collslib and rifnslib keep STC), 23 budgets tightened; rianimlib on the size profile (its -O2 gained 9 %, not a factor of three, once the timer no longer wrapped).
- **BL_SETW/BL_SETB** (`libs/include/blitzhelp.h`) in the union form at every use, measured; a hot-path routine that gets slower is named and decided by D-032.
- **stringfunclib Instr:** the empty search string checked first, a loop of its own for a one-character search and one for two or more characters, the algorithm improved where the measurement shows it is worth it.
- **rifnslib FNSPrint (#1251, #1252):** the visible rows computed once per text line, the 16-pixel row loop as an assembler block inline in print's character loop (one commit); the plane pointers sorted into a set list and a clear list with two `dbf` loops (a second commit). Analysis: `reports/fnsprint-analysis.md`.
- **Afterwards:** rifnslib's optimisation profile measured again; the perf lines still over budget measured and decided; the full acceptance run before the push.

## Not in scope

- The rows of fonts 32, 48 and 64 pixels wide in assembler (they gain from the clip per line; no benchmark measures them).
- printlib on the speed profile (the round's answer: no).
- The over-budget lines `bgfx.blit16`, `bgfx.polyf3`, `bgfx.print5`, `bgfx.printnum`, `bgfx.green`, `bstr.sort201`: only measured here; any work on them is decided after the measurement and added by `openspec-update-change`.
- Any change of a value, an error check or an error message; the gcc issues themselves (upstream).

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `libs/performance`: "The speed profile" names the hot-path criterion; a new requirement states the block layout of the size profile and the libraries that keep STC.
- `testing/performance-budgets`: the benchmark measures with a 32-bit counter of both CIA-B timers (units of 10 cycles) instead of a 16-bit value of 1000-cycle units.

`libs/register-contract` is unchanged: the FNSPrint block lies inside the C entry and keeps its registers under "User-level entries keep the documented registers" (the KEEPS case of `libs/tests/rwe/rifnslib.c`).

## Impact

- Code: `cmake/BlitzLibrary.cmake`, `libs/userlibs/rwe/CMakeLists.txt` (done); `libs/include/blitzhelp.h` and the 28 library sources that use BL_SETW/BL_SETB; `libs/acidlibs/stringfunclib.c`; `libs/userlibs/rwe/rifnslib.c`.
- Tests: `tests/perf/bench/bfns.bas`, `tests/perf/budgets.txt`; `libs/tests` (stringfunclib Instr cases, rifnslib FNSPrint cases for ink and plane combinations) with unchanged expected data; the bug-orig test `rifnslib-negative-clip` and the other rifnslib bug-orig tests unchanged.
- Results (rule 3), each named with PREV_INTENDED: the library files of every library whose code changes (all `-Os` libraries for the block layout; the libraries that use BL_SETW/BL_SETB; stringfunclib; rifnslib in the RWE variants) and the executables that link them. No program output, no TED file changes.
- Docs: `tests/README.md` ("The benchmark": the 32-bit timer), the comments of the profiles in the CMake files.
- Overlaps with open changes: `tests/perf/budgets.txt` with `original-products-commands` (task 4.2) and `console-break-option` (task 4.3); `cmake/BlitzLibrary.cmake` with `ab3-libs-variant` (task 1.2, conditional) and `coverage-ted-libs` (this change's edit of it is done). Order: design.md, "Overlaps".
- Acceptance: BL_SETW/BL_SETB changes many libraries, so the batch takes the full run (`all`, `bug-orig`, `originals`, clean rebuild; D-026, D-031 does not apply).
