# The CD's debugger module in the emulator (task 1.1)

2026-12-14, a one-off session in Amiberry (`amiga_run`, machine `a1200`,
worktree of `debugger-c-port` at `c5cca75f3`): the port's `blitz2`,
`ted`, `acidlibs` and `deflibs` in `Blitz2:`, and as `blitz2:defaultdbug`
the CD's module `BLITZ2/DEFAULTDBUG` (32032 bytes, Ultimate Blitz Basic
2.1). TED was driven by `teddrive` with commands that address a window by
its title on any screen (`win`, `wgad`, `wstr`, `wkey`, `wclose`,
`wsize`, `wdump`; added for this task and for task 2.7). The screen dumps
are converted to the pictures in `original-module/` (the window only).
Nothing of the module, its code or its bytes, is in the repository; the
session's files stay local.

The program typed into TED and run with COMPILE AND RUN (runtime error
checking on, the default):

```
Stop
a=1
Gosub sb
For i=1 To 3
b=b+i
Next
c=a+b:d=c*2
Dim x(5)
j=10
x(j)=1
End
.sb
d=4:e=5
Return
```

## A source of the module on the CD

The CD holds the source of this module:
`EXTRAS/LIBSDEV/ACIDLIBSRC/DEFAULTDBUG.BB2` (10670 bytes; a long comment
by its author on the protocol: "OK, here's the source code to the Blitz2
default debugger"). Everything the session shows agrees with it, and so
do the facts the planning read from the binary (six handlers, a ring of
4096 bytes written by the state handler, the calls of `l1`..`l8`). The
proposal's "(the CD's `BLITZ2/DEFAULTDBUG`, 32032 bytes, no source)" is
therefore not right. The source was read to understand the behaviour;
nothing of it is taken over (its licence is the CD's, unclear). Lines below
named "source" are read from it.

## Where the window is

TED brings the Workbench screen to the front when it runs a program (its
`openio`, `WBenchToFront`), so the module's window opens on the Workbench
screen, not on TED's (the same holds for `dhandler.bb2` and for the C
module: the front screen). It is one window "Blitz 2 DBUG", 258 pixels
wide, centred at the top (y 16), with drag bar, depth, size and close
gadget. At the program's start it is only the gadget row (25 high,
source); at the first output it grows to 41 pixels: the gadget row, one
source line and one message line.

## The gadgets and keys

| Gadget (ID) | What it does | Picture |
|---|---|---|
| — (at `Stop`) | The line of the **next** statement (`a=1`), the statement marked by an inverse block in front of it; the message line "***** Interupted *****" | `stop.png` |
| BRK (1) | Stop a running program (`dostop`, source; only when not stopped) | — |
| STP (2) | **Step** (not "stop"): runs the shown statement and shows the next: `Gosub sb`, then `d=4:e=5` (inside the subroutine), then `e=5` marked in the same line | `step1.png`..`step3.png` |
| SKP (3) | Skips the shown statement and stays stopped: at `e=5` it shows `Return` next | `skip.png` |
| TRC (4) | Traces: runs statement by statement, showing each line; here up to the runtime error | `trace.png` |
| RUN (5) | Goes on; here up to the runtime error, which shows "Array Subscript out of Range" and the line `x(j)=1` marked | `run2.png` |
| << (6) | One statement back in the history, marked with a hollow `>` instead of the block: from `a=1` back to `Stop`; once more (nothing older): "At end of buffer" on the message line (and a DisplayBeep, source) | `back1.png`, `back2.png` |
| >> (7) | One statement forward; at the stop's statement it shows it as current again (`a=1` with the block); further `>>` change nothing, no message | `fwd1.png`, `fwd3.png` |
| EXC (8) | A second window "Execute..." with a string gadget over the first; Return runs the text in direct mode; `a=7` gives no output | — |
| EVL (9) | The same window as "Evaluate..."; the result on the message line: `a` gives `1`, after EXECUTE `a=7` it gives `7`, `zz` gives "Can't Create in Direct Mode"; the program stays stopped | `evlwin.png`, `evl.png`, `exc.png`, `evlerr.png` |
| Esc | Ends the program (`doquit`), back to the idle editor | — |
| close gadget | The same as Esc | — |
| Cursor up/down | Scroll the shown source lines (source) | — |

After the runtime error `<<` shows `j=10`, the statement before
(`eback1.png`).

There is **no level toggle**: no gadget, nothing in the source. The
manual's "Level" (BLITZ2_MANUAL, "The Debugger Gadgets") does not exist
in this module.

## The larger window

A second session made the window 90 pixels taller with its size gadget
(`wsize 0 90`, Intuition's `SizeWindow`, which sends the module its
`NEWSIZE`):

* `big.png`: at the `Stop` the window shows the **source lines around
  the current one**, the current line (`a=1`, block mark) in the middle,
  `Stop` above it and the lines below it to `Dim x(5)`; the message line
  at the bottom.
* `bigstep.png`: after two STP the current line `d=4:e=5` of the
  subroutine in the middle, the program's lines around it (`Dim x(5)` ..
  `Return`).
* `bigback.png`: after three `<<` (back to the oldest statement, the
  `Stop`) the listing is centred on `Stop`, marked with the hollow `>`.

So the larger window is a view of the source around the shown statement,
for the current statement and for a history entry alike; the program flow
is followed with `<<`/`>>` and STEP/TRACE, one statement at a time. A
RAWKEY cursor up (`wkey 4c`) moved nothing visible in this session (the
source reads it through `Inkey$` as character 28; not followed further).

## Differences to the spec and design of this change

1. **The big window's content (Q1).** The original shows, when the window
   is made larger, the neighbouring source lines from the editor's list,
   the current line in the middle (source `prtcode2`: `next`/`prev` of the
   line item), not a list of executed statements. The history is walked
   only with `<<`/`>>`, one statement at a time, in the same place. The
   user's answer Q1 (a) was given because it is documented that way; the
   manual's "by making the debugger window larger more of the program can
   be viewed" and "by increasing the size of the debugger window program
   flow can be viewed" describe what the original does with option (b).
2. **"AT END OF BUFFER".** The original writes "At end of buffer" when
   `<<` finds nothing older (the oldest end of the ring), and `>>` past the
   stop's statement just stays there without a message. The spec ("`>>`
   past the current statement SHALL show AT END OF BUFFER") follows the
   manual ("attempting to step past where the program was stopped will
   produce a AT END OF BUFFER error"), which the original does not do.
3. **SHOW LEVEL.** The original has no level; the spec's SHOW LEVEL (from
   `dhandler.bb2`'s gadget row and the manual) is new behaviour, not a
   port of the original's (design D6 assumed the original might have it).
4. **The gadgets and the close gadget (Q2).** The original: BRK STP SKP
   TRC RUN << >> EXC EVL in one resizable window "Blitz 2 DBUG"; STP is
   STEP; the close gadget ends the program like Esc. The user chose (a),
   `dhandler.bb2`'s gadgets plus SKIP, the close gadget changing the size
   (three windows, "Blitz Debugger"); no difference to the decision, only
   noted.
5. **EVALUATE/EXECUTE input.** The original asks in a second window
   ("Evaluate..."/"Execute...") after the gadget; `dhandler.bb2` and the
   spec have a string gadget in the row with a toggle. As decided (Q2).
6. **At an error** the original beeps (DisplayBeep), brings its screen to
   the front and activates its window (source `goterr`); the spec says
   nothing about it.
7. **The line at `Stop` (Q3).** The original with the port's `debuglib`
   shows the next statement, and `<<` the `Stop`: as Q3 (a).

No difference to the spec: EVALUATE and EXECUTE while stopped are served
at once and the program stays stopped (the original releases its wait
loop once per request, the design's D3 does the same with the flag test);
"Can't Create in Direct Mode" for an unknown variable; SKIP stays stopped
at the next statement; TRACE shows each line.
