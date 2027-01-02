# Extensions of blitz2

`blitz2` compiles a Blitz Basic 2 source to a program that behaves as the
one of the CD's compiler. Its extensions give a meaning to sources the
original refuses (`#__debug`, `Defer`, the size `.s` of the inline
assembler), or
compile a few library calls as inline code (the intrinsics): the program
prints and writes the same, only its executable differs from the
original's. The one exception is a branch of the inline assembler with
the size `.b`, which the original accepts and compiles as a word branch
(below). A program with runtime error checking has frames and a list of
the Gosubs that the original does not make ([call-frames.md](call-frames.md)), which
changes its executable and, for a few sources, its behaviour ("RunErrsOff
and RunErrsOn switch only the checks"). Some extensions are not about the language but about the library
files: blitz2 reads the code of `blitz2:acidlibs` when a compile uses it,
checks that the file is still the one loaded, RELOAD ALL LIBS reloads every
library file, TED's Help key gets a help text of `acidlibs` and `deflibs`
from the file, and `blitz2:defaultdbug` is loaded at the first compile
that needs it. !PANIC! first asks a program with the debugger to end
itself. The launcher `blitz2` assigns `Blitz2:` itself when it is
missing.

## `#__debug`

`#__debug` is a constant the compiler defines itself (AmiBlitz3's name and
values). Its value is −1 when the program
is compiled with runtime error checking and 0 without it. The option is
the one given at the start of the compile; `RunErrsOff` in the source does
not change it (#1226). The original compiler says "Constant Not Found" for it.

Use it to keep code for debugging only in a program that is compiled with
runtime error checking:

```
CNIF #__debug
  NPrint "only with runtime error checking"
CEND
```

Details:

* It can be used wherever a constant can: in expressions, in `CNIF`, in
  constant definitions and as an assembler operand.
* A source's own `#__debug=…` replaces the predefined one, as in
  AmiBlitz3.
* A resident's `#__debug` (AmiBlitz3's `all.res` has one) gets the value
  of the compile.
* `Stop` itself stays as in Blitz Basic 2: without runtime error checking
  it reports "Debugger must be enabled for STOP". Wrap it in
  `CNIF #__debug … CEND` for a program that is also compiled without.

## Intrinsics

Four library functions are compiled as a few instructions in place of
the library call when their argument allows it (OpenSpec spec
`compiler/intrinsics`; the table `intrinsics[]` in
`programs/blitz2/src/eval.c`). The value is the library's, bit for bit,
with and without runtime error checking; the registers the compiled code
relies on (a2, a4 to a7, the data registers held around the call) stay as
they are. a3 stays as it is too, which differs from the original's
`Len` and `Asc` call in one case: as the first string use of a statement
the original loads the string base (`makesbase`, `blitz2.s:10305`) and
its library leaves a3 at the copy, so a3 is the string base afterwards;
the inline code leaves a3 as the previous statement left it. Inside a
string expression both leave a3 where it was. No BASIC program sees the
difference, because every statement starts its string use at the string
base (`setsvars` clears `sbasegot` per statement, `blitz2.s:2927`); only
inline assembler that reads a3 between statements does. Every other use
compiles exactly as before.

| Function | Condition | Inline code |
|---|---|---|
| `Int` | the argument has the type Quick (a variable, an element, a field, any Quick expression) | the integer part truncated towards zero as a Long, 5 instructions; no type word, no call, no `intchk` |
| `Frac` | the argument has the type Quick, and the call is the whole right side of an assignment to a Quick (nothing but `:`, `;` or the end of the line behind it) | the fraction with the sign of the value as a Quick, 11 instructions; no Float, no `qutofl`, `Frac` or `fltoqu` |
| `Len` | the argument is a single string in memory: a plain string variable (a name with `$`: global, local, `Shared`, a parameter), an array element (`a$(i)`), the current element of a List (`l$()`) or a string field (`v\s`, `*p\s`, `v(i)\s`, `ll()\s`, nested, in a field array, through pointers, `\s` with `UsePath`) | the length from the header at -4 of the characters, 0 without memory; no copy into the string work area. The address is computed as for any read of that element, with its runtime checks (the subscripts, the current element); an index can be any expression |
| `Asc` | as `Len` | the first character (0 to 255), -1 for "" and a variable without memory; no copy |

Not intrinsics, compiled with the call as before: `Frac` in an
expression, a condition, an argument or with a Float or Long target (its
Float result is the library's job); `Len` and `Asc` of an expression, a
function result, a literal, an argument in further brackets
(`Len((a$))`) or a string variable named without `$` (`v.s` used as
`v`).

The functions are found by their library token (library and function
number), so a user library with a function of the same name is called,
and only when the loaded library has the form the inline code was
written for: the CD's vallib takes a Float for `Frac`, so the compile with
the CD's libraries keeps that call. Not in constant
expressions and not in direct mode.

The cost (A500, cycles per call of `tests/perf`): `Int` 188.7 -> 63.2,
`Frac` 1316 -> 61.5, `Len` 679 -> 63 and `Asc` 745 -> 99 (and the same at
1000 characters, where the copy cost 8261 and 8327); of an array
element `Len` 713 -> 109, of a field `Len` 687 -> 83 and `Asc` 758 -> 119.

An executable of a program that uses an intrinsic differs from the one of
the build before this change (`tests/README.md`, "The prev build": named
with `-DPREV_INTENDED`) and from the original's (only information since
the originals are compared by output).

## Short branches in the inline assembler

Blitz Basic 2's inline assembler knows the sizes `.b`, `.w` and `.l`;
`.s` is a Syntax Error, and every `Bcc`, `BRA` and `BSR` is a word branch
(4 bytes): a `Bcc` takes any size and ignores it, `BRA` and `BSR` take
none ("Illegal Assembler Instruction Size"). Sources written for other
assemblers or for AmiBlitz3 use `.s` (#1075, user decision of
2026-11-16). blitz2 takes:

| Size | On `Bcc`, `BRA`, `BSR` | On any other instruction |
|---|---|---|
| none | word branch, as in BB2 2.10 | as in BB2 2.10 |
| `.s` | short branch: 2 bytes, the displacement in the low byte of the opcode | the same as `.b` |
| `.b` | short branch, as `.s` | as in BB2 2.10 |
| `.w` | word branch | as in BB2 2.10 |
| `.l` | `Bcc`: word branch, as in BB2 2.10; `BRA`, `BSR`: "Illegal Assembler Instruction Size" (a 32-bit displacement is 68020 only) | as in BB2 2.10 |

A short branch reaches -128 to +126 bytes from the instruction after it.
Its target is resolved at the end of the pass as every operand of the
assembler, so it may lie before or after it. A target out of range, and
the next instruction as target (the displacement 0 marks a word branch on
the 68000), is "Illegal Displacement" at the line of the branch. `DBcc`
is unchanged.

AmiBlitz3 v3.14.0 keeps the branches word branches whatever their size
(`.s` is `.b` there too).

`Bcc.b` changes the executable of a source that the original compiles:
the branch is 2 bytes shorter. Of the CD's sources only
`EXTRAS/LIBSDEV/USERLIBSRC/ROMULUSCRUNCHLIB.BB` has one (32 of them; all
in range, the executable is 64 bytes shorter).

## `Defer`

`Defer <statement>` does not run the statement where it stands, but when the
block around it ends (#1477; OpenSpec spec `compiler/scope-cleanup`):

```
If ReadFile(0,"RAM:data")
  Defer CloseFile 0
  FileInput 0
  a$=Edit$(80)
  DefaultInput
EndIf                           ; CloseFile 0 runs here
```

The runtime and the code the compiler writes: [call-frames.md](call-frames.md),
"Defer".

### What it holds

One call: of a Statement, of the operating system, of a command or a function
of a library (the result is dropped), or `Free` with an object:
`Defer MyCleanup{i}`, `Defer CloseLibrary_ *base`, `Defer CloseFile 0`,
`Defer Free BitMap 0`. The statement is one routine that reads its variables
when it runs.

| Source | Compile error |
|---|---|
| a statement of the compiler (`Goto`, `Return`, `Pop`, `SetErr`, `ClrErr`, `ErrFail`, `Dim`, `End`, `If`, `Use`, a second `Defer` and so on), a label, an assignment, an assembler instruction | "Not allowed in Defer" |
| a Function of the program | "Illegal Procedure Call", as a statement elsewhere |
| `Defer(`: a list of variables is not supported | "Defer with a variable list is not supported" |
| between `SetInt` and `End SetInt` | "Defer not allowed in SetInt" |
| more than 4000 `Defer`s in a procedure or the main program, or Defer blocks that need more than half of the 64 KB for variables (about 900 `Defer`s in a subroutine) | "Too many Defers or SetErrs" |
| a line of the debugger's direct mode (EXC) | "Illegal direct mode command" |

A macro is expanded before: of one that expands to several statements only
the first is deferred, the others run where the `Defer` stands. The line of a
one-line `If` is a block of its own, so in `If f Then Defer CloseFile 0` the
file is closed at the end of that line, at once when nothing follows.

### When it runs

* The block is the innermost `For`, `While`, `Repeat`, `If` or `Select`
  around the `Defer`; each branch of an `If` or `Select`, and the part of a
  `Select` in front of its first `Case`, is a block of its own. Outside every
  block it is the subroutine call, the Statement or Function, or the program. A
  `Defer` in a handler belongs to the block of its `SetErr`. A `Defer` that is
  not reached runs nothing.
* In the body of a loop the statement runs at the end of each pass, in front of
  the `Next`, the `Wend`, the condition of `Until` or the `Forever`.
* A `Goto` out of a block runs the `Defer`s of the blocks it leaves, from the
  inside out; a `Goto` within the block runs none. `Pop For`, `Pop While`, `Pop
  Repeat`, `Pop If` and `Pop Select` run those of their block and of the blocks
  inside it, at the `Pop`.
* `Return` and `Pop Gosub` run all `Defer`s of the subroutine call. A
  Statement or Function runs its own at its end, also at `Statement Return`,
  `Function Return` and `AsmExit`, while its local variables are still there.
* The `Defer` executed last runs first. One that is executed again while it
  still waits in the same call and block changes nothing and keeps its place.
  Each call has its own, also in a recursion. The `Defer`s of a block that was
  left without its end (`On..Goto`, or a block with a `Gosub` in a text with
  `Pop Gosub`) run before those of the block around it.
* A `Goto` out of a `For` without `Pop For` ends the loop: in a program with a
  `Defer` or a `SetErr` that is not empty the compiler writes the missing `Pop
  For` itself and warns (`forleave`), with and without runtime error checking
  ([for-loops.md](for-loops.md)).
* The statements of a `Defer` left by `On..Goto`, or by a `Gosub` in a text with
  `Pop Gosub`, run later: at the latest with the block around it or the call.
* `End` and the end of the source run all open `Defer`s, those of all calls,
  in front of the end of the libraries. With runtime error checking so does the
  end by Ctrl-C at `Print`, `NPrint`, `Edit` or `Edit$` (#43), with return
  code 20; a handler does not start then. `End` or Ctrl-C in a deferred
  statement ends that statement, and the others that still wait run.
* A `Defer` changes neither the result of a Function nor the value of a
  `Select`. A `Return` or `Pop Gosub` that runs one can change the registers.

A `Defer` of a subroutine call that gets no memory for the block of the call
(eight calls by `Gosub` with a `Defer` or `SetErr` at a time need none, further
ones come from `AllocMem`) runs its statement at once and then raises "Out of
Memory!". A `Statement` or `Function` and the main program need no memory for
their `Defer`s.

### Errors

* **A handler takes an error.** The `Defer`s of all calls and blocks inside
  the block of the handler run before the handler, from the inside out. Those
  of its own block and further out wait: the program goes on there.
* **An error in a deferred statement** is a runtime error like any other. The
  statement does not run again. The other `Defer`s that still wait, those of
  the same block included, run as after any other error, or wait for their own
  end. When several fail on the way out, the last error is the one that the
  handler gets or that is reported. At the end of a
  block the handler of that block has ended before its `Defer`s run, so the
  error goes to the handler further out.
* **A deferred statement that fails at `End`, at the end of the source or
  after Ctrl-C** is taken by a handler that is still registered, and the
  program goes on in it.
* **No handler, without the debugger:** all open `Defer`s run, then the error
  is reported as in a program without them. "Out of Memory!" keeps the memory
  of the program for them.
* **No handler, with the debugger** (a run from the editor with runtime error
  checking): the program stops at the error with no `Defer` run, and can go on
  by step, skip or run as without them; they run when their blocks end. Ending
  the program there, or at any other place, by the debugger runs none. A
  deferred statement is shown with its source line, and a step stops at it.

### Limits

Variables and objects:

* A program must not change the variables of a deferred statement between the
  `Defer` and the end of its block: their values there are undefined. The
  object that `Use` has made current is the one at the time the statement runs.
* The statement is compiled for the mode, Blitz or Amiga, that is in force at
  the `Defer`, and runs in the mode the program is in then. With runtime error
  checking a command of one mode raises its error there when the mode differs.

Jumps:

* A loop made of `Goto`s is no block: a `Defer` in it waits once for all
  rounds.
* A program that jumps back into a `For` that a `Goto` without `Pop For` has
  left breaks, since the loop has ended (warning `forenter`). So does one that
  has taken the values of the loop from the stack before the `Goto`, by
  assembler or by a `Pop For` in a block that has ended since (warning
  `popforstay`), as in `If x Then Pop For:y=1` and further down `If y Then Goto
  out`: the compiler writes a second `Pop For`.
* A `Goto` out of a `Select` in front of its first `Case` without `Pop Select`
  leaves the value on the stack. In code that a `Gosub` can run, the `Defer`s
  registered until then are no longer found by the ends of their blocks. When
  the `Goto` also leaves a `For` around the `Select`, the `Pop For` the compiler
  writes finds the value in its way: with runtime error checking "Next without
  For".
* `On..Goto` out of a `For` with values on the stack (every `For` with runtime
  error checking, and one whose end value or step is no constant) gives only the
  warning: the `Defer`s of the call can run later or be lost.
* After `Pop Gosub`, a `Goto` out of the block of the `Gosub` runs none of the
  caller's `Defer`s: its blocks count as not left. (This ends at the next label,
  `SetErr`, `Defer` or `For`.) What a `For` of the caller has
  on the stack stays there, so the ends of the blocks around it no longer find
  their `Defer`s, which run at the end of the program.
* A subroutine in the text of a `For` with values on the stack, whose `Gosub` or
  `Return` stands outside that loop: its `Defer`s can be lost.
* `On..Goto` out of a block and an assembler jump can leave `Defer`s waiting,
  remove them without running, or let them run later in another call. A
  `Statement`, `Function` or subroutine with a `Defer` that leaves with an `RTS`
  of its own is not supported; `AsmExit` leaves a procedure and runs them.

Others: a deep recursion needs more stack (4 bytes and 4 for each `Defer` of the
procedure, and the frame). `SKP` of the debugger on the end of a block passes its
code by, so its `Defer`s can run at the end of another block or be dropped. A
second task that runs BASIC code with a `Defer` (`CreateThread`) is not
supported.

Where no `Defer` runs after an error:

* In a `SetInt` routine: the error is reported and the program ends.
* In supervisor mode: the runtime does not get the error.
* A CPU exception without runtime error checking. With it the exception is the
  runtime error "GURU! - ..." like any other.
* In a run from the editor without the debugger's module
  `blitz2:defaultdbug`: the program ends without a message. `End` and Ctrl-C
  run them.
* With the CD's libraries (errtraplib): the `Defer`s that an error leaves do
  not run, and without a handler none runs. The ends of blocks, passes and
  calls, `End` and the end of the source run them.

A `Defer` in a subroutine that a `SetInt` routine calls is not refused: it
registers nothing, and its statement never runs. The `Defer`s of a `Statement`
or `Function` called there run. A line of the debugger that fails runs none of
the `Defer`s of the calls it has made.

## Includes in blitz2-compiler

Two extensions of the command-line compiler `blitz2-compiler`; the
editor keeps the original's rules.

* **The place of a message inside an include** (#1276). The original
  keeps no line count per include (`blitz2.s:2044` `nextline` counts only
  the main source's lines), so an error or a warning inside an include is
  reported at the line of the `INCLUDE` in the main source.
  `blitz2-compiler` counts the lines of every open include and prints
  the include's name, as the compiler opened it (`INCDIR` and the name of
  the statement), and its line: `inc.bb2:3: Syntax Error`. In a nested
  include the innermost one that has a line read is named (up to 16 open
  includes; a deeper one is placed at the next outer one). Out of memory
  inside an include is placed the same way. The messages about a jump or a
  Pop For that the compiler finds further down ([for-loops.md](for-loops.md),
  "Jumps into and out of loops") name the include and line too, also when
  the include is closed (`host_place`).
* **An `INCLUDE` of a text file** (#1281). The original reads every
  include as tokenised lines ("ascii files may not be INCLUDE'd",
  `docs/documentation.md`); a text file stops the compile with an error
  at the `INCLUDE` line (measured with the port before #1281: "Garbage at
  End of Line"). `blitz2-compiler` tokenises an include that is
  neither TED's tokenised form nor a BB22 source (judged by its contents)
  first, as TED loads a source, and compiles it as the same file
  tokenised.

The executables are the ones the original writes where it compiles the
source; only the console output differs, and sources with text includes
compile.

## The library file and RELOAD ALL LIBS

blitz2 loads the headers of the libraries of `blitz2:acidlibs` at its
start and reads their code from the file when a compile uses it (#1368;
OpenSpec change `acidlibs-on-demand`). The original reads the whole file
at the start and does not look at it again. So the file must stay the one
loaded while blitz2 runs: at the first read of a compile (and of a
direct-mode line) blitz2 checks its size and date against those of the
start, and the compile stops at the current line with

* "Library file not found: blitz2:acidlibs" when the file cannot be
  opened (renamed, deleted, the disk not in a drive);
* "Library file changed: blitz2:acidlibs" when its size or date differ
  from those at the start (another file copied over it, the file cut
  short, its date set);
* "Library file not readable: blitz2:acidlibs" when a read gives fewer
  bytes than asked for.

Out of memory for the read is "Out of Memory", as anywhere in a compile.
The original compiles on with the libraries it loaded at the start.

RELOAD ALL LIBS reloads `blitz2:acidlibs` and `blitz2:deflibs` too, with
their size and date, besides the libraries of `blitz2:userlibs` (the
original reloads only those): after "Library file changed" the next
compile reads the new file.

### Help texts of the libraries

The compiler keeps the headers of `acidlibs` and `deflibs` without their
help texts (about 25 KB of memory), so the token list has an empty help
text for their tokens. TED's Help key shows the help text in the screen
title as before: for a token whose text in the list is empty it asks the
compiler (`b2_helptext(token, buf, size)` of `b2api.h`), which opens the
library file, copies the text out and closes the file again. When the
text cannot be read (the file renamed or replaced after the start, not
readable, out of memory) the call returns 0 and the title shows the name
of the token alone, without a requester; after RELOAD ALL LIBS the text
is shown again. The original keeps every help text in the token list.

### `blitz2:defaultdbug`

The original loads `blitz2:defaultdbug` (the debugger module of a run from
the editor) at the start. blitz2 loads it at the first compile that runs
the program with the debugger and keeps it from then on; a CREATE
EXECUTABLE does not need it. A module that is missing or cannot be loaded
gives no message, as at the original's start: the program runs without the
debugger and the next such compile tries again. A module renamed away
after the start and before that compile is therefore missing (declared in
`docs/blitz2/deviations.md`, `loaddbug`).

## !PANIC! asks a program with the debugger to end

The original's !PANIC! (the gadget of the window "EXECUTING" while a
program runs from the editor) removes the program's process at once:
nothing the program opened is closed, its screens and windows stay, its
files stay locked, its memory stays allocated (#24, not fixed). blitz2
first asks a program that runs with the debugger (runtime error checking)
to end itself (#1437; `shared/progrun/progrun.c` `askend`): the program
ends at its next statement as after Esc in the debugger's window, with its
normal end, also when it is stopped in the port's debugger module. The
window shows "QUITTING!" in place of "EXECUTING" while the editor waits.

* A program that has not begun to end after about two seconds (it waits
  in one statement that does not return, such as `WaitEvent` without an
  event or `VWait 500`) is removed as by the original.
* A program that has begun to end (its debugger has ended) is not
  removed: the editor waits for its end.
* A second !PANIC! while the editor waits removes the program at once.
* A program without the debugger is removed at once, as by the original.
* With the CD's debugger module a running program ends politely; a
  program stopped in that module does not notice the request and is
  removed after the wait.

The debugger library, `dhandlerlib` and the debugger module are not
changed: the editor calls dhandlerlib's service `l6` (debuglib's
`doquit`, what Esc calls) from its own task.

## The launcher assigns `Blitz2:`

The original needs `Blitz2:` assigned before it is started. The launcher
`blitz2` (`programs/blitz2/launcher/launcher.c`), when `Blitz2:` does not
exist (no assign, volume or device of that name), assigns it to the
directory it was started from, before it loads `Blitz2:ted` or
`Blitz2:blitz2-compiler` (#1376): so blitz2 starts from the work disk
with a double-click. The directory is

* from the Workbench, the lock of the first argument of the WBStartup
  message (Kickstart 1.3 too);
* from a CLI on 2.0 and later, `GetProgramDir()`;
* from a CLI on 1.3 (or when `GetProgramDir()` gives none), the
  directory of the command name (`cli_CommandName` locked, its
  `ParentDir()`): `BB2C:blitz2`, `df0:blitz2`, or `blitz2` in the
  current directory.

On 2.0 and later the assign is made with `AssignLock()`, on 1.3 by
`C:Assign` through `Execute()` with the directory's full path (from
`Examine()` and `ParentDir()`, the volume name first), its output to
`NIL:`. It lasts until the next reboot, like one made by hand. An
existing `Blitz2:` is never changed, also when it points to a directory
without `ted`. When no directory is found (on 1.3 a `blitz2` found
through the command path) or the assign fails, the launcher does not
try the load: from a CLI it prints `blitz2: cannot load Blitz2:ted` (or
`Blitz2:blitz2-compiler`) and the hint `blitz2: Assign Blitz2: to the
drawer of blitz2`, return code 20; from the Workbench it replies the
message. `ted` and `blitz2-compiler` are unchanged.

## RunErrsOff and RunErrsOn switch only the checks

With runtime error checking the layout of the calls (the frames and the
list of the active Gosubs, [call-frames.md](call-frames.md)) is decided by
the option at the start of the compile, once for the whole program.
The same option (`chklayout` in `compile.c`) decides what Data, For, the
mode statements and SetInt routines leave in the program or on the
stack ([below](#the-layout-beside-the-calls), #1438).
`RunErrsOff` and `RunErrsOn` switch only the checks. For a call these are the stack
check in front of a Gosub and On..Gosub, and the check of Return and
Pop Gosub (OpenSpec spec `compiler/call-frames`, #1439).

A Gosub and its Return, or its Pop Gosub, can lie on different sides of the
directives, and a procedure defined between them has the same frame as any
other. The program does the same as without the directives, with the
stack balanced:

```
Goto start
RunErrsOff
.hello
  NPrint "in the subroutine"
  Return
RunErrsOn
.start
Gosub hello                 ; checked Gosub, unchecked Return
NPrint "back"
```

**The original** makes the Gosub itself depend on the directive: the word
`gS` is pushed only in a checked section. From a checked Gosub to an
unchecked Return or Pop Gosub that word stays on the stack,
a7 is 2 too low afterwards; from an unchecked Gosub to a checked Return,
or from an unchecked one to a checked Pop Gosub, the check finds no marker
and the runtime error "Return without Gosub" is raised (also at the inner
Return of a checked Gosub that contains an unchecked one). A procedure
without parameters and locals has no frame there whatever the directives
say. These sources give wrong stacks or an error in the original and work
with the port. The executables of programs with runtime error checking
differ from the original's in every Gosub and every procedure
([deviations.md](deviations.md), kind **B** row "chklayout").

Assembler that changes A4 must restore it before the next Basic statement
with runtime error checking; the rule and the libraries that break it:
[call-frames.md](call-frames.md), "The rule for A4".

The test `tests/blitz2/runerrs-calls` (`extension = 1439`) runs each case
with the port's compiler and declares the original's values.

### The layout beside the calls

Spec `compiler/runtime-check-directives`. In a program compiled with
runtime error checking, on either side of the directives:

| Statement | Always there | Only in a checked section | The original behind `RunErrsOff` |
|---|---|---|---|
| Data | the type word `D`, type in front of each value (`pdt`) | | no type word |
| Read | takes the type word | compares it (`datachk`) | reads the type word of a checked Data as the value; a checked Read of unchecked Data: "Data type mismatch" |
| For, Next, Pop For | the entry of the loop in the list of open loops ([for-loops.md](for-loops.md)) | Next and Pop For check it, the stack check of For | the word `fO`, which For pushes and Next compares in a checked section, is missing: from a checked For to an unchecked Next a7 is 2 too low; the reverse: "Next without For" |
| Select, Case, Default, End Select, Pop Select | nothing: the layout is the same in every program, and there is no check (#1441, [deviations.md](deviations.md)) | | the word `sE`, which Select pushes and the others compare in a checked section, is missing: from a checked Select to an unchecked End Select a7 is 2 too low; the reverse: "End Select/Case/Default without Select" |
| BLITZ, AMIGA, QAMIGA | the mode is written to the mode flag | commands for one mode test the flag | the flag keeps the old mode: "Command only available in BLITZ mode!" (or AMIGA) at a checked command further down |
| SetInt | `gosup`, TRAP #2 and TRAP #3, `gouse` | | none of them |

SetInt routines are prepared in unchecked sections too because `RunErrsOn`
in the routine, or a procedure it calls, can bring traps, which come in
supervisor mode there. It costs two calls per interrupt.

A Statement or Function has the debugger's records (TRAP #4 with two longs,
TRAP #5) when it starts in a checked section (`proctraps`, `tokens2.c`),
wherever it ends. The original asks at the end again: for a procedure that
starts unchecked and ends checked the compiler writes two longs to the
address of an earlier procedure, or to 0 and 4, and the machine halts.

Unchanged: no TRAP #1 per statement in an unchecked section, so it runs
without the debugger's stops and can run in supervisor mode; `Stop` is a
compile error there. The executable of a program without the directives, and
of one compiled without runtime error checking, is the same as before.
The bytes of Data are for Read and Restore only; a program that reads them
through the address of a label finds the type words in both kinds of section.

The tests: `runerrs-layout`, `runerrs-modes`, `runerrs-procedures`
(`extension = 1438`), `runerrs-setint`, `runerrs-inline` and `runerrs-off`
in `tests/blitz2`.

A library whose first command stands in an unchecked section is linked with
its error checks all the same, in a program compiled with runtime error
checking; they are called in the checked sections. The original leaves them
out, and a checked command of the library crashes (fixed, #1446;
[deviations.md](deviations.md)).

## Tests

* `Defer`: `tests/blitz2/defer-*` (`extension = 1477`) and `debugger_defer`
  (`tests/debugger/`);
* the library file: `blitz2_libfile_renamed__renamed` (renamed after the
  start: "not found"; renamed back: it compiles),
  `blitz2_libfile_resized__resized` (a longer file copied over it:
  "changed"; RELOAD ALL LIBS, then it compiles),
  `blitz2_libfile_truncated__truncated` (cut short: "changed"),
  `blitz2_libfile_redated__redated` (its date set: "changed"; RELOAD ALL
  LIBS, then it compiles), `blitz2_libfile_readfail__readfail` (a read
  error at the first read of a compile: "not readable"); each with the
  cell of the original (blitz2 1.95, which compiles throughout) as
  declared deviations (`tests/blitz2/`; the file is changed by command
  lines of tedstub between the compiles, `cli=` of `jobline`, the read
  error is inject's `readfail`). Out of memory at the read has no test
  (`openspec/changes/archive/2026-12-13-acidlibs-on-demand/reports/access-sites.md`);
* `defaultdbug-unloaded`, `defaultdbug-restored` and `defaultdbug-kept`
  (`tests/blitz2/`): the module removed before the first compile that needs
  it, restored for the next, and kept once loaded;
* !PANIC! with the debugger: `debugger_politerun`, `debugger_politestop`,
  `debugger_panicwait`, `debugger_panictwice`, `debugger_panicnodbg`,
  `debugger_politecd` (the CD's module) and `debugger_polite_ks13`
  (Kickstart 1.3), each with a twin (`tests/debugger/`; `tests/README.md`,
  "The debugger");
* the help text from the file: `helptext-file`, `helptext-kept` and
  `helptext-readfail` (`tests/blitz2/`), the `ted_ab` script
  `36-help-libfile` and the host test `programs/ted/tests/host/test_help.cpp`
  (the Help key's call and the name alone);
* `blitz2_debug_on__debug`, `blitz2_debug_off__release`, `blitz2_stop_off__stop_off`
  (`tests/blitz2/`; the section "emulator tests" of `tests/README.md`
  describes how they run);
* the intrinsics: `blitz2_intrinsic_int__CASE`, `_frac__CASE`,
  `_len__CASE`, `_asc__CASE`, `_len_path__CASE` (the values and no call;
  `_len_path`: `Len` and `Asc` of elements and fields, at every depth of
  an expression and inside string expressions), `blitz2_expr_string_len__CASE`
  and `_len_error__CASE` (the values and the runtime errors of each kind of
  argument) and
  `_int_lib__CASE`, `_frac_lib__CASE`, `_len_lib__CASE` (where the call
  stays), each without and with runtime error checking (`tests/blitz2/`,
  tests of the BASIC test model: the programs count the JSRs between two
  labels around the statement and check the count; the self test
  `blitz2_selftest_intrinsic_selftest_wrong` must come out FAILED); the cycles
  in `tests/perf/budgets.txt` (`bmath.int`, `.intn`, `.frac`, `.fracn`,
  `bstr.len`, `.asc` and their lines at 10, 100 and 1000 characters, `bstr.lenel` to
  `.ascfld` and `.lenptr` to `.asclist`);
* the short branches: `blitz2_asm_short_branch__branches` (short branches forward
  and backward, taken and run, their opcode words and sizes, the limits
  +126 and -128, `.w`, no suffix, `Bcc.l`, `MOVE.s`),
  `blitz2_asm_short_range_fwd__range_fwd`, `blitz2_asm_short_range_back__range_back` and `blitz2_asm_short_zero__zero` (the errors).
* the includes of `blitz2-compiler`: the cases `incerr`, `incwarn`,
  `incnest`, `incnest_out` (#1276) and `inctext_err`, `inctext_warn`
  (#1281; `inctext_warn` gives the executable of `incwarn`) of
  `blitz2_compiler_cli`, each with its twin
  `blitz2_compiler_cli_broken_NAME` (`tests/blitz2/compiler-cli/`; the
  original's behaviour is named in each source's header, the harness has
  no cell of the original).
* the launcher's assign of `Blitz2:` (#1376): `release_autoassign_a500`,
  `release_autoassign_a1200` and the twin `release_autoassign_broken`
  (`tests/release/autoassign.cmake`, label `release`): blitz2 started
  from the work disk without `Blitz2:` from a CLI, through the path
  (A1200) and from its icon, an existing `Blitz2:` left as it is, the
  hint on 1.3.
