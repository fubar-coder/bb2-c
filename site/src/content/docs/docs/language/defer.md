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

`Defer CloseFile 0` does not close the file where it stands. It keeps the call
of `CloseFile 0` for later, and the program makes it when it leaves the
block, here at the `EndIf`.

`Defer` is an addition of the BB2 C port. The original Blitz Basic 2 does not
know the word, and a program that uses it does not compile there.

Before this page you should know the blocks of a program
([Program flow](/docs/language/program-flow/)) and Statements and Functions
([Procedures](/docs/language/procedures/)).

## Three examples

### A file

This Function leaves in three places, and two of them come after the file was
opened. There is still only one `CloseFile`:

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

`Free` with an object can be deferred too. This Function draws a circle into a
bitmap that it needs only for itself, counts the pixels, and gives the memory
back when it returns:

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

Behind `Defer` stands exactly one call. If the clean-up takes more than that,
or needs something that is no call, such as `Use` or an assignment, put it into
a `Statement` and defer the call of it. Here `draw` works on a bitmap of
its own and leaves the caller's bitmap in use, as it was before:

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
the program leaves this block:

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

The way out makes no difference. A `Goto` out of several blocks runs the
statements of all the blocks it leaves, from the inside out. A `Goto` within the
block runs none. `Pop For`, `Pop While`, `Pop Repeat`, `Pop If` and `Pop Select`
run those of their block and of the blocks inside it, in front of the `Goto`
that follows. `Return` also runs those of the blocks it leaves.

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

If the program comes back to a `Defer` with a `Goto` while its statement still
waits, nothing changes: the statement runs once and keeps its place in the
order.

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

Each call has `Defer`s of its own. They run when this call ends and not when a
subroutine or procedure it has called comes back. This holds for a recursion
too, in which every call cleans up for itself:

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

When a [handler of `SetErr`](/docs/language/program-flow/#error-handlers-seterr)
takes a runtime error, the program leaves all subroutines, procedures and blocks
between the error and the block of the handler. Their `Defer`s run first, from
the inside out, and then the handler starts:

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

So `load` needs no handler to clean up, and it could not have one: `SetErr` is
not allowed in a procedure, `Defer` is.

The `Defer`s in the block of the handler itself do *not* run at the error. The
program goes on in this block, and they run at its end as always. So a file that is
closed by such a `Defer` is still open in the handler. Here the handler and the
`Defer` belong to the same pass of the loop:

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

How handlers and `Defer`s work together is described in more detail on
[Error handlers in depth](/docs/language/error-handlers/#handlers-and-defer).

**Without a handler** an error ends the program. All `Defer`s that still wait run
first, and then the error is shown. Under the debugger the program stops at the
error instead ([below](#in-the-debugger)).

**An error in the deferred statement itself** is an error like any other. The
statement is not run a second time. The other `Defer`s of the same block that had
still to run are dropped. Those of other blocks are not affected: a block around
it runs its own `Defer`s as after every other error. When a block ends, its handler goes before its `Defer`s
run, so such an error goes to the next handler around the block.

## At the end of the program

`End`, and the end of the source, run all `Defer`s that still wait, the newest
first, also those of the subroutines and procedures in which the `End`
stands. The libraries clean up only after that, so a deferred statement can use
them as usual.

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

Ctrl-C, which ends an executable compiled with runtime error checking at its next
`Print` or `Edit`, runs them too.

You do not have to defer everything. The libraries free all objects when the
program ends, so a bitmap of the main program that is needed up to the end needs no
`Defer`. It is worth most for what AmigaOS does not take back by itself, such as
memory of `AllocMem_`, and for everything a part of the program needs only for a
while.

## In the debugger

An error without a handler stops the program in the
[debugger](/docs/editor/debugger/), and no `Defer` has run by then. You see the
program as it was at the error and can go on from there, as in a program without
`Defer`. When you step through the program, the debugger also stops at each
deferred statement when it runs, and shows its line.

If you end the program in the debugger while it is stopped, the `Defer`s do not
run.

## What can stand behind Defer

`Defer` takes one call:

| Call of | Example |
|---|---|
| a `Statement` of the program | `Defer usebitmap{old}` |
| a command or function of a library; the result of a function is dropped | `Defer CloseFile 0` |
| `Free` with an object | `Defer Free BitMap 0` |
| a function of AmigaOS | `Defer CloseLibrary_ *base` |

Everything else is the compile error "Not allowed in Defer": an assignment, a
`Goto`, `Return`, `End`, `Pop`, `Use`, `Dim`, `SetErr`, `ClrErr`, an `If` or another
block, a label, assembler, and a second `Defer`. A `Function` of the program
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
deferred statement before the statement has run. What it gets otherwise is undefined:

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

* **A `Goto` out of a `For` without `Pop For`.** The loop still counts as
  running, so its `Defer`s wait, at the latest until the subroutine, the
  procedure or the program ends. The same happens to those of blocks around the
  loop that the `Goto` leaves. Write `Pop For` in front of the `Goto`, as
  [without a `Defer`](/docs/language/program-flow/#leaving-a-loop-pop).
* **`On … Goto` out of a block**, and a jump or `RTS` of inline assembler. The
  statement can run later, or not at all. Use an `If` with a `Goto`, and end
  subroutines with `Return`.

### A loop made with Goto

A loop that the program makes itself with a label and a `Goto` is no block and has
no passes. A `Defer` in it runs once, at the end of the block around it, and not
for every round. Use `While` or `Repeat` instead.

### Interrupts

The compiler refuses a `Defer` between `SetInt` and `End SetInt`, but it cannot see
that an interrupt calls a subroutine or a Statement with a `Defer`. Such a `Defer`
does nothing, and its statement never runs.

### Memory

Eight `Defer`s and error handlers can wait at the same time without further
memory. For more, the program asks AmigaOS for a small block. If there is none
left, the `Defer` runs its statement at once, so that nothing stays open, and
then raises "Out of Memory!".

A few rare cases, such as an error inside an interrupt or a program built with the
original libraries, are listed in the
[developer notes on the extensions](https://github.com/fubar-coder/bb2-c/blob/main/docs/blitz2/extensions.md).

## Programs that already use the name

`Defer` is a built-in word of the port's compiler, in upper or lower case. A
program that uses it as the name of a variable, a constant, a procedure, a macro or a label
gives a "Syntax Error"
([Extensions](/docs/compared-with-original/extensions/#defer)).
Longer names, such as `deferred`, are not affected, but `defer1` is.

What the compiler writes for a `Defer`, and what it costs, is on
[The handlers of SetErr](/docs/blitz2-internals/seterr-handlers/).
