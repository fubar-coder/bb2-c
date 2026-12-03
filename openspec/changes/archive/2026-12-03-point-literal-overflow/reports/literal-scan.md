# Literals of the new path, and the measurements of SPFlt

Tasks 1.1 and 1.2 of `point-literal-overflow` (2026-12-02).

## 1.1 The scan

A one-off scan (a throw-away script, not in the repository) of every
number with a point or an exponent in the sources, strings and comments
left out, classified by design.md decision 1: the whole part's Long
overflows (a shift: "Numeric Over Flow" today; an add carries: the value
wraps), the whole part is 8388608 or more, the fraction's Long overflows
or is 8388608 or more, or the fraction has more than 9 digits and is not
0 (its divisor wraps). The digits are read as `fetchdec` reads them.

| Sources | Files | Hits |
| --- | --- | --- |
| the CD's example sources (`tests/data/blitz2-cd.tsv`) | 724 | none |
| Aminet's sources (`archive/aminet`, `*.bb`, `*.bb2`) | 261 | none |
| `tests/` (all files but `.toml`, `.md`, `.cmake`, `.orig`, `.expect`) | | the four tests of #1239 only (below) |
| `site/src` (the site's examples) | | none (three hits are prose: "100000000.", "2147483647.") |

The hits in `tests/`:

| Source | Line | Literal | Today |
| --- | --- | --- | --- |
| `tests/bug-orig/compiler/compiler-point-literal-overflow.test.bas` | 8 | `2147483647.0` | Numeric Over Flow |
| same | 9 | `2.147483647e9` | Numeric Over Flow (the fraction) |
| `tests/bug-orig/compiler/compiler-point-literal-overflow-min.test.bas` | 8 | `2147483648.0` | Numeric Over Flow |
| same | 9 | `2.147483648e9` | Numeric Over Flow (the fraction) |
| `tests/bug-orig/compiler/compiler-point-literal-overflow-limit.test.bas` | 8 | `8388608.0` | Numeric Over Flow |
| `tests/bug-orig/compiler/compiler-point-literal-overflow-exp.test.bas` | 8 | `9000000e1` | Numeric Over Flow |

The other hits of the scan are no sources: corpus outputs (`*.out`),
declaration and checksum data (`tests/data/`), the benchmark budgets.

No source of the corpus, the CD, Aminet or the tests compiles today with a
wrapped literal, so no source's executable changes by the fix: the
candidates for `-DPREV_INTENDED` are only the tests of #1239 that compile
now (and blitz2, blitz2-ab3 as programs).

## 1.2 The measurements

Measured on the emulator (A1200, `corpusrun pass --observe`) with blitz2
2.10 of the CD and the CD's libraries (`ref`), and with the port (the
commit before the fix) with the CD's and with the C libraries: every value
is the same in the three configurations, but where named. The program
prints `Hex$(Peek.l(&rf))`; `L` the Float of a Long variable at run time
(`rf.f=l`, mathffp's `SPFlt`), `C` the same value as a whole-number
constant (converted by the compiler with `SPFlt`).

| Value | FFP | Note |
| --- | --- | --- |
| L 16777217, C 16777217 | `$80000159` | 16777218: the midpoint of 16777216 and 16777218 rounds up |
| L 16777219, C 16777219 | `$80000259` | 16777220: the midpoint of 16777218 (odd mantissa) and 16777220 rounds up |
| L 16777221 | `$80000359` | 16777222: up |
| L 33554433 | `$8000005A` | 33554432: below the midpoint, down |
| L 33554434 | `$8000015A` | 33554436: the midpoint, up |
| L 33554435 | `$8000015A` | 33554436: above the midpoint, up |
| L 33554438 | `$8000025A` | 33554440: the midpoint, up |
| L -16777217, L -16777219 | `$800001D9`, `$800002D9` | the magnitude rounds alike |
| L 2147483647, C 2147483647 | `$80000060` | 2^31 |
| `0.000001e-18` | `$00000000` | below the smallest Float: 0 |
| `1.5` | `$C0000041` | |
| `0.1` | `$CCCCCD3D` | |
| `8388607.0` | `$FFFFFE57` | |
| `.25` | `$8000003F` | |
| `1e10` | `$9502F962` | |
| `1.0e5` | `$C3500051` | the port; blitz2 2.10: "Garbage at End of Line" (#11) |
| `32767.9999` | `$80000050` | 32768.0 |
| `1.3` | `$A6666741` | 1.30000007, not the nearest Float `$A6666641` (the old path rounds twice) |
| `.123456` | `$FCD6803D` | |
| `4294967296.0` | `$00000000` | the whole part wrapped to 0 |
| `0.0000000001` | `$C2F09922` | about 7.09e-10: the divisor 10^10 wrapped |
| `1.4294967296` | `$80000041` | 1.0: the fraction's Long carried to 0 |
| `1.0000000000` | `$80000041` | a fraction of value 0: the divisor is not used |
| `0.00001` | `$A7C5AC30` | |

Refused with "Numeric Over Flow" at line 1 by blitz2 2.10 and by the
port before the fix: `rf.f=2.147483647e9` (the fraction 147483647: the
issue text, which says it compiles, is wrong), `rf.f=3.14159265`,
`rf.f=5000000000.0`, `r.l=99999999999`; and `rf.f=8388608.0`.

**The tie rule.** `SPFlt` rounds a Long to the nearest Float, a value on
the midpoint of two Floats away from zero (up for its magnitude, whatever
the last bit of the mantissa: 16777217 and 16777219 both round up). This
is rounding to the nearest value, so there is no conflict with the spec
scenario "A value between two Floats"; design.md decision 4 takes this
rule ("up from the midpoint").
