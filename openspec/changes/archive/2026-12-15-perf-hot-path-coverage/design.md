# Design

## Context

`reports/hot-path-coverage.md` (moved here from the archived change `2026-12-04-rc27-library-performance`) reads `tests/perf/budgets.txt`, the bench programs and the command lists of `site/data/libraries/` and ranks the hot-path commands that have no loop or no target (section 2, 25 ranks), with a proposal in four steps (section 3). It is a reading, not a measurement: the risk column is a judgement from the form of the code, and some set-ups are marked "to verify".

The benchmark itself (`testing/performance-budgets`, `tests/README.md` "The benchmark") is unchanged: one session per program, the 32-bit CIA-B counter, the budget rule (two runs plus 1 % plus 3, or `B~T` from five runs), targets from `perf-original` or, for an `@rwe` program, from its own pass with the tag `orig` after `ctest -R rwe_refbuild`.

## Goals / Non-Goals

**Goals:** a loop with a budget and the original's target for every ranked gap of steps 1 to 4 except those the user left out; a report of each new loop's ratio to its target; the coverage stated as a requirement so that a later library gets its loops.

**Non-Goals:** optimising a library (a gap found here is decided on its own, as #1251 and #1253 were); `bmapshapes` targets; unpackers; `bcode`; the libraries the report leaves out on purpose (proposal, "Not in scope").

## Decisions by precedent

From the round entry "2026-12-04 RINextAnimFrame and hot-path coverage after the rc27 work" (`archive/2026-12-04-rc27-toolchain/decisions.md`, a recorded answer for this case, "the benchmark coverage"), quoted: "Die Punkte 4-8: Wie empfohlen - allerdings nicht sofort.":

- (4) an OpenSpec change of its own, the report moved here: this change.
- (5) step 1 first (about 12 loops in existing bench programs, animlib NextFrame among them), step 2 after it: task groups 2 and 3, in that order.
- (6) the bmapshapes a600 values stay a comment until #1141 is decided: no task.
- (7) unpackers are not counted as hot path: no `bunpack`; the spec's requirement excludes loading loops.
- (8) compiler code (`bcode`) in a compiler change of its own: not here.

The start condition ("nicht sofort", after the rc27 work) is met: `rc27-library-performance` is archived (9fd1f586e).

## Decisions of the planning agent (D-011, Plan and Monitor)

Taken by the planning agent, not the user; the coordinator records them.

- **P1 Steps 3 and 4 in this change.** The round entry names steps 1 and 2 only; the rest of the report's proposal (step 3, and `blist`, `bpoly` of step 4) is "the hot-path benchmark coverage" of point (4) as well. They are groups 4 and 5, each started only after the group before is merged. If the user wants them elsewhere or not at all, the tasks are removed with `openspec-update-change`. `Point: steps 3 and 4 inside this change — L2 Possible / I2 Medium / E2 Reasoned → Plan`
- **P2 New loops at the end of an existing program, the whole program measured again.** A loop added to a program moves the memory layout of the program and of its allocations (`tests/README.md`: in `bstr` the AllocMem loops moved by up to 2 % when a loop was added; the reason `bproc` is a program of its own). So the new loops go behind the existing ones (before `AMIGA` and the output), every line of the program is measured with two runs (five for `B~T` lines) before and after, and an existing line that leaves its budget stops the task: it is returned to the coordinator with the values (a budget that goes up is a named decision, `tests/README.md`, "Changing a budget"). `Point: existing lines of bgfx move out of their budgets — L2 Possible / I2 Medium / E2 Reasoned → Plan`
- **P3 One commit per program and step** (`tests: ...`), with the measured values, the new budget lines and their targets in the message; the order inside step 1 by the report's rank: `banim.nextframe` (rank 1), `bchunky.p2c320` (rank 3), then `bgfx` (ranks 5, 6, 9, 14 and the `ShapeSpriteHit` of rank 22). `Point: order inside step 1 — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`
- **P4 A set-up marked "to verify" that does not work drops its loop**, named in the task's report with the reason (e.g. INTRO.ANIM not accepted by animlib's `LoadAnim`, `ClearBitmap` with delay 0 still waiting for frames, a display command the a500's ECS CopList refuses); no workaround in the library. `Point: a loop of the report cannot be built — L2 Possible / I1 Low / E1 Assumption → Monitor`
- **P5 The spec gets two added requirements** (`testing/performance-budgets`, "The hot path of the libraries has loops", "A hot-path loop has the original's target") rather than a list of commands: the list lives in `tests/README.md`, where the programs are described. `Point: the requirement's wording — L2 Possible / I2 Medium / E2 Reasoned → Plan`

## Decisions of the user

Answered 2026-12-04 (`archive/2026-12-04-rc27-toolchain/decisions.md`, entry "perf-hot-path-coverage:
the four open questions"):

1. **trackerlib's playroutine.** `bmod.vblmod` runs a module without
   effects (`tests/corpus/data/t111_song.mod.spec`): the effect paths of
   `mt_music` (`libs/acidlibs/trackerlib.c:322-445`) and the row commands
   B to F never run, and its tolerance (2418~120) is larger than #1255's
   cost. Step 1 gets a loop `bmod.vblfx` with a second module (a new data
   spec: notes on every row in all four voices, effects 0 to 4 and A, a
   B/D/F row), target by `perf-original` (task 2.4).
2. **A new loop 10 % or more behind its target** gets its budget from the
   measurement and a row with port, target and ratio in `reports/`; the
   coordinator opens one issue per library for an analysis outside this
   change.
3. **Acceptance of a batch of this change** (only `tests/perf`, docs,
   OpenSpec): `ctest --preset perf`, `ctest --preset host` and a build
   without warnings; no full run.
4. **Steps 3 and 4** (without `bcode`, `bunpack`) stay in this change as
   groups 4 and 5 (P1).

## Overlaps

Open changes that edit the same files:

- `tests/perf/budgets.txt`: `original-products-commands` (task 4.2: `bmath.mulbb2`, `bmath.qmulbb2`) and `console-break-option` (task 4.3: an NPrint-to-NIL line, program not named). The lines are appended by program; a conflict is textual. No order is set: whichever merges later rebases and runs `ctest --preset perf` (task 6.1). If `console-break-option` puts its NPrint loop into `bgfx`, the layout effect of P2 applies to both; the later one measures the whole program again. `Point: overlap on budgets.txt and possibly bgfx.bas — L2 Possible / I1 Low / E2 Reasoned → Monitor`
- `tests/README.md` ("The benchmark"): neither open change names it in its tasks.

## Risks / Trade-offs

- **A loop's target cannot be measured** (the CD's library lacks a command form; the CD's library crashes on Kickstart 1.3 as rimapshapeslib does): the line keeps `-` and the reason, as the requirement allows; no machine change for one program without the user (the `bmapshapes` precedent).
- **Loops that follow the frame** (`showf`, `showb`, the CIA player of `btrk`): need `B~T` from five runs; the frame value needs bmod's layout-independent form (the empty loop is the loop the interrupt runs under).
- **Session time**: `bgfx` grows by about 10 loops; the preset runs programs side by side, so only `perf_bgfx`'s own time grows. Keep `N` so that one loop stays below a few seconds of emulated time.
- **The report's ranking is a guess** (its "Method and limits"); a loop that measures at or below its target is still kept: it guards the command from now on.

## Migration Plan

None: tests and docs only. Sync the delta spec and archive the change when its last group is merged and pushed.

## Findings of groups 4 and 5

Recorded during the implementation (2026-12-14); the values are in
`reports/step3.md`, `reports/step4.md` and `reports/summary.md`.

- **Palette numbers:** the Palette object allows 0 to 3 (maximum 4). A
  first `bmisc` with palettes 4 to 6 wrote behind the objects (runtime
  error checking is off in the benchmark) and ended in a Software error in
  both configurations; the loops reuse palettes 1 to 3.
- **#229 in a benchmark set-up:** the original's `InitPalette` writes no
  end mark into the cycle table, so `SetCycle`/`CyclePalette` on such a
  palette run behind it (an alert `81000009` at the end). The set-up writes
  the end mark itself (`Poke.w Addr Palette(3)+6,-1`), outside the measured
  loop, as `bfx` pokes the bitmap word for `MergeBitplanes`.
- **AGARGB** (P4): Amiga mode only, `LoadRGB32` of graphics V39: no loop on
  the a500.
- **A repeated Scale under the original** (`reports/step3.md`, "Open
  points"): the hang seen while building the loop was not reproducible
  (#1410, closed); the loop uses a new shape per call.
- **The Chunky commands of polylib** (task 5.2) run on the a500: a
  `CustomChunky` CopList is built in memory (its display needs AGA), and
  `ChunkyPoly` fills it in both configurations; `bpoly.chunkypoly` is kept.
- **rilinkedlistlib's DelListItem** in the original frees a wrong address
  (#729); the session runs to its end, so `blist.addlistitem`'s target is
  that of the defect.
- **Order of the groups (P1):** groups 4 and 5 were implemented in one
  branch on 2026-12-14 (the coordinator's brief: the remaining open tasks),
  not group 5 after the merge of group 4.
