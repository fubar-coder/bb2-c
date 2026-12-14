# Proposal

## Why

The library benchmark (`tests/perf`) measures 310 loops, but many commands a game or demo calls per frame, per character or per element (the hot path of D-032) have no loop or no target of the original, so a port that is slower than the original there goes unnoticed. The two CPU loops that got a benchmark late (`bfns.fnsprint`, `banim.anim5`) were both found behind the original only then. The analysis `reports/hot-path-coverage.md` lists the gaps and ranks them.

User decision (2026-12-04, `~/.local/share/bb2-c-work/decisions/archive/2026-12-04-rc27-toolchain/decisions.md`, entry "2026-12-04 RINextAnimFrame and hot-path coverage after the rc27 work"), quoted: "Die Punkte 4-8: Wie empfohlen - allerdings nicht sofort. Nachdem das rc27-Upgrade inklusive der Korrektur der schwerwiegendsten Performance-Einbußen gemacht worden sind, soll das alles in das Handoff." The rc27 work is done (change `rc27-library-performance` archived 2026-12-04); points (4) to (8) of that entry shape this change (design.md, "Decisions by precedent").

## What Changes

Measurement only: no library, compiler or TED code changes; every result stays byte-identical.

- **Step 1 (existing bench programs, about 12 loops):** `banim.nextframe` (animlib `NextFrame` on the CD's INTRO.ANIM), `bchunky.p2c320` (richunkylib `PlanarToChunky` of 320 x 256), and in `bgfx` the loops `sblit`, `stencil`, `bblitst` (BBlit under a stencil), `blockscroll`, `copybitmap`, `showf`, `showb`, `shapespritehit`, `printq`, `printf` (Print of a Quick and of a Float). Each with a budget and the original's value as its target.
- **Step 2 (new programs for the RWE CPU loops), after step 1:** `bfx` (rifxlib, rigfxlib), `btrk` (ciatrklib, ritrackerlib), `bbomb` (blitzbomberslibtwo), `bcopfx` (ricopperfxlib), with their targets from the reference build's pass.
- **Steps 3 and 4 (breadth), after step 2:** more loops in `bdisp`, `bmisc`, `bstr`, `binput`, `bzone`, `bfns`; new programs `blist` (rilinkedlistlib, riamosfunclib) and `bpoly` (polylib). Taken into this change by the planning agent (design.md, "Decisions of the planning agent", P1); the user may cut them.
- A loop that comes out 10 % or more behind its target is reported, not fixed here (design.md, "Decisions of the user", 2).
- `tests/README.md`, "The benchmark", describes the new loops and programs.

## Not in scope

- Any optimisation of a library: a gap found here is a decision of its own (D-032, the precedent of #1251 and #1253).
- `bmapshapes` targets: the a600 values stay a comment of `budgets.txt` until #1141 is decided (point (6) of the round entry).
- Loading and unpacking loops (crunchlib, ripacklib, ilbmifflib, `DecodeILBM`, `LoadShapes`; the planned `bunpack`): not counted as hot path (point (7)).
- Compiler code (`bcode`: array access, Gosub, For with Step, Select, shifts): a compiler change of its own (point (8)).
- windowslib, fileiolib, the requesters, gadgets, menus, ARexx, serial, CD, registry and debug libraries, `VWait`, SetInt handlers (the report's "Left out on purpose").
- mathtranslib `Sin`, `Cos`, ... (the same inline call into mathtrans.library as the original; report rank 25).
- #1255 (the `lea` pattern in printlib and trackerlib): its own issue.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `testing/performance-budgets`: two new requirements: the hot-path commands of the libraries have a loop; such a loop has the original's value as its target or names the reason it has none.

## Impact

- Tests: `tests/perf/bench/banim.bas`, `bchunky.bas`, `bgfx.bas` (step 1); new `tests/perf/bench/bfx.bas`, `btrk.bas`, `bbomb.bas`, `bcopfx.bas` (step 2); `bdisp.bas`, `bmisc.bas`, `bstr.bas`, `binput.bas`, `bzone.bas`, `bfns.bas`, new `blist.bas`, `bpoly.bas` (steps 3 and 4); `tests/perf/budgets.txt`; `tests/perf/CMakeLists.txt` only where a program needs data of its own; `tests/README.md`.
- Results (rule 3): none change. The bench programs are test programs, not results; no `PREV_INTENDED`.
- Not an original bug: no bug-orig test, no `fixed`/`fixed-orig`/`extension` key, no fix workflow (rule 4 does not apply).
- Acceptance: only tests and docs change; `ctest --preset perf`, `ctest --preset host` and the targets (`perf-original`, the `@rwe` passes) per task; no full run is needed for this change alone (D-031 covers a single library; for its batches see design.md, "Decisions of the user", 3).
- Overlaps with open changes: `tests/perf/budgets.txt` with `original-products-commands` (task 4.2, `bmath` lines) and `console-break-option` (task 4.3, an NPrint line whose program is not named yet). design.md, "Overlaps".
