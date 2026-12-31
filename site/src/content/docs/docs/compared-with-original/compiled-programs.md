---
title: Compiled programs
description: Fixed bugs of Blitz Basic 2 in the program the compiler generates -
  AmigaOS functions and objects in the generated code, the end of a program,
  error handlers, library calls, the executable file, For loops and runtime
  error checking.
sidebar:
  order: 4
prev:
  link: /docs/compared-with-original/expressions/type-system-changes/
  label: Type system changes
---

These bugs of the original compiler were in the program it generated. The
source compiled without a message, but the program computed a wrong
value, crashed or hung when it ran, or the executable file was not what
it should be: the code around an AmigaOS function or an object inside a
calculation, the code that ends a program, the handlers of `SetErr`, the
calls of libraries in an assignment, the executable itself, `Pop For`, and the checks of a program
compiled with runtime error checking. The first sections show the ones
an ordinary program can run into, each with a short program. The other
fixes follow in tables by topic.

How the compiler reads a source is on
[Language](/docs/compared-with-original/language/), and
what it makes of an expression on
[Expressions](/docs/compared-with-original/expressions/).
The table on [Important Fixes & Breaking Changes](/docs/compared-with-original/important-fixes/)
lists the fixed bugs of all these pages by what they can change in a program.

The outputs shown were recorded in an emulator. The original is Blitz
Basic 2 built from its published source, with the libraries of the Blitz
Basic 2 CD.

## AmigaOS functions and objects

### An AmigaOS function inside a calculation {#amigaos-call-in-expression}

While the compiler works out a calculation, it keeps the values it has
already loaded in the processor's registers. An AmigaOS function such as
`Write_` takes its arguments in registers too. When the function came in
the middle of a calculation, the original loaded the arguments into
those registers without saving what was there, so the calculation went
on with an argument in place of one of its own values. No message
warned about it, and the result was simply wrong.

**What happened**

```basic
fh.l=Open_("NIL:",1006)
s$="abcd"
a.l=1000:b.l=200:c.l=30
x.l=Write_(fh,&s$,4)
NPrint a+b+c+x
y.l=a+(b+(c+Write_(fh,&s$,4)))
If y=1234 Then NPrint y Else NPrint "wrong: not 1234"
Close_ fh
End
```

`Write_` writes the 4 bytes and returns 4, so both sums are 1234. The
first adds the result of a separate call; the second calls `Write_` in
the middle of the calculation. The original prints

```text
1234
wrong: not 1234
```

In the second sum, the value of `c` was overwritten by an argument of
`Write_`. Functions with many arguments in registers, such as
`BltBitMap_`, could overwrite several values of a calculation at once,
and a string calculation could lose its text to a function with an
argument in register a3, such as `RawDoFmt_`.

**With the port**

The compiler saves the values of the calculation before the call and
restores them after it. The program prints

```text
1234
1234
```

**What to change**

Nothing. A program that called the function on a line of its own, as
in the first sum, to avoid the bug can stay as it is.

Issue: [An AmigaOS function used inside an expression overwrote the expression's values (#344)](https://github.com/fubar-coder/bb2-c/issues/344).

### Object numbers above a raised maximum {#object-numbers-above-32k}

Objects such as shapes and bitmaps are numbered, and the compiler options
set the highest number a program may use (**Object Maximums**). Each
object has an entry in a table of its kind, and the compiler finds an
object from its number and the size of an entry. The original computed
this distance with a 16-bit number, which holds at most 32767. When a
maximum is raised so far that an object lies 32 KB or more behind the
start of its table, the result turned negative. For shapes this happens
from Shape 1024 on, for bitmaps from BitMap 512 on. `Addr`, `Use`, `Free`
and the object number of a command such as `BitMap 512,…` then addressed
memory before the table instead of the object. Runtime error checking did not notice it, since the number
itself was within the maximum.

**What happened**

This program is compiled with the maximum of Shapes raised to 1100:

```basic
DEFTYPE .l
a.l=Addr Shape(1025)-Addr Shape(0)
NPrint a
End
```

An entry of the shape table has 32 bytes, so Shape 1025 lies 32800 bytes
behind Shape 0. The original prints

```text
-32736
```

**With the port**

When the last object of a maximum lies 32 KB or more behind the start of
its table, the compiler computes the distance with a 32-bit number. The
program prints

```text
32800
```

With smaller maxima, among them all the defaults, the compiler generates
the same code as the original.

`Used`, which gives the number of the object in use, also computed it
with a 16-bit number and gave a wrong number for an object 64 KB or more
behind the start of its table, such as 1 for BitMap 1025; with such a
maximum it gives the right number
([#998](https://github.com/fubar-coder/bb2-c/issues/998)).

**What to change**

Nothing. `LoadShapes`, `DecodeShapes` and `LoadSprites`, which load a
whole range of objects up to the maximum, had the same fault in their
libraries; they load the whole range with such a maximum as well
([Shapes and sprites](/docs/compared-with-original/libraries/commands/shapeslib/#shapes-and-sprites)).

Issues: [Objects past 32 KB of their table were addressed before the table (#939)](https://github.com/fubar-coder/bb2-c/issues/939),
[Used Object returned a wrong number from 64 KB of its table on (#998)](https://github.com/fubar-coder/bb2-c/issues/998).

### A function of an object inside a string {#object-function-in-string}

Some library functions take their object in a special register, which is
also where the compiler keeps the end of a string while it builds it:
`BlitColl` (a shape), `PeekSound` (a sound) and others. Used inside a
string expression, the original wrote the rest of the string into the
object.

**What happened**

```basic
BitMap 0,64,32,2 : Use BitMap 0
GetaShape 1,8,4,20,9
BitMap 1,96,48,3 : Use BitMap 1
NPrint "a ",BlitColl(1,40,20)," b"
NPrint ShapeWidth(1)
End
```

The original prints `8290` as the width of the shape: the characters
`" b"` were written over it. The shape was 20 pixels wide, and the
damaged shape can crash the program when it is freed at the end.

**With the port**

The object stays as it is; the program prints `20`.

Issue: [PeekSound in a string expression overwrites the sound object (#46)](https://github.com/fubar-coder/bb2-c/issues/46).

## Ending a program

### A program with the Blitz OS commands hung at its end {#os-commands-end}

The Blitz OS commands, `InitPage` and the others, draw with the shapes
library. A program that uses them, but no shapes command of its own, did
not get the memory for its shapes: at `End` the program then freed 100
shapes from address 0, which corrupts the system's memory. The program
did not even have to run one of these commands; using one anywhere in the
source was enough.

**What happened**

```basic
NPrint "x"
End
InitPage 0,0,2
```

The original prints

```text
x
```

and then the system hangs, although `InitPage` behind `End` is never
reached. A shapes command somewhere in the program, for example
`LoadShape 0,"x"` behind `End`, avoided the hang.

**With the port**

The memory for the shapes is reserved. The program prints `x` and ends
normally, with return code 0.

**What to change**

Nothing. A shapes command that a program contains only to avoid the hang
is no longer needed and can be removed.

Issue: [A program could hang the system at its end when it used a library that needs objects only through another library (#335)](https://github.com/fubar-coder/bb2-c/issues/335).

### Data of odd length at the end of a program {#odd-end}

The compiler puts the code that ends a program behind the last statement
of the source. When that statement left an odd number of bytes - a
`Dc.b`, `Dcb.b`, `Ds.b` or `IncBin` of odd length - the original placed
this code at an odd address, where no 68000-family CPU can run code. The
program then crashed at its end, with a "Software Failure" requester:

```basic
NPrint "before"
End          ; original: crashes here ("Software Failure")    port: ends normally
Dc.b "abc"
```

The port starts the end code at an even address, and the program ends
normally.

Issue: [A program ending with data of odd length crashed at its end (#979)](https://github.com/fubar-coder/bb2-c/issues/979).

## Error handlers {#error-handlers}

How `SetErr` works in the port is on
[Error handlers: SetErr](/docs/language/program-flow/#error-handlers-seterr).
The port also changes on purpose what `End SetErr`, `ErrFail` and `ClrErr` do;
that is on
[Error handlers belong to their block](/docs/compared-with-original/extensions/#error-handlers).

### The handler of a For loop stayed after the loop {#handler-after-loop}

A handler installed with `SetErr` starts on the stack as it was at the
`SetErr`. In the original it stayed installed until `ClrErr`, also when the
`For` loop it was written in had ended. An error behind the loop then started
it on a part of the stack that the loop had used and that belonged to something
else by now. When such a handler went on with the program instead of ending it,
the program could take wrong values off the stack and crash.

**What happened**

```blitzbasic
SetErr
  NPrint "handler of the program"
  End
End SetErr
For i=1 To 3
  SetErr
    NPrint "handler of the loop"
    End
  End SetErr
Next
InitBank 0,2000000000,0     ; more memory than any Amiga has
End
```

The original prints `handler of the loop`, although the error happens behind
the loop.

**With the port**

The handler ends with the pass of the loop, at its `Next` or at `Pop For`, and the
handler that applied before applies again. The program prints
`handler of the program`. Without the first `SetErr` it stops with the error.

**What to change**

If a handler from inside a loop is meant for the code behind it too, install it
in front of the loop.

Issue: [A SetErr handler installed in a For loop still ran after the loop had ended (#1468)](https://github.com/fubar-coder/bb2-c/issues/1468).

### The handler of a subroutine stayed after its Return {#handler-after-return}

The same happened with a `SetErr` in a subroutine. After the `Return` the
handler was still installed, but the place on the stack it started with was no
longer the subroutine's. A handler that ended the program with `End` did its
work; one that went on, or ended with `Return`, could jump to a wrong address.

This concerns programs that install their handler this way on purpose.
`FAST21.BB2` on the Blitz Basic 2 CD does so.

**What happened**

```blitzbasic
SetErr
  NPrint "handler of the program"
  End
End SetErr
Gosub install
InitBank 0,2000000000,0     ; more memory than any Amiga has
End

install:
  SetErr
    NPrint "handler of the subroutine"
    End
  End SetErr
  Return
```

The original prints `handler of the subroutine`.

**With the port**

The handler ends with the `Return`, or the `Pop Gosub`, of its subroutine, and
the handler that applied before the `Gosub` applies again. The program prints
`handler of the program`. A program without another handler stops with the
error, or crashes when it is compiled without runtime error checking.
blitz2-compiler gives the warning `seterrreturn` at a `Return` directly
behind the handler of its subroutine.

**What to change**

Write the `SetErr` into the main program, in place of the `Gosub`. The code of
the handler can stay where it is, and several `SetErr`s can use it:

```basic
SetErr
  Goto fatal
End SetErr
```

Issue: [A SetErr handler installed in a subroutine still ran after its Return (#1469)](https://github.com/fubar-coder/bb2-c/issues/1469).

### Less room for strings after an error in a Function {#string-area-after-error}

A program builds its strings in a work area. For the call of a Function in the
middle of a string, as in `a$="abc"+name$(n)`, the area begins behind the part
that is already there. When an error in the Function started a `SetErr`
handler, the original did not move the beginning back. The work area was
smaller by the unfinished part, here 3 bytes, for the rest of the program, and
by one more part after every further error.

The port starts the handler with the whole work area. There is nothing to
change in a program.

Issue: [After a caught error in a Function, strings start behind the unfinished one (#1470)](https://github.com/fubar-coder/bb2-c/issues/1470).

## Other fixes

The fixes below need rarer conditions. Each row of a table says what the
original did and what the port does, and links the issue with the
details.

### Assignments and library calls {#library-calls}

| What was wrong | Now | Issue |
|---|---|---|
| An AmigaOS function (`Name_`) after a Float calculation in the same expression made the Float operations after it go through that library: `Abs(-2)+FindTask_(0)` crashed and `x*y+IEEESPFix_(i)` gave a wrong value. | The Float operations use their own library. An AmigaOS function before the Float part was not affected. | [#1211](https://github.com/fubar-coder/bb2-c/issues/1211) |
| In an assignment to an array element whose index calls a library function such as `Abs`, the original assumed on the right side that this function's library was already loaded, although the right side runs first: `a(Abs(-j)) = Abs(-5)` could store -5 or crash, depending on what ran before. | The right side loads the library itself. | [#1212](https://github.com/fubar-coder/bb2-c/issues/1212) |
| In an assignment to a string array element whose index works with strings, the index overwrote the string about to be stored: `s$(Val(d$)) = "ab"+c$` with `d$="2"` stored `2`, a zero byte and `cde` instead of `abcde`. This happened with string functions such as `Val`, `Mid$` or `Instr`, a string comparison, or a Function that works with strings in the index, also for a string field of a NewType array. | The string is stored as it was computed. | [#1213](https://github.com/fubar-coder/bb2-c/issues/1213) |
| In an assignment to a number array element whose index works with strings, a right side that builds a string, such as `a(Val(d$)) = Len(c$+"x")`, built it wherever the string pointer happened to point. The value stored was right, but after `Read t$` this overwrote the next `Data` item, and the next `Read` crashed. | The right side builds its string in the string work area. | [#1214](https://github.com/fubar-coder/bb2-c/issues/1214) |
| A command that takes a whole array, such as `AddItem`, `NextItem` or `Sort`, got a wrong address when the array was dimensioned inside a `Statement` or `Function`. It stopped with "Array is not a List", did nothing or damaged memory. | The command works on the local array or List. | [#1456](https://github.com/fubar-coder/bb2-c/issues/1456) |

### The executable

| What was wrong | Now | Issue |
|---|---|---|
| Calls of AmigaOS functions with an argument in register a4 or a5 crashed or destroyed the program's variables. | The compiler saves both registers around such a call. | [#958](https://github.com/fubar-coder/bb2-c/issues/958) |
| `Window` with a GadgetList# and a BitMap# inside a Statement or Function destroyed the access to its local variables, and the program crashed or hung at the end of the procedure. | The compiler saves the register it needs for the local variables around such a call. | [#1443](https://github.com/fubar-coder/bb2-c/issues/1443) |
| Very large executables, with very many relocations, did not load on AmigaOS 2.0 and later. | Their relocation table is split into groups AmigaOS accepts. | [#943](https://github.com/fubar-coder/bb2-c/issues/943) |
| On a 68010 processor, runtime errors and the debugger took the trap vectors from the wrong table when the system had moved it. | The moved table is used. | [#42](https://github.com/fubar-coder/bb2-c/issues/42) |
| An operation of two constants, such as `7 Mod 3`, is worked out while compiling. When it was the first use of a library, such as the one of `Mod`, the addresses in that library's code were left out of the list AmigaOS uses to adjust addresses when it loads the program: a later `Mod` of Long values jumped into the compiler's memory and worked only while that memory was unchanged. | The addresses are in the list. | [#1049](https://github.com/fubar-coder/bb2-c/issues/1049) |

### For loops {#for-loops}

| What was wrong | Now | Issue |
|---|---|---|
| Several `Pop For` in a row all removed the innermost loop. When the loops had variables of different types, the program could crash. | Each `Pop For` removes one more loop, from the inside out ([below](#several-pop-for)). | [#1451](https://github.com/fubar-coder/bb2-c/issues/1451) |
| Several `Pop Select` in a row all removed the value of the innermost `Select`. When the values had different sizes, the program could crash. | Each `Pop Select` leaves one more `Select`, from the inside out ([below](#several-pop-select)). | [#1453](https://github.com/fubar-coder/bb2-c/issues/1453) |

#### Several Pop For in a row {#several-pop-for}

A program that jumps out of two nested loops needs two `Pop For`, one for
each loop. In the original both removed the data of the inner loop. That
went well only when both loops keep the same amount of data on the stack:
in the original 8 bytes for a Byte or Word variable, and 12 for any other
type.

```blitzbasic
Gosub search
NPrint "back"
End

.search
For i.l=1 To 5
  For w.w=1 To 5
    If w=3 Then Pop For:Pop For:Return
  Next
Next
Return
```

The original leaves 4 bytes too many on the stack here, and `Return`
jumps to a wrong address. With runtime error checking the second `Pop For`
stops the program with "Next without For". The port removes both loops
and prints `back`.

The compiler counts the `Pop For` in one block, such as an `If` with its
`End If`. It starts again at the end of the block and behind a `Goto`, a
`Return` or an `End`. So several `If` blocks in one loop can each have
their own `Pop For`.

A `Pop For` for which no loop is left is now the compile error "Next
without For". The original accepted it, and the program took something
else off the stack.

```basic
For i=1 To 5
  If i=3 Then Pop For:Pop For:Goto out   ; port: "Next without For"
Next
.out
```

**What to change:** nothing in a source that has one `Pop For` for each
loop it leaves. If the compiler reports "Next without For" at a `Pop For`,
remove the one too many. When two ways out of the loop stand in one block
under different labels, end each with its own `Goto` or `Return`.

Issue: [Several Pop For in a row all removed the innermost loop (#1451)](https://github.com/fubar-coder/bb2-c/issues/1451).

#### Several Pop Select in a row {#several-pop-select}

The original keeps the value of a `Select` on the stack until its `End
Select`: 2 bytes for a Byte or Word, 4 for any other type. A program that
jumps out of two nested `Select`s needs two `Pop Select` there, and both
removed the size of the inner value:

```blitzbasic
a.l=1 : b.w=2
Gosub choose
NPrint "back"
End

.choose
Select a
  Case 1
    Select b
      Case 2
        Pop Select:Pop Select:Return
    End Select
End Select
Return
```

The original leaves 2 bytes too many on the stack here, and `Return` jumps
to a wrong address. With runtime error checking the second `Pop Select`
stops the program with "End Select/Case/Default without Select". The port
prints `back`.

A `Pop Select` for which no `Select` is left is now the compile error "End
Select without Select". The original accepted it. The compiler counts as
for [`Pop For`](#several-pop-for): it starts again at the end of a block
and behind a `Goto`, a `Return` or an `End`.

**What to change:** nothing in a source that has one `Pop Select` for each
`Select` it leaves. A program only for the port needs none in the part of a
`Case`
([Leaving a Select](/docs/language/program-flow/#leaving-a-select)).

Issue: [Several Pop Select in a row all removed the innermost Select (#1453)](https://github.com/fubar-coder/bb2-c/issues/1453).

### Runtime error checking {#runtime-error-checking}

These fixes concern programs compiled with runtime error checking (the
option **Runtime Error Debugger**).

| What was wrong | Now | Issue |
|---|---|---|
| A library whose first command stood between `RunErrsOff` and `RunErrsOn` was linked without its error checks. A command of that library in a checked section further down then crashed, for example a second `BitMap`, or with the port's libraries a division of two Longs. | The program contains the checks of every library it uses. `RunErrsOff` and `RunErrsOn` switch only whether they are called. | [#1446](https://github.com/fubar-coder/bb2-c/issues/1446) |
| Run from the editor, an endless recursion through a Function without parameters was not stopped, and the machine crashed. | It stops with "Out of Stack Space" ([below](#function-recursion-stack)). | [#1449](https://github.com/fubar-coder/bb2-c/issues/1449) |

#### Endless recursion through a Function without parameters {#function-recursion-stack}

A program compiled with runtime error checking and run from the editor
checks the stack before every `Gosub`, every `For` and every call of a
Statement or Function. When the stack is almost used up, the program
stops with the runtime error "Out of Stack Space". In the original, the call of a Function declared without
parameters was the one call without this check. A recursion through such
a Function that never ends ran below the end of the stack, overwrote
other memory and crashed the machine:

```basic
Function.l f{}
  Function Return f{}+1
End Function

NPrint "start"
x.l=f{}          ; original: crashes the machine (Guru Meditation)
                 ; port: stops with "Out of Stack Space"
NPrint "behind"
```

The port checks the stack before the call of every Function, with or
without parameters. A program that recurses too deep stops with the
runtime error instead of crashing.

An executable has no stack check for any call, in the original as in the
port: this fix concerns only programs run from the editor.

**What to change:** nothing in a correct program. A recursion that stops
with this error needs a condition that ends it.

Issue: [A Function without parameters was called without the stack check (#1449)](https://github.com/fubar-coder/bb2-c/issues/1449).
