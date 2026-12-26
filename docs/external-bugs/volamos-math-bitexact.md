# volamos 0.28.0: `mathtrans.library` and `mathffp.library` results differ from the ROM's in the last bits (report)

Draft, not posted. To be posted at https://github.com/sidick/volamos by the
maintainer of this repository; the issue would carry `ffp.c` of the
example at its end. Example project: `volamos-math-bitexact-example/`.

Title:

    mathffp/mathtrans: results are not bit-identical to the ROM's (SPPow, SPExp, ...; SPAdd/SPSub/SPMul/SPDiv at the extremes)

Body:

---

## Summary

volamos computes the `mathtrans.library` functions and some `mathffp`
operations with its own arithmetic. For most inputs the results agree
with the Kickstart libraries, but the FFP words differ in the last bits for
9 of 18 `mathtrans` calls tried, and for `SPAdd`/`SPSub`/`SPMul`/`SPDiv`
at the ends of the FFP range (mantissa of all ones, the smallest and the
largest exponent). Programs that print or compare FFP results show it:
`1.5^2` via `SPPow` prints `2.249999` with the ROM and `2.25` under
volamos (Blitz Basic 2 `Print 1.5^2`).

This is a request, not a claim that the ROM's values are better: if
volamos' values are intended ("transcendental rounding noise") it would
help to have a way to get the ROM's, for example a `mathtrans.library` file
of a Kickstart/Workbench through `--libs-dir` (not tried for `mathtrans`;
for `mathffp` volamos runs a 68k `mathffp.library` given that way in place
of its native handlers).

## Environment

- volamos 0.28.0, Linux x86-64
- `volamos --no-config --volumes-dir sys ffp > volamos.txt`
- the program built with m68k-amigaos-gcc 16.2-rc29
  (`m68k-amigaos-gcc -noixemul -m68000 -O1 -o ffp ffp.c`)
- the expected side: Kickstart 3.1, A1200 configuration (68020) of
  Amiberry; the same binary, output to a file

## Reproduction

`ffp.c` opens both libraries and prints raw FFP words. Part 1 (`T`
lines): `SPPow`, `SPExp`, `SPLog`, `SPLog10`, `SPSqrt`, `SPSin`, `SPCos`,
`SPTan`, `SPAtan`, `SPSinh`, `SPCosh`, `SPTanh`, `SPAsin`, `SPAcos` on
small arguments. Part 2 (`F` lines): `SPFix`, `SPAbs`, `SPNeg`,
`SPFloor`, `SPCeil` for each of 24 FFP words, and `SPCmp`, `SPAdd`,
`SPSub`, `SPMul`, `SPDiv` for each ordered pair of them.

`mathtrans` (`trans-rom.txt`, `trans-volamos.txt` of the example; FFP words,
`SPPow(power=D1, arg=D0)`):

    call                 ROM        volamos
    Pow 1.5^2            8fffff42   90000042    (ROM 2.2499998, volamos 2.25)
    Pow 2^.5             b504f541   b504f341
    Pow 3^2              90000244   90000044
    Exp 2                ec732843   ec732643
    Log 10               935d8d42   935d8e42
    Sin 1                d76aa640   d76aa440
    Tan 1                c7592541   c7592341
    Atan 1               c90fda40   c90fdb40
    Asin .5              860a9140   860a9240

(`Exp 1`, `Log 2`,
`Log10 100`, `Sqrt 2`, `Cos 1`, `Sinh 1`, `Cosh 1`, `Tanh 1` and `Acos .5`
agree.)

`mathffp` (`ffp-valid-diff.txt`): for operands that are valid FFP words
(zero, or the top bit set and a nonzero exponent field) 21 results differ:
6 of 121 for `SPAdd`, 8 of 121 for `SPSub`, 2 of 121 for `SPMul`, 5 of
100 for `SPDiv` (the division is only run on valid, nonzero words), none
for `SPCmp`; for example

    add 80000041 ffffff41: ROM bfffff42, volamos c0000042   (1.0 + 0.99999994)
    sub a0000042 ffffff41: ROM 800004c0, volamos 800002c0
    div c0000041 ffffff7f: ROM aaaaaa7f, volamos ffffff7f
    mul 80000001 800000c0: ROM 80000080, volamos 00000000   (underflow)

Unary functions on valid words had no difference. The remaining `F` lines
(not valid words: zero with an exponent or sign, a mantissa without the top
bit set) differ in 975 lines; the ROM's results there are not specified
and some of them did not come back at all (a `SPDiv` on an unnormalised
operand hung the run), so they are not part of the request, only a hint
for how far the two implementations agree on such input. An earlier check
of the same kind in bb2-c's library tests (`libs_emulator`, `[mathstr]`,
58632 cases of FFP conversions and modulo on arbitrary long words) had 16
cases that differ.

## Expected

The Kickstart 3.1 values of the second column above. The ROM's rounding
and its handling of the ends of the range.

## Actual

The values of the third column.

## Impact

Programs that print FFP results or compare them for equality get other
digits or other branches than on an Amiga; bb2-c's tests that compare the
program output with the emulator's (`1.5^2`, `Log10`, trigonometric
values) differ in the last digit under volamos. Most of these are an issue
of expectations (use a tolerance); the issue is filed so that the
difference is known, and for the question of the `--libs-dir` route.
