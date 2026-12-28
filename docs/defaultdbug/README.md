# defaultdbug - the debugger module

`blitz2:defaultdbug` is the window "Blitz Debugger" that a program run
from the editor with runtime error checking (the default) opens when it
stops, steps, traces or runs into a runtime error. The source is
`programs/defaultdbug/` (C, no C runtime, Kickstart 1.3 and later); the
behaviour is the spec `editor/debugger` (change `debugger-c-port`), the
model the debugger module of Blitz Basic 2.1 (the CD's
`BLITZ2/DEFAULTDBUG`; what it shows:
`openspec/changes/archive/2026-12-15-debugger-c-port/reports/original-module.md`; no code
of it is used).

## Using it

The window opens at the program's start as the gadget row only, centred
at the top of the front screen (TED brings the Workbench screen to the
front while a program runs). At the first stop, step or trace it grows
once to three source lines, the shown statement in the middle, and the
message line (at most the screen's height, moved up if its bottom would
leave the screen); made taller with its size gadget it shows more lines.

| Gadget | Function |
|---|---|
| BRK | Stops the running or tracing program before its next statement ("***** Interupted *****"). Ctrl-LAlt-C does the same. |
| STP | Step into: runs the shown statement and stops at the next one, also inside a procedure, a Gosub subroutine or a loop. |
| OVR | Step over: runs the shown statement and stops at the next statement on the same or an outer level; a procedure call, a Gosub and a For..Next loop run through. |
| SKP | Passes over the shown statement without running it and stops at the next one. |
| TRC | Runs statement by statement and shows each line, until BRK, RUN, an error or the end. |
| RUN | Lets the program go on. |
| `<<` `>>` | Walk the history of the last 1024 executed statements; a history entry is marked with `>`, the current statement with a block. "AT END OF BUFFER" at both ends. |
| EXC | Asks in a window "Execute..." for a line, which the program runs in direct mode; output and errors on the message line. |
| EVL | Asks in a window "Evaluate..." for an expression, which the program prints in direct mode on the message line ("Can't Create in Direct Mode" for a variable the program does not have). Code of the program that a line of EVL or EXC calls (a Function, a Statement, a `Gosub`) runs in one go: the debugger does not stop in it, BRK does not either, and the program stays stopped where it was, also after a runtime error in that code. A label of a procedure cannot be named in such a line ("Label reference out of context"). |
| Esc, close gadget | End the program; the editor goes on. |

While the pointer is over a gadget, the title shows a short help for it.
A gadget without a function in the situation is disabled (for example STP
while the program runs). At a runtime error the module beeps, brings its
screen to the front and activates its window. EVL and EXC made while the
program is stopped are served at once and it stays stopped; made while it
runs, before its next statement. At a `Stop` the window shows the statement
after the `Stop` (the port's `debuglib` stops before the next statement);
`<<` shows the `Stop`.

A statement of an included file is shown as the editor's `Include` line,
without a mark and with "(in an included file)": the compiler's record
names the line of the editor only.

## How it works

### The protocol

TED loads `blitz2:defaultdbug` with `LoadSeg` at the first compile that
runs a program with the debugger (`programs/blitz2/src/main.c` `loaddbug`,
called from `compile.c`); the seglist is the argument of `dhandlerlib`'s
init (`libs/acidlibs/dhandlerlib.c`), which starts it as the process
"Blitz ][ Debug Proc" with 4096 bytes of stack and `tc_UserData` = the
table `ltable` of the services `l0`..`l8`, and calls the first byte of the
first hunk (`_start`, a `jmp`, checked after every link). The init waits
until the module has called `l2`; the finit calls the module's cleanup
handler and waits until the process has returned.

| n | debuglib (`libs/acidlibs/debuglib.c`) | used for |
|---|---|---|
| 1 | dostop | BRK |
| 2 | dosethandler: a0 = the handler table, d0 = the procedure flag word; returns a0 = the trap registers (d0-d7, a0-a7, the record), a1 = the state block (`oldmode`.w, `flags`), a2 = the editor's token list | the start |
| 4 | doevaluate: a0 = expression | EVL |
| 5 | doexecute: a0 = text | EXC |
| 6 | doquit | Esc, close gadget; the editor's !PANIC! |
| 8 | doskip | SKP |

`l3` (dodetoke) and `l7` (dofindoff) are not used: the module detokenises
with its own bounded routine (`src/core/dbgcore.c`), which knows the
literal pair `$90 cc` (`dodetoke` has no length limit and shows the pair
as "?????").

The handler table: state, super error, user error, wait, eval, cleanup
(entries 6 and 7 zero: no procedure handler). The compiler writes before
every statement `TRAP #1` and an 8-byte record (the editor's line item,
the statement's offset from the item's start, the distance to the next
record; `compile.c` `debugstuff`).

* The **state handler** (assembler, supervisor mode, every statement)
  writes the record into a ring of 1024 entries, then stops when the stop
  word is set, unless a level is set (OVR) and the program's a7 is below
  it.
* The **user** and **super** handlers (a runtime error, `dostop`, "End of
  Program") stop the program and queue the message.
* The **wait handler** (after the flags are served, in the program's
  task): while tracing it queues the line and waits until it is drawn;
  while stopped it queues the line once per stop and waits until STP, OVR,
  TRC, RUN or a flag of `debuglib` (EVL, EXC, SKP, the end), which
  `handleflags` serves before it calls the wait handler again: so a
  request is served while the program stays stopped. It sleeps on
  `SIGF_SINGLE`, which the UI process sends in every pass of its loops
  (at the latest with the timer, every 250 ms) if `exec` still has the
  task among the waiting ones (`!PANIC!` may remove it), not with
  `WaitTOF`: with the Workbench on a graphics card the window then got
  only about one drawing step per frame done (#1422).
* The **eval handler** queues the output of EVL/EXC; the **cleanup**
  handler queues the end.

**!PANIC!** in the editor's window "EXECUTING" (`shared/progrun/progrun.c`
`askend`, #1437) finds the process "Blitz ][ Debug Proc" by its
`tc_UserData` and calls `l6` from the editor's task: the program ends at its
next statement as after Esc, also when it is stopped in the module (the
wait handler wakes on the flag at the next pass of the UI process). The
module is not told that the editor asked: its gadgets stay enabled until
the program has ended. A program that does not reach its next statement
within about two seconds (a blocking call such as `WaitEvent` or
`VWait 500`) is removed by the editor; the editor then calls the cleanup
handler itself and waits until the process has ended (#1431).

The UI process waits on its window, the queue's signal and a timer (the
front screen check, at a stop only). It runs at priority 1, above the
program: otherwise a running program that calls `WaitTOF` in its loop
(`VWait`) slows its drawing down on a graphics card in the same way
(#1422). The window's text model
(`src/dbgmodel.h`) is in `Window->UserData`; the test drivers read it
(`teddrive` `dbgtext`, `memdrv` `dbgtext`).

## Differences

To the original module of Blitz Basic 2.1: the title "Blitz Debugger"
(the original: "Blitz 2 DBUG"); OVR (step over) is new; "AT END OF
BUFFER" also at `>>` past the current statement (the manual's text), the
original shows it only at the oldest end; the help in the title is new;
the module follows the front screen at a stop.

To `archive/sources/dhandler-2.10/dhandler.bb2` (built as the module
before): the gadgets (END STOP RUN STEP TRACE `<<` `>>` SHOW ALL/SHOW LEVEL
EVALUATE/EXECUTE, of which only the first five acted) and the three fixed
window sizes are replaced by the original's gadgets and one resizable
window; the source line, the history, SKP, OVR, EVL and EXC work; Esc ends
the program (`dhandler.bb2` ended only the module).

To the manual (`BLITZ2_MANUAL`, "The Blitz Debugger"): the "Level" toggle
is OVR; at a `Stop` the arrow points to the statement after it and no SKP
is needed to go on.

## Limits

* OVR decides by the stack pointer: a `Select` pushes its value, so OVR at
  a `Select` line also runs its cases without a stop.
* A program blocked in an OS wait (`WaitEvent`) runs no statement: BRK,
  EVL, EXC and the request of !PANIC! wait until it does (!PANIC! removes
  it after about two seconds).
* A program in Blitz mode: the window cannot be used while it runs; at a
  stop `debuglib` switches to Amiga mode first.
* TRC draws every statement: the program runs as fast as the window is drawn.
* The source file name and a line number are not shown (the record has
  neither); a line of an included file is shown as its `Include` line.
