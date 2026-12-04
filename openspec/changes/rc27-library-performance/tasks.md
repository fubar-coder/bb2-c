# Tasks

Speed only, every value unchanged: not an original bug, no bug-orig test, no `fixed`/`fixed-orig`/`extension` key. Each step is one commit with its perf loops measured before and after (cycles per call named in the message, two runs; loops with a tolerance five runs), the budgets it makes faster tightened in the same commit (`tests/perf/budgets.txt` header), the size of the changed libraries, and its `-DPREV_INTENDED` list in `prev-intended/STEP.txt`, quoted in the message. Every step runs `ctest --preset host`, the tests of what it touched and `ctest --preset perf` in the foreground; with a prev build `ctest --preset all -R prev` shows only the named differences. Reports go to `openspec/changes/rc27-library-performance/reports/`.

## 1. Done before this change

- [x] 1.1 gcc code-generation reports in `docs/external-bugs/` (1745ae781; filed as AmigaPorts/m68k-amigaos-gcc#459 and #461). Verify: the two reports with example program and generated code.
- [x] 1.2 bfns.fnsprint with 200 calls per loop (0dd2026bb): port 205974.1/205974.0, target 125974.1, budget 208037. Verify: `ctest --preset perf -R perf_bfns` passes; no other loop reaches 65536 units (highest banim.anim5, 55539 at its target).
- [x] 1.3 NDK header tests with the size profile's options (8223f25f0). Verify: `ctest --preset host`.
- [x] 1.4 Size profile with `-freorder-blocks-algorithm=simple`, `BLITZLIB_STC_LIBRARIES` 2dlib collslib rifnslib, rianimlib on the speed profile, 23 budgets tightened, PREV_INTENDED named in the message (592525af4). Verify: `ctest --preset perf`, prev comparison with only the named differences.
- [x] 1.5 rianimlib back on the size profile (-Os, simple block layout), `banim.anim5` budget 230138 -> 252401 (fd1d346bb): the 32-bit timer showed the "three times" of 1.4 was the 16-bit wrap, -O2 gains 9 % for 204 bytes. Verify: `ctest --preset perf` (anim5 249898, anim7 97478), prev comparison with only variants/rwe-1999/userlibs/rwe/rianimlib.obj different.

## 2. Specs and docs

- [x] 2.1 The 32-bit perf timer (1292d97c1; round entry "2026-12-04 Perf timer: a 32-bit counter from both CIA-B timers"): every `tests/perf/bench/*.bas` sets timer A of CIA-B over its full range on the E clock and timer B counting its underflows, `tod` reads both (high, low, high again until stable); the results tool takes units of 10 cycles; `tests/README.md`, "The benchmark", describes it (the bchunky remark on the 16-bit limit goes). Verify: `emptylong` at 0, `ctest --preset perf` against the budgets, the originals' targets measured again (tag `orig`); a budget or target that moves is set by the budget rule and named in the commit.
- [x] 2.2 Loops shortened for the 16-bit limit (bfns 200, bchunky 4 calls per loop) checked: kept or lengthened, decided by the run time of the session (1292d97c1: both kept). Verify: the choice per loop named in the commit of 2.1 or its own.

## 3. BL_SETW/BL_SETB in the union form

- [x] 3.1 `libs/include/blitzhelp.h` and every use (28 sources): the union form; perf preset and library sizes on main before, the same after. Verify: `libs_emulator` and the library tests with unchanged expected data, `ctest --preset host`, `ctest --preset perf`; `reports/bl-setw.md` with per-loop cycles before/after and the sizes; every hot-path loop that gets slower is listed and returned to the coordinator for a decision (D-032) before the commit; `prev-intended/3.1-bl-setw.txt`. Done (ecc10593b): bgfx.green 190.4 -> 163.0/162.9 with the 32-bit timer, a plain budget 168 (167~3 before; round entry "2026-12-04 bgfx.green budget and closing #1251/#1252": the plain form, its value by the rule); the prev difference exactly the 75 files of `prev-intended/3.1-bl-setw.txt`; no hot-path loop slower from changed code (`reports/bl-setw.md`).

## 4. stringfunclib Instr

- [x] 4.1 Library cases first (empty search string, empty text, one-character search found/not found/at the start position, two and more characters, a search longer than the text, start positions 0, 1, past the end, a partial match at the end), passing on the original and the current build. Verify: `libs_emulator` stringfunclib cases, expected data unchanged for the existing cases. Done (178f5e1e5): the existing matrix of `test_instr` (6 texts, 23 find strings, 10 start positions, CaseSense On and Off) covers the cases; "O" and "OF B" added, recorded from the original.
- [x] 4.2 Instr: the empty search string checked first, a loop for a one-character search, one for two or more characters; a better algorithm only where `bstr.instr` and `bstr.instrv` show it and it is weighed by D-032 (structural). Verify: 4.1's cases, `ctest --preset perf` (`bstr.instr`, `bstr.instrv` within or below their budgets, tightened), size of stringfunclib named; `prev-intended/4.2-instr.txt`. Done (178f5e1e5): bstr.instr 2337.7 -> 2140.2, instrv 2392.7 -> 2204.7 (budgets 2165, 2230), stringfunclib.obj 4744 -> 4880 bytes.

## 5. rifnslib FNSPrint (#1251, #1252)

- [x] 5.1 Library cases for the paths the block replaces, if `libs/tests/rwe/rifnslib.c` lacks them: inks that set, clear and keep planes in one call, the 16-pixel font with text rows cut at ymin and at ymax, passing on the original and the C build. Verify: `libs_emulator` rifnslib with the new cases; existing expected data unchanged. Done: the negative-ymin regression test (ca6ffdc40) and the shared-planes block of `libs_emulator` rifnslib, expected data recorded from the original (2ec28aa2e).
- [x] 5.2 Commit 1: the visible rows of a text line computed once at its start; the 16-pixel row loop as an assembler block inline in print's character loop (design.md, decision 4). The behaviour with a negative ymin and error checks off checked against `rifnslib-negative-clip` and a negative-ymin case; if it changes, stop and report (design.md, "Risks"). Verify: `libs_emulator` rifnslib incl. the KEEPS case of FNSPrint, every `tests/bug-orig/rwe/rifnslib-*` test with its result unchanged, `ctest --preset perf -R perf_bfns` (target estimate 95000-100000, budget tightened); `prev-intended/5.2-fnsprint-rows.txt`. Done (540f1d478): bfns.fnsprint 205974.1 -> 109634.0 (old timer), rifnslib.obj 3392 -> 3708 bytes.
- [x] 5.3 Commit 2: the plane pointers sorted per line into a set list and a clear list, two `dbf` loops; allowed by the modified requirement "C first, assembler where C stays behind" (design.md, decision 4). Verify: as 5.2; bfns.fnsprint below 5.2's value (estimate 82000-87000), budget tightened; `prev-intended/5.3-fnsprint-planes.txt`. Done (2ec28aa2e, closes #1251 and #1252): 98289.0/98305.9 with the 32-bit timer (0.78 of the original), budget 99292; above the estimate because drawchar keeps the 32/48/64 pixel fonts and planes in shared memory; rifnslib.obj 3924 bytes.
- [ ] 5.4 rifnslib's profile measured again after 5.3: STC, simple and `-O2`, bfns and the size. Verify: `reports/rifnslib-profile.md` with the cycles and sizes; the choice goes to the user (round entry "2026-12-03 rifnslib: -O2 deferred, cause of the FNSPrint gap first"); a profile change is its own commit with the spec updated through `openspec-update-change` if the STC list or the speed profile changes.
- [x] 5.5 The summary comment on #1251 (round entry "2026-12-04 FNSPrint (#1251)", rule 4): posted 2026-12-04, https://github.com/fubar-coder/bb2-c/issues/1251#issuecomment-7395166926.

## 6. Remaining lines and acceptance

- [ ] 6.1 The lines over budget after groups 3 to 5 (`bgfx.blit16`, `bgfx.polyf3`, `bgfx.print5`, `bgfx.printnum`, `bgfx.green`, `bstr.sort201`, and any other) measured with two runs (five for `B~T` lines). Verify: `reports/over-budget.md` with port, budget, target and cause per line; returned to the coordinator; each line is decided then (a budget that goes up is a named decision; new work is added by `openspec-update-change`).
- [ ] 6.2 After every rebase onto a main that merged another change's `tests/perf/budgets.txt` lines (`original-products-commands`, `console-break-option`): `ctest --preset perf`. Verify: passes, or the line that fails is reported with its values.
- [ ] 6.3 Full acceptance before the push (CLAUDE.md rule 5, D-026; D-031 does not apply, many libraries change): clean rebuild without warnings, `ctest --preset all`, `bug-orig`, `originals`, `perf`. Verify: all pass, bug-orig unchanged, the prev comparison shows only the named PREV_INTENDED differences.

## Workflow follow-up

- Sync the delta specs and archive the change after 6.3, when the user has pushed.
