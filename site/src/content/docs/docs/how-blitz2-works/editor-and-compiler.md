---
title: The editor and the compiler
description: How blitz2 and its editor TED share one program, what each item
  of the COMPILER menu does, and how blitz2-compiler compiles from the Shell.
sidebar:
  order: 1
prev:
  link: /docs/how-blitz2-works/
  label: How blitz2 works
---

Before this page you should have started blitz2 once and seen its editor.

The editor TED and the compiler of blitz2 are one program. This page
explains how they work together and what the items of
the editor's COMPILER menu do.

## One program, two parts

What you start is blitz2, from the Shell or from the Workbench. The
editor opens its screen, and from then on it is the user interface. The
compiler runs only when the editor calls it, for an item of the COMPILER
menu, and when the editor loads or saves a source. Both parts run in the
same process.

When blitz2 starts, these things happen in order:

1. The editor opens its screen.
2. blitz2 loads its libraries: the two library files `blitz2:acidlibs`
   and `blitz2:deflibs`, then every library file in the directories
   under `blitz2:userlibs/`. The names of all commands go into the list
   the editor uses to recognise them. The code of the libraries in
   `acidlibs` stays in the file until a compile uses it
   ([What blitz2 keeps in memory](/docs/how-blitz2-works/libraries/#what-blitz2-keeps-in-memory)).
3. blitz2 shows its version requester and waits until you close it.
4. The editor takes over, with the file name you gave on the command
   line, if any. When you leave the editor, blitz2 cleans up and
   ends.

The editor itself, its menus,
keys and options, is described in the chapter
[The editor](/docs/editor/).

## The COMPILER menu

The editor adds the menu COMPILER with the items blitz2 gives it. Each
has a keyboard shortcut, used with the right Amiga key:

| Item | Key | What it does |
|---|---|---|
| COMPILE AND RUN | X | Compiles the source and runs it. |
| RUN | M | Runs the program compiled last, without compiling again; nothing happens if that compile failed. |
| CREATE EXECUTABLE | E | Asks for a file name, compiles the source and writes an executable. |
| COMPILER OPTIONS | O | Opens the options requester: runtime error checking, buffer sizes, residents and more. |
| CREATE RESIDENT | ; | Compiles the source and saves its types, macros and constants as a resident file. |
| VIEW NEWTYPES | - | Shows the NewTypes the compiler knows. |
| CLI ARGUMENT | = | Sets the argument line a program run from the editor receives. |
| CALCULATOR | H | Evaluates an expression you type. |
| RELOAD ALL LIBS | \ | Loads `blitz2:acidlibs`, `blitz2:deflibs` and the libraries under `blitz2:userlibs/` again. |
| LOAD DEBUG MODULE | . | Loads another debugger module from a file. |

The options of a source are stored with it, in its `.xtra` file
([Residents and the .xtra file](/docs/how-blitz2-works/residents/)).

## Compiling

While the compiler works, a small requester shows `COMPILING` with a
STOP button. The compiler checks for the button before every statement,
so a long compile can be stopped at any time.

The compiler reports **one error at a time**. At the first error it stops,
the editor shows the message, and the cursor goes to the line with the
error. After you fix it, the next compile finds the next error, if there
is one.

## When memory runs out

The compiler allocates the memory it needs for a compile itself. When an
allocation fails, the compile ends as it does at an error: the compiler
closes its include files, frees what it had allocated and returns to the
editor, which shows its alert "Not enough memory for operation!". Under
the editor of Blitz Basic 2, and from the Shell, the compiler shows the
error "Out of Memory" instead.

The compiler of Blitz Basic 2 does not allocate this memory itself: it
gets it from the editor.
The port's editor still offers it this service, so the original compiler
runs under it as before: when the memory runs out, the editor shows its
alert and ends the compile at once, without the compiler's cleanup.

## Running a program from the editor

COMPILE AND RUN and RUN start the compiled program as a process of its
own, called "Blitz ][ Program Proc". The program runs directly in the
compiler's memory, at the place where it was compiled: no file is
written. Its text output goes to a window the editor opens for it.

While it runs, a requester shows `EXECUTING` with a `!PANIC!` button,
meant for a program that hangs, not as the normal way to end one. With
runtime error checking (below), PANIC asks the program to end: it stops
at its next statement and ends as with `End`, closing its screens,
windows and files and freeing its memory; the requester shows `QUITTING!`
meanwhile. A program that does not get to its next statement within
about two seconds, a second click on PANIC, or a program without runtime
error checking is removed at once, without letting it clean up: memory
it allocated and windows it opened stay
([!PANIC! in the extensions](/docs/compared-with-original/extensions/#panic-polite-end)).

## Runtime error checking and the debugger

The option **Runtime Error Debugger** in the compiler options switches
runtime error checking on; it is on by default. With it, the compiler
adds a check to every statement and lets the libraries check their
arguments, so a program stops with a message instead of crashing, for
example on an array index out of range.

How the error is shown depends on how the program runs:

* **Run from the editor**, the program is connected to the debugger
  module `blitz2:defaultdbug`, a program of its own that runs beside
  yours, reports its errors and lets you step through it
  ([The debugger](/docs/editor/debugger/)). blitz2 loads it at the first
  COMPILE AND RUN with runtime error checking and keeps it from then on;
  CREATE EXECUTABLE does not load it. Without the file, the program runs
  without a debugger, and the next such compile looks for the file
  again. LOAD DEBUG MODULE replaces the module with another one. The
  build of the BB2 C port makes the module, but not in the blitz2
  directory;
  [The debugger module](/docs/introduction/emulator/#the-debugger-module)
  shows where to copy it.
* **As an executable**, the program gets a small error handler instead:
  it shows the error text in a requester and ends the program. Such an
  executable does not need the debugger module.

Runtime error checking makes programs larger and slower, so a finished
program is usually compiled without it. What exactly it adds is on the
page [From source to executable](/docs/how-blitz2-works/compiling/).

## Warnings

Besides errors, the compiler of the BB2 C port knows warnings: something
in a source that is probably a mistake, but does not stop the compile
and does not change the program. Each warning has a name.

The warning `resclash` says that two residents define the same constant
with different values. The compiler then shows "Warning: Clash in
Residents: #NAME" for each such constant, at most for eight names
followed by one "Clash in Residents: N more", and uses the value of the
first resident
([Residents and the .xtra file](/docs/how-blitz2-works/residents/)).
It is shown in the same requester as an error, with "Warning:" in front
of the text. After you click OK, the compiler goes on. Since the
residents are loaded with the options, this warning appears when you
load the source or close the options requester, not during the compile.

Most of the other warnings concern the type of an expression: `divfrac`,
`divquick`, `floattop`, `shiftfrac` and `shiftwrap` mark a place where
the destination changes the calculation, `longwrap` a Float that wraps
around in a Long, `quickwrap` a whole constant that loses bits in a
Quick, `datafrac` a `Data.b` value that loses its fraction,
`constfrac` a constant whose fraction is cut off as a shift count or a
bit operand, `decwrap` a decimal whole number or calculation beyond
the Long range that keeps only its low 32 bits, and `decpattern` a
decimal constant that a comparison reads as a bit pattern
([The exceptions and their warnings](/docs/how-blitz2-works/compiling/#the-exceptions-and-their-warnings)).
Three concern the ways into and out of a `For` loop: `forenter`,
`popforstay` and `forleave` ([below](#loop-warnings)). Two concern the
[error handlers](/docs/language/program-flow/#error-handlers-seterr):
`clrerrscope` a `ClrErr` in a block that has no `SetErr` of its own, and
`seterrreturn` a `Return` that ends the handler its subroutine has just
installed.

The editor does not show the warnings about types, loops and handlers;
the compiler prints them only when you compile from the Shell, with
blitz2-compiler
([Warnings on the console](#warnings-on-the-console)).

The setting **WARNINGS** chooses what happens with warnings. It is in the
requester Runtime Error Options, which opens when you switch on
**Runtime Error Debugger...** in the compiler options. A click on its
button steps through three states:

| State | What it does |
|---|---|
| OFF | No warnings are shown. |
| ON | Warnings are shown, and the compile goes on. This is the default. |
| ERRORS | Every warning is an error and is shown as one. A clash of residents then drops the residents, as a clash of NewTypes or macros does, so a source that needs them does not compile. A warning about a type or a loop stops the compile at its line, in the editor too. |

Like the other options, the setting is stored in the source's `.xtra`
file, in a word that Blitz Basic 2 writes but never uses. The original
therefore reads such a file as before, an `.xtra` file written by the
original means ON, and the file of a source whose setting you leave
alone stays exactly the same.
From the Shell, blitz2-compiler changes the setting with options of
its own ([Warnings on the console](#warnings-on-the-console)).

### The warnings about For loops {#loop-warnings}

A `For` loop can keep data on the stack while it runs: its end value and
its step when they are not constant, and the address of a variable that is
an array element or a field behind a pointer. With runtime error checking
every loop keeps something. A program that leaves the loop with a `Goto`
removes this data with `Pop For`
([Leaving a loop](/docs/language/program-flow/#leaving-a-loop-pop)).

**`forleave`: "Goto out of a For loop without Pop For".** The data of the loop
stays on the stack:

```basic
For i=1 To n
  If a(i)=0 Then Goto found        ; forleave
Next
found:
```

*What to change:* write `Pop For` in front of the `Goto`, one for each loop
it leaves: `Pop For : Goto found`. A loop that keeps nothing on the stack,
such as `For i=1 To 10` without runtime error checking, gives no warning.
Nor does it need a `Pop For` there, but with one the source is right with
every option. Code that jumps back into the loop needs its data, so leave the
`Pop For` out there.

In a program with a [`Defer`](/docs/language/defer/), or with a `SetErr` that is not empty,
the compiler adds the missing `Pop For` itself
([A missing Pop For](/docs/language/program-flow/#a-missing-pop-for)). The warning then
tells you that it has done so, and it comes for every `For` loop, also for one that keeps
nothing on the stack. Such a program must not jump back into the loop. At an `On … Goto`
the compiler adds nothing: the warning there means that the data stays on the stack.

**`popforstay`: "Pop For without leaving the loop".** The block with the
`Pop For` ends, and no `Goto`, `Return` or `End` follows in it. The program
goes on in the loop although its data is gone:

```basic
For i=1 To n
  If a(i)=0
    Pop For                        ; popforstay
    NPrint "found"
  End If
Next
```

*What to change:* end the block with the jump:

```basic
For i=1 To n
  If a(i)=0
    Pop For
    NPrint "found"
    Goto done
  End If
Next
done:
```

The compiler looks only for a jump that stands in the block itself. When
the block ends with an `If` that jumps in both of its branches, it warns
although nothing is wrong. Put the `Pop For` into the two branches then.

**`forenter`: "Jump into a For loop".** A `Goto` from outside jumps between a
`For` and its `Next`:

```basic
Goto inside                        ; forenter
For i=1 To n
inside:
  NPrint i
Next
```

The loop was not started, so its `Next` finds no end value. *What to change:*
jump to the `For` itself, or make the part a subroutine and call it with
`Gosub`. Nothing has to change when the program came out of this loop with
`Goto`, without `Pop For`, and goes back into it. In a program with a `Defer` or a
`SetErr` this does not work, because the loop has ended at the `Goto`.

A jump from one loop into another is an error, not a warning
([Jumps between loops](/docs/language/program-flow/#jumps-between-loops)).

## Creating an executable

CREATE EXECUTABLE asks for a file name and compiles the source with the
option **Make Smallest Code** switched on, whatever the options say. The
compiler then compiles twice: the first pass finds out how much memory
each part of the program needs, the second compiles into buffers of
exactly that size, so the file contains no unused space. The result is a
normal AmigaOS executable that runs without blitz2. If the option
**Create Icons for Executable Files** is on, an icon is written next to
it.

## Compiling from the Shell

blitz2-compiler compiles a source from the Shell, without the editor and
without a window. It writes the same executable that CREATE EXECUTABLE
writes for the source in the editor:

```text
1> blitz2:blitz2-compiler -s hello.bb -e RAM:hello
1> RAM:hello
```

The source can be a text file, written with any editor, or a source saved
tokenised by the editor. A text file is tokenised as it is loaded, the
same way the editor does it. The compiler options come from the source's
`.xtra` file; a source without one is compiled with the compiler's
default options. An `INCLUDE` may name a text file as well: it is
tokenised the same way before it is compiled. The editor itself only
includes files saved tokenised, as Blitz Basic 2 always did.
Relative file names are relative to the Shell's current directory.

blitz2 itself starts blitz2-compiler when its first argument begins with
a minus, so `blitz2:blitz2 -s hello.bb -e RAM:hello` does the same. A
file name that begins with a minus is then written `./-name`. Every
other start of blitz2 opens the editor.

### The options

```text
blitz2-compiler -s SOURCE -e EXE [-r] [-w LIST] [-werr LIST]
```

| Option | Meaning |
|---|---|
| `-s`, `-source` *file* | The source to compile: a text file, or a source tokenised by the editor. |
| `-e`, `-exe` *file* | The executable to write. |
| `-r`, `-release` | A release executable: no runtime error checking, no debugger, no debug information, whatever the `.xtra` file says. |
| `-w` *list* | The warnings that are shown ([Warnings on the console](#warnings-on-the-console)). |
| `-werr` *list* | The warnings that are errors ([Warnings on the console](#warnings-on-the-console)). |
| `-h`, `-help` | Show the options. |

Any other option or argument is refused with a message that names it,
followed by the list of options; nothing is compiled, and the return code
is 20.

### Errors and return codes

A compile error is printed with the file name, the line and the
compiler's message, and no executable is written. For a source
`broken.bb` with a syntax error in its second line:

```text
1> blitz2:blitz2-compiler -s broken.bb -e RAM:broken
broken.bb:2: Syntax Error
```

A warning or an error inside an included file is printed with the name
of that file, as the `INCLUDE` gives it (with the `INCDIR` path in
front, if one is set), and its own line. If
`broken.bb` has `INCLUDE "parts.bb2"` and the third line of `parts.bb2`
has the syntax error, the message is:

```text
parts.bb2:3: Syntax Error
```

The editor, like the original Blitz Basic 2, shows such an error at the
line of the `INCLUDE` in the main source.

As in the editor, only the first error is reported. The return code
tells a script what happened:

| Return code | Meaning |
|---|---|
| 0 | Compiled, the executable is written. |
| 5 | Compiled with warnings, the executable is written. |
| 10 | The source did not compile: an error in it, or a warning that is an error. |
| 20 | Wrong options, or a source file that does not exist. |

### Warnings on the console

blitz2-compiler prints every warning on the console: the name of the
source, the line, the word `warning`, the text and, at the end, the name
of the warning
([Warnings](#warnings)). For a source `prog.bb` whose first two lines
are `w.w=200` and `x.q=w/9`, a division of two whole numbers under a
Quick destination:

```text
1> blitz2:blitz2-compiler -s prog.bb -e RAM:prog
prog.bb:2: warning: Whole division keeps its fraction [divfrac]
```

The executable is written, and the return code is 5, the AmigaDOS code
for a warning. A script continues after it with the Shell's default
`FailAt 10`; one that sets `FailAt 5` or lower stops there. A clash of
residents has no line; it names the two resident files instead.

Which warnings are shown, and which of them are errors, starts from the
source's setting **WARNINGS**; a source without that setting shows all
warnings and makes none of them an error. Two options change it for this
compile:

* `-w` *list* chooses the warnings that are shown.
* `-werr` *list* chooses the warnings that are errors. A warning that is
  not shown is never an error.

A list is made of items separated by commas, applied from left to right:
`all` and `none` replace the set, a name adds that warning to it, and a
name with a minus in front, such as `-resclash`, removes it. Several
`-w` or `-werr` options are applied one after the other. The names are
`resclash`, `divfrac`, `divquick`, `floattop`, `shiftfrac`, `shiftwrap`,
`longwrap`, `datafrac`, `quickwrap`, `constfrac`, `decwrap`,
`decpattern`, `forenter`, `popforstay`, `forleave`, `clrerrscope` and
`seterrreturn`. For
example:

| Options | Effect |
|---|---|
| `-w -resclash` or `-w all,-resclash` | The clash of residents is not reported. |
| `-w none` | No warnings are reported. |
| `-werr divfrac` | A division that keeps its fraction is an error. |
| `-werr all` | Every warning that is shown is an error. |

A warning that is an error is printed like an error, and nothing is
compiled; the return code is 10:

```text
1> blitz2:blitz2-compiler -s prog.bb -e RAM:prog -werr divfrac
prog.bb:2: Whole division keeps its fraction
```

An unknown name or an empty item in a list is an option error, with
return code 20: blitz2-compiler names the item, lists the known names
and shows its options.
