# volamos 0.25.0: `mathffp.library/SPCmp` sets the condition codes as `tst.l d0`, the ROM does not (report)

Draft, not posted. To be posted at https://github.com/sidick/volamos by the
maintainer of this repository; the issue would carry `spcmp.c` of the
example at its end. Example project: `volamos-spcmp-flags-example/`.

Title:

    fix(mathffp): SPCmp must leave the condition codes the ROM leaves, not those of tst.l d0

Body:

---

## Summary

`sidick/volamos#112` (merged 2026-10-09, "Math libraries: set the
condition codes on Cmp and Tst") makes `SPCmp` set the condition codes
"as a `tst.l d0` would" from the result in D0. For `SPTst` that is what
the ROM does. For `SPCmp` it is not: the ROM leaves the condition codes
of the comparison itself, and for most pairs they are the opposite of the
flags of `tst.l d0`. Code that branches on the flags after `SPCmp` (Blitz
Basic 2's `If a<b` on Floats, a `For` loop over Floats) takes the wrong
branch.

## Environment

- volamos 0.25.0, Linux x86-64
- `volamos --no-config --volumes-dir sys spcmp`
- the program built with m68k-amigaos-gcc 16.2-rc27
  (`m68k-amigaos-gcc -noixemul -m68000 -O1 -o spcmp spcmp.c`)

## Reproduction

`spcmp.c` opens `mathffp.library`, calls `SPCmp` (LVO -42; D1 = left,
D0 = right) for a few FFP pairs, and records `Scc` of GT, LT, EQ, MI, VS
and CS directly after the `jsr` (`Scc` does not change the flags), next to
the value that comes back in D0. 1.5 is `0xC0000041`, 2.5 `0xA0000042`.

    $ volamos --no-config --volumes-dir sys spcmp
    1.5 vs 2.5   d1=c0000041 d0=a0000042 -> d0=-1  GT=0 LT=1 EQ=0 MI=1 VS=0 CS=0
    2.5 vs 1.5   d1=a0000042 d0=c0000041 -> d0= 1  GT=1 LT=0 EQ=0 MI=0 VS=0 CS=0
    1.5 vs 1.5   d1=c0000041 d0=c0000041 -> d0= 0  GT=0 LT=0 EQ=1 MI=0 VS=0 CS=0
    ...

Kickstart 3.1 (A1200 configuration of Amiberry, the same binary):

    1.5 vs 2.5   d1=c0000041 d0=a0000042 -> d0=-1  GT=1 LT=0 EQ=0 MI=0 VS=0 CS=0
    2.5 vs 1.5   d1=a0000042 d0=c0000041 -> d0= 1  GT=0 LT=1 EQ=0 MI=1 VS=0 CS=1
    1.5 vs 1.5   d1=c0000041 d0=c0000041 -> d0= 0  GT=0 LT=0 EQ=1 MI=0 VS=0 CS=0
    ...

(`volamos.txt` and `rom.txt` of the example have all seven pairs.) The
value in D0 is the same on both. The flags are mirrored for every pair
with the two values different (the six unequal pairs of the example; a
probe of 12 unequal pairs, with Kickstart 3.1 and volamos side by side,
had them mirrored in all 12).

## Expected

The autodoc of `mathffp.library/SPCmp`
(http://amigadev.elowar.com/read/ADCD_2.1/Includes_and_Autodocs_3._guide/node0474.html):

    RESULT
        Condition codes set to reflect the following branches:
            GT - fnum2 >  fnum1
            GE - fnum2 >= fnum1
            EQ - fnum2 =  fnum1
            NE - fnum2 != fnum1
            LT - fnum2 <  fnum1
            LE - fnum2 <= fnum1
        Integer functional result as:
            +1 => fnum1 > fnum2
            -1 => fnum1 < fnum2
             0 => fnum1 = fnum2

The autodoc's register line (`SPCmp(fnum1, fnum2)` with D0, D1) does not
agree with its own result lines against the measured ROM: the ROM returns
+1 for D1 = 2.5, D0 = 1.5, so "fnum1" of the result lines is D1 (as the
`.fd` file of the NDK says: `SPCmp(leftParm,rightParm)(d1,d0)`). With
fnum1 = D1 and fnum2 = D0 the ROM behaves as the branch list says: `GT`
(and `GE`, `NE`) when D0 > D1, that is when the integer result is -1.

So the ROM's flags are those of "D0 compared with D1" (a `cmp`-style
result, GT when D0 > D1), whereas `tst.l d0` of the integer result gives
`MI`/`LT` for -1 and `GT` for +1: exactly the other way round for unequal
values. For equal values both give `EQ`.

## Actual

volamos sets the flags from D0 as `tst.l d0` does (1.5 vs 2.5: `LT MI`;
2.5 vs 1.5: `GT`), the mirror image of the ROM's. `SPTst` agrees with the
ROM. A Blitz Basic 2 program's `If a<b` with `a=1.5`, `b=2.5` is false
under volamos, and a Float `For` loop does not run.

The ROM also sets `VS` and `CS` in some rows (the `-1.5 vs 1.5` row of
`rom.txt` has GT, MI, VS and CS set). The autodoc lists only
GT/GE/EQ/NE/LT/LE; callers use those, so the reproducer's expected side is
these six.

## Impact

Every comparison of FFP numbers by a program that branches on the flags
goes the wrong way for unequal values. In bb2-c's tests the Float
comparisons (`If a<b`, `For` over Floats, the Float rows of its expression
matrix) are the largest group that differs between volamos and the
emulator for this reason.

`sidick/volamos#112` changed `IEEESPCmp`/`IEEEDPCmp` and the Tst
functions in the same way; they were not tested here (the reproducer is
for `mathffp` only), and the autodocs of the `mathieee*` functions were not
read.
