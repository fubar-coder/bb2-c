---
title: Running blitz2
description: Fixed bugs of Blitz Basic 2 in blitz2 as a program - loading the
  libraries, starting and ending, out of memory during a compile, the compiler's
  memory, the editor's compiler menu, the debugger module and the progress
  bar.
sidebar:
  order: 5
aliases:
  - /docs/compared-with-original/fixed-bugs/running-blitz2/
---

These bugs concern blitz2 as a program rather than the code it compiles:
how it loads its libraries, how it starts and ends, what it does when
memory runs out during a compile, how it handles its own memory, what the
compiler menu of the editor does, and how it shows its progress. Each is
a short point here, and its
issue has the details. Each point says first what the original did,
then, after the semicolon, what the port does.
The table on [Important Fixes & Breaking Changes](/docs/compared-with-original/important-fixes/)
lists all fixed bugs by what they can change in a program.

## Loading the libraries

At its start, and with RELOAD ALL LIBS, blitz2 loads the command libraries
from `blitz2:deflibs`, `blitz2:acidlibs` and the directories in
`blitz2:userlibs`.

* A read error while loading a library file went unnoticed, and blitz2
  went on with whatever was left in its buffer; a library that cannot be
  read completely is left out
  ([#3](https://github.com/fubar-coder/bb2-c/issues/3)).
* A library file whose relocation data could not be read was used anyway
  and patched at random places; it is left out
  ([#993](https://github.com/fubar-coder/bb2-c/issues/993)).
* A library file whose relocation data holds no entries, which only a
  hand-made file has, counted as out of memory: blitz2 stopped at its
  start, or crashed under the editor; it is loaded as a library without
  relocations ([#1175](https://github.com/fubar-coder/bb2-c/issues/1175)).
* When blitz2 could not examine `blitz2:deflibs` or `blitz2:acidlibs`, it
  loaded the file with the length of the file examined before; the file
  counts as missing ([#27](https://github.com/fubar-coder/bb2-c/issues/27)).
* A directory in `blitz2:userlibs` with a name of 32 characters or more,
  as on file systems with long names or host directories in an emulator,
  overwrote memory; such a directory is skipped
  ([#28](https://github.com/fubar-coder/bb2-c/issues/28)).

## Starting and ending

* blitz2 always returned 0 to the shell, also when it could not start; it
  returns -1 when it cannot start and 0 after a normal session. In AB3
  mode, a compile from the command line keeps its own return codes
  ([Compiling from the command line](/docs/ab3-mode/command-line/),
  [#22](https://github.com/fubar-coder/bb2-c/issues/22)).
* Without chip memory for the arrows of the options requester, blitz2
  wrote to and freed address 0; it gives up at the start with return code
  -1 ([#8](https://github.com/fubar-coder/bb2-c/issues/8)).
* With 256 MB or more of free memory, blitz2 lost 256 MB when it ended;
  the memory is freed again at once
  ([#26](https://github.com/fubar-coder/bb2-c/issues/26)).
* Started from the Workbench, blitz2 left a short or damaged icon file in
  use until the reboot; the file is closed after any read
  ([#19](https://github.com/fubar-coder/bb2-c/issues/19)).
* Started from the Workbench without a project icon, blitz2 could ask the
  editor to load its own icon as a program; the editor starts with no
  program ([#20](https://github.com/fubar-coder/bb2-c/issues/20)).
* Started from the Workbench, blitz2 did not go back to its start
  directory when it ended; the startup code of the port's C library
  (libnix) restores the start directory when blitz2 ends
  ([#21](https://github.com/fubar-coder/bb2-c/issues/21)).
* Started from the Workbench, blitz2 could crash at its very end, for
  example under a memory checker such as MungWall; the startup code of
  the port's C library (libnix) answers the Workbench so that blitz2 has
  ended before the Workbench unloads it
  ([#337](https://github.com/fubar-coder/bb2-c/issues/337)).

## Out of memory during a compile

When memory runs out during a compile from the editor, the compiler of
the port stops as it does at a compile error: it closes the include
files, frees the memory of the compile, and returns to the editor, which
then shows its alert "Not enough memory for operation!". The next compile
starts afresh. From the Shell, with blitz2-compiler, it reports the
error "Out of Memory" instead.

* The original compiler got its memory from the editor, which on failure
  showed its alert and jumped straight back into its own main loop: the
  compile was abandoned in the middle, its include files stayed open, its
  memory was lost, and the next compile did not come back. A failed
  change of the buffer sizes in COMPILER OPTIONS left the compiler with
  buffers that had been freed; the compile ends through the compiler's
  own cleanup, as described above
  ([#369](https://github.com/fubar-coder/bb2-c/issues/369)).
* When the object buffer runs full, the requester "Not Enough Object
  Memory Available!" offers INCREASE 150% - RECOMPILE. If the larger
  buffers could not be allocated, the original's code went back to the
  old sizes and compiled again with them, so the same requester came
  back until CANCEL COMPILE, with no word about the memory (the original
  itself never got that far, because the editor abandoned the compile
  first); the compile ends with the alert or error described above
  ([#32](https://github.com/fubar-coder/bb2-c/issues/32)).

## The compiler's memory

* After the object buffer ran full during an assignment or a `Select`,
  the compiler lost a little memory; the buffer is freed in every case
  ([#14](https://github.com/fubar-coder/bb2-c/issues/14)).
* A compile error in some assignments or in `Select` lost a little
  memory; the buffer is freed at the end of every pass
  ([#994](https://github.com/fubar-coder/bb2-c/issues/994)).
* An operation of two constants, such as `3 LSL 2`, is worked out while
  compiling, by running the code just compiled for it. When that code
  ended exactly at the end of the object buffer, the compiler ran on into
  the memory behind the buffer and crashed or hung. The compiler skips
  the operation when the buffer is full and handles the full buffer as
  always: the requester "Not Enough Object Memory Available!", or with
  **Make Smallest Code** a second pass with a buffer of the right size
  ([Make Smallest Code](/docs/how-blitz2-works/compiling/#make-smallest-code),
  [#1190](https://github.com/fubar-coder/bb2-c/issues/1190)).

## The editor's compiler menu

* LOAD DEBUG MODULE left the busy pointer on when no debugger module had
  been loaded at the start; the pointer returns to normal
  ([#23](https://github.com/fubar-coder/bb2-c/issues/23)).
* When RUN or COMPILE AND RUN could not start the program for lack of
  memory, the `EXECUTING` requester stayed open; it is closed, with no
  error message, as in the original
  ([#25](https://github.com/fubar-coder/bb2-c/issues/25)).

## The debugger module

When a program run from the editor with runtime error checking stops, the
window "Blitz Debugger" of the debugger module `blitz2:defaultdbug`
appears. The module of Blitz Basic 2.1 is not available as a source that
may be shipped; the port has its own module, written in C after the
original's behaviour, and it runs from Kickstart 1.3 on.

* At a stop, a step, a trace step and a runtime error it shows the
  source line of the statement that runs next, marked, with the lines
  around it; a taller window shows more of them. A statement in an
  included file is shown as its `Include` line with "(in an included
  file)".
* The gadgets are the original's: BRK stops the program, STP steps into
  the next statement, SKP skips one, TRC traces, RUN goes on, `<<` and `>>`
  walk back and forward through the last 1024 statements executed
  ("AT END OF BUFFER" at both ends), EXC runs a typed command and EVL shows
  the value of an expression, both also while the program is stopped.
  Esc and the close gadget end the program.
* New: OVR steps over a procedure call, a Gosub subroutine or a For..Next
  loop and stops at the next statement on the same level (the manual's
  "Level" toggle, which the original module did not have); while the
  pointer is over a gadget, the window's title says what it does.
* At a `Stop` the window shows the statement after it, and the program
  goes on with RUN; the manual describes the arrow at the `Stop` itself,
  which had to be skipped before going on.
* At a runtime error the window beeps and comes to the front.

## The progress bar while compiling

* While compiling from TED on a screen with 3641 or more bytes per row
  (wide RTG modes), the compiler's progress bar wrote about 28 KB before
  TED's screen memory. The port's compiler reports its progress to TED, which
  draws the bar itself; with the original TED, the port's compiler shows
  no bar ([#980](https://github.com/fubar-coder/bb2-c/issues/980)).
