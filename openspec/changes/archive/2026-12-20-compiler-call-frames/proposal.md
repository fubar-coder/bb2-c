# Proposal

## Why

With runtime error checking a `Gosub` is marked on the stack by the word
`gS`. `Return` trusts whatever lies there, and a debugger that wants the
callers (Step Out, the call stack of #1430) would have to search the stack
for a word that ordinary data can contain too. A procedure without
parameters and locals has no frame at all, and nothing marks the outermost
level. Issue #1439.

## Decisions of the user

In `~/.local/share/bb2-c-work/decisions/rounds/compiler-call-frames/decisions.md`:

1. "Which programs use the frames" (2026-12-18, confirmed 2026-12-20): all
   programs compiled with runtime error checking, executables included, so
   that a standalone debugger can debug executables later; programs without
   it stay byte-identical.
2. "RunErrsOff preserves the calling convention" (2026-12-18): the layout is
   the same in the whole program, the directives only switch the checks.
3. "The root frame, A4, SetInt and the part of #1438" (2026-12-19): the
   debugger must recognise the topmost frame; a SetInt routine has an empty
   list of its own; the separation of call format and checks is done here,
   Data/Read stays in #1438.
4. "LINK/UNLK, no parallel structure" (2026-12-19).
5. "Procedures that manage A4 themselves; SetErr" (2026-12-19): SetErr saves
   A4 and the Gosub pointer; no sensible list of the callers is needed for a
   procedure whose assembler takes its frame away.
6. "A4 belongs to the frame" (2026-12-19): assembler that changes A4
   restores it before the next Basic statement, in procedures and in the
   main program.
7. "Executables get the frames; a4 around library calls" (2026-12-20): the
   compiler bug that leaves a4 changed after a library command with a
   parameter in a4 (`Window` with BitMap#) is fixed before this change, as a
   bug of its own (#1443).

## What Changes

With runtime error checking on at the start of the compile:

- **Every Statement and Function** has a LINK/UNLK frame on A4, also without
  parameters and locals. The long at `-4(a4)` is the head of the list of
  the active Gosubs of this invocation, 0 at the start; the locals begin
  below it.
- **The main program** has the same frame. Its saved A4 is 0: the mark of
  the topmost frame. It exists from the init of varslib on, so also during
  the other libraries' inits and finits.
- **Gosub** and **On..Gosub** put the previous head on the stack in place of
  `gS` and make themselves the head. **Return** and **Pop Gosub** take the
  newest entry out again and report "Return without Gosub" when it is not
  on top of the stack.
- **SetInt** routines have a root frame of their own.
- **SetErr** remembers A4 and the head; its handler starts with both
  restored.
- **RunErrsOff/RunErrsOn** no longer change the format of the calls: for
  Gosub, Return, Pop Gosub and procedures they switch only the checks (Return
  and Pop Gosub against the list, the stack check in front of a Gosub). Today
  a Gosub and a Return on different sides of the directive do not match. The
  same principle for Data and Read (the type word stays, an unchecked Read
  skips it) is implemented in #1438.

**BREAKING**, with runtime error checking only: assembler in the main
program, or in a procedure without parameters and locals, that changes A4
and does not restore it before the next Basic statement; a procedure
without parameters and locals that ends with an `RTS` of its own. Of 379
procedures in 623 distinct sources of the CD none does the latter (design.md,
"Evidence").

**Results** (rule 3): every executable compiled with runtime error checking
changes; executables without it are byte-identical. In the libraries only
runerrlib changes (`ctrlcend`), so `acidlibs` and `runerrlib.obj`; a small
new library is embedded in the compiler.

## Capabilities

### New Capabilities

- `compiler/call-frames`: the frames of procedures, the main program and
  SetInt routines, and the list of active Gosubs, with runtime error
  checking.

### Modified Capabilities

(none)

## Not in scope

- The debugger's use of the frames: call stack, Step Out, debug information
  for procedures that manage A4 themselves (#1430).
- Type words of Data and Read across RunErrsOff, and the For and Select
  layouts (#1438, #1440, #1441).
- Anything in programs without runtime error checking.

## Impact

- `programs/blitz2/src`: `tokens2.c` (procedures, Gosub, On..Gosub, Return),
  `stmts.c` (Pop Gosub, SetErr, SetInt), `libcall.c` (`makeinits`),
  `compile.c` (the end of the program, the build's flag).
- `libs/`: a small library for Return and Pop Gosub, embedded in the
  compiler beside compilerlib; `libs/acidlibs/runerrlib.c`: `ctrlcend`.
- Tests: `tests/blitz2`, the prev comparison, `tests/memory/budgets.txt`.
- Docs: `docs/blitz2` (a page on the frames, deviations, extensions), the
  site's page on inline assembler.
