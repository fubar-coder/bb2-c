# The rule "the handler is the newest entry of its block" on a host model

The programs named here were throw-away ones and are not in the repository.

Task 1.2 of [scope-cleanup](../tasks.md). A one-off analysis kept as evidence, no part of the build.

```
python3 -I run.py scenarios
python3 -I run.py random 300000 96000001    # number of programs, first seed
python3 -I run.py broken 10000 81000001
python3 -I run.py rts 60000 80000001
```

A run takes about a minute and uses half of the processors. The seeds are fixed, so a run gives the same numbers
again. `result.txt` has all of them.

| File | Content |
|---|---|
| `program.py` | the program as a tree, the random generator, the decisions at run time, printer and shrinker |
| `chain.py` | the chain as designed: flat code with d and K as operands, a stack of cells, one stack of entries; nothing about an exit is kept beside it |
| `reference.py` | the decisions read literally: a set of `Defer`s and a handler for each block entered, no chain and no stack pointer |
| `scenarios.py` | 50 programs by hand with the trace the spec demands, and the cases left out |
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

The structure holds. Chain and reference agree: 300000 random programs, no difference, 9.5 million events; 50 scenarios by hand, none wrong.
299172 programs were compared to the end, the others up to a `Goto` behind which the spec promises nothing (below).

| Reached | Times |
|---|---|
| `Defer` executed; linked below the handler of its block | 2236605; 306039 |
| error in a `Defer` run by Return; the end of a procedure; `End` | 35325; 132455; 76170 |
| error that ends several deferred statements inside one another | 63264 |
| `Defer` dropped by an error in one of its block | 121304 |
| error in a `Defer` while one of an outer block waits and has to run | 138584 |

`result.txt` has the rest. A rule broken on purpose, each on 10000 programs and the scenarios:

| Broken | Programs | Scenarios |
|---|---|---|
| Defer above the handler | 2283 | 16 |
| an error drops nothing | 1423 | 13 |
| the whole exit is dropped | 1436 | 17 |
| the depth is not compared | 343 | 3 |
| the call is not compared | 284 | 0 |
| only the topmost running entry drops | 437 | 4 |
| dropped only when met | 13 | 1 |
| a running entry is run again | 3777 | 27 |
| the call is touched first | 1754 | 14 |
| ClrErr removes the Defers | 569 | 1 |
| ClrErr runs the Defers | 350 | 1 |
| SetErr removes the Defers | 486 | 2 |
| no search | 315 | 2 |
| reached again moves | 139 | 0 |

## An error in a deferred statement

A `Defer` stays in the chain while its statement runs, without its routine. An error in it drops the other `Defer`s of its block. They lie
directly below it with the same P and d, and the handler of the block has gone before. The model stops when a `Defer` below the handler that takes
the error would be dropped, when an exit other than an error or an `End` meets an entry without a routine, and when a `Defer` is reached again
while its own entry has none: none of this happened.

**An error needs two steps.** First the others of the block lose their routine, and nothing runs. Then the walk from the top runs
what is left. In one walk ("dropped only when met") an `End` or Ctrl-C in a `Defer` further up still runs the ones that have to be dropped:

```
Defer A : Defer P{} : End
Statement P{} : Defer Q{} : <error> : End Statement         ; A does not run
Statement Q{} : End : End Statement
```

An error without a handler needs the first step as well. Of `Defer`s inside one another each that has not ended drops those of its own block
("only the topmost running entry drops" is wrong).

**Nothing is noted about an exit.** An earlier version of this model had the place of the exit in the running entry, and an error
dropped all that the exit had still to run. It could not say what becomes of these `Defer`s when an `End` in a deferred statement fails; with the
rule of the block there is no such case.

**Stale entries.** With an assembler `RTS` out of a procedure, also of a deferred one, entries can lie above the one without a routine
when its statement has ended. They have P < A7 there and are taken off without running, as at the start of each
operation (`run.py rts`, no difference).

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
