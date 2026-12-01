# Condition branches: analysis for perf-fastpaths task 4.1

State: main at 9b6516466. Prototype and measurements on a throw-away
worktree build (removed); nothing committed. Line numbers are those of
9b6516466.

## Recommendation: go

A condition whose last code is a comparison's `Scc d0 : ext.w d0` can
branch on the condition codes. The change is small (about 20 lines in two
files), needs no new patch logic, covers every comparison kind (Byte, Word,
Long, Quick, Long/Quick exact, 48.16, Float, string) with one rule, and the
measured saving is the counted one: 12 to 14 cycles and 6 bytes per
condition. All bcmp loops fall below the original's values (table below).
PREV_INTENDED form: `ON` with the count (reason in "Executables").

Conditions for the go, all in the adjusted task list at the end:

1. The rule is "the comparison's `Scc`/`ext.w` is the last code of the
   condition", decided by a marker the emitter sets, not by reading the
   emitted bytes (AmiBlitz3's way, which misreads a constant; below).
2. The marker is cleared wherever the condition's evaluation moves `pc`
   back (the constant fold), so a stale marker can never match.
3. `And`/`Or`/`Not` chains, a comparison as a value and a value as a
   condition keep their code; branch chains are a later change, if at all.

## Where the chain is written

Both modes are one compiler core: `blitz2` and `blitz2-ab3` share
`doif2` and `cpoke`; no AB3 file writes a condition
(`grep -n 'doif\b\|dowhile\|dountil' programs/blitz2/src/*.c`: only
tokens1.c and the dispatch table compile.c:125-146).

The comparison's half, `Scc Dn : ext.w Dn`, type Word:

| place | file:line | original | code before the Scc |
|---|---|---|---|
| `cpoke` | programs/blitz2/src/eval.c:2567-2572 | blitz2.s:9322 | (the callers') |
| Byte/Word/Long/Quick handlers `doeqb`..`dogel` via `doXXcmp2` | eval.c:2575-2586, 2653-2673 | blitz2.s:9189-9226, 9300-9321 | `cmp.x D(r+1),D(r)` (`cmpit`, eval.c:2557) |
| Float `dofcmp` | eval.c:2706-2721 | blitz2.s:9229-9271 | `movea.l ffpbase,a6 : jsr -42(a6)` (SPCmp), then `docflib2` (move back, movem pull: nothing at the top, regat 0 and no saved register) |
| string `doeqs`..`doges` | eval.c:2724-2729 | blitz2.s:9273-9290 | `jsr strcomp` |
| `cmplq` (Long with Quick, #1177) | eval.c:2595-2630 | none | lt/ge: `neg.w : swap : ext.l : subx.l`; gt/le: `swap : ext.l : cmp.l`; eq/ne: `tst.w : bne.s +6 : swap : ext.l : cmp.l` |
| P5 comparison of 48.16 values (`ETY_EXACT`) | eval.c:7871-7886 | none | `sub.l d2,d0 : subx.l d3,d1 : or.l d1,d0` (eq/ne) or `tst.l d1` (lt/ge), own `p5w(scc) : p5w(0x4880)`, then `p5callout` (nothing at the top: r 0, nothing saved) |

The condition's half, `tst : beq.w`:

| place | file:line | original |
|---|---|---|
| `doif2`: `bakevalu`, the `tst` by type, `posbr` (`beq.w`, $6700 $FFFE), the ifnode with `brapc = pc` | programs/blitz2/src/tokens1.c:1119-1158 | blitz2.s:13275-13329 |
| the templates `thetst1`..`thetst5`, `posbr`, `negbr` | tokens1.c:51-58 | blitz2.s:12962 |
| `doif` (If), `dowhile` (kind `IFK_WHILE`) | tokens1.c:1105-1116 | blitz2.s:12974, 13272 |
| `dountil`: `doif`, then the displacement at `pc - 2` set to the Repeat's top | tokens1.c:1224-1245 | blitz2.s:13241 |
| `dounless` (negate, `negbr` = `bne.w`): not referenced, never written | tokens1.c:1098-1102 | blitz2.s:12971 |

The patches, all through the displacement word at `brapc - 2`:

| what | file:line | value |
|---|---|---|
| `doendif2` (EndIf, Wend, the end of a one-line If, Else's first half) | programs/blitz2/src/tokens2.c:913-929 | `W_(brapc - 2) = pc - brapc + 2`; for Wend first `bra.w` to `startpc` |
| `doelse` | tokens1.c:312-325 | `bra.w` placeholder, `doendif2`, then `brapc = pc` (the bra's word) |
| `dountil` | tokens1.c:1236-1242 | `W_(pc - 2) = firstrep->pc - (pc - 2)` |
| one-line If: `IFK_ONELINE`, ended at the line end | tokens1.c:1156; compile.c:1054-1062 | `doendif2` |

`Select`/`Case` is not `doif2`: it already writes `cmp.w (a7),d0 : bne.w`
(measured dump, `sel`). `For`/`Next` has its own compare code
(tokens2.c:1215-1230).

## How the branch is formed

After `bakevalu` in `doif2`: if the type got is Word and the comparison's
`ext.w d0` is the last word written, take the four bytes `Scc d0 : ext.w
d0` back and write `Bcc.w` with the inverse condition and the placeholder
displacement:

    cmp.l d1,d0 : slt d0 : ext.w d0 : tst.w d0 : beq.w L   (2+2+2+2+4)
    cmp.l d1,d0 : bge.w L                                  (2+4)

`Scc` is `$5xC0`, `Bcc` `$6x00` with the same condition nibble; the
inverse is the nibble XOR 1 (eq 7/ne 6, lt D/ge C, gt E/le F). For
`negbr` (unused) the condition itself.

Why no patch logic changes:

* `brapc` is still "pc after the branch" and the displacement word is
  still at `brapc - 2`; `doendif2`, `doelse` and `dountil` are unchanged.
  Measured: While's back branch, Until's back branch, Else and a nested
  block have the right displacements (dump below).
* The branch stays `.w`: the distance check (`bigiferr`, tokens2.c:925)
  and the limit are the same; the distance shrinks by 6 bytes per
  condition inside the block.
* The `Bcc.w` starts where the `Scc` started, so `cmplq`'s `bne.s +6`
  (eq/ne: a fraction, not equal) lands on the `Bcc` with Z clear, exactly
  the flags the `Scc` read. No own target is needed (design decision 12
  expected one).
* `cmplq`'s `subx.l` form: the branch reads N and V as the `slt`/`sge`
  did (`bge`/`blt`); Z is not read. gt/le use `cmp.l`, all flags valid.
* The P5 form: `or.l d1,d0` gives Z for eq/ne; `tst.l d1` after the
  `subx.l` gives N with V clear for lt/ge. The same flags as today's
  `Scc`.
* Float: the `Scc` already reads SPCmp's condition codes directly after
  the `jsr`; the branch reads the same. String: the same after `strcomp`.
* `bigpc` (the high-water mark) is already at the `ext.w`'s end; the
  branch ends there.
* Runtime error checking: each statement begins with `trap #1` and its
  block; the block's length word is computed from `pc`
  (`debugstuff`, compile.c:1142-1165) and came out right in the dump
  (`w_lt`: $18 = 10 + 14 bytes).

### How to know that the comparison is the last code

Prototype: `cpoke` (when `regat` is 0) and the P5 comparison record `pc`
after their `ext.w` and the `Scc` opcode; `doif2` clears the record before
`bakevalu` and compares it with `pc` afterwards. `pc` only grows while
code is written, so equality means nothing was written after the
comparison. Everything that follows a comparison (an `and.w`, `not.w`, a
conversion, `docflib2`'s move or movem, `p5callout`'s restore, the string
stack fix `addq.w #4,a7`, an `or.l` of `P5C_TEST`) moves `pc` on and keeps
today's code by itself.

One hole, to be closed in the real change: the constant fold runs the code
just written and sets `pc` back (eval.c:1512, 2530, 2541; the state
restore eval.c:1689). A folded comparison leaves a record above `pc`;
later code of the same condition could end exactly there. I could not
build a failing case (`If (1<2) AND aw`, `If (70000<80000) OR t(aw)`,
`If (3<4)+aw<bw`, `If #k=1` all compile right in the prototype), but
nothing excludes one. The change must clear the record at every place
that sets `pc` back during an evaluation. With that, equality is a proof.

Not recommended: reading the emitted bytes. `If $57C04880 Then` writes
`move.l #$57C04880,d0`, whose last two words are `seq d0 : ext.w d0`
(dump `const`).

## Which conditions qualify

Measured by a dump program (each form between two labels, the code words
printed; base and prototype; with and without runtime error checking):

| condition | today's end | prototype |
|---|---|---|
| Word `aw<bw`, Long `l=cnt`, Byte `ab>=bb`, Quick `x<=y` | `cmp : Scc : ext.w : tst.w : beq.w` | `cmp : Bcc.w` |
| Long/Quick `cnt<x`, `x>cnt` (subx), `cnt>x` (cmp), `cq=y` (two tests) | the same after cmplq's code | `subx.l : bge.w`; `cmp.l : ble.w`; `tst.w : bne.s +6 : swap : ext.l : cmp.l : bne.w` |
| 48.16 `n/2=Int(n/2)`, `n*y<x*y` | `or.l d1,d0 : seq`; `tst.l d1 : slt` | `or.l : bne.w`; `tst.l : bge.w` |
| Float `f1<f2`, `f1>=aw`, `Val(a$)=0` | `jsr -42(a6) : Scc ...` | `jsr -42(a6) : Bcc.w` |
| string `a$=b$`, `a$<"abc"+b$`, `Mid$(a$,1,1)="a"`, `Left$(..)=Right$(..)` | `jsr strcomp : Scc ...` | `jsr strcomp : Bcc.w` |
| operands with calls, arrays, functions: `Abs(aw)<bw`, `t(aw)<t(bw)`, `fq{aw}<bw`, `Len(a$)>2`, `Instr(a$,"b")>0`, `Peek.b(..)<0` | the same | the same |
| in parentheses `(aw<bw)` | the same | `Bcc.w` |
| a comparison of comparisons `(aw<bw)=(l>1)` | inner `Scc`s, outer `cmp.w : seq ...` | inner `Scc`s kept, outer `cmp.w : bne.w` |
| While, Until, block If with Else, nested If, one-line If with Else, `If a Then If b Then` | the same chain | `Bcc.w`, displacements right |

Keep their code (nothing to do, the record does not match):

| condition | today's end |
|---|---|
| `aw<bw AND l>1`, `While a AND b` | `Scc : ext.w` twice, `and.w d1,d0 : tst.w d0 : beq.w` |
| `NOT aw<bw` | `Scc : ext.w : not.w d0 : tst.w : beq.w` |
| a value `If aw`, `If Joyb(0)` | `move.w ..,d0 : tst.w d0 : beq.w` |
| a folded constant comparison `If 1<2`, `If #k=1` | `move.w #-1,d0 : tst.b d0 : beq.w` |
| a comparison as a value `c=aw<bw` | `Scc : ext.w : ext.l : move.l` (not `doif2`) |
| Select/Case | `cmp.w (a7),d0 : bne.w` already |

So "a lone comparison" is in fact "the condition's last operation is a
comparison", which also takes the parenthesised form and the comparison of
two comparisons. The spec requirement should say it that way.

## And/Or chains as branch chains: assessment

Not in this change; worth a later one only with a measured need.

* `And`/`Or` are value operators (bitwise, both sides always evaluated).
  A branch chain is the same value only when both sides are comparisons,
  and the same behaviour only when the right side has no effect and no
  runtime error (a function call, an array index check, a division).
* It needs the tree (the root an And/Or of comparisons), the right side
  evaluated in d0 instead of d1 (other code for the operand), and a
  second forward branch per condition: `ifnode` has one `brapc`
  (structs.h:214-219), so Else/EndIf/Wend patching would get a list.
* The gain: about 22 to 26 cycles per two-comparison chain and the
  skipped right side. On the CD 442 of 4214 conditions (10.5 %) are pure
  And or Or chains of comparisons, 25 mix And and Or.
* A cheaper step with no change of behaviour, also for later: the
  `tst.w d0` after `and.w`/`or.w`/`not.w` and after a `move.w ..,d0` of a
  value condition repeats flags the instruction before already set (4
  cycles, 2 bytes; 592 logic and 956 value conditions on the CD). It
  needs a wider "the last code set the flags of d0 in the type's width"
  record; not analysed further.

## AB3 mode and AmiBlitz3

* blitz2-ab3: the same `doif2`/`cpoke`; the prototype changes both
  compilers. No test compares blitz2-ab3's bytes with AmiBlitz3's
  (tests/README.md:1977-1986: against the original only outputs and
  errors count; :2797: AmiBlitz3's cells are not compared).
* AmiBlitz3 (`AmiBlitz/AmiBlitz3@f0414b11`,
  `Sourcecodes/Amiblitz3/Compiler/AmiBlitz3.ab3`) does this optimisation,
  but only with `OPTIMIZE` bit 0 (`optimize_integer`) and only for `If`:
  `cpoke` (14118-14140) leaves the `ext.w` out when the last token is If;
  `doif2` (21537-21720) then reads the word before `destpointer` and
  rewrites `Scc d0` ($5EC0, $5DC0, $57C0, $56C0, $5CC0, $5FC0) to the
  inverse `Bcc` (21649-21676), skipping the case of a `JSR` at -6
  (21647). Without the bit it writes BB2's chain. While and Until keep
  the chain there (the `ext.w` is written, the word does not match).
  It decides by the emitted bytes; a constant ending in such a word looks
  like a comparison to it (my reading of the code, not run).
* The port accepts `OPTIMIZE 1` with 68000 code (ab3dir.c:44-62) and
  would do the branch in both modes regardless of the bit. That is more
  than AmiBlitz3 does, with the same values.

## The saving

Counted (68000: `Scc Dn` 4 false / 6 true, `ext.w` 4, `tst.w` 4, `Bcc.w`
10 taken / 12 not taken):

| | today | branch | saving |
|---|---|---|---|
| condition true (the branch not taken) | 6+4+4+12 = 26 | 12 | 14 |
| condition false (the branch taken) | 4+4+4+10 = 22 | 10 | 12 |
| size | 10 bytes | 4 bytes | 6 bytes |

Measured (`perf_bcmp`, A500 cycle-exact, cycles per pass, two runs each;
`tests/perf/bench/bcmp.bas` extended in the worktree by the loops from
`ifwlt` on):

| loop | condition | base | prototype | difference | CD 2.10 |
|---|---|---|---|---|---|
| ltq | `If cnt<x` (true) | 109.1 / 109.1 | 95.2 / 95.2 | -13.9 | 107.0 |
| qgtl | `If x>cnt` (true) | 111.1 / 111.1 | 95.2 / 95.2 | -15.9 | 105.0 |
| leqq | `If cq=y` (true) | 115.1 / 115.1 | 101.2 / 101.2 | -13.9 | 107.0 |
| inteq | `If n/2=Int(n/2)` (48.16) | 243.1 / 243.1 | 229.2 / 229.2 | -13.9 | 1150.0 |
| qgtconst | `If x>1` | 90.6 / 90.6 | 76.7 / 76.7 | -13.9 | 90.5 |
| lgtconst | `If l>1` | 91.1 / 91.1 | 76.7 / 76.7 | -14.4 | 91.0 |
| whilelq | `While cnt<w` | 19.1 / 19.1 | 4.7 / 4.7 | -14.4 | 16.5 |
| ifwlt | `If aw<bw Then c=1` (Words, true) | 84.6 / 84.6 | 70.7 / 70.7 | -13.9 | - |
| ifwgt | `If aw>bw` (false) | 52.6 / 52.6 | 38.7 / 38.7 | -13.9 | - |
| ifwne | `If aw<>bw` (true) | 84.6 / 84.6 | 70.7 / 70.7 | -13.9 | - |
| iffl | `If f1<f2` (Float) | 343.1 / 343.1 | 328.1 / 328.1 | -15.0 | - |
| ifstr | `If a$=b$` (false) | 1090.1 / 1091.6 | 1078.2 / 1078.2 | -11.9 to -13.4 | - |
| ifblk | `If aw<bw : c=1 : Else : c=2 : EndIf` | 95.1 / 95.1 | 80.7 / 80.7 | -14.4 | - |
| until | `Repeat : cnt+1 : Until cnt>=w2` (false) | -11.4 / -9.4 | -21.3 / -21.3 | -9.9 to -11.9 | - |
| ifand | `If aw<bw AND l>1` (kept) | 133.1 / 133.1 | 134.7 / 134.7 | +1.6 | - |
| ifval | `If aw` (kept) | 58.6 / 58.6 | 56.7 / 56.7 | -1.9 | - |

The two unchanged loops move by 2 cycles (the code after them is 6 bytes
per condition nearer; the known layout effect), so the measured saving is
the counted 12 to 14 within that. ltq, qgtl, leqq and whilelq, the loops
above the original since #1177, end below it.

Other perf programs: their timed loops hold no condition (the 33 lone
conditions of `tests/perf/bench` outside bcmp are the `If t2<>th` of the
`tod` subroutine and set-up code); expect only layout moves of a few
cycles there. Not measured beyond bcmp.

## Size and how many executables change

Counted by a throw-away script over the detokenised sources (statement
`If`/`While`/`Until`, the condition classified by its text: And/Or/Not
present; exactly one comparison operator outside parentheses; none). The
classes are approximate: a type is not known from the text, an included
file counts for itself only.

| sources | conditions | last operation a comparison | And/Or/Not | a value | sources with at least one qualifying condition |
|---|---|---|---|---|---|
| the CD's 615 `.BB2` | 4214 | 2663 (63 %): 2318 numeric, 305 string, 40 in parentheses | 592 | 956 | 231; of the 416 that compile: 169 |
| tests/corpus (159 `.bas`) | 258 | 69 | 56 | 133 | 25 |
| tests/blitz2 (157) | 204 | 158 | 25 | 21 | 36, and see below |
| tests/bug-orig (1428) | 3441 | 1316 | 540 | 1585 | 180, and see below |
| tests/ab3 (278) | 2165 | 1017 | 131 | 1017 | 23, and see below |
| tests/perf/bench (20) | 42 | 34 | 3 | 5 | 20 |

* Size: 6 bytes per qualifying condition. Over the CD's sources that
  compile: 1599 conditions, 9594 bytes in 169 executables (57 bytes on
  average, 1446 bytes at most in one).
* Every test of the BASIC test model changes: the harness macros
  (`shared/basictest/macros.bas`:11, 20, 29: `If TLInit=0 Then Return`,
  `If TLCase(..)=0 Then Return`, `If TLFinal=0 Then Return`) are in every
  driver. That is every `blitz2_*`, `bug_orig_*`, `regression_*`,
  `corpus_exprmatrix_*` and `ab3_*` model test, each with its runtime
  error checking variant: well over a thousand entries.
* The CD passes: at least 169 rows each in `corpus_cd_prev` and
  `corpus_cd_ab3_prev` (more with includes and the `.bb` sources).
* No library file changes (the libraries are C; `prev_results` must pass
  without an entry).

**PREV_INTENDED form: `ON` with the count.** A list would have well over
a thousand entries, almost all "the harness has an If". Proposed check:
first `ctest -R prev_results` with `PREV_INTENDED` off (no library file
may differ), then `-DPREV_INTENDED=ON` for the rest; the commit message
names the count of differing results per pass from the runs' `prev differs
in:` lines and the classes that must not differ (programs without If,
While, Until whose last operation is a comparison). The comparison with
the original needs nothing: an executable that differs from the CD's is
informational (tests/README.md:1977-1984, 2059-2067, 2082-2084).

## Risks

| risk | finding |
|---|---|
| one-line `If c Then s`, `If c Then s Else t`, `If a Then If b Then s` | compiled right in the prototype (dump `one`, `one2`, `nest`); the patch code is unchanged |
| Else chains, nested blocks, While/Wend, Repeat/Until | displacements right in the dump; `brapc - 2` rule unchanged |
| branch distance `.s`/`.w` | always `.w`, as today; the limit check is unchanged and blocks get shorter |
| runtime error checking, the debugger's statement blocks | the `trap #1` block is written before the statement and its length from `pc`; right in the dump with runtime error checking on; the corpus and model tests with runtime errors: see "Tests of the prototype" |
| code that later reads the emitted bytes | the only readers of words behind `pc` are `dountil` (the displacement), `donext` (tokens2.c:1153) and tokens2.c:442, none of the condition's `Scc`; `idxnarrow` works on recorded leaves of an index, not on a condition |
| a stale record after a constant fold | real hole in the prototype, closed by clearing the record where `pc` goes back (above); the test of task 4.4 gets folded comparisons beside other operands |
| out of memory in pass 2 (`nomemleft`) | the record holds the opcode, so nothing is read back from the code area; `pc` arithmetic is the same with and without memory |
| two passes | the rule depends only on what the evaluation wrote, the same in both passes |
| d0 after the condition | today d0.w is the boolean after the branch; no compiled statement reads it (the next statement loads its own values). After the change d0 is what the comparison's code left (the left operand, a difference, a library's result) |
| tests that pin code bytes or sizes of a region with a condition | none found: every such test passes with the prototype |
| the trap mask of the executable comparisons and a literal `$4E41` | six test sources hit it after the change (below, "Tests of the prototype"); they are adapted in the code step |
| inline assembler of a user program that reads d0 after an `If` | possible in theory (d0.w is the boolean today, the left operand or a library result after). Not searched for: the test programs that run pass, the CD's sources are only compiled |
| AB3: `OPTIMIZE 1` programs | same code as without the bit; no byte comparison with AmiBlitz3 exists |

## Tests of the prototype

The prototype (the diff: `condition-branches/prototype.diff`; it has the
fold hole and is not the change) on a worktree build of 9b6516466, the
tests of `all` (`ctest -LE 'oracle|originals|bug-orig|bug-port|perf'`, 12
jobs, other agents' test runs on the machine at the same time), then the
AB3 and CD tests after the fetched archive data was linked in:

* first run: 2354 tests, 4 failed, 262 skipped (225 `ab3_*` and the CD
  passes for lack of the fetched data, the rest machine-specific);
  passed among others 1273 `bug_orig_*`, 391 `blitz2_*`, 130 `corpus_*`
  (with their runtime error passes), 56 `regression_*`, the host tests.
* second run (`ab3_*`, `corpus_cd*`, the failed ones): 237 tests, 233
  passed, none skipped; `corpus_cd`, `corpus_cd_ab3` and
  `corpus_cd_prev_check` pass (every CD source compiles to the same
  result in both modes).
* `ctest -L perf`: 19 of 19 pass (no loop of another program over its
  budget).

The four failures:

| test | cause | the change's? |
|---|---|---|
| `ab3_bb2_equivalence_runerr`: 6 of 775 sources `EXE DIFFERS` between the modes (`blitz2/array-index-code`, `intrinsic-asc`, `intrinsic-frac-lib`, `intrinsic-int-lib`, `intrinsic-len-lib`, `intrinsic-len`) | the trap mask of the comparison (`prevcmp_mask_traps`, tools/lib/prevcmp/prevcmp.c:223-227; `corpus_mask_traps`): it zeroes the 8 bytes behind every word `4E41` and searches on behind them. These six sources have `If Peek.w(a)=$4E41 Then Function Return 1` (their helper `runerrs{}`). With the branch the code is `move.w #$4E41,d1 : cmp.w d1,d0 : bne.w` and then the Then statement's real `trap #1`: the literal's mask covers exactly `B041 6600 disp 4E41` and swallows the real trap word, whose block (session-dependent addresses) stays unmasked. Verified on the two executables of `intrinsic-len`: after masking 3 bytes differ, at that place. Today 10 bytes follow the literal, so the trap survives by chance | yes, a test artefact: the six sources must not hold the literal (e.g. `If Peek.w(a)-1=$4E40`), or the mask must skip a `4E41` that is an immediate operand. The programs themselves run right (their `blitz2_*` tests pass in both variants) |
| `ted_ab`: `02-type: Cc expect: t01_int.bb2 differs from the expected contents (tok)` | `tests/ted-ab/scripts/02-type.expect` has no `NPrint "div0 long ",c/0` line; 283ab8214 (2026-12-01) put it back into `tests/corpus/tests/t01_int.bas` (855b3fcff had adapted the expect file to its removal). The saved file is 949 bytes, the expected 929 | no: main fails the same way; for the coordinator |
| `bug_orig_compiler_reloc32_one_block__reloc_block` | timeout at 180 s under load (twice); alone 137 s, passed (the main build's average: 69 s) | no |
| `corpusrun_bundle` | first run: the AmiBlitz3 files missing (status 77); second: "the hang check did not end it" under load; alone passed | no |

No test pins code bytes or a code size of a region with a condition: all
`blitz2_*` and `bug_orig_*` tests that count bytes or `JSR`s between
labels pass unchanged.

## Task list 4.3 to 4.6, adjusted

- 4.3 The requirement in `specs/compiler/fast-paths/spec.md`: "A
  condition whose last operation is a comparison branches on the
  condition codes" (not "a lone comparison": the parenthesised form and a
  comparison of two comparisons qualify, a folded constant comparison
  does not). Scenarios: every comparison operator; Byte, Word, Long,
  Quick, Long with Quick (lt/ge, gt/le, eq/ne), 48.16, Float, string;
  If, one-line If, While, Until, Else; kept code for And/Or/Not, a value,
  a comparison as a value; both modes, with and without runtime error
  checking; the values as before. Verify: `openspec validate
  perf-fastpaths --strict`.
- 4.4 Tests first, on main before the code: a BASIC test
  (`tests/blitz2/cond-branch.test.bas` with `.test.toml`, no key; an AB3
  twin) of the taken and the not-taken side of every form of 4.3,
  including: Long/Quick with and without a fraction on both sides of
  equality; 48.16 operands; Float and string operands; operands with
  calls, array elements and string functions; block If with Else, nested
  blocks, `If a Then If b Then`, While with a body, Repeat/Until; folded
  constant comparisons alone and beside other operands (`If (1<2) AND w`,
  `If (70000<80000) OR t(w)`, `If (3<4)+w<v`, `If #k=1`); a constant
  whose words look like a comparison (`If $57C04880`); the axis
  `runtime-errors`. Values only (no code bytes), so it passes on main and
  after. Perf: `bcmp.ifwlt` exists from task 1.2; add `bcmp.ifwge`
  (false side), `bcmp.iffl` (Float), `bcmp.ifstr` (string), `bcmp.until`
  and `bcmp.ifand` (kept code) on the unchanged code, own commit, TARGET
  from the CD's pass.
- 4.5 The code, one commit:
  - eval.c: a record "the comparison ended here" (`pc` and the `Scc`
    opcode), set by `cpoke` when `regat` is 0 and by the P5 comparison
    (eval.c:7884) after its `ext.w`; cleared at every place that sets
    `pc` back inside an evaluation (eval.c:1512, 1689, 2530, 2541; check
    for others with `grep -n 'pc = '`).
  - tokens1.c `doif2`: clear the record before `bakevalu`; after it, when
    the type is Word and the record equals `pc`: `pc -= 4`, write
    `Bcc.w` with the inverse condition (the condition itself under
    `negate`) and $FFFE; else today's code. Nothing else changes
    (`doendif2`, `doelse`, `dountil`, `cmplq`).
  - No change in exprfold.c, the host model of the fold (values only).
  - The six test sources with `If Peek.w(a)=$4E41` (`tests/blitz2/`
    `array-index-code`, `intrinsic-asc`, `intrinsic-frac-lib`,
    `intrinsic-int-lib`, `intrinsic-len-lib`, `intrinsic-len`
    `.test.bas`, helper `runerrs{}`): no literal `$4E41` in the code
    (`If Peek.w(a)-1=$4E40`), so that the trap mask does not swallow the
    next statement's trap; or the coordinator decides for a change of
    the mask instead (`tools/lib/prevcmp`, `tests/corpus/runner`, with
    their tests).
  - docs: the note on the condition's code where `docs/blitz2` describes
    `doif2`/`cpoke` (a DIFF comment at both places; kind and place of a
    deviations.md entry are the coordinator's: an optimisation, no issue).
  Verify: 4.4 in both modes, `blitz2_*`, `corpus*`, `ab3_*` including
  `ab3_bb2_equivalence` and `ab3_bb2_equivalence_runerr`,
  `ctest --preset host`; the bcmp loops faster by 12 to 14 cycles or
  named.
- 4.6 Budgets and results: every bcmp line set anew (the new measurement
  plus the margin), the comment block of bcmp in budgets.txt extended;
  other programs re-measured and a budget touched only where a loop moved
  beyond its margin. `prev_results` passes with `PREV_INTENDED` off;
  then `-DPREV_INTENDED=ON`, the counts per pass in
  `prev-intended/4.5-condbranch.txt` and in the commit message. Verify:
  `ctest --preset perf` twice; `ctest --preset all -R prev`.

## Open points for the coordinator

1. Go or no-go (the user).
2. `PREV_INTENDED=ON` with counts instead of a list: the user's or the
   coordinator's choice; the list form is impractical here.
3. Whether the requirement may say "last operation is a comparison"
   (wider than design decision 12's "lone comparison").
4. Unrelated to this change: `ted_ab` fails on main in `02-type`
   (`tests/ted-ab/scripts/02-type.expect` lacks the `c/0` line that
   283ab8214 put back into `t01_int.bas`).
5. The trap mask and a literal `$4E41`: adapt the six sources (proposed)
   or the mask.
6. Task 1.2 names only `bcmp.ifwlt` as the group 3 loop; 4.4 above adds
   five more loops. If the loops should come with 1.2, move them there.
