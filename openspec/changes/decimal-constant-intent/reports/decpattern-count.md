# Count for task 3.5: the places `decpattern` would newly warn on

State: bb2-c main = a5b6e4d70 with tasks 3.3/3.4 (#1327) applied, 2026-12-10.
Counted before the warning's code (task 3.5, design D10, Q18).

## Result

| | CD (724 sources) | `tests/corpus/tests` (74 sources) |
|---|---|---|
| `=`/`<>` with a constant side | 3090 | 93 |
| ... a decimal constant side (literal, whole value with a point, calculation, decimal `#` constant) | 2844 | 91 |
| `Case` with a constant | 1491 | 14 |
| **places `decpattern` would warn on** | **1, in 1 source** | **1, in 1 test** |

The places:

| Source | Line | Text | Why |
|---|---|---|---|
| `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/C2P_EXAMPLE.BB2` | 95 | `Case 128` | the `Case` of `Select #numcols`, a constant Select of Byte type (its value below 128): 128 under a Byte `Select` is the byte -128 (#1302) |
| `tests/corpus/tests/t14_select.bas` | 14 | `Case 200 : NPrint "byte 200"` | the `Case` of `Select c` with `c.b=200`: the byte -56, written as 200 on purpose (the test of the byte `Select` templates) |

No `=` or `<>` of the CD or the corpus compares a Byte value with a decimal
constant from 128 to 255, a Word value with one from 32768 to 65535 or a
Long value with one from 2147483648 to 4294967295. The candidates the count
looked at and dropped: 66 `MaxLen s$=180` and similar (a string, not a
comparison of a whole value), 7 comparisons of a Word variable with a
constant from 128 to 255 (a Word holds it exactly: no bit pattern), 7 of a
Quick variable (default type) with such a constant, 2 of a Long variable,
4 `If ILBMViewMode=32768` and the like (`ILBMViewMode` is a Long function,
`libs/acidlibs/ilbmifflib.c`: inside the Long range, exact).

## Method

* The sources and the parser of the count `tasks/1321-hex-compare-count.md`
  of the decisions repository (its `an.py`; the plain-text sources made
  with `bbsrc detok`), a throw-away script `dp.py` in the scratchpad
  (`/tmp/claude-1000/s/934252144573/scratchpad/dci4/dp/`, not committed)
  that walks every parsed expression:
  * every `=` and `<>` that is no assignment with one constant side
    (numbers and `#` constants only) and one other side; the constant side
    decimal when every leaf is a decimal number or a `#` constant whose
    definition has only such leaves (`ckind` of `an.py`: no `$`/`%`
    number, also not through a `#` constant); its value whole (a number
    with a point counts when its value is whole);
  * the type of the other side as `an.py` infers it (suffix, `DEFTYPE`,
    the first suffixed use, arrays, `NEWTYPE` fields, function types); a
    Byte or Word side only as one element (a variable, array element,
    field, function value: `a+0` takes no bit pattern, #978/#1298), a Long
    side any expression;
  * the value in the band of the type: 128..255 (Byte), 32768..65535
    (Word), 2147483648..4294967295 (Long);
  * every `Case` with a decimal constant, its `Select` the nearest one
    above it in the source, with the same bands.
* Caveats: the type of a name is inferred, not compiled (a default type
  `DEFTYPE` in effect is taken for an undeclared name; a library function
  without a suffix has no type and is not counted, read by hand above); a
  nested `Select` gives its `Case`s to the inner one until the next
  `Select` line; 92 CD sources have tokens of libraries not in the token
  list (`{L:N}`, a function of unknown type). A scratch build with the
  warning (task 3.5) gives the compiler's own count for the project's
  tests.
