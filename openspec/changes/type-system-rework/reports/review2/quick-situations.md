# Quick operators by situation: ranges, the 32-bit question, the fastest exact code

Analysis of 2026-11-30 for the decision "review 2, Quick * and chains; H"
(`decisions/rounds/tree/decisions.md`). State: main `ce6cadd1d`. Nothing in
the repository was changed. Base: review 2
(`openspec/changes/type-system-rework/reports/review2/review2-operator-speed.md`,
called "R2" below), design.md of the change, `programs/blitz2/src/eval.c`.

Rules taken as given: H(a) (the result of a `+`/`-` chain converted to a
Quick wraps modulo 2^32; intermediates before `*`, `/`, comparisons and
Float stay exact; a product out of range saturates), Q12 of 2026-11-29 (a
whole value converted to a Quick wraps), Q1 (48.16 `*` and `/` cut down),
the 48.16 intermediates of the design. Options A, C, E, F of R2 are not
covered (one open point on C in section 7).

How the numbers are marked:

* **measured**: the perf harness of R2 (machine a500, cycle exact, `For`
  loop, empty loop subtracted). Statement values are whole statements with
  loads and store. Two new programs: `qsit` (candidate sequences as inline
  assembler, two runs, spread at most 1.5 cycles) and `qstm` (25 statements
  R2 did not have, port and the CD's 2.10, one run each). Files in
  `quick-situations/` beside this report (the measurement programs and outputs; the Python scripts stayed local in `~/.local/share/bb2-c-work/review2/quick-situations-data/`).
* **orig = code**: the fastest exact code is the original's instruction
  sequence, so its measured statement value is the expected value.
* **est**: a measured statement or sequence plus or minus a measured or
  static part; not run as generated code.
* **guess**: neither.

## 1. Summary

1. **With H(a) and Q12 together every `+`/`-` chain under a Quick
   destination needs 32 bits only**, whatever its length and also with
   Long operands (a Long enters as `l << 16` modulo 2^32, which is Q12's
   wrap). The code is the original's (`add.l` per term). The mechanism is
   already in eval.c: `P5Y_LOW` / `p5lowmark` / `p5lowable` (the low 32
   bits of a 48.16 chain), today unreachable because the consumer is
   `ETC_SAT`. `P5Y_SAT` and `p5satmark` go.
2. **More than 32 bits are needed in exactly four kinds of place**:
   (a) a product or quotient whose own result is converted to a Quick
   (range test for the saturation: 48 bits); (b) a sum or difference that
   is an operand of `*`, `/`, `Mod`, a comparison or a Float operation
   (33 bits for two terms, 16 + ceil(log2 n) integer bits for n terms);
   (c) a Quick-class value under a Long destination (bits 16 to 47);
   (d) a product of a product (48.16 at the cap). Everything else is
   computable in one 32-bit register with the exact rule value.
3. **A product of two Quicks does not need the 48.16 pair code.** Two
   candidate routines, both verified against the exact rule in a bit-level
   model (600,570 operand pairs, 350,229 of them saturating) and with 20
   pairs in the emulator:
   * `qmw`, the low 32 bits of the product cut down (for a product inside
     a `+`/`-` chain, under a Word or Byte): **317 cycles measured**, the
     original's `quickmult` 384.5, today's sequence 603.
   * `qmx`, the exact product cut down and saturated: **387 measured**
     (one negative factor 400, both negative 470; `quickmult` 384.5 / 406.5,
     R2's candidate B 462 / 509, today 603 / 717).
   So `q3=q1*q2` comes to about 437 (original 434, today 652) and
   `q3=q1*q2+q4` to about 391 (original 459, today 707).
4. **Powers of two are the largest single gain and are not used today.**
   `q/2`, `q/4`, `q*0.5` are `asr.l #k` exactly (the cut down is the floor):
   43 cycles against 376 today (original 3702). `q*2^k` at the top is
   `asl.l #k` with `bvc.s` around the saturation: 51 against 269. In the
   CD's sources about a third of the Quick divisions and a fifth of the
   Quick products have a power-of-two constant (section 5).
5. **A sum before a comparison or before `/2`** needs 33 bits, not a pair:
   `add.l`, `bvc.s` over a 4-instruction stub: +12 cycles measured.
   `If q1+q2>q4` about 131 (original 119, today 219); `(q1+q2)/2` about 80
   (today 1259, original 3769); `If q1-q2<0` is `cmp.l` (61, today 173).
6. After the proposal the Quick column against the Long column:

   | statement | Long (port, R2) | Quick today | Quick proposed | Quick original |
   |---|---:|---:|---:|---:|
   | `x=a+b` | 57.4 | 67.8 | 57.5 (orig = code) | 57.5 |
   | `x=a+b+a` | 82.0 | 202.3 | 83 (orig = code) | 82.9 |
   | `x=-a` | 38.5 | 103.3 | 39 or about 50 (section 7, Q2) | 38.9 |
   | `x=a*b` | 283.8 | 652.1 | about 437 (est) | 434.6 |
   | `x=a*b+a` | 308.3 | 707.6 | about 391 (est) | 458.6 |
   | `x=a*2` | 262.6 | 268.6 | about 51 (est) | 422.6 |
   | `x=a/2` | 510.3 | 376.3 | about 43 (est) | 3701.6 |
   | `If a+b>c` | 120.9 | 218.9 | about 131 (est) | 118.6 |

   (Side remark outside the task: the Long column shows that a whole
   `l*2` calls the Long multiply, 263 cycles; `add.l` would do. Not
   analysed here.)

## 2. Range facts used

Notation i.f: i integer bits including the sign, f fraction bits.

| # | fact |
|---|---|
| F1 | A Quick, Byte or Word leaf and a constant of the Quick range are exact in 16.16 (32 bits). A Long leaf is 32.0, in 48.16 a 48-bit value; its low 32 bits in 16.16 are `l << 16` modulo 2^32, Q12's wrap. |
| F2 | A sum of n 16.16 values is (16 + ceil(log2 n)).16: two terms 33 bits, three or four 34. In 48.16 it cannot overflow (32 spare bits). With Long terms: (32 + ceil(log2 n)).16. |
| F3 | `+`, `-` and unary minus are modular: the low 32 bits of the exact result are the result of the 32-bit operations on the low 32 bits of the operands, at every step. A wrap at the end equals a wrap per step. |
| F4 | 16.16 * 16.16 is exact in 32.32 (magnitude at most 2^30), cut down a 32.16 value: it always fits 48.16 (the user's remark). It is out of the Quick range when its magnitude reaches 32768. |
| F5 | The low 32 bits of the cut-down product (bits 16 to 47 of the 64-bit product) depend on all 32 bits of both factors but not on the upper product bits; the floor is the truncation of the two's-complement bits, so no sign handling is needed for the cut. They are **not** a function of factors known only modulo 2^32: a factor that is a sum must be exact (33 bits). |
| F6 | 16.16 / 16.16 is at most 2^31 in magnitude: 33.16, fits 48.16. A 16.16 value divided by a whole constant of magnitude 2 or more fits 16.16. |
| F7 | 16.16 / 2^k and 16.16 * 2^-k cut down are `asr.l #k` (floor). 16.16 * 2^k is `asl.l #k`; `ASL` sets V exactly when the value leaves the 32 bits. |
| F8 | `Mod`: the result's magnitude is below the divisor's. Two Quicks: fits 16.16. A Quick `Mod` a Long can be beyond the Quick range (floor rule: `-1.5 Mod 100000` = 99998.5). |
| F9 | After `add.l`/`sub.l` of two 32-bit values the true 33-bit sign is N eor V; with V set, X = C is the true sign (bit 32). So `roxr.l #1` halves a 33-bit sum exactly, and the signed conditions (`blt`, `bgt`, ...) of a `sub.l`/`cmp.l` are the exact comparison of the two operands. |
| F10 | A sum is 0 exactly when its low 32 bits are 0 and V is clear. |

## 3. The tables

Columns: "exact range" of the value the rules ask for at that place;
"> 32 bits?" whether the semantics can need more than one 32-bit register
there; "fastest exact code"; "new" the expected statement cycles; "today"
and "orig" measured (R2's tables, or `qstm` marked +). Operands `q` a
Quick variable, `w` Word/Byte, `l` Long, `k` constant.

### 3.1 Result converted to a Quick

| # | situation | exact range | > 32 bits? | fastest exact code | new | today | orig |
|---|---|---|---|---|---:|---:|---:|
| A1 | `q+q`, `q-q`, `q+k`, `q+w`, `n=n+1` | 17.16 | no (H(a), F3) | `add.l` / `sub.l`, nothing after it | 57.5; 53.8 (orig = code) | 67.8; 63.7 | 57.5; 53.8 |
| A2 | chain of n terms, all exact in 16.16 | (16+log2 n).16 | no | `add.l`/`sub.l` per term | 83 (3 terms), 109 (4) (orig = code) | 202.3; 256.0+ | 82.9; 109.2+ |
| A3 | chain with Long terms (`q=l+q`, `q+l-w`) | 33.16 and more | no (Q12 and F1) | `swap`/`clr.w` on the Long, then `add.l` (this is P5Y_LOW's code) | 66.6; 95.7 (orig = code) | 148.1; 200.5+ | 66.6; 95.7+ |
| A4 | `-q` alone | 17.16 (only for -32768) | saturated: V flag; wrapped: no | `neg.l` (wrap) or `neg.l/bvc.s/subq.l` (C) | 39 or about 50 | 103.3 | 38.9 |
| A5 | minus sign inside a chain (`-q+p`) | as A2 | no | `neg.l` | 64.7 (orig = code) | 157.0+ | 64.7+ |
| A6 | `q*q` alone (saturates) | 32.16 | **yes**, 48 bits for the range test | routine `qmx` on the two registers, no widening, saturation inside | about 437 (routine measured 387) | 652.1 | 434.6 |
| A7 | `q*q` as a term of a chain (`q*q+q`, `q*q+q*q`) | chain: 33.16+ | no, if the chain wraps whatever its terms (section 7, Q1) | routine `qmw`, `add.l` | about 391; about 775 | 707.6; 1335.8 | 458.6; 910.1 |
| A8 | `q*q*q` | 48.16 (the cap) | **yes** | first product by the `qmx` core as a pair (no widening), second `q48mulf`; a run-time test "first product in 16.16" then `qmx` again is possible | about 990 (guess) | 1210.3 | 830.6 |
| A9 | `q*w`, `q*k` whole (not a power of two), alone | 32.16 | yes (range test) | today's inline two `MULU` (P5F_WMUL) and `p5sat`; keep | 281; 275 | 281.1; 274.6 | 442.6; 426.6 |
| A10 | the same as a term of a chain (`q*w+p`) | | no | two `MULU`, the low 32 bits only, no `p5sat` | about 190 (guess) | 337.0+ | 467.1+ |
| A11 | `q*2^k` alone | (16+k).16 | V flag only (F7) | `move.l d0,d1 / asl.l #k,d0 / bvc.s / saturate from d1` (k = 1: `add.l d0,d0 / bvc.s / subx.l,not.l,bchg`) | about 51 (k=1), about 60 (k=2) (sequences measured 18.5 and 29.8 for k=3) | 268.6; 268.5+ | 422.6 |
| A12 | `q*2^k` as a term (`q*2+p`), `q LSL k + p`, `q ASL k + p` | | no | `lsl.l #k`, `add.l` | about 68; 90.8 (orig = code) | 325.0+; 251.6 | 446.6+; 90.8 |
| A13 | `q/2^k`, `q*0.5`, `q*0.25` (alone or as a term) | 16.16 | no (F7) | `asr.l #k` | about 43 (k=1), 45 (k=2); term `q/2+p` about 68 | 376.3; 380.0+; 212.6; 212.5+; 490.5+ | 3701.6; 422.8; 3726.2+ |
| A14 | `w/2^k`, `l/2^k` under a Quick (the whole-division exception) | 16.16 for `w`; 32.16 for `l` | `w`: no; `l`: yes | `w`: `swap/clr.w/asr.l #k`; `l`: 48.16 as today | about 50 (est) | not measured (`q3=w1/w2` 1200.1) | (`q3=w1/w2` 3708.6) |
| A15 | `q/k` whole, not a power of two | 16.16 (F6) | no | today's two `DIVU` (P5F_NDIV); keep | 366 to 380 | 366.6; 380.1 | 3635 to 3774 |
| A16 | `q*k` with 0 < k < 1 (not a power of two) | 16.16 | no | today's two `MULU` (P5F_NMULF); keep | 238 | 237.8 | 446.6 |
| A17 | `q*k` with a fraction, k of 1 or more (`q*1.5`) | 32.16 | yes | `qmx` with the constant in a register (R2's option G would be an inline form) | about 432 | 646.6 | 426.3 |
| A18 | `q/q`, `q/w`, `q/l`, `w/w`, `l/q` alone | up to 33.16 (F6) | **yes** | today's `q48divw` / whole-divisor path and `p5sat`; keep (the saturation test is 36 of 1200 to 1900) | unchanged | 1915.3; 1208.6 | 3819.9; 3646.6 |
| A19 | a quotient as a term of a chain | | no | the same division, `p5sat` left out | -36 | | |
| A20 | `(q+q)/2^k`, `(q-q)*0.5`: a two-term sum, then a power of two | sum 17.16, result 16.16 | sum: 33 bits = the V flag (F9) | `add.l / bvc.s L / roxr.l #1 / [asr.l #k-1] / bra.s / L: asr.l #k` | about 80 (sequence measured 36.5 with `bvs.s` and `bra.s`) | 1259.0+; 698.5+ | 3769.2+; 446.6+ |
| A21 | `(q+q)*q`, `q*(q+q)`, `(q+q)/q`, `(q+q)*2` | sum 17.16, product 33.16 | **yes** (F5) | the sum in 32 bits with `bvs` to today's 48.16 code of the expression; in range `qmx` / the division | about 470; about 1960 (est: `bvs.w` not taken 12 per `+`) | 705.5+; 758.5+; 2011.0+; 574.0+ | 454.6+; 3858.7+ |
| A22 | `q Mod q`, `q Mod k` | 16.16 (F8) | no | today's inline `DIVU` / `q16mod`; keep | unchanged | 668.1; 238.6 | 278.4 (another value) |
| A23 | `q Mod l` | up to 32.16 (F8) | yes | 48.16 as today | unchanged | | |
| A24 | `q^q`, anything with a Float | Float | (Float) | mathffp, `f2q` saturates; unchanged | unchanged | 17732 | 19342 |
| A25 | `q LSL k`, `q ASL k` alone (wraps: J) | | no | `lsl.l` | 67.9 (as today) | 67.9 | 67.9 |
| A26 | `q LSR k`, `q ASR k` alone or as a term | 16.16 | no | `lsr.l` / `asr.l` | 67.8; term 90.8 (orig = code) | 67.8; 181.6 | 67.5; 90.8 |
| A27 | `q AND q`, `OR`, `EOR`, `NOT`, `q AND k` | whole, a Long; to a Quick it wraps (Q12) | no | `and.l` and `clr.w`; with a constant the mask shifted at compile time (`and.l #k<<16`) saves the `clr.w` | 61.5; 53.4 with a constant | 61.5; 57.4 | 57.4; 53.3 |
| A28 | a comparison as a value (`q=a<b`) | Word -1/0 | no | as today | unchanged | | |

### 3.2 Result converted to a Word or Byte (rounded down, then wrapped at n <= 16 bits)

The wanted bits are bits 16 to 31 of the 48.16 value: inside the low 32
bits. So every chain of 3.1 that is modular is modular here too (design.md,
"Reordering whole and Quick terms", already says so for n <= 16).

| # | situation | > 32 bits? | fastest exact code | new | today | orig |
|---|---|---|---|---:|---:|---:|
| B1 | `w=q+q`, `b=b+q`, `w=q+q+q` | no | `add.l` chain, `swap` | 62.6; 70.9; 86.7 (orig = code) | 72.7; 127.9; 176.5+ | 62.6; 70.9; 86.7+ |
| B2 | `w=q*q` | no (F5) | `qmw`, `swap` | about 375 | 500.4 | 438.6 |
| B3 | `w=q*2`, `w=q/2` | no | `add.l d0,d0` or `asr.l #1`, `swap` | about 50 | 266.5+; 380.0+ | 424.6+; 3707.7+ |
| B4 | `w=q*w`, `w=q*k` | no | two `MULU`, low 32 bits, `swap` | about 180 (guess) | 317.6 | 442.9 |
| B5 | `w=q/q`, `w=(q+q)*q` and the like | yes (as A18, A21) | as 3.1, floor instead of saturation | | | |

### 3.3 Result converted to a Long (rounded down: bits 16 to 47)

| # | situation | > 32 bits? | fastest exact code | new | today | orig |
|---|---|---|---|---:|---:|---:|
| L1 | `l=q+q` | yes, 33 | today's split (`add.w` on the fractions, `addx.l` on the whole parts); keep | 78.7 | 78.7 | 82.9 (another value) |
| L2 | `l=q+q+q` | yes, 34 | the same split per term instead of pairs | about 125 (guess) | 180.5+ | 121.2+ (another value) |
| L3 | `l=q*q` | yes, 48 | the `qmx` core with a floor exit (bits 16 to 47; in the model) | about 420 (est) | 504.1 | 394.6 (another value) |
| L4 | `l=q*2^k`, `l=q/2^k` | 33 for `*2` | `add.l d0,d0 / subx.l d1,d1 / swap d0 / move.w d0,d1`; `asr.l`, `swap`, `ext.l` | about 60 | 272.5+ | 374.6+ |
| L5 | `l=l*q`, `l=l/q`, `l=w*q` | yes | today's `mixmult`, `lqdiv`; keep | unchanged | 473.1; 1883.2 | |

### 3.4 Comparisons (both sides exact), `If`, `While`, `Until`

| # | situation | exact range | > 32 bits? | fastest exact code | new | today | orig |
|---|---|---|---|---|---:|---:|---:|
| C1 | leaf with leaf or constant | 16.16 | no | `cmp.l` (as today; the constant: option A) | 60 to 95 | the same | the same |
| C2 | two-term sum with a leaf or constant (`If q1+q2>q4`) | 17.16 against 16.16 | 33 bits = V (F9) | `add.l / bvc.s L / spl d0, ext.w, add.w d0,d0, addq.w #1 / bra.s M / L: cmp.l / M:` (on overflow the sign alone decides) | about 131 (sequence measured: +12.0 over the original's) | 218.9 | 118.6 |
| C3 | a difference compared with 0 (`If q1-q2<0`) | 17.16 | no (F9) | `cmp.l` of a and b, the same condition | about 61 | 172.5+ | 82.7+ |
| C4 | sum of 3 or more terms with a leaf | 18.16 | yes, 34 | 32-bit adds with an overflow counter (`moveq #0,d2`; per add `bvc.s` over `bmi/subq/addq`), at the end `tst.w d2 / bne` to the sign decision | about 185 (sequence measured: +40.3 for two adds) | 270.5+ | 144.7+ |
| C5 | `q*q` with a leaf | 32.16 | yes | `qmx` with an exit that reports the overflow, then C2's stub | about 511 (est) | 722.1 | 496.6 |
| C6 | `q*2^k`, `q*w` with a leaf | | V / yes | `asl.l`, `bvc.s`, stub; WMUL as today | about 100 (guess); 339.5 | 339.5+ | 484.6+ |
| C7 | sum with sum, product with product | 17.16 both sides: the difference has 18 | yes | today's pair code; rare | unchanged | | |
| C8 | truth of a sum (`If q1+q2`) | | V (F10) | `add.l / bvs.s true / (flags)` | orig + 8 | | |

### 3.5 Float consumers and no destination

| # | situation | what the rules ask | proposal |
|---|---|---|---|
| D1 | top operation with a Quick under a Float destination | every Quick operand converted, mathffp | nothing here; option F decides the cost (1900 per operand today) |
| D2 | a Quick-class subtree as an operand of a Float operation (`f=q1*q2+q4`: the product in 48.16) | the exact 48.16 value converted (`p5q48tof`) | after F: a sum by C2's test, a product by the `qmx` core, each with a 32-bit conversion in range. Not ranked: 44 of 2700 expressions of the sample (section 5) have a Float destination |
| D3 | no destination (`NPrint q1+q2`) | Quick, Long or Float chosen at run time (ETC_FIT) | `add.l / bvc.s` to the Quick form, else today's code. The print routine costs 4,000 to 17,000 cycles; not ranked |

## 4. The candidate routines and sequences (measured)

`qsit` (two runs; "minus loads" as in R2's `rcand`):

| sequence | cycles | note |
|---|---:|---|
| `quickmult` of the CD with its `jsr` (`mul_orig`) | 384.5; negative factor 406.5 | R2: 386.0 / 406.2 |
| `qmw`: low 32 bits of the product, cut down | 317.2; negative factor 352.2 | no `movem` (d2, d3 kept in a0, a1), d1 destroyed |
| `qmx`: exact product, cut down, saturated | 387.0; one negative 400.0; both negative 470.0 | d2, d3 in a0, a1; d4 on the stack |
| `asr.l #1` (`q/2`) | 10.2 | |
| `add.l d0,d0` with the saturation (`q*2`) | 18.5 | |
| `asl.l #3` with the saturation (`q*8`) | 29.8 | |
| sum and comparison, the original's code | 20.2 | |
| the same with the 33-bit test (C2) | 32.2 | +12.0 |
| two adds, the original's code | 18.2 | |
| two adds with the overflow counter (C4) | 58.5 | +40.3 |
| `(a+b)/2` with `bvs.s`, `asr`/`roxr`, `bra.s` (A20) | 36.5 | add 8, test 8, shift 10, branch 10 |

Both product routines use the unsigned products of the four halves and
correct the sign by subtracting the other factor's half (two `tst.w/bpl.s`),
so there is no negation of operands or result and the cut down costs
nothing. Their weak spot: `MULU` takes 38 + 2 cycles per set bit of its
source, and a negative factor of small magnitude has a high half full of
ones (`qmx` both negative: +83). A variant with `MULS` for the three
products that involve a high half (corrections by bit 15 of the low
halves instead of the signs) should remove that dependence (est; not
written). Values: `quick-situations-data/model.py` (the instruction steps
in a model against `(a*b) >> 16`, its saturation and its floor: 600,570
pairs, no difference), `qsit.run1.out` against `qsit.expect` (20 pairs per
routine in the emulator, equal). A host test against `exprarith_q48` in
the project's form is still needed before either becomes code.

`qstm`, statements R2 did not have (one run; the "+" values of section 3):

| statement | orig | port |
|---|---:|---:|
| `q3=(q1+q2)/2` | 3769.2 | 1259.0 |
| `q3=(q1+q2)*q4` | 454.6 | 705.5 |
| `q3=q1*(q2+q4)` | 454.6 | 758.5 |
| `q3=(q1-q2)*0.5` | 446.6 | 698.5 |
| `q3=(q1+q2)*2` | 446.1 | 574.0 |
| `q3=(q1+q2)/q4` | 3858.7 | 2011.0 |
| `q3=q1/2+q2` | 3726.2 | 490.5 |
| `q3=q1*2+q2` | 446.6 | 325.0 |
| `q3=q1*w2+q2` | 467.1 | 337.0 |
| `q3=q1/4`, `q3=q1*4`, `q3=q1*0.25` | 3677.2; 422.1; 421.1 | 380.0; 268.5; 212.5 |
| `q3=q1+q2-q4+q1` | 109.2 | 256.0 |
| `q3=q1+l4-w1` | 95.7 | 200.5 |
| `q3=-q1+q2` | 64.7 | 157.0 |
| `If q1+q2+q4>q1 Then c=1` | 144.7 | 270.5 |
| `If q1-q2<0 Then c=1` | 82.7 | 172.5 |
| `If q1*2>q4 Then c=1` | 484.6 | 339.5 |
| `w3=q1+q2+q4`, `l3=q1+q2+q4` | 86.7; 121.2 | 176.5; 180.5 |
| `w3=q1*q2`, `w3=q1/2`, `w3=q1*2`, `l3=q1*2` | 438.6; 3707.7; 424.6; 374.6 | 500.0; 380.0; 266.5; 272.5 |
| `c=aw(q2+q4)` | 128.7 | 124.5 |

## 5. Frequency in the CD's sources (a crude count)

No per-operator count of the typed CD dump was found (design.md has the
totals only: 6,518 expressions with an operation of Quick class at 2,318
places in 203 files, 10,192 operations; the dump's directory
`~/.local/share/bb2-c-work/type-system-rework/` no longer exists). So a
text count was made (`quick-situations-data/stat2.py` over the 724 CD
sources detokenised with `bbsrc detok`): assignments to a simple variable
and `If`/`While`/`Until` conditions that have a Quick variable or a
constant with a fraction and no Float; variable types from the suffixes
and `DEFTYPE` of the file; array elements, fields and function results
count as unknown. It is static (no execution counts) and its typing is
approximate; use the proportions, not the numbers.

2,700 such expressions, 1,946 arithmetic operators in them:

| operator | count | share | of it |
|---|---:|---:|---|
| `+`, `-` | 996 | 51 % | to a Quick 606, in a comparison 158, to a Word 122, to a Long 45 |
| `*` | 464 | 24 % | Quick * Quick 110; Quick with a power-of-two constant 66 (with unknown operands 92, 20 %); with another whole constant 37; with a Word or Byte 20; with a constant below 1: 16 |
| `/` | 230 | 12 % | by a power-of-two constant 72 (31 %); by another whole constant 74; by a variable or expression about 80 |
| unary minus | 100 | 5 % | |
| shifts | 96 | 5 % | |
| `Mod` | 19 | 1 % | |
| `^` | 11 | 0.6 % | |

Shapes of the assignments: one `+`/`-` to a Quick 253; `+`/`-` with `*`
to a Quick 104; one `*` to a Quick 128; expressions with `/` 128; a chain
of two or more `+`/`-` to a Quick 46; to a Word: one `+`/`-` 43, with
`*` 16, with `/` 28. Conditions: 1,649, of them leaf against leaf 1,462
(89 %), with a `+`/`-` operand 147 (9 %), with a product 10, others 30.
Over all lines, blind to types: 118 lines have `)/2^k`.

## 6. Proposal, ranked by gain times frequency

| rank | package | situations | gain per place (new against today) | frequency (section 5) | value risk | effort |
|---|---|---|---|---|---|---|
| 1 | **P1: `+`/`-` chains in 32 bits** under a Quick, Word or Byte (H(a) itself) | A1 to A3, A5, A12 (shifts as terms), A26, B1 | -10 (one operator), -119 to -147 (chains), -82 (`l+q`), -57 to -90 (Word, Byte) | about half of all Quick operators; every `n=n+1` | none beyond H(a): the code is the original's and P5Y_LOW's, which rule P+ ran | small |
| 2 | **P4: power-of-two constants** by shifts | A11, A13, A14 (`w`), B3, L4, C6 | -333 (`q/2`), -170 (`q*0.5`), -218 (`q*2`); as a term -257 to -422 | 31 % of the Quick divisions, 20 % of the products | none (F7); a host test as for P5F_NDIV | small |
| 3 | **P3: `qmx`**, the saturating product of two Quicks | A6, A17, L3 (floor exit), C5 (overflow exit) | -215 (`q*q` 652 -> about 437) | 128 single products, 110 Quick * Quick | routine equal to `q48mulf` + `p5sat` for every pair: model done, host test needed | medium |
| 4 | **P2: `qmw`**, the product as a term of a chain or under a Word/Byte | A7, A10, B2, B4 | -316 (`q*q+q` 707 -> about 391; 67 below the original) | 104 sums with products, 16 under a Word | needs Q1 answered; the routine as P3 | medium (small after P3: same core) |
| 5 | **P5a: two-term sum before a comparison**, and `a-b REL 0` as `cmp` | C2, C3, C8 | -88 (219 -> 131), -111 | 147 conditions (9 %) | medium: a new path with flags from a stub; value by F9 | medium |
| 6 | **P5b: two-term sum before a power of two** (`(a+b)/2`) | A20 | -1180 (`(q1+q2)/2`), -620 (`(q1-q2)*0.5`) | part of the 118 `)/2^k` lines | low (F9) | small after P4 and P5a |
| 7 | **P5c: a sum as a factor, dividend or divisor**: 32-bit sum with `bvs` to today's code | A21, B5 | -235 to -290 for a product (needs P3), -50 for a quotient | part of the 96 products and 82 divisions with a bracket or unknown operand | low for the value (the fallback is today's code); the expression's code is there twice (R2's option D: +69 % code size was measured for the 48.16 code alone) | large |
| 8 | **P6: the rest**: C4 (counter), A8, A19, L2, A27's shifted mask, D2 | | -36 to -220 | rare | low | medium, not recommended now |

Recommended: P1, P4, P3, P2 (in this order; together they cover the
single operators and the sums with products: `+`/`-`, `*` and the
power-of-two divisions are about 80 % of the operators of the sample, not
all of them in a covered position), then P5a and P5b. P5c and P6 only if a benchmark of a
real program still shows them.

What stays on today's 48.16 code after P1 to P5b: quotients by a variable
(already 0.3 to 0.5 of the original), `Mod`, products of products, sums
of three or more terms before `*`, `/`, a comparison, Long destinations of
sums of three or more, Float consumers, no destination.

### What changes in the code

* **Spec and design (H(a))**: the conversion row "a 48.16 or Float value
  saturates" gets the exception of the `+`/`-` chain; design.md
  "Optimizations": "Reordering whole and Quick terms ... not under a Quick
  destination (saturation is not modular)" no longer holds under a Quick;
  "16.16 with an overflow test under a Quick destination" goes. The tests
  that expect a saturated sum (P22 of design.md: `x.q=q+q` with 20000 ->
  $7FFFFFFF) get the wrapped value ($9C400000, the original's).
* **eval.c, P1**: `P5Y_SAT` (`p5bin`, 7713) and `p5satmark` (8342) go.
  `p5lowmark` (8306) takes `ETC_SAT` when the root is `+` or `-` (today
  only `ETC_KEEP`), and `ETC_FLOOR` under a wanted Word or Byte with a
  `swap` after it. `p5lowable`/`p5lowset` accept more terms: a unary
  minus, a shift (`LSL`/`ASL` as `lsl.l`; `ASR`/`LSR` of a 16.16 value),
  the 16.16 results of P5F_NDIV and P5F_NMULF, later `qmw` and a quotient
  taken as its low 32 bits. `p5sat` (6525) stays for the roots that are a
  product, a quotient or a `Mod` with a Long.
* **eval.c, P4**: `p5fastmark` (7081) recognises a power-of-two divisor or
  factor (2^k, 2^-k exact in 16.16) before NDIV/NMULF/WMUL; `p5fast` writes
  the shift; at the root under `ETC_SAT` the `asl` form with its `bvc.s`,
  inside a P5Y_LOW chain the plain shift. `P5F_*` needs one more flag bit
  (64 is the highest today).
* **compilerlib and eval.c, P3/P2**: one assembler block with the product
  core and the exits `qmx` (saturated), floor (a Long), overflow reported
  (comparison), `qmw` (low 32 bits); new tokens after `$D612`; `p5bin`'s
  `ETO_MUL` branch calls them without `p5callin`'s widening when both
  operands are 16.16 values and the consumer is the root (`ETC_SAT`,
  `ETC_FLOOR`) or a P5Y_LOW chain. The register contract (d1 destroyed,
  a0/a1 used as scratch) must fit `p5callin`'s frame; if a0/a1 are not
  free there, a `movem` adds about 44 cycles (the measured values above
  are without it). libtest and a host test against `exprarith_q48`.
* **eval.c, P5a/P5b**: in `p5bin`'s `ETY_EXACT` branch (7684) a case
  before the pair code: one side a `+`/`-` of two 16.16 values, the other
  a 16.16 value; the `a-b REL 0` form as a comparison of a and b. For
  `(a+b)/2^k` a form of P4's shift with the `roxr`.
* **The classes (exprtyping.c)** do not change: every package is a code
  choice of "Optimizations that keep the value"; only H(a) changes a rule.
* **Byte identity**: every package changes the executables of programs
  with Quick expressions (one PREV_INTENDED list per package); P1 and P4
  make them smaller (the original's sizes), P3/P2 replace 21 instructions
  per product by 4. blitz2 itself changes (compilerlib is embedded); no
  library file of `acidlibs`/`deflibs` changes unless compilerlib is also
  in a library file (not checked).
* **Budgets (task 5.1)**: after P1 to P4 the Quick loops of bmath and
  bq48 should be at or below the original's values except `q*q` (+3) and
  the quotients; set them once after the packages, as decided.

## 7. Open questions for the user

**Q1. A product (or quotient) as a term of a `+`/`-` chain under a Quick:
`q3=q1*q2+q4` with q1*q2 = 40000.** H(a) says the chain's result wraps
and "a product out of range still saturates"; the two meet here.

* (i) The chain wraps whatever its terms: 40000 + q4 wraps (-25536 + q4).
  Intermediates stay exact, only the conversion wraps; `q1*q2-q5*q2` that
  comes back into range is exact. Fastest: `qmw`, no range test (about
  391 for `q*q+q`, below the original's 459). `q3=q1*q2` alone still
  saturates.
* (ii) Each product saturates first, then the chain wraps: 32767.99 + q4.
  Not the exact intermediate (`q1*q2-q5*q2` can be wrong by the cut);
  cost: `qmx` per product (about 460).
* (iii) A chain with a product or quotient in it saturates as today, only
  chains of plain values wrap. Exact; cost: the pair code stays for these
  (707 today, about 560 with the `qmx` core).

Recommendation: (i). It is what H(a) says literally (the conversion of a
chain wraps, intermediates exact), it is the only reading where the sum is
exact whenever the true result is in range, and it is the fastest.

**Q2. `-q` at the top (option C, being implemented as saturating).** With
H(a) `q3=0-q1` wraps (-(-32768) stays -32768) while C's `q3=-q1` would
give 32767.9999. The design treats the unary minus with `+ -` everywhere
else.

* (a) wrap: `neg.l` alone, the original's code (39 cycles).
* (b) saturate as C does now (`neg.l/bvc.s/subq.l`, about 50).

Recommendation: (a), for the same value as `0-q` and inside chains; C's
implementer then needs only the plain `neg.l` (the difference is the one
value -32768).

**Q3. `q*2` saturates, `q+q` and `q LSL 1` wrap.** This follows from H(a)
and Q12 as decided; P4 keeps it (the `asl` form with the saturation).
Named so that it is a known difference, no decision needed unless the
user wants `*` by a power of two to wrap too (not recommended: a product
is a product).

**Q4. Which packages.** Recommendation: P1, P4, P3, P2 now, P5a and P5b
after them; P5c (code twice per expression) and P6 not without a program
that shows the need.

For the coordinator (no user decision): the register contract of the new
routines (a0/a1), whether compilerlib's block is also part of a library
file, and the host tests of `qmx`/`qmw`/the shift forms before any of
them is used.

## 8. Files

`~/.local/share/bb2-c-work/review2/quick-situations-data/`:

* `qsit.bas`, `qsit.run1.out`, `qsit.run2.out`, `qsit.expect`, `gen.py`:
  the candidate sequences and routines (`qmw`, `qmx`), their two runs and
  the expected values of the 20 operand pairs.
* `qstm.bas`, `qstm.idx`, `qstm.port.out`, `qstm.cd210.out`, `genstm.py`:
  the 25 statements, port and 2.10.
* `model.py`: the bit-level model of both routines against the rule.
* `stat.py`, `stat2.py`, `cd-stat-simple.out`, `cd-stat-all.out`: the text
  count over the CD's sources (section 5 uses `cd-stat-all.out`).

Limits: one operand set per loop (12.5, 3.25, 1.25; `MULU` times depend on
the bits); `qstm` one run; the "est" values are sums of measured parts, not
runs of generated code; the frequency count is static and its typing
approximate; the pass's register allocation can add moves the inline
sequences do not have.
