# Proposal

## Why

A handler installed with `SetErr` in the body of a loop applies until the loop ends. So the same place
in the loop is guarded differently in the first pass and in the later ones: an error in front of the
`SetErr` goes to the handler outside in the first pass and to that of the pass before in all
others. `Defer` ([scope-cleanup](../2027-01-01-scope-cleanup/proposal.md)) will end with each pass, and both
statements are to follow one rule.

`ErrFail` passes the error of a handler on. The original manual describes it for handlers only, but
the compiler accepts it everywhere, and the port had to give it a meaning there: it searches
for the last handler that has taken an error. No program found uses that: the five uses on the CD stand
in handlers, and there is no other in `archive/`.

## What Changes

- **A handler in the body of a For, While or Repeat ends with the pass** that installed it, in front
  of the `Next`, the `Wend`, the condition of `Until` or the `Forever`. The condition of a `While` or
  `Until` is outside the pass.
- **`ErrFail` outside a handler is a compile error,** `ErrFail outside SetErr`, also in a
  subroutine that only a handler calls. In a handler it stays as it is.
- Both change what `seterr-scope` (#1466) introduced or kept. No release contains that yet.

## Not in scope

- `Defer` and the common chain of handlers and cleanups: `scope-cleanup`, built after this.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `compiler/error-handlers`: the end of a handler in a loop, and where `ErrFail` may stand.

## Impact

- `programs/blitz2/src/` (`tokens1.c`, `tokens2.c`, `stmts.c`, `errscope`), `libs/seterrlib` (the
  routine for `ErrFail` outside a handler goes).
- Executables of programs with a `SetErr` change, since seterrlib does. No source of the CD changes
  its behaviour: its four handlers in a block all stand in an `If`.
- Five of the port's tests use `ErrFail` outside a handler and one asserts the old rule for loops.
- The pages and the two articles of the site on handlers, `docs/blitz2/`.
