# Remaining mentions after the removal (task 10.3)

State: main at 1404b3c2a (2026-12-15).

## The wide grep

`git grep -i 'ab3\|blitz2-ab3\|amiblitz3\|BLITZ2_AB3\|ext\.h\|oracle'`
outside `archive/`, `openspec/changes/archive/` and this change: 295 files,
2239 lines. They fall into these kinds (design, "Kept mentions"):

- AmiBlitz3 as a source or reference: provenance and commit references,
  comparisons for people porting sources, fixes that follow AmiBlitz3,
  `#__debug`'s name and values, AmiBlitz3's token numbering, the RWE
  userlibs and their AmiBlitz3 reference binaries.
- AmiBlitz3's file formats (Q3a, C11): `shared/xtra` (`xtra_ab3*`,
  `xtra_is_ab3_xtra`), `tools/xtra`, `tools/bbsrc`, their tests and
  `xtra_ab3_examples`.
- The measured AmiBlitz3 column of the expression matrix ("Only AB3 mode
  leaves the matrix"): `tools/lib/exprmatrix` (`EM_AB3`), `measured.tsv`,
  `tools/exprmatrix/README.md`, `testing/expression-matrix`.
- TED's oracle (`tedoracle`, `ted-oracle.sha256`, `ted_oracle_reference`,
  "TED oracle" in the specs): not AmiBlitz3.
- `AB3C:`/`ab3c`: the name of the test drive and of the repository's
  earlier directory; `$00AB3C`: a hex value.
- The command line's option names modelled on AmiBlitz3's
  (`shared/cmdline`, `shared/edstub/edstub.h`) and the Q1 scenario
  `-mode ab3` as an unknown option.

## The narrow grep

`git grep -i -E 'ab3 mode|ab3-mode|blitz2-ab3|BLITZ2_AB3|\bext\.h|tests/ab3|tedstub-ab3|preset oracle|ab3cli|ab3job|ab3args|docs/ab3'`
outside `archive/` and `openspec/`:

- `README.md:101`, `TODO.md:460`: the one sentence that an AB3 mode may be
  planned anew later (design D9).
- `tests/README.md:5176`: a dated coverage measurement counted for both
  programs at its commit; kept as recorded.

In `openspec/`:

- The main specs `ab3-compat/*`, `testing/ab3-tests` and the AB3
  requirements of the other specs: removed by this change's deltas when it
  is archived (the archive commit deletes the emptied spec directories by
  hand, tasks.md "Workflow follow-up").
- `blitz-coverage`, `console-break-option`: kept as they are with the note
  of Q4; re-planned on blitz2-compiler before their work starts.

## The acceptance run (10.1, 10.2)

Clean rebuild with the prev build of 65190d11e, no PREV_INTENDED:

- Build: no warning.
- `all`: 3337/3338; `blitz2_program_start_a1200` timed out under load and
  passes alone. No result differs from the prev build.
- `bug-orig`: 7/26, the 19 open bugs REPRODUCED (as in the batch of
  2026-12-14).
- `originals`: 1954/1957. `bug_orig_utillib_taskname_a6__a6_kept_originals`
  (#1337, known); `bug_orig_record_ted_screenopen2_ignored` and
  `bug_orig_record_ted_screenopen2_label_blitz2` differ from their
  recordings ("1 allocations failed" instead of 5) — the same on
  65190d11e, before this change, so not caused by it.
- `site`: 24/24. Host tests with `-DHOST_SANITIZE=ON`: 318/318.
