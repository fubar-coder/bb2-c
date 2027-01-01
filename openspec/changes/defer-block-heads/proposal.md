# Proposal

## Why

Every `SetErr` handler and every `Defer` has a record of 32 bytes, and each record repeats what is the
same for all of its block. The next changes add the local memory of a call and later its variables
to the same chain, so its form decides what each procedure call costs.

## What Changes

- The runtime keeps one head for each block or call that has something to clean up. Its handler and its `Defer`s belong to
  the head. A `Defer` takes 4 bytes in it.
- The heads and their entries lie on a stack of their own in place of linked records.
- No change of behaviour: the rules of `SetErr` and `Defer` stay as they are, and so does the
  code that the compiler writes for them.

## Not in scope

- `Defer` with a list of captured values. The form of an entry leaves room for it.
- `Defer` in `SetInt` ([defer-in-setint](../defer-in-setint/proposal.md)) and the memory of a call
  ([call-memory-cleanup](../call-memory-cleanup/proposal.md)).

## Capabilities

### New Capabilities

None.

### Modified Capabilities

None. The behaviour does not change, so the change has no spec delta (`skip_specs`).

## Impact

- `libs/seterrlib/seterrlib.c` is rewritten at its core. Every program with a `SetErr` or a `Defer` changes by the library alone.
- After [defer-error-continues](../archive/2027-01-01-defer-error-continues/proposal.md), before the two changes above. If the prototype shows that heads
  are too slow, this change is dropped and the other two are built on the records of today.
