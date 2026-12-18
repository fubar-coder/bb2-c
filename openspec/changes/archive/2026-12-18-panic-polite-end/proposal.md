# Proposal

## Why

!PANIC! in the window "EXECUTING" removes the program's process at once, as
the original does (#24, not fixed on purpose): nothing the program opened is
closed, so its screens and windows stay, its files stay locked and its memory
stays allocated. With runtime error checking the debugger library can end a
program cleanly at its next statement (Esc or the close gadget of the
debugger window do it); !PANIC! can use the same way first. Issue #1437.

A trial showed that it works (report and data:
`~/.local/share/bb2-c-work/decisions/tasks/panic-polite-trial.md`).

## Decisions of the user

In `~/.local/share/bb2-c-work/decisions/rounds/compiler-editor-separation/decisions.md`:

1. Entry "2026-12-16 !PANIC!: the hard end made safe, then a polite one":
   !PANIC! first asks the program to end (debuglib's doquit, so with runtime
   error checking), waits about two seconds and only then removes it; its
   own issue, beginning with a short trial.
2. Entry "2026-12-18 !PANIC!: the polite end after the trial":
   - a program that has begun to end is not removed when the two seconds are
     over: "Weiter warten (Empfohlen)" (a further !PANIC! click forces the
     hard end);
   - the editor shows that it waits: "Ja, kurz anzeigen (Empfohlen)";
   - the debug module is not told: "Nein (Empfohlen)";
   - with the CD's debug module a stopped program gets the hard end after
     the wait: "Ja, so lassen (Empfohlen)".
3. Follow-up of the entry "2026-12-17 memory_a500 after the hard end of
   !PANIC!": the change goes through OpenSpec ("OpenSpec-Change
   (Empfohlen)").

## What Changes

- **!PANIC! with the debugger**: the editor asks the program to end; the
  program ends at its next statement as after Esc in the debugger window,
  running its normal end (its screens, windows and files closed, its memory
  freed). The editor goes on as after a normal end of the program.
- **The wait**: about two seconds, measured as time. While it waits, the
  editor shows that it waits for the program's end. A further !PANIC! during
  the wait removes the program at once.
- **The limit**: a program that has not begun to end within the wait (it
  sits in one statement that does not return, such as `WaitEvent` without an
  event or a long `VWait`) is removed as now. A program that has begun to
  end is not removed when the limit is over; the editor waits for its end.
- **Without the debugger** (no runtime error checking): !PANIC! removes the
  program at once, as now.
- **The CD's debug module**: a running program ends politely; a program
  stopped in that module does not notice the request and is removed after
  the wait.
- **Results** (rule 3): none change. No library, no debug module, no
  executable the compiler writes, no file TED writes. The program `ted`
  grows by 532 bytes, `tedstub-c` (shared/progrun) by about 590 (design.md,
  "Findings of the implementation"); the reference values of `memory_a500`
  are lowered in the implementing commit, named there.
- **Tests**: new `tests/debugger` sessions for the polite end; the programs
  of `debugger_panic` and `debugger_panicstop` block in one statement, so
  they keep testing the hard end (#1431, #1433, #1434, #1436).
- **Docs**: `docs/architecture.md` 3.8, `docs/defaultdbug/README.md`,
  `docs/blitz2/extensions.md` (an extension of the port), the #24 comment in
  `shared/progrun/progrun.c`; the site's editor/debugger page and its
  extensions list.

## Not in scope

- A clean end without runtime error checking (#24 stays).
- A change of debuglib, dhandlerlib or the debug module (the module is not
  told; decision 2).
- Ending a program that sits in a statement that does not return (the hard
  end after the wait stays).

## Capabilities

### New Capabilities

(none)

### Modified Capabilities

- `compiler/host-interface`: the requirement "The host runs the compiled
  program": !PANIC! leaves the list of what behaves as before and refers to
  a new requirement "PANIC ends a running program" with four scenarios.

## Impact

- `shared/progrun/progrun.c`, `shared/progrun/runglue.c` (the call into the
  debugger's service table), the requester text of the run (`run_show` /
  TED's and tedstub's host side).
- `tests/debugger/` (programs, teddrive scripts, CMakeLists), possibly
  `tests/debugger/ks13.cmake` and `tests/memory/memdrv.c` (pressing the
  untitled requester on Kickstart 1.3), `tests/memory/budgets.txt`.
- Docs and site as listed above.
