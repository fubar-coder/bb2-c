# Proposal

**Not to be built as it stands.** This plan describes a structure other than the one that is built: one Defer block for each call, in the
frame of a procedure, with a place for each `Defer` (header of `libs/seterrlib/seterrlib.c`). It is to be reworked first.

## Why

A `Defer` in a procedure that a `SetInt` routine calls never runs, and nothing tells the user. In the `SetInt` block itself
it is refused. The reason is that the routine must not touch the chain of the program it interrupts; with a
chain of its own it need not.

## What Changes

- Each `SetInt` routine has a chain of its own, as it has a frame of its own.
- `Defer` is allowed between `SetInt` and `End SetInt` and runs at the latest at `End SetInt`. It also works in the subroutines
  and procedures that the routine calls.
- `SetErr` stays refused in a `SetInt` block.

## Not in scope

- Local memory in a `SetInt` routine: it works with memlib's lists until [call-memory-cleanup](../call-memory-cleanup/proposal.md) moves it.
- Running the `Defer`s of a routine that an error ends.
- Making memory allocation or DOS commands safe in an interrupt.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `compiler/scope-cleanup`: `Defer` in `SetInt` routines.

## Impact

- After [defer-block-heads](../archive/2027-01-02-defer-block-heads/proposal.md), before `call-memory-cleanup`, which relies on it.
- `programs/blitz2/src/stmts.c` and `tokens2.c` (`SetInt`, `End SetInt`, the refusal), `seterrlib`.
- Programs with both a `SetInt` and a `Defer` change; those with only one of them keep their own code.
