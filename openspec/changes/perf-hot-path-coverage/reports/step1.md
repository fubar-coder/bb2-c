# Step 1: measured values

Per new loop: port (two runs, main 99c9abd14 plus the task's commit), target
(`perf_NAME.pass`, tag `orig`, after `ctest -R rwe_refbuild`, or
`perf-original`), ratio port / target. A loop 10 % or more behind its target
is marked **behind**: it is listed for the coordinator, not fixed.

| Loop | Port | Target | Ratio | Note |
|------|------|--------|-------|------|
| `banim.nextframe` | 471504.6, 471504.1 | 210304.3, 210305.7 | 2.24 | **behind**: acidlibs animlib `NextFrame` (`libs/acidlibs/animlib.c`, plain C byte loops with a per-byte `eor` test); the ANIM5 file is accepted by `LoadAnim`; budget 476223 |

Existing lines of `banim` before and after: `anim5` 196915 / 196914, `anim7`
97556 / 97543 (within their budgets).

## bchunky.p2c320: dropped (design.md P4)

`PlanarToChunky` is a command that does nothing in the original and in
the port (`libs/userlibs/rwe/richunkylib.c`: "no code (RTS)"; the site
text says "the command was never written"). A loop of it measures an
`RTS`, there is no 320 x 256 conversion to measure; the report's rank 3
rested on the help line. No line in `budgets.txt`, `bchunky` unchanged.
The existing `bchunky` lines were measured (port: raycast1 219.7,
raycast10 574.2, raycast100 4097.0, raycast200 8016.8, c2p320 6243171.7:
within their budgets).

## bgfx

Port: five runs (main 99c9abd14 plus the task); target: two runs of
`perf_bgfx.pass` with the tag `orig`. All ten loops within 10 % of the
target; none is `B~T` (spread at most 4 cycles, `stencil` 322 of 189652).

| Loop | Port (max of 5 runs) | Target | Ratio | Budget |
|------|------|--------|-------|--------|
| `bgfx.sblit` | 2716.1 | 2709.9 | 1.00 | 2747 |
| `bgfx.stencil` | 189652.4 | 189216.7 | 1.00 | 191552 |
| `bgfx.bblitst` | 26226.8 | 26018.2 | 1.01 | 26493 |
| `bgfx.blockscroll` | 85184.8 | 85216.3 | 1.00 | 86040 |
| `bgfx.copybitmap` | 372484.0 | 498221.5 | 0.75 | 376212 |
| `bgfx.showf` | 620.7 | 645.9 | 0.96 | 630 |
| `bgfx.showb` | 645.2 | 654.1 | 0.99 | 655 |
| `bgfx.shapespritehit` | 370.4 | 408.7 | 0.91 | 378 |
| `bgfx.printq` | 18789.8 | 19801.1 | 0.95 | 18981 |
| `bgfx.printf` | 21280.8 | 20812.6 | 1.02 | 21497 |

The 48 existing lines of `bgfx` before and after: the largest change is
2.3 cycles (`polyf3`), all within their budgets. `bmapshapes` unchanged.

## bmod.vblfx

Set-up: `tests/perf/data/bmod_fx.mod.spec` (not next to `t111_song.mod.spec`:
`tests/corpus/CMakeLists.txt`'s `corpus_data_check` fails the configure for a
description in `tests/corpus/data` that no corpus source names; `tests/perf/
CMakeLists.txt` takes the corpus description if there is one, else its own).
A note in every voice of every row of two patterns, effects 0 to 4 and A in
turn; row 10 has F06, D04 and B (jump to the other pattern), so the song
loops through all of them. `LoadModule 1`, played after PlayMed with
`VWait : PlayModule 1`, the value per frame as `vblmod`.

| Loop | Port | Target | Ratio | Budget |
|------|------|--------|-------|--------|
| `bmod.vblfx` | 3831.4 to 3832.2 (5 runs), 3932.5 to 3948.9 (3 runs, snapshots made anew) | 3910.4, 3925.3 | 0.98 / 1.01 | 3949~236 |

Existing lines in the same runs: `vblmod` 2174.6 to 2177.5 and, with the
snapshot made anew, 2278.9 to 2295.6 (budget 2418~120; the run before the
new loop was added: 2116.7), `playmed` 9782.2 to 9784.2 (9796~7): all within
their budgets. The run before the loop was added gave `vblmod` 2116.7, lower
than the old comments' 2298 to 2328; it is not a layout effect of this task
(only the staged data file had been added then) but the first run of a new
build directory's snapshot, which the README names.
