# Proposal

## Why

In a program compiled with runtime error checking, `RunErrsOff` and
`RunErrsOn` should switch checks only. They also switch what the code leaves
in the data and on the stack, so a `Data` and its `Read`, a `For` and its
`Next`, or a `Select` and its `End Select` on different sides of a directive
do not fit together. Calls were separated in #1439; this is the rest of
#1438. The cases were confirmed in the emulator, also with the original
compiler (design.md, "Evidence").

## Decisions of the user

In `~/.local/share/bb2-c-work/decisions/rounds/compiler-call-frames/decisions.md`:

1. "RunErrsOff preserves the calling convention" (2026-12-18): the
   directives control check emission at compile time; every Data item of a
   checked build has a type word, and an unchecked Read skips it.
2. "No statement traps between RunErrsOff and RunErrsOn" (2026-12-20):
   stepping, breakpoints and Stop in unchecked sections come with #1430.
3. "The division crash after RunErrsOff: an issue, no fix now" (2026-12-20):
   #1446 is not part of this change.

## What Changes

With runtime error checking on at the start of the compile, in the whole
program:

- **Data and Read**: every Data item has its type word. A checked Read
  compares it, an unchecked Read skips it.
- **For**: the marker is always on the stack. Next and Pop For always remove
  it and check it in checked sections only.
- **Select**: the same for Case, Default, End Select and Pop Select, with
  numbers, strings and 48.16 values.
- **Blitz and Amiga mode**: the mode the checks look at is always recorded.
  Today `BLITZ` in an unchecked section makes a later checked command fail
  with "Command only available in BLITZ mode!".
- **SetInt**: a routine is always prepared for checks, so it can contain
  the directives and call checked procedures.
- **Procedures**: whether a Statement or Function carries the debugger's
  records is decided once, at its start. Today a procedure that starts
  unchecked and ends checked makes the compiler write to an address left
  over from an earlier procedure, or to address 0.

Reading the bytes of `Data` through the address of a label is not a
supported use (the user, 2026-12-20): the manual describes `Data` only with
`Read` and `Restore`. Such code finds the type words in unchecked sections
too, as it does in checked ones today.

**Results** (rule 3): executables without runtime error checking, and
checked ones without the directives, stay byte-identical. Libraries do not
change.

## Capabilities

### New Capabilities

- `compiler/runtime-check-directives`: what `RunErrsOff` and `RunErrsOn`
  switch and what they leave alone.

### Modified Capabilities

(none; `compiler/call-frames` keeps its requirement for the calls)

## Not in scope

- Stepping, breakpoints and Stop in unchecked sections (#1430).
- The error checks of a library first used in an unchecked section (#1446).
- Removing the stack entries of For and Select (#1440, #1441).

## Impact

- `programs/blitz2/src`: `tokens1.c` (Data, Read, Select), `tokens2.c` (For,
  procedures, End SetInt), `stmts.c` (Next, Pop, modes, SetInt), `eval.c`
  (48.16 Select).
- Tests in `tests/blitz2`; `docs/blitz2` and the site's page on extensions.
