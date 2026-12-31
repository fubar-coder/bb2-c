# Proposal

## Why

A `SetErr` handler installed in a block or in a subroutine stays registered
after that code has ended, and then runs with a stack pointer and list heads
that point into reused stack. The local memory of abandoned procedures stays
allocated, while a caught "Out of Memory!" frees even the global blocks the
handler still needs. Issue
[#1466](https://github.com/fubar-coder/bb2-c/issues/1466); the change
`memlib-object-allocator` waits for this recovery contract.

## Decisions of the user

Recorded in `~/.local/share/bb2-c-work/decisions/rounds/seterr-scope/decisions.md`
(2026-12-29 and 30). The rule:

A `SetErr` applies until the end of the block it is written in: `For`,
`While`, `Repeat`, `If`, `Select`, or the subroutine called with `Gosub`.
Then the outer handler applies again. `ClrErr` removes only the handler of
its own block. A handler that has dealt with the error leaves with `Goto`,
`Return` or `End`; at `End SetErr`, or with `ErrFail`, the error goes outwards.

Confirmed with it: a test in the Returns of the programs that need it; a correct
`Goto` out of a block ends the block's handlers; a `Goto` out of a `For` without
`Pop For` leaves the loop open; misuse of `Goto` and an assembler `RTS` are
documented, not repaired; a `SetErr` without instructions counts as no handler;
breaking `FAST21.BB2` of the CD; a compile error for `SetErr` in a SetInt
routine; two warnings; the release of local memory before the handler; separate
issues for bugs the original has too.

## What Changes

- **BREAKING** (against the original): a handler ends with its block, and one
  installed in a subroutine ends with its `Return` or `Pop Gosub`, with and
  without runtime error checking. `FAST21.BB2` installs its handler in a
  subroutine and loses it; the documentation shows the alternative.
- **BREAKING**: a handler that reaches its `End SetErr` passes the error on,
  as `ErrFail` does. Today the program goes on behind the `End SetErr`. None of
  the 45 handlers on the CD does that.
- **BREAKING**: an empty `SetErr` is no handler. Today it makes the program go on
  behind it after an error. The CD has none.
- **BREAKING**: `ClrErr` removes only the handler of its own block or call, and
  nothing in a Statement or Function.
- **BREAKING**: `SetErr` in a SetInt routine is a compile error. The stack
  pointer it stores today is of no use.
- **BREAKING**: in a program with handlers in subroutines a `Return` does not
  keep the condition codes. With runtime error checking it never did.
- **BREAKING**: a block that begins in front of a `SetErr` and ends inside its
  handler is a compile error. The CD has none.
- **BREAKING**: a block that begins inside a handler and is still open at its
  `End SetErr` is a compile error. The CD has none.
- `ErrFail` gives the error to the outer handler, if there is one. Without one
  it works as today.
- A subroutine that calls itself has a handler of its own in every call.
- Before a handler runs, the local memory of abandoned procedures is freed.
  Global memory is kept, also after "Out of Memory!".
- The string work area starts the handler in its normal state.
- Two warnings: a `ClrErr` that has nothing to remove in its block, and a
  subroutine that only installs a handler.
- Programs without a `SetErr` stay as they are.

Not part of this change: `SetErr` in a Statement or Function and a handler
inside a handler (both stay compile errors), a value for `Ern` (#133), errors
on foreign tasks (#1462, #1463) and in interrupts, a warning for an empty
`SetErr`.

## Capabilities

### New Capabilities

- `compiler/error-handlers`: how long a `SetErr` handler applies, what
  `ClrErr`, `ErrFail` and `End SetErr` do, and the state a handler starts with.

### Modified Capabilities

- `compiler/call-frames`: "SetErr restores the frame" also covers a handler
  that applies again after an inner one has ended.
- `compiler/warnings`: the two new warnings.
- `libs/local-memory`: a caught error frees the abandoned local lists and
  keeps global memory.

## Impact

- Compiler: `doseterr`, `doendseterr`, `doclrerr`, `doerrfail`, `dopop`
  (`stmts.c`), `doreturn`, `dogoto` and the block ends (`tokens1.c`,
  `tokens2.c`), the repeated pass (`compile.c`).
- Libraries: a new embedded runtime for the handlers, `errtraplib`, `memlib`.
  gosublib stays as it is.
- Results that change: programs with a `SetErr`,
  `acidlibs`, and every program that links memlib.
- A compile of a program with such a `SetErr` takes one pass more.
- Tests and examples: three test files and `examples/errhandler.bas`, which is
  on the release disks, let a handler run on behind `End SetErr` and are
  adapted.
- Documentation: `docs/blitz2/call-frames.md`, `docs/*/deviations.md`,
  `docs/blitz2/extensions.md`, the site's "Error handlers: SetErr" and
  `blitz2-internals/gosub-and-loop-lists.md`.
- `memlib-object-allocator` and `string-memory-management` build on the
  recovery described here.
