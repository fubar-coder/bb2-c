# Group 1: optimisation potential for bmath.qmod, bmath.qqmul, bmath.qmul

Read-only analysis of main 3dbac1f11. Nothing was built or measured on the
emulator; all cycle figures are counted from 68000 instruction timings
(MULU 38 + 2 per set bit of the source word, DIVU about 130-140, taken
Bcc 10, not taken 8, `movem.l` 8 + 8n push / 12 + 8n pull, `jsr` abs.l 20,
`rts` 16). The counting method reproduces today's measured values, which
calibrates it:

| loop | counted routine | + jsr + inline | + loop/load/store | counted | measured |
|---|---:|---:|---:|---:|---:|
| bmath.qmul (12.5 * 3.25) | qmx 384 | 20 | 62 | 466 | 466.6 |
| bmath.qqmul | qqmult 422 | 20 | 62 | 504 | 504.6 |
| bmath.qmod (12.5 Mod 3.25) | q16mod 562 | 48 | 62 | 672 | ~671 |

The loop overhead of 62 follows from bmath.qadd (56.7 with one `add.l`).
The arithmetic of every proposed new sequence was checked against exact
integer arithmetic in a throw-away model (word-level steps, not a 68000
instruction model; 1.5 million product pairs with 362,086 saturating,
600,000 Mod pairs, 300,000 power-of-two Mods),
kept only in the analyst's scratch directory.
A host test in the project's form (test_exprarith.cpp style, 16-bit halves
with X) is still needed before any of it becomes code.

## 0. Facts that apply to all three loops

**The register save is the largest single avoidable cost.** The three
routines keep d2.. on the stack to honour the operator contract ("d0, d1
changed, every other register kept"):

| routine | save | cycles | file |
|---|---|---:|---|
| qmx | `movem.l d2-d4` | 68 | libs/compilerlib/compilerlib.c:1295, 1335 |
| qmw | `movem.l d2-d3` | 52 | compilerlib.c:1345, 1373 |
| qqmult `.Lqq64` | `movem.l d2-d5` | 84 | compilerlib.c:283, 313 |
| q16mod | `movem.l d2-d5` | 84 | compilerlib.c:1004, 1052 |

The compiler knows when these registers are dead. The operands sit in
D(r), D(r+1) (r = `regat`); `domylib` (eval.c:2857) saves d0 when r >= 1
and d1 when r >= 2 (`savereg`, eval.c:4820) and moves the operands to
d0/d1. So for r <= 2 every register d2..d5 is either a consumed operand
or above the evaluation stack. The inline code already relies on this:
`p5scratch` (eval.c:6967) takes D(r+2)..D5 as scratch without saving.
For r >= 3 (deep right nesting, or the fourth parameter of a command) a
register below D(r) is live in d2.

Two ways to use it, same effect:
- a second entry per routine without the `movem` (new tokens from $D617,
  compilerlib's header range grows), called when r <= 2; or
- the routine drops its `movem` and the compiler writes the save around
  the call only when r >= 3 (no new token; every caller must follow,
  including the build's code at eval.c:1879 and 2462 and libtest).

design.md, "Findings of packages P3 and P2" (line 2732), records that the
stack save costs "about +36 cycles against the report's measured
sequences" (which used a0/a1); this option removes it without a0/a1.

**How common each case is.** Sources: the earlier crude count of the 724
CD sources (`openspec/changes/type-system-rework/reports/review2/quick-situations/cd-stat-all.out`,
quick-situations.md section 5) and a Mod count of my own over the
detokenised CD sources (script `modstat.py` in the scratchpad; static, no
execution counts).

- Products in Quick expressions: 464. Destination: Quick 361 (78 %), Word
  44, Float 23, comparison 13, **Long 11 (2.4 %)**. Operands: Quick *
  Quick 110, Quick * unknown 96, power-of-two constant 92 (done, P4),
  whole constant 60 and Word/Byte 20 (done, P5F_WMUL), constant below 1:
  16 (done, P5F_NMULF), constant with a fraction of 1 or more: 7.
- Mod in the CD sources: 92 real uses. Divisor a **power-of-two constant
  57 (62 %)**: 256 (23), 2 (18), 16 (14), 4 (2); another whole constant 31
  (5, 320, 60, 360, 319, 6, 3, ...); a variable 4 (zoom, dcycle,
  ammunition: whole at run time); **a constant with a fraction: 0**.
- BB2's default type is Quick, so untyped variables holding whole numbers
  (`px=x MOD 16`, `ang MOD 360`, `k=pat MOD 6+2`) are Quicks whose low
  word is 0 at run time. No static count can give the share; it is the
  usual style of the CD's programs. This is a guess about run-time values,
  backed only by reading the sources.

**What the original does and where it is wrong** (archive/sources/blitz2-1.95/blitz2.s:9410
`dotimesq`, 9459 `domodq`; the CD's lmullib/modlib as described in
libs/acidlibs/lmullib.c:104 and modlib.c:121):
- `q*q`: quickmult, four MULU on the magnitudes, bits 16..47, sign applied
  last. 384.5 with its `jsr` (quick-situations.md section 4). Faster
  because it has no saturation and no register beyond d2/d3. Wrong: wraps
  beyond the Quick range; cuts the magnitude (towards zero, not down);
  #199 (hi*hi added swapped: 300 * 300 gave $5F90.0001).
- `c.l=q*q`: the same quickmult, then the whole part of the 16.16 result.
  Wrong wherever the 16.16 product wrapped, and towards zero.
- `q Mod q`: `swap d0 : swap d1`, then the Word code: one DIVS of the
  whole parts, result typed a Word. 12.5 Mod 3.25 gives 0 (exact: 2.75);
  `q Mod 0.75` divides by zero. Its 276.5 is the cost of another value;
  the like-for-like comparison is the whole-divisor path (bq48.xqmodqw
  310.6).

## 1. bmath.qmul: `q3=q1*q2` (466.6; original 434.0; before the rework 386.6)

| rank | option | case | detection | cycles (loop) | cost to the general case | changes |
|---|---|---|---|---:|---:|---|
| 1 | No-save entry of qmx and qmw (section 0) | every Quick * Quick at r <= 2 | compile time (`regat`) | 466.6 -> about 399 (qmw: 406 -> about 354) | none; r >= 3 keeps today's | compilerlib.obj, blitz2, every executable with a P5F_QMUL product |
| 2 | Whole-operand paths in qmx/qmw | both factors whole at run time (low words 0): one `muls.w` of the high words, range check, `swap`/`clr.w`; no scratch register | run time: `tst.w d1 / beq`, `tst.w d0 / beq` | about 206 (routine 124) | +24 (both tests not taken); +12 if only b is tested first | as 1 |
| 3 | One factor whole at run time | `a * m`, m = high word of the whole factor: `muls` ah*m and al*m (+ m << 16 when al >= $8000, as mixmult's `.Lfrac`), commit only when ah*m fits a signed word and the add does not set V, else fall into the four-MULU code | run time, the tests of 2 | about 270-320 | none beyond 2 | as 1 |
| 4 | MULS for the products with a high half (quick-situations.md section 4, "est; not written") | a negative factor of small magnitude: its high half $FFFF costs 70 per MULU, qmx both negative 470 against 387 | none (replaces the core) | guess: -60 to -80 for negative factors, +10 otherwise | data-dependent corrections on bit 15 of the low halves | as 1 |
| 5 | The product inline at r = 0 | every Quick * Quick at the top | compile time | about 363 (-36: no `jsr`/`rts`) | - | about 90 bytes per product instead of 6; not recommended |

Notes:
- 1 + 2 together: general case about 423 (below the original's 434),
  whole factors about 206. 2 alone would raise the bench loop to about 491
  (budget 475), so 2 only with 1.
- qqmult and mixmult already have whole-operand paths (bmath.qqmulw 278.6,
  qqmulc 166.7); qmx and qmw are the only product routines without one.
- Compile-time cases are already covered: power of two (P4), whole
  constant and Word/Byte (P5F_WMUL), constant below 1 (P5F_NMULF);
  eval.c:7214 `p5fastmark`. I found no uncovered case where saturation is
  provably impossible: a constant factor below 1 already avoids it, and a
  constant of 1 or more can saturate. A constant with a fraction of 1 or
  more (`q*1.5`, 7 places in the CD) still needs four half products; only
  the sign test would go. Not worth a path.
- A two-scratch core (d2/d3 only) for qmx was worked out and is not
  better than today's: 326 against 316 without the save.

Risks: the liveness argument of section 0 (evidence: `p5scratch`,
`savereg`); option 3 has an edge where ah*m is just outside a word but
the sum fits, hence "commit or fall through". Tests that pin the code:
tests/blitz2/expr-tsr-qmul, libtest_q48, test_exprarith.cpp "qmx and qmw".

## 2. bmath.qqmul: `c=q1*q2` under a Long (504.6; original 394.6)

Today's `.Lqq64` (compilerlib.c:282) negates both factors, forms the
64-bit product of the magnitudes and negates it in 64 bits. The 422 cycles
are: entry tests 26, `movem` 84, sign handling about 60, four MULU 164,
sums 72, `rts` 16.

| rank | option | case | detection | cycles (loop) | cost to the general case | changes |
|---|---|---|---|---:|---:|---|
| 1 | Replace `.Lqq64` by the unsigned half products with the sign corrected by subtraction (qmx's method), two scratch registers | every Quick * Quick under a Long with fractions in both | none (replaces the path) | 504.6 -> about 452 | - | compilerlib.obj, blitz2, every executable that calls qqmult |
| 2 | 1 plus the no-save entry (section 0) | the same at r <= 2 | compile time | about 400 | none | as 1 |
| 3 | qmx's core with a third exit (bits 32..63 = d4:d2.w) instead of 1 | the same | - | about 472 saved, 404 no-save | - | as 1; less new code, one core for three exits |

The sequence of option 1 (d0 = a, d1 = b, result bits 32..63):

```
move.l d0,d2 / mulu.w d1,d2 / clr.w d2 / swap d2     ; hi(al*bl)
move.l d0,d3 / swap d3 / mulu.w d1,d3 / add.l d3,d2  ; + ah*bl, no carry
swap d1 / move.l d0,d3 / swap d3 / mulu.w d1,d3      ; ah*bh
tst.l d0 / bpl / swap d1 / sub.l d1,d3 / swap d1     ; a < 0: - b
tst.w d1 / bpl / sub.l d0,d3                         ; b < 0: - a
mulu.w d1,d0 / add.l d0,d2 / bcc / add.l #$10000,d3  ; + al*bh, its carry
clr.w d2 / swap d2 / add.l d2,d3 / move.l d3,d0
```

276 cycles for the bench values, plus the 26 of the entry tests and 16 of
`rts`. Value: bits 32..63 of the two's-complement product, which is the
floor; checked in the model against `(a*b) >> 32` for all pairs. The
existing whole-operand paths stay in front.

Frequency: a product under a Long is 11 of 464 products (2.4 %). The
gain is real but the case is rare; do it with section 1 only because the
work is shared (section 0, and option 3's shared core).

Risks: low; the routine's contract is unchanged in option 1. Tests:
libtest_q48, the host test of `p5mixfloor`'s values, bmath.qqmul/qqmulw/
qqmulc budgets.

## 3. bmath.qmod: `q3=q1 MOD q2` (about 671; original 276.5, another value)

The bench case (both operands with a fraction, the divisor a variable)
does not occur in the CD's sources at all: no constant divisor with a
fraction, four variable divisors, all whole at run time. What occurs is
a power-of-two constant (62 %) and other whole constants (34 %). The
ranking follows that, not the bench loop.

| rank | option | case | detection | cycles (loop) | cost to the general case | changes |
|---|---|---|---|---:|---:|---|
| 1 | Mod by a constant 2^k as an AND | Quick Mod 2^k (k 0..14, also 2^-k): `andi.l #(m<<16)-1`; negative divisor: `neg / andi / neg`. The same for Word/Byte (`andi.w #m-1`) and Long | compile time | Quick: 238.6 (bq48.xqmodc3's path) -> about 78; Word: 277 -> about 70; Long: 560 -> about 80 | none | every executable with such a Mod (57 places in the CD); no library file |
| 2 | A lane for non-negative operands in the inline whole-divisor code (`p5qmod`, eval.c:7582) | a >= 0 and b > 0, b whole at run time: no `neg`, no sign tests at the end, the fraction taken straight from a, `swap Db / divu Db,Dt` | run time: `move.l Da,Dt / bmi`, `tst.l Db / bmi` | bq48.xqmodqw 310.6 -> about 252 (below the original's 276.5) | negative operands +24; about 8 words more per Mod | every executable with a Quick Mod by a variable |
| 3 | Drop `tst.l Db / beq` from the whole lane | b = 0 with low word 0: the `divu` of the lane traps by itself | - | -12 | none | as 2 |
| 4 | No-save entry of q16mod (section 0) | fraction path at r <= 2 | compile time | 671 -> about 587 | none | compilerlib.obj, blitz2, executables calling q16mod |
| 5 | `|a| < |b|` early out in q16mod, after the magnitudes (`cmp.l d4,d2 / bcs`) | a wrap-around Mod whose dividend is already in range | run time | about 306 (222 with 4) | +14 | as 4 |
| 6 | Cheaper normalisation in `.Lqmbig` | today 44 per shift step, up to 15 steps (660 for a divisor of 16384 or more); a counted loop on the high word (22 per step) and two `lsr.l Dn` | - | divisor 3.25: -6; 256.5: about -110; 16384.5: about -240; 1.5: +12 | see left | as 4 |
| 7 | No MULU when the divisor's low s bits are 0 (3.25 = $34000, s = 2: the quotient estimate is exact, remainder = r' << s plus a's low bits) | run time | bench about -40 to -70 | about +30 for other divisors | as 4; not recommended |
| 8 | A constant divisor with a fraction: shift count, b' and sign known | compile time | bq48.xqmodc 592 -> about 480 (guess) | none | 0 places in the CD; not recommended |

Notes:
- Option 1 is exact for the floor Mod: for a positive divisor 2^k the
  floor remainder is the low bits of the two's-complement value, for every
  sign of a (checked in the model, also the negative-divisor form). It was
  not valid for the original's sign rule; the floor rule of task 4.7 makes
  it possible. It also covers the idiom `Peek.b(x) MOD 256` (23 places).
  It is outside the three loops but is where real programs spend their
  Mods; `p5fastmark` has the power-of-two detection for `/` and `*`
  already (eval.c:7234, 7275), not for Mod.
- With 4 + 5 + 6 the bench loop reaches about 575-590. It cannot approach
  276.5 with the exact value: one DIVU (about 135) plus the back
  multiplication is the floor of the method.
- For a whole constant divisor (`q Mod 360`) a non-negative lane saves
  only about 20 of 238.6; not worth the code.

Risks: 1 none for the value, but tests that pin the inline DIVU code
(expr-constmod-*, the `mod-*` matrix cells stay equal in value); 2 and 3
change inline code in every such executable and need the trap test of a
whole 0 divisor kept (design.md, task 4.7: "0 its trap").

## 4. Proposed order (gain times frequency)

1. Section 0, the no-save entries: one mechanism, helps all three loops
   and qmw (qmul 399, qqmul 420 with today's core, qmod 587).
2. qmx/qmw whole-operand paths (section 1, options 2 and 3): the
   default-type-integer case.
3. Mod by 2^k as an AND (section 3, option 1): 62 % of the CD's Mods,
   three times to seven times faster, no library change.
4. qqmult's new core (section 2): rare case, small shared work.
5. The non-negative lane of the inline Mod (section 3, options 2 and 3).
6. q16mod's early out and normalisation (options 5 and 6) only if the
   fraction path matters to someone; the CD does not use it.

Byte identity: every item is an intended change to name with
`-DPREV_INTENDED`: `libs/compilerlib/compilerlib.obj` (items 1, 2, 4, 6),
blitz2 itself (compilerlib is embedded), and the executables of every
program that uses the changed routine or inline code (the CD sources with
a Quick product or a Mod; of the 724, 200 already differ from prev by the
rework). No acidlibs/deflibs file changes. Budgets of tests/perf/budgets.txt
tighten in the same commit; perf loops are missing for the new cases
(`q3=q1*q7`, `q3=q7*q7` under a Quick, `q3=q1 MOD 16`, `w3=w1 MOD 16`).

## 5. Open questions for the coordinator

- Section 0: second entries (new tokens) or the save moved into the
  compiler for r >= 3? The second changes the contract of existing tokens.
- Is +12 to +24 cycles on the fractional general case of qmx acceptable
  for the whole-operand paths? Only together with the no-save entry does
  the bench loop stay under today's value.
- Item 3 reaches beyond the three loops (Word, Byte and Long Mod too):
  in scope of this change or a follow-up?
- Not verified: that nothing outside the expression evaluator holds a
  value in d2-d5 across an operator at r <= 2 (I rely on `p5scratch`
  doing the same today), and AB3 mode's use of these routines.
