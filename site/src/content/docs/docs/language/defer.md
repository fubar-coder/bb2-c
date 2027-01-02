---
title: Cleaning up with Defer
description: Defer runs a statement when its block, subroutine or procedure
  ends, however the program leaves it - with examples for a file, a bitmap and
  a Statement, the rules and the limits.
sidebar:
  order: 9
---

A program that opens a file also has to close it, on every way out: at the end
of the work, at an early `Return`, and after an error. `Defer` lets you write
this only once, directly behind the line that opened the file:

```blitzbasic
If WriteFile(0,"RAM:example")
  Defer CloseFile 0
  FileOutput 0
  NPrint "Hello"
  DefaultOutput
EndIf                          ; the file is closed here
NPrint "file written"
End
```

`Defer CloseFile 0` does not close the file where it stands. It keeps this
call for later. The program makes it when it leaves the block, here at the
`EndIf`.

`Defer` is an addition of the BB2 C port. The original Blitz Basic 2 does not
know the word, and a program that uses it does not compile there.

Before this page you should know the blocks of a program
([Program flow](/docs/language/program-flow/)) and Statements and Functions
([Procedures](/docs/language/procedures/)).

## Three examples

### A file

This Function can end in three places. At two of them the file is open and has to be
closed. One `CloseFile` is enough for both:

```blitzbasic
Function.l firstlength{name$}
  If ReadFile(0,name$)=0 Then Function Return -1
  Defer CloseFile 0
  FileInput 0
  a$=Edit$(80)
  DefaultInput
  If a$="" Then Function Return 0
  Function Return Len(a$)
End Function

If WriteFile(0,"RAM:example")
  Defer CloseFile 0
  FileOutput 0
  NPrint "Hello"
  DefaultOutput
EndIf
NPrint firstlength{"RAM:example"}
NPrint firstlength{"RAM:missing"}
End
```

```text
5
-1
```

When the file is missing, the Function returns in its first line. It has not
reached the `Defer` then, so nothing is closed. A `Defer` counts only if the
program has run it.

### A bitmap

`Free` with an object can be deferred too. This Function needs a
bitmap only for itself. It draws a circle into it and counts the pixels. When it
returns, the memory of the bitmap is free again:

```blitzbasic
Function.l pixels{r}
  BitMap 0,64,64,1
  Defer Free BitMap 0
  Circlef 32,32,r,1
  n.l=0
  For y=0 To 63
    For x=0 To 63
      If Point(x,y) Then n+1
    Next
  Next
  Function Return n
End Function

NPrint pixels{10}
End
```

The deferred statement does not change the result of the Function.

### A Statement of your own

Behind `Defer` stands exactly one call. Sometimes the clean-up takes more than that,
or something that is no call, such as `Use` or an assignment. Then put it into a
`Statement` and defer the call of this `Statement`.

Here `draw` works on another bitmap than the program. When it ends, it
puts the bitmap of the program into use again:

```blitzbasic
Statement usebitmap{n}
  Use BitMap n
End Statement

Statement draw{}
  old=Used BitMap
  Defer usebitmap{old}
  Use BitMap 1
  NPrint "draw uses bitmap ",Used BitMap
End Statement

BitMap 1,64,64,1
BitMap 0,64,64,1
draw{}
NPrint "the program uses bitmap ",Used BitMap
End
```

```text
draw uses bitmap 1
the program uses bitmap 0
```

## When the statement runs

A `Defer` belongs to the innermost block around it, and its statement runs when
the program leaves this block. In an `If` that is the `EndIf`. In a `Statement`,
outside its blocks, it is the end of the `Statement`.

Blocks can lie inside one another. Here the outer `If` has the `Defer`s `A` and
`B`, and the inner one has `C` and `D`. The letters stand for any statements. The
notes at the side say what runs when the program leaves at this place, from left
to right:

```basic
If x=1
  Defer A
  Defer B
  If y=1
    Defer C
    Defer D
    If z=1 Then Goto out  ; D, C, B, A
  EndIf                   ; D, C
EndIf                     ; B, A
out:
```

So each block runs only its own `Defer`s, the last one first. If the `Goto` leaves
both blocks at once, the inner block goes first. Each statement runs only once,
whichever way the program takes.

These are all the places:

| The `Defer` stands in | Its statement runs |
|---|---|
| `If` or `Else` | at the `Else` or `EndIf` that ends this part |
| `If … Then` in one line | at the end of this part of the line |
| `For`, `While`, `Repeat` | at the end of each pass that has reached the `Defer` |
| `Case` or `Default` | at the next `Case`, `Default` or `End Select` |
| `Select`, in front of the first `Case` | at the first `Case`, `Default` or `End Select` |
| a subroutine, outside its blocks | at the `Return` or `Pop Gosub` of this call |
| a `Statement` or `Function`, outside its blocks | at its end or at `Statement Return`, `Function Return` or `AsmExit` |
| the main program, outside every block | when the program ends |

:::caution
An `If … Then` is a block too, and it ends with its line. This closes the file
at once:

```basic
If ReadFile(0,"RAM:example") Then Defer CloseFile 0
```

Put the work into the `If`, as in the first example, or leave early when the
file cannot be opened, as `firstlength` does.
:::

A `Goto` to a label in the same block leaves nothing, so it runs no `Defer`. A
`Return` leaves all blocks of its subroutine and runs their `Defer`s too; a `For`
needs its `Pop For` in front of it, as in every program. `Pop For`,
`Pop While`, `Pop Repeat`, `Pop If` and `Pop Select` also end a block: they run its
`Defer`s and those of the blocks inside it, before the program goes on to the
`Goto` that follows.

### A Goto out of a For loop

A program that leaves a `For` loop with a `Goto` should write `Pop For` in front of it,
with or without a `Defer`
([Leaving a loop](/docs/language/program-flow/#leaving-a-loop-pop)). In a program
with a `Defer` the compiler helps: where the `Pop For` is missing, it puts one in
itself. So these two lines do the same:

```basic
For i=1 To 10
  Defer note{"end of pass "+Str$(i)}
  If i=3 Then Pop For : Goto out
  If i=3 Then Goto out        ; the compiler adds the Pop For, and warns
Next
out:
```

The `Defer` of the third pass runs, and then the program goes on at `out`. The
compiler adds a `Pop For` for each loop that the `Goto` leaves.

blitz2-compiler shows the
[warning](/docs/how-blitz2-works/editor-and-compiler/#loop-warnings) "Goto out of a
For loop without Pop For" at such a line. The program works, but write the `Pop For`
yourself, so that everyone can see that the loop ends there.

Write it directly in front of the `Goto`. A `Pop For` in an `If` that has ended before does
not count for the `Goto`. The compiler adds a second one, the loop is ended twice, and the
program crashes:

```basic
For i=1 To n
  If i=3 Then Pop For : found=1     ; warning: Pop For without leaving the loop
  If found Then Goto out            ; wrong: the compiler ends the loop once more
Next
out:
```

This concerns every `Goto` out of a `For` in the program, also where the
loop has no `Defer`. The loop is over after such a `Goto`, so the program must not
jump back into it.

### The order

If a block has several `Defer`s, the last one runs first. That is the order you
need when one thing is built on another: what was opened last is closed first.

```blitzbasic
Statement note{a$}
  NPrint a$
End Statement

If 1
  Defer note{"close the library"}
  Defer note{"close the window"}
  Defer note{"free the gadgets"}
  NPrint "work"
EndIf
End
```

```text
work
free the gadgets
close the window
close the library
```

A `Goto` can bring the program back to a `Defer` whose statement still waits. That
changes nothing: the statement runs once and keeps its place in the order.

### In a loop

Every pass of a loop is a block of its own. The statement runs at the end of the
pass, in front of the `Next`, the `Wend`, the `Forever` or the condition of the
`Until`. So the variable of a `For` still has the value of this pass:

```blitzbasic
Statement note{a$}
  NPrint a$
End Statement

For i=1 To 3
  Defer note{"end of pass "+Str$(i)}
  If i=2 Then Goto nextpass
  NPrint "work in pass ",i
nextpass:
Next
End
```

```text
work in pass 1
end of pass 1
end of pass 2
work in pass 3
end of pass 3
```

A loop can therefore open a file in every pass and never has more than one
open.

### Subroutines and procedures

Each call of a subroutine or procedure has `Defer`s of its own. They run when this
call ends. They do not run when another subroutine or procedure, called from there,
comes back. Even a procedure that calls itself cleans up for each call:

```blitzbasic
Statement note{a$}
  NPrint a$
End Statement

Statement down{n}
  Defer note{"leave "+Str$(n)}
  NPrint "enter ",n
  If n<3 Then down{n+1}
End Statement

down{1}
End
```

```text
enter 1
enter 2
enter 3
leave 3
leave 2
leave 1
```

In a procedure the local variables still exist when the statement runs, so it
can use them.

## After an error

What the `Defer`s do depends on whether a handler takes the error.

### Without a handler

An error ends the program if no handler takes it. All `Defer`s that still wait run
first, and then the error is shown. Under the debugger the program stops at the
error instead ([below](#in-the-debugger)).

### With a handler

A [handler of `SetErr`](/docs/language/program-flow/#error-handlers-seterr) lets
the program go on after an error. To get there, the program leaves the
subroutines, procedures and blocks in which the error happened. Their `Defer`s run
first, from the inside out. Then the handler starts:

```blitzbasic
Statement note{a$}
  NPrint a$
End Statement

Statement load{}
  Defer note{"load cleans up"}
  InitBank 0,2000000000,0      ; fails
  NPrint "not reached"
End Statement

SetErr
  NPrint "handler"
  Goto goon
End SetErr
load{}
goon:
NPrint "the program goes on"
End
```

```text
load cleans up
handler
the program goes on
```

So `load` cleans up although it has no handler. It could not even have one: `SetErr`
is not allowed in a procedure, but `Defer` is.

### A handler and a Defer in the same block

The program does not leave the block of the handler at an error, but goes on in it.
So the `Defer`s of this block do *not* run before the handler. They run at
the end of the block as always. A file that such a `Defer` closes is still
open in the handler.

Here the handler and the `Defer` belong to the same pass of the loop:

```blitzbasic
Statement note{a$}
  NPrint a$
End Statement

For i=1 To 2
  SetErr
    NPrint "handler in pass ",i
    Goto nextpass
  End SetErr
  Defer note{"end of pass "+Str$(i)}
  If i=1 Then InitBank 0,2000000000,0   ; fails
  NPrint "work in pass ",i
nextpass:
Next
End
```

```text
handler in pass 1
end of pass 1
work in pass 2
end of pass 2
```

More about handlers and `Defer`s together is on
[Error handlers in depth](/docs/language/error-handlers/#handlers-and-defer).

### When the deferred statement itself fails

The deferred statement can cause an error too, like any other statement. The program
does not try it a second time. The other `Defer`s that still wait are not affected: they
run as after any other error, those of the same block too.

In this program `A` belongs to the outer block, and `B` and `C` belong to the inner
one. `C` was deferred last, so it runs first, and it fails:

```blitzbasic
Statement note{a$}
  NPrint a$
End Statement

Statement fails{}
  NPrint "C runs and fails"
  InitBank 0,2000000000,0  ; fails
End Statement

SetErr
  NPrint "the handler starts"
  Goto goon
End SetErr
If 1                 ; the outer block
  Defer note{"A runs"}
  If 1               ; the inner block
    Defer note{"B runs"}
    Defer fails{}    ; C
    NPrint "work"
  EndIf              ; C fails here
  NPrint "not reached"
EndIf
goon:
NPrint "the program goes on"
End
```

```text
work
C runs and fails
B runs
A runs
the handler starts
the program goes on
```

This is what happens at the inner `EndIf`, in this order:

| Step | `Defer` | Its block | What happens |
|---|---|---|---|
| 1 | `C` | inner | runs and fails |
| 2 | `B` | inner, the same as `C` | runs |
| 3 | `A` | outer | runs, since the error leaves this block too |
| 4 | | | the handler starts |

If the handler stood in the outer block, beside `A`, the error would not leave this
block. `A` would then wait for the end of the outer block, as in the section
before.

If a second deferred statement fails on the way to the handler, its error replaces the
first one. The handler starts only once, with the message of the last error. Without a
handler the last error is the one that is shown. This can happen when one `Defer` relies
on another: if `B` needs something that `C` should have done, `B` still runs after `C`
has failed, and may fail too.

If a `Defer` fails at the end of the block that also holds a handler, this handler
does not take the error. At the end of a block the handler goes first, and the
`Defer`s run after that. The error goes to the next handler around the block.

## At the end of the program

`End`, and the end of the source, run all `Defer`s that still wait, the newest
first. If the `End` stands in a subroutine or procedure, its `Defer`s run too. The
libraries clean up only after that, so a deferred statement can use them as usual.

```blitzbasic
Statement note{a$}
  NPrint a$
End Statement

Statement work{}
  Defer note{"work cleans up"}
  End
End Statement

Defer note{"the program cleans up"}
work{}
```

```text
work cleans up
the program cleans up
```

Ctrl-C runs them too. It ends an executable that was compiled with runtime error
checking, at its next `Print` or `Edit`.

You do not have to defer everything. The libraries free all objects when the
program ends, so a bitmap of the main program that is needed up to the end needs no
`Defer`. `Defer` is worth most in two cases: for what AmigaOS does not take back by itself, such
as memory of `AllocMem_`, and for what a part of the program needs only for a while.

## In the debugger

An error without a handler stops the program in the
[debugger](/docs/editor/debugger/), and no `Defer` has run by then. You see the
program as it was at the error and can go on from there, as in a program without
`Defer`. When you step through the program, the debugger also stops at each
deferred statement when it runs, and shows its line.

If you end the program in the debugger while it is stopped, the `Defer`s do not
run. `SKP` can skip the end of a block, and its `Defer`s with it. They may then
run later, or not at all.

## What can stand behind Defer

`Defer` takes one call:

| Call of | Example |
|---|---|
| a `Statement` of the program | `Defer usebitmap{old}` |
| a command or function of a library; the result of a function is dropped | `Defer CloseFile 0` |
| `Free` with an object | `Defer Free BitMap 0` |
| a function of AmigaOS | `Defer CloseLibrary_ *base` |

Everything else is the compile error "Not allowed in Defer": an assignment, a
`Goto`, `Return`, `End`, `Pop`, `Use`, `Dim`, `SetErr`, `ClrErr`, `VWait`, `MouseWait`, an
`If` or another block, a label, assembler, and a second `Defer`. A `Function` of the program
cannot be deferred either. Write a `Statement` for these cases.

An opening bracket directly behind the word, `Defer(`, is the compile error "Defer
with a variable list is not supported".

`Defer` is not allowed in the code of an
[interrupt](/docs/language/program-flow/#interrupts-setint) ("Defer not allowed in
SetInt"), and in a line typed into the debugger it is refused with "Illegal direct
mode command".

## Limits

### Leave the variables of the statement unchanged

`Defer` keeps the call, but not the values in it. Do not change a variable of the
deferred statement before the statement has run. Otherwise
you cannot rely on the value it gets:

```basic
n=1
If ReadFile(n,"RAM:example")
  Defer CloseFile n
  n=2                          ; wrong: which file is closed?
EndIf
```

If the variable has to change, copy its value into a variable of its own and use
this one in the `Defer`. In a procedure that is a local variable, so every call
has its own. The variable of a `For` loop needs no copy for a `Defer` in its
body, since the statement runs before the `Next` changes it.

The currently used objects are not kept either. A deferred drawing command, for example,
draws into the bitmap that is in use when it runs.

In a recursion with `Gosub` all calls share the variables. Put them back to the
old value behind the inner `Gosub`:

```basic
deeper:
  Defer CloseFile i
  If i<4
    i+1 : Gosub deeper
    i-1                        ; for the Defer of this call
  EndIf
  Return
```

### Ways out that run no Defer

* **`On … Goto` out of a block.** The statement can run later, or not at all. This
  also holds for a `For` loop: here the compiler cannot add the `Pop For`, it can only
  warn. Use an `If` with a `Goto` instead.
* **A jump or an `RTS` of inline assembler.** The compiler does not see that the
  program leaves the block or the subroutine there. After an `RTS` out of a procedure with
  a `Defer` the program can even crash. Leave with a Basic statement, or with `AsmExit`
  ([Assembler and Defer](/docs/language/inline-assembler/#assembler-and-defer)).

### A subroutine inside a For loop

Do not write the lines of a subroutine between a `For` and its `Next`. If the `Gosub` or
the `Return` stands outside this loop, a `Defer` of the subroutine may never run. Write
the subroutine behind the main program, as usual.

### A loop made with Goto

A loop that the program makes itself with a label and a `Goto` is no block and has
no passes. A `Defer` in it runs once, at the end of the block around it, and not
for every round. Use `While` or `Repeat` instead.

### Interrupts

The compiler refuses a `Defer` between `SetInt` and `End SetInt`. But the interrupt can
call other parts of the program, and it makes a difference how it calls them:

```basic
SetInt 5
  count{}          ; a Statement: its Defers run
  Gosub tick       ; a subroutine: its Defers do nothing
End SetInt
```

* **A `Statement` or `Function`** works as everywhere else. Its `Defer`s run when it ends,
  still inside the interrupt. So they may only do what an interrupt is allowed to do:
  closing a file, for example, is not.
* **A subroutine** called with `Gosub` runs, but a `Defer` in it does nothing. Its
  statement never runs. This also holds for a subroutine inside a `Statement` that the
  interrupt calls.

The `Defer`s of the program that was interrupted are not affected.

## What a Defer costs

**Time.** A `Defer` is fast. In a loop it takes about 155 cycles of the processor in each
pass, for both the `Defer` and the end of the pass. That is 22 microseconds on
an A500. The time of the deferred statement itself comes on top. In a `Statement` or
`Function` it is about 290 to 370 cycles for each call.

A subroutine that is called with `Gosub` is slower. The program first has to find out
which call the `Defer` belongs to, so a `Defer` and its `Return` take about 800 cycles
together. If this matters, write a `Statement` instead.

**Memory.** Each `Defer` in the source gets a fixed place of 4 bytes for its call. It does not
matter how often a loop comes round to it: each pass uses the same place again. `Defer`s in
blocks side by side, such as an `If` and its `Else`, usually share a place, because only
one of these blocks runs at a time. So the places can never run out while the program runs. Only
a source with thousands of `Defer`s needs more room than there is: the compiler refuses it with
"Too many Defers or SetErrs".

The place is ready before the program reaches the `Defer`:

* The main program has its places from the start.
* A `Statement` or `Function` has them on the stack, as its local variables. One with a
  single `Defer` uses 8 bytes more for each call, or 12 if it has neither parameters nor
  local variables. This counts only in a very deep recursion.
* For subroutines called with `Gosub` the program keeps room for eight calls with `Defer`s
  or error handlers at the same time. Only a deeper nesting, such as a recursion, needs more
  memory from AmigaOS. If there is none left, the `Defer` runs its statement at once, so that
  nothing stays open, and then raises "Out of Memory!".

The details, with all measured times, are on
[The handlers of SetErr](/docs/blitz2-internals/seterr-handlers/#what-it-costs).

## Rare cases

An error inside an interrupt, a program built with the original libraries and a few
other rare cases are listed in the
[developer notes on the extensions](https://github.com/fubar-coder/bb2-c/blob/main/docs/blitz2/extensions.md).

## Programs that already use the name

`Defer` is a built-in word of the port's compiler, in upper or lower case. A
program that uses it as the name of a variable, a constant, a procedure, a macro or a label
gives a "Syntax Error"
([Extensions](/docs/compared-with-original/extensions/#defer)).
Longer names, such as `deferred`, are not affected, but `defer1` is.

What the compiler writes for a `Defer` is on
[The handlers of SetErr](/docs/blitz2-internals/seterr-handlers/).
