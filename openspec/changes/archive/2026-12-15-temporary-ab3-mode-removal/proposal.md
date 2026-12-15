# Proposal

## Why

AB3 mode (the compiler `blitz2-ab3`, the test program `tedstub-ab3` and
their tests) has been suspended since the change `ab3-switch-off` and is
built only with `-DBLITZ2_AB3=ON`. Its special rules still stand in the
specs, the code and the tests, and agents keep raising them as
contradictions to D-058 while they work on other topics. The user decided
to remove AB3 mode from the repository completely, in one change, and to
start it again from zero later.

The user's decisions are in the round `temporary-ab3-mode-removal`
(`~/.local/share/bb2-c-work/decisions/rounds/temporary-ab3-mode-removal/decisions.md`):

- "2026-12-15 Remove AB3 mode and start again from zero": "Ganz ehrlich?
  Ich würde am liebsten **alles**, was mit dem AB3-Modus zu tun hat
  komplett aus dem Repository entfernen und wieder bei 0 beginnen."
- "2026-12-15 Scope of the removal": "D-058 für späteren Neuanfang stehen
  lassen, ext.h entfernen [...] AB3-Tests alle entfernen, den gesamten
  Code entfernen, der **nur** AB3-spezifisch ist."
- "2026-12-15 Specs with AB3 mentions are revised too": "Die Specs, die
  AB3-Hinweise enthalten müssen natürlich auch überarbeitet werden".

## What Changes

- **Programs and build:** `blitz2-ab3`, `tedstub-ab3`, the AB3 modules
  `programs/blitz2/src/ab3*.c`, the option and define `BLITZ2_AB3` in
  every CMake file, the preset `oracle`, and the build check
  `checkcore.cmake` (it only keeps `BLITZ2_AB3` out of the sources) are
  removed.
- **The extension points:** `programs/blitz2/src/ext.h`, `ext_bb2.h` and
  `ext_bb2.c` are removed. The 61 AB3-specific points and 2 data objects
  are replaced at their call sites by their BB2 bodies. The 7 points that
  TED and `blitz2-compiler` implement differently (the includes, the
  errors and warnings) move to `b2host.h`, the header of the host
  program's services. design.md lists every call site with its
  replacement.
- **Shared code:** code that serves only AB3 mode is removed: in
  `shared/ab3job` the `-mode` option, `ab3args_parse` and its usage text,
  the job fields of the mode; `shared/xtra/xtra_mode.c`;
  `shared/tokenizer` as a whole; the include header lines of an AB3 text
  include in `cliinc.c`. Code that BB2 mode uses stays (design.md,
  "Keep or remove").
- **Tests:** `tests/ab3/` as a whole, and the AB3 parts of the other
  tests and test tools (the compilers `ab3` and `amiblitz3` of the BASIC
  test model, the side `oracle`, `source-mode`, `compile.rc`, `cli=` of
  the corpus runner, `corpus_cd_ab3`, `basictest_macros_tokens_ab3`,
  `ab3_cli_prev`, the AB3 host tests in `tools/tests` and
  `programs/blitz2/tests`). The BB2 side of every test stays as it is.
- **`blitz2-compiler`'s option `-mode`** is no longer recognised: it is
  an unknown option like any other (message "unknown option -mode"
  instead of "option -mode is not supported by blitz2-compiler"; usage
  and return code 20 as before). The user's answer to Q1 (design.md,
  "Decided questions").
- **Specs:** `openspec/specs/ab3-compat/` (11 specs) and
  `testing/ab3-tests` are removed (every requirement REMOVED; the emptied
  spec directories are deleted at the archive). The AB3 requirements,
  scenarios and sentences of 18 other specs are removed or reworded
  (17 by a delta; `testing/test-model` has AB3 mentions only in its
  Purpose); the Purpose lines are edited directly (tasks.md, group 5).
- **Open changes:** `ab3-libs-variant` and `ab3-mode-g5` are deleted
  (not archived). The AB3 mentions of the other open changes are listed
  as tasks.
- **Docs, site, agent definitions:** `docs/ab3/`, the site sections
  `docs/ab3-mode/`, `docs/ab3-compared/` and the page
  `how-to/ab3-from-the-shell` are removed; the AB3 mentions in `docs/`,
  `README.md`, `TODO.md`, `IDEA.md`, `AMIGA-EMULATION-SETUP.md`,
  `tests/README.md`, the tool READMEs, `site/`, `CLAUDE.md`,
  `.claude/agents/`, `.codex/agents/`, `.vibe/agents/` and
  `.github/copilot-instructions.md` are removed. `README.md` and `TODO.md`
  keep one sentence that an AB3 mode may be planned anew later, as a
  superset of BB2 mode (D-058).
- **Rename (Q2):** the code BB2 mode keeps and that is named after AB3
  mode or the extension points is renamed mechanically in its own commit:
  `shared/ab3job` → `shared/cmdline`, `struct ab3job` → `struct
  cmdline_job`, `AB3JOB_*`/`AB3ARGS_*` → `CMDLINE_*`, `ab3args_*`,
  `ab3job_rc` → `cmdline_*`, the 7 host points → `inc_open`, `inc_read`,
  `inc_line`, `inc_done`, `msg_errpos`, `msg_warnsets`, `msg_warning`,
  `ext_bb2ed.c` → `incmsg_ed.c` (design D10).

## Not in scope

- `archive/` (unchanged originals, also the AmiBlitz3 releases),
  `openspec/changes/archive/`, the records of the decisions repository;
  D-058 stays in `decisions.md`.
- Mentions of AmiBlitz3 as a source or a reference that are not a mode of
  the port: the provenance of library fixes and RWE libraries, the
  AmiBlitz3 SVN binary of `riamosfunclib`, AmiBlitz3's recorded values in
  the measured expression matrix (the measurements with AmiBlitz3's
  compiler stay; new cells are not measured with it), the AmiBlitz3 file
  formats in `shared/xtra`, `docs/formats.md` and `tools/xtra`, whose
  names `xtra_ab3*` stay (Q3a; design.md, "Keep or remove").
- Re-planning the open changes whose work rests on `blitz2-ab3`
  (`console-break-option`, `blitz-coverage`): each gets a note; re-planned
  when their work starts (Q4).
- GitHub issues (#1246 and #1247 are closed; other issues: the
  coordinator).

## Results (rule 3)

The results of BB2 mode stay byte-identical: every executable the
compilers write, the files TED writes, `acidlibs`, `deflibs` and every
library file. Verified with the `prev` build of the commit before the
change and no `PREV_INTENDED` (tasks.md, groups 2, 4 and 10). The programs
`blitz2-compiler`, `ted`, `tedstub-c` may change (the extension points
inlined by hand, `checkcore` gone); `blitz2-compiler`'s message for
`-mode` changes (Q1). No original bug is fixed: rule 4's fix workflow
does not apply.

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

Removed whole (every requirement REMOVED):

- `ab3-compat/bb2-equivalence`, `ab3-compat/command-line`,
  `ab3-compat/directives`, `ab3-compat/libraries`, `ab3-compat/macros`,
  `ab3-compat/procedures`, `ab3-compat/source-mode`,
  `ab3-compat/strings`, `ab3-compat/syntax-rules`,
  `ab3-compat/tokenizer`, `ab3-compat/type-rules`: AB3 mode's language,
  command line and libraries.
- `testing/ab3-tests`: the tests of AB3 mode and the option `BLITZ2_AB3`.

Revised:

- `compiler/command-line-compiler`: `-mode` is an unknown option (Q1).
- `compiler/debug-constant`: `#__debug` without "in both modes".
- `compiler/expression-types`: the AB3 requirements and scenarios of the
  comparisons, the Quick rule, `^`, the operand order, `Mod` and the
  rework go.
- `compiler/fast-paths`: "AB3 mode keeps the library division" and the
  AB3 sentence of the `Mod` by `2^k` go.
- `compiler/intrinsics`: the AB3 mode of the intrinsics and the AB3
  scenarios of "A library of another form is called" go.
- `compiler/library-loading`: the library files of AB3 mode and the BB2
  mode of `blitz2-ab3` go.
- `compiler/literal-characters`: AB3 mode's handling of a literal
  character goes.
- `editor/literal-characters`: AB3 mode is no longer named.
- `libs/register-contract`: "an AB3 library" as a reason for an exception
  goes.
- `testing/basic-test-runner`: the compilers `ab3` and `amiblitz3`, the
  side `oracle`, `source-mode`, the AB3 test source, `compile.rc` and the
  console warnings go.
- `testing/coverage`: the coverage of `blitz2-ab3` and of `ab3_cli` goes.
- `testing/expression-matrix`: the agreement cells in
  `tests/ab3/model/exprmatrix` go; AmiBlitz3's recorded values stay as a
  reference column, a new cell needs none.
- `testing/host-compile`: `ab3_bb2_equivalence` and AmiBlitz3's compiler
  go.
- `testing/original-comparisons`: the label `oracle`, the AB3
  comparisons and the comparison between the port's two compilers go.
- `testing/previous-commit`: `blitz2-ab3` and `tests/ab3/model` in the
  prev build and comparison go.
- `testing/test-runs`: the preset `oracle` goes.
- `testing/test-selection`: the tracefile scenario names `blitz2-compiler`.

Purpose lines edited directly (no requirement changes): `compiler/debug-constant`,
`compiler/intrinsics`, `compiler/literal-characters`, `testing/test-model`.

## Impact

- Code: `programs/blitz2/` (CMake, `src/`, `tests/`), `programs/ted/`
  (CMake, a comment), `shared/ab3job`, `shared/xtra`, `shared/tokenizer`,
  `shared/edstub` (comments), `tests/corpus/amiga`, `tests/corpus/runner`,
  `tools/` (`bbsrc`, `xtra`, `testreg`, `toklist`, `exprmatrix`, the
  libraries `ab3job`, `tokenizer`, `testconf`, `testjudge`, `testpp`,
  `testreg`, `toklist`, `exprmatrix`, `previntended`, `outmatch`,
  `volamos`), `tools/tests`.
- Build: the top `CMakeLists.txt`, `CMakePresets.json`, `host/`,
  `cmake/` (`basic-test-model`, `prev`, `prev-build`, `test-subset`,
  `test-cost`, `fetch-originals`, `emulation-queue`, `release/`),
  `libs/userlibs/testlib`.
- Tests and data: `tests/ab3/` (deleted), `tests/blitz2`, `tests/bug-orig`,
  `tests/corpus`, `tests/data/test-costs.txt`, `tests/release`.
- Open changes: `ab3-libs-variant`, `ab3-mode-g5` (deleted);
  `compilerlib-routine-linking`, `first-release`, `string-constant-folding`,
  `string-direct-paths`, `compiler-function-optimizer`,
  `buffer-access-annotations`, `blitz-coverage`, `console-break-option`
  (their AB3 mentions; tasks.md, group 6).
