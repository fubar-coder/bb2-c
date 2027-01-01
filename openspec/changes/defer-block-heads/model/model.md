# The Defer block on a host model

Task 1.1 of [defer-block-heads](../tasks.md). A one-off analysis kept as evidence, no part of the build.

```
python3 -I run.py scenarios
python3 -I run.py random 150000 10000001    # number of programs, first seed
python3 -I run.py sparse 100000 90000001
python3 -I run.py jumps 120000 20000001
python3 -I run.py ons 80000 30000001
python3 -I run.py wild 80000 40000001
python3 -I run.py flat 200000 50000001
python3 -I run.py broken 4000 81000001
```

Each run takes at most about a minute and half of the processors. The seeds are fixed. `result.txt` has the output of these runs.

| File | Content |
|---|---|
| `places.py` | the structure of design.md: two passes of a compiler that give out the places, and a runtime with the blocks in the frames, in the main program and in the store. The frames lie in a stack that is written to, so a wrong link reads what lies there then |
| `chain.py` | the runtime of today: the list of records |
| `reference.py` | the rules of the spec read literally, without places and without a stack |
| `program.py` | the programs as trees, their random generator, printer and shrinker. `Sparse` makes subroutines that mostly have no `Defer` outside their blocks, `Jumps` blocks with many labels and `Goto`s, `Ons` the same with `On..Goto` |
| `wild.py` | two kinds of programs that `reference.py` cannot follow. `wild`: `Goto`s across subroutines and into blocks, `Pop Gosub` with any target, subroutines in the text of a loop. `flat`: short texts without a `Defer` in a block, full of `Pop Gosub`s and of `Goto`s between subroutines |
| `scenarios.py` | 77 programs by hand with the trace the spec demands |
| `run.py` | the comparisons and the rules broken on purpose |

`chain.py`, `reference.py` and `program.py` come from the model of
[scope-cleanup](../../archive/2027-01-01-scope-cleanup/model/model.md), which says what is compared and how. They have the rule of
`defer-error-continues`: an error in a `Defer` drops no other one.

## Result

The whole trace is compared: every statement, every `Defer` with its number, every handler with its message.

| Programs | Compared with | Result |
|---|---|---|
| 77 by hand | the trace the spec demands | all alike |
| 150000 random ones | the reference | no difference |
| 100000 with sparse `Defer`s | the reference | no difference |
| 120000 with many jumps | the reference | no difference |
| 80000 with `On..Goto` | the reference | no difference |
| 47366 wild ones that are programs | the runtime of today | 24 differ |
| 200000 flat ones | the runtime of today | no difference |

The model also stops when two `Defer`s that wait get the same place, when no place is free, when something waits at a `Return` that has no
test, when a handler starts while a frame is still linked, and when a routine would get the A4 of another call. None of this happened.

**The wild programs that differ** do so behind a `Pop Gosub` whose `Goto` leaves a program block of the caller in which something waits. The
spec says that it waits, and not for how long. `run.py` counts a difference anywhere else as an error. A program is compared up to the place
where its own stack is wrong: a `Return` without a `Gosub`, or the end of a loop that belongs to the caller.

Of the `Return`s in the random and sparse programs at which nothing waited, 81 of 100 had no test.

**Each rule is needed.** Broken on purpose, each on 4000 programs of each kind (20000 flat ones) and the scenarios:

| Rule | random | sparse | jumps | ons | wild | flat | by hand |
|---|---|---|---|---|---|---|---|
| the first free place is not looked for where a `Goto` leads back | 0 | 0 | 8 | 8 | 11 | 30 | 1 |
| nor beside a handler | 46 | 23 | 44 | 27 | 12 | 0 | 1 |
| nor in a program block that can be left without its end | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| nor in a text with a `Pop Gosub` | 0 | 0 | 0 | 0 | 0 | 11 | 2 |
| a `Goto` connects no subroutines | 18 | 8 | 16 | 31 | 19 | 196 | 2 |
| subroutines share places in a text with a `Pop Gosub` | 0 | 0 | 0 | 0 | 0 | 16 | 3 |
| a program block left without its end shares its places | 0 | 1 | 1 | 13 | 0 | 0 | 4 |
| one left by a `Pop Gosub` and a `Goto` does | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| an `On..Goto` leaves no program block open | 0 | 0 | 0 | 10 | 0 | 0 | 2 |
| the end of a program block forgets those left open in it | 0 | 0 | 0 | 0 | 0 | 0 | 2 |
| a `Return` asks only for the program blocks around it | 476 | 162 | 360 | 290 | 86 | 1189 | 16 |
| it does not ask for program blocks left open | 0 | 0 | 0 | 0 | 0 | 0 | 2 |
| it does not ask behind a jump back | 0 | 0 | 0 | 0 | 1 | 9 | 1 |
| it does not ask behind a `Pop Gosub` | 0 | 0 | 0 | 0 | 0 | 6 | 2 |
| it does not count the values of a `For` around it | 0 | 0 | 0 | 0 | 79 | 0 | 1 |
| an empty block left behind hides the others | 0 | 1 | 0 | 0 | 0 | 0 | 1 |
| a handler ends before what lies further in | 499 | 400 | 239 | 212 | 126 | 0 | 22 |

Four rules are shown only by the programs made for them by hand.

## Rules that came from the programs

The random programs and the reviews of the structure brought these in:

- a `Defer` in a handler stands further up than those of its block that are executed before it;
- a `Goto` back executes two `Defer`s in the other order; so does a program block left open that is entered again, and a `Pop Gosub` whose
  subroutine stands in front of its caller;
- a program block left by `Pop Gosub` and `Goto` still waits, and the one beside it must not take its places;
- a `Return` without the test leaves the empty block of its call in the store, so each search for a block first drops those of
  calls that have ended, and a block must not keep the A4 of its call;
- the end of a program block that runs the places of one left open inside it must remove that one's handler first;
- a `Return` in the text of a `For` counts the values of the loop: the loop belongs to the caller;
- code behind a `Return` can be reached by a `Goto` into a block there, so a subroutine begins only directly behind a jump;
- the text behind a handler goes on in the subroutine in front of it, so none begins in the code of a handler.

## Not modelled

Inline assembler, code on the system stack, the debugger, results in registers and strings.
