# For loops

What For, Next and Pop For compile to (`dofor`, `donext2` and the routines
in front of them in `programs/blitz2/src/tokens2.c`, `popnext3` in
`stmts.c`). The requirements: `openspec/specs/compiler/for-loops/spec.md`
(in the change `compiler-for-loops` until it is archived); the decisions and
the measurements: `openspec/changes/compiler-for-loops/design.md`, issue
#1440.

A loop compares before each pass, in the direction of the step's sign; a
step of 0 counts as positive. Next adds the step to the counter in memory.
The comparison is exact and signed over the counter's whole range; a counter
that passes its limit wraps and the loop goes on. So no code may take the
condition from the flags of the addition: with an overflow they describe the
value that does not fit.

## Without runtime error checking

| Value | Constant or simple | Otherwise |
|---|---|---|
| counter | addressed at A5, or at A4 for a local | its address, a long on the stack, for an array element or a field behind a pointer |
| end value | part of the comparison | on the stack |
| step | part of the addition; fixes the direction of the comparison | on the stack; its sign is tested in every pass |

The values are pushed in this order. The end value and the step take a word
for a Byte or Word counter, else a long. A loop with a constant end and step
and a simple counter has nothing on the stack.

An end value or step is constant when the compiler knows its value in the
counter's type (`evalctype`, `eval.h`): a literal, a `#constant` or an
expression of them. A whole number too large for a Byte or Word counter
counts with its low bits. A constant with a fraction or an exponent that is
outside the range of the counter's type is converted when the program runs,
like a variable, so it is on the stack.

The addition is `addq`/`subq`, `addi`, or `moveq` and `add` for a Long step
from -128 to 127; a step whose low word is 0 (every whole step of a Quick)
is added to the high word only. The comparison is `tst` for 0, `moveq` and
`cmp` for a Long or Quick end value from -128 to 127, else `cmpi`. A Float
goes through SPAdd and SPCmp of mathffp.

The comparison stands behind the body, in the code of Next, and the For
branches to it: a pass has one branch, taken except at the end. The
counter's address in A2, a Float counter in D0 and the FFP base in A6 are
loaded at the For and again at Next for the addition, so the comparison
needs no loads of its own (`forload`):

```
  <start value stored, values pushed, forload>
  bra.w  test
body:
  ...
  <forload>
  <step added to the counter>
test:
  <comparison>
  ble.s  body              .w for a body of more than about 110 bytes;
                           bge for a negative step or swapped operands
  <values off the stack>
```

## With runtime error checking

The word `fO`, the counter's address, the end value and the step are on the
stack for every loop, 10 bytes for a Byte or Word counter and 14 for the
others. Next and Pop For compare the word (`nextchkw`, `nextchkl` of
runerrlib) and raise "Next without For". Behind `RunErrsOff` the word is
there and not compared ([extensions.md](extensions.md)).

## Leaving a loop

Pop For removes what the innermost open loop of the source has on the
stack. A Goto removes nothing, so jumping out of the body and back into it
works.

## Tests

`for-values` (what a loop computes), `for-leave` (procedures, Pop For, Goto,
interrupts), `for-stack` (the bytes on the stack), `for-checks` (the runtime
errors) in `tests/blitz2/`; the cycles: `tests/perf/bench/bfor.bas`.
