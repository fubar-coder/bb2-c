# Design

## Context

See [proposal.md](proposal.md) for the reasons. Three changes come before this one: every `Defer` above the handler runs
([defer-error-continues](../archive/2027-01-01-defer-error-continues/design.md)), the chain is a stack with one head for each block or call
([defer-block-heads](../archive/2027-01-02-defer-block-heads/design.md)), and each `SetInt` routine has a chain of its own
([defer-in-setint](../defer-in-setint/design.md)).

What is there today (read in the code; the lists also compiled and counted, build of 2026-12-31):

- `newmem` puts a list header of 8 bytes in front of memlib's `firstdata` at the start of a procedure, `freelast`
  frees the newest list at its end. `localloc` and `locfree` use the newest list only.
- At the end of a procedure its `Defer`s run first, then `freelast`. At an error all `Defer`s run first, then `release` frees
  every local list. So a `Defer` of an outer call runs while the newest list is that of the innermost call, and a library command
  in it that calls `locfree` ends with "Unable to Free Memory". The same holds at `End` and after Ctrl-C.
- Handlers stand in the main program only, so an error that is taken leaves every procedure.
- A procedure gets a list when memlib was marked as used while it was compiled (`endstate`, `tokens2.c`):

| The procedure has only | List today | Needed |
|---|---|---|
| a `Dim`, the first such procedure; each further one | yes; **no** (#1467) | yes |
| `String$` in an expression, the first such procedure; each further one | **yes**; no (#1461) | no |
| an assignment to a global string, or `MaxLen` of one | **yes**, every procedure | no |
| a local string, a local NewType, `Dim List`, a string parameter | yes | yes |

## Goals / Non-Goals

**Goals:** one chain for all that a call has to clean up; a procedure without local memory pays nothing; the additional cost of
one with local memory stays near 100 cycles a call.

**Non-Goals:** how blocks are allocated (`memlib-object-allocator`); strings owned by their variables
(`string-memory-management`); a handler in a `SetInt` routine.

## The structure

The chain is a stack of heads, one for each block or call that has something to clean up. **The local memory of a call is a field in the head of that
call**, as if the compiler had put a first `Defer` into the procedure. A head is closed in the order handler, `Defer`s, memory. The cases follow from that:

| Case | Why |
|---|---|
| the memory is freed behind all `Defer`s of its call | the order within a head |
| after an error each call frees its memory before the `Defer`s of the next one out run | the heads are closed from the top |
| `localloc` in a `Defer` of an outer call finds the right list | the heads further in are gone, and their lists with them |
| `End` and Ctrl-C | they close all heads |
| a failing `Defer` | all others run, so the memory is freed |

```
[head of the call inner]   Defers: CloseFile 0   memory: string --> array
[head of the call outer]   Defers: -             memory: string
```

What does not follow, with its reason, is in the decisions 5 to 7.

## Decisions

### 1. The head of the call holds the list

The head of a procedure with local memory has two more longs, the list of the caller and the first block. That is the form of a list header in memlib, and `firstdata` points to it.

- `localloc`, `locfree`, `globalloc` and `globfree` stay as they are: they only follow `firstdata` and the links.
- To close the head, the runtime puts `firstdata` on the list of the caller first and frees the blocks then, so an error in between finds a right chain.
- The global list stays memlib's.
- A `Defer` of the procedure outside its blocks belongs to the same head, so it takes only its entry.
- Later the table of the variables (`local-variable-cleanup`) is a further field of this head.

*Alternatives:* memlib's list as it is, with a mark in each `Defer` that says which list was the newest: cheapest, but two
structures that have to be kept in step. The head in the frame: about 110 cycles to add, but it is read from a dead stack behind
`UNLK a4 : RTS`, and after an error the memory must be freed before the stack pointer goes back. If `defer-block-heads` is dropped, a record of its own, in the form of a `Defer` with the
list in its two free longs.

### 2. A short way to add and to remove it

At the start of a procedure much is known: the head is the first of its call, no handler lies in it, and its
kind and depth are constants. So the routine that adds it writes it on top of the stack and sets the three values at `rectop`, without the searches
and comparisons of `recdef`. It keeps D0 to D7 and A2 to A6, since the parameters are in D0 to D5.

At the end of a procedure without a `Defer` of its own the head is normally the newest. The routine compares its P with the
stack pointer, takes it off and frees the blocks, and saves registers only if there are blocks. If
the comparison fails, it goes the general way. A procedure with a `Defer` of its own calls `recproc`, which closes the head.

The short way is an optimisation only: behind it the chain, `firstdata` and the free memory are those of the general way, which a test compares.

### 3. Which procedures get one

Decided for each procedure from what it does, not from which library is linked first:

- **Code of the compiler:** when it emits the local form of a routine that allocates: a local string or a string parameter,
  an assignment through a pointer that lies in the procedure, `MaxLen` of a local string, a local NewType, `Dim` and `Dim List`. The global forms do not count.
- **A command of another library:** when the library, or one whose tokens it calls, contains a call of `$C000` or `$C001`, or when the
  command asks for the jump table of memlib in a register (`!libs`). The token alone is not enough: `strings2lib`, `maxlenlib` and `compilerlib` call
  `localloc` through that table. In doubt it gets one. The libraries the compiler calls for variables are the first case and are left out here.
- **Inline assembler:** `TokeJsr` of the two tokens.

A procedure needs it for a library since the command allocates in the newest list. Without one that is the list of the caller, and the memory stays until that one ends.

This part does not need the chain. It is built first, with `newmem` and `freelast`, as the two fixes.

### 4. SetInt

`defer-in-setint` gives each routine a chain of its own. Here `firstdata` is added to the values that are saved at its start and put back at its end, with the global list as the
value in between. So a procedure called from a routine gets its memory as elsewhere, and the short way needs no test for the system stack.

- A program with a `SetInt` and local memory needs the switch too, not only one with a `Defer`. The first pass has to find that out, and such a program is compiled twice.
- After an error in the routine the memory of the calls that are gone is freed when the routine ends: that needs no frame, unlike their `Defer`s.
- A `Dim` in the block itself uses the global list then. Today it takes the newest one, that of the procedure just interrupted (read in the code, not run).

### 5. A procedure left by an assembler RTS

Such an exit is outside what BASIC cleans up. The head of the call goes as its `Defer`s do, without running: `firstdata` goes back to the list
below, and the blocks are not freed. They can stay allocated after the end of the program. What the caller has allocated in between lies in
the same list, so a later free of it can raise "Unable to Free Memory".

Nothing is built for this case. A procedure with local memory leaves with `AsmExit`, `Statement Return` or `Function Return`. The documentation has to say so: today it
names `UNLK a4 : RTS` as a right end of every assembler procedure and the limit only for a `Defer`. One without local memory and without a `Defer` can go on using it.

### 6. No memory for the head

Nothing is to be freed yet. So "Out of Memory!" is raised and nothing runs, other than for a `Defer` of the program.

### 7. Interrupts that are not from SetInt

An interrupt server of the program's own that calls a procedure with local memory gets no chain of its own. Such a program is outside BASIC, as one that leaves a
procedure by `RTS`, and today it works only by the order of memlib's writes. The prototype shows whether the order of the writes
in the short way can keep it working without a test. If not, it becomes a documented limit.

### 8. memlib and the original libraries

memlib gets two entries behind `setlive` in its jump table, at 24 and 28: one tells the address of `firstdata`, one frees the blocks of a list. Freeing stays in memlib, so that
`memlib-object-allocator` changes it in one place; its `AllocObject` and `FreeObject` move to 32 and 36. A flag in the library header says that the two are there.

Without the flag, as with the CD's memlib, the compiler writes `newmem` and `freelast` as today and the program behaves as today. Both tokens and the buckets stay for programs of the original
compiler with the port's libraries. `release` is no longer needed when the chain frees the lists; it stays until no caller is left.

memlib must not take a list header in the stack for one in a bucket: `err1` and `$C006` free the lists of a program. `err1` frees nothing while the chain has a head, as today with a `Defer`. At the end of
the program seterrlib ends before memlib, empties the chain and puts `firstdata` on the global list. `$C006` needs the same.

### 9. errtraplib

seterrlib calls `clrerr` and `seterr` of errtraplib, so a program with nothing but local memory would get that library and its trap handler. The prototype checks whether the
init can hand over the addresses, as it does for `sethook`, so that such a program does without it.

## Costs

On a 68000, in cycles, without the blocks themselves. "Counted" is counted from the instructions, not measured.

| | Original | Today | With this change |
|---|---|---|---|
| start of a procedure with local memory | 214 and an `AllocMem` | 142 | about 250 (counted) |
| its end | 146 and a `FreeMem` for the header | about 230 (counted) | about 210 to 240 (counted) |
| a procedure that needs none but has a list | as above | about 420 (#1461, measured) | 0 |
| a procedure without local memory | 0 | 0 | 0, the same bytes |
| `localloc`, `locfree` | | | unchanged |
| a `SetInt` routine in a program with local memory and no `Defer` | 0 | 0 | 100 to 200 for each run (estimated) |
| a `Defer`, a `SetErr` | none; 108 | as in `defer-block-heads` | unchanged |

`bproc.pstr`, with a string parameter and a local string, has a budget of 7343 cycles: about 100 more are 1.4 %.

**Size:** seterrlib has 2880 bytes, and a program with only local memory gets it in addition. This is accepted until only the needed parts of a library are linked.

**Memory at run time:** the head of a call with local memory has about 24 bytes, a header in a bucket 8. Pieces of the stack stay until the program ends, while empty buckets
go back. A recursion of depth 100 takes about 2.4 KB instead of 0.9 KB at its deepest, and keeps them.

The prototype measures all of this before group 3. If the start and the end together cost more than 150 cycles above today, the work stops and the user is asked.

## Risks / Trade-offs

- [A library keeps the address of a block from `localloc` beyond the call, and worked since the block got into the list of the caller] → in the first procedure that used it
  the block was freed already. Search the libraries of the CD and of `archive/` that use the tokens (`polylib`, `sis2dlib`, `linklistlib`) before group 2.
- [The order of the writes is wrong at one instruction] → a test that interrupts at every instruction, as `defer-setint-steps`, with a control broken on purpose.
- [Many executables change, so the byte comparison says less] → groups 2 and 3 name their changes separately, and programs without local memory have to stay identical.
- [Allocation in an interrupt can meet exec in the middle of its own] → as in the original; documented by `defer-in-setint`.
