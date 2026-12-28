# Proposal

## Why

Every open `For` keeps 8 to 14 bytes on the stack and reads its counter's
address, its end value and its step from there in every pass. In the 615
sources of the CD 68 % of the loops have a constant end and step and need
none of it. The user's goals for loops (2026-12-27): no `fO` markers, the
smallest stack use, the best speed (#1440).

## Decisions of the user

In `~/.local/share/bb2-c-work/decisions/rounds/debugger-trace/decisions.md`,
the entries of 2026-12-27:

1. Goals: no `fO` hints, optimal stack use and optimal performance.
   Programs without runtime error checking change too.
2. A dynamic end value is copied to the stack, so that a recursion through
   Gosub has its own and a change in the body does not change the number of
   passes.
3. With runtime error checking For keeps a list like Gosub's, and Next
   checks the stack pointer against it.
4. Return from an open For stays an error as in the original; programs
   without runtime error checking get no list of Gosubs.
5. Pop For stays necessary; a Goto removes nothing. Several Pop For in a row
   are counted per block, with a check at run time and a warning.
6. A jump from one loop into another, and an On..Goto whose targets lie at
   different For depths, are compile errors. A jump into a loop from outside
   gives a warning.

## Proposed and confirmed by the user (2026-12-27)

- **U1**: OVR on a For still runs the whole loop, since a checked loop still
  has an entry on the stack. The debugger's spec does not
  change. Agreed, but not required if it gets too complicated.
- **U2**: the address of a computed counter (`For a(i)=...`) is computed
  once and kept on the stack, as today.
- **U3**: a Goto out of a loop without Pop For gives a warning when the loop
  has anything on the stack.
- **U4**: Select (#1441) is a change of its own after this one.
- **U5**: a jump from the body of an outer loop into a loop inside it only
  enters a loop, so it gives the warning, not the error.
- **U6**: in the editor the new warnings are not shown, like the type
  warnings; the console prints them.

## What Changes

- Constant end values and steps are part of the instructions; a simple
  counter is addressed directly. Only dynamic values, and the address of a
  computed counter, are on the stack while the loop runs.
- The marker `fO` is gone.
- With runtime error checking every open For has an entry in a list of its
  invocation. Next and Pop For raise "Next without For" when the loop they
  belong to is not the newest entry.
- `Pop For:Pop For` removes the inner and then the outer loop. Until now both
  removed the size of the inner one.
- **BREAKING**: the compiler refuses a jump from one loop into another and an
  On..Goto with targets at different For depths. The CD's sources have
  neither.
- New warnings: a jump into a loop, a block that goes on behind its Pop For,
  a Goto out of a loop without Pop For (U3).

**Results** (rule 3): every executable with a For changes, with and without
runtime error checking, and every executable compiled with runtime error
checking (the frame grows by a long). runerrlib changes (the end after
Ctrl-C reads the frame) and debuglib (a failed EVL or EXC line), and with
them `acidlibs`. The output of the programs
stays the same.

## Capabilities

### New Capabilities

- `compiler/for-loops`: what a For loop computes, what it keeps on the
  stack, Pop For, jumps into and out of loops, and the check at run time.

### Modified Capabilities

- `compiler/call-frames`: the frame also holds the head of the list of open
  loops; SetInt and SetErr treat it like the list of Gosubs; the requirement
  on programs without runtime error checking is about frames and lists, not
  about loops.
- `compiler/warnings`: the new warnings.

## Impact

- `programs/blitz2/src`: `tokens2.c` (For, Next, Goto, On..Goto, procedures),
  `stmts.c` (Pop For, SetErr, SetInt), `libcall.c` and `compile.c` (the root
  frame, the end), the loop templates in `main.c`, the labels.
- `libs/gosublib` (the check), `libs/acidlibs/runerrlib.c` (`ctrlcend`),
  `libs/acidlibs/debuglib.c` (`direrr`: the loops of an EVL or EXC line that
  ends with a runtime error leave the list).
- Tests, perf benches, `docs/blitz2`, the site.
- Overlap: `string-direct-paths` (not started) edits `dolet2`, which For
  calls for its start value.
