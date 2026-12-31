# The prototype of `Defer`: results (tasks 1.3 and 1.4)

A prototype of the runtime, not part of the build: a copy of seterrlib with entries of a kind
(**R**, all entries in the records), and with a fixed place in the frame as a faster way for the
`Defer`s of a procedure (**F**). The compiler is not changed; the calls stand in inline
assembler, as the compiler would emit them. Every number is **measured** unless it is marked
*estimated*.

## Files and how to run

| File | What |
|---|---|
| `seterrlib.c` | the runtime; `-DFRAME`: variant F |
| `macros.bas` | the statements as macros |
| `cases.bas.in`, `run.cmake` | the 16 cases, on a500 (68000, Kickstart 1.3), a600 (68000, 3.1) and a1200 (68020, 3.1) |
| `perf*.bas.in`, `perf.cmake` | the cycles, on the cycle-exact A500 |
| `build.cmake` | copies the sources to `WORK`, puts the prototype in and builds the compiler with it: R, F, and the broken controls M1 and M2 |

After `cmake --preset amiga && cmake --build --preset amiga`, with `W` a directory for the results:

```
P=openspec/changes/scope-cleanup/prototype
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
| `SetErr`, R | 323 | 380 | 703 |
| `Defer`, R, empty statement | 319 | 699 | 1017 |
| `Defer`, F, the compiler knows the place | 361 | 598 | 959 |

Adding a `Defer` costs what a `SetErr` costs. The end of its block is **clearly dearer** (278 cycles
more), so a pass with a `Defer` costs 37 % more than one with a `SetErr`. F does not change that: it
saves 6 % and makes every other add 28 to 31 cycles dearer. What costs is running the routine:
saving and restoring all registers (261) and keeping the place of the exit (89).

An option, *estimated*, not built: the compiler knows at the end of a block which registers it
needs (D0 after a `Select`). Keeping only these would save about 230 cycles there, so the pass would come
to about 790. It touches "all registers are kept" and is a decision.

## Cycles

Unchecked. With runtime error checking the runtime itself costs the same; a statement of the source
has the debugger's trap in addition (433), and the exceptions are named.

| Row | What | Today | R | F |
|---|---|---|---|---|
| | `SetErr`, new | 319 | 323 | 354 |
| | `SetErr`, new, a handler of the call around it | 413 | 381 | 409 |
| | `SetErr`, replacing one | 450 | 369 | 369 |
| | end of a block with one handler | 421 | 380 | 381 |
| 9 | end of a block, nothing to remove | 60 | 60 | 60 |
| 1 | `Defer`, new | - | 319 | 347; at its place 361 |
| 1 | `Defer`, new, a handler of the call around it | - | 394 | 422 |
| 1 | `Defer`, new, at its place, another entry of the call before it | - | - | 377 |
| 1 | end of the block, one `Defer`, empty | - | 699 | 718; at its place 598 |
| 1 | the same with the general routine (`recclr`) | - | 903 | 923 |
| 1 | the same, the place not in use | - | 60 | 26 |
| 1 | end of the block, `Defer CloseFile 0` | - | 1023 (`CloseFile 0` alone 326) | 1044 |
| | end of the block, 2 and 5 `Defer`s | - | 1173, 2066 | 1214, 2166 |
| 2 | `Defer` reached again: one entry in the block; the oldest of three | - | 293; 465 | 293; 466; at its place 90 |
| 3 | `For`, a pass with a `Defer` | - | 1017 | 1065 |
| 4 | `For`, a pass with a `SetErr` | 740 | 704 | 736 |
| 4 | `For`, a pass with a `SetErr` and a `Defer` | - | 2006 | 2058 |
| 4 | `Defer` below the handler of its block | - | 549 | 550 |
| 4 | end of a block with a handler and a `Defer` (`recclr`) | - | 1135 | 1154 |
| 5 | Return, no entry of the call | 54 | 54 | 54 |
| 5 | Return, one handler | 289 | 309 | 309 |
| 5 | Return, 1, 2, 5 `Defer`s | - | 876, 1153, 1985 | 897, 1193, 2085 |
| 6 | end of a procedure, the test, no entry | - | 32 | 32 |
| 6 | procedure with one `Defer`, more than without | - | 1251 | 1300 |
| 6 | string Function with one `Defer`, more than with the test only | - | 1280 | 1328 |
| 7 | error to its handler, past no `Defer` | 1182 | 1127 | 1128 |
| 7 | error past 1 and 5 `Defer`s | - | 1724, 2914 | 1744, 3013 |
| | save and restore 15 registers; 12 registers | 261; 213 | | |

With checking: a `For` pass with a `SetErr` 1306 today, 1270 with R; with a `Defer` 1018, without
the trap a real `Defer` would have; with both 2572. A Return with one handler 885 today, 985 with
R (that way is not tuned in the prototype); with 1, 2, 5 `Defer`s 1553, 1830, 2662. An error 1235
today, 1181 with R, past 1 and 5 `Defer`s 1779, 2968.

**The control.** 319, 421, 449, 60, 54, 289 and 1180 of `seterr-scope` come out again. **760 for the
pass of a loop does not:** 740, in a `For` and in a `While`, which is 319 and 421. The 760
have the jump over the handler in addition (design of `seterr-pass-scope`, the table of the costs).

**The values asked for in design.md:**

- *the registers* around the `Defer`s of one unwinding: 261 cycles, once, not for each `Defer`;
- *the search whether it is reached again:* 86 cycles for each entry it passes. A `Defer` that is
  reached for the first time in its block, without another entry there, does not search;
- *a Return with a `Defer`:* 876; each further one 277. A Return pays the test (54) in every program
  with a `SetErr` or `Defer` that a call can reach, as today. At the end of a procedure only a
  procedure with a `Defer` in its own body pays, 32 cycles;
- *keeping the place of the exit* while a `Defer` runs, the outermost one of several: 89 cycles at the
  end of a block, 145 at a Return and at an error. Measured against the same runtime without the
  place; at a Return and an error the loop of the two also differs, further `Defer`s are about 80
  cycles cheaper in the form here;
- *an error* past 0, 1, 5 `Defer`s: 1127, 1724, 2914; each further one 297.

## Bytes

| | today | R | F |
|---|---|---|---|
| `seterrlib.obj` | 1780 | 3072 | 3296 |
| program without both, unchecked/checked | 304/3400 | 304/3400 | 304/3400 |
| one `SetErr` | 2252/5368 | 3396/6512 | 3620/6736 |
| one `Defer`, no `SetErr` | - | 3380/6472 | 3604/6696 |
| two `Defer`s | - | 3428/6532 | 3652/6756 |
| a `SetErr` and a `Defer` | - | 3444/6568 | 3668/6792 |

A program with a `Defer` and no `SetErr` so grows by about 3,080 bytes. **A program with a `SetErr` and
no `Defer` grows by 1,144 bytes** while there is one seterrlib. In the code a `Defer` is 22 to 24
bytes and its statement, the end of the block 14, the end of a procedure 14. F needs 24 bytes
of the frame for each `Defer`.

## The entry

It fits the record of 32 bytes; a place in the frame has the first 24.

| at | handler | `Defer` |
|---|---|---|
| 0 | P, A7 at the statement | the same |
| 4, word | kind, 0 | kind, 1 |
| 6, word | d | the same |
| 8 | the entry before it | the same |
| 12 | the record behind it | the same |
| 16 | the handler | the routine |
| 20 | the message of its error | A4 at the `Defer` |
| 24 | head of the list of Gosubs (checking) | free |
| 28 | head of the list of For loops (checking) | free |

Two longs of a `Defer` are free, for example for the address of a capture list. The kind and d are
written by a `SetErr` as one long, so d0 has to be a clean long there: `moveq` up to d = 127,
`move.l` from 128 on.

A `Defer` that goes in below the handler takes the first free record, so the records are no longer in
the order of their addresses. A block of `AllocMem` therefore has a link of its own in front,
260 bytes for eight records.

## The order of the writes

Adding: all fields of the entry with its link to the one before it; then P of the head; the address; d.
Removing: P, address and d of the entry that stays; only then the routine of the removed one runs.
Below a handler: all links of the new entry and those by which the free records are found; last the
link of the handler to it. That is six links, not two.

Each step is one instruction, so an interrupt sees one of these states:

| the interrupt comes | what the chain is |
|---|---|
| while the entry is filled | the old one: neither the head nor a link by which entries are read leads to it |
| behind P | old address and d, both valid. P is only compared: with the new P a test calls a routine or does not |
| behind the address | the new chain, complete. P repeats the entry, d is still the old one and is only compared |
| behind d | the new chain |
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
a `SetErr`, ends of blocks, `ClrErr` and a Return on the system stack from there. 3,176
instructions on a500, 3,184 on a600: none wrong, at 32 of them the head was being written. The test
finds the two controls on both machines: M1 (the address is written before the entry is complete)
with 8 wrong of 3,224, M2 (the link of the handler before that of the entry below it) with 15 of
3,191. `interrupt` does the same with a real interrupt (`SetInt 5`) whose Gosub reaches a routine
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
`end_seterr`, `at_return`, `nested_exits`, `recursion`, `grow_below`, `error_at_end`, `at_end`.

## An error in a `Defer`

The outermost exit that runs something notes the entry that stays, exits inside it leave the note
alone. An error that finds a note drops the entries down to it. When the handler that takes the error
is nearer than the noted place, the handler stays and the `Defer`s between the two get an
empty routine, so the exit that is still running passes them by. `End` notes that it has
no place; then only what lies above the handler is dropped.

## What the implementation has to know

- `choose` of seterrlib must not change the chain any more; it notes the handler, and `start` runs the
  `Defer`s with the stack pointer of the error.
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
