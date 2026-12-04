# Design

## Context

See proposal.md, "Why". The toolchain is m68k-amigaos-gcc 16.2-rc27 (the minimum, round entry "2026-12-03 toolchain rc27"). At `-Os` on AmigaOS it lays out the blocks with STC (AmigaPorts gcc f3c64ce84, "m68k: prefer STC block layout for size on AmigaOS"); `-freorder-blocks-algorithm=simple` gives the plain `-Os` layout. The profiles are set in `cmake/BlitzLibrary.cmake` (`BLITZLIB_OPTIMIZE_size`, `BLITZLIB_STC_LIBRARIES`, `BLITZLIB_OPTIMIZE_speed`), the speed lists in `libs/acidlibs/CMakeLists.txt` (`ACIDLIBS_SPEED`). The benchmark and its budgets: `tests/README.md`, "The benchmark"; spec `testing/performance-budgets`.

State on main (unpushed since `origin/main` 9fd76bbdc), done before this change was written:

| commit | content |
|---|---|
| 1745ae781 | docs: the two gcc 16.2-rc27 code-generation reports (`docs/external-bugs/`; AmigaPorts/m68k-amigaos-gcc#459, #461) |
| 0dd2026bb | perf: bfns.fnsprint 200 calls per loop, no wrap of the 16-bit timer (port 205974, target 125974, budget 208037) |
| 8223f25f0 | chore: the NDK header tests compile with the size profile's options |
| 592525af4 | libs: `-Os` with the simple block layout (2dlib, collslib, rifnslib keep STC); rianimlib at `-O2`; 23 budgets tightened |

592525af4 departs from `libs/performance` "The speed profile" as it stands in the main spec (only the acidlibs listed; nothing on the block layout); the delta of this change brings the requirement in line.

## Goals / Non-Goals

**Goals:** the specs describe the profiles as built; each remaining step is measured and its budgets set by the rule of `tests/README.md`; every changed result is named (PREV_INTENDED).

**Non-Goals:** see proposal.md, "Not in scope". No change to the register contract of any entry.

## Decisions by precedent

Applied from the user's recorded answers (by entry; quotes in the round file `rounds/rc27-toolchain/decisions.md` and in `decisions.md`):

- bfns: only the benchmark is corrected; the split 16-pixel loop becomes an issue — round entry "2026-12-03 rc27 perf regressions: five answers", answer 1 ("zu 1: Option b"). Done (0dd2026bb).
- BL_SETW/BL_SETB in the union form at every use, measured with the perf preset first, an intended byte change — same entry, answer 2 ("Zu 2: (a)"); a hot-path routine that gets slower is named and decided by D-032 (D-032, "Applied first to").
- Block layout: measured first, then decided — same entry, answer 3; decided in "2026-12-03 rc27 library optimisation, printlib, rifnslib, FNSPrint issue", answer 1 ("Zu 1: Wie von dir empfohlen"): simple for `-Os` libraries except 2dlib, collslib, rifnslib (STC); budgets tightened in the same commit; the NDK flag-join fix its own commit. Done (592525af4, 8223f25f0).
- printlib stays `-Os` — same entry, answer 2 ("Zu 2: Nein").
- Instr optimised instead of a raised budget — "2026-12-03 rc27 perf regressions: five answers", answer 4 (quote there).
- Over-budget lines (task 6.1, `reports/over-budget.md`): `bgfx.blit16`, `bgfx.polyf3`, `bgfx.print5`, `bgfx.printnum` and `bgfx.scroll32` get raised budgets as proposed; `bstr.sort201` gets a code fix in sortlib `SORT_FN` instead of a raised budget (task 6.4, intended byte change of sortlib.obj, budget tightened by the rule) — round entry "2026-12-04 Over-budget lines (task 6.1): budgets, sortlib fix, lea pattern" (rc27-toolchain round), answer 1 ("Anheben wie vorgeschlagen (Recommended)") and answer 2 ("Fix aufnehmen (Recommended)"). Answer 3 (the rc27 pattern `movea.w #k` + `adda.l #sym` instead of `lea`: an enhancement issue and a gcc report draft) is outside this change.
- rifnslib is on the size profile with the simple layout (2dlib and collslib keep STC): measured after FNSPrint's assembler block, simple is faster than STC (bfns.fnsprint 98010.3 against 98289, fnslength 3465.8 against 3474) for 64 bytes more code, and -O2 is slower and 392 bytes larger (`reports/rifnslib-profile.md`; round entry "2026-12-04 rifnslib profile: simple instead of STC", "simple (Recommended)").
- rifnslib's profile: measured again with the corrected benchmark (same entry as the block layout, answer 3, "Zu 3: Nachmessen"), and changed only after the cause of the FNSPrint gap is analysed ("2026-12-03 rifnslib: -O2 deferred, cause of the FNSPrint gap first").
- FNSPrint: the 16-pixel row loop in assembler inline in print's character loop; the clip per text line, with the behaviour for a negative ymin with error checks off checked against `rifnslib-negative-clip` and declared if it changes; the plane sorting in the same task as a second commit, each step measured; a summary comment on #1251 — "2026-12-04 FNSPrint (#1251): assembler row loop, clip per text line", rules 1 to 4.
- Hot path as the criterion of the non-structural optimisations (profiles, BL_SETW/BL_SETB form): D-032; Instr's loops and the FNSPrint plane lists are structural and are weighed with correctness, maintainability and testability (D-032).
- This change's working data in `openspec/changes/rc27-library-performance/` (D-028): the FNSPrint analysis is `reports/fnsprint-analysis.md` (copied from the decisions repository's `tasks/rc27-fnsprint-analysis.md`).

## Decisions

1. **The spec states the speed profile as two lists and one criterion.** "The speed profile" names the six acidlibs and takes the hot-path criterion (D-032) as the condition to join. Alternative: a list only, without a criterion — rejected, the requirement had a criterion before and the next library needs one.
2. **The block layout is a requirement of its own**, not a sentence in "The speed profile": it holds for the size profile, and the 500-character limit of a requirement's text would be passed otherwise.
3. **The perf timer has 32 bits.** The wrap of bfns went unnoticed because the timer value had 16 bits of 1000-cycle units. Timer A of CIA-B now counts the E clock over its full range as the low word and timer B its underflows as the high word: no wrap within 2^32 units of 10 cycles, a finer resolution, and no work inside the measured loop (round entry "2026-12-04 Perf timer: a 32-bit counter from both CIA-B timers"). A rule for the loop count or a check in the tool is then not needed. Findings of the implementation (1292d97c1): the E clock is the CPU clock / 10 in the emulated A500 (500 PAL frames: 7105076 units, 142101.5 cycles per frame against 142102). Two loops besides bfns had wrapped unnoticed since they were added: `banim.anim5` is 227854 cycles per frame, not 9400 (rianimlib at -Os 249901, the original 210123, not 46282.5), so rianimlib's -O2 of 592525af4 gained 9 % for 204 bytes, not a factor of three; rianimlib is on the size profile (user decision 2026-12-04, round entry "2026-12-03 toolchain rc27", rule 1; own commit). Measured then (two runs each): anim5 249898 at -Os simple (library 3856 bytes), 249664 with STC (3852 bytes), 227855 at -O2 (4060 bytes), so STC gains nothing and rianimlib takes the simple layout; anim7 97478 (unchanged within its budget). `bmapshapes.blitgroup4` is 44964 cycles, not 12196.
4. **FNSPrint and "C first, assembler where C stays behind".** The C form was written and measured: 205974 cycles against the original's 125974 (1.63 times), far more than 1 to 2 % behind, so an assembler block is allowed. The analysis's best C form (proposal 2) reaches parity at most and depends on gcc's register allocation; it was compiled, not measured. The block lies in `rifnslib.c`, keeps FNSPrint's registers (the KEEPS case `d0|d1|d6|a1-a3|a6` of `libs/tests/rwe/rifnslib.c`), keeps the decided fixes (#656, #657, #1128; analysis, "The port's fixes need no hot-path work") and is covered by the library test that the original and the C build pass. Commit 1 (the row loop) follows the original's `.dloop`. Commit 2 (the plane lists) is not the original's algorithm; the requirement is modified so that a block takes the original's algorithm or a faster one shown by measurement, its structural part weighed by the hot path (round entry "2026-12-04 Assembler block: the original's algorithm or a faster one", "Zu Frage 1: Option a").
5. **BL_SETW/BL_SETB.** One commit; before it, the perf preset on main and the sizes of the libraries; after it, the same. "A speed change is measured" applies to the whole change; a hot-path routine that gets slower is listed with its cycles and goes to the user (D-032), not kept silently.

## Overlaps

- `tests/perf/budgets.txt`: also edited by `original-products-commands` (task 4.2, new lines `bmath.mulbb2`, `bmath.qmulbb2`) and `console-break-option` (task 4.3, a new line). They add lines; this change tightens existing ones. Whichever merges later rebases its lines and re-runs `ctest --preset perf`; if BL_SETW/BL_SETB changes the libraries their new lines measure, their budgets are measured on the later base. Planning choice (mine): no order is set. `Point: budget lines of another change measured on a base before BL_SETW/BL_SETB — L2 Possible / I2 Medium / E2 Reasoned → Plan`: task 6.2 re-runs perf after the rebase.
- `cmake/BlitzLibrary.cmake`: `ab3-libs-variant` (task 1.2, only if its pick needs it) and `coverage-ted-libs`. This change's edit is merged (592525af4); a later profile change from task 5.4 touches it again. `Point: a conflicting edit of the profile block — L1 Unlikely / I2 Medium / E2 Reasoned → Monitor`.

## Risks / Trade-offs

- [The clip per line changes the drawing for a negative ymin with error checks off] → checked against `rifnslib-negative-clip` (rule 2 of the 2026-12-04 FNSPrint entry). That test covers a negative xmin; a negative ymin needs a case of its own in the check. If the behaviour changes, it is declared, and since "Behaviour does not change" names only the fixes of its change, the coordinator brings the case to the user before the commit (the requirement may need a MODIFIED delta through `openspec-update-change`).
- [BL_SETW/BL_SETB makes a hot-path routine slower] → named with cycles, decided by D-032 before the commit.
- [The assembler block loses a register the caller relies on] → the KEEPS case of FNSPrint in `libs/tests/rwe/rifnslib.c` fails; the block changes none of the fixed registers a3-a5 (`BLITZLIB_OPTIONS_BEFORE`) and declares its clobbers.
- [The remaining over-budget lines stay over budget] → measured after the three steps (task 6.1); each line is then decided (budget raised as a named decision, or work added to this change).

## Migration Plan

None: build options and library code only. Rollback is a revert of the step's commit with its budgets.
