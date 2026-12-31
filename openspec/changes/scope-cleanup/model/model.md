# The rule "the handler is the newest entry of its block" on a host model

Task 1.2 of [scope-cleanup](../tasks.md). A one-off analysis kept as evidence, no part of the build.

```
python3 -I run.py scenarios
python3 -I run.py random 200000 70000001    # number of programs, first seed
python3 -I run.py broken 10000 81000001
python3 -I run.py rts 100000 80000001
```

A run takes about a minute and uses half of the processors. The seeds are fixed, so a run gives the same numbers
again. `result.txt` has all of them; for `random` it is the sum of ten runs with the first seeds 70000001, 71000001 up to
79000001.

| File | Content |
|---|---|
| `program.py` | the program as a tree, the random generator, the decisions at run time, printer and shrinker |
| `chain.py` | the chain as designed: flat code with d and K as operands, a stack of cells, one stack of entries; nothing about an exit is kept beside it |
| `reference.py` | the decisions read literally: a set of `Defer`s and a handler for each block entered, no chain and no stack pointer |
| `scenarios.py` | 48 programs by hand with the trace the spec demands, and the cases left out |
| `run.py` | the comparison, the rules broken on purpose |
| `result.txt` | the output of the runs below |

## What is compared

The whole trace: each deferred statement with the number of its `Defer`, each handler with the message
it got, each ordinary statement, `Goto`, call and return, and how the program ends. An error is possible at each
statement, condition, `For`, `Next`, `Case`, call, Gosub, `SetErr` and `Defer` without memory, and in each deferred
statement, up to six in a program; Ctrl-C at each ordinary statement. A deferred statement is a command or a
`Statement` with blocks, `Defer`s, Gosubs and an `End` of its own. About 40 percent of the programs
have the stack layout of runtime error checking.

The stack of the chain is written to: a return address that was given up is gone after the next
deferred statement, and the frame of each `Defer` is checked when its statement runs. The model also checks
that the entries stay in the order of (P, d).

## Result

The structure holds, the points for the design are below. Chain and reference agree: 2000000 random programs in ten runs with seeds of their own, no difference, 62.1 million
events; 48 scenarios by hand, none wrong. 1994506 programs were compared to the end, 5494 up to a `Goto` behind which the spec
promises nothing (below). The seeds are not those the model was developed on.

| Reached | Times |
|---|---|
| `Defer` executed; reached again while it waits; in the body of a handler | 14557705; 1535214; 720338 |
| `Defer` linked below the handler of its block | 2062287 |
| `SetErr`; `ClrErr`; empty `SetErr`; `End SetErr` | 4827553; 782656; 247112; 306834 |
| Gosub; Return; `Pop Gosub`; procedure called; `Goto` | 2228515; 818665; 111234; 1269334; 14428077 |
| `Pop` of a `For`; `While`; `Repeat`; `If`; `Select` | 201841; 18793; 96288; 201929; 321095 |
| handler started; Ctrl-C | 1022805; 262865 |
| error at a statement; in a deferred command | 568845; 675170 |
| error at `If`; `Select`; `Case`; `For`; `Next`; `While`; `Until` | 85652; 31112; 8939; 37239; 12676; 32581; 9860 |
| error at Gosub; call; `Defer` and `SetErr` without memory | 98429; 51366; 301093; 169583 |
| an error, of these, in the body of a handler; in a deferred statement | 66807; 1066265 |
| error in a deferred statement run by a block end or a pass | 397099 |
| ... by Return; `Pop Gosub`; the end of a procedure | 232172; 20706; 878586 |
| ... by `Goto`; `Pop`; `End`, the end of the source or Ctrl-C | 85264; 95115; 499793 |
| ... by an error that a handler takes; by one without a handler | 185210; 204860 |
| the handler that takes it lies in the range of the exit: `End`; Return; `Pop Gosub`; `Pop`; `Goto` | 70621; 10979; 3887; 3327; 4227 |
| handler left in the chain by a drop; `Defer` dropped from below the handler | 44448; 60972 |

The places where the structure of the running entry could fail. 40 percent of the programs are built to reach them:
handlers and `Defer`s in one another, left all at once, and `Statement`s in a `Defer` that execute `End` or a `Defer` with one.

| Rare places | Times |
|---|---|
| `End`; Ctrl-C in a deferred statement | 676640; 209315 |
| ... while an error unwinds to a handler | 181668 |
| running entry taken off by an `End` | 433158 |
| an `End` removes the handler that an unwinding around it went to | 14148 |
| error with two and more running entries | 403127 |
| error with a waiting `Defer` above a running entry, which has to run | 339371 |
| error with a running entry that has no rest: nothing of its place is left in the chain | 1762861 |
| collision: a `Return`, `Pop Gosub`, `Goto` or `Pop` around the handler runs a `Statement`, an `End` in it fails, the handler takes the error | 5628 |
| ... the `End` had already come past the running entry | 4102 |
| `Defer`s of the other exit in the block of the handler and further out: dropped; kept | 6805; 2556 |
| entry taken off while a running one stays in the chain; the entry that has to stay was among them | 2869840; 0 |
| record used again | 6226784 |
| dropped `Defer` that leaves with its block; reached again before that | 838806; 2026 |
| a removal other than an error or `End` meets a running entry; an entry lies above the one that has run | 0; 0 |

`result.txt` has the rest, also the errors of each kind in a deferred statement and in the body of a handler.

A rule broken on purpose, each on 10000 programs and the scenarios; `result.txt` has a small program for each:

| Broken | Programs | Scenarios |
|---|---|---|
| a `Defer` is linked above the handler | 2261 | 12 |
| the place is not used: an error drops nothing | 1591 | 15 |
| Return and `Pop Gosub` touch the call before they unwind | 1756 | 14 |
| `ClrErr` removes the `Defer`s of its block | 552 | 1 |
| `ClrErr` runs them, as the operation of today would | 346 | 1 |
| a second `SetErr` removes the `Defer`s of its block | 485 | 1 |
| a running entry is run again | 3777 | 25 |
| no search for "reached again" | 309 | 1 |
| an entry reached again moves to the top | 136 | 0 |
| the drop takes the handlers further out | 4 | 1 |
| the drop of every exit ends at the handler that takes the error | 97 | 4 |
| the drop of an `End` goes on below the handler | 163 | 8 |
| only the topmost running entry drops its rest | 346 | 3 |
| everything between the topmost running entry and the lowest place is dropped | 151 | 1 |
| everything from the top of the chain on is dropped | 762 | 2 |
| one walk: the rest is dropped only when the walk comes to the running entry (1 below) | 17 | 1 |
| a `Defer` that was dropped is found by "reached again" | 3 | 1 |
| an `End` leaves the running entries in the chain | 16 | 2 |
| the end of the chain as the place counts as "all" | 9 | 4 |

## The running entry

A `Defer` stays in the chain while its statement runs, as a running entry with the place of its exit. That settles three
points of the first version of this model, which kept each exit beside the chain:

- **What an error drops:** what the failing statement has opened itself lies above its running entry and runs; what the
  exit had still to run lies below it. No second value is needed.
- **Below the handler:** the drop follows the place, keeps the handlers and goes on below the one that takes the error; with the place
  "all" it ends there.
- **Exits inside one another:** each has its running entry, nothing is kept and put back. An `End` takes the running entries off that it
  comes to; their statements never come back.

**The place is the address of the entry that stays,** 0 for "all". In the model it is the record itself. A record that became
free is the first one taken again, so an address that is no longer right would soon name another entry. The entry that stays never left the chain before
the running one above it: the model stops when that happens, when the walk from a running entry does not meet its place,
and when the record there has been used for another entry since. Everything is taken from the top, and what lies below a running entry is
reached only by an error or an `End`, which take the running one off first. The rule "an `End` leaves the running entries in the chain" breaks this.

**A `Defer` that was dropped** stays with an empty routine and leaves with its block, so nothing is taken from the middle. "Reached
again" must not find it: a `Goto` back to the `Defer` out of the handler adds a new entry beside it, which runs.

A normal end of a block or call never comes to a running entry: what the statement opens has a smaller P than the limit
of any exit outside it. When the statement has ended, its entry is the top of the chain again.

## What the design has to say

1. **An error needs two steps.** First every running entry drops its rest, from the top of the chain down to the place of the
   lowest one, and nothing runs. Then the walk from the top runs the `Defer`s and takes the running entries off. In one walk the rest of
   an exit is still there while the `Defer`s above its running entry run, and an `End` or Ctrl-C in one of them runs
   it, against "SHALL be dropped without running":

   ```
   Defer A : Defer P{} : End
   Statement P{} : Defer Q{} : <error> : End Statement         ; A does not run
   Statement Q{} : End : End Statement
   ```

   The prototype has the two steps for an error that a handler takes (`leave`). An error without a handler needs the first
   one as well, before the open `Defer`s run: `Defer A : Defer Fail : End` must not run A.
2. **The place of the unwinding to a handler is that handler,** also an address. A key (P, d) as for a block would be wrong here: a call further in
   starts again with depth 0, so its `Defer`s would seem to stay.
3. **The end of the chain is a place of its own,** the address of the last record, not 0: a `Return` that leaves nothing in the chain
   drops the `Defer`s of the block of the handler, an `End` keeps them.

**Stale entries.** With an assembler `RTS` out of a procedure, also of a deferred one, entries can lie above the running one
when its statement has ended. They have P < A7 there and are taken off without running, as at the start of each
operation. `run.py rts`: 100000 programs, 7211 such ends, 3315 stale entries, no difference; 125 programs
were compared up to the place where a stale entry ran later or was taken for one reached again, which the spec allows.

## Where the spec leaves something open

**An `End` in a deferred statement fails and a handler takes the error.** Whether the rest of the exit that runs this statement is dropped or
waits, as far as it lies in the block of the handler and further out, is left open. The chain drops it while the running entry of that exit is still there:

```
sub: SetErr : Return : End SetErr
     Defer A : If 1 : Defer P{} : Return : EndIf
Statement P{} : Defer Fail : End : End Statement            ; A does not run
```

and keeps it when the `End` has already taken that entry off and has gone on to the rest itself:

```
sub: SetErr : Return : End SetErr
     Defer A : If 1 : Defer Fail : Defer P{} : Return : EndIf
Statement P{} : End : End Statement                         ; A runs, at the Return of the handler
```

Here the reference had to change: it takes over what the chain did, for the rest of one exit as a whole and only for these `Defer`s. What was
kept waits as before and has to run exactly once, what was dropped must not run. The first version demanded the drop in both.
In the spec, "SHALL keep waiting" in "A Defer that fails at the end of the program" has no exception for this yet.

## Left out of the comparison

- **The `Defer`s of a `For` left by `Goto` without `Pop For`,** and those of the blocks between it and the
  label: the spec lets the runtime choose when they run. The reference accepts the choice of the chain at
  a `Defer`, `SetErr`, `ClrErr`, `End SetErr` or end of a block or loop in the same call, and demands that they have
  run, each once, when the call or the program ends or an error leaves them. If an exit that could
  have run one fails, both running and dropping it is accepted.
- **Such a loop with values on the stack** (bounds that are no constants; with runtime error checking every `For`).
  The program is compared up to that `Goto`. Behind it A7 is lower than the compiler assumes, and
  every entry of the call from before the loop looks like one of an outer call. The spec allows the first and the third of these
  ("Blocks around a For left without Pop For"); the second it does not name (`scenarios.py`, `LIMITS`):
  - the `Defer`s of the block around the loop do not run at its end, but at the end of the call:
    `If 1 : Defer A : For i=1 To n : Goto out : Next : out: : EndIf`;
  - a `Defer` behind the loop, in the block of a handler, runs before that handler;
  - a `Defer` in front of the loop, reached again by the `Goto`, gets a further entry each time and runs as often;
  - a `Return` behind it finds the value instead of the return address, with checking "Return without
    Gosub" (read in `recret`).
- **Such a loop with a handler** in it or in a block around it: compared up to the `Goto`. `compiler/error-handlers` says
  "still open" and not when the handler ends.
- **A `Goto` out of a `Select` in front of its first `Case` without `Pop Select`:** it leaves the value on the stack, with the
  same effect on the block around it. The spec does not name it; `seterr-scope` does, under "Limits".
- **`Pop Gosub` and a `Goto` out of the block of the Gosub:** the blocks of the caller count as not left, as for a
  handler today ("Limits" there), against "Leaving a block runs its Defers". The random programs go only to a label in the block of the
  Gosub. Two `Pop Gosub` in a row are not modelled.
- **Not modelled:** `On..Goto`, assembler jumps (the spec promises nothing), SetInt, the debugger (it unwinds nothing at an
  error), the CD's libraries, results in registers and strings, a jump into a block or a handler, a
  subroutine whose text stands in a block, a `SetErr` between a `Pop` and its `Goto`. The end of the source counts as `End`, with
  checking too. `ErrFail` is the same as `End SetErr`. After a `ClrErr` in a handler its `End SetErr`
  raises the last error taken, in both.
- A run is cut off after 160 events; both are compared up to there.
