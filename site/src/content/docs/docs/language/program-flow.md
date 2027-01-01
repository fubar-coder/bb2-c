---
title: Program flow
description: If, While, Repeat, For and Select, Goto and Gosub with labels,
  leaving a loop with Pop, waiting with MouseWait and VWait, ending a program,
  interrupts, error handlers and Defer.
sidebar:
  order: 4
---

Before this page you should know how expressions give truth values
([Expressions and operators](/docs/language/expressions/#truth-values)).

A program runs from its first line to its last, statement after
statement. The statements on this page change that order: they decide,
repeat and jump. Each of them takes a condition or a value in the form of
an expression; a condition is true when its value is not 0.

## If

`If` has two forms. With `Then`, the rest of the line is the part that
runs when the condition is true, all its statements up to the end of the
line or up to an `Else`:

```basic
If a=5 Then NPrint "five" : b=1           ; both only if a=5
If a=5 Then NPrint "five" Else NPrint "not five"
```

Without `Then`, the part reaches to the next `EndIf` (also written `End
If`), and an `Else` between them starts the part for a false condition:

```basic
If a=5
  NPrint "five"
Else
  NPrint "not five"
EndIf
```

The block form also works on one line, with colons:
`If a=5 : NPrint "five" : EndIf`. An `If` without its `EndIf` is the
compile error "If Without End If". There is no `ElseIf`: put another `If`
into the `Else` part.

## Loops

**While** repeats its part as long as the condition is true, and tests it
first, so the part may not run at all. The part ends with `Wend`, also
written `End While`:

```basic
While a<20
  NPrint a
  a+1
Wend
```

**Repeat** runs its part first and tests afterwards: `Until` ends the loop
when its condition is true, `Forever` never ends it. A `Repeat` part
always runs at least once.

```basic
Repeat
  a+1
Until a>=20
```

**For** counts a variable from a start value to an end value, by 1 or by
the value after `Step`:

```basic
For i=1 To 10 : NPrint i : Next
For i=10 To 1 Step -1 : NPrint i : Next
For x.q=0 To 1 Step 0.25 : NPrint x : Next
```

The end value and the step are computed once, when the loop starts; a
change of a variable in them does not change the loop. The test comes
before each pass, so `For i=3 To 1` does not run at all. After the loop,
the variable holds the first value that failed the test (11 after `For
i=1 To 10`). The variable can be of any number type, not a string.

`Next` ends the innermost loop; with the name of its variable,
`Next i`, the compiler checks that it is the right one, and `Next j,i`
ends two loops at once. Two nested loops over the same variable are the
compile error "Duplicate For...Next Error".
How a running program finds a `Next` without its loop is explained in
[The lists of Gosubs and For loops](/docs/blitz2-internals/gosub-and-loop-lists/).

## Select

`Select` computes a value once, and each `Case` after it compares it with
its own value. The part of the first `Case` that is equal runs, up to the
next `Case`, `Default` or `End Select`, and the program goes on after
`End Select`. The part after `Default` runs when no `Case` was equal:

```basic
Select key
  Case 1
    NPrint "one"
  Case 2
    NPrint "two"
  Default
    NPrint "something else"
End Select
```

A `Case` takes one value, which may be an expression (`Case n+1`); a list
of values, such as `Case 1,2`, is the compile error "Garbage at End of
Line". The values are compared exactly, also when they have different types:
with a Word in `Select`, `Case 3.5` is never equal. Strings can be selected as
well (`Select a$` with `Case "yes"`).

Only the first `Case` that is equal runs its part, even if a later one has
the same value. A `Case` without a part does nothing, and the program goes on
after `End Select`. It does not share the part of the next `Case`, as it would
in C:

```basic
Select key
  Case 1                ; with 1 nothing is printed
  Case 2
    NPrint "two"
End Select
```

To use one part for several values, make it a Statement that each `Case`
calls, or use `If key=1 OR key=2`.

### Default is the last part

`Default` must stand behind all the `Case`s of its `Select`. A `Case` behind
it is the compile error "Case behind Default", a second `Default` is
"Second Default in Select":

```basic
Select x
  Case 1
    NPrint "one"
  Default
    NPrint "default"
  Case 2                ; "Case behind Default"
    NPrint "two"
End Select
```

The original Blitz Basic 2 accepted this source, but `Case 2` was not an
ordinary `Case` there. When no `Case` in front of `Default` was equal, the
part after `Default` ran first, and only then came the comparison with 2. So
`Case 2` shared the part after `Default`: with 2 the program printed
"default" and "two", with any other value without a `Case` only "default".
The source does not show this, so the compiler refuses it.

If `Case 2` was never meant to run the part after `Default`, move
`Default` with its part to the end. If it was, there are two ways to write
the program.

**A second Select inside Default.** The shared part comes first, then a
`Select` with the `Case`s that stood behind `Default`:

```blitzbasic
For x=1 To 3
  Select x
    Case 1
      NPrint "one"
    Default
      NPrint "default"
      Select x
        Case 2
          NPrint "two"
      End Select
  End Select
Next
End
```

With 1 it prints "one", with 2 "default" and "two", and with 3 only
"default". The inner `Select` computes its value again. So this
works as it stands only when the shared part does not change the value, and
when computing it a second time does nothing else, as a Function that reads
the next key would. Otherwise save the value in a variable first, and use
that variable in both:

```blitzbasic
x=2
v=x
Select v
  Case 1
    NPrint "one"
  Default
    x=0
    NPrint "default"
    Select v
      Case 2
        NPrint "two"
    End Select
End Select
End
```

**The shared part as a Statement.** Every `Case` that needs the part calls
it, and so does `Default`:

```blitzbasic
Statement other{}
  NPrint "default"
End Statement

For x=1 To 3
  Select x
    Case 1
      NPrint "one"
    Case 2
      other{}
      NPrint "two"
    Default
      other{}
  End Select
Next
End
```

It prints the same as the first program. All `Case`s stay in one `Select`,
and the value is computed once. A Statement has variables of its own: give it
the values it needs as parameters, or name the variables of the main program
with `Shared` ([Procedures](/docs/language/procedures/)).

### Case and other blocks

A `Case` or `Default` belongs directly into its `Select`. Inside an `If`,
`While`, `Repeat`, `For` or `SetErr` that began behind the `Select` and has
not ended yet, it is the compile error "Case inside another block":

```basic
Select x
  If a
    Case 1              ; "Case inside another block"
      NPrint "one"
  End If
  Case 2
    NPrint "two"
End Select
```

With `a=0` the program would jump over the `If` part, and over the comparison
in it. Put the condition into the part of the `Case` instead:

```basic
Select x
  Case 1
    If a Then NPrint "one"
  Case 2
    NPrint "two"
End Select
```

This differs in one point: with `x=1` and `a=0` nothing runs, not even
`Default`. When `Default` should run then, call its part there too, as a
Statement.

The line of an `If … Then` is such a block up to its end, so the next
`Case` needs a line of its own. Blocks that end before the next `Case`
are allowed, and so is a whole `Select` inside a block.

### Code in front of the first Case

Statements between `Select` and its first `Case` always run, whatever value
is selected. `Select` has computed its value before them, so they can change
the variable without changing which `Case` is equal:

```blitzbasic
x=1
Select x
  NPrint "always"
  x=2
  Case 1
    NPrint "one"
  Case 2
    NPrint "two"
End Select
End
```

It prints "always" and "one". The same statements in front of the `Select` do
the same and are easier to read, if they do not change the value.

Only while this code runs does `Select` keep its value on the stack. To leave
the `Select` from there with `Goto` or `Return`, write `Pop Select` first:

```blitzbasic
x=1 : ready=0
Select x
  If ready=0 Then Pop Select : Goto later
  Case 1
    NPrint "one"
End Select
later:
NPrint "later"
End
```

### Leaving a Select

The part of a `Case` or of `Default` can be left with `Goto` or `Return`, and
nothing else is needed:

```blitzbasic
For n=1 To 3
  Select n
    Case 2
      NPrint "two"
      Goto goon
  End Select
  NPrint "not two"
goon:
Next
End
```

`Pop Select` is allowed there; it only ends an
[error handler](#how-long-a-handler-applies) of the `Case` and runs its
[`Defer`s](#cleaning-up-defer). A program that also has to
compile with the original Blitz Basic 2 still needs it in front of every such
`Goto` and `Return`: the original keeps the value on the stack until `End
Select`.

## Labels, Goto and Gosub

`Goto label` jumps to a label and goes on from there.
`Gosub label` jumps the same way but remembers where it came from; a
`Return` there goes back to the statement after the `Gosub`. The part
between the label and its `Return` is called a subroutine:

```basic
Gosub message
Gosub message
End

message:
  NPrint "Hello"
  Return
```

How labels are written is on the page
[The language](/docs/language/#a-program-line-by-line).
A label can be used before it is defined, further down the source.

`On n Goto a,b,c` and `On n Gosub a,b,c` jump to the first label when the
value is 1, to the second when it is 2, and so on. With a value below 1 or
above the number of labels, the program goes on after the `On` statement
without a jump.

How a program with runtime error checking keeps track of its active
`Gosub`s is explained in
[The lists of Gosubs and For loops](/docs/blitz2-internals/gosub-and-loop-lists/#why-the-lists-exist).

## Leaving a loop: Pop

A `Gosub` and a `For` loop keep data on the stack until their `Return` or
`Next`. A program that leaves one of them with a `Goto` first removes that
data with `Pop`:

```basic
For i=1 To 100
  If a(i)=0 Then Pop For : Goto found
Next
found:
```

Each `Pop For` removes one loop, the innermost first. To leave two
nested loops, write it twice:

```basic
For y=0 To 9
  For x=0 To 9
    If map(x,y)=0 Then Pop For : Pop For : Goto empty
  Next
Next
empty:
```

`Pop Gosub` is needed in the same way. `Pop Select` is needed only in
[code in front of the first Case](#code-in-front-of-the-first-case). `Pop If`,
`Pop While` and `Pop Repeat` are accepted as well, but are not needed: these
statements keep nothing on the stack. They only end an
[error handler](#how-long-a-handler-applies) of their block and run its
[`Defer`s](#cleaning-up-defer), which the `Goto` does too.

`Pop For` only removes the loop's data; it does not jump. A `Goto`, a
`Return` or an `End` has to follow in the same block. Without one, the
program goes on inside a loop that is gone.

A `Goto` into the loop around, for example to its `Next`, leaves the inner
loop and needs a `Pop For` too:

```basic
For y=0 To 9
  For x=0 To 9
    If map(x,y)=0 Then Pop For : Goto nextrow
  Next
nextrow:
Next
```

Without the `Pop For`, a program with runtime error checking can stop at
the outer `Next` with "Next without For";
[What the check finds, and what it misses](/docs/blitz2-internals/gosub-and-loop-lists/#what-the-check-finds-and-what-it-misses)
shows why.

### A missing Pop For

A program with a [`Defer`](#cleaning-up-defer), or with a
[`SetErr`](#error-handlers-seterr) that is not empty, needs its loops to end properly.
In such a program the compiler adds the `Pop For` itself when it is missing in front of
a `Goto`:

```basic
SetErr
  Goto failed
End SetErr
For i=1 To n
  If a(i)=0 Then Goto found    ; the compiler adds the Pop For, and warns
Next
```

It does this for each loop the `Goto` leaves, in the whole program. blitz2-compiler
[warns](/docs/how-blitz2-works/editor-and-compiler/#loop-warnings) about the line, since
the source is clearer with a `Pop For` of its own. Two things are different in such a
program:

* It must not jump back into the loop, because the loop is over.
* An `On … Goto` still needs care. The compiler cannot add a `Pop For` there and only
  warns. Use an `If` with `Pop For` and `Goto` for a label outside the loop.

In a program without a `Defer` and a `SetErr` a `Goto` leaves the stack as it is.

### Jumps between loops

Three rules hold for `Goto` and `On … Goto`:

* A jump from one `For` loop into another is the compile error "Goto from
  one For loop into another".
* All labels of an `On … Goto` must lie inside the same number of `For`
  loops. Otherwise the compiler reports "On..Goto to different For depths".
* A jump into a loop from outside is allowed, but only works when that
  loop is still running: when the program left it with `Goto` and without
  `Pop For`. In a program with a `Defer` or a `SetErr` it never works, because
  there the loop [has ended](#a-missing-pop-for).

[Jumps between For loops](/docs/compared-with-original/language/#jumps-between-loops)
shows how to change a source with one of the errors. `Gosub` may call a
label in any loop. blitz2-compiler
[warns](/docs/how-blitz2-works/editor-and-compiler/#loop-warnings) about a jump
into a loop, about a missing `Pop For` and about a `Pop For` without a jump
behind it.

## Ending a program

`End` ends the program, at its last line or anywhere in it. The program
returns to the editor when it was run from there, and to the Shell or the
Workbench as an executable; the libraries clean up in either case
([Libraries in a compiled program](/docs/libraries/in-a-program/)), after the
statements of every [`Defer`](#cleaning-up-defer) that still waits.
The word `End` is also the first half of the endings `End If`,
`End While`, `End Select`, `End Statement`, `End Function`,
`End NEWTYPE`, `End Macro`, `End SetInt` and `End SetErr`.

`Stop` interrupts the program in the debugger, as a breakpoint; it needs
runtime error checking, without it the compiler reports "Debugger must
be enabled for STOP" ([Runtime error checking and the debugger](/docs/how-blitz2-works/editor-and-compiler/#runtime-error-checking-and-the-debugger)).
A program stopped this way is continued from the debugger
([The debugger](/docs/editor/debugger/)). `Cont` is a
word the editor knows, but the compiler refuses it everywhere with "Cont
not Currently Available".

## Waiting: MouseWait and VWait

`MouseWait` waits until the left mouse button is pressed; if it is
already held down, the program goes straight on. It checks the button
again and again and keeps the processor busy all the time, so other
programs run slowly while it waits. It is meant for tests, to look at
the output before the program ends.

`VWait` waits for the next vertical blank, the moment between two frames
of the display; `VWait n` waits for n of them. It is used to change the
display in step with the picture, for smooth animation. `VWait 0` is not
a short wait: it waits for 65536 frames, more than 20 minutes; with
runtime error checking it is the error "Can't VWait 0 Frames!".

## Interrupts: SetInt

`SetInt n` up to `End SetInt` is code that runs on the Amiga's interrupt
number n while the rest of the program goes on; it is not run where it
stands in the source. The most used one is 5, the vertical blank, which
comes once per frame, 50 times a second on a PAL Amiga:

```basic
SetInt 5
  ticks+1
End SetInt
```

`ClrInt n` removes the code from interrupt n again. The numbers, as the
Blitz Basic 2 manual lists them:

| n | Interrupt |
|---|---|
| 0 | serial transmit buffer empty |
| 1 | disk block read or written |
| 2 | software interrupt |
| 3 | CIA ports |
| 4 | copper |
| 5 | vertical blank |
| 6 | blitter finished |
| 7 to 10 | audio channel 0 to 3 |
| 11 | serial receive buffer full |
| 12 | disk sync |
| 13 | external |

The code of an interrupt must be short, and must not use strings. In
Amiga mode it must also not use the blitter, Intuition or files. It cannot
install an [error handler](#error-handlers-seterr) or contain a
[`Defer`](#cleaning-up-defer). A `Statement` that it calls may have a `Defer`
([Interrupts](/docs/language/defer/#interrupts)).

## Error handlers: SetErr

A runtime error normally ends a program: the debugger shows it, or an
executable opens a requester with the message. With `SetErr` the program
deals with the error itself. The lines from `SetErr` to `End SetErr` are its
*error handler*. They do not run where they stand; the program only installs
the handler there and goes on behind `End SetErr`. When an error happens
later, the program leaves the statement that failed, and all procedures and
subroutines it was called from up to the one with the `SetErr`, and runs the
handler. This section is the short description;
[Error handlers in depth](/docs/language/error-handlers/) shows every case with
examples and pictures.

Most errors, such as an array index out of range, are only found with
[runtime error checking](/docs/how-blitz2-works/editor-and-compiler/#runtime-error-checking-and-the-debugger).
A few, such as "Out of Memory!", are raised without it too. An error that no
handler takes crashes a program without runtime error checking, with a
"Software Failure" requester.

### Going on after an error

A handler that has dealt with the error leaves with `Goto` to the label where
the program goes on. It can also leave with `End`, or with `Return` if the
`SetErr` stands in a subroutine. This program makes three banks, and the
second one is larger than the memory of any Amiga:

```blitzbasic
For i=0 To 2
  SetErr
    NPrint "bank ",i,": not enough memory"
    Goto nextbank
  End SetErr
  Read size.l
  InitBank i,size,0
  NPrint "bank ",i,": ",BankSize(i)," bytes"
nextbank:
Next
End
Data.l 1000,2000000000,500
```

It prints the sizes of the banks 0 and 2, and the message of the handler for
bank 1. The statements between `End SetErr` and the label are the guarded
section: when one of them fails, the rest is left out.

The handler can also show the message of the error. Its address is in the
register d0 when the handler begins, so the first statement fetches it:

```basic
SetErr
  PutReg d0,message.l
  NPrint "Error: ",Peek$(message)
  End
End SetErr
```

`Ern` is no help here: it returns a random value
([#133](https://github.com/fubar-coder/bb2-c/issues/133)).

The program goes on with what the failed statements have left. Variables keep
the values they have, open files stay open, and a half finished job stays half
finished: the handler has to clean up what matters, or a
[`Defer`](#cleaning-up-defer) does it. Only the local variables
of the procedures it left are gone.

### How long a handler applies

A handler belongs to the block its `SetErr` is written in, and ends with it:

* **In a block**, it applies until the block ends. A block is a `For`,
  `While` or `Repeat` loop, an `If` or its `Else`, the part of one `Case` or
  `Default`, or the code in front of the first `Case`. An `If … Then` ends with
  its line. In a loop it applies until the end of the pass, so every pass
  installs its own.
* **Outside every block, in a subroutine**, it applies until the subroutine
  ends with `Return` or `Pop Gosub`.
* **Outside every block, in the main program**, it applies to the rest of the
  program.

Then the handler that applied before applies again, or none if there was none.
So handlers can lie inside one another, and an error goes to the innermost one,
the newest one whose block or subroutine is still running.

Another `SetErr` in the same block or subroutine call replaces the handler
installed there before. `ClrErr` removes it, for the case that it should end
earlier. Both leave the handlers around alone. That also means that a `ClrErr`
in an `If` does not remove a handler from outside the `If`:

```basic
SetErr
  Goto failed
End SetErr
LoadBank 0,"level.dat"
If checked Then ClrErr      ; does nothing: this If has no SetErr
ClrErr                      ; removes the handler
```

`SetErr` is not allowed in a `Statement` or `Function`, but an error in a
procedure goes to the handler of the program that called it.

### Passing an error on

A handler that reaches its `End SetErr` has not dealt with the error. The
handler ends, and the error goes on to the next handler around it, with the
same message. Without another handler the error ends the program as if it had
no `SetErr`. `ErrFail` does the same from any
place in the handler. It stands only there: outside a handler it is the compile
error "ErrFail outside SetErr".

This is how an inner handler cleans up and leaves the rest to the outer one:

```blitzbasic
SetErr
  NPrint "giving up"
  End
End SetErr

If WriteFile(0,"RAM:example")
  SetErr
    CloseFile 0
    NPrint "file closed"
  End SetErr                ; passes the error on
  InitBank 0,2000000000,0   ; too large
  NPrint "bank ready"       ; not reached
  CloseFile 0
End If
End
```

It prints "file closed" and "giving up". When all that the inner handler does is to
clean up, [`Defer`](#cleaning-up-defer) is shorter.

:::caution
A program does not go on behind the `End SetErr` after an error. Leave the
handler with a `Goto` to go on.
:::

An error inside a handler starts the same handler again, from its beginning.
If a statement of the handler can fail, write `ClrErr` in front of it: then
the error goes to the next handler around.

### One handler for the whole program

A handler for the whole program is installed at its start, outside every block.
In front of the first label it does not slow the program down
([The main program](/docs/language/error-handlers/#the-main-program)).
It does not work to put the `SetErr` into a subroutine that only installs it,
because the handler ends with the `Return`:

```basic
Gosub install
; no handler here
End

install:
  SetErr
    NPrint "An error"
    End
  End SetErr
  Return                    ; ends the handler
```

blitz2-compiler finds such a `Return` with the
[warning](/docs/how-blitz2-works/editor-and-compiler/#warnings) `seterrreturn`.
Put the `SetErr` where the handler is needed, and let it jump to the common
code:

```blitzbasic
SetErr
  Goto fatal
End SetErr

InitBank 0,2000000000,0     ; too large
NPrint "bank ready"         ; not reached
End

fatal:
NPrint "An error, the program ends"
End
```

### Leaving a block with a handler

A `Goto` out of a block ends the handlers of the blocks it leaves; nothing
else is needed. Only a `For` loop also needs its `Pop For`, as without a
handler ([Leaving a loop](#leaving-a-loop-pop)). It ends the loop and its
handler, in the guarded section as in the handler itself:

```blitzbasic
For i=0 To 9
  SetErr
    NPrint "stopped at bank ",i
    Pop For : Goto done
  End SetErr
  Read size.l
  If size=0 Then Pop For : Goto done
  InitBank i,size,0
Next
done:
NPrint "end of the banks"
End
Data.l 1000,2000,2000000000,0
```

When the `Pop For` is missing, the compiler
[adds it](#a-missing-pop-for) and warns.

### Rules and limits

* A block and a handler must lie completely inside one another. A block that
  begins in front of `SetErr` and ends in the handler is the compile error
  "Block ends inside SetErr", one that begins in the handler and is still open
  at its end "End SetErr inside another block". `If x Then SetErr` with the
  handler on the next lines is such a case: write a block `If` instead.
* A `SetErr` with nothing in it is no handler: an error goes to the next one
  around. It only removes an earlier handler of the same block.
* `SetErr` is not allowed in the code of an [interrupt](#interrupts-setint):
  "SetErr not allowed in SetInt". An error in that code goes to no handler,
  and the handlers of the program stay as they are while an interrupt runs.
* `On … Goto` and the jumps of inline assembler do not end the handlers of the
  blocks they leave. Write `ClrErr` in front of such a jump, in the block of the
  `SetErr`.
* Behind `Pop Gosub` the program is no longer in the subroutine, so a `ClrErr`,
  a `SetErr` or the end of a block there acts on the handlers of the caller.
  Write the `Goto` directly behind it.
* Do not write the text of a subroutine inside a `For` loop. A `ClrErr` in it
  can then remove a handler of the caller, and a `Goto` out of the loop can end a loop of
  the caller.
* Assembler in a program with handlers has rules of its own
  ([Assembler and error handlers](/docs/language/inline-assembler/#assembler-and-error-handlers)).

The original Blitz Basic 2 has one handler for the whole program, which stays
until `ClrErr`. What this means for an old source is on
[Error handlers belong to their block](/docs/compared-with-original/extensions/#error-handlers).

## Cleaning up: Defer

`Defer` in front of a call keeps this call back until the program leaves the
block, the subroutine or the procedure in which it stands. It does not matter how
the program leaves: at the end of the block, by `Goto` or `Return`, by an error
that a handler outside takes, or by `End`. So the line that cleans up stands
directly behind the one that makes it necessary:

```blitzbasic
Statement save{n}
  If WriteFile(0,"RAM:example")=0 Then Statement Return
  Defer CloseFile 0
  If n=0 Then Statement Return ; closes the file too
  FileOutput 0
  NPrint n
  DefaultOutput
End Statement

save{0}
save{5}
If ReadFile(0,"RAM:example")
  Defer CloseFile 0
  NPrint "file of ",Lof(0)," bytes"
EndIf
End
```

It prints "file of 2 bytes".

In a loop the call is made at the end of each pass. If several `Defer`s wait in a
block, the last one runs first. Leave the variables of the call unchanged until
then. Behind `Defer` stands one call of a command, of a `Statement`, of an AmigaOS
function, or `Free` with an object.
[Cleaning up with Defer](/docs/language/defer/) shows all this with examples, and
the limits. The original Blitz Basic 2 has no `Defer`.

Based on the Blitz Basic 2 manual by Acid Software.
