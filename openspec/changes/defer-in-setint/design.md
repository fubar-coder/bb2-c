# Design

## Context

The chain is that of [defer-block-heads](../archive/2027-01-02-defer-block-heads/design.md): a stack of heads in pieces, with its three values at `rectop`. A `SetInt` routine runs
in supervisor mode on the system stack, at any instruction of the program, also in the middle of a change of the chain. So seterrlib does nothing there today.
With runtime error checking the routine already has a root frame of its own (`setint2`, `stmts.c`).

## Goals / Non-Goals

**Goals:** the same rules for `Defer` in and below a `SetInt` block as elsewhere; the program it interrupts is not touched.

**Non-Goals:** a handler in the routine.

## The structure

There is one chain in use at any time. A `SetInt` routine adds two operations around its code:

- **start:** save the values of the chain in use on the stack and put in an empty one;
- **end:** unwind the own chain completely, then put the saved values back.

Interrupts end in the reverse order of their start, so the saved values always fit, also those of a program between two of its writes. In between all operations work as
in the program.

## Decisions

### 1. A piece of its own for each SetInt block

The chain of a routine starts in a piece of 256 bytes that belongs to its `SetInt` block in the program. A routine is not entered again while it runs, so nobody else uses it, and a chain that fits needs no
`AllocMem`. Further pieces come from there as elsewhere, with the risk every allocation in an interrupt has: exec does not allow it.

*Alternative:* room on the system stack. It is small, and its size differs between the systems.

### 2. Which programs get the code

Only one that has both a `SetInt` and a `Defer`. It is compiled twice already because of the `Defer`, so the second pass knows both.

### 3. The test for the system stack stays

The general routines do nothing on the system stack if the chain in use is that of the program. So an interrupt server of the program's own, which is not from `SetInt`, still cannot harm the chain. A
`SetErr` that the routine reaches through a Gosub registers nothing in either case.

### 4. An error in the routine

With runtime error checking the error handling goes to the end of the routine with the stack pointer of its start (`rundebuglib.c`, `more2`; `runerrlib.c`, `gouser`). The frames of calls in it
are gone then, so their `Defer`s are dropped. The saved values must be put back on this way too, so the end stands behind the place where it goes on. Without checking such an error ends in exec, as today.

## Costs

On a 68000, in cycles. The original has no `Defer`.

| | Today | With this change |
|---|---|---|
| a run of a `SetInt` routine in a program with a `Defer` | 0 | 100 to 200 (estimated) |
| a run in a program without one | 0 | 0, the same bytes |
| a `Defer`, a `SetErr`, the end of a block in the program | as in `defer-block-heads` | a few more on the system stack only |

In the program each `SetInt` block takes about 256 bytes and the code of start and end more.

## Risks / Trade-offs

- [The switch is wrong at one instruction of the program] → the test interrupts at every instruction, with two controls broken on purpose.
- [A `Defer` with a DOS command or one that allocates is now possible in an interrupt] → it is as wrong there as the command itself; the page on `Defer` says so.
