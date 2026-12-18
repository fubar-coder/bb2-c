# Design

## Context

- `progrun_run` (`shared/progrun/progrun.c`) starts the program as its own
  process and waits on `panicmask` for the end (`runended`) or a PANIC click
  (`panicvar`, set by the stop exception, `stopexc.c`). The host decides with
  `run_panic()` whether the click was the real !PANIC!; then `progrun_run`
  removes the process (`keepmem`, `RemTask`, the TRAP #15 vector,
  `removeints`, `enddebug`).
- With the debugger, dhandlerlib's process "Blitz ][ Debug Proc" exists;
  `debugproc` finds it by its `tc_UserData` (dhandlerlib's `ltable`) and the
  handler table behind it. `ltable[6]` is dhandlerlib's `l6` = `jsr doquit`
  (`libs/acidlibs/dhandlerlib.c:149-170`); `doquit`
  (`libs/acidlibs/debuglib.c:750-754`) only sets bit 7 of debuglib's
  `flags`, callable from any task (the VBlank server calls its sibling
  `dostop`). The program serves the flag in its own task at its next
  statement (`TRAP #1`, `handleflags`, exitslib's `endjmp`): all finits
  run, as for Esc in the debugger window.
- A program stopped in the port's debug module sleeps in the module's wait
  handler, which returns on any debuglib flag and wakes at least every
  250 ms (`programs/defaultdbug/src/main.c:308-366`). The CD's module does
  not look at the flags there.
- The window "EXECUTING" is the host's: TED's `programs/ted/src/compui/
  stopreq.c` (its text written into the requester at line 72), the headless
  editor's `shared/edstub/run.c`.
- The trial (`~/.local/share/bb2-c-work/decisions/tasks/panic-polite-trial.md`,
  patches in `panic-polite-trial-data/`) measured 0.1-0.35 s for the polite
  end and found that the debugger's process ends 2-3 ticks before the
  program's: removing the program then, in its finits, froze the machine at
  the next run.

## Goals / Non-Goals

**Goals:** the behaviour of the spec delta, with no change of any library,
the debug module or a result (rule 3).

**Non-Goals:** a clean end without the debugger; telling the debug module;
ending a program inside a statement that does not return.

## Decisions

1. **Ask through `ltable[6]`, from the editor's task.** `progrun_run` calls
   `l6` with `run_call` after `run_panic()` confirmed the click, when
   `debugproc` finds the debugger's process. Alternatives: a Signal to the
   program (it reaches no statement boundary, no finits) and dhandlerlib's
   finit from the editor (rejected in #1431's analysis: memlib's lists may be
   half changed) — both not taken.
2. **"Begun to end" = the debugger's process is gone.** dhandlerlib's finit
   ends it as one of the first finits; the editor sees it with `debugproc`.
   The editor looks for it when the timer is done: when the process is
   gone, the editor waits for `runended` without a limit (user decision:
   "Weiter warten"); a further !PANIC! still forces the hard end.
   Alternative (c) of the trial, a library change so the editor sees the
   request taken, not taken (changed library files; not needed with this
   signal).
3. **The wait is a timer request** of timer.device (`UNIT_VBLANK`, also on
   Kickstart 1.3), 2 s, whose reply port is built by hand on the signal bit
   of `panicmask` (no `CreateMsgPort` on 1.3, no further signal bit). The
   end of the program, a click and the timer then all wake the same
   `Wait(panicmask)`; after waking: `runended` → done; `panicvar` →
   `run_panic()`; the timer done (`CheckIO`) → the limit. A request still
   out is ended with `AbortIO`/`WaitIO` before the hard end and after a
   polite end. The program is asked once (`doquit` only sets a flag, which
   stays set). Alternative: steps of `Delay(2)` as in the trial — polls 25
   times a second and its count of steps is not time (50 steps took 2.5 s
   on the A1200); not taken.
4. **A second click forces the hard end.** The stop exception stays on
   during the wait and sets `panicvar` on any message of the window (a
   key, the window activated, a gadget); a set `panicvar` is cleared and
   `run_panic()` reads the messages as in the normal wait. Only when it
   reports the !PANIC! gadget does the wait end and go to the hard end;
   any other message lets the wait go on.
5. **The waiting text is the host's**: a new host call `run_waiting()`
   (progrun.h) before the wait. TED writes a text of the same length as
   "EXECUTING" into its requester (proposed `QUITTING!`; the requester's
   layout is fixed at 9 characters); the headless editor prints a line.
   With `CloseEd` there is no window and no !PANIC!, nothing changes.
6. **After a polite end** `progrun_run` goes on as after a normal end of the
   program (`runended`): the hard-end steps (`keepmem`, `RemTask`, the
   vector, `removeints`, `enddebug`) do not run.
7. **Tests keep the hard path.** `debugger_panic` and `debugger_panicstop`
   would now end politely. `debugger_panic`'s program blocks in one
   statement (`VWait 500` in its loop), so it gets the hard end after the
   wait. A stopped program in the port's module always ends politely, so
   `debugger_panicstop` clicks !PANIC! twice (the second click forces the
   hard end at once). Both keep their checks of #1431, #1433, #1434 and
   #1436. New sessions cover each scenario of the spec delta.

## Risks / Trade-offs

- [A program that has begun to end and hangs in its finits] → the editor
  waits without limit; a further !PANIC! removes it (decision 2, the user's
  choice).
- [A request taken after the limit, just before the hard end] → small window
  of the trial's race remains; the step looks at the debugger's process
  right before the removal, inside `Forbid`, and goes on waiting when it is
  gone.
- [`ltable[6]` taken on trust] → as `enddebug` already does with the
  handler table; `debugproc`'s checks (process in the program's block, the
  `move.l a0,handler` word) stay.
- [The size] → about 150 bytes of `ted`; the reference values of
  `memory_a500` are lowered in the implementing commit.
- [Kickstart 1.3 / the CD's debug module] → covered by one session each.

## Migration Plan

None; the editor's behaviour changes with the build. Rollback is the revert
of the implementing commit.
