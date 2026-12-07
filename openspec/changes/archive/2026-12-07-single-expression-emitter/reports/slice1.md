# Slice 1: the pass reaches the build's forms (task 2.5)

The commits of slice 1 on main e80cc740a: 9bb889e5c (task 2.1, W1/W2 and
the run-time conversions of constants), 644d97d96 (2.2, W3), 7f0e1f635
(2.3, W4), 62027a2e4 (2.4, W5). Their `PREV_INTENDED` lists are
`prev-intended/slice1-2.1.txt` (501 entries), `slice1-2.2.txt` (3),
`slice1-2.3.txt` (empty) and `slice1-2.4.txt` (86); every prev run with
`PREV_NOTLARGER` on, no `PREV_GROW`. Findings per task: design.md,
"Findings of slice 1".

## Sizes of the programs

| Program | main e80cc740a | after slice 1 | Difference |
|---|---|---|---|
| `blitz2` (`blitz2-compiler`) | 213,460 | 216,892 | +3,432 |
| `tedstub-c` | 183,096 | 186,404 | +3,308 |
| `ted` | 247,224 | 250,572 | +3,348 |
| `blitz2-ab3` | not built | not built | AB3 mode suspended |

The compiler grows by the new code of the pass (`exprarith_lit_conv`,
`p5litconv`, `p5litbuild`, `p5constconv`, `p5constbuild`, `p5constset`,
`p5modpow2whole`, `p5idxnarrow`, `p5wordval`, `p5convafter`); 2,488 of
it with task 2.1 (64-bit arithmetic of the literal conversion). Slice 2
removes `p5same` and its helpers.

## The benchmark (cycles per call, A500)

"main" is the value the gate's budgets were measured from (main
c60fda8f6, the analysis's `bse.table` for bexpr, the analysis's table
for bmath); "commit" the slice's last commit (one run of
`ctest --preset perf`); "p5same off" the scratch build (not committed)
of the same commit.

| Loop | main | commit | p5same off | budget |
|---|---|---|---|---|
| bexpr.qconst `q=0.9` | 29.8 | 29.8 | 29.8 | 34 |
| bexpr.fconst `f=0.5` | 30.0 | 29.8 | 30.0 | 34 |
| bexpr.fnegconst `f=-2.5` | 115.1 | 31.7 | 31.8 | 120 -> 36 |
| bexpr.lconstf `l=1.9` | 195.0 | 29.7 | 29.8 | 201 -> 34 |
| bexpr.lmulf `f=l*f1` | 989.5 | 989.6 | 987.6 | 1003 |
| bexpr.qaddf `f=x+f1` | 605.1 | 605.3 | 607.2 | 615 |
| bexpr.idx2 `c=a2(w1,w2)` | 249.1 | 247.3 | 247.3 | 255 |
| bexpr.idx2c `c=a2(1,2)` | 238.9 | 238.9 | 238.9 | 245 |
| bexpr.idx2l `c=a2(l1,l2)` | 250.8 | 252.7 | 252.6 | 257 |
| bexpr.idx2e `c=a2(w1+1,w2+1)` | 292.7 | 292.7 | 290.9 | 299 |
| bexpr.idx2w `c=a2(1,jw*kw)` | 307.5 | 307.5 | 307.5 | 314 |
| bexpr.wneg `l=-1` | 35.3 | 29.9 | 29.8 | 39 -> 34 |
| bexpr.wplusl `l=w1+l1` | 58.8 | 57.0 | 57.1 | 63 |
| bexpr.lmod256 `c=l MOD 256` | 61.1 | 62.9 | 50.7 | 67 |
| bexpr.qparm `q=QLimit(0.9,0,1)` | 125.1 | 125.1 | 125.2 | 128 |
| bexpr.fmul2 `f=2*f1` | 578.4 | 578.4 | 578.4 | 588 |
| bmath.lmod16 `c=a MOD 16` | 63.0 | 63.3 | 49.0 | 67 |
| bmath.bmod16 | 45.1 | 45.1 | 39.0 | 51 |
| bmath.wmod16 | 40.9 | 41.0 | 33.0 | 46 |
| bmath.fndiv | 2,760.2 | 2,760.3 | 2,760.4 | 2,793 |

With `p5same` off before slice 1 (the analysis's V1) qconst was 186.9,
fconst 209.3, fnegconst 369.3, lmulf 1025.9, qaddf 643.9, lmod256 569.0,
qparm 281.0, idx2w 446.9, bmath.lmod16 528.8, bmod16 258.7, wmod16
248.9, fndiv 2798.1. Every loop of every benchmark program is within its
budget on the commit and with `p5same` off; no loop is slower than main.

## The scratch build with `p5same` off, measured as the analysis did

Every prev comparison (`ctest --preset all -R
'prev|corpus|compiler_|ab3_|site_examples|ted_ab'`) of the scratch build
against the slice's last commit 62027a2e4 as prev: no output, result,
line or message differs (the corpus passes with and without runtime error
checking, the serial passes, the site examples' runs, the CD table, every
model test); the differing executables were compared by the analysis's
throw-away scripts (objdump of both, addresses normalised, GNU diff,
68000 cycle tables; `tasks/single-emitter-data/scripts` of the decisions
repository), the perf sources that compile alone by two volamos compiles.
Not built: tests/ab3 (AB3 mode suspended).

### Size per program (scratch against the commit)

| Set | Programs | Differ | Sum of size differences | Range | Program code | Library code |
|---|---|---|---|---|---|---|
| corpus (runtime errors off) | 148 | 50 | -64 | -52 .. 0 | -70 | +6 |
| corpus with runtime errors on | 276 | 67 | -68 | -52 .. 0 | -70 | +2 |
| corpus serial passes | 6 | 2 | 0 | 0 | 0 | 0 |
| site examples (compile, rwe_1999 compile and run) | 98 | 10 | 0 | 0 | -8 | +8 |
| perf sources that compile alone | 13 | 13 | -36 | -16 .. 0 | -46 | +10 |
| CD sources (`corpus_cd_prev`) | 724 | 147 | -132 | 23 larger, 24 smaller | | |
| tests/blitz2 drivers | 154 | 148 | -436 | -140 .. +12 | -420 | -4 |
| bug-orig compiler drivers | 220 | 214 | -4,096 | -204 .. 0 | -4,074 | -22 |
| regression drivers | 25 | 25 | -16 | -16 .. 0 | -18 | +2 |
| expression matrix drivers | 94 | 94 | -32,764 | -1,720 .. 0 | -31,812 | -760 |
| tests/ab3 drivers | - | - | - | - | - | - |

(The corpus rows count each program once per configuration of the pass
file.)

### Kinds of difference

Sites as in the analysis; "moved": a site that adds an instruction paired
with one that removes the same instruction elsewhere in the program (the
conversion written after the fetch instead of at the operation, Z1; a
constant loaded in the operation's type instead of extended, Z2), which
the analysis counted in "same cost". "L": sites in loops.

| Set | Sites | Reordered | Moved | Same cost | Better, inline | Better, fewer calls | Worse, inline | Worse, more calls | Data |
|---|---|---|---|---|---|---|---|---|---|
| corpus (off) | 267 | 87 (38 L) | 58 (48 L) | 113 (65 L) | 7: -18 B, -36 cyc | 2: -52 B, -196 cyc | **0** | **0** | 0 |
| corpus (on) | 4,430 | 85 | 58 | 628 | 488: -12 B | 9: -52 B | 734: +0 B | 13: +0 B | 2,415 |
| corpus serial (on) | 309 | 1 | 0 | 26 | 19 | 0 | 34: +0 B | 0 | 229 |
| perf sources | 140 | 107 (107 L) | 0 | 16 (15 L) | 17: -46 B, -118 cyc | 0 | **0** | **0** | 0 |
| site examples | 12 | 0 | 0 | 8 | 4: -8 B, -16 cyc | 0 | **0** | **0** | 0 |
| tests/blitz2 | 1,157 | 95 | 42 | 760 | 68: -342 B, -808 cyc | 5: -56 B | 11: +64 B, +142 cyc (0 L) | 1: +50 B, +188 cyc (0 L) | 175 |
| bug-orig | 1,153 | 67 | 36 | 380 | 219: -1,138 B, -4,542 cyc | 241: -2,704 B, -11,368 cyc | 44: +160 B, +654 cyc (0 L) | 1: +4 B, +18 cyc (0 L) | 165 |
| regression | 37 | 2 | 0 | 32 | 0 | 1: -18 B, -76 cyc | 1: +0 B, +4 cyc | 0 | 1 |
| expression matrix | 24,325 | 1,716 | 684 | 1,299 | 4,336: -12,592 B, -55,158 cyc | 1,319: -17,330 B, -70,244 cyc | 1,650: +844 B | 51: +0 B | 13,270 |

No worse site is left on the corpus, the perf sources and the site
examples. The "worse" sites of the sets compiled with runtime error
checking that change no byte (corpus on 734 + 13, serial 34, regression
1, and most of the matrix's and the drivers' `-runerrs` ones) are the
words of the line table behind each `trap #1` that objdump decodes as
instructions; their values move with the code addresses. None is
code.

### The remaining worse sites, by form (all outside loops)

| Set | Sites | Form (main's commit -> p5same off) | Bytes, cycles | Example |
|---|---|---|---|---|
| tests/blitz2 | 4 | five `move.w #K,Dn` -> `move.l #K,Dn` (Word arguments of a library call) | +40 B, +80 | expr-libcalls @f10 |
| tests/blitz2 | 2 | `move.l #K,Dn` -> `move.l #K,Dn ; swap ; clr.w` (a whole constant converted at run time) | +8 B, +16 | expr-tsr-destination @418 |
| tests/blitz2 | 1 | `move.l #K` -> `move.l #K ; move.l #K ; not.l ; sub.l` (a fold left to run time) | +10 B, +26 | expr-build @2d6 |
| tests/blitz2 | 1 | two loads -> FFP calls (SPFlt and two library calls) | +50 B, +188, +3 calls | expr-pair-call @17d6 |
| tests/blitz2 | 1 | inserted `clr.w ; swap ; ext.l` (a Quick taken as a Long) | +6 B, +12 | expr-tsr-div-beside-quick @64a |
| bug-orig | 40 | inserted `movea.l ffpbase,a6` (the load SPNeg made before is now made at the next FFP call; the SPNeg site is a "better" one) | +4 B each | compiler-expr-1189-pl-b-01 @c1e |
| bug-orig | 1 | an SPFlt call before the operand loads | +4 B, +18 | compiler-quick-long-arith @838 |
| matrix | 48 | inserted `movea.l ffpbase,a6`, as above | +192 B | pf-b-agree-01 @11c6 |
| matrix | 24 + 12 + 12 | `move.l #K` -> `move.l #K ; move.l #K ; clr.w ; swap ; lsl.l / lsr.l / asr.l` (a shift of two constants computed at run time) | +12 B each | pq-a-base-01 @43e4 |
| matrix | 20 + 6 | inserted `ext.l` / `clr.w ; swap ; ext.l` in an index with runtime error checking | +2 / +6 B | i1-i-c-base-01-runerrs @621e |

CD sources larger with `p5same` off (sizes from `corpus_cd_prev`): +96
BUM9B NIGEL_3D FUN_EXAMPLE1, 2, 3, 4, 4AGA, 5, 6, 6AGA, 7AGA,
FUN_MATRIX, FUN_OBJECTS and BUM10A USERCODE2/FUN_MATRIX; +76
FUN_EXAMPLE9; +24 BLITZ_MANUAL INITSOUND; +20 CUBERENDER, SPHERE; +16
ART5; +12 PGC/SIN, BLITZ_MANUAL SIN, TAN; +8 BELLCURVE, BLITZ_MANUAL COS;
+4 PGC. Every one of them computes a constant expression with `Pi`
(`thi.f=theta*(Pi/180.0)` in FUN_MATRIX's include FUN_VECTORS,
`yra.q=yr*(Pi/180)`, `Sin((Pi/180.0)*angle)`, `Sin((2*Pi)*n/3600)`,
`co.f=Pi/32/2`, `Rnd(2*Pi)`): the build folds it by running its code
(`constfold`), one `move.l #FFP,d1`; the pass does not take `Pi` (a
token's value, no literal) as a folded constant and computes the
operation at run time. The form, from FUN_MATRIX compiled alone by
volamos (23,916 -> 24,012 bytes; the line table behind the `trap #1`
skipped): `move.l #$8EFA353B,d1` (Pi/180) -> `move.l #$C90FDB42,d1 ;
move.l #$B4000048,d2 ; movem.l d0,-(a7) ; move.l d1,d0 ; move.l d2,d1 ;
jsr SPDiv(a6) ; move.l d0,d1 ; movem.l (a7)+,d0` (+16 bytes and an SPDiv
call per execution, at each such site of FUN_MATRIX).

### Hot path (D-032)

No remaining worse site is in a loop of the corpus, the perf sources or
the site examples, and every benchmark loop is within its budget with
`p5same` off. One remaining form is a hot-path loss for slice 2: a
constant expression with `Pi` (above) costs an SPDiv or SPMul call per
execution where main has one move; in the CD's 3D demos it lies in the
rotation code that runs per frame. The other remaining forms are outside
loops in test drivers (the constant shift and the expr-build fold are
constant folding, slice 3's subject; the Word arguments of a library
call, the pair call and the index conversions with runtime error checking
need a look before `p5same` goes).

## Addendum: task 2.6 (the remaining losses with `p5same` off)

The scratch build of task 2.6's commit with `p5same` forced off, measured
as above against main ef5399f67 as prev: every prev comparison (`ctest
-R 'prev|corpus|compiler_|ab3_|site_examples|ted_ab'`), the differing
executables by the analysis's scripts; no output, result, line or
message differs (the failing tests are the executables that differ, the
selftests and the bug-orig test that reproduces on purpose). The other
sets and the benchmark are as in the table above: the change touches
only expressions with `Pi`, which none of the drivers, the corpus, the
perf sources and the site examples has outside the new test `const-pi`
and `expr-leaves`; the perf sources that compile alone are -36 bytes in
sum (-16 .. 0) as before; `ctest --preset perf` passes on the commit and
with `p5same` off. What changed (design.md, "Findings of slice 1", task
2.6): `Pi` is a constant of the pass, a Float beside every operand, and a
folded subtree with it is written by the pass from the build's FFP value.

### The four forms, before and after

| Form | Before (task 2.5, `p5same` off) | After (task 2.6, `p5same` off) |
|---|---|---|
| A constant expression with `Pi` (`thi.f=theta*(Pi/180.0)`, `yra.q=yr*(Pi/180)`, `Sin((2*Pi)*n/3600)`, `co.f=Pi/32/2`) | the operation at run time (SPDiv or SPMul per execution); 23 CD sources larger than main, up to +96 bytes | one `move.l #FFP` as main (`Pi/180.0` is `move.l #$8EFA353B`); a Quick or whole consumer takes the converted value (`eh=2*Pi` under a Quick: one `move.l`, main computes SPMul and the conversion at run time) |
| The Word arguments of a library call (expr-libcalls @f10, 4 sites, +40 bytes) | `r=1+(2+(3+(4+(5+Len(a$+"d")))))`: five `move.l #K` | unchanged: not a loss. Main writes five `move.w #K ; ext.l` (the `ext.l` at the additions, which the pairing counted as better sites): 30 bytes and 60 cycles both; the program's code is 2 bytes and 4 cycles shorter in sum |
| `expr-pair-call` @17d6 (+50 bytes, 3 more calls) | `l1=q1+(q2+q4*Abs(q5*q6))`: the three Quicks converted to Float before the call | unchanged: not a loss. Main converts them after the call; seven calls both, 8 bytes and one movem pair fewer with `p5same` off; the program's code is 8 bytes and 36 cycles shorter in sum |
| The index conversions with runtime error checking (matrix i1, 20 + 6 sites, +2 / +6 bytes) | the left operand's `ext.l` (a Quick's `clr.w ; swap ; ext.l`) after the right operand's load | unchanged: not a loss. The same instructions in another order; per program the code with the line table skipped has no added instruction (below) |

### CD sources (`corpus_cd_prev`)

| | Differ | Larger | Smaller | Same size | Sum |
|---|---|---|---|---|---|
| task 2.5 | 147 | 23 | 24 | 100 | -132 |
| task 2.6 | 140 | 0 | 38 | 102 | -3,144 |

Of the 23 sources with `Pi` 16 are identical to main (FUN_EXAMPLE1, 4,
4AGA, 5, 6, 6AGA, FUN_MATRIX, FUN_OBJECTS, USERCODE2/FUN_MATRIX,
INITSOUND, CUBERENDER, SPHERE, PGC/SIN, BLITZ_MANUAL SIN, TAN, COS),
FUN_EXAMPLE2, 3 and 7AGA are the same size (one `move.w #512 ; ext.l`
of main a `move.l #512`), FUN_EXAMPLE9 -68, ART5 -32, BELLCURVE -16 and
PGC -8 bytes. A first version that kept the build's code of a fold with
`Pi` (its `constfold`) made SCROLL.BB2 +36 and LINE_TORUS6.BB2 +68 bytes:
the fold writes the operands' code before it takes it back, and near the
end of a program that raises `bigpc`, by which the executable's code area
is sized (zero bytes before the strings), though their code was shorter.
Main pads the same way for every constant fold near the end of a
program.

### Per program

The sites of the analysis pair each added instruction with one removed
elsewhere only when they are the same instruction; a reordering over a
longer stretch, a `move.w ; ext.l` written as `move.l` and conversions
moved before a call show as worse sites beside better ones. Summed over
all sites of a program (bytes, static cycles, calls; the data sites left
out):

| Set | Programs that differ | Worse in sum | Those |
|---|---|---|---|
| tests/blitz2 | 144 | 5 | expr-build (the fold, slice 3), expr-tsr-destination and expr-tsr-shift-top (+4 bytes: a whole constant converted at run time, below), expr-tsr-div-exception and expr-tsr-fold (one and two calls fewer; the static cycles do not count a routine's own) |
| bug-orig | 214 | 1 | compiler-expr-1189-i1-j-c-01-runerrs (the line table, below) |
| regression | 25 | 1 | compiler-expr-depth-d7 (+4 cycles, 0 bytes) |
| expression matrix | 94 | 8 | i1-i-c-base, i1-i-c-agree, i1-j-c-base, i1-j-c-agree (-runerrs: the line table, below); pq-a-base, dq-a-base, pq-b-base, dq-b-base (the shifts of two constants, slice 3) |
| corpus, corpus serial, site examples | 50, 1, 10 | 0 | |
| corpus with runtime errors on | 102 | 29 | all 0 bytes: words of the line table |

With runtime error checking the words behind each `trap #1` are decoded
as instructions and move with the code; with them skipped (the program
code read from trap to trap) the five index programs are better in sum
(instructions added minus removed, static cycles, calls; file size):
compiler-expr-1189-i1-j-c-01-runerrs -30 instructions, -408 cycles, -10
calls, -96 bytes; i1-i-c-base-01-runerrs -44, -762, -8, -172;
i1-i-c-agree-01-runerrs -189, -3,130, -31, -696; i1-j-c-base-01-runerrs
-63, -636, -6, -176; i1-j-c-agree-01-runerrs -562, -6,224, -64, -1,624.
The 29 corpus programs with runtime errors on are the same size as main's.

The remaining worse sites of the table above that are none of the four
forms are unchanged: a whole constant converted at run time
(expr-tsr-destination), a Quick taken as a Long
(expr-tsr-div-beside-quick), the `movea.l ffpbase,a6` after SPNeg (40
bug-orig, 48 matrix sites), the SPFlt before the operand loads
(compiler-quick-long-arith), and slice 3's shifts of two constants and
the expr-build fold. None is in a loop of the corpus, the perf sources
or the site examples.

## Addendum: task 2.7 (the remaining size-only forms with `p5same` off)

The three forms of the 2.6 addendum that task 2.7 takes (the whole
constant converted at run time is slice 3's), measured on main c8dd8d721
with `p5same` forced off (scratch, not committed) against main itself:
each program that has one of the forms compiled by both compilers under
volamos (the model drivers; with runtime error checking where the form
was found there), the program code read from trap to trap (the line
table behind each `trap #1` skipped) and summed per program. All three
are sites of the analysis's pairing, as the other forms of task 2.6
were: the added instruction belongs to an expression whose code with
`p5same` off is shorter or the same, and no program with one of the
forms is worse than main. The task changes no code.

### The three forms, per expression

| Form | Main | `p5same` off |
|---|---|---|
| A Quick taken as a Long (expr-tsr-div-beside-quick @64a, `xl.l=q AND w/2`) | `clr.w ; swap ; ext.l` of `q` before the call that computes `w/2`, the Long saved around the call | the same three instructions after the call, the raw Quick saved around it: the same instructions in another order (the pairing sees a site of -6 and one of +6 bytes) |
| The further `movea.l ffpbase,a6` (40 bug-orig and 48 matrix sites; compiler-expr-1189-pl-b-01 @c1e, pf-b-agree-01 @11c6) | `move.l #K,d0 ; movea.l ffpbase,a6 ; jsr SPNeg(a6)`; the next FFP call of the expression has no load of `a6` | `move.l #-K,d0` (the negated constant folded, W2); the load of `a6` that SPNeg made is made at the next FFP call. Per expression one call and 4 bytes fewer; pf-b-agree-01 has 693 loads of `a6` in both |
| The SPFlt before the operand loads (compiler-quick-long-arith @838, `r.l=l+q*f`) | `l`, `q` and `f` loaded, `q` converted, the product, then `SPFlt` of `l` with `d1` saved around it | `SPFlt` of `l` at its end (W5, task 2.4), then `q` and `f`: no register saved around the call; 62 bytes against 70 |

### Per program

Instructions, static cycles (the analysis's 68000 table; a routine's own
cycles not counted), calls, bytes of the program code and of the file,
`p5same` off minus main:

| Program | Form | Instructions | Cycles | Calls | Program bytes | File bytes |
|---|---|---|---|---|---|---|
| expr-tsr-div-beside-quick | Quick as Long | -9 | 0 | 0 | 0 | 0 |
| compiler-quick-long-arith | SPFlt | -11 | -154 | -1 | -34 | -36 |
| compiler-expr-1188-1189-db-b-01 | movea | -13 | -208 | -8 | -48 | -48 |
| compiler-expr-1189-df-b-01 | movea | -49 | -832 | -32 | -192 | -192 |
| compiler-expr-1189-df-j-01 | movea | -49 | -832 | -32 | -192 | -192 |
| compiler-expr-1189-dl-b-01 | movea | -39 | -624 | -12 | -144 | -144 |
| compiler-expr-1189-dw-b-01 | movea | -44 | -672 | -12 | -156 | -156 |
| compiler-expr-1189-pf-b-01 | movea | -49 | -832 | -32 | -192 | -192 |
| compiler-expr-1189-pl-b-01 | movea | -39 | -624 | -12 | -144 | -144 |
| compiler-expr-1189-print-b-01 | movea | -44 | -672 | -12 | -156 | -156 |
| compiler-expr-1189-pw-b-01 | movea | -44 | -672 | -12 | -156 | -156 |
| compiler-expr-1189-i1-j-c-01-runerrs | movea | -26 | -416 | -10 | -96 | -96 |
| compiler-expr-1189-i2-j-c-01-runerrs | movea | -68 | -752 | -10 | -204 | -204 |
| df-b-agree-01 | movea | -552 | -6,444 | -137 | -1,684 | -1,720 |
| pf-b-agree-01 | movea | -552 | -6,444 | -137 | -1,684 | -1,720 |
| if-b-fix1187-01 | movea | -69 | -1,038 | -16 | -242 | -240 |

These are all programs with one of the three forms (the worse sites of
task 2.5's table: 1, 88 and 1). None of the forms is in the corpus, the
perf sources or the site examples (no worse site there). The other
programs that the 2.6 addendum lists as worse in sum are unchanged.
