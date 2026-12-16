---
title: Your first program
description: Type a Blitz Basic program in the editor, run it, save it, make an
  executable of it, and compile a text file from the Shell.
sidebar:
  order: 4
next:
  link: /docs/editor/
  label: The editor
---

Before this page you should have blitz2 running, with its editor on the
screen: from the release disks
([Download and install](/docs/introduction/download/)), or from your own
build in the emulator
([Running it in an emulator](/docs/introduction/emulator/)).

This page writes a small program in the editor, runs it, saves it and
makes an executable of it, and then compiles a text file from the Shell
without the editor.

## Typing a program

The editor works like most text editors: type, move the cursor with the
cursor keys, delete with Backspace and Del. **Return** splits the line at
the cursor, and Backspace and Del join lines. When you leave a line, the editor turns its keywords and commands into tokens and
shows them in another colour
([Tokenised sources](/docs/how-blitz2-works/tokens/)
explains why). All keys, blocks, search and the other menus of the
editor are described in the chapter
[The editor](/docs/editor/).

Type this program:

```basic
a$="Hello"
NPrint Left$(a$,2)
NPrint "from the BB2 C port"
Delay_ 150
End
```

`NPrint` prints its arguments and a line end, and `Left$` takes the first
characters of a string. `Delay_` is a call of AmigaOS: it waits 150
ticks, three seconds, so that the output stays on the screen long enough
to read it.

:::note
Put the cursor on `NPrint` and press the **HELP** key: the screen's title
bar shows the command with its arguments, `NPrint Expression[,Expression...]`.
That works for every command of every loaded library, and it is the
quickest way to look one up.
:::

## Running it

Choose **COMPILE AND RUN** in the COMPILER menu, or press the right Amiga
key with **X**. blitz2 compiles the program, with a small requester that
shows `COMPILING` and a STOP button:

![The program in the editor, while blitz2 compiles it](ted-compiling.png)

Then the program runs. Its output appears in a window of its own, the
"Blitz 2 CLI Window":

![The output of the program](program-output.png)

When the program ends, the window closes and you are back in the
editor.

If the program has an error, the compiler shows the message in a
requester and puts the cursor on the line with the error. It reports one
error at a time.

### Runtime error checking

The compiler options have runtime error checking on by default: the
program is compiled with checks that stop it at errors such as an array
index out of range. What happens then depends on the debugger module
([The debugger module](/docs/introduction/emulator/#the-debugger-module)):

* **With the debugger module**, the program stops and the debugger shows
  the error and the line that caused it, here for another program:

  ![The debugger reports an error](debugger.png)

* **Without it**, the program simply ends at the error, without a message.

Change the option in **COMPILER OPTIONS**, the switch **Runtime Error
Debugger**, or copy the debugger module into the blitz2 directory as
described on the previous page. What the debugger can do besides
showing the error is on the page [The debugger](/docs/editor/debugger/).

## Saving and loading

The PROJECT menu has the file commands:

| Item | Key | What it does |
|---|---|---|
| NEW | | Clears the editor for a new program. |
| LOAD | Amiga-L | Loads a source with the file requester. |
| SAVE | Amiga-S | Saves the source; the file requester asks for the name. |
| QUIT | Amiga-Q | Leaves the editor and blitz2; with unsaved changes, a requester asks first. |

Saving a source also writes a second file next to it, with `.xtra`
appended to its name. It holds the compiler options of this source
([Residents and the .xtra file](/docs/how-blitz2-works/residents/)).
SAVE keeps the previous version of the source as a `.bak` file and can
write an icon as well
([What SAVE writes](/docs/editor/files/#what-save-writes)).

## Making an executable

Choose **CREATE EXECUTABLE** in the COMPILER menu (Amiga-**E**). A file
requester asks for the name of the executable, blitz2 compiles the
program into it, and you can start it from the Shell like any other
program.

The whole COMPILER menu is described in
[The editor and the compiler](/docs/how-blitz2-works/editor-and-compiler/).

## Compiling from the Shell

blitz2-compiler compiles a source without the editor. It is in the
`blitz2` directory of a build; the release has it on its Extras disk, and
an installation copies it into the `Blitz2:` drawer
([The compiler for the Shell](/docs/introduction/download/#the-compiler-for-the-shell)).
The source can be a text file, written with any editor on your host, in a directory the
emulator shows as a drive. With a file `hello.bb` that holds the lines
`a$="Hello"`, `NPrint Left$(a$,2)` and `End`:

```text
1> blitz2:blitz2-compiler -s hello.bb -e RAM:hello
1> RAM:hello
He
```

The text is tokenised when it is loaded, as the editor would do it. A
compile error is printed with the file name and the line:

```text
1> blitz2:blitz2-compiler -s broken.bb -e RAM:broken
broken.bb:2: Syntax Error
```

The return code is 0 when the program compiled, 5 when it compiled with
warnings, 10 for a compile error
and 20 for wrong options, so it can be used in scripts. The options are
described in
[Compiling from the Shell](/docs/how-blitz2-works/editor-and-compiler/#compiling-from-the-shell).

:::note
Try it: run the program from the editor, save it, quit, start blitz2
again and load it; make an executable and start it from the Shell; then
break a line on purpose and read the error.
:::

## Learning the language

This site does not teach Blitz Basic itself. The book for that is the
Blitz Basic 2 manual by Acid Software, written for version 2.1, the
version the port is made from. Its first part is a course: the editor
and its menus, the first programs with `Print`, variables and loops,
types, arrays and lists, procedures, error checking and the debugger,
the Blitz objects (screens, windows, shapes and the others), Blitz mode
for games, and advanced topics such as macros, resident files and
inline assembler, followed by complete example programs. Its second
part is a reference of the commands of `acidlibs`, chapter by chapter.

The manual is a plain text file, `BLITZ2_MANUAL`, on the CD "Ultimate
Blitz Basic 2.1", which the
[Internet Archive](https://archive.org/details/ultimate-blitz-basic-v2_1)
keeps.

Three things differ for the port. The manual's installation from floppy
disks is replaced by the release's disks and install scripts
([Download and install](/docs/introduction/download/)), or by your own
build. The port
fixes many bugs of the original, and a few sources that the original
compiled are refused; both are described in
[Differences from the original](/docs/compared-with-original/).
And the constant `#__debug`, which tells a program whether it was
compiled with runtime error checking, is the one addition of the port to
the language
([Extensions](/docs/compared-with-original/extensions/)).

For the commands, their arguments and the libraries the manual does not
cover, use the HELP key and the
[Libraries](/docs/libraries/) chapter: its pages are
written for the port and checked against its libraries.
