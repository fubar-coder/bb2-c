# Tests and site examples with a SetErr directly in a loop body (task 1.2)

Found by a scan of all sources with a `SetErr` (macros that write one included) and held against the
comparison with the build of b7e933d26, whose executables differ exactly for these. Only loops whose own
body has the `SetErr` get other code; a program with one only in a block inside its loops is
byte-identical in both modes, with both sets of libraries.

| Source | Result |
|---|---|
| `blitz2/seterr-blocks`, case `next_pass` | **changed**: the outer handler takes the error; now the case `skipped` of `blitz2/seterr-passes` |
| `blitz2/seterr-blocks` (other cases), `seterr-blocks-reported`, `seterr-calls`, `seterr-goto`, `seterr-passon`, `seterr-passon-reported`, `seterr-records`, `seterr-setint`, `seterr-setint-calls` | the same |
| `blitz2/seterr-errors` (`behind`, `cross*`, `openinner`) | the same messages |
| `bug-orig/compiler-seterr-for-ended`, `-for-reported`, `-gosub-loop` | the same |
| `blitz2/compiler-cli` (`oom_seterr`, `warn_handler`), `blitz2/errscope`, `blitz2/select-case-block` (`legal`) | compiled only, the same messages and events |
| site: `page-language-error-handlers-loop` | **changed**, the example is a new one |
| site: `page-compared-with-original-compiled-programs-seterr-for`, `page-blitz2-internals-seterr-handlers-1`, `page-language-program-flow-seterr-goto`, `-seterr-pop-for` | the same output |

## Acceptance run

On 2026-12-31 on a1a38409a, clean rebuild without warnings, compared with b7e933d26 and an empty
`PREV_INTENDED`: `originals` 2496 of 2496 passed; `bug-orig` 24 of 31 failed, on purpose; `all` 69 of
4093 failed, each one a comparison with the prev build. No output differed from the expected one.

`ErrFail` outside a handler took its routine out of `seterrlib`, so the executable of every program
with a `SetErr` that counts differs, those with the `SetErr` in an inner block only too: 64 bytes
smaller, but 60 for `compiler-seterr-for-ended` (runtime errors on) and `seterr-errfail-errors/handler`,
and 8 bytes larger for `seterr-passes`, whose many loops with a `SetErr` get the release at the end of
the pass. Nothing else differs:

* `libs/seterrlib/seterrlib.obj` (`prev_results`), the only one of 803 library files
* `examples_a1200` and `examples_a500`: `errhandler`
* `site_examples_run`: 24 examples with a `SetErr`
* `corpus_cd_prev`: the 25 programs named in 7ca46eb61
* 24 programs of `tests/blitz2/seterr-*`, and `for-checks`, `for-list`, `frames-setint-seterr`,
  `select-case-block`, `select-leave`
* `bug-orig/compiler-seterr-*`, and the matrix programs whose source has a `SetErr` for each cell, with
  runtime errors on: `corpus_exprmatrix_*_c_{agree,base,fix1177}_01`, `compiler-expr-{1178,1189,1235}`

The four programs of the CD with an `ErrFail` (`INTERNET/TRITONBLITZ/TRITONBLITZ/DEMOS/TOOLMANAGER1`,
`1A`, `2`, `3`), which `corpus_cd` skips as plain text, were compiled by hand with both compilers: all
compile, each 64 bytes smaller (what they need is in `TODO.md`).
