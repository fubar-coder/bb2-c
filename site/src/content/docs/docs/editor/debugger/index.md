---
title: The debugger
description: The window "Blitz Debugger" of a program run from the editor -
  where it stopped, stepping and tracing, the statements that ran before,
  looking at variables with EVL and EXC, and how it differs from the
  debugger of Blitz Basic 2.
sidebar:
  order: 6
---

Before this page you should have run a program from the editor
([Your first program](/docs/introduction/first-program/)).

When you run a program with COMPILE AND RUN and runtime error checking
is on (the default), the debugger watches it. Its window, "Blitz
Debugger", shows where the program is whenever it stops: at a runtime
error, at a `Stop` in the source, or when you stop it yourself. From
there you can run it one statement at a time, look back at the
statements that ran before, print a variable or change it, and let the
program go on or end it.

The debugger is a program of its own, the debugger module
`blitz2:defaultdbug`. blitz2 loads it at the first COMPILE AND RUN with
runtime error checking and keeps it from then on. An executable made
with CREATE EXECUTABLE never uses it: it shows a runtime error in a
requester and ends
([Runtime error checking and the debugger](/docs/how-blitz2-works/editor-and-compiler/#runtime-error-checking-and-the-debugger)).
The BB2 C port has its own module, written in C after the behaviour of
the debugger of Blitz Basic 2.1. It runs on every Amiga from Kickstart
1.3 on. When you build the port yourself, copy the module into the
blitz2 directory as described in
[The debugger module](/docs/introduction/emulator/#the-debugger-module).

## The example

The pictures on this page show the debugger with this program. It fills
an array, stops at `Stop`, adds the values up in a subroutine and then
writes behind the end of the array, which is a runtime error:

```basic
Dim score(5)
For i=1 To 5
  score(i)=i*10
Next
Stop
total=0
Gosub addup
avg=total/5
score(6)=avg
End

.addup
For i=1 To 5
  total=total+score(i)
Next
Return
```

## The window

The window opens when the program starts, centred at the top of the
screen in front. While a program runs from the editor that is the
Workbench screen, because the editor brings it to the front. At first
the window is only a row of gadgets. When the program stops for the
first time, it grows to show the source lines around the statement that
runs next and, at the bottom, a message line, here the message of the
`Stop`:

![The debugger at the Stop, in its first size](small.png)

The line with a filled block in front of it holds the **current
statement**, the one the program runs next. The block stands directly
in front of that statement, so in a line with several statements, such
as `c=a+b:d=c*2`, it marks the right one. The lines around it are the
lines of your source as the editor holds them.

Make the window taller with its size gadget, at the bottom right, and it
shows more of the source, with the current statement in the middle:

![The debugger at the Stop, made taller](stop.png)

At a `Stop` the current statement is the one after the `Stop`, here
`total=0`, so RUN or STP simply goes on from there.

## The gadgets

| Gadget | What it does |
|---|---|
| BRK | Stops the running or tracing program before its next statement. |
| STP | Step into: runs the current statement and stops at the next one, also inside a procedure, a subroutine or a loop. |
| OVR | Step over: runs the current statement and stops at the next statement on the same level. A procedure call, a `Gosub` subroutine or a `For..Next` loop that the statement starts runs through without a stop. |
| SKP | Skips the current statement without running it and stops at the next one. |
| TRC | Trace: runs the program statement by statement and shows each line as it runs, until you press BRK or RUN, or the program runs into an error or ends. |
| RUN | Lets the program go on. |
| `<<` `>>` | Walk back and forward through the statements that ran before ([The history](#the-history)). |
| EXC | Asks for a command and runs it in the program ([EVL and EXC](#evl-and-exc)). |
| EVL | Asks for an expression and shows its value ([EVL and EXC](#evl-and-exc)). |

A gadget that has nothing to do in the situation is shown ghosted and
does nothing: BRK while the program is stopped, STP, OVR, SKP, `<<`
and `>>` while it runs. Ctrl + left Alt + C does the same as BRK.

While the mouse pointer is over a gadget, the window's title says what
the gadget does, as far as the title bar is wide enough:

![The help for OVR in the title bar](help.png)

### Stepping

STP goes into everything: after the `total=0` of the example, a second
STP stops at the first statement of the subroutine:

![After STP into the subroutine](step.png)

OVR at the `For` line runs the whole loop and stops at `Return`; OVR at
`Gosub addup` would have run the whole subroutine and stopped at
`avg=total/5`. On an ordinary statement OVR does the same as STP.

### The history

The debugger keeps the last 1024 statements that the program ran. At a
stop, `<<` goes one statement back and `>>` one forward. The statement
shown from the history is marked with a `>` instead of the block, with
the source around it. In the example, `<<` at the first stop shows the
`Stop`:

![One step back in the history: the Stop](back.png)

At either end of the history, the oldest statement kept and the current
statement, the message line says "AT END OF BUFFER" and the view stays
where it is. Walking through the history changes nothing in the
program: STP, OVR, SKP, TRC and RUN always go on from the current
statement. The history is the quickest way to find out how a program
got to an error, for example from where a subroutine that failed was
called.

## EVL and EXC

EVL and EXC let you look into the program and change it while it is
stopped. Each opens a small window, "Evaluate..." or "Execute...", over
the debugger. Type the text and press Return; the close gadget of the
small window cancels.

![EVL asks for an expression](evaluate.png)

The program itself evaluates or runs the text, in *direct mode*: the
compiler compiles the line as if it were part of the program, with the
program's variables. EVL shows the value on the message line, here the
sum the subroutine computed:

![The value of total on the message line](evl.png)

EXC runs a command, such as `total=0`; any output and any error go to
the message line too. With EXC `i=5` and then EVL `i`
the message line shows `5`. The program stays stopped. EVL or EXC
pressed while the program runs is served before its next statement.

Direct mode has its limits. A variable that the program does not have
cannot be made there: EVL of such a name shows "Can't Create in Direct
Mode". A command from a library that the program does not use shows
"Library not Available in Direct Mode", because that library is not
part of the compiled program.

`SetErr` and `Defer` are refused with "Illegal direct mode command", and `ErrFail` with
"ErrFail outside SetErr". A `ClrErr` in a line does not remove a handler of the
program. When the program has a handler, a runtime error in a line goes to
that handler and not to the message line.

## Runtime errors

When the program runs into a runtime error, the debugger beeps, brings
its screen to the front and activates its window. The message line
shows the error, and the current statement is the one that caused it:

![The runtime error of the example](error.png)

`<<` then shows the statements that led to the error. A program that
has installed an error handler with `SetErr` runs the handler instead,
and the debugger does not stop
([Error handlers: SetErr](/docs/language/program-flow/#error-handlers-seterr)).
When the handler passes the error on and no other handler takes it, the
debugger stops with the message of the error, and the current statement is the
`End SetErr` or `ErrFail` of the handler.

Statements kept back by [`Defer`](/docs/language/defer/#in-the-debugger) have not run
when the debugger stops at an error. If the program goes on, they run at the end of their
block, and a step stops at each of them. If you end the program in the debugger, they do
not run.

## Ending the program

Esc, or the close gadget of the debugger's window, ends the program at
once, and the editor goes on. When the program ends by itself, the
message line says "End of Program", and the window waits for Esc or the
close gadget.

!PANIC! in the editor's requester "EXECUTING" does the same as Esc while
the program runs with the debugger; a program that does not reach its
next statement within about two seconds is removed without cleanup
([!PANIC! in the extensions](/docs/compared-with-original/extensions/#panic-polite-end)).

## Other screens and included files

A program that opens a screen of its own may have it in front when it
stops. At a stop the debugger moves its window to the screen in front,
in the same size, so that it can always be seen.

A statement in a file that the program includes with `Include` is shown
as the `Include` line of your source, with the note "(in an included
file)" and without a mark: the debugger knows only the line of the
editor's source that the statement came from.

## Limits

* The window shows no file name and no line number.
* OVR decides what belongs to the same level by the program's stack. A
  `Select` keeps its value on the stack, so OVR at a `Select` line runs
  all of its cases without a stop.
* A program that waits for an event of the system, for example in
  `WaitEvent`, runs no statement while it waits. BRK, EVL and EXC take
  effect only when it runs its next statement.
* While a program runs in Blitz mode, the window cannot be used. At a
  stop the program is switched back to Amiga mode first.
* TRC draws every statement it runs, which takes about one frame per
  statement: a trace is slow.

## Differences from the original

The debugger of the BB2 C port works like the one of Blitz Basic 2.1:
one window that can be made taller, with the original's gadgets and
messages. A user of the original notices these differences:

* OVR (step over) is new. The manual of Blitz Basic 2 describes a
  "Level" toggle for the same purpose, which the original module does
  not have.
* The help in the title bar is new, and the title is "Blitz Debugger"
  instead of "Blitz 2 DBUG".
* "AT END OF BUFFER" appears at both ends of the history, as the manual
  describes; the original shows it only at the oldest statement.
* At a stop the window moves to the screen in front.
* At a `Stop` the current statement is the one after the `Stop`, and RUN
  goes on directly. The manual describes the arrow at the `Stop`
  itself, which had to be skipped first.
* The manual names STP as the gadget that stops a trace. STP is the
  single step, as in the original module, and BRK stops a trace.

*Parts of this page are based on the Blitz Basic 2 manual by Acid
Software, "The Blitz Debugger".*
