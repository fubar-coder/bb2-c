# Proposal

## Why

A whole literal written in decimal beyond the Long range is today, outside
a comparison and outside a calculation with a Quick, the Long of its low 32
bits (2147483648 to 4294967295, without a warning) or "Numeric Over Flow"
(from 4294967296). Its calculation, `2147483647+1`, keeps its exact value
since #1321. So `NPrint 2147483648` prints -2147483648 and
`NPrint 2147483647+1` prints 2.147483E+9, and `f.f=3000000000` is
-1.294967E+9. Issue #1328 is an original bug: blitz2 1.95 and 2.10 give
the same Long, and they wrap 4294967296 to 5368709119 silently (0, 1, ...).
The analysis, with the measurements of the port and the originals and the
CD count (0 sources in every class), is `reports/analysis.md` (a copy of
`tasks/1328-analysis.md` of the decisions repository).

The user decided the case on 2026-12-11 (round `issues-2026-12`, entry
"2026-12-11 #1328: the lone decimal literal beyond the Long range" with its
follow-ups): whole uses "Ich stimme zu" (point 3); a literal with a point
"Zu 1: (b)"; a Quick destination "Zu 2: OK"; beyond ±(2^47-1) and the
conflicts "Punkt 4, Option (b), C1-C5: OK".

## What Changes

- A whole literal written in decimal from 2147483648 up to 2^47-1 (also
  under minus signs, down to -(2^47-1)) is read as the decimal calculation
  of the same value (the rule of `2147483647+1`; the coordinator's proposal
  in the entry, taken by C1 "the main rule"):
  - a 48.16 constant of its written value where no whole value is needed:
    `NPrint`, `Str$`, an untyped parameter, a Float destination or
    parameter, beside a Float, a condition (`NPrint 2147483648` prints
    2.147483E+9, `f.f=3000000000` is 3E+9);
  - under a Quick destination the whole number modulo 65536 with
    `quickwrap` (rule (2), "Zu 2: OK"; C5: `q.q=4294967295` warns);
  - where a whole value is needed (a Byte, Word or Long destination or
    typed parameter, a `#` constant, `CNIF E`, `Dc`, `Dcb`, an inline
    assembler operand, a `~` constant, an array index or size, a shift or
    bit operand, beside a whole value under a whole destination) its low
    32 bits with `decwrap` (rule (3), C1, C5): `r.l=4294967295` -1 and
    `r.l=4294967296` 0, both with `decwrap` (the second: "Numeric Over
    Flow" until now, #1248);
  - `Data.l` as `Dc.l`: the low 32 bits with `decwrap` (C4); `Data.f`
    takes the whole literal exact as a Float (`Data.f 3000000000` is
    3E+9; Q3 (a), "Q3: (a) für beide").
- A lone literal with a point or an exponent whose written value is whole
  and beyond the Long range takes, under the same whole uses, the low 32
  bits of its written value with `decwrap` instead of `longwrap` (rule (1),
  C2, C3): `r.l=1e10` 1410065408 with `decwrap`, `r.l=4294967297.0` 1
  (today 0, the Float's), `w.w=1e10`, `#c=1e10`, `Dc.l 1e10`,
  `MOVE.l #1e10,d0`, `1e10 LSR 1`, `k AND 1e10` as the calculation
  `1e10*1`, and `Data.l 1e10` as `Dc.l 1e10` (1410065408 with `decwrap`,
  "Bad Data" today; Q3 (a)). A value that is not whole (`r.l=3000000000.5`) keeps
  `longwrap`.
- A whole literal beyond ±(2^47-1) stays "Numeric Over Flow" everywhere
  (rule (4), option (b)); no mixed form, no new warning. This holds for
  a whole literal with a point too (`r.l=1e15` stays the Float's
  conversion with `longwrap`, `#c=1e15` "Numeric Over Flow"; Q2 (A),
  "Q2: (A)").
- Comparisons that neither #1250 nor #1327 reads are exact, as the
  calculation's (Q1 (a)): `If g<2147483648` with `g.f=1` true,
  `CNIF 2147483648>0` true, `CNIF 4294967295=-1` false.
- **Changed results** (rule 3 of CLAUDE.md): executables of sources with
  such a literal in a consumer that does not need a whole value; sources
  with a whole literal from 4294967296 to 2^47-1 compile; new `decwrap` and
  `quickwrap` warnings (which do not change an executable). No CD source
  changes (`reports/analysis.md`, "CD count: 0").
- #1248's fix ("Numeric Over Flow" from 4294967296) is replaced for whole
  literals up to 2^47-1 by the wrap with `decwrap` (C1); its requirement,
  deviation row, site entry and its five bug-orig tests follow.

Answered by the user on 2026-12-11 (round `issues-2026-12`, entry
"2026-12-11 lone-decimal-literal-range: Q0-Q3", design.md "Answered
Questions"): Q0 the main rule ("Q0: OK"); Q1 comparisons exact ("Option
(a)"); Q2 the limit 2^47-1 for the literal with a point too ("Q2: (A)");
Q3 `Data.f` and `Data.l` with a point as their destination ("Q3: (a) für
beide"). The spec deltas follow the answers.

## Not in scope

- Comparisons beside a Quick (#1250, #1318) and beside a Byte, Word or Long
  (#1327, D-057): unchanged. The other comparisons are exact (Q1 (a)).
- `$`/`%` literals and `#` constants of a pattern: unchanged (the Long of
  their bit pattern, the round rule on the notation).
- A literal with a point that is not whole, and every literal with a point
  under a Quick destination (saturates) or where a Float is read: unchanged.
- The warning that a comparison is always true or false (#1309).
- `Data.b`, `Data.w`, `Data.q` with a whole literal beyond their range:
  "Bad Data" as before (design D5).
- AB3 mode and `tests/ab3/` (out of build and tests, round `first-release`,
  "AB3 out of build and tests until it is taken up again").
- The website entries, the overview rows and the label `fixed-in-port`:
  the coordinator's (a draft is task 4.1).

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/expression-types`: the requirement "A whole literal that does
  not fit a Long is refused" is renamed and rewritten (the lone literal
  follows the decimal calculation); "A whole constant takes its smallest
  type", "A number with a point or an exponent is read up to the range of
  a Float", "A constant evaluation keeps its values and errors", "The
  notation of a whole constant decides only its type" and "A whole number
  written with a point is its whole value where a whole value is taken"
  are adapted; one requirement is added for a whole literal with a point
  beyond the Long range.
- `compiler/warnings`: "A Float conversion that wraps warns", "A whole
  constant that wraps in a Quick warns" and "A decimal constant that wraps
  to 32 bits warns" name the lone literals.

## Impact

- Code: `programs/blitz2/src/libcall.c` (`fetchnum`, `fetchnum3`),
  `exprtyping.c` (`dc_node`, `dc_big`, `dc_root`, `dc_walk`, the leaf case
  of the classing), `eval.c` (`p5end`, `p5wideok`, `p5typewarn`,
  `p5decimal`, `p5constresult`, `p5litconv`, `p5encode`), `tokens1.c`
  (`dodata`: `Data.f` with a whole literal, `Data.l` with a point, Q3); the host tests of `exprtyping`.
- Tests: a new bug-orig test `fixed-orig = 1328`; the five #1248 tests,
  `tests/blitz2/literal-whole-overflow`, `literal-whole-bitpattern`,
  `const-eval-overflow`, `const-eval`, `literal-q48-const-whole`, the
  warning tests (`warn-types`, `compiler-cli` `warn_decwrap`,
  `warn_longwrap`, `warn_quickwrap`).
- Docs: `docs/blitz2/expression-types.md`, `docs/blitz2/deviations.md`
  (a kind-F row #1328, the rows of #1248 and #1300).
- Overlaps with open changes: `libcall.c` (`acidlibs-on-demand`,
  `console-break-option`: other functions), `eval.c`
  (`compiler-function-optimizer`: `afunction`), `docs/blitz2/deviations.md`
  (`ab3-mode-g5`: row #940). No order between them (design D8).
