# SetErr, ClrErr and ErrFail in the tests and examples (task 1.7)

State: main `748cdaa4b`, by reading only (no compile, no emulator run). "Design"
is `design.md` of this change, "spec" its `specs/compiler/error-handlers`.

## How the search was done

- **How a word becomes a token.** Test sources are text and are tokenised by
  `tedsrc tok`, which runs TED's `tokskip` (`programs/ted/src/core/tokit.c:74-176`).
  A token is tried at the first letter of a word; the comparison ignores the case
  of the letters (`| 32` on both sides, lines 129-143); the name must be complete
  and must not be followed by a letter or `_` (lines 157-166); a word that follows
  `_`, `.` or `\` or another letter is not tried (`unto2`, lines 147-153); nothing
  is tried inside a string or behind `;`. There are **no abbreviations**. A word
  that follows a digit is tried (`x1SetErr` holds the token).
- **Text.** All tracked files outside `archive/`, `openspec/` and `docs/` were
  searched for `seterr|clrerr|errfail` without regard to case, once as a
  substring and once with the tokeniser's word rule
  (`(?<![A-Za-z_.\\])(seterr|clrerr|errfail)(?![A-Za-z_])`). Every substring hit
  that is no word hit is a file name, a case name (`seterr_in_loops`), a C
  identifier or a ctest name; none is a token. No source spells a token in
  another case than `SetErr`, `ClrErr`, `ErrFail`.
- **Tokenised files.** Every tracked file with a `$00` byte was searched for the
  token words `$80B4` (SetErr), `$80B5` (ClrErr), `$80B7` (ErrFail)
  (`tests/data/ted-tokens.txt:180-182`). Hits only in two PNGs and
  `tests/data/ffp-rom-reference.bin`; the tracked `.bb2` files
  (`tests/ted-ab/src/`, `programs/ted/tools/tedsrc/tests/`) have none.
- **Macros, includes, generated sources.** `shared/basictest/macros.bas` (the
  macros of the test model) has no handler. No `*.in`, `*.inc`, `*.src`,
  `*.cmake` or `CMakeLists.txt` holds one of the words. The only C code that
  writes Blitz source with them is `tools/lib/exprmatrix/exprmatrix.c:875`
  (`em_source_text`) and `:1005`, `:1022` (`em_test_text`); its output is
  committed (28 files below) and asserted in
  `tools/tests/test_exprmatrix_expect.cpp:140-141`.
- **No hits at all** in `tests/corpus/`, `tests/perf/`, `tests/debugger/`,
  `tests/memory/`, `tests/release/`, `tests/ted-ab/`, `tests/site-examples/`
  (its examples are taken from the site's files, see below), `tests/examples/`
  (it runs the sources of `examples/`, see below).
- **The CD.** All files below `archive/cd/ultimate-blitz-basic-2.1` that are a
  source (`.bb2`, `.bb`, a row of `tests/data/blitz2-cd.tsv`, or a file with an
  `.xtra`) were searched: tokenised ones for the three token words outside
  strings and comments, text ones for the words. The lines were made readable
  with `tests/data/ted-tokens.txt`.

**What the test model does with a case** matters for every row below
(`shared/basictest/macros.bas:17-25`, `tools/lib/testpp/testdriver.c:123-153`):
a case is the subroutine `.tc_NAME` … `TLBlockEnd : Return`, called by the
driver with `Gosub tc_NAME`. So every `SetErr` in a case

- stands behind a label of the main program: the program gets the tests of
  design D3 in **every** Return and Pop Gosub (design D4), and
- ends with the `Return` of the case (spec "A handler ends with its subroutine
  call"). Today it stays registered.

No case of the tests relies on a handler after its case has returned.
`!EndTestCase` cannot give `seterrreturn`: `TLBlockEnd` stands between an
`End SetErr` and the `Return`.

Warnings: a test fails on a warning only if it asserts `compile.warnings`
(`tests/README.md:738`). The seven configurations that do
(`warn-*.test.toml`, `compiler-loadres-clash-*.test.toml`) belong to sources
without the three words.

## Effect classes

- **RESULT**: the observable result changes; the source must be adapted.
- **TEXT**: the test passes unchanged, but its comment describes behaviour that
  no longer holds.
- **EXE**: only the executable changes (a `-DPREV_INTENDED` entry of the pass
  that compiles it; the entry names come from the prev run).
- **NONE**: nothing changes.

## Hand-written sources

| File:line | What it does | Effect | Reason | To adapt, task |
|---|---|---|---|---|
| `tests/blitz2/frames-setint-seterr.test.bas:118-123` (case `seterr_nested_procedure`) | `SetErr` in the subroutine `se_one` (called by Gosub from the case); the handler counts, calls `Gosub se_hsub` and **reaches `End SetErr`**; the code behind it (`If herr=0 …`, `ClrErr` :125, `Return`) is meant to run | RESULT | spec "End SetErr passes the error on": no outer handler, the error goes to the debugger; the case never ends | a `Goto` to a label behind `End SetErr`; 3.7 |
| `…frames-setint-seterr.test.bas:163-168` (`seterr_nested_main`) | the same in `sm_one`, error two Gosubs deeper; `ClrErr` :170 | RESULT | as above | as above; 3.7 |
| `…frames-setint-seterr.test.bas:228-231` (`seterr_loops_head`) | `SetErr` at case level; the handler stores the loop head and **reaches `End SetErr`**; `ClrErr` :233 | RESULT | as above | as above; 3.7 |
| `…frames-setint-seterr.test.bas:71-91` (`setint_gosub`) | no handler; a SetInt routine with `Gosub si_isub` and its `Return` (:81-89) in a program that now has the tests of D3 | EXE; result open | this `Return` runs `drop` on the system stack (design D3 "on the system stack", D7); checks `routine_gosub_entry`, `gosub_returned` | nothing in the source; it is the existing cover of 4.4 (add it to the verify list of 4.4; 4.2 names the file already) |
| `tests/bug-orig/libs/memlib-err1-null-list.test.bas:19-21` (`execbase_kept`) | handler `n=n+1` **reaches `End SetErr`**; the checks behind it run after the caught "Out of Memory!" | RESULT | "End SetErr passes the error on" | a `Goto` behind `End SetErr`; header lines 9-10 ("goes on behind End SetErr"); 3.7. The cell `libs=cd` keeps its deviation (`.test.toml:11-13`) only if the CD's memlib still loses the list with the new runtime: open, see below |
| `tests/bug-orig/regression/memlib-err1-null-list-deep.test.bas:39-41` (`out_of_memory_deep`) | the same, the error 12 procedure levels deep | RESULT | "End SetErr passes the error on" | a `Goto`; header line 8; 3.7. Header lines 3-5 say that `err1` frees the 12 local lists: with design D6 the recovery frees them and `err1` frees nothing: 5.1 |
| `examples/errhandler.bas:22-26` | handler at the start of the main program counts, prints and **reaches `End SetErr`**; the `While` behind it (:29) goes on with the next step; two errors at run time (:37, :41); `ClrErr` :58 | RESULT | "End SetErr passes the error on": the first error (:37) is reported as without a handler. Run by `examples_a1200` and `examples_a500` against `tests/examples/expect/errhandler.out`, and part of the release disks | a label in front of the `While` and `Goto` in the handler; the comments :3-5, :19-21, :28 describe going on behind `End SetErr`. The expected output can stay. **Not named in 3.7 or in the proposal** |
| `tests/bug-orig/regression/memlib-free-seterr.test.bas:29-34` | handler at case level, the error 10 procedure levels deep; the handler calls procedures and ends with `End` | TEXT, EXE | header lines 1-4: "the lists of the procedures left open stay; … above the open lists". With design D6 they are freed before the handler. The assertion (`track: 0 allocations left`) holds either way | header text; 5.1 extends the test anyway |
| `tests/blitz2/for-list.test.bas:168-173` (`seterr_in_loop`) | `SetErr` in a block: `If i=2` inside `For i`; the handler runs a `For`, `ClrErr` (:171, in the handler, so in the block of its SetErr) and `Goto si_next` out of the `If`; the error comes inside two further `For` loops of the `If` | EXE | block end and `Goto` of the `If` get a removal (D2); the handler is removed by its own `ClrErr` first, so nothing is observable; no `clrerrscope` (the block has a SetErr) | nothing; 4.2 verifies it. The only existing source with a handler in a block that runs |
| `tests/blitz2/for-checks.test.bas:41-47`, `ClrErr` :56 (`seterr_in_loops`) | handler at case level, runs two complete `For` loops and leaves with `Goto se_out`; the error inside two open `For` | EXE | handler leaves with `Goto` in the same scope; `ClrErr` of the same call | nothing |
| `tests/blitz2/select-leave.test.bas:304-309`, `ClrErr` :298 (`seterr_before`) | handler at case level; errors in the part of a `Select` in front of its first `Case` and in a `Case`; leaves with `Goto` twice (one-line `If … Then Goto` inside the handler); the `ClrErr` stands in the source in front of the SetErr, same call | EXE | the same handler takes the second error (the record stays, D5); cells with `orig210` unchanged | nothing |
| `tests/blitz2/select-case-block.test/legal.bas:27-29` | data source, compile only: `SetErr` / `End` / `End SetErr` in `Case 7` | EXE | compiles (`"== \"ok\""`, `.test.toml:46`) | nothing |
| `…select-case-block.test/legal.bas:63-69` | compile only: a complete `Select` inside a handler | EXE | "Block closed inside the handler" compiles | nothing |
| `…select-case-block.test/seterr.bas:5-8` | compile only: `Case 1` / `SetErr` / `Case 2` / `End` / `End SetErr`; expects `error 6 Case inside another block` | NONE, if the old check comes first | line 6 also ends a block (the branch `Case 1`) that began in front of the SetErr: the new error `Block ends inside SetErr` fits the same line | nothing in the test; 3.9 must keep `caseblock` in front of the new check (not said in the design) |
| `tests/blitz2/compile-errors-blocks.test/seterrproc.bas:3-4` | compile only: an empty `SetErr` in a Statement; expects `error 3 SetErr not allowed in Procedures` | NONE | stays a compile error (proposal, "Not part") | nothing |
| `…compile-errors-blocks.test/seterrnest.bas:2-5` | compile only: an empty `SetErr` inside an empty `SetErr`; expects `error 3 Can't nest SetErr` | NONE | stays a compile error | nothing |
| `…compile-errors-blocks.test/endseterr.bas:2` | compile only: `End SetErr` alone; expects `error 2 End SetErr without SetErr` | NONE | unchanged | nothing |
| `tests/bug-orig/libs/multi-68010-vbr.test/child.bas:8-11` | data source, compiled and run as a child: handler at the start, prints and `End` | EXE | "Only a handler at the start": no tests in Return | nothing |
| 22 files `tests/bug-orig/libs/*.test.bas` and `tests/bug-orig/regression/shapeslib-loadshape-xplane-boundary.test.bas:24-27` (list below) | handler at case level that holds the checks and ends with `End`; the error (or none) comes from the library command behind it | EXE | the handler leaves with `End`; cells `libs=cd` use the CD's errtraplib (D5), cells `orig195` the original compiler | nothing |
| `tests/bug-orig/libs/shapeslib-loadshape-anim-interleave.test.bas:24` | `ClrErr` at case level behind the guarded command, same call as its SetErr (:19) | EXE | "ClrErr acts on its own scope": removes the handler of the case | nothing |
| `site/data/libintros/acidlibs/errtraplib.yaml:12-15` | site example `errtraplib-1` (`tests/site-examples/examples.txt:82`, run): handler at the start with `End`; no error | EXE | output stays `rc=0` | the text around it (lines 6-9: "`ErrFail` inside it reports the error after all") is rewritten in 6.1 |
| `site/src/content/docs/docs/language/program-flow.md:498-503` | the same code in a `basic` fence: not compiled (only `blitzbasic` fences are examples) | NONE | | text :492-496 in 6.1 |

The 22 + 1 files of the row "handler with `End`" (SetErr line):
`audiolib-diskplay-buffer-leak` :16, `audiolib-loadsound-fileopen` :12,
`audiolib-loadsound-novhdr-fileopen` :13, `displaylib-sprite-channel-straddle` :40,
`fontlib-loadblitzfont-not-closed` :17 (a complete `While` in the handler),
`iffmakelib-saveshape-depth-zero` :17, `iffmakelib-saveshape-tempbm` :43,
`ilbmifflib-decodeilbm-oddchunk` :18, `ilbmifflib-loadbitmap-nobody-fileopen` :14,
`ilbmifflib-loadbitmap-shortbody-fileopen` :14, `shapeslib-anim-planes` :17,
`shapeslib-loadshape-anim-fileopen` :13, `shapeslib-loadshape-anim-interleave` :19,
`shapeslib-loadshape-blitsize-height` :39, `shapeslib-loadshape-blitsize-width` :39,
`shapeslib-loadshape-depth-zero` :43, `shapeslib-loadshape-height-zero` :43,
`shapeslib-loadshape-plane-64k` :44, `shapeslib-loadshape-shortbody-fileopen` :12,
`shapeslib-loadshape-width-zero` :45, `shapeslib-loadshape-xplane-64k` :43,
`trackerlib-loadmodule-leak` :17, and `regression/shapeslib-loadshape-xplane-boundary` :24.

Two of them measure free memory before the command and inside the handler:
`audiolib-diskplay-buffer-leak` (:17-19, limit 40000 bytes of chip memory) and
`trackerlib-loadmodule-leak` (:18-20, limit 260 bytes). The first eight records
need no allocation (design D2), so the difference should not move; not decided
by reading.

## Generated sources

`tools/exprmatrix` writes, per cell,
`vv=0 : SetErr : vv=-1 : Goto mxN : End SetErr` / `vv=ia(EXPR)` / `mxN:` /
`!CheckEq{…}` and one `ClrErr` at the end of the case `cells`, all at case
level, in no block. Each SetErr replaces the one before of the same call, the
handler leaves with a `Goto` in the same scope, the `ClrErr` belongs to the same
call. Effect: **EXE** for all 28 files, each compiled with runtime error
checking.

| Files | Handlers |
|---|---|
| `tests/bug-orig/exprmatrix/{i1,i2}-{i,j}-c-agree-01.test.bas` | 1103, 1059, 1103, 1059 |
| `…/{i1,i2}-{i,j}-c-base-01.test.bas` | 168, 194, 168, 194 |
| `…/{i1,i2}-{i,j}-c-fix1177-01.test.bas` | 4 each |
| `tests/bug-orig/compiler/compiler-expr-*-c-01.test.bas` (16 files) | 8, 8, 36, 22, 36, 22, 32, 32, 20, 106, 12, 106, 20, 106, 12, 106 |

5748 handlers and 28 `ClrErr`. To note for the tasks:

- One source holds up to 1103 `SetErr` and as many `Goto`: the data of the first
  pass (design D4: one entry per SetErr and per Goto) must hold that many (2.1).
- Each of these sources is compiled once more (D4), in every cell.
- `tests/bug-orig/exprmatrix/tests.toml` runs them also with `compiler=orig210`,
  `libs=clib`: the original compiler's handler code with the port's errtraplib
  (see "Wrong or incomplete").

## Handlers that go on behind End SetErr

Six handlers in four files; the design and the proposal name five in three.

1. `tests/blitz2/frames-setint-seterr.test.bas:118-123`
2. `tests/blitz2/frames-setint-seterr.test.bas:163-168`
3. `tests/blitz2/frames-setint-seterr.test.bas:228-231`
4. `tests/bug-orig/libs/memlib-err1-null-list.test.bas:19-21`
5. `tests/bug-orig/regression/memlib-err1-null-list-deep.test.bas:39-41`
6. `examples/errhandler.bas:22-26` (missing in the design; passes `End SetErr`
   twice in a run)

Every other handler that runs leaves with `End` or `Goto`.

## The patterns the brief asks about

| Pattern | Found |
|---|---|
| Handler goes on behind `End SetErr` | the six above |
| Empty `SetErr` | only `seterrproc.bas` and `seterrnest.bas`, both compile errors before and after |
| `SetErr` in a subroutine, an error after its `Return` | none. Every case is such a subroutine, but none raises an error after a case with a handler has returned |
| `SetErr` in a nested subroutine | `frames-setint-seterr` :118, :163 (error while the subroutine runs) |
| `SetErr` in a block | `for-list` :168 (`If` in `For`, runs); `legal.bas` :27 (`Case`, compile only) |
| `ClrErr` in a block | `for-list` :171, inside the handler of that block |
| `ClrErr` in a procedure, or in a block without a SetErr | none: no source gives `clrerrscope` |
| `Return` directly behind `End SetErr` | none: no source gives `seterrreturn` |
| `If x Then SetErr` in one line | none |
| `SetErr` between `SetInt` and `End SetInt` | none (`frames-setint-seterr` has both, apart) |
| A block that crosses a handler's border | `select-case-block.test/seterr.bas` :5-8 only, a compile error already |
| `ErrFail` | none in tests, examples or compiled site examples (prose only) |
| Byte, size or cycle expectations of a program with a handler | none: no configuration of the sources above asserts a size or the code |

## The CD (`corpus_cd`: compile only, never run)

43 sources of `tests/data/blitz2-cd.tsv` hold the tokens: 39 tokenised with
41 handlers and 4 text sources with one each: **45 handlers, as the design
says**. `INTERNET/SHAPEMAKER/SHAPESMAKER.SRC`, a second copy of `SHAPESMAKER`
that is no row of the table and is not compiled, holds 3 more.

- All 45 have instructions (no empty SetErr). Every one leaves with `End`,
  `Goto` or `ErrFail`: `SETERR.BB2:9` ends with `ErrFail`, the 4 text sources
  start with `ErrFail` and end with `End`, `LHAFRONT.BB2:17-20` calls a Gosub
  and then `End`s. None reaches `End SetErr` (confirmed by reading every
  handler; the design had it from a script).
- None stands between `SetInt` and `End SetInt` (`SNAKE_FRAC`, `CRAZY8.2.3`,
  `EXPLORER1.4`, `MUSIC.PREFS` have a SetInt behind the handler). No block
  crosses a handler's border; no one-line `If … Then SetErr`.
- In a block: `SHAPESMAKER.BB:83, 123, 130` and `INTUITOOLS.BB:929`, as the
  design says. `INTUITOOLS.BB:930` (`ClrErr` in the handler) and `:937` stand in
  the `If` of their SetErr: no `clrerrscope`.
- `FAST21.BB2:710-714` is the helper of the design. The source does not compile,
  neither with 2.10 nor with the port (`error 583 Token Not Found`), and the
  error comes in front of line 714: `corpus_cd` shows neither the lost handler
  nor `seterrreturn` for it.

**25 rows compile (`ok`)**; their executables change (`corpus_cd` reports
"executable differs (informational)" and passes; `corpus_cd_prev` needs
`corpus_cd_prev:PATH` for each). `corpus_cd` compiles with the CD's libraries,
so these are also 25 links against the CD's errtraplib (design D5):

- `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/CHECKBOARD.BB2`, `LINE_TORUS6.BB2`
- `BUM10A/BUM10EXAMPLES2/USERCODE2/CHECKERSCAPE.BB2`, `STARFIELD1.BB2`, `STARFIELD2.BB2`, `T-MAPPING.BB2`
- `BUM9B/BUM9EXAMPLES1/TEDDEMOS/AGACHUNKYMESS.BB2`, `AGADUAL_PF.BB2`, `BENDY.BB2`, `DISP_ADJ.BB2`, `LINE_TORUS3.BB2`, `LINE_TORUS4.BB2`, `LINE_TORUS5.BB2`, `PSCYHO_C.BB2`, `SNAKE_FRAC.BB2`, `TRIPLANES.BB2`
- `EXAMPLES/AMIGAMODE/ERRHANDLER.BB`, `ERRHANDLER2.BB`
- `EXAMPLES/TOOLS/INTUITOOLS.BB`, `SHAPESMAKER.BB`
- `EXTRAS/LIBSDEV/TOOLSSRC/FDCONVERT.BB2`
- `INTERNET/DUNGEN/DUNGEONEX.SRC/EXPL.EDITOR1.1.BB`, `EXPLORER1.4.BB`
- `INTERNET/MANUAL_SOURCE/BLITZ_MANUAL/01.PROGRAM_FLOW/SETERR.BB2`
- `INTERNET/MUSIC.PREF.SRC/MUSIC.PREFS.BB`

**14 rows are error rows** (`Token Not Found`, a library the table's setup does
not have); the row stays if the SetErr in front of the error line compiles as
before: `C2P_EXAMPLE` (148), `TED_SPHERE` (207), `LANDSCAPE` (162), `SPHERE1`
(191), `SPHERE2` (132), `SPHERE3` (181), `INTERNET.BB2` (102, inside its
handler), `LHAFRONT` (133), `PICVIEW` (79, inside its handler), `TARGA` (83),
`TARGA2IFF` (122), `FAST21` (583), `HYPERHELP2` (417), `CRAZY8.2.3` (13, in
front of its SetErr).

**4 rows are `skipped`** (text): `INTERNET/TRITONBLITZ/TRITONBLITZ/DEMOS/TOOLMANAGER1.BB2`,
`1A`, `2`, `3`.

No CD source with a handler is run by a test.

## Totals

| | Files | Handlers | `ClrErr` | `ErrFail` |
|---|---|---|---|---|
| Hand-written, `tests/` | 36 | 39 (3 of them empty) | 7 | 0 |
| Generated, `tests/` | 28 | 5748 | 28 | 0 |
| `examples/` | 1 | 1 | 1 | 0 |
| Site, compiled | 1 | 1 | 0 | 0 |
| Site, not compiled | 1 | 1 | 0 | 0 |
| CD, rows of the table | 43 | 45 | 2 | 5 |

By effect, hand-written and site (handlers):

- RESULT: 6 handlers in 4 files (all "goes on behind End SetErr").
- TEXT: 1 file passes but describes old behaviour (`memlib-free-seterr`); the
  header of `memlib-err1-null-list-deep` likewise (it is RESULT already).
- EXE: 30 handlers in 29 files of `tests/`, the site example `errtraplib-1`,
  the 28 generated files, 25 CD rows.
- NONE: 4 handlers in 3 compile-error sources and `endseterr.bas`, one
  site block that is not compiled.
- New warnings in existing sources: none. New compile errors: none.

## Not decided by reading

1. `select-case-block.test/seterr.bas`: which of the two errors line 6 gives
   depends on the order of the checks.
2. `frames-setint-seterr`, case `setint_gosub`: the `Return` of a subroutine
   called from the SetInt routine gets `drop`; whether its entry checks stay
   equal needs task 1.3 and a run.
3. `memlib-err1-null-list`, cell `compiler=port, libs=cd`: its deviation
   (`execbase == fail`, `track: 1 allocations left, 52 bytes`) is the CD's
   memlib; whether the 52 bytes stay with the new runtime needs a run.
4. `audiolib-diskplay-buffer-leak` and `trackerlib-loadmodule-leak`: free
   memory measured inside the handler.
5. The 14 error rows of the CD: unchanged only if nothing new is reported in
   front of their error line.
6. `tests/memory/budgets.txt` (`memory_a500`, tolerance 256 bytes): the sources
   have no handler, but the compiler and the libraries it loads grow.
7. `tests/perf/budgets.txt`: no bench source has a handler, so `Return` and
   `Next` keep their code; the lines of procedure calls (`bproc.*`,
   `brec.rec20`, `bstr.pstr`, `bstr.fstr`, `bmath.plocal`) move only if
   memlib's paths without an error change (5.4 checks them).

## Wrong or incomplete in tasks.md and the design

1. **3.7, proposal "Impact", design "Limits"**: four files and six handlers, not
   three and five; `examples/errhandler.bas` is missing. It is run by
   `examples_a1200`/`examples_a500`, shipped on the release disks, and its
   comments teach going on behind `End SetErr`.
2. **3.7** should also name the header comments that say "goes on behind End
   SetErr" (`memlib-err1-null-list.test.bas:9`, `…-deep.test.bas:8`), and
   **5.1** the headers that describe who frees the local lists
   (`memlib-free-seterr.test.bas:1-4`, `…-deep.test.bas:3-5`).
3. **The original compiler with the port's libraries.** Cells
   `compiler=orig210, libs=clib` run handlers compiled by the original against
   the port's errtraplib: the 12 `exprmatrix` `-c` files and `select-leave`.
   The design (D5) only treats the port's compiler with the CD's errtraplib;
   4.3 should say that errtraplib's entries keep working for code without the
   new runtime, and verify with these cells. `libs/tests/systest_runtime.c:271-279`
   (`libs_emulator`, also against the original libraries) calls these entries
   directly.
4. **The test model makes every handler a subroutine handler.** Each existing
   and each new test of the model gets the tests of D3. The scenarios "Only a
   handler at the start" and "a program with only empty SetErr contains no code
   of the runtime" (2.3) cannot be shown in a case; they need a data source
   (`basic-compile`) or an example. The existing ones of that kind are
   `multi-68010-vbr.test/child.bas`, the site example `errtraplib-1`,
   `examples/errhandler.bas` and the CD rows.
5. **3.9 / design D1**: say that `Case inside another block` is reported in
   front of `Block ends inside SetErr` where both fit (`seterr.bas`).
6. **6.1** does not name `tests/README.md:969-971, 1005-1008` and
   `site/src/content/docs/docs/project-structure/test-library.md:66, 152` (how a
   case uses SetErr: the handler now ends with the case and must leave with
   `Goto` or `End`), `site/data/libintros/acidlibs/errtraplib.yaml:3-9` (data,
   not a page) and the comments of `examples/errhandler.bas`. The link
   `site/…/editor/debugger/index.md:175` points at the heading
   `#error-handlers-seterr`.
7. **4.2** lists `runerrs-calls` for the tests of D3; that source has no
   SetErr, so its Returns do not get them. It verifies the unchanged path only.
8. **FAST21**: the proposal's "`FAST21.BB2` … loses it" cannot be seen in any
   test, since the source does not compile; 3.9's pattern test is the only
   cover.
9. **6.3 / 5.4**: `tests/memory/budgets.txt` may need new values (item 6
   above); no task names it.
10. The prototype sources `openspec/changes/archive/2026-12-31-seterr-scope/prototype/*.bas.in`
    hold handlers too; they are outside `tests/` and not part of this list.
