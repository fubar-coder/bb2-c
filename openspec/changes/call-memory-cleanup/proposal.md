# Proposal

Status: a sketch, the second of three changes that begin with
[scope-cleanup](../archive/2027-01-01-scope-cleanup/proposal.md).

## Why

memlib keeps a list of memory blocks for each procedure call, beside the chain of cleanups
of `scope-cleanup`. The compiler sets such a list up for procedures that do not need it
(#1461) and leaves it out where a local array needs it (#1467).

## What Changes

- The local memory of a call becomes one entry in the chain of cleanups; `localloc` adds to it.
- A procedure gets the entry when it owns memory or uses a library that calls `localloc`
  or `locfree`.
- Fixes #1461 and #1467.
- `localloc` and `locfree` stay: libraries of others use them.

## Not in scope

- The tables of the local variables
  ([local-variable-cleanup](../local-variable-cleanup/proposal.md)).
- A flag in the library header for each property (`TODO.md`).

## Capabilities

### New Capabilities

None expected.

### Modified Capabilities

- `libs/local-memory`: the local lists become one kind of cleanup.
- `compiler/scope-cleanup` (added by `scope-cleanup`): to be checked.

## Impact

- After `scope-cleanup`, before `local-variable-cleanup`. `memlib-object-allocator` is measured
  against the design of this change.
- Programs with local memory change. `programs/blitz2/src/` (procedure entry and exit), memlib,
  seterrlib.
