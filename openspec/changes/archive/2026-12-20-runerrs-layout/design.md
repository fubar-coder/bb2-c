# Design

## Context

`debugga` is set from the option at the start of the compile and switched by
the directives. `callframes` (#1439) is set beside it and stays. Every place
that asks `debugga` decides either a check or a layout; this change moves the
layout decisions to `callframes`.

### Evidence

Run on the emulated A1200 before the change (2026-12-20); the probes became
the tests `runerrs-*` in `tests/blitz2`. "Both" is the port and the original 2.10.

| Case | Result |
|---|---|
| Data checked, Read unchecked | both: the type word is read as the value |
| Data unchecked, Read checked | both: "Data type mismatch" |
| For checked, Next or Pop For unchecked | both: a7 is 2 too low |
| For unchecked, Next checked | both: "Next without For" |
| Select checked, End Select or Pop Select unchecked | both: a7 is 2 too low; port, 48.16 value: wrong Case, a7 is 6 too low |
| Select unchecked, Case checked | both: "End Select/Case/Default without Select" |
| BLITZ unchecked, then `Mouse On` checked | both: "Command only available in BLITZ mode!" |
| AMIGA or QAMIGA unchecked, then `Screen` checked | original: "Command only available in AMIGA mode!" |
| Function starts unchecked, ends checked | both: the compiler writes to a stale address and the machine halts during the compile |
| Function starts checked, ends unchecked | runs |
| SetInt checked, End SetInt unchecked | port: no result with the port's libraries; passes with the CD's |

## Goals / Non-Goals

**Goals:** no change of a program without the directives; no new test at run
time.

**Non-Goals:** saving the marker words in unchecked sections. They cost 2
bytes of stack and one instruction per loop or Select; #1440 and #1441 remove
them.

## Decisions

### 1. Layout or check, by place

`callframes` is renamed to `chklayout` first, a commit of its own without a
change of results.

| Place | Layout (`chklayout`) | Check (`debugga`) |
|---|---|---|
| `pdt` | the type word | |
| `b2doread` | unchecked: `addq.l #2,a3` in place of the call | `datachk` |
| `dofor` | `forset` | `chkstak` |
| `popnext`, `popnext3` | the size removed | `snxtchk` |
| `doselect`, `popselect` | `pcchk`, the size removed | |
| `casechk`, `popselect`, `selwidedrop` | | `casechkw`, `casechkl` |
| `P5SELLO`, `selwidepush`, `selwidedrop` | offset, filler long, size | |
| `doblitz`, `toamode`, `debugmode` | the mode flag, `$D500` | |
| `setint2`, `doend3` | `gosup`, `TRAP #2` and its parameter, `gouse` | |
| `dofunc2`, `endstate`, `droplocals` | see 3 | |

`TRAP #3` at End SetInt is the partner of `TRAP #2` and goes with it.

### 2. SetInt is always prepared

`gosup` leads the CPU's trap vectors to the handler for the routine and
switches the stack check off. A routine in an unchecked section can contain
`RunErrsOn` or call a procedure compiled with checks, and their traps come in
supervisor mode. Deciding by the state at the routine's start would leave the
second case broken. Cost: the two calls per interrupt, in unchecked routines
of a checked program only.

### 3. Procedures decide at their start

`TRAP #4` and `TRAP #5` mark the start and end of a procedure for the
debugger and have to come in pairs. `dofunc2` notes whether it wrote the
first; `endstate` and `droplocals` follow the note instead of `debugga`.

Alternative: by `chklayout`. Rejected: a procedure in an unchecked section
would get traps, and the website recommends such a section for code that
runs in supervisor mode, which cannot take one outside a SetInt routine.

### 4. The statement traps stay with `debugga`

`debugstuff` and `undodebug` are unchanged (the user's decision of
2026-12-20). `Stop` in an unchecked section stays a compile error.

### 5. What still asks `debugga`

Gone through on 2026-12-20 (`grep -n debugga programs/blitz2/src/*.c`):

| Place | What it decides |
|---|---|
| `asmlibs.c` `libkeep`, `handletoks`, `uselib3a`, `handlejsrs` | a library's error check area: the bug #1446 |
| `asmlibs.c` `tokechx` | checks in the stubs of token calls; runs at the end of the compile, where `debugga` is the option again |
| `compile.c` `dopass`, `debugstuff`, `undodebug` | the debugger libraries (the option's value there), the statement traps |
| `eval.c`, `parse.c` | overflow, index, array and current item checks, `chkstak` |
| `libcall.c` | the checks before and after a routine, mode and maximum checks |
| `stmts.c` `popreturn`, `popnext`, `popselect` | the comparison only |
| `tokens1.c` `maxelact`, `getmaxlib`, `b2doread`, `casechk` | checks |
| `tokens2.c` `dogosub`, `doongo`, `doreturn`, `dimwit` | checks |
| `tokens2.c` `dofunc2` | the procedure's records, once at its start |
| `tokens2.c` `dostop` | Stop is refused in an unchecked section |

## Risks / Trade-offs

- [A directive between `debugstuff` and `undodebug` of one statement uses two
  states] → a test with `RunErrsOff : a=1 : RunErrsOn` on one line, with and
  without labels, compared with the same source without directives.
- [Programs that read Data through a label's address] → accepted, not a
  supported use (proposal.md).
- [The CD's libraries] → no routine changes, so the layout fits them; every
  test runs with both library sets.
