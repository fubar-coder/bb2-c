# Tasks

## 1. The fix in shapeslib

- [x] 1.1 In `libs/acidlibs/shapeslib.c` `doshload_`, bound each DLTA column by the frame's height with a row counter (design, Decisions 1 and 2): a skip adds to the row; unique and run bytes are written only below the height, and their bytes are read in every case. Change the `BUG(orig) (#1193)` notes (head comment and delta loop) to `Fixed (#1193)`. Verify: clean rebuild with 0 warnings (`cmake --build --preset amiga`); `ctest --preset all -R 'shapeslib-(anim|loadshape-anim)'` passes, and the existing case of `shapeslib-anim-delta-bounds` now gives plane 1 $0304.
- [x] 1.2 Handle the end of the data (design, Decisions 3 to 5):
  - call the delta loop's `iffbyte`s and the DLTA's `ifffind` with `IJSRZ`;
  - at the end of the data, copy the frame's source into the frame again (for a short DLTA), or keep the copy (for a missing DLTA);
  - make the cookie when `autocook` is set, and end the load at `skipanim`.

  Verify: the same clean rebuild and tests as 1.1.

## 2. Test and docs

- [x] 2.1 In `tests/bug-orig/libs/shapeslib-anim-delta-bounds`, set `fixed-orig = 1193` and keep `[deviations."libs=cd"]`. Add the cases of the spec, each with its own generated `.anim.spec` staged in `files`:
  - a run past the last row;
  - unique bytes that start inside the frame and run past it, followed by an op for column 1;
  - a short DLTA (the file ends after the first of 3 ops);
  - no DLTA after the last ANHD.

  For each case, measure what the original does in the emulator. Declare its value in `[deviations."libs=cd"]`. If the original writes behind an allocation, run the case under the inject guard (`runwrap = "@INJECT@|guard"`, as `shapeslib-loadshape-depth-zero`) or move it into a test of its own that has the guard. Verify: `ctest --preset all -R shapeslib-anim-delta-bounds` shows the test FIXED; `ctest --preset bug-orig -N` no longer lists it; `ctest --preset originals -R shapeslib-anim-delta-bounds` passes with the declared deviations.

  Measured (the CD's shapeslib, emulator): skip past the row: plane 1 $EE04; run past the row: plane 1 $EE04 and a write behind the data (guard: "written behind an allocation of 12 bytes"); unique bytes: plane 1 rows $A304 and $A408 (inside the data, no guard needed); short DLTA: plane 0 $EEFF, plane 1 $FFFF; no DLTA: $FFFF and $FFFF; both write behind the data (guard report with the port's compiler) and, with the original compiler, crash or hang the run (declared as the abnormal end). The cases that write behind the data are tests of their own under the guard: `shapeslib-anim-delta-bounds-run`, `-short`, `-nodlta`.
- [x] 2.2 Add the kind-F row for #1193 to `docs/libs/deviations.md`, next to the shapeslib ANIM rows (#265, #266, #1072). Verify: the row names the original's behaviour (ops write into the next plane and behind the data; a short or missing DLTA is read as $FF bytes), the port's behaviour (bounded columns; a short or missing DLTA leaves the frame unchanged and ends the load) and the test.

## 3. Fix-scope and commit

- [x] 3.1 Before the commit, run fix-scope (`cmake --build --preset amiga --target fix-scope`; `tests/README.md`, "The operations"). Verify: it reports only the cases of `shapeslib-anim-delta-bounds`.
- [x] 3.2 Commit code, test and deviations row in one commit, with `Fixes #1193`. Name the changed results with `-DPREV_INTENDED` and in the commit message: shapeslib's library file in every variant, and the executables that link `LoadShape`. Propose the severity (by the level texts in `site/data/fixoverview.yaml`) and the topic in the report. Verify:
  - `git show --stat` lists exactly these files;
  - `ctest --preset host` passes;
  - the targeted prev comparison (`ctest --preset all` with `-DBLITZ2_PREV` and the PREV_INTENDED list) reports only the named results.

## Workflow follow-up

- Coordinator, after the merge: fix-scope again, then the targeted tests.
- Coordinator, before the push: the batch acceptance (clean rebuild, `all`, `bug-orig`, `originals`).
- After the push:
  - the site row and the row in `site/data/fixoverview.yaml`;
  - the label `fixed-in-port` on #1193;
  - archive the change.
