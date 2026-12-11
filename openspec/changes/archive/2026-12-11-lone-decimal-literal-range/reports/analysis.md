# #1328: the lone decimal literal beyond the Long range - analysis

Date: 2026-12-11. Base: main = e4e8ac363 (the compiler binary in
`build/amiga/blitz2/` is of 02:02; the only later source commit, 0440edbcd,
adds a comment). No change to the repository. Guesses are marked "guess".

## Summary

* **Where it is read.** `fetchnum` (`programs/blitz2/src/libcall.c:299-367`)
  reads the digits; `fetchdec` (`:446-505`) keeps the low 32 bits in `numval`
  (the adds wrap, `decshift`/`deccarry` record it) and the first 19 digits in
  `decsig`. A whole literal from 2^32 is refused there unless the typing pass
  may take it (`:345-350`, `p5takesconst`, `eval.c:5216`), and beyond 2^47-1
  always. The written value travels as `p5lit.q` (`libcall.c:579-592`,
  `eval.c:5305-5307`); the pass takes it only beside a Quick-class operand,
  in a comparison with a Byte, Word or Long, or as such a `Case`
  (`exprtyping.c:2573`, `cls_big` `:2458`, `cls_bigval` `:2467`), and
  `p5end` refuses a wide literal anywhere else (`eval.c:9308-9311`, `:9374`,
  `p5wideok` `:8884`).
* **Today (measured, port).** 2147483648..4294967295: the Long of the bit
  pattern in every consumer but beside a Quick and in a comparison; no
  warning but `quickwrap`. 4294967296..2^47-1: "Numeric Over Flow" in every
  consumer but beside a Quick (`q*E`, `q<E`) and in a comparison beside a
  Long. From 2^47: "Numeric Over Flow" everywhere. A literal with a point is
  accepted up to the largest Float (9223371487098961920, below 2^63);
  `9223372036854775807.0` and `9.3e18` are "Numeric Over Flow".
* **Originals (measured, 1.95 and 2.10 agree in all 19 probes).**
  2147483648..4294967295 as the port (Long of the bit pattern, also beside a
  Quick). 4294967296, 4294967297, 5368709119 wrap silently (0, 1,
  1073741823). 5368709120, 10000000000, 2^47-1, 2^47, 3e14 (whole), 2^63,
  2^64: "Numeric Over Flow". (`fetchdec`, `blitz2.s:10833-10852`: only the
  shifts are checked, so a literal is refused when its wrapped prefix reaches
  2^29, else wrapped; `docs/blitz2/deviations.md:175` names `47244640255` as
  one that wraps to -1 - not measured here.) So no BB2 source can rely on a
  literal from 2^47 on having a useful value.
* **CD count: 0 in every class.** No source of the 724 of
  `tests/data/blitz2-cd.tsv` (and none of 49 further files with a source
  extension on the CD) has a decimal literal of 2147483648 or more, whole or
  with a point or exponent, in code, comment or string. The largest decimal
  literal is `Header=1097683824` (BUI8 and BUI9 `SHED/SHAPE-ED/SHAPEFORMAT.BB`).
  No CD executable changes under any option.
* **Recommendation: (b)**, "Numeric Over Flow" beyond +-(2^47-1), as today
  and as the calculation (`300000000000000+0`). The mixed form costs a new
  warning, a new kind of constant and at least six more decisions (below),
  for literals no original accepts and no CD source has; the user who wants
  the Float writes `3e14` or `300000000000000.0`, which works today.
* **Conflicts to decide** (section 5): the main rule replaces #1248's
  requirement and tests; rule (1) "value unchanged" does not hold for a
  literal that is not exactly a Float (`r.l=4294967297.0` is 0 today, the
  calculation `4294967297.0*1` gives 1); `r.l=4294967295` and
  `#k=2147483648` get a new `decwrap`; `Data` is not in the list of whole
  uses; the mixed form's "beyond 64 bits" limit cannot hold for the Float
  consumers (the largest Float is below 2^63).

## 1. Method

* Port: 27 consumers x 53 expressions, one source per probe (1431 sources),
  compiled with `build/amiga/blitz2/blitz2-compiler -s ... -e ... -w all -r`
  under volamos 0.25.0 with the port's `mathffp.library` (the call of
  `tools/lib/volamos/README.md`); every executable that was written was run
  in the A1200 emulator (`amiga_run --mount-ro`, output to `TEST:`), except
  `dim` and `index` (compile only). Control row `1000`.
* Originals: one scratch test of the BASIC test model outside the repository
  (`corpusrun case --side originals`, cells `port,cd`, `orig195,cd`,
  `orig210,cd`; scratch copy of `model-env.toml` with `top`, `work` and
  `run-dir` in the scratchpad), 19 child programs, one literal each, 11
  consumers per child, the printed output read from the failed check.
* CD: a byte scan of the sources (numbers are text in a tokenised source)
  for a decimal number, with or without point and exponent, not preceded by
  `$`, `%`, a letter, a digit, `_` or `.`, of a value of 2147483648 or more.
  Checked with a lower limit (1e8: 5 hits, 2 in code, 2 in strings, 1 in a
  comment). A scan of all 4310 files of the CD finds such digit runs only in
  binary data, guides and the manual text.
* Scripts and raw results were in the session's scratchpad (disposable); the
  tables below are the results.

Consumers (the column names of the tables; `E` the expression):

| Name | Source |
|---|---|
| nprint, str | `NPrint E`; `NPrint Str$(E)` |
| long, word, byte, quick, float | `l.l=E`, `w.w=E`, `b.b=E`, `q.q=E`, `f.f=E`, then `NPrint` |
| lparam, qparam, fparam | `Statement s{a.l}` / `{a}` / `{a.f}` printing `a`, called `s{E}` |
| const | `#c=E : NPrint #c` |
| cnif | `CNIF E>0` prints 1, `CELSE` 0 |
| dim, index | `Dim a.b(E)`; `Dim a.l(3) : NPrint a(E)` (compiled only) |
| shift, and | `r.l=E LSR 1`; `k.l=-1 : r.l=k AND E` |
| addlong, addnone | `k.l=1 : r.l=k+E`; `NPrint k+E` |
| mulfloat, addfloat | `h.f=0.5 : g.f=h*E`; `h.f=1 : g.f=h+E` |
| mulquick, cmpquick | `q.q=0.25 : r.l=q*E`; `q.q=1 : r.l=(q<E)` |
| cmplong, if | `l.l=1 : r.l=(l<E)`; `r.l=0 : If E Then r=1` |
| dc, data, asm | `Dc.l E` read with `Peek.l`; `Data.l E` read; `MOVE.l #E,d0 : PutReg d0,r` |

`NOF` "Numeric Over Flow", `IllOp` "Illegal Operator for Type", `IllConst`
"Illegal Constant Expression", `BadData` "Bad Data", `Garbage` "Garbage at
End of Line"; `[name]` a warning of the compile (a warning before an error
is printed too). A Quick of $7FFFFFFF prints as 32768.

## 2. The port today (question 2)

### 2.1 Lone literals and unbracketed calculations

In the rows of a calculation without brackets the operand consumers bind
the first number only (`k+2147483647+1`); the bracketed rows of 2.2 are the
reference for the calculation's rule.

| E | nprint | str | long | word | byte | quick | float | lparam | qparam | fparam | const | cnif | dim | shift | and | addlong | addnone | mulfloat | addfloat | mulquick | cmpquick | cmplong | if | dc | data | asm | index |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `1000` | 1000 | 1000 | 1000 | 1000 | -24 | 1000 | 1000 | 1000 | 1000 | 1000 | 1000 | 1 | ok | 500 | 1000 | 1001 | 1001 | 500 | 1001 | 250 | -1 | -1 | 1 | 1000 | 1000 | 1000 | ok |
| `2147483648` | -2147483648 | -2147483648 | -2147483648 | 0 | 0 | 0 [quickwrap] | -2.147483E+9 | -2147483648 | 0 [quickwrap] | -2.147483E+9 | -2147483648 | 0 | ok | 1073741824 | -2147483648 | -2147483647 | -2147483647 | -1.073741E+9 | -2.147483E+9 | 536870912 | -1 | -1 | 1 | -2147483648 | -2147483648 | -2147483648 | ok |
| `3000000000` | -1294967296 | -1294967296 | -1294967296 | 24064 | 0 | 24064 [quickwrap] | -1.294967E+9 | -1294967296 | 24064 [quickwrap] | -1.294967E+9 | -1294967296 | 0 | ok | 1500000000 | -1294967296 | -1294967295 | -1294967295 | -6.474836E+8 | -1.294967E+9 | 750000000 | -1 | -1 | 1 | -1294967296 | -1294967296 | -1294967296 | ok |
| `4294967295` | -1 | -1 | -1 | -1 | -1 | -1 | -1 | -1 | -1 | -1 | -1 | 0 | ok | 2147483647 | -1 | 0 | 0 | -.5 | 0 | 1073741823 | -1 | -1 | 1 | -1 | -1 | -1 | ok |
| `4294967296` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | 1073741824 | -1 | -1 | NOF | NOF | NOF | NOF | NOF |
| `4294967297` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | 1073741824 | -1 | -1 | NOF | NOF | NOF | NOF | NOF |
| `10000000000` | NOF | NOF | NOF | NOF | NOF | NOF [quickwrap] | NOF | NOF | NOF [quickwrap] | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | -1794967296 | -1 | -1 | NOF | NOF | NOF | NOF | NOF |
| `140737488355327` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | -1 | -1 | -1 | NOF | NOF | NOF | NOF | NOF |
| `140737488355328` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `300000000000000` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `1000000000000000` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `9223372036854775807` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `9223372036854775808` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `18446744073709551615` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `18446744073709551616` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `100000000000000000000` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `-2147483649` | 2147483647 | 2147483647 | 2147483647 | -1 | -1 | -1 [quickwrap] | 2.147483E+9 | 2147483647 | -1 [quickwrap] | 2.147483E+9 | 2147483647 | 1 | ok | 1073741823 | 2147483647 | -2147483648 | -2147483648 | 1.073741E+9 | 2.147483E+9 | -536870913 | 0 | 0 | 1 | 2147483647 | 2147483647 | 2147483647 | ok |
| `-4294967296` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | -1073741824 | 0 | 0 | NOF | NOF | NOF | NOF | NOF |
| `-140737488355327` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | 0 | -1 | -1 | NOF | NOF | NOF | NOF | NOF |
| `-140737488355328` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `2147483647+1` | 2.147483E+9 | 2.147483E+9 | -2147483648 [decwrap] | 0 [decwrap] | 0 [decwrap] | 0 [quickwrap] | 2.147483E+9 | -2147483648 [decwrap] | 0 [quickwrap] | 2.147483E+9 | -2147483648 [decwrap] | 1 | ok [decwrap] | 2147483647 | -2147483648 [decwrap] | -2147483647 | -2147483647 | 1.073741E+9 | 2.147483E+9 | 536870912 | -1 | -1 | 1 | -2147483648 [decwrap] | Garbage | -2147483648 [decwrap] | ok [decwrap] |
| `65536*65536` | 4.294967E+9 | 4.294967E+9 | 0 [decwrap] | 0 [decwrap] | 0 [decwrap] | 0 | 4.294967E+9 | 0 [decwrap] | 0 | 4.294967E+9 | 0 [decwrap] | 1 | ok [decwrap] | -2147483648 | 0 [decwrap] | 1 [decwrap] | 4.294967E+9 | 2.147483E+9 | 4.294967E+9 | 1073741824 | -1 | -1 | 1 | 0 [decwrap] | Garbage | 0 [decwrap] | ok [decwrap] |
| `4294967296+1` | NOF | NOF | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF [decwrap] | NOF | NOF [decwrap] | NOF | NOF | NOF | NOF | 1073741825 | NOF | NOF | NOF | NOF | NOF | NOF | NOF [decwrap] |
| `140737488355327+0` | NOF | NOF | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF [decwrap] | NOF | NOF [decwrap] | NOF | NOF | NOF | NOF | -1 | NOF | NOF | NOF | NOF | NOF | NOF | NOF [decwrap] |
| `140737488355327+1` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | 0 | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `300000000000000+0` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `1e10` | 1E+10 | 1E+10 | 1410065408 [longwrap] | -7168 | 0 | 32768 | 1E+10 | 1410065408 [longwrap] | 32768 | 1E+10 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | 1410065408 | 1E+10 | 5E+9 | 1E+10 | -1794967296 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `3000000000.0` | 3E+9 | 3E+9 | -1294967296 [longwrap] | 24064 | 0 | 32768 | 3E+9 | -1294967296 [longwrap] | 32768 | 3E+9 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | -1294967296 | 3E+9 | 1.5E+9 | 3E+9 | 750000000 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `3000000000.5` | 3E+9 | 3E+9 | -1294967296 [longwrap] | 24064 | 0 | 32768 | 3E+9 | -1294967296 [longwrap] | 32768 | 3E+9 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | -1294967296 | 3E+9 | 1.5E+9 | 3E+9 | 750000000 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `4294967297.0` | 4.294967E+9 | 4.294967E+9 | 0 [longwrap] | 0 | 0 | 32768 | 4.294967E+9 | 0 [longwrap] | 32768 | 4.294967E+9 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | 0 | 4.294967E+9 | 2.147483E+9 | 4.294967E+9 | 1073741824 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `140737488355327.0` | 1.407374E+14 | 1.407374E+14 | 0 [longwrap] | 0 | 0 | 32768 | 1.407374E+14 | 0 [longwrap] | 32768 | 1.407374E+14 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | 0 | 1.407374E+14 | 7.036874E+13 | 1.407374E+14 | -1 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `140737488355328.0` | 1.407374E+14 | 1.407374E+14 | 0 [longwrap] | 0 | 0 | 32768 | 1.407374E+14 | 0 [longwrap] | 32768 | 1.407374E+14 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | 0 | 1.407374E+14 | 7.036874E+13 | 1.407374E+14 | 0 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `300000000000000.0` | 3E+14 | 3E+14 | 838860800 [longwrap] | 0 | 0 | 32768 | 3E+14 | 838860800 [longwrap] | 32768 | 3E+14 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | 838860800 | 3E+14 | 1.5E+14 | 3E+14 | 1283457024 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `1e15` | 1E+15 | 1E+15 | -1543503872 [longwrap] | 0 | 0 | 32768 | 1E+15 | -1543503872 [longwrap] | 32768 | 1E+15 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | -1543503872 | 1E+15 | 5E+14 | 1E+15 | -1459617792 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `1e18` | 1E+18 | 1E+18 | 0 [longwrap] | 0 | 0 | 32768 | 1E+18 | 0 [longwrap] | 32768 | 1E+18 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | 0 | 1E+18 | 5E+17 | 1E+18 | 0 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |
| `9223372036854775808.0` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `18446744073709551616.0` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `1.5e15` | 1.5E+15 | 1.5E+15 | -134217728 [longwrap] | 0 | 0 | 32768 | 1.5E+15 | -134217728 [longwrap] | 32768 | 1.5E+15 | NOF [longwrap] | IllConst | ok [longwrap] | IllOp | IllOp | -134217728 | 1.5E+15 | 7.5E+14 | 1.5E+15 | 2113929216 | -1 | -1 | 1 | NOF | BadData | NOF | ok [longwrap] |

### 2.2 Bracketed calculations (the rule the lone literal shall follow) and the Float limit

`dc`, `data` and `asm` refuse the bracket (an artefact of the probe).

| E | nprint | str | long | word | byte | quick | float | lparam | qparam | fparam | const | cnif | dim | shift | and | addlong | addnone | mulfloat | addfloat | mulquick | cmpquick | cmplong | if | dc | data | asm | index |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `(2147483647+1)` | 2.147483E+9 | 2.147483E+9 | -2147483648 [decwrap] | 0 [decwrap] | 0 [decwrap] | 0 [quickwrap] | 2.147483E+9 | -2147483648 [decwrap] | 0 [quickwrap] | 2.147483E+9 | -2147483648 [decwrap] | 1 | ok [decwrap] | 1073741824 [decwrap] | -2147483648 [decwrap] | -2147483647 [decwrap] | 2.147483E+9 | 1.073741E+9 | 2.147483E+9 | 536870912 | -1 | -1 | 1 | Garbage | NOF | Illegal Assembler Addressing Mode | ok [decwrap] |
| `(65536*65536)` | 4.294967E+9 | 4.294967E+9 | 0 [decwrap] | 0 [decwrap] | 0 [decwrap] | 0 | 4.294967E+9 | 0 [decwrap] | 0 | 4.294967E+9 | 0 [decwrap] | 1 | ok [decwrap] | 0 [decwrap] | 0 [decwrap] | 1 [decwrap] | 4.294967E+9 | 2.147483E+9 | 4.294967E+9 | 1073741824 | -1 | -1 | 1 | Garbage | Garbage | Illegal Assembler Addressing Mode | ok [decwrap] |
| `(4294967296+1)` | NOF | NOF | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF | NOF | NOF | NOF | NOF | NOF | NOF | Garbage | NOF | Illegal Assembler Addressing Mode | NOF [decwrap] |
| `(140737488355327+0)` | NOF | NOF | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF | NOF [decwrap] | NOF | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF [decwrap] | NOF | NOF | NOF | NOF | NOF | NOF | NOF | Garbage | NOF | Illegal Assembler Addressing Mode | NOF [decwrap] |
| `(140737488355327+1)` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | Garbage | NOF | Illegal Assembler Addressing Mode | NOF |
| `(300000000000000+0)` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | Garbage | NOF | Illegal Assembler Addressing Mode | NOF |
| `(4294967297.0*1)` | 4.294967E+9 | 4.294967E+9 | 1 [decwrap] | 1 [decwrap] | 1 [decwrap] | 32768 | 4.294967E+9 | 1 [decwrap] | 32768 | 4.294967E+9 | IllConst | IllConst | ok [decwrap] | 0 [decwrap] | 1 [decwrap] | 0 | 4.294967E+9 | 2.147483E+9 | 4.294967E+9 | 1073741824 | -1 | -1 | 1 | Garbage | BadData | Illegal Assembler Addressing Mode | ok [decwrap] |
| `(4294967296.0+1)` | 4.294967E+9 | 4.294967E+9 | 1 [decwrap] | 1 [decwrap] | 1 [decwrap] | 32768 | 4.294967E+9 | 1 [decwrap] | 32768 | 4.294967E+9 | IllConst | IllConst | ok [decwrap] | 0 [decwrap] | 1 [decwrap] | 0 | 4.294967E+9 | 2.147483E+9 | 4.294967E+9 | 1073741824 | -1 | -1 | 1 | Garbage | BadData | Illegal Assembler Addressing Mode | ok [decwrap] |
| `(1e10*1)` | 1E+10 | 1E+10 | 1410065408 [decwrap] | -7168 [decwrap] | 0 [decwrap] | 32768 | 1E+10 | 1410065408 [decwrap] | 32768 | 1E+10 | IllConst | IllConst | ok [decwrap] | 705032704 [decwrap] | 1410065408 [decwrap] | 1410065408 | 1E+10 | 5E+9 | 1E+10 | -1794967296 | -1 | -1 | 1 | Garbage | BadData | Illegal Assembler Addressing Mode | ok [decwrap] |
| `(140737488355328.0*1)` | 1.407374E+14 | 1.407374E+14 | 0 [longwrap] | 0 | 0 | 32768 | 1.407374E+14 | 0 [longwrap] | 32768 | 1.407374E+14 | IllConst | IllConst | ok [longwrap] | IllOp | IllOp | 0 | 1.407374E+14 | 7.036874E+13 | 1.407374E+14 | 0 | -1 | -1 | 1 | Garbage | BadData | Illegal Assembler Addressing Mode | ok [longwrap] |
| `(300000000000000.0*1)` | 3E+14 | 3E+14 | 838860800 [longwrap] | 0 | 0 | 32768 | 3E+14 | 838860800 [longwrap] | 32768 | 3E+14 | IllConst | IllConst | ok [longwrap] | IllOp | IllOp | 838860800 | 3E+14 | 1.5E+14 | 3E+14 | 1283457024 | -1 | -1 | 1 | Garbage | BadData | Illegal Assembler Addressing Mode | ok [longwrap] |
| `(3000000000.5+0)` | 3E+9 | 3E+9 | -1294967296 [longwrap] | 24064 | 0 | 32768 | 3E+9 | -1294967296 [longwrap] | 32768 | 3E+9 | IllConst | IllConst | ok [longwrap] | IllOp | IllOp | -1294967296 | 3E+9 | 1.5E+9 | 3E+9 | 750000000 | -1 | -1 | 1 | Garbage | BadData | Illegal Assembler Addressing Mode | ok [longwrap] |
| `9.3e18` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `9223371487098961919` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |
| `9223372036854775807.0` | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF | NOF |

Readings:

* The lone literal `2147483648` differs from `(2147483647+1)` in: `nprint`,
  `str`, `float`, `fparam`, `addnone`, `mulfloat`, `addfloat` (value: the
  Long of the bit pattern against the exact value), `cnif` (0 against 1),
  and in the warning `decwrap` of the whole uses (`long`, `word`, `byte`,
  `lparam`, `const`, `dim`, `shift`, `and`, `addlong`, `index`; `dc` and
  `asm` by the table of 2.1). These are the cells the main rule changes for
  2147483648..4294967295; the whole uses keep their value.
* From 4294967296 the lone literal and a calculation that contains one
  (`4294967296+1`, `140737488355327+0`) are refused in every consumer but
  `mulquick`, `cmpquick`, `cmplong` (the lone literal) - the calculation is
  refused even there (`q*(4294967296+1)`): its literal operand is refused by
  `p5wideok`. The main rule makes all of these compile.
* A literal with a point beyond the Long range: `long`/`lparam` the low 32
  bits of its **Float** with `longwrap`; `word`/`byte` the same without a
  warning; `quick` saturates; `const`, `dc`, `asm` "Numeric Over Flow",
  `cnif` "Illegal Constant Expression", `data` "Bad Data"; `shift`/`and`
  "Illegal Operator for Type", while the calculation `(1e10*1) LSR 1`
  compiles (705032704, `decwrap`).
* `l.l=4294967297.0` is 0 (its Float is 2^32), `l.l=(4294967297.0*1)` is 1
  with `decwrap` (the exact value, `p5calcwhole`, `eval.c:9079`). From 2^47
  the calculation with a point is a Float again (`(140737488355328.0*1)`:
  0, `longwrap`).
* The largest whole literal with a point that is accepted is the largest
  Float: `9223372036854775807.0`, `9.3e18` and `9223372036854775808.0` are
  refused (spec `compiler/expression-types`, "A number with a point or an
  exponent is read up to the range of a Float", scenario "The largest Float
  and beyond").

## 3. The originals (question 2)

Per child the printed lines: `l.l=E`, `w.w=E`, `q.q=E`, `f.f=E`, `NPrint E`,
`Str$(E)`, `r.l=k+E` (k=1), `g.f=h*E` (h=0.5), `r=q*E` (q=0.25), `r=(q<E)`
(q=1), `If E`. `error line 2` is the first use of the literal. A Quick with
no digits shown (`-.`, `32767.`) is the output as printed.

| E | port,cd | orig195,cd | orig210,cd |
|---|---|---|---|
| `2147483648` | -2147483648 ; 0 ; 0 ; -2.147483E+9 ; -2147483648 ; -2147483648 ; -2147483647 ; -1.073741E+9 ; 536870912 ; -1 ; 1 | -2147483648 ; 0 ; 0 ; -2.147483E+9 ; -2147483648 ; -2147483648 ; -2147483647 ; -1.073741E+9 ; 0 ; 0 ; 1 | -2147483648 ; 0 ; 0 ; -2.147483E+9 ; -2147483648 ; -2147483648 ; -2147483647 ; -1.073741E+9 ; 0 ; 0 ; 1 |
| `3000000000` | -1294967296 ; 24064 ; 24064 ; -1.294967E+9 ; -1294967296 ; -1294967296 ; -1294967295 ; -6.474836E+8 ; 750000000 ; -1 ; 1 | -1294967296 ; 24064 ; 24064 ; -1.294967E+9 ; -1294967296 ; -1294967296 ; -1294967295 ; -6.474836E+8 ; 0 ; 0 ; 1 | -1294967296 ; 24064 ; 24064 ; -1.294967E+9 ; -1294967296 ; -1294967296 ; -1294967295 ; -6.474836E+8 ; 0 ; 0 ; 1 |
| `4294967295` | -1 ; -1 ; -1 ; -1 ; -1 ; -1 ; 0 ; -.5 ; 1073741823 ; -1 ; 1 | -1 ; -1 ; -. ; -1 ; -1 ; -1 ; 0 ; -.5 ; 0 ; 0 ; 1 | -1 ; -1 ; -. ; -1 ; -1 ; -1 ; 0 ; -.5 ; 0 ; 0 ; 1 |
| `4294967296` | error line 2: Numeric Over Flow | 0 ; 0 ; 0 ; 0 ; 0 ; 0 ; 1 ; 0 ; 0 ; 0 ; 0 | 0 ; 0 ; 0 ; 0 ; 0 ; 0 ; 1 ; 0 ; 0 ; 0 ; 0 |
| `4294967297` | error line 2: Numeric Over Flow | 1 ; 1 ; 1 ; 1 ; 1 ; 1 ; 2 ; .5 ; 0 ; 0 ; 1 | 1 ; 1 ; 1 ; 1 ; 1 ; 1 ; 2 ; .5 ; 0 ; 0 ; 1 |
| `5368709119` | error line 2: Numeric Over Flow | 1073741823 ; -1 ; -1 ; 1.073741E+9 ; 1073741823 ; 1073741823 ; 1073741824 ; 5.368709E+8 ; 0 ; -1 ; 1 | 1073741823 ; -1 ; -1 ; 1.073741E+9 ; 1073741823 ; 1073741823 ; 1073741824 ; 5.368709E+8 ; 0 ; -1 ; 1 |
| `5368709120` | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `10000000000` | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `140737488355327` | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `140737488355328` | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `300000000000000` | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `9223372036854775808` | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `18446744073709551616` | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `1e10` | 1410065408 ; -7168 ; 32767. ; 1E+10 ; 1E+10 ; 1E+10 ; 1410065408 ; 5E+9 ; -1794967296 ; -1 ; 1 | 2147483647 ; -1 ; -. ; 1E+10 ; 1E+10 ; 1E+10 ; 2147483647 ; 5E+9 ; 0 ; -1 ; 0 | 2147483647 ; -1 ; -. ; 1E+10 ; 1E+10 ; 1E+10 ; 2147483647 ; 5E+9 ; 0 ; -1 ; 0 |
| `3000000000.0` | -1294967296 ; 24064 ; 32767. ; 3E+9 ; 3E+9 ; 3E+9 ; -1294967296 ; 1.5E+9 ; 750000000 ; -1 ; 1 | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `8388607.0` | 8388607 ; -1 ; 32767. ; 8388607 ; 8388607 ; 8388607 ; 8388608 ; 4194303 ; 2097151 ; -1 ; 1 | 8388607 ; -1 ; -1 ; 8388607 ; 8388607 ; 8388607 ; 8388608 ; 4194303 ; 0 ; -1 ; 0 | 8388607 ; -1 ; -1 ; 8388607 ; 8388607 ; 8388607 ; 8388608 ; 4194303 ; 0 ; -1 ; 0 |
| `8388608.0` | 8388608 ; 0 ; 32767. ; 8388608 ; 8388608 ; 8388608 ; 8388609 ; 4194304 ; 2097152 ; -1 ; 1 | error line 2: Numeric Over Flow | error line 2: Numeric Over Flow |
| `1e15` | -1543503872 ; 0 ; 32767. ; 1E+15 ; 1E+15 ; 1E+15 ; -1543503872 ; 5E+14 ; -1459617792 ; -1 ; 1 | 2147483647 ; -1 ; -. ; 1E+15 ; 1E+15 ; 1E+15 ; 2147483647 ; 5E+14 ; 0 ; -1 ; 0 | 2147483647 ; -1 ; -. ; 1E+15 ; 1E+15 ; 1E+15 ; 2147483647 ; 5E+14 ; 0 ; -1 ; 0 |
| `1e18` | 0 ; 0 ; 32767. ; 1E+18 ; 1E+18 ; 1E+18 ; 0 ; 5E+17 ; 0 ; -1 ; 1 | 2147483647 ; -1 ; -. ; 1E+18 ; 1E+18 ; 1E+18 ; 2147483647 ; 5E+17 ; 0 ; -1 ; 0 | 2147483647 ; -1 ; -. ; 1E+18 ; 1E+18 ; 1E+18 ; 2147483647 ; 5E+17 ; 0 ; -1 ; 0 |

1.95 and 2.10 agree in every probe. Beside what the summary says: `r.l=1e10`
is 2147483647 in the originals (`SPFix` saturates; the port: 1410065408 with
`longwrap`, a known deviation), and a whole part from 8388608 with a point
is refused there (#1239).

## 4. The code (question 1)

### 4.1 Where a lone decimal literal is read today

| Place | What |
|---|---|
| `libcall.c:446-505` `fetchdec` | `numval` = the value modulo 2^32, `decsig` the first 19 significant digits, `decbuf` the digits for the 48.16 value |
| `libcall.c:299-367` `fetchnum` | `.`/`e` -> `fetchpoint2`/`decffp` (the nearest Float, "Numeric Over Flow" above the largest); else whole: `decq48` (`:220-238`); refused when beyond 2^47-1, or from 2^32 when a `Data` value or `!p5takesconst()` (`:345-348`); `litwide` set (`:350`) |
| `libcall.c:567-618` `fetchnum3` | `lit.q`/`lit.qset` for a whole literal from 2^31 (`:585`), `lit.wide`; the leaf with `value = numval` |
| `eval.c:5198-5214` `p5constleaf`, `:5305-5307` | the facts into the node of the typing pass (`q`, `qset`, `wide`) |
| `eval.c:5216` `p5takesconst` | false in a constant evaluation (`constmode`: `#c=`, `CNIF`, `Dc`, `Dcb`, assembler operand, `~E~`, `Dim` by the table: all "Numeric Over Flow") |
| `exprtyping.c:2573` | the literal is 48.16 (`CK_Q`) only with the sibling mark `CS_Q48`; else `CK_W` of its Long |
| `exprtyping.c:2458-2479` `cls_big`, `cls_bigval`; `exprtyping_bigcase` `:2988` | the two consumers that set the mark for a lone literal: beside a Quick (#1250), in a comparison or `Case` beside a Byte, Word or Long (#1327) |
| `exprtyping.c:2292-2382` `dc_node`, `dc_of`, `dc_big` | the state of a decimal calculation; a lone literal is `DC_LIT` with its written value in `dval` (`:2316-2319`), but `dc_big` wants an operator or a minus sign (`:2382`) |
| `exprtyping.c:2398-2413` `dc_q48`, `:2927-2932` `dc_root`, `:3020-3070` `dc_walk`/`exprtyping_decimal` | where a calculation beyond the Long range is 48.16, and where it gives `ETD_WRAP` (`decwrap`) or `ETD_OVER` |
| `eval.c:9093-9102` `p5decimal`, `:9190-9257` `p5typewarn` | the warnings: `decwrap`, `longwrap` (`:9234-9245`, a constant of Float class under a wanted Long; `p5pointlit` gives the written whole value), `quickwrap` (`:9247-9252`, from `p5qval`) |
| `eval.c:9287-9330`, `:9374` `p5end` | `bigs`: "Numeric Over Flow" for a wide literal without the pass or not classed 48.16 |
| `eval.c:8177-8236` `p5constresult` | the value of a constant evaluation; a literal with a point by its written whole value, "Numeric Over Flow" beyond the Long range (`:8229-8233`) |

### 4.2 The main rule (the lone literal as the calculation, within 2^47-1)

The mechanisms exist twice already: the literal as a 48.16 leaf (#1250,
#1327) and the calculation's consumers (#1321). The main rule joins them.
Places (estimate, a guess from reading, not from a prototype): 150 to 250
changed lines in three files, most of it in `exprtyping.c`.

1. `libcall.c:345-350`: no refusal from 2^32 up to 2^47-1 outside `Data`
   (see conflict C4); `numval` already holds the low 32 bits. `litwide`
   changes its meaning or goes.
2. `exprtyping.c`: `dc_big` (`:2380`), `dc_root` (`:2927`), the callers of
   `dc_q48` (`:2597`, `:2680-2684`, `:2752`, `:2877`: `n->kind == ETN_BIN`)
   and `dc_walk` (`:3026`) take a `DC_LIT` beyond the Long range as they take
   a `DC_PART`; the leaf case `:2573` already types it `CK_Q` under the mark.
   The host tests of `exprtyping` get the new cases.
3. `eval.c`: `p5end` `:9308-9311` and `:9374` (the refusals) go;
   `p5decimal(&root->t, ET_LONG)` (`:9322`) then warns in a constant
   evaluation; `p5wideok` (`:8884`) goes; `quickwrap` (`:9247`) must read
   the written value (`q.q=4294967295` is -1 without a warning today, the
   calculation's rule gives `quickwrap`).
4. Rule (1), `r.l=1e10` with `decwrap`: `p5typewarn` `:9234-9245` (the
   whole literal with a point beyond the Long range: `W_DECWRAP` instead of
   `W_LONGWRAP`), about 10 lines if only the warning changes; more if the
   value becomes the written value's low 32 bits (`p5encode` `eval.c:5880`,
   `p5litconv` `:7915-7970`; conflict C2) or if Word and Byte destinations
   and the constant evaluations are included (conflict C3).
5. Tests and texts: a bug-orig test `fixed-orig = 1328` with the cells
   `port`, `orig195`, `orig210` (the originals' values of section 3 as
   deviations); `decwrap` tests of `tests/blitz2/compiler-cli`; the rework
   of the tests that pin today's rule (4.4); spec deltas (4.5);
   `docs/blitz2/expression-types.md` (lines 256-260, 385-392, the rows
   `decwrap` and `longwrap` of the table at 1290-1294), the kind-F rows
   #1248 and a new #1328 in `docs/blitz2/deviations.md`.

Value changes of the main rule (from the tables): for 2147483648..4294967295
`NPrint`, `Str$`, an untyped parameter, a Float destination or parameter, an
operand beside a Float, `NPrint k+E`, `CNIF E>0`; for 4294967296..2^47-1
everything that is "Numeric Over Flow" today compiles. The whole uses keep
the value of 2147483648..4294967295 and gain `decwrap`. For
4294967296..5368709119 the whole uses return to the originals' value (0, 1,
...), now with a warning.

### 4.3 The mixed form (beyond 2^47-1)

On top of the main rule (estimate, a guess: 100 to 150 lines, plus the
warning):

1. `libcall.c:343-348`: no "Numeric Over Flow" for `EXA_OVF` of `decq48`;
   instead the nearest Float by `decffp(0)` (which refuses above the largest
   Float), `numval` the low 32 bits, a new fact of the leaf ("whole literal
   beyond 48 bits").
2. `exprtyping.c`: a new kind of constant: whole by notation, of Float class
   where no whole value is taken, a Long of the low 32 bits where one is
   (the leaf case `:2565-2580`, `dc_node` `:2311-2320`, where `dval` is
   limited to 2^47-1 by `DC_MAX` `:276`).
3. `eval.c`: the value by consumer (`p5encode`, `p5litconv`,
   `p5constresult`), the Quick destination wrapping modulo 65536 (a literal
   with a point saturates there, so the literal cannot simply be read as
   `E.0`), `decwrap` and the new warning in `p5typewarn`.
4. The new warning: `shared/ab3job/warnlist.h`, `W_TYPELAST` in `parse.h`,
   `typewarntext` (`parse.c:688`), the usage text of `ab3args.c` and its host
   test, the row in `docs/blitz2/expression-types.md`, the site's list, three
   `compiler-cli` tests (`warn_X`, `warn_X_off`, `warn_X_werr`), a
   requirement in `compiler/warnings`.

Proposed warning, if the mixed form is taken:

| Name | Text | Where |
|---|---|---|
| `decround` | Decimal constant beyond 48 bits rounded to a Float | a whole literal written in decimal beyond -(2^47-1) to 2^47-1 that is taken as the nearest Float: without a destination (`NPrint 300000000000000`, `Str$`, an untyped parameter), under a Float destination or parameter (`f.f=300000000000000`), beside a Float (`g.f=h*300000000000000`); not under a whole use (`decwrap`), not under a Quick destination (`quickwrap`), not a literal with a point or an exponent (`3e14`, `300000000000000.0`) |

Whether it warns for a literal that is exactly a Float (`281474976710656`,
2^48) is open; "not where the value is exact" of the row `decwrap` suggests
no.

What the mixed form leaves open (each needs a decision):

* M1. Beside a Quick (`q*E`, `q<E`, `x.q=q+E`): 48.16 cannot hold the
  value. Today "Numeric Over Flow" (spec scenario "Beyond 48 bits",
  `x.q=q+140737488355328`). The mixed form names only a Float operand.
* M2. A comparison beside a Byte, Word or Long (`l<300000000000000`):
  #1327's exact comparison ends at 2^47-1.
* M3. A calculation with such a literal (`300000000000000+0`,
  `-300000000000000` is a minus sign over the literal): the calculation is
  "Numeric Over Flow" beyond 2^47-1 by the user's answer "Numeric Over Flow
  everywhere (Recommended)" (spec "A decimal constant calculation beyond the
  Long range keeps its exact value"). With the mixed form the lone literal
  compiles and `E+0` does not: the lone literal no longer follows the
  calculation.
* M4. The limit. The largest Float is 9223371487098961920, below 2^63, so
  for a Float consumer "Numeric Over Flow" starts there, not at 2^64. Either
  two limits by consumer (whole uses up to 2^64-1, Float consumers up to the
  largest Float; the reader does not know the consumer when it reads the
  number) or one limit, the largest Float (guess: the simpler one).
* M5. The constant evaluations (`#c=E`, `CNIF E`, `Dc.l`, the assembler
  operand, `Dim`): whole uses with the low 32 bits and `decwrap`, or refused
  as a literal with a point is there today (`#c=1e15` "Numeric Over Flow").
* M6. The island: `f.f=4294967297` (within 2^47, after the main rule) is
  rounded to a Float without a warning, as `f.f=16777217` and
  `f.f=300000000000000.0` are today; only the whole literal beyond 2^47
  would warn.

### 4.4 The project's tests that pin today's rule

A scan of `tests/` (code part of the lines): 367 whole decimal literals of
2147483648 or more in 31 files (240 up to 4294967295, 120 up to 2^47-1, 7
beyond), 588 with a point or exponent. Most are comparisons or operands
beside a Quick (`bug-orig/compiler/compiler-quick-cmp-whole-const`,
`compiler-whole-cmp-beyond-long`) and stay. To rework under the main rule
(by name, not run): `tests/blitz2/literal-whole-overflow`,
`literal-whole-bitpattern`, `const-eval-overflow`, `const-eval`,
`literal-q48-const-whole`, `ab3/model/literal-whole-overflow`, the five
`bug-orig/compiler/compiler-whole-literal-wrap*` tests of #1248, and the
warning tests that list `r.l=1e10` as `longwrap` (`warn-types`,
`compiler-cli`). `tests/blitz2/literal-whole-beyond-48` stays under (b) and
changes under the mixed form or (c). Every executable of a test whose
literal changes its value needs `PREV_INTENDED`.

### 4.5 Requirements the main rule modifies

`openspec/specs/compiler/expression-types/spec.md`:

* "A whole literal that does not fit a Long is refused" (line 663, #1248):
  the scenarios `r.l=5368709117`, `r.l=4294967296`, `#c=4294967297`
  ("Numeric Over Flow") and "The bit patterns of a Long stay"
  (`r.l=4294967295` gains `decwrap`); "Beyond 48 bits" stays under (b).
* "A whole constant takes its smallest type" (525), "A whole constant beyond
  the Long range beside a Quick is a 48.16 constant" (648), "The notation of
  a whole constant decides only its type" (1411, the sentence that defers to
  #1328), "A decimal constant calculation beyond the Long range keeps its
  exact value" (1325, or a new requirement beside it).
* "A number with a point or an exponent is read up to the range of a Float",
  scenario "A number without a point or an exponent" (`r.l=99999999999`
  "Numeric Over Flow, as before"): 99999999999 is below 2^47, so the main
  rule alone changes it to the low 32 bits with `decwrap`.
* "A whole number written with a point is its whole value where a whole
  value is taken", scenario "The Long range by the written value"
  (`#k=2147483648.0` "Numeric Over Flow, as before"): touched only if rule
  (1) reaches the constant evaluations (C3).

`openspec/specs/compiler/warnings/spec.md`: "A Float conversion that wraps
warns" (108-114: its scenario is `r.l=1e10` -> `longwrap`), "A decimal
constant that wraps to 32 bits warns" (176) with the scenario at 186-188
("`r.l=1e10` ... `longwrap` and not `decwrap`"); the row lists of the
editor requirement (151) if a warning is added.

## 5. Conflicts (reported, not resolved)

* **C1. #1248.** Its fix made `r.l=4294967296` "Numeric Over Flow"; it is
  in the spec (663), in `docs/blitz2/deviations.md:175`, in the fix overview
  (`site/data/fixoverview.yaml:9215`) and in five bug-orig tests. The main
  rule turns the error into the original's wrapped value with a warning for
  the whole uses. The requirement, the deviation row and the website entry
  need new wording (the fix is then "the wrap warns and the other consumers
  get the written value", not "refused").
* **C2. Rule (1), "value unchanged".** For `r.l=1e10` and
  `r.l=3000000000.0` (exactly Floats) today's value is the low 32 bits of
  the written value. For a literal that is not exactly a Float it is not:
  `r.l=4294967297.0` is 0 today, the written value's low 32 bits are 1, and
  the calculation `4294967297.0*1` gives 1 with `decwrap` (spec scenario
  "Whole destinations beyond the Long range"). `r.l=1e15` is -1543503872
  today; the written value's low 32 bits are -1530494976 (computed, not
  measured). "decwrap" and "value unchanged" cannot both hold there: either
  the value becomes the written value's (as inside the Long range, #1325,
  and as the calculation) or the warning names a value that is not the low
  32 bits of the constant.
* **C3. The reach of rule (1).** `longwrap` is given only under a Long
  destination or parameter. `w.w=1e10` and `b.b=1e10` wrap without a
  warning; `#c=1e10`, `Dc.l 1e10`, `MOVE.l #1e10,d0` are "Numeric Over
  Flow" (spec: "as before"), `CNIF 1e10>0` "Illegal Constant Expression",
  `1e10 LSR 1` and `k AND 1e10` "Illegal Operator for Type". The rule says
  "under a whole use"; the calculation `(1e10*1)` warns `decwrap` under
  Word and Byte and as a shift and bit operand. Which of these the rule
  means is not said.
* **C4. `Data`.** `Data.l 4294967301` is "Numeric Over Flow" by a scenario
  of 663 (the original: 5); `Data.l 2147483648` is -2147483648 without a
  warning. `Data` takes no calculation, so "follows the calculation" gives
  no answer, and it is not in the list of whole uses of rule (3).
* **C5. New `decwrap` on bit patterns written in decimal.** By rule (3)
  `r.l=4294967295`, `l AND 4294967295`, `Dc.l 3000000000`, `MOVE.l
  #4294967295,d0` and `#k=2147483648` (the definition used by the scenario
  "A bit pattern and a # constant stay") warn `decwrap`; `q.q=4294967295`
  gains `quickwrap`. Consistent with `l.l=2147483647+1`; named here because
  the spec says "as before and in the originals" for these lines. No CD
  source has one.
* **C6. The mixed form against the calculation's rule** (M3) and against
  the brief's limit (M4).
* **C7. Existing unevenness, not caused by #1328:** `q.q=10000000000`
  prints `quickwrap` and then fails with "Numeric Over Flow"; `#c=1e10`
  prints `longwrap` and then fails; a lone `1e10 LSR 1` is refused while
  `(1e10*1) LSR 1` compiles.

## 6. Recommendation (question 4)

| Option | Beyond +-(2^47-1) | Cost | Against it |
|---|---|---|---|
| (b) "Numeric Over Flow" | as today, as the calculation, as the originals for every literal measured | none beyond the main rule; spec scenario "Beyond 48 bits" and `literal-whole-beyond-48` stay | a literal of 15 or more digits needs a point or an exponent to be a Float |
| (c) Float | the literal as `E.0` | small in the reader (guess: 20 to 40 lines); whole uses then take the Float's low 32 bits (C2), a Quick destination saturates instead of wrapping, the calculation `E+0` stays refused (M3) | a whole number silently loses digits; two readings of one notation at 2^47 |
| mixed | whole uses low 32 bits + `decwrap`, else Float + new warning, Quick `quickwrap` | the largest: a new kind of constant, a new warning with its tests and texts, the decisions M1 to M6 | no source needs it: 0 on the CD, refused by 1.95 and 2.10; the lone literal stops following the calculation |

Recommended: **(b)**. The reasons are measured: no CD source has such a
literal, the originals refuse every probe from 5368709120 on, and the
calculation is already "Numeric Over Flow" there by the user's answer, so
(b) keeps one rule for the literal and the calculation. The Float is
available today by writing the point or the exponent. If the user prefers
the Float, plain (c) with the decision of C2 is cheaper than the mixed form;
the mixed form is only worth its cost if the low 32 bits of a 64-bit literal
under a whole use are wanted, for which there is no case.

## 7. For the coordinator to decide or put to the user

1. C1: the new wording of #1248's requirement and website entry.
2. C2: rule (1) for a literal that is not exactly a Float: the written
   value's low 32 bits, or today's value.
3. C3: which whole uses rule (1) covers (Word and Byte destinations, the
   constant evaluations, shift and bit operands).
4. C4: `Data` with a lone literal beyond the Long range.
5. C5: confirm the new `decwrap` (and `quickwrap`) on 2147483648..4294967295
   written in decimal under a whole use, also at a `#` definition.
6. Point 4: (b), (c) or the mixed form; for the mixed form M1 to M6 and the
   warning's name and text.
