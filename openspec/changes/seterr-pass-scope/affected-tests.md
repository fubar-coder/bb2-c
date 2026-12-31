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
