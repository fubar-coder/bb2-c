# The prototype of the runtime: its programs, cycles and size

Task 1.2 of [defer-block-heads](../tasks.md). No part of the build.

```
python3 -I check.py DIR [programs [first seed]]
python3 -I perf.py build/amiga DIR       # build/amiga is built; DIR: for the results
```

| File | Content |
|---|---|
| `runtime.s` | the whole runtime in assembler, with the layout of the blocks in its header |
| `check.py` | runs programs of the [model](../model/model.md) on it |
| `perf.py` | the code the compiler would write, as inline assembler around it, and the measurement |

## It does what the model does

`check.py` writes the code that the model gives a program as 68000 code around `runtime.s`, in the way the compiler will. It runs under
volamos (`tests/README.md`) with the decisions of the model's run, and the traces are compared. Checked too: a program that ends leaves no
block in use; D0 survives the end of a program block and of a procedure; where no `Defer` runs, a `Return` and the end of a program
block keep all registers; `live` gives memlib the right answer at each statement.

| Programs | Result |
|---|---|
| by hand | 76 alike |
| no memory | 5 alike |
| random | 19471 alike |
| sparse | 19651 alike |
| jumps | 19951 alike |
| ons | 18918 alike |
| wild | 10594 alike |
| flat | 17192 alike |
| random, the CD | 19470 alike |
| jumps, the CD | 19951 alike |

"The CD": with an errtraplib that holds one handler, so the `Defer`s that an error leaves go without running. "No memory": a recursion in
which the ninth Defer block gets none.

Not run: `reccut` (the debugger) and the branch for the system stack.

## Cycles

Measured as in [scope-cleanup](../../archive/2027-01-01-scope-cleanup/prototype/prototype.md): on a cycle-exact A500, interrupts off, 2000
passes for each value, less the same pass without the code. Here each call of the runtime goes through a table in front of it, which a
library does not have; its 10 cycles are taken off. Every deferred statement is an empty routine, and its `RTS` (16) is in the values.

| Value | What | |
|---|---|---|
| `a_defer` | a `Defer` at a constant address | 34 |
| `a_search` | one that takes the first free place | 103 |
| `a_end_one`, `a_end_none` | the end of a program block with one `Defer`; not reached | 120; 26 |
| `a_end_two`, `a_end_five`, `a_end_two_none` | with two, five; two not reached | 470; 872; 273 |
| `a_seterr`, `a_seterr_end` | a `SetErr`; the end of its program block | 74; 24 |
| `proc_plain`, `proc_frame` | a procedure without anything; with one local variable | 36; 142 |
| `proc_defer`, `proc_defer_not_reached` | the second with one `Defer` | 433; 306 |
| `proc_own_level` | a `Defer` of a procedure in code that a `Gosub` can run, at the level of the procedure | 56 |
| `return_rts`, `return_test_nothing` | a `Return` without the test; with it and nothing there | 16; 42 |
| `return_one_defer`, `return_two_defers` | with the test, in a program without a `SetErr` | 518; 760 |
| `return_one_defer_seterr`, `return_one_handler` | in a program with one | 592; 341 |
| `return_handler_only` | with a handler, in a program without a `Defer` | 319 |
| `sub_defer_first`, `sub_defer_second` | in a subroutine: the first `Defer` of the call; a further one | 259; 122 |
| `sub_seterr`, `sub_end_one`, `sub_end_nothing` | a `SetErr`; the end of a program block with one `Defer`; a call without a block | 317; 317; 28 |
| `main_end_nothing` | the same at the level of the main program, nothing waits | 263 |
| `error_none`, `error_one`, `error_five` | an error to its handler, past no, one and five `Defer`s of a subroutine | 1298; 2225; 3682 |
| `error_proc` | past one of a procedure | 2078 |

A procedure without local variables has no frame today. With a `Defer` it gets one: 433 - 36 - 28 = 369, since `proc_defer` also has a local
variable, whose 28 cycles for clearing are taken off.

## Bytes

2316 of code and data. Today's runtime has 2328 (`libs/seterrlib/seterrlib.c`, its section `.text`, compiled with the options of the build);
256 of these are its eight records, which are not in the 2316. The header of the library comes on top in both.

In the code of a program, counted from the instructions in `perf.py` and in `docs/blitz2/call-frames.md`:

| | Today | New |
|---|---|---|
| a `Defer` with the `RTS` of its routine, without the statement | 22 to 24 | 14 |
| the same in code that a `Gosub` can run | 22 to 24 | 20 to 24 |
| the end of a program block: one `Defer`; several; only in program blocks inside it | 14; 14; 32 | 20; 16 to 18; 0 |
| a `SetErr`, without runtime error checking; the end of its program block | 20 to 22; 14 | 20 to 22; 4 to 14 |
| a procedure with a `Defer`: its start; its end without the places | 0; 14 | 14; 6 |
| a `Return`, without runtime error checking: without the test; with it | 6; 6 | 2; 14 |

Beside the runtime, in the variable area: 16 bytes for the chain and the flags, the block of the main program with 12 bytes and its
places, and a store of eight blocks with 12 bytes and the places each, if a `Gosub` can run a `Defer` or `SetErr`. A place for a
`Defer` has 4 bytes, one for a handler 12. With one `Defer` the store has 128 bytes, with a handler too 224.
