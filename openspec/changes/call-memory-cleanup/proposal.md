# Proposal

**Not to be built as it stands.** This plan describes a structure other than the one that is built: one Defer block for each call, in the
frame of a procedure, with a place for each `Defer` (header of `libs/seterrlib/seterrlib.c`). It is to be reworked first.

The second step of the plan that began with
[scope-cleanup](../archive/2027-01-01-scope-cleanup/proposal.md): the chain with `Defer`, the local memory of a
call, the local variables.

## Why

memlib keeps a list of memory blocks for each procedure call, beside the chain of `Defer`s. The
two do not know each other, so after an error a `Defer` of an outer call meets the
list of the innermost one. The compiler also gives procedures a list that do not need it
(#1461) and leaves it out where a local array needs it (#1467).

## What Changes

- The local memory of a call belongs to the head of the call in the chain of `Defer`s, and is freed behind them.
  There is a short way to add and to remove it.
- A procedure gets it when it allocates local memory itself or uses a library that
  does. So #1461 and #1467 are fixed, and a procedure that only assigns global strings pays nothing any
  more.
- A `SetInt` routine keeps the local memory of the program it interrupts apart from its own by its own chain.
- `localloc` and `locfree` stay as they are for libraries of others.
- Programs with local memory get seterrlib, and grow by it until only the needed parts of a library
  are linked (`TODO.md`).

## Not in scope

- The tables of the local variables
  ([local-variable-cleanup](../local-variable-cleanup/proposal.md)).
- A flag in the library header for each property, and linking parts of a library (`TODO.md`).
- Making memory allocation safe in an interrupt: exec does not allow it there.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `libs/local-memory`: which calls have local memory, when it is freed, and what stays reserved.

## Impact

- After [defer-error-continues](../archive/2027-01-01-defer-error-continues/proposal.md), [defer-block-heads](../archive/2027-01-02-defer-block-heads/proposal.md) and
  [defer-in-setint](../defer-in-setint/proposal.md), before `local-variable-cleanup`. Group 2 of the tasks (#1461, #1467) depends on none of them.
- `programs/blitz2/src/` (procedure entry and exit, `SetInt`, which procedures need memory), `seterrlib`, `memlib`.
- Every program with a procedure that has, or today gets, local memory changes, and every one with a `SetErr`
  or a `Defer`. Free memory on the A500 goes down for the former.
- [memlib-object-allocator](../memlib-object-allocator/proposal.md): two of its offsets in the jump table of
  memlib move, and its plan for the lists of a call is checked against this change.
