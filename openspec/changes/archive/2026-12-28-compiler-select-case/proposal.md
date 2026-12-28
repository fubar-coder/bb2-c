# Proposal

## Why

A `Select` keeps its value on the stack until `End Select`, although nothing
reads it once a `Case` matches. The value costs stack and a memory access per
`Case`, needs `Pop Select` before every jump out, and is one more stack layout
the debugger (#1430) would have to know (#1441).

## Decisions of the user

In `~/.local/share/bb2-c-work/decisions/rounds/debugger-trace/decisions.md`,
the entry of 2026-12-27 on #1441:

1. A Select is to have nothing on the stack in its body any more. With it,
   as asked: Pop Select does nothing in a body, and Goto and Return leave a
   body without it.
2. No hidden string variable per program or procedure: that cannot work
   with a Gosub recursion.
3. A Case after Default becomes a compile error. This has to be documented,
   with workarounds shown.
4. From 2026-12-14 (round `strings`): the string of a Select is copied once.

## Proposed and confirmed by the user (2026-12-27)

P2 to P5 agreed. P1 agreed for numbers and, after the question where the
string is, for strings too.

- **P1**: a number stays in a register while the Cases are compared. A
  string's text is copied once into memory of its own, as today; only the
  address of that copy (4 bytes) is on the stack, until a Case matches or
  none does. Then the address is removed and the memory freed.
- **P2**: code between Select and the first Case stays allowed. The value is
  on the stack there, so a jump out of that code still needs Pop Select.
- **P3**: a second Default in a Select is a compile error, for the reason of
  decision 3.
- **P4**: programs of the port no longer raise "End Select/Case/Default
  without Select"; the marker `sE` goes.
- **P5**: a Case or Default inside another block that was opened after the
  Select (`Select x : If a : Case 1`) is a compile error. The CD's sources
  have none.

## What Changes

- No body of a Select has anything of it on the stack, with and without
  runtime error checking.
- A constant Case is compared as an immediate with the register.
- Goto and Return out of a body work without Pop Select. Pop Select stays
  valid and makes no code there.
- **BREAKING**: the compiler refuses a Case behind Default (decision 3), a
  second Default (P3) and a Case in an inner block (P5).
- The documentation and the site describe the error with two ways to write
  such a program, and what an empty or repeated Case does.

**Results** (rule 3): every executable with a Select changes, with and without
runtime error checking. The libraries do not change. The output of the
programs stays the same.

## Capabilities

### New Capabilities

- `compiler/select-case`: how a Select chooses its body, what it keeps on the
  stack, leaving it, and what the compiler refuses.

### Modified Capabilities

- `compiler/call-frames`: the comparison of programs without runtime error
  checking leaves out sources with a Select too.

## Impact

- `programs/blitz2/src`: `tokens1.c` (Select, Case, Default, End Select),
  `stmts.c` (Pop Select), `eval.c` (the comparisons of a Case, the 48.16
  value), `compile.c` (the start of a statement), `parse.c` (the errors).
- `casechkw` and `casechkl` of runerrlib stay for programs of the original
  compiler.
- Tests, a perf bench, `docs/blitz2`, the site.
- Overlap: `string-direct-paths` (not started) changes the comparison of a
  string Case. It finds the Select's string where it is today.
