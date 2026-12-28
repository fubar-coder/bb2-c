# Tasks

Start from main after #1371 is merged (design D10); `git merge --ff-only
main` in the worktree first. Prev build: the commit before group 1
(`-DBLITZ2_PREV=<that commit>`), kept for the whole change so that
group 5 compares with the state before the trial. The test library is
tested on the host only (the user's answer Q4, F4 (b)).

## 1. Library side: sections, re-cut, the unit table and its check

- [x] 1.1 `blitz_library(... UNITS)` in `cmake/BlitzLibrary.cmake`: `-ffunction-sections -fdata-sections` and `-Wl,-Map=NAME.map` for that library only; compilerlib uses it. Verify: clean build without warnings; `prev_results` shows only `libs/compilerlib/compilerlib.obj` (and the BigLib if compared) as different; every other library file identical.
- [x] 1.2 Re-cut compilerlib's blocks by shared code (design D2), same instructions, comments kept with their code. Verify: `objdump -d` of every entry in the old and new `compilerlib.linked` gives the same instructions (scratch diff, result in `reports/recut.md`); `libs_emulator`'s compilerlib tests (`libtest_q48` …) pass.
- [x] 1.3 `shared/libunits.h` with the `.lunits` format (number, code length, CRC-32, units, relocations; nothing GCC-only, design D3, #1372) and its reader, and `blitzlib units` (logic `tools/lib/libunits`, subcommand in `tools/blitzlib/`, README section, help test): sections and relocations from the objects, places from the map, the target unit of each relocation from its section, refusals 1 to 8 of design D4, `--report` with each entry's closure. Verify: `tools/tests/test_libunits.cpp` has one test per refusal and a good table with references, a chain and a cycle from constructed input; the help test passes; `ctest --preset host` passes.
- [x] 1.4 Run `blitzlib units` in the build step of a `UNITS` library after `blitzlib check`, output `NAME.lunits`; compilerlib's table built. Verify: the build writes `compilerlib.lunits`; a deliberately edited compilerlib (scratch only: a `bsr` into another block) leaves the library unbuilt with refusal 4.
- [x] 1.5 Docs: the `.lunits` format (`docs/formats.md`, a section of its own, naming #1372 as its second writer), compilerlib's section (`docs/libs/bb2-readme.md`) on the units, the check in `docs/development.md` ("Checks in the build"), `cmake/BlitzLibrary.cmake`'s header comment, the tool's README (the fall-through limit of the check). Verify: the texts name the option, the tool, the refusals and the tests.

## 2. The placement of a closure

- [x] 2.1 `libunits_match` (number, code length, CRC-32) and `libunits_place` in `shared/libunits.c` (design D3, D5): address first, then copy, a work list for the references, the relocated long `addr(V) + (value − start(V))`, the program relocation by callback, the `nomemleft` rule. Verify: host snitch tests on constructed tables: a single unit, a chain, a shared unit placed once, a cycle placed once, a data unit, a pointer to a unit's end, the `nomemleft` path (no copy, sizes and program relocations still counted), placing twice is a no-op; a table of other code (each of number, length, CRC wrong) does not match.
- [x] 2.2 Embed `compilerlib.lunits` beside `compilerlib.big` (`programs/blitz2/CMakeLists.txt`, `asmlibs.c` `linklibgroup`) with a match check in the embed's build step (`blitzlib units --check-match` or a subcommand of its own) and a broken-input test (a table of other code: the step fails); blitz2 attaches the table after comparing number and length (design D3); NULL for every other library; per-pass unit addresses reset in `resetlibs`. Verify: build without warnings; the broken-input test fails as expected; host tests of the core pass.
- [x] 2.3 `libunitaddr` and its use in `uselib3a`, `doajsr2` and `tokecode`, with the `internalerr` guard against placing while an expression tree is built (design D5). Verify: `ctest --preset host`; a scratch compile of a program that calls only `q48divq` contains the divisions' unit only (sizes in `reports/units-check.md`); the guard does not fire in `ctest --preset all` (if it does: stop and report).
- [x] 2.4 Direct mode (design D6): a placed unit's address, else the resident copy for a resident library whose unit closure has no relocation, else `dirliberr`. Verify: the direct mode test of 4.3.
- [x] 2.5 Comments with the reasons at the changed functions (`docs/development.md`, "Function comments and the references"; `DIFF` where the original's linking is departed from). Verify: review of the diff.

## 3. The test library

- [x] 3.1 `libs/tests/unitlib/` (design D7): the entries of the table there, built with `blitz_library(... UNITS)` (its `unitlib.lunits` written by `blitzlib units`), a library number and tokens of the test variant free in every library set (`blitzlib numbers`); in no library set and no compiler. Verify: it builds; `blitzlib units --report` lists for each entry the closure the design names (in `reports/units-check.md`).
- [x] 3.2 The broken-input test `units_pcrel_broken`: a small library in `libs/tests` with a PC-relative branch into another section, built with `UNITS`, `WILL_FAIL`. Verify: the test passes (the build step fails with refusal 4 and names the routine).
- [x] 3.3 Host test of the placement on the built `unitlib.obj` and `unitlib.lunits`: the table matches the library; every entry alone, then all in one order; the placed units are `--report`'s closure; each relocated long points into its target's copy; shared, cyclic and data units once; the error check unit of `UnitDiv` brings its helper; the `nomemleft` path. Verify: the test passes under `ctest --preset host` and with `-DHOST_SANITIZE=ON`.

## 4. Tests of the behaviour (BASIC test model)

- [x] 4.1 Per compilerlib unit a test that calls only an entry of it and checks the value (existing value tests reused where they already isolate one entry). Verify: they pass; each executable holds only its unit (the check of 2.3 on them).
- [x] 4.2 Runtime error checking: a 48.16 division and an `lqdiv` by 0 give the error as before; without runtime error checking no check unit is linked. Verify: the tests pass.
- [x] 4.3 Direct mode after a run (TED A/B case or the direct mode test form of `tests/README.md`): a program calling only `q48divq`, then a direct mode line with a Quick product with fractions; and a program without compilerlib, the same line, "Library not Available in Direct Mode". Verify: both cases give the previous blitz2's output.
- [x] 4.4 "Make smallest code" with several compilerlib units first called in an order other than the source's (a unit first called inside a later Function). Verify: passes with `BLITZ2_SIZECHECK` on.
- [x] 4.5 Each entry of compilerlib called alone at least once across 4.1 to 4.4, and each entry of the test library placed alone in 3.3. Verify: a list in `reports/units-check.md` maps each token to its test.

## 5. Integration, results and measurements

- [x] 5.1 `ctest --preset all`, `bug-orig`, `originals` with a clean rebuild, with the prev build of the commit before group 1, `PREV_NOTLARGER=ON`, `PREV_GROW` empty. Verify: only executables that call compilerlib and compilerlib's file differ; no growth; every run result the same.
- [x] 5.2 The scratch analysis of design D8 (listed executables contained compilerlib in prev, the others did not; program parts equal apart from relocated longs; units placed without a call site). Verify: `reports/prev-intended.md` holds the `PREV_INTENDED` list and the result; the commit message names it.
- [x] 5.3 The measurements of design D9 into `reports/measurements.md`: the five programs (CD libraries and port libraries), the corpus/CD totals, `memory_a500`, the compile times. Verify: every figure names its source run and commit. (The compile time from floppy was not measured: `tests/memory` has no floppy session.)
- [x] 5.4 The benchmarks of `tests/perf` that use Quick products and divisions (D-046, D-056). Verify: within their budgets in `tests/perf/budgets.txt`.
- [x] 5.5 Judge the trial by the criteria of design D9 (the user's answer Q2). Verify: `reports/measurements.md` states each criterion as met or not.

## Workflow follow-up

- The coordinator shows the result to the user; whether L7 is extended to other libraries is a new change after that.
- Sync the specs and archive only when the user asks for it.
