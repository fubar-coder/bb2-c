---
title: "Libraries: acidlibs, deflibs, userlibs"
description: The kinds of Blitz libraries, where they come from, what blitz2
  keeps of them in memory, and what ends up in your program when you use a
  command.
sidebar:
  order: 3
---

Before this page you should know what a token is ([Tokenised
sources](/docs/how-blitz2-works/tokens/)).

Almost every command of Blitz Basic 2 comes from a library. A Blitz
library is not an AmigaOS library: it is a piece of code with a table of
commands that the compiler copies into your program. This page explains
the kinds of libraries, where blitz2 finds them, what it keeps of them in
memory, and how they end up in an executable.

## Where blitz2 finds its libraries

At its start, blitz2 loads its libraries in this order:

1. `blitz2:acidlibs`, a file with the libraries of Blitz Basic 2 itself:
   the command libraries and the runtime libraries the compiler needs.
2. `blitz2:deflibs`, a file with the declarations of the AmigaOS calls.
3. Every library file in the directories under `blitz2:userlibs/`, for
   example `blitz2:userlibs/mylibs/mylib.obj`. These are libraries you
   add yourself.

`acidlibs` and `deflibs` are *BigLib* files: many library files joined
into one, each with its length in front. A userlib is a single library
file. Inside, both look the same: an AmigaOS executable with one code
hunk, whose first part is the table of the commands (the chapter
[blitz2 internals](/docs/blitz2-internals/) describes
it).

Every library has a number, and no two loaded libraries may have the same
one: the number is part of every token of the library's commands
([Tokenised sources](/docs/how-blitz2-works/tokens/)). The BB2 C port checks this when it builds
the library files.

## What blitz2 keeps in memory

Most of `acidlibs` is code, and a program uses only some of its
libraries. So blitz2 keeps in memory what editing needs and leaves the
rest in the file:

* **The command tables** of all libraries stay in memory from the start:
  the names of the commands and the forms of their arguments. The editor
  needs them to recognise commands, the compiler to compile them.
* **The code of a library in `acidlibs`** stays in the file. When a
  compile uses the library for the first time, blitz2 reads its code
  from `blitz2:acidlibs` and copies it into the program. Nothing is kept
  from one compile to the next: the next compile reads the code again.
* **The help texts** of the commands of `acidlibs` and `deflibs` stay in
  their files too. When you press HELP on such a command, the editor
  reads its help text from the file
  ([The HELP key](/docs/editor/editing/#the-help-key)).
* **The rest of `deflibs` and the userlibs** are kept whole in memory;
  the code of `deflibs` is small.

On an Amiga 500 with 1 MB of memory (512 KB chip and 512 KB slow
memory), blitz2 has about 270 KB free after it started and loaded a
source of about 870 lines, and about 181 KB after CREATE EXECUTABLE made
an executable of that source. Blitz Basic 2.10, which reads the whole of
`acidlibs` at its start, has about 232 KB and 171 KB free at the same
points.

### The library file must stay reachable

Because blitz2 reads from `blitz2:acidlibs` while you work, the file must
stay where it was at the start, and unchanged. A compile reads it, and
the HELP key on a command of `acidlibs` or `deflibs` reads that file. On
an Amiga with one floppy drive, with your sources on another disk,
AmigaOS asks for the Blitz2 disk at those points.

When the file cannot be read, the compile stops at the line that uses the
library, with one of these errors:

| Error | When |
|---|---|
| Library file not found: blitz2:acidlibs | The file cannot be opened: it was renamed or deleted, or its disk is not in a drive. |
| Library file changed: blitz2:acidlibs | Its size or date differ from those at the start: another file was copied over it, or it was cut short. |
| Library file not readable: blitz2:acidlibs | A read gave fewer bytes than asked for. |

When the HELP key cannot read a help text, the title bar shows the name
of the command alone.

To use a new `acidlibs` or `deflibs` while blitz2 runs, for example after
a new build, choose RELOAD ALL LIBS in the COMPILER menu. It loads
`acidlibs`, `deflibs` and the userlibs again, and the next compile reads
the new file. In Blitz Basic 2, RELOAD ALL LIBS reloads only the
userlibs.

## Four kinds of library

| Kind | Where | Has command names | What goes into your program |
|---|---|---|---|
| Command library | acidlibs, userlibs | yes | the whole library, when you use one of its commands |
| Runtime library | acidlibs | no | the whole library, when the compiler needs it |
| AmigaOS call declarations | deflibs | yes, like `Open_` | only the code that opens and closes the AmigaOS library |
| Built-in words | in blitz2 itself | yes | only the code the compiler generates |

**Command libraries** provide the commands you write: `Print` and
`NPrint` come from one, `Left$` and `Mid$` from another, screens, shapes,
sound and files from others. Some of them manage *objects*, such as
screens, windows or shapes, numbered in your program; for those the
compiler options have **Object Maximums**, the number of objects of each
kind your program may use: with a maximum of 10, the objects are numbered
0 to 9
([The maximum of a kind](/docs/language/objects/#the-maximum-of-a-kind)).

**Runtime libraries** have no commands. They hold code the compiler calls
by itself: setting up the variables, managing memory, copying and
assigning strings, multiplication and division the 68000 cannot do in
one instruction, floating point, `Read` and `Data`, the end of the
program, and the runtime error checks. You never name them; they are in
your program because the compiler's code uses them.

**AmigaOS call declarations** let a program call the operating system
directly. A command like `Open_` is declared with its AmigaOS library, its
offset and the registers of its arguments; the compiler loads the
arguments into the registers and calls the AmigaOS function itself. Such
a declaration library has almost no code: only the part that opens the
AmigaOS library at the program's start and closes it at the end goes into
the program.

## The whole library, not just the command

The compiler has no linker that could pick single routines. When your
program uses a command of a library for the first time, the compiler
copies the code of the **whole library** into the program. It also copies
every library that library needs. `Print`, for example, needs the
library for console input and output, which needs the AmigaOS DOS library,
and the floating point library for printing numbers. That is why even a
program that never calls the operating system directly contains the code
that opens `dos.library`.

Every library can have a start routine and an end routine. The compiler
collects them: the start routines run before the first line of your
program, the end routines after the last one, also when the program
stops with `End` in the middle. How that looks in the executable is on
the next page, [From source to executable](/docs/how-blitz2-works/compiling/).

## Where the libraries come from

The BB2 C port builds every library of Blitz Basic 2.10 from a C source,
one file per library, and joins them into `acidlibs` and `deflibs` in the
original's order. Each library has the same number, the same commands and
the same declarations as the original, apart from a few deliberate fixes
([Differences from the original](/docs/compared-with-original/)),
and the tests compare their behaviour with the original's. How to write such a library yourself is in
[blitz2 internals](/docs/blitz2-internals/).
