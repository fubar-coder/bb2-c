# Batch run of decimal-constant-intent (task 5.1)

Run by the coordinator on 2026-12-10 at c98e77585 plus the site commit
67a8742fe (the tree pushed as 3f29f6014 with the test fix below), clean
rebuild (`cmake --build --preset amiga --clean-first`), against the prev
build of the last push eb68a9ea6, with the union of the lists of
`prev-intended/` (2.2, 2.3, 3.2, 3.4, 3.5, 3.5-minus-runs, 3.5-decpoint,
3.6, 3.6-nonwhole; 30 entries, deduplicated) as `PREV_INTENDED`.

| Run | Result |
|---|---|
| build | no warnings |
| `ctest --preset all` | 3139 of 3140 |
| `ctest --preset bug-orig` | 7 of 26 passed: the same 19 open bugs fail on purpose |
| `ctest --preset originals` | 1858 of 1861 |

The prev comparison (part of `all`): every listed result differs, nothing
else; no CD source (`corpus_cd_prev`) and no corpus result changed.

Failures and what was done:

* `blitz2_warn_types__types_originals`: a test error of task 3.5 — the
  case `dp.l=(wp=36864)` (`decpattern`) is -1 in the port and 0 in
  blitz2 1.95 (#1298), and the test compares the cells. Fixed by
  3f29f6014 (`(wp=36864) AND 0`); port and originals' sides then passed.
* `blitz2_program_start_a1200` (all) and
  `bug_orig_record_ted_freeonly_allocnull_dangling` (originals): passed
  when run alone (load).
* `bug_orig_utillib_taskname_a6__a6_kept_originals`: fails also alone,
  in both cells (port and blitz2 1.95 with the CD's libraries: crash
  instead of the declared halt); not caused by this change; issue #1337.
