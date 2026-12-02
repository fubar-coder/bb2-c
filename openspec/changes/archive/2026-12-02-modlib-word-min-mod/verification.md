# Verification of modlib-word-min-mod (#1237)

Worktree `bb2-c-wt-modlib-word-min-mod`, branch `task/modlib-word-min-mod`,
base main `2d0cad236`. All logs in the agent scratchpad
`~/.local/share/bb2-c-work/agents/verify-commit-1237/`.

## Build

- Clean rebuild from an empty `build/amiga` (`rm -rf build/amiga`,
  `cmake --preset amiga && cmake --build --preset amiga`): exit 0,
  4152 build steps, **0 warnings** in the configure and the build log.

## Emulator setup

The worktree had no `amiga-emulation/` data; the files (Kickstart
`amiga-os-310-a1200.rom`, `rom.key`, `workbench-311.hdf`, ...) were
symlinked from the main checkout `bb2-c/amiga-emulation/`. Amiberry 8.5.0
in `PATH`; the emulator tests ran normally.

## Tests

- `ctest --preset host`: **239/239 passed (100 %)**, exit 0
  (`prev_results` skipped: no prev build at that point).
- `ctest --preset all -R modlib-word-min-mod`: **4/4 passed** —
  `bug_orig_modlib_word_min_mod__word_min`, `__long_min`,
  `__constants_word_min`, `__quick_min` (the test is FIXED).
  `ctest --preset bug-orig -N` lists 28 tests, none of them
  modlib-word-min-mod; `ctest --preset all -N` lists its 4 cases.
- `ctest --preset all -R '^libs_emulator$'`: **1/1 passed** (65 programs
  compared against `libs/tests/expected`, incl. the `[fixed #1237]`
  vectors of domodbyte/domodword/domodquick). An earlier run failed only
  because the expected file briefly had a duplicate `[fixed #N]` key
  (a key has one `[fixed #N]`): the `[fixed #1197]` line of the three
  -32768/-1 keys is replaced by `[fixed #1237]` ($80000000), as #934
  replaced #928/#931.
- `ctest --preset perf`: `bmath.wmod` measured 256.6 / 256.5 cycles in
  two runs (the not-taken `bvs.s` of the fix, ~8 cycles; before 248.5),
  over the old budget 253 -> budget raised to **263**
  (larger of two runs + 1 % + 3) in this commit, comment in
  `tests/perf/budgets.txt`. Full `ctest --preset perf`: 19/19 passed.
  (One full run showed bproc.pstr/fstr/pgrow and brec.rec20 over their
  budgets — load variance, unrelated to this change; they pass on a
  quiet re-run, and perf_bmath passes in every run.)

## fix-scope (task 3.1, run before committing, base main = HEAD)

`cmake --build --preset amiga --target fix-scope` (FIX_SCOPE_BASE=main,
merge base 2d0cad236). Reported keys (all named by `Fixes #1237`):

- `libs/tests/expected/systest_mathstr.txt` (6 cases):
  `domodbyte|d0|-32768,-1|1`, `domodquick|d0|$8000E456,$FFFF0A8B|1`,
  `domodword|d0|-32768,-1|1` — `[fixed #1197]` ($8000FFFF) removed,
  `[fixed #1237]` ($80000000) added.
- `libs/tests/expected-a500-204`: 0 cases.
- `tests/bug-orig` (6 cases of `modlib-word-min-mod`): the two
  `toml:deviations.libs=clib.*` keys removed (the port's clib cell passes
  now; only `libs=cd` stays, as in the #1197 test), the three added
  checks `check.long_min.long_remainder`, `check.constants_word_min.constants_remainder`,
  `check.quick_min.quick_remainder`, and `fixed-orig||1 [fixed #1237]`
  added.
- `tests/corpus/expect`: 0 cases.

With `--fixes 1237` only the three removed `[fixed #1197]` cases and the
five bug-orig cases of the test remain reported (reviewed and named here
and in the commit message, as for #934's replaced #928/#931 cases).

## PREV_INTENDED (task 3.2)

Prev build `-DBLITZ2_PREV=2d0cad236` (main = the parent the fix commit
will have). `prev_results` with `PREV_INTENDED=OFF`: 794 library files
compared, **7 differ** — `blitz2/acidlibs`, `libs/acidlibs/modlib.obj`,
`libs/acidlibs/variants/{rwe-1999,rwe-1999-ahi,rwe-1999-eval,selftest-same,selftest-renumbered}-modlib.obj`.

Full `ctest --preset all` with `PREV_INTENDED=OFF`: 3006/3115 passed,
109 failed, every failure a "prev differs in" of executables/drivers
that link `domodword`/`domodbyte`/`domodquick` or fold the #1237
constant (130 entries: 9 `corpus:`, 9 `corpus_runerr:`, 45
`corpus_exprmatrix_*_prev:`, 36 `bug_orig_compiler_*_prev:`, 25
`blitz2_*_prev:`, 5 `site_examples_run:`, 1 `regression_*_prev:`), plus
3 `ted_ab:CASE:Cc-Pc` found on the re-run (ted_ab depends on corpus).
No `ab3_*_prev` entry: AB3 mode links AmiBlitz3's modlib today (D-030: the
fix holds only while this repository's modlib is linked), and no AB3 test
source folds the #1237 constant.

The full 140-entry list (7 library files + 133 test entries) is in
`prev-intended.txt`. With it configured, the re-run of all 109 failing
tests plus `prev_results` and `ted_ab` is green (682-test selection:
681 passed, ted_ab then passed after its 3 entries were added;
`prev_results` 1/1, `ted_ab` 3/3): the union matches reality, no stale
entry, no unlisted difference.

## Fold finding (task 1.3)

The constant fold does change: `$FFFF8000 Mod -1` (Word) and Quick
`-32768.0 Mod -1.0` fold from -1 to 0, so results compiled by blitz2 with
such a constant differ (the `blitz2_*_prev` entries above). The constant
`-32768` alone is Long class, so `-32768 Mod -1` as written is Long Mod
(domodlong, not folded); `domodquick` is not reached from a Blitz program
(p5qmod inlines Quick Mod), its C path is tested by the
`[fixed #1237]` library vectors.
