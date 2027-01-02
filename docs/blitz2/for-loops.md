# For loops

What For, Next and Pop For compile to (`dofor`, `donext2` and the routines
in front of them in `programs/blitz2/src/tokens2.c`, `popnext` and
`popnext3` in `stmts.c`). The requirements: `openspec/specs/compiler/for-loops/spec.md`;
the decisions and the measurements: `design.md` and `report.md` in
`openspec/changes/archive/2026-12-27-compiler-for-loops/`, issue #1440.

A loop compares before each pass, in the direction of the step's sign; a
step of 0 counts as positive. Next adds the step to the counter in memory.
The comparison is exact and signed over the counter's whole range; a counter
that passes its limit wraps and the loop goes on. So no code may take the
condition from the flags of the addition: with an overflow they describe the
value that does not fit.

## The code of a loop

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
like a variable, so it is on the stack. All of this is the same with and
without runtime error checking.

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

Next may change D0, D1 and A2, with a Float counter also A0, A1 and A6
(mathffp); assembler in the body can keep values in the other registers from
pass to pass. Pop For changes none.

## With runtime error checking

The loop is the same, and it has an entry in the list of the open loops of
its invocation, whose head is at `-8(a4)`
([call-frames.md](call-frames.md)). The entry is a long, the previous head,
and lies below the values of the table above; their size S is 0 to 12 bytes.

```
  <stack check>                       only in a run from the editor
  <start value stored>
  move.l -8(a4),-(a7)                 the entry: the previous head
  <counter's address, end value, step pushed: S bytes>
  lea S(a7),a2 ; move.l a2,-8(a4)     the entry is the newest one now
                                      (S = 0: move.l a7,-8(a4))
  <forload> ; bra.w test
body:
  ...
  lea S(a7),a2 ; jsr nextchk          Next: the check (S = 0: movea.l a7,a2)
  <forload> ; <step added>
test:
  <comparison> ; ble.s body
  <S bytes off the stack>
  move.l (a7)+,-8(a4)                 the entry leaves the list
```

The head changes only when all values are on the stack. So a runtime error
in one of them, or a Function they call, finds the list as it was before the
For: the debugger can run the statement again after the error or skip it
(it goes back to the stack pointer of the statement's start), and a loop
around it still finds its own entry.

The check is `nextchk` of gosublib (`$D702`), which the compiler embeds:
it compares A2 with `-8(a4)` and raises "Next without For" when they
differ. It runs before the loop's own values are loaded, and the loop loads
A2 anyway. Pop For does the same and keeps all registers (A2 is saved around
the check). Since the entry lies below the values, the check covers S too.

What it finds: a Next or Pop For without its loop (a jump into the body, a
subroutine without its own loop) and one whose loop has another S than the
newest entry. Two loops of the same S are not told apart: after a Goto out
of an inner loop without Pop For (an On..Goto, or a program without Defer and
SetErr) the outer Next takes the inner loop's entry.
With S = 0 the outer loop still counts right, since it needs nothing from the
stack; its entry stays there.

Behind `RunErrsOff` the entry is made and removed in the same way and
nothing is checked ([extensions.md](extensions.md)), so a For and its Next
can lie on different sides of the directives.

With overflow checking an end value or step that does not fit a Byte or
Word counter is converted when the program runs, which raises "OverFlow
Error" at the For.

## Leaving a loop

Pop For removes what the innermost open loop of the source has on the
stack. A further one in the same block removes the next outer loop: the
compiler marks the loop a Pop For removes (`forpopped`, `scope.popped`) and
takes the innermost one without a mark. A Pop For without a loop left is the
compile error "Next without For".

Pop Select marks the Selects it removes in the same way (`selpopped`, #1453).

The marks set in a block (If, While, Repeat, Select, SetErr) go at its end
and at Else, Case and Default; an unconditional Goto, Return, Statement
Return, Function Return or End takes back those of the block it stands in
(`forblockend`). So several blocks of one loop can each remove it:

```
For i=1 To n
  For w.w=1 To 9
    If a=1 Then Pop For:Goto one       ; removes w
    If a=2 Then Pop For:Pop For:Goto out   ; removes w and i
  Next
.one
Next
.out
```

This is no analysis of the program's flow: in a block that goes on behind
its Pop For, a later Pop For meant for the outer loop is counted for the
inner one again. With loops of the same size on the stack the result is right
all the same.

In a program without a Defer and without a SetErr that contains something a
Goto removes nothing, so jumping out of the body and back into it works. In a
program with one of them a Goto that leaves a loop without Pop For gets the
code of the Pop For from the compiler (`gotoleaves` in `stmts.c`), one for each
loop it leaves, in front of the `jmp`, except behind a Pop Gosub, where the
loop is the caller's. The loop has then ended: a jump back into it breaks it,
and so does what has taken its values from the stack before the Goto: inline
assembler, or a Pop For in a block that has ended since, whose mark is gone
(the warning `popforstay`). An On..Goto gets no Pop For.

A block, or a branch of it, that ends with a mark of its own still set gives
the warning `popforstay` at the line of the Pop For: no unconditional jump
stands behind it, so the program goes on in a loop that is gone. The body
of the loop itself is no block here: a Pop For there and then the Next give
no warning. Since only an unconditional jump in the same block counts, an If
behind the Pop For whose two branches both end in a jump does not prevent the
warning.

## Jumps into and out of loops

The compiler judges every Goto and On..Goto by the loops it leaves and
enters (`forgoto`, `forforward`, `forjudge` in `tokens2.c`):

| Leaves | Enters | Result |
|---|---|---|
| 0 | 0 | nothing |
| 1 or more | 0 | the warning `forleave` when a loop is left that no Pop For of the block has removed and that has something on the stack (with runtime error checking every loop, by its entry); in a program with a Defer or a SetErr that contains something also for a Goto that leaves a loop with nothing on the stack |
| 0 | 1 or more | the warning `forenter` |
| 1 or more | 1 or more | the error "Goto from one For loop into another" |

An On..Goto whose targets lie at different For depths is the error "On..Goto
to different For depths"; it gives a warning once, not for each target. No
jump in this sense are Gosub, On..Gosub, Restore, `?label` and the
assembler's branches. The statement For is outside its loop, so a jump to
its label enters nothing. The two errors come in every build; a source that
has one compiles in no way.

Neither the loops nor their nesting are kept. The Fors of the source are
numbered (`fornumber`); a place is the number of the last For in front of it
and its depth (`forplace`). A loop that is open now was open at an earlier
place exactly when its number is not above that of the place. So the later of
the two, the jump or its label, counts from the open loops how many ended and
how many began in between:

* **Back to a label:** a label defined in a loop keeps its place in a
  `labref` in `label.refs`, freed at the end of the pass (`errchx2`). A label
  without one is outside every loop.
* **Forward:** the place of the Goto is in the reference that waits for the
  label (`labref.jump`, 4 bytes, which `AllocMem` gives anyway; for a Goto
  the first pass takes 16 bytes more, `struct gotoref`, for `errscope.h`); it is
  judged where the label is defined. The references of an On..Goto lead to
  its `struct ongo`, which has the place and the depth of the first target
  resolved.

A jump back is reported at once. What is found further down, a forward jump
or a Pop For at the end of its block, waits in `firstlate`, sorted by line,
for the end of the pass (`forlate`, behind the check for undefined labels and
open blocks), and names its own line. The line is a value of `host_place`
(`b2host.h`): in the editor the line in the source, inside an include that of
the INCLUDE, where an error sets the cursor; blitz2-compiler keeps the
include's name and line for it. Warnings come in the first pass only, like
the type warnings. Loops nested more than 127 deep are not counted, so such
a jump can stay without a message.

## Tests

`for-values` (what a loop computes), `for-leave` (procedures, Pop For, Goto,
interrupts, registers), `for-pop` (several Pop For), `for-stack` (the bytes on
the stack without runtime error checking), `for-list` (the list of open
loops), `for-checks` and `for-entry` (the runtime errors), `for-overflow`,
`for-jumps` (labels in loops and the two errors), `warn-for` (no warning in the
editor) in `tests/blitz2/`; the warnings on the console: the cases `warn_for*` and
`incfor*` of `tests/blitz2/compiler-cli/`; `debugger_loops` and `debugger_linefor` (`tests/debugger/`); the cycles: `tests/perf/bench/bfor.bas`.
