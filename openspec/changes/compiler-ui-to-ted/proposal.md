# Proposal

## Why

The compiler library still contains user interface: eight requesters, the
COMPILER menu, the file name questions, the STOP/PANIC window and the
error display, which it lets the editor show through the services of
`b2host.h`. The user's principle (2026-12-06, #1278) is that the compiler
never outputs anything itself and holds no UI and nothing only the UI
needs. On 2026-12-15 the user decided to start with this move, ahead of
the plan to put the compiler into an AmigaOS `.library`: "Wir beginnen mit
dem Verschieben aller UI-Elemente von blitz2 nach TED." Without UI in the
compiler, most of the callbacks such a library would need go away.

## What Changes

- All requesters of the compiler move to TED, with their Intuition
  structures and their input loops: compiler options, runtime options,
  CLI argument, NEWTYPES, calculator, version, "Not Enough Object
  Memory", STOP/PANIC.
- The compiler's options become a data structure. Today the `Flags` of the
  option gadgets and the `LongInt` of the string gadgets are the storage
  the code generator reads.
- The three file requester questions (executable, resident, debug module)
  are asked by TED; the compiler gets the name.
- The COMPILER menu (texts and dispatch) moves to TED. `b2_menu(item)` is
  replaced by one call per action: compile, write the executable, write a
  resident, reload the libraries, evaluate an expression, list the
  NEWTYPES.
- Starting the compiled program moves to TED (the user, 2026-12-15): the
  process, its environment, PANIC, the debug module. The compiler only
  describes the program it has compiled: address, length, entry and what
  the source asked for (`CloseEd`, `NoCli`).
- Direct mode is split (the user, 2026-12-15: "Direct Mode betrachte ich
  als Compiler-Service"): TED takes the debugger's trap, the compiler
  offers a call that compiles one line for the running program.
- Errors, warnings, progress and the phases of a compile are reported to
  the host as data; the host decides how to show them.
- The services of `b2host.h` that take Intuition structures or return
  screens and windows are removed.
- `blitz2-compiler` and the headless editor of the tests use the new calls
  and no longer contain the requesters.
- A build check refuses a compiler library that refers to Intuition or
  graphics.library.
- Look and behaviour of every dialog, of running a program and of direct mode, the `.xtra` files and every compiled
  result stay as they are.

Not in scope: the `.library` itself, compiler instances (#1277), a table of
callbacks in place of the linker's binding, any change of a dialog.

## Capabilities

### New Capabilities
- `compiler/host-interface`: what the compiler library leaves to the
  program that uses it: no UI of its own, settings as data, messages,
  stop and memory decisions through the host, running the compiled
  program, direct mode as a service.

### Modified Capabilities

None. The dialogs, the warnings setting, the progress bar and the start
behave as their specs say today.

## Impact

- `programs/blitz2/src/`: `data.c`, `main.c`, `compile.c`, `stmts.c`,
  `parse.c` (UI out), the option reads in `asmlibs.c`, `eval.c`,
  `libcall.c`, `parse.c`; `b2api.h`, `b2host.h`.
- `programs/ted/src/`: new files for the dialogs and the COMPILER menu;
  `host.c`, `edit.c`, `main.c`, the exception stub of STOP/PANIC.
- `shared/progrun/` (new): starting a compiled program, used by TED and by
  the headless editor of the tests; not part of `blitz2-compiler`.
- `shared/edstub/`, `tests/corpus/amiga/tedstub.c`: the headless editor.
  The original compilers' interface (`tedstub`, `comdata.c`) stays.
- Tests: new TED scripts for the dialogs no script drives today; the test
  of #8 moves from the headless program to TED.
- Docs: `docs/architecture.md` (1.2, 3), `docs/structure.md`,
  `docs/blitz2/deviations.md` (places named there), `tests/README.md`.
- Results: no executable, `.xtra` or library file changes. The programs
  `ted`, `blitz2-compiler` and `tedstub-c` change.
