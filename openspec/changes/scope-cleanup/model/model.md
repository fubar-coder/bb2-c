# The rule "the handler is the newest entry of its block" on a host model

Task 1.2 of [scope-cleanup](../tasks.md). A one-off analysis kept as evidence, no part of the build.

```
python3 -I run.py scenarios
python3 -I run.py random 300000 30000001    # number of programs, first seed
python3 -I run.py broken 30000 30000001
```

A run takes up to a minute and uses half of the processors. The seeds are fixed, so a run gives the same numbers
again. `result.txt` is the sum of `random` with the first seeds 30000001, 31000001 up to 36000001.

| File | Content |
|---|---|
| `program.py` | the program as a tree, the random generator, the decisions at run time, printer and shrinker |
| `chain.py` | the chain as designed: flat code with d and K as operands, a stack of cells, one stack of entries |
| `reference.py` | the decisions read literally: a set of `Defer`s and a handler for each block entered, no chain and no stack pointer |
| `scenarios.py` | 43 programs by hand with the trace the spec demands, and the cases left out |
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

Chain and reference agree: 2100000 random programs in seven runs with seeds of their own, no difference, 47.8 million
events; 43 scenarios by hand, none wrong. 2094195 programs were compared to the end, 5805 up to a `Goto` behind which the spec
promises nothing (below). The seeds are not those the model was developed on.

| Reached | Times |
|---|---|
| `Defer` executed; reached again while it waits; in the body of a handler | 8602196; 1595356; 522414 |
| `Defer` linked below the handler of its block | 1130361 |
| `SetErr`; `ClrErr`; empty `SetErr`; `End SetErr` | 4505223; 787746; 265010; 153130 |
| Gosub; Return; `Pop Gosub`; procedure called; `Goto` | 1572838; 896041; 104143; 805704; 15797323 |
| `Pop` of a `For`; `While`; `Repeat`; `If`; `Select` | 189298; 17372; 99746; 108666; 324040 |
| handler started; Ctrl-C | 657852; 17163 |
| error at a statement; in a deferred command | 271303; 583589 |
| error at `If`; `Select`; `Case`; `For`; `Next`; `While`; `Until` | 56632; 27981; 8625; 32287; 12596; 28968; 9946 |
| error at Gosub; call; `Defer` and `SetErr` without memory | 73960; 36209; 201448; 146062 |
| an error, of these, in the body of a handler; in a deferred statement | 40534; 705632 |
| error in a deferred statement run by a block end or a pass | 269543 |
| ... by Return; `Pop Gosub`; the end of a procedure | 125335; 7635; 301552 |
| ... by `Goto`; `Pop`; `End`, the end of the source or Ctrl-C | 34701; 41747; 247627 |
| ... by an error that a handler takes; by one without a handler | 35406; 78562 |
| the handler that takes it lies in the range of the exit: `End`; Return; `Pop Gosub`; `Pop`; `Goto` | 5307; 1162; 843; 888; 670 |
| `Defer`s kept because an `End` ended in a handler | 4087 |
| error with an exit inside another one; the inner one an `End`, and a handler takes it | 161116; 1553 |
| ... and the outer exit reaches below that handler | 17 |

`result.txt` has the rest, also the errors of each kind in a deferred statement and in the body of a handler.

A rule broken on purpose, each on 30000 programs and the scenarios; `result.txt` has the smallest program found for each:

| Broken | Programs | Scenarios |
|---|---|---|
| a `Defer` is linked above the handler | 3768 | 6 |
| an error does not drop the rest of the exit | 2433 | 12 |
| Return and `Pop Gosub` touch the call before they unwind | 15 | 7 |
| `ClrErr` removes the `Defer`s of its block | 1364 | 1 |
| `ClrErr` runs them, as the operation of today would | 751 | 1 |
| a second `SetErr` removes the `Defer`s of its block | 1022 | 0 |
| the head moves behind the run of the entry | 8368 | 21 |
| no search for "reached again" | 651 | 0 |
| an entry reached again moves to the top | 173 | 0 |
| the drop also takes the handlers further out | 0 | 1 |
| the drop of every exit ends at the handler that takes the error (2 below) | 5 | 3 |
| the drop of an `End` goes on below the handler | 34 | 6 |
| only the innermost exit is dropped (3 below) | 465 | 3 |
| everything from the inner exit to the place of the outermost one is dropped (1 below) | 377 | 1 |
| everything from the top down to the place is dropped (1 below) | 882 | 2 |
| the rest is dropped only when the unwinding meets it (5 below) | 3 | 1 |

## What the design has to say more precisely

None of these is against the rule. In each the chain agrees with the spec only in the form given
here; the literal text of the design gives something else.

1. **What an error drops** ("The structure"). "The entries down to that place are taken off" also takes
   those the failing statement has added itself, which the spec wants run ("An error runs the Defers
   it leaves"). The runtime needs two values for each exit: the place, and where the chain ended when the
   deferred statement started.

   ```
   Defer P{} : End
   Statement P{} : Defer command : <error> : End Statement     ; command has to run
   ```

   With exits inside one another the same holds between them: what the inner Statement has open besides is no
   exit's rest and runs. "Down to the place of the outermost running exit" is modelled as the rest of each
   running exit, not as everything in between:

   ```
   If 1 : Defer P{} : EndIf
   Statement P{} : Defer command : If 1 : Defer Fail : EndIf : End Statement     ; command has to run
   ```

2. **The drop goes on below the handler and keeps it,** except at `End`. At a `Return`, `Pop Gosub`, `Goto` or `Pop` the
   handler that takes the error can lie between the `Defer` that failed and the place. The `Defer`s below it are
   dropped too (spec, "The other Defers of the exit"), it and the handlers further out stay. So entries are taken from
   the middle here, against "every exit takes entries from the top only".

   ```
   sub: SetErr : Return : End SetErr
        Defer A : If 1 : Defer Fail : Return : EndIf           ; A does not run
   ```

   At `End`, at the end of the source and after Ctrl-C the drop ends at the handler: its own block and those further out keep
   their `Defer`s. This was decided while the model was written and replaces "or the whole chain at `End`".

3. **Exits nest.** A deferred `Statement` has exits of its own. An error there ends all exits in progress, and
   each drops its rest. One place for the whole runtime is not enough: it has to be kept and put back
   around each deferred statement, and an error has to go through all of them.

   ```
   Defer A : Defer P{} : End
   Statement P{} : Defer Fail : End Statement                  ; A does not run
   ```

   **The place has to be a key (P, d), not an entry.** An `End` inside can have run or removed what the exits around it
   had still to run, and the handler an outer unwinding goes to. The first version of the model kept the entry and then dropped
   `Defer`s further out (1 of 300000 programs).

## Where the spec leaves something open

4. **The block of the handler.** "The Defers of the block of the handler itself SHALL keep waiting" and "The
   Defers that the same exit had still to run SHALL be dropped" contradict each other when a `Return`, `Pop Gosub`, `Goto` or
   `Pop` goes further out than the handler. The model drops them, after the scenario "The other Defers of the exit".
   At `End` they stay, as decided. Both meet when the `End` stands in a deferred `Statement` that a `Return` runs:

   ```
   sub: SetErr : Return : End SetErr
        Defer A : If 1 : Defer P{} : Return : EndIf
   Statement P{} : Defer Fail : End : End Statement            ; A: does not run
   ```

   The place of the `End` is the handler, that of the outermost exit, the `Return`, lies below it. The model follows the
   outermost one and drops A; that the program goes on in the handler would speak for keeping it.
5. **When the rest is dropped.** The model drops it at the error, before the `Defer`s run that the error leaves.
   Dropped only when the unwinding meets it, it differs in one case: one of these `Defer`s, or
   something it calls, executes `End` or gets Ctrl-C, and `End` runs the rest.
6. **A block around a `For` left without `Pop For`.** In `While` .. `For` .. `Goto` out of both, the compiler counts the
   `While` as not left either (`errscope_goto`), so its `Defer`s wait. The spec names the exception only for
   the `Defer`s of the `For`, and a `Goto` out of a block "SHALL run the Defers of the blocks it leaves".

## Left out of the comparison

- **The `Defer`s of a `For` left by `Goto` without `Pop For`,** and those of the blocks between it and the
  label (6): the spec lets the runtime choose when they run. The reference accepts the choice of the chain at
  a `Defer`, `SetErr`, `ClrErr`, `End SetErr` or end of a block or loop in the same call, and demands that they have
  run, each once, when the call or the program ends or an error leaves them. If an exit that could
  have run one fails, both running and dropping it is accepted.
- **Such a loop with values on the stack** (bounds that are no constants; with runtime error checking every `For`).
  The program is compared up to that `Goto`. Behind it A7 is lower than the compiler assumes, and
  every entry of the call from before the loop looks like one of an outer call. The spec's exception covers only
  the `Defer`s of the loop; what happens is more (`scenarios.py`, `LIMITS`):
  - the `Defer`s of the block around the loop do not run at its end, but at the end of the call:
    `If 1 : Defer A : For i=1 To n : Goto out : Next : out: : EndIf`;
  - a `Defer` behind the loop, in the block of a handler, runs before that handler;
  - a `Defer` in front of the loop, reached again by the `Goto`, gets a further entry each time and runs as often;
  - the `Return` of the spec's own scenario "A For left without Pop For" finds the value instead of the return address, with
    checking "Return without Gosub" (read in `recret`). The scenario holds only for a loop with
    constant bounds and without checking.
- **Such a loop with a handler** in it or in a block around it: compared up to the `Goto`. `compiler/error-handlers` says
  "still open" and not when the handler ends.
- **A `Goto` out of a `Select` in front of its first `Case` without `Pop Select`:** it leaves the value on the stack, with the
  same effect on the block around it. The spec does not name it; `seterr-scope` does, under "Limits".
- **`Pop Gosub` and a `Goto` out of the block of the Gosub:** the blocks of the caller count as not left, as for a
  handler today ("Limits" there), against "Leaving a block runs its Defers". The random programs go only to a label in the block of the
  Gosub. Two `Pop Gosub` in a row are not modelled.
- **Not modelled:** `On..Goto`, assembler jumps and `RTS` (the spec promises nothing), SetInt, the debugger (it unwinds nothing at an
  error), the CD's libraries, results in registers and strings, a jump into a block or a handler, a
  subroutine whose text stands in a block, a `SetErr` between a `Pop` and its `Goto`. The end of the source counts as `End`, with
  checking too. `ErrFail` is the same as `End SetErr`. After a `ClrErr` in a handler its `End SetErr`
  raises the last error taken, in both.
- A run is cut off after 160 events; both are compared up to there.
