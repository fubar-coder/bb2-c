# Proposal

## Why

The debugger module that the release ships, `defaultdbug`, is today
compiled from `archive/sources/dhandler-2.10/dhandler.bb2`
(`cmake/release/defaultdbug.cmake`). That source is a frame: it never
shows the source line (the "dump code" event prints nothing, `d_detoke`
is never called), and `<<`, `>>`, `SHOW ALL|SHOW LEVEL` and
`EVALUATE|EXECUTE` do nothing. The original module of Blitz Basic 2.1
(the CD's `BLITZ2/DEFAULTDBUG`, 32032 bytes; its source
`EXTRAS/LIBSDEV/ACIDLIBSRC/DEFAULTDBUG.BB2` is on the CD too, studied in
task 1.1, not used) has these
functions (manual `BLITZ2_MANUAL`, "The Blitz Debugger", "The Debugger
Gadgets"). The user decided on 2026-12-13 (decisions repository,
`rounds/first-release/decisions.md`, entry "The debugger's dead buttons;
menu glyph colours", follow-up): "Die aktuelle Zeile sollte aber angezeigt
werden. Dann sollten wir vor dem Release einen C-Port des dhandler machen
und die fraglichen Funktionen mit Leben füllen." This change plans that C
port, before the first release.

## What Changes

- A new program `defaultdbug` in C (`programs/defaultdbug/`), built with
  the normal build by m68k-amigaos-gcc, Kickstart 1.3 compatible, without
  a C runtime. It speaks the protocol that `dhandlerlib` and `debuglib`
  offer a debugger module (the handler table, the services `l0`..`l8`)
  and replaces the release's build of `defaultdbug` from `dhandler.bb2`.
  `archive/sources/dhandler-2.10/` stays untouched.
- What the user sees, with the original module of Blitz Basic 2.1 as the
  model (task 1.1, `reports/original-module.md`; the user's answers of
  2026-12-14, design "Answers after task 1.1"): one resizable window
  "Blitz Debugger" with the original's gadgets BRK, STP, SKP, TRC, RUN,
  `<<`, `>>`, EXC, EVL; at a stop, a step, a trace and a runtime error the
  source lines around the statement that runs next (detokenised, the
  statement marked; a taller window shows more of them); `<<` and `>>`
  over a history of the last 1024 executed statements ("AT END OF BUFFER"
  at both ends); EVL and EXC of a typed text in direct mode in a second
  small window, also while the program is stopped; at an error a beep,
  the window's screen in front and the window active; Esc and the close
  gadget end the program. SHOW LEVEL (STEP and TRACE not entering For..Next
  loops, Gosub subroutines and procedures) is built behind a switch until
  the user decides on it.
- A logic core without AmigaOS calls (detokenising with the editor's token
  list, the statement's column, the history, the level test, the text
  layout) with host tests, and emulator tests of the module through TED
  (`teddrive`, A1200) and in the release checks (`memdrv`, A500 with
  Kickstart 1.3 and A1200); `memdrv` and `teddrive` get a step that reads
  the window's text.
- The release target stages the built program; compiling `dhandler.bb2`
  with the port's `blitz2-compiler` stays as a compile test, not as the
  shipped file (design D9).

Not in scope:
- Changes to `debuglib`, `dhandlerlib`, `runerrlib`, the compiler or TED:
  the protocol is used as it is. A finding in them gets its own issue.
- The source file name and a line number (the user, 2026-12-13:
  "Interessant wäre eigentlich mehr als nur die Zeile, sondern auch
  Quelldateiname, Zeilennummer, Zeile (mit Kontext, vor und danach),
  etc... aber das wäre eine Aufgabe für später."); the context lines are
  in scope since the answer "Zu 2: (b)" of 2026-12-14; the design keeps the
  structure open for the rest (design "Later work").
- Breakpoints, a variable list, a debugger for AB3 mode, the CD's module
  as a reference in the tests (its licence is unclear; it is only studied).
- The memory test (`tests/memory`) keeps the CD's `DEFAULTDBUG`.

## Capabilities

### New Capabilities
- `editor/debugger`: the debugger module `blitz2:defaultdbug` of a
  program run from the editor with runtime error checking: its window,
  gadgets and keys, the shown line, stepping, tracing, the history, the
  level, evaluate and execute, the start on Kickstart 1.3.

### Modified Capabilities
(none: `tooling/release-packages` and `testing/release-checks`, which name
the build from `dhandler.bb2`, exist only as deltas of the open change
`first-release`; their texts are changed there, design D10.)

## Impact

- New: `programs/defaultdbug/` (CMakeLists, `src/` with the Amiga part and
  the OS-free core, `tests/host/`), `docs/defaultdbug/` (the protocol,
  the behaviour, the differences to `dhandler.bb2` and the manual).
- Changed: `CMakeLists.txt` (add_subdirectory), `cmake/release.cmake`,
  `cmake/release/defaultdbug.cmake` (becomes the compile test),
  `tests/release/emulator.cmake` and `tests/release/CMakeLists.txt`,
  `tests/memory/memdrv.c` (step `dbgtext`), `tests/ted-ab/amiga/teddrive.c`
  (command `dbgtext`), new tests under `tests/debugger/`,
  `docs/structure.md`, `TODO.md`, the site page
  `compared-with-original/running-blitz2.md`.
- Results (CLAUDE.md rule 3): executables written by the compilers, files
  written by TED, `acidlibs`, `deflibs` and every library file stay
  byte-identical (no `PREV_INTENDED`). The program `defaultdbug` changes
  on purpose: the release ships the C program instead of the compiled
  `dhandler.bb2` (43456 bytes today; the C program is estimated at 8 to
  14 KB, design "Size").
- No original bug is fixed: the original product had these functions; the
  bug-fix workflow of CLAUDE.md rule 4 does not apply (design D12).
- Order: before `first-release` task 6 (release commit); `first-release`
  is revised (design D10, Q5).
