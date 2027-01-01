# Proposal

## Why

A waiting `Defer` takes a record of 32 bytes, and each record repeats what is the same for its whole call: the frame, the
stack pointer, the links. The runtime then searches and compares at every `Defer` and at every end of a block to find out
what the compiler had known: 325 cycles for a `Defer`, 471 for the end of its block.

## What Changes

- Each call has one **Defer block**: a small head and N places of 4 bytes, one for each `Defer` that can wait. What is the same for
  the whole call is no longer repeated.
- **The compiler does the bookkeeping.** It counts the places a call needs and gives each `Defer` statement a fixed one. So a
  `Defer` writes one address, and the end of a program block looks only at its own places. The places always suffice. Code that
  a `Gosub` can run has to find its Defer block by the stack pointer first and gains less.
- The Defer block of a Statement or Function lies in its frame, that of the main program in the variable area. Neither needs an
  allocation. A subroutine takes one from a store of eight, and `AllocMem` is called only beyond that.
- `SetErr` handlers get places in the same way.
- A `Return` tests only where something can wait. Everywhere else it is an `RTS` again.

The rules for when a `Defer` runs, in which order, and what an error does stay as they are. A program can notice this:

- a `Defer` in a Statement or Function, outside its own subroutines, never fails for lack of memory, and takes its bytes from
  the stack: 4 for each call and 4 for each place;
- one in a Statement or Function that a `SetInt` routine calls runs; today it is ignored;
- a call with a `Defer` or a `SetErr` cannot leave with an assembler `RTS`; `AsmExit` is the way out of a Statement or Function;
- a `Goto` out of a `For` without `Pop For` ends the loop as if the `Pop For` were there, and the compiler warns. Its `Defer`s run and its
  handler ends at the `Goto`; today both wait. A program that jumps back into the loop breaks;
- a program block can be left without its end: by `On..Goto`, or one of the caller
  by `Pop Gosub` and a `Goto`. Its `Defer`s then stay until the program block around it or the call ends, and its handler at most as
  long; today the next `Defer` or end of a program block can take them. The spec allows both;
- a subroutine in the text of a `For` has to be called and left inside that loop. Otherwise its `Defer`s can be lost
  or the stack be wrong; today it works.

## Not in scope

- `Defer` with a list of captured values. Design, "What comes later", says how it fits.
- `Defer` between `SetInt` and `End SetInt`, and in a subroutine that a `SetInt` routine calls
  ([defer-in-setint](../defer-in-setint/proposal.md)).
- The local memory and the variables of a call ([call-memory-cleanup](../call-memory-cleanup/proposal.md)).

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `compiler/error-handlers`: which `Return` has no additional code; the handler of a `For` left without `Pop For`.
- `compiler/for-loops`, `compiler/warnings`: a `Goto` out of a `For` in a program with a `Defer` or `SetErr`.
- `compiler/scope-cleanup`: which `Defer` needs no allocation; a `Defer` in a procedure that a `SetInt` routine calls; the
  assembler `RTS`; a subroutine in the text of a `For`.

## Impact

- `programs/blitz2/src/` (`errscope`, `stmts.c`, `tokens1.c`, `tokens2.c`, `libcall.c`, `asmlibs.c`), `libs/seterrlib`
  (rewritten), `libs/acidlibs/debuglib.c` (one hook).
- Every program with a `Defer` or a `SetErr` that is not empty changes, in its own code and in the library. All others stay
  byte-identical.
- After [defer-error-continues](../archive/2027-01-01-defer-error-continues/proposal.md). The plans of `defer-in-setint`,
  `call-memory-cleanup` and `local-variable-cleanup` do not describe this structure yet; they are reworked after this change.
