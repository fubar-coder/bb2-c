# The prototype of `Defer`: results (tasks 1.3 and 1.4)

A prototype of the runtime, not part of the build: a copy of seterrlib with `Defer`s beside the handlers in
its records (**R**). The compiler is not changed; the calls stand in inline
assembler, as the compiler would emit them. Every number is **measured** unless it is marked
*estimated*.

## Files and how to run

| File | What |
|---|---|
| `seterrlib.c` | the runtime |
| `macros.bas` | the statements as macros |
| `cases.bas.in`, `run.cmake` | the 24 cases, on a500 (68000, Kickstart 1.3), a600 (68000, 3.1) and a1200 (68020, 3.1) |
| `perf*.bas.in`, `perf.cmake` | the cycles, on the cycle-exact A500 |
| `build.cmake` | copies the sources to `WORK`, puts the prototype in and builds the compiler with it: R, and the broken controls M1, M2 and M3 |

After `cmake --preset amiga && cmake --build --preset amiga`, with `W` a directory for the results:

```
P=openspec/changes/archive/2027-01-01-scope-cleanup/prototype
cmake -DBUILD=build/amiga -DWORK=W -P $P/build.cmake
cmake -DBUILD=build/amiga -DWORK=W -P $P/run.cmake
cmake -DBUILD=build/amiga -DWORK=W -P $P/perf.cmake
```

Method of the cycles: Blitz mode with interrupts off, 2000 passes for each value, CIA-B timer A at
a varied phase, less the same pass without the statement. The same runtime measured in the
unchecked and the checked program differs by less than 2 cycles. "Today" is the compiler of the repository, measured with the same program.

## The answer to the criterion

| cycles, unchecked | add | end of the block | together |
|---|---|---|---|
| `SetErr`, today | 319 | 421 | 740 |
| `SetErr`, R | 323 | 381 | 704 |
| `Defer`, R, empty statement | 319 | 446 | 764 |

A `Defer` costs what a `SetErr` costs, 3 % more than today's and 9 % more than one with this runtime.

## Cycles

Unchecked. With runtime error checking the runtime itself costs the same; a statement of the source
has the debugger's trap in addition (433), and the exceptions are named.

| Row | What | Today | R |
|---|---|---|---|
| | `SetErr`, new | 319 | 323 |
| | `SetErr`, new, a handler of the call around it | 413 | 381 |
| | `SetErr`, replacing one | 450 | 369 |
| | end of a block with one handler | 421 | 381 |
| 9 | end of a block, nothing to remove | 60 | 60 |
| 1 | `Defer`, new | - | 319 |
| 1 | `Defer`, new, a handler of the call around it | - | 392 |
| 1 | end of the block, one `Defer`, empty (`recblk`) | - | 446 |
| 1 | the same with the general routine (`recclr`) | - | 706 |
| 1 | end of the block, `Defer CloseFile 0` | - | 770 (`CloseFile 0` alone 326) |
| | end of the block, 2 and 5 `Defer`s | - | 1001, 2073 |
| 2 | `Defer` reached again: one entry in the block; the oldest of three | - | 293; 466 |
| 3 | `For`, a pass with a `Defer` | - | 764 |
| 4 | `For`, a pass with a `SetErr` | 740 | 704 |
| 4 | `For`, a pass with a `SetErr` and a `Defer` | - | 1800 |
| 4 | `Defer` below the handler of its block | - | 550 |
| 4 | end of a block with a handler and a `Defer` (`recclr`) | - | 929 |
| 5 | Return, no entry of the call | 54 | 54 |
| 5 | Return, one handler | 289 | 309 |
| 5 | Return, 1, 2, 5 `Defer`s | - | 663, 1001, 2014 |
| 6 | end of a procedure, the test, no entry | - | 32 |
| 6 | procedure with one `Defer`, more than without | - | 986 |
| 6 | string Function with one `Defer`, more than with the test only | - | 1015 |
| 7 | error to its handler, past no `Defer` | 1182 | 1103 |
| 7 | error past 1 and 5 `Defer`s | - | 1800, 3528 |
| | save and restore 15 registers; 12 registers | 261; 213 | |

With checking: a `For` pass with a `SetErr` 1306 today, 1270 with R; with a `Defer` 765, without
the trap a real `Defer` would have; with both 2367. A Return with one handler 885 today, 969 with
R (that way is not tuned in the prototype); with 1, 2, 5 `Defer`s 1324, 1662, 2674. An error 1235
today, 1157 with R, past 1 and 5 `Defer`s 1856, 3583.

**The control.** 319, 421, 449, 60, 54, 289 and 1180 of `seterr-scope` come out again. The pass of a loop
with a `SetErr` is 740, in a `For` and in a `While`, which is 319 and 421; the 760 of
`seterr-pass-scope` have the jump over the handler in addition.

**The values asked for in design.md:**

- *the registers:* only D0 is saved around the `Defer`s of an unwinding, at the end of a procedure also A3.
  All 15 would cost 261 cycles;
- *the search whether it is reached again:* 86 cycles for each entry it passes. A `Defer` that is
  reached for the first time in its block, without another entry there, does not search;
- *a Return with a `Defer`:* 663; each further one 338. A Return pays the test (54) in every program
  with a `SetErr` or `Defer` that a call can reach, as today. At the end of a procedure only a
  procedure with a `Defer` in its own body pays, 32 cycles;
- *keeping the place of the exit* while a `Defer` runs is part of the values above: two writes into the entry, and
  its address on the stack. Nothing is put back afterwards;
- *an error* past 0, 1, 5 `Defer`s: 1103, 1800, 3528; each further one 432. It walks the entries twice, once to
  find those that run and once to run them;
- a further `Defer` at the end of a block costs 357.

## Bytes

| | today | R |
|---|---|---|
| `seterrlib.obj` | 1780 | 2960 |
| program without both, unchecked/checked | 304/3400 | 304/3400 |
| one `SetErr` | 2252/5368 | 3332/6448 |
| one `Defer`, no `SetErr` | - | 3316/6408 |
| two `Defer`s | - | 3364/6468 |
| a `SetErr` and a `Defer` | - | 3380/6504 |

A program with a `Defer` and no `SetErr` so grows by 3,012 bytes, one with a `SetErr` and
no `Defer` by 1,080. In the code a `Defer` is 22 to 24
bytes and its statement, the end of the block 14, the end of a procedure 14.

## The entry

It fits the record of 32 bytes.

| at | handler | `Defer` |
|---|---|---|
| 0 | P, A7 at the statement | the same |
| 4, word | kind, 0 | kind, 1; 2 while its statement runs |
| 6, word | d | the same |
| 8 | the entry before it | the same |
| 12 | the record behind it | the same |
| 16 | the handler | the routine |
| 20 | the message of its error | A4 at the `Defer` |
| 24 | head of the list of Gosubs (checking) | the place while its statement runs: the entry that stays, 0 at `End` |
| 28 | head of the list of For loops (checking) | free |

One long of a `Defer` is free, and the place is used only while the statement runs. The kind and d are
written by a `SetErr` as one long, so d0 has to be a clean long there: `moveq` up to d = 127,
`move.l` from 128 on.

A `Defer` that goes in below the handler takes the first free record, so the records are no longer in
the order of their addresses. A block of `AllocMem` therefore has a link of its own in front,
260 bytes for eight records.

## The order of the writes

Adding: all fields of the entry with its link to the one before it; then P of the head; the address; d.
Removing: P, address and d of the entry that stays. A `Defer` first gets the place and the kind 2 and its
routine runs; the head moves when that has ended.
Below a handler: all links of the new entry and those by which the free records are found; last the
link of the handler to it. That is six links, not two.

Each step is one instruction, so an interrupt sees one of these states:

| the interrupt comes | what the chain is |
|---|---|
| while the entry is filled | the old one: neither the head nor a link by which entries are read leads to it |
| behind P | old address and d, both valid. P is only compared: with the new P a test calls a routine or does not |
| behind the address | the new chain, complete. P repeats the entry, d is still the old one and is only compared |
| behind d | the new chain |
| while the statement of a `Defer` runs, and at the two writes in front of it | the old chain; no exit of an interrupt reads the kind or the place |
| at a removal | the same with the entry that stays, which is complete all the time; the removed record is not written before the next add |
| below a handler, before the last link | the old chain; the other links are read only by an add, and an interrupt routine adds nothing |
| below a handler, behind it | the new chain |

What a subroutine of an interrupt does with it: Return and the end of a procedure compare P, the end of a
block P and d, without a call. When a test lets a routine be called, that routine finds by the
stack that it runs on the system stack and changes nothing. A7+K of the system stack never has a
P of the program's stack between it and A7, so the short ways need no test of their own. Only the
address is followed. It is one long, so **the order among the three is free**; what counts is that the
entry is complete before the address and before the link of the handler lead to it. The
prototype writes P, address, d, in the order of their places in memory, which is the shortest code.

`SetErr` that replaces the handler of its block overwrites the live record, each long by itself. No
statement of an interrupt reads its fields.

**Verified** by `every_instruction` (68000): the trace exception stops behind each instruction of adds,
removals, links below a handler and unwindings at an error, walks the chain, and runs a `Defer`,
a `SetErr`, ends of blocks, `ClrErr` and a Return on the system stack from there. 3,297
instructions on a500, 3,305 on a600: none wrong, at 34 of them the head was being written. The same statements
run once without the trace, and each `Defer` runs as often in both. The test
finds the two controls on both machines: M1 (the address is written before the entry is complete)
with 8 wrong of 3,345, M2 (the link of the handler before that of the entry below it) with 15 of
3,312. `interrupt` does the same with a real interrupt (`SetInt 5`) whose Gosub reaches a routine
with `Defer`s, on all machines.

## Cleanups at an error (task 1.4)

In each case the cleanup calls the libraries in the scope that the error leaves (`CloseFile` and
`DefaultOutput` in (a), `Str$`, `Hex$` and string expressions in all), and the handler lies outside it. PASSED on every machine, without and with runtime error checking:

| case | Kickstart 1.3 (a500) | 3.1 (a600) | 3.1 (a1200) |
|---|---|---|---|
| (a) error inside a library (`in_library`) | PASSED | PASSED | PASSED |
| (b) error in a Function called in a string expression (`in_string_function`) | PASSED | PASSED | PASSED |
| (c) error three procedures deep, a `Defer` in each (`three_deep`) | PASSED | PASSED | PASSED |
| (a) with A4 and A5 destroyed at the error (`changed_a4_a5`) | PASSED | PASSED | PASSED |

Checked in each: the handler starts once, with A7, A4, A5, the string work area and the message as
without a `Defer`; the cleanup has the A4 of its own procedure and the A5 of the program, reads
its variables, and in (a) closes the file, which is complete afterwards; a string expression behind the handler is right. (c) runs in the
order three, two, one.

The other cases, PASSED on all three machines in both modes as well: `order`, `pass`, `removed`,
`end_seterr`, `at_return`, `nested_exits`, `recursion`, `grow_below`, `error_at_end`, `at_end`, and those of
the next two sections.

## An error in a `Defer`

The entry of a `Defer` stays in the chain while its statement runs, with the kind 2 and the place of its exit. An
error first walks from the top down to the handler that takes it. At each running entry the `Defer`s below it
down to its place get an empty routine; with the place 0 (`End`) that ends at the handler. Then
everything above the handler is unwound: `Defer`s run, running entries only go. Nothing is taken from the middle: a
`Defer` below the handler that was dropped goes with its block. Its place in the text can be reached again
and adds a new entry then.

**The place is the address of the entry that stays, not a key (P, d).** That entry cannot leave the chain before the
running one above it: every removal works from the top, and an `End` takes the running entry off before it comes
to what lies below. So the address is right as long as it can be read, and one long is enough.

| case | what it runs |
|---|---|
| `failing_statement` | a deferred Statement with a `Defer` of its own fails, at `End`; the same with an exit inside that fails, at the end of a block (model.md, 1): its own `Defer`s run, the rest does not |
| `handler_in_exit` | the handler lies between the `Defer` that fails at a Return and the place (2); the same with an `End` in the deferred Statement (4); and an `End` that has gone on to the rest of the Return |
| `exits_inside` | `End`, and in a deferred Statement the end of the procedure fails (3) |
| `place_gone` | an `End` in a deferred statement runs the entry down to which the block unwinds; with and without an error there |
| `left_behind` | the statement leaves entries behind with an own `RTS`: they go without running, at the end of the block and at an error |
| `many_running` | 20 entries running inside one another, and 20 waiting; without and with an error |

The control M3 (the error does not drop the rest) is found by all of these and by `order`, `at_return`,
`nested_exits` and `error_at_end`.

**One difference from the model,** in `handler_in_exit`: a Return runs a deferred Statement whose `End` goes on to an older
`Defer` of the same Return, which fails; a handler of the subroutine takes the error.

```
sub: SetErr : Return : End SetErr
     Defer A : If 1 : Defer Fail : Defer P{} : Return : EndIf
Statement P{} : End : End Statement
```

The `End` has taken the entry of `P` off, and with it the place of the Return. So A stays and runs at the Return
of the handler, as after any `End` that ends in a handler. The model still knows the Return and drops A. With
the error inside P (model.md, 4) both drop it. To match the model the `End` would have to
hand the places on, for this case only.

## The registers

Everything that runs a `Defer` keeps D0, and A4 and A5 as every statement does; the end of a procedure also A3. Without a
`Defer` to run nothing changes. What the generated code holds in a register at each exit (files in
`programs/blitz2/src`):

| exit | removal | in registers there |
|---|---|---|
| end of an If, Else | `tokens2.c:1030`, `tokens1.c:311` | nothing: the start of a statement |
| Wend, Next, Until, Forever: the pass | `tokens2.c:968`, `:1772`, `tokens1.c:1288`, `:1265` | nothing: in front of the condition, the counter and the step; what they need is loaded behind it (`forload`, `tokens2.c`) |
| the exit of a loop | `tokens2.c:1028`, `:1786`, `tokens1.c:1250` | nothing: behind the branch of the condition |
| Case, Default, End Select behind a body | `tokens1.c:1446`, `:1418`, `:1378` | nothing: the branch of a Case that does not match goes behind the removal (`fillbne`) |
| the first Case, Default or End Select behind other statements | the same | **the value of a number, in D0, with a fraction (48.16) in D0 and D1**: `selbefore` (`compile.c:1210`) takes it from the stack in front of the removal |
| Goto | `tokens2.c:210` | nothing: in front of the jmp, behind the branch of an If |
| Pop | `stmts.c:344` | nothing: loop and Select have their values on the stack |
| SetErr, ClrErr, End SetErr, Defer | `stmts.c:654`, `:742` | nothing |
| the end of a procedure | `endstate`, `tokens2.c:514` | the result: D0 for every type (`funcret`, `tokens2.c:260`; `procresult`, `eval.c:5278`), of a string its length, and **A3, the end of the string in the work area** (`eval.c:5289`). The caller has saved what else it needs (`savem`, `eval.c:5256`) |
| Return, Pop Gosub | `tokens2.c:281`, `stmts.c:243` | nothing |

A string expression loads A3 at its start (`makesbase`, `eval.c:4765`), so no statement relies on it.

**At the first Case the order has to change,** for another reason than the registers: `selbefore` takes the value off the
stack first, so A7 is 4 or 8 higher at the removal than at the `Defer`, whose entry then looks like
one of a call that has ended and goes without running. Tried with the code the compiler emits today for a
`SetErr`: the `Defer` did not run. With the removal in front of `selpull`, and K with the
value, it runs and the value is right (`select_value`, 48.16). Then no exit but the end of a procedure holds
anything, and D0 would be needed only there; keeping it everywhere costs about 25 cycles (*estimated*).

## What the implementation has to know

- **The end of a procedure needs a frame.** `cmpa.l rectop,a4` tells the entries of the procedure by A4, but a
  procedure without parameters and local variables has none (`linksize` 0, `tokens2.c:545`): A4 is that of
  the caller, whose `Defer`s run then. Seen in a case; a procedure with a `Defer` has to
  get a `LINK` always (28 cycles for `LINK` and `UNLK`, *estimated*).
- The removal at the first Case has to stand in front of the code that takes the value of the Select back, see "The
  registers".
- `choose` of seterrlib must not change the chain any more; it notes the handler, and `start` runs the
  `Defer`s with the stack pointer of the error.
- The block end with a `Defer` of its own has a routine of its own (`recblk`), 260 cycles cheaper than the one of today's
  removals, which keeps every register when it only removes handlers.
- `ClrErr` needs an entry of its own (`recclh`): the end of a block runs the `Defer`s of its depth,
  `ClrErr` keeps them. `End SetErr` keeps them as well.
- An entry of a call that has ended without its end (an own `RTS`) is dropped without running:
  its frame is gone.
- `live` ("Out of Memory!") answers "keep" for any entry with the search it has.
- A3 and A5 are not to be relied on at an error. A5 is taken from the start of the program, A4 from
  the entry.

Not in the prototype: an errtraplib without `sethook` (that of the CD) together with a `Defer`; a Pop
Gosub behind `RunErrsOff`, where the compiler has to call the runtime before it takes the
address off; Return with checking is not tuned; an error without a handler and Ctrl-C (tasks 1.5, 1.6).
