# Group 2: why seven perf loops are slower than the original

Measured on HEAD 3dbac1f11 (worktree build, a500 cycle-exact, one session
per configuration, one run each plus one earlier clib run). Cycles per call:

| loop | clib (port compiler, port libs) | orig (port compiler, CD libs) | cd (CD blitz2 2.10, CD libs) | where the difference is |
|---|---|---|---|---|
| bcmp.whilelq | 19.2 / 20.7 | 20.7 | 16.2 | compiler |
| bcmp.leqq | 115.2 | 115.2 | 107.2 | compiler |
| bcmp.qgtl | 110.7 | 111.2 | 105.2 | compiler |
| bmath.asg_q | 32.2 | 32.7 | 32.7 | none |
| bstr.cvi | 535.2 / 535.7 | 467.2 | 469.2 | libraries (two routines) |
| binput.inkey | 655.1 / 654.6 | 601.8 | 601.7 | library (string assignment) |
| bmath.wmod | 258.8 / 258.2 | 247.2 | 248.7 | library (modlib) |

Run noise is about +-1.5 cycles (whilelq 19.2 and 20.7 in two clib runs).

## bmath.asg_q: not slower

The loop body is byte-identical at the same address in port and CD output
(`move.l -32724(a5),d0 : move.l d0,-32716(a5)`), 32.2 against 32.7. The
"~35" came from applying (BUDGET-3)/1.01 to a `35~5` line; that form is
"highest of five runs ~ tolerance" (tests/perf/budgets.txt:708), not
measurement + 1 % + 3. Nothing to fix.

## bcmp.whilelq, leqq, qgtl: the exact Long/Quick comparison of #1177

Cause: `cmplq`, programs/blitz2/src/eval.c:2595-2630. Introduced by
01ad2d22d (2026-11-21, fix of #1177), six days before the rework's first
code change (535a2f5c9, 2026-11-27). Not a type-system-rework regression;
the values are the ones recorded when bcmp was added (budgets.txt:392-399).

| loop | CD 2.10 | port | cycles |
|---|---|---|---|
| whilelq `cnt<w` | `clr.w d1 : swap d1 : ext.l d1 : cmp.l d1,d0` | `neg.w d1 : swap d1 : ext.l d1 : subx.l d1,d0` | 18 -> 20 (+2 by count, +3 to +4.5 measured) |
| qgtl `x>cnt` | `swap d1 : clr.w d1 : cmp.l d1,d0` | `neg.w d0 : swap d0 : ext.l d0 : subx.l d0,d1` | 14 -> 20 (+6) |
| leqq `cq=y` | `clr.w d1 : swap d1 : ext.l d1 : cmp.l d1,d0` | `tst.w d1 : bne.s +6 : swap d1 : ext.l d1 : cmp.l d1,d0` | 18 -> 26 (+8) |

The original's code is the bug: it cuts the Quick's fraction, or keeps
only the Long's low word. The port's extra instructions carry the
fraction. I found no shorter exact sequence:

* lt/ge needs floor(q) as a long (swap + ext.l, 8), the fraction's borrow
  (neg.w, 4) and a subtraction that takes it (subx.l, 8; cmp.l would be 6
  but ignores X).
* eq/ne needs two independent facts about q (fraction 0, whole part equal
  as 32 bits); a branch-free merge gives false positives.

Why whilelq measures 1 to 2.5 cycles above the count: guess, bus/DMA
alignment of the 2-cycle longer pass or run noise.

Proposed fix: none inside the comparison. The only way below the original
is a different change: branch on the condition codes instead of
`Scc d0 : ext.w d0 : tst.w d0 : beq.w` (both compilers write that chain
for every If/While). Estimated 12 to 14 cycles per condition. It changes
every executable with an If or While and is an extension, not a fix; not
analysed further here.

## bmath.wmod: the floor fix-up's test order (type-system-rework)

Cause: `domodword`, libs/acidlibs/modlib.c:104-114. The floor Mod came
with 959c9c4c1 (2026-11-28, #1197/#1198, rework task 4.7: 247.2 -> 286.8);
216ff4cb2 (2026-11-30, review 2 option E) brought it to 258.6. This one is
a rework cost.

After `ext.l : divs.w : swap`, for a positive remainder and divisor:

    original:  tst.w d0 : bpl.s skip                            4+10 = 14
    port:      tst.w d0 : beq.s 1f : eor.w d0,d1 : bpl.s 1f     4+8+4+10 = 26

Fix (same d0 in every case, d1 is free by the operator contract):

    swap    d0
    eor.w   d0,d1      ; N = the signs differ
    bpl.s   1f         ; same sign, or remainder 0 with divisor >= 0
    eor.w   d0,d1      ; the divisor again
    tst.w   d0
    beq.s   1f         ; remainder 0, divisor negative
    add.w   d1,d0
    1: rts

Common path 14, as the original. Saving 12: about 258.5 -> 246.5
(original 248.5). Changes modlib in acidlibs and every executable with a
Word or Byte Mod (PREV_INTENDED); no output changes.

## bstr.cvi: +68 from two routines, both older than the rework

The loop code is identical for clib and orig; the two calls differ.

1. strings1lib copstring ($C600), +30 for the 2-byte string.
   libs/acidlibs/strings1lib.c:60-65: `BLITZ_THUNK_PRE(stringmode,
   stringmode_c, "d0-d1", ...)` is `movem : move.l 12(sp),d0 : jsr
   stringmode_c : movem : rts`, the C body a routine of its own. The
   original is one routine. Since b1562bab4 (2026-11-15, libs-performance
   5.1): faster for long strings (bstr.asg_s 1229 against 1367.5), slower
   below 8 bytes.

       original, len 2:  cmpi.l #8,d0 : bcs.w : subq.w #1,d0 : bmi.w : loop : clr.b (a3)         184
       port, len 2:      jsr : moveq #7,d1 : cmp.l d0,d1 : bcc.s : tst.l d0 : beq.s : subq.w #1,d0 : loop : clr.b (a3) : rts   214

   Fix: the short path in the assembler entry, the C routine only from 8
   bytes on:

       movem.l d0-d1,-(sp) : move.l 12(sp),d0
       moveq #7,d1 : cmp.l d0,d1 : bcs.s long
       subq.w #1,d0 : bmi.s 2f
       1: move.b (a0)+,(a3)+ : dbf d0,1b
       2: clr.b (a3) : movem.l (sp)+,d0-d1 : rts
       long: jsr _stringmode_c : movem.l (sp)+,d0-d1 : rts

   174 for len 2. Saving about 40 for every fetch of a string variable
   shorter than 8 characters, +2 for longer ones.

2. Cvi's length test, +36. libs/acidlibs/stringfunclib.c:1193-1212
   (`cvbytes`) and :1233-1237 (`cvistring_c`), the fix of #288, 0ba82ae0c
   (2026-11-14).

       original:  movea.l d0,a0 : movea.l d0,a3 : move.b (a0)+,d0 : lsl.w #8,d0 : move.b (a0),d0 : rts      62
       port:      movea.l d0,a3 : move.l -4(a2),d1 : moveq #1,d2 : cmp.l d1,d2 : bcs.s : movea.l d0,a0 : (the three) : rts   98

   Fix A (safe): an assembler entry with `moveq #2,d1 : cmp.l -4(a2),d1 :
   bhi.s short` (26 instead of 36). Saving 10.
   Fix B (needs a check): the compiler writes `clr.b (a3)+` behind every
   string argument (seen in both loops here), so a 1-byte string already
   reads as c,0; only length 0 needs the test. `move.b (a0)+,d0 : beq.s
   rare` and the length test only on the rare path: 70 when the first
   byte is not 0. Saving 28, none for values below 256. Whether every form
   of string argument has the terminator is not verified.

With 1 and A: about 535 -> 485; with 1 and B: about 467 (original 469.1).
Both change acidlibs (strings1lib, stringfunclib) and the executables
that link them (PREV_INTENDED); no output changes. Cvi is also a listed
candidate of compiler-intrinsics (budgets.txt:222-224); an inline Cvi
would drop the copy as well.

## binput.inkey: +53, the string assignment of an empty string

Inkey$ itself is the same in both (editlib doinkey, inputoutputlib
dogetsingle, blitzkeyslib binkey: same instructions). The difference is
strings2lib astring/lastring, libs/acidlibs/strings2lib.c:90-123, since
a16e9d27e / 5dd3347a8 (2026-11-15/16, libs-performance 5.2); older than
the rework. The comment at :76-78 names it.

    original:  move.l d0,-4(a1) : beq.w endass ... endass: clr.b (a1)                                    10+12
    port:      move.l d0,-4(a0) : bsr.w strcopy_c : moveq #7,d1 : cmp.l d0,d1 : bcc.s : tst.l d0 : beq.s : clr.b (a0) : rts   80

The port's two short branches before it save 8, so +50 by count.

Fix: the original's early exit, after strings2lib.c:103:

    move.l  d0,-4(a0)
    beq.s   4f
    3: bsr.w _strcopy_c
    ...
    4: clr.b   (a0)
       move.l  (sp)+,d1
       move.l  (sp)+,(sp)
       rts

Saving about 58 for an empty string that fits: 655 -> about 597
(original 601.7). Cost: 8 cycles for every non-empty assignment into
existing memory (bstr.asg_s and its kin; the original pays 12 there).
Changes strings2lib in acidlibs and every executable with a string
assignment (PREV_INTENDED); no output changes.

## Summary

| loop | cause | rework? | fix | saving |
|---|---|---|---|---|
| bcmp.whilelq/leqq/qgtl | exact compare of #1177 (cmplq) | no, 01ad2d22d | none in the compare | 0 |
| bmath.asg_q | none (budget form misread) | - | - | - |
| bmath.wmod | floor fix-up order | yes, 959c9c4c1 / 216ff4cb2 | eor/bpl first | 12 |
| bstr.cvi | copstring thunk + #288 test | no, b1562bab4, 0ba82ae0c | short path in the entry; cheaper test | 40 + 10 (A) or 28 (B) |
| binput.inkey | empty assignment calls the copy | no, a16e9d27e | beq to clr.b | 58 |

Savings are instruction-timing counts, not measured: no fix was built.
