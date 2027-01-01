# Proposal

## Why

When a deferred statement fails, the other `Defer`s of its block are dropped today, so
files stay open and memory stays allocated because of an unrelated error. The rule also
needs a walk of its own through the chain and a special case for every other kind of
entry, which stands in the way of [call-memory-cleanup](../../call-memory-cleanup/proposal.md).

## What Changes

- **BREAKING** (`Defer` is an extension of the port): after a deferred statement has failed, the other
  `Defer`s of its block run too. Every `Defer` that was executed runs once.
- When several deferred statements fail on the way out, the last error is the one that
  the handler gets or that is reported.
- Internal: an error without a handler keeps only the message while the `Defer`s run, not
  all registers.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `compiler/scope-cleanup`: what an error in a deferred statement does to the others, also
  at the end of the program.

## Impact

- `libs/seterrlib/seterrlib.c` (`leave`, `final`). Every program with a `SetErr` or a `Defer`
  changes by the library; the code the compiler writes stays the same.
- The tests `defer-handled`, `defer-end-handler`, `defer-reported` and `defer-place`.
- `docs/blitz2/call-frames.md`, `docs/blitz2/extensions.md`, and on the site the page on `Defer` and the article
  on `SetErr` handlers.
- Comes before `call-memory-cleanup`. memlib and the compiler are not touched.
