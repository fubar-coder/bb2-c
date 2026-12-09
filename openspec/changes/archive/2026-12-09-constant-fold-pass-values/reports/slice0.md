# Slice 0, task 1.0: the code after the predecessor's merge

Read on main at 29d6eadf7 (after `single-expression-emitter` task 6.2,
its archive and spec sync). design.md's Context was read at 79d270711
(the predecessor's task 5.4 E2).

## What changed since 79d270711

`git diff 79d270711 main -- programs/blitz2/src/` touches 8 files, 76
insertions and 65 deletions; in `eval.c`, `exprtyping.c` and `exprfold.c`
every changed line is a comment (e560e50d6, 3790dc492, 7ba4c531b: task
references dropped, function heads). The predecessor's remaining 5.4
work and its 6.x tasks added or removed no user of the block; the parts
it moved to a later change (`cmpconst`/`ownleft`, its design D7) are not
users of the block either. The line numbers in `eval.c` moved by 2 to 5
lines (comment edits).

## Line numbers (main 29d6eadf7; `eval.c` unless named)

| Routine / item | design.md | now |
|---|---|---|
| `rq_make`, `rq_op` (exprtyping.c) | 48, 74 | 48, 74 |
| `exprarith_dec_ffp` (exprarith.c) | 495 | 497 |
| `P5DEPTH` | | 5087 |
| `p5ffpq` | 5312 | 5316 |
| `p5today`, `p5todaybin` | 5591, 5629 | 5593, 5631 |
| `p5known` | | 5687 |
| `p5buildval`, `p5buildval1` | 5692, 5707 | 5694, 5709 |
| `p5hasflt` | 5798 | 5800 |
| `p5mathffp` (table; `p5spflt`, `p5spop`) | 5830 | 5832 |
| `p5ffpbuild`, `p5ffpbuild1` | 5842, (not named) | 5844, 5857 |
| `p5pifold` | 5902 | 5904 |
| `p5constsame`, `p5consteq`, `p5constmodfrac`, `p5raised`, `p5constlowered` | 5912-6030 | 5914, 5930, 5971, 6004, 6032 |
| `p5qval` | | 6119 |
| `p5encode` | 6141 | 6143 |
| `p5encode`'s Float case: `SPFlt`, `SPDiv` | | 6229, 6241-6242 |
| `p5litbuild` | 8221 | 8223 |
| `p5constbuild` | 8307 | 8309 |
| `p5buildvalue` | (not named) | 8347 |
| `p5foldchain`, `p5foldbuild` | 8362, 8387 | 8364, 8389 |
| `p5divzero` | 8421 | 8423 (prototype 410) |
| `p5constresult`, its refused branch | 8466, 8480 | 8468, 8482 |
| `p5constkeep` | 8519 | 8521 |
| `p5constapply` | 8530 | 8532 |
| `binopbuild`, its call of `p5divzero` | 1712 | 1652, 1716 |
| `p5end`, its call of `p5foldbuild` | 9243 | 9218, 9248 |

## Callers (calls only; comments left out)

- `p5today`: `p5divzero` 8435; `p5end` 9247, 9271.
- `p5todaybin`: `p5buildval1` 5761, 5773; `p5ffpbuild` 5892.
- `p5known`: `p5buildval` 5698; `p5ffpbuild` 5846; `p5foldchain` 8369.
- `p5buildval`: `p5buildval1` 5739, 5744, 5771; `p5ffpbuild` 5871;
  `p5constsame` 5923; `p5constbuild` 8314; `p5buildvalue` 8354;
  `p5divzero` 8442, 8446.
- `p5buildval1`: `p5buildval` 5702.
- `p5ffpbuild`: `p5buildval1` 5762; `p5ffpbuild1` 5882, 5894; `p5pifold`
  5906; `p5buildvalue` (8345-8361); `p5divzero` 8440.
- `p5ffpbuild1`: `p5ffpbuild` 5850 (the computation behind its cache).
- `p5mathffp`: `p5ffpbuild` 5871 (`exprfold_ffpfrom`).
- `p5hasflt`: itself 5807; `p5pifold` 5906.
- `p5pifold`: `p5encode` 6152; `p5constkeep` 8526.
- `p5constsame`: `p5consteq` 5936. `p5consteq`: `p5constkeep` 8525.
- `p5constmodfrac`: itself 5987; `p5constbuild` 8314; `p5constkeep` 8526.
- `p5raised`: `p5constlowered` 6046.
- `p5constlowered`: itself 6046; `p5constbuild` 8314; `p5constkeep` 8526.
- `p5constkeep`: `p5constconv` 8267 (called by `p5end`); `p5constapply`
  8559.
- `p5litbuild`: `p5constapply` 8562.
- `p5constbuild`: `p5end` 9315 (a Quick root of Float class).
- `p5buildvalue`: `p5foldchain` 8374; `p5foldbuild` 8399;
  `p5constresult`'s refused branch 8482; `p5constapply` 8576.
- `p5foldchain`: `p5foldbuild` 8398.
- `p5foldbuild`: itself 8404; `p5constapply` 8581; `p5end` 9248.
- `p5divzero`: `binopbuild` 1716.
- `p5constresult`: `p5end` 9250, 9397.
- `exprfold.c`'s register fold: used by `eval.c` (25 references) and its
  host test `programs/blitz2/tests/host/test_exprfold.cpp` only.
- Node fields of the block (`struct p5node`, 5110-5129): `tt` (5117),
  `bvr` (5122), `bvf` (5123), `bvk` (5124).

## Differences to design.md

1. **`p5buildvalue` (8347) is not in D8's list.** It gives a folded
   subtree's build value in its type (a Float by `p5ffpbuild`, else by
   `p5buildval`) and is called by `p5foldchain`, `p5foldbuild`, the refused
   branch of `p5constresult` (8482: "an operand of the assembler: a minus
   sign of a constant") and `p5constapply` (8576). All four callers go by
   D6/D8 (the refused branch is replaced by the classes' value, task 5.1),
   so it goes with them; D8 and task 5.1/5.2 should name it.
   `docs/blitz2/expression-tree.md` (lines 422, 536, 549) already names it
   among the build's values.
2. **`p5ffpbuild1` (5857) is not in D8's list either**: the computation
   behind `p5ffpbuild`'s cache (`bvf`); it goes or becomes the fallback's
   walk (D2.2) together with `p5ffpbuild`.
3. The node fields D8 calls "the build's value cache" are `bvr`, `bvf`
   and `bvk`. D8 also names `tt` as a field only the block uses; it is
   read outside the block's routines too (`p5constset`, `p5litconv`,
   `p5constapply`, `p5end`, `p5constresult`'s other branches): whether
   `tt` can go is decided in task 5.2 after those readers are checked.
4. The helpers between the block's routines (`p5literal`, `p5fits`,
   `p5exactconst`, `p5max`, `p5qquick`, `p5hasstr`, `p5constconv`) have
   callers outside the block and are not affected; `p5spflt`/`p5spop`
   stay with `p5mathffp` (the fallback).
5. The Context names `p5end` 9243 as `p5foldbuild`'s caller; the call
   is at 9248 inside `p5end` (9218). No other difference: no user of the
   block was added or removed after 79d270711.
