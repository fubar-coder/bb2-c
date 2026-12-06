# The switch-off of AB3 mode

## The test gap (task 1.1, design D5)

Each BB2-mode case that `tests/ab3` ran and the test that covers it with
`BLITZ2_AB3` off. "compiler-cli X" is the case X of
`tests/blitz2/compiler-cli` (`blitz2_compiler_cli`, `blitz2-compiler` on
the console, its twin `blitz2_compiler_cli_broken_X`); the other names are
tests of the BASIC test model in `tests/blitz2` or `tests/bug-orig`
(`tedstub-c`, the port's cell). A new case has the expected lines of the
`tests/ab3` case with the source's name (`.bas` for `.bb`/`.ab3`) and
`[executable] yes|no` for `[run]`; the `warn_*` sources are the model
tests' sources with their lines kept, the macros as plain statements
(`!TestCase` and `!EndTestCase` as a comment and `End`, a `!Check...` as
`NPrint` of its value), so the warnings' line numbers are the model's.

compiler-cli does not run the program. The values the `tests/ab3` cases
checked at run time are the exceptions' values in BB2 mode, judged by
`tests/blitz2/warn-types` and the `expr-tsr-*` tests (`tests/README.md`,
the type-system rework).

### The type warnings

| tests/ab3 case | covered by |
|---|---|
| model `warn-datafrac` | compiler-cli `datafrac` (existing: line, name, text, rc 5, executable) |
| model `warn-datafrac-bb2` | compiler-cli `datafrac` (existing) |
| model `warn-datafrac-inc` | **gap**, task 4.7 of compiler-static-library (#1276); see "Findings" |
| model `warn-datafrac-many` | compiler-cli `warn_datafrac_many` (new) |
| model `warn-divfrac` | compiler-cli `warn_divfrac` (new) |
| model `warn-divfrac-many` | compiler-cli `warn_divfrac_many` (new) |
| model `warn-divquick` | compiler-cli `warn_divquick` (new) |
| model `warn-floattop` | compiler-cli `warn_floattop` (new) |
| model `warn-longwrap` | compiler-cli `warn_longwrap` (new) |
| model `warn-none` | compiler-cli `warn_none` (new; its twin compiles `warn_divfrac.bas`) |
| model `warn-quickwrap` | compiler-cli `warn_quickwrap` (new) |
| model `warn-shift` | compiler-cli `warn_shift` (new) |
| cli source `typewarn.ab3` | `compiler-cli/typewarn.bas`, the cases below |
| cli `typewarn_r` (`-r`) | compiler-cli `typewarn_r` (new) |
| cli `typewarn_off` (`-r -w none`, SAME `typewarn_r`) | compiler-cli `typewarn_off` (new; `SAME typewarn_off=typewarn_r` of `blitz2_compiler_cli`) |
| cli `typewarn_werr` (`-werr divfrac`) | compiler-cli `typewarn_werr` (new) |
| cli `typewarn_err` | compiler-cli `typewarn_err` (new) |

### The BB2-mode command-line cases

| tests/ab3 case | covered by |
|---|---|
| cli `asm_bra_l_bb2` | compiler-cli `asm_bra_l_bb2` (new) |
| cli `asm_short_range_bb2` | `tests/blitz2/asm-short-range-fwd` (existing, `extension = 1075`: "Illegal Displacement" at the branch) |
| cli `asm_short_zero_bb2` | `tests/blitz2/asm-short-zero` (existing, `extension = 1075`) |
| cli `chr_bb2` | compiler-cli `chr_bb2` (new) |
| cli `funcstmt_bb2` | compiler-cli `funcstmt_bb2` (new) |
| cli `incother_bb2` | **gap**, task 4.7 of compiler-static-library (#1276: the includes of `blitz2-compiler`) |
| cli `inctext_bb2` | **gap**, task 4.7 of compiler-static-library (#1276: text includes in `blitz2-compiler`) |
| cli `macthen_bb2` | compiler-cli `macthen_bb2` (new) |
| cli `proc_bb2_at` | compiler-cli `proc_bb2_at` (new) |
| cli `proc_bb2_ntret` | compiler-cli `proc_bb2_ntret` (new) |
| cli `proc_bb2_seven` | compiler-cli `proc_bb2_seven` (new) |

### The model's tests in `source-mode = "bb2"`

| tests/ab3 case | covered by |
|---|---|
| `bb2`, case `ptr_bb2` | `tests/blitz2/ptr-word-assign` (new) |
| `bb2`, case `macend_bb2` | `tests/bug-orig/compiler/compiler-macro-end-line` (existing, `fixed-orig = 968`) |
| `bb2`, case `asm_short_s_bb2` | `tests/blitz2/asm-short-branch` (existing, `extension = 1075`: BEQ.s, BRA.s, BRA.w, MOVE.s) |
| `esc-bb2` | `tests/blitz2/string-backslash` (new, the same output assertion) |
| `esc-dcb-bb2` | `tests/blitz2/dcb-backslash` (new, the same output assertion) |
| `proc-bb2-fast` | `tests/blitz2/proc-name-fast` (new) |
| `warn-datafrac-bb2` | compiler-cli `datafrac` (existing) |

### Findings

- **The place of a warning in an include.** blitz2-ab3 places a warning
  or an error inside an include at the include's name and line (model
  `warn-datafrac-inc`: `CORPUS:warn-datafrac-inc.test/datafrac_inc_data.ab3:3`,
  an include of text; cli `incerr_tok`: `incerr_tok_inc.bb2:3`, a
  tokenised include in BB2 mode). `blitz2-compiler` places it at the
  `INCLUDE` line of the main source: a case `warn_datafrac_inc` with the
  model's include tokenised (`INCLUDE "warn_datafrac_inc_data.bb2"` in
  line 10, `Data.b 2.25` in line 3 of the include) printed
  `warn_datafrac_inc.bas:10: warning: Fraction of a Data.b value discarded [datafrac]`
  (rc 5, executable written), where the model expects the include's
  line 3. Not adjusted: the case is not in the suite, the gap goes with
  `inctext_bb2` and `incother_bb2` to task 4.7 (#1276), whose include
  points for `blitz2-compiler` (`ext_incopen`, `ext_readinc`, `ext_incline`,
  `ext_incdone`, `ext_errpos`; design D9) are where the place is decided.
- **BB2-mode cases of tests/ab3 that D5 does not list** (no test added):
  `incerr_tok` (the place of an error in a tokenised include: the finding
  above, task 4.7), `macrobuf_xtra` (a companion `.xtra` with a Macro
  Buffer of 40000, #336; the fix is judged by `compiler-macrobuff-size`,
  `compiler-macrobuff-freemem`, `fixed-orig = 336`), and `ab3xtra_tok`, `ab3xtra_tok_r`,
  `latin1_stray` (a tokenised source with AmiBlitz3's `.xtra` format:
  `blitz2-ab3`'s own message, AB3-specific).

## Group 1 acceptance (task 1.9)

State: commit `ecc2f227f` (group 1's last commit before this report).
Toolchain m68k-amigaos-gcc 16.2-rc27.

- **`-DBLITZ2_AB3=ON`** (own build directory, no test run): configures
  and builds (4286 steps, return code 0, no warning); `blitz2-ab3` and
  `tedstub-ab3` are built.
- **Clean default build** (`build/amiga` removed;
  `cmake --preset amiga -DBLITZ2_PREV=30b323aa8 -DTED_AB_COMBOS=R5,Cc`,
  no `PREV_INTENDED`): builds, no warning.
- `ctest -R 'prev|corpus|compiler_|site_examples|ted_ab|libs'` with the
  `bug_orig` and `originals` tests left out (the pattern `compiler_` also
  matches the bug-orig tests, which belong to the presets `bug-orig` and
  `originals`): 518 of 518 passed, no difference to the prev build.
- `ctest --preset host`: 233 of 233 passed. `ctest --preset site`:
  20 of 20 passed.
- Programs unchanged except that `blitz2-ab3` and `tedstub-ab3` are no
  longer built in the default build.
