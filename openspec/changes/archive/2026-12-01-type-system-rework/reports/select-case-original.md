# Select/Case in the original (measured 2026-11-28)

Question of task 4.6: does the original compare a Case with the Select value
exactly, or convert the Case to the Select's type first?

Measured with `corpusrun case --side originals` (matrix orig210 and orig195,
libs cd); each source sets r=1 when the Case matches, r=2 for Default, and
reports r. Both originals gave the same result in every case.

| Setup | Select | Case | Original | Exact comparison would give |
|---|---|---|---|---|
| `w.w=3` | `w` | `3.5` | matches (1) | no match |
| `w.w=3` | `w` | `3.7` | matches (1) | no match |
| `w.w=4467 : l.l=70003` | `w` | `l` | matches (1) | no match |
| `l.l=10` | `l/3` | `10/3.0` | matches (1) | no match |
| `l.l=3` | `l` | `3.5` | matches (1) | no match |
| `q.q=3` | `q` | `3.5` | no match (2) | no match |
| `q.q=3 : p.q=3.5` | `q` | `p` | no match (2) | no match |
| `f.f=3` | `f` | `3.5` | no match (2) | no match |
| `w.w=3 : f.f=3.5` | `w` | `f` | matches (1) | no match |
| `w.w=3` | `If w=3.5` | | false (2) | false |

Reading: the original converts each Case to the type of the Select value
(a whole Select cuts the fraction towards zero, 3.7 -> 3, and wraps a wider
Long into a Word); a Quick or Float Select compares with the fraction. The
same comparison in an `If` is exact (`If w=3.5` false).

Each source has this shape (one TestCase, CheckEq against 99 to report r):

    !TestCase{c}
      w.w=3 : r.w=0
      Select w
        Case 3.5 : r=1
        Default : r=2
      End Select
      !CheckEq{r,99,"r"}
    !EndTestCase

## Occurrence in the example sources (static scan, 2026-11-28)

Sources: the CD's 724 `.bb`/`.bb2` files (`archive/cd`) and the 261 of
`archive/aminet` (AmiBlitz 2.42 distribution), detokenised with
`bbsrc detok --ted` (the CD's BLITZ2, ACIDLIBS, DEFLIBS); 1626 and 687 Case
lines. Looked for a Case whose value is not exactly representable in the
type of its Select: a constant with a point, a variable or expression of
another type, a constant outside the Select type's range.

- No Case has a constant with a point.
- Cases with variables or expressions: STARTREK (`Select sz`, Cases `\dz`,
  `sw3`, `-sw`: all Quick by the default type, sz Quick; exact in both),
  CAFFEINEFREE (`Asc("x")` against a Word), RICLOCK and RICommoditiesLib1
  (library functions, whole), thilo's file includes (`Cvl("FORM")` and the
  like against `header.l`): none changes.
- Constants beyond a Word (`$40000`, `$80000`, `$400000`, `$800000`,
  `$2000000`): every Select is `ev.l` (RICLOCK, EDIT, FRAC, wizard,
  ppceq2b, RICommoditiesLib1).
- Constants 128-255: Selects on `Asc(...)`, Word variables (DUNGEN's
  `key`/`k`, Investigator3's `libnum.w`) or `#numcols`; no Byte Select.
- libinfo: `Select (cmdtype LSR 8)` (cmdtype.w) with `Case -128`: no match
  in the original and none with the exact comparison.

Result: no place in these sources where the exact comparison gives
another branch than the original.
