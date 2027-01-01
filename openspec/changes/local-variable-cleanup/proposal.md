# Proposal

**Not to be built as it stands.** This plan describes a structure other than the one that is built: one Defer block for each call, in the
frame of a procedure, with a place for each `Defer` (header of `libs/seterrlib/seterrlib.c`). It is to be reworked first.

Status: a sketch, the third of three changes that begin with
[scope-cleanup](../archive/2027-01-01-scope-cleanup/proposal.md).

## Why

The strings of `string-memory-management` belong to their variables instead of a list of
the call. When a procedure ends, or an error leaves it, something has to know which local
variables own memory and where they lie.

## What Changes

- The compiler writes a table for each procedure and each NewType that says what has to be
  released and where it lies. One routine of the runtime works through all of them: strings,
  NewTypes, arrays and Lists.
- A static C library writes, reads and checks the tables.
- Expected to fix #1455 together with `string-memory-management`; not confirmed.

## Not in scope

- Objects and strings behind pointers: the program allocated what holds them and frees them.
- The format and the allocation of strings
  ([string-memory-management](../string-memory-management/proposal.md)).
- The kind of library parameter for the type of an argument (`TODO.md`).

## Capabilities

### New Capabilities

None expected.

### Modified Capabilities

- `compiler/scope-cleanup` (added by `scope-cleanup`): the local variables of a call are released.
- `libs/local-memory`: to be checked.

## Impact

- After [call-memory-cleanup](../call-memory-cleanup/proposal.md); `string-memory-management` is
  built on it.
- `programs/blitz2/src/` (the tables), the runtime, `strings2lib`, `arrayslib`, a new library in
  `shared/`, the tools.
