# Tasks

Measurement only: no library, compiler or TED code changes, no result changes (no `PREV_INTENDED`); not an original bug (no bug-orig test, no `fixed`/`fixed-orig`/`extension` key). Each task is one commit (`tests: ...`) for one program of one step. A new loop gets its line in `tests/perf/budgets.txt` by the budget rule (two runs plus 1 % plus 3; `B~T` from five runs for a loop that waits for the blitter or follows the frame) and its target from `perf-original` or, for an `@rwe` program, its own pass with the tag `orig` after `ctest -R rwe_refbuild`; a loop without a target gets `-` and the reason in a comment. New loops go behind the existing ones; every existing line of the program is measured before and after, and one that leaves its budget stops the task (design.md, P2). A set-up that does not work drops its loop, named in the report (P4). Each task runs `ctest --preset host` and `ctest --preset perf` in the foreground and writes the per-loop values (port, target, ratio) into `reports/stepN.md` of this change; a loop 10 % or more behind its target is listed there for the coordinator (design.md, "Decisions of the user", 2).

## 1. Set-up

- [x] 1.1 The report moved into this change (`reports/hot-path-coverage.md`, git mv from the archived `rc27-library-performance`). Verify: the file is in `openspec/changes/perf-hot-path-coverage/reports/`, gone from the archive.
- [x] 1.2 The user's answers to design.md's open questions recorded by the coordinator (design.md, "Decisions of the user"); task 2.4 added. Verify: `openspec validate perf-hot-path-coverage --strict`.

## 2. Step 1: existing programs (about 12 loops)

- [x] 2.1 `banim.nextframe`: animlib `LoadAnim` of `CORPUS:data/intro.anim` (Amiga mode, before `BLITZ`), `InitAnim` on a 320 x 256 x 3 bitmap, `NextFrame` per loop iteration over the deltas (AnimLoop as in `anim5`); the value per frame. First check that animlib's `LoadAnim` accepts the file (ANIM5, op 5). Verify: `ctest --preset perf -R perf_banim`, the target from banim's `orig` pass (the CD's animlib), `anim5`/`anim7` within their budgets.
- [x] 2.2 `bchunky.p2c320`: richunkylib `PlanarToChunky` of the 320 x 256 x 8 bitmap into the 320 x 256 chunky bitmap the program already has; per call. Verify: `ctest --preset perf -R perf_bchunky`, target from bchunky's `orig` pass, the existing lines within their budgets. (Not built: PlanarToChunky has no code, P4; reports/step1.md.)
- [x] 2.3 `bgfx`: `sblit`, `stencil` (stencillib), `bblitst` (BBlit with a stencil shown, ShowStencil), `blockscroll` (scrolllib), `copybitmap` (bitmaplib), `showf`, `showb` (blitzcoplib, a dual-playfield slice), `shapespritehit` (collslib), `printq`, `printf` (Print of a Quick and a Float on the bitmap); a second 320 x 256 bitmap and the dual-playfield slice as set-up. Verify: `ctest --preset perf -R perf_bgfx` (the existing lines within their budgets, measured before and after), targets from `perf-original`; `bmapshapes` unchanged (its a600 values stay a comment, #1141).
- [x] 2.4 `bmod.vblfx`: a second module as a data spec next to `tests/corpus/data/t111_song.mod.spec` (notes on every row in all four voices, effects 0 to 4 and A, a row with B, D and F), played by the VBlank interrupt as `bmod.vblmod`; the value per frame, `B~T` from five runs. Verify: `ctest --preset perf -R perf_bmod`, the target from `perf-original`, the existing `bmod` lines within their budgets.
- [x] 2.5 `tests/README.md`, "The benchmark": the new loops of `banim`, `bchunky`, `bgfx` and `bmod` described. Verify: the program descriptions name every loop of step 1.

## 3. Step 2: new programs for the RWE CPU loops (after group 2)

- [x] 3.1 `bfx` (`; @rwe rifxlib rigfxlib`): `zoomx2`, `zoomx4`, `zoomx8`, `zoomxy`, `reducex2`, `derez`, `clearbitmap`, `fadeinbitmap`, `cpucls`, `mergebitplanes`, `paladjust` on two bitmaps with a pattern the program draws; first check that `ClearBitmap`/`FadeInBitmap` with delay 0 do not wait for frames. Verify: `ctest --preset perf -R perf_bfx`, targets from `perf_bfx.pass` (tag `orig`).
- [x] 3.2 `btrk` (`; @rwe ciatrklib ritrackerlib`): `playtracker`, `trackplay` per call (as `bmod.playmed`) on `t111_song.mod`, and the CIA interrupt per frame (as `bmod.vblmod`, the empty loop the one it runs under) if its runs are stable. Verify: `ctest --preset perf -R perf_btrk`, targets from its `orig` pass; the frame loop with `B~T` from five runs, or left out with the spread named. Done for the per-call loops (reports/step2.md: ciatrklib's `playtracker` has no target, the original's ciatrklib does not run on the a500; `trackplay`'s target from a variant program); the CIA interrupt per-frame loop is task 3.2a.
- [x] 3.2a `btrk`: the CIA interrupt per frame (`btrk.ciaint`, as `bmod.vblmod`) with bmod's settle pattern (`VWait 300`, the guard `btrk.settle`, `empty` last), after #1257. Verify: `ctest --preset perf -R perf_btrk`; `B~T` from fresh-snapshot runs, the target from the `orig` pass with the fix of #450's init (reports/step2.md).
- [x] 3.3 `bbomb` (`; @rwe blitzbomberslibtwo`): `starfield`, `drawbullet`, `erasebullet`, `killinvader` with a star table and sprite data built in memory. Verify: `ctest --preset perf -R perf_bbomb`, targets from its `orig` pass.
- [x] 3.4 `bcopfx` (`; @rwe ricopperfxlib`): `docolsplit`, `redocolsplit`, `coppermove` on a CopList with custom space. Verify: `ctest --preset perf -R perf_bcopfx`, targets from its `orig` pass.
- [x] 3.5 `tests/README.md`, "The benchmark": the four programs in the list and described. Verify: as 2.4.

## 4. Step 3: breadth in existing programs (after group 3; design.md, P1)

- [x] 4.1 `bdisp`: `dispscroll`, `disprainbow`, `disprgb`, `customcolors`, `dispcontrols`; first check which of them the a500's ECS CopList accepts. Verify: `ctest --preset perf -R perf_bdisp`, targets from `perf-original`.
- [x] 4.2 `bmisc`: `dofade`, `agargb`, `agapalrgb`, `red`, `cyclepalette`, `mixpalette`, `duplicatepalette`, `xflip`, `scale`, `rotate`, `infrontf`, `getasprite`, `qangle`; first check that the palette commands exist in the CD's palettelib. Verify: `ctest --preset perf -R perf_bmisc`. (Not built: `agargb`, AGARGB is Amiga mode only and needs graphics V39, P4; `scale` uses a new shape per call, the original hangs otherwise; reports/step3.md.)
- [x] 4.3 `bstr`: `replace`, `lcase`, `striplead`, `lset`, `centre`, `mkl`/`cvl`, `peeks`, `strq`, `strfmt`, `sortw`, `sorts`, `previtem`, `lastitem`, `addlast`, `pushpop`, `sortlist`. Verify: `ctest --preset perf -R perf_bstr` (the AllocMem-bound lines measured before and after, P2).
- [x] 4.4 `binput`: `gameb`, `mouseyspeed`, `blitzkey`; `bzone`: `jfire`, `jvert`, `jhoriz`, `allfire`. Verify: `ctest --preset perf -R 'perf_b(input|zone)'`.
- [x] 4.5 `bfns`: `shadowprint`, `fnsclipped`, `fnswidth`. Verify: `ctest --preset perf -R perf_bfns`, targets from its `orig` pass.
- [x] 4.6 `tests/README.md`, "The benchmark", for group 4. Verify: as 2.4.

## 5. Step 4 without bcode and bunpack (after group 4; design.md, P1)

- [x] 5.1 `blist` (`; @rwe rilinkedlistlib riamosfunclib`): `nextlistitem`, `getlistitem`, `addlistitem`/`dellistitem`, `copylong`, `fillmem`, `minmax`. Verify: `ctest --preset perf -R perf_blist`, targets from its `orig` pass.
- [x] 5.2 `bpoly` (polylib): `bitmappoly`, `renderpoly`; the Chunky commands only if a CustomChunky CopList works on the a500. Verify: `ctest --preset perf -R perf_bpoly`, targets from `perf-original`.
- [x] 5.3 `tests/README.md`, "The benchmark", for group 5. Verify: as 2.4.

## 6. Merge checks and close

- [x] 6.1 After every rebase onto a main that merged another change's `budgets.txt` lines or bench loops (`original-products-commands`, `console-break-option`): `ctest --preset perf`. Verify: passes, or the failing line is reported with its values. Done 2026-12-15 after all 19 library issues and #1036 were merged: `ctest --preset perf` 28/28 passed.
- [x] 6.2 `reports/summary.md`: every new loop with port, target and ratio; the loops 10 % or more behind their target with the library and the form of its code, for the coordinator's issues (design.md, "Decisions of the user", 2). Verify: one row per new line of `budgets.txt`.
- [x] 6.3 Acceptance as the user decides for a test-only batch (design.md, "Decisions of the user", 3): `ctest --preset perf`, `ctest --preset host`, a build without warnings. Verify: they pass.

## Workflow follow-up

- Sync the delta spec and archive the change after group 5 (or the last group the user keeps) is merged and pushed.
