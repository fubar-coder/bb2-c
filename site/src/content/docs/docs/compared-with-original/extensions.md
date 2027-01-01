---
title: Extensions
description: What the compiler of the BB2 C port accepts beyond Blitz Basic 2,
  the rule that keeps old sources unchanged, the four functions it compiles
  faster, the faster strings, the animations LoadShape loads, windows in the Workbench's
  colours, the original's products, the editor's keys across lines and
  mouse wheel, the clean end of a program by !PANIC!, the debugger module,
  the error handlers of blocks and subroutines, the statement Defer,
  the frames of a program with runtime error checking, and the forms the
  original refused that fixes of bugs compile.
sidebar:
  order: 8
prev:
  link: /docs/compared-with-original/libraries/
  label: Libraries
aliases:
  - /docs/compared-with-original/new-errors/refused-forms/
  - /docs/compared-with-original/editor/
  - /docs/compared-with-original/fixed-bugs/editor/
anchorMoves:
  latin1-in-strings: language
  latin1-outside-string: language
---

Before this page you should know how the compiler options work
([The editor and the compiler](/docs/how-blitz2-works/editor-and-compiler/)).

The compiler of the BB2 C port follows one rule for everything it adds:
an extension may only give a meaning to a source that the original
refuses. A source that compiles with Blitz Basic 2 compiles to a program
that does the same with the port, extensions or not. There are two exceptions.
One is `SetErr`: an error handler belongs to its block, so a program that uses
`SetErr` can take another way than with the original
([Error handlers belong to their block](#error-handlers)). The other is the new word
`Defer`: a program that uses it as a name of its own no longer compiles
([Defer](#defer)). The port's
executable differs on purpose, in some places for speed: a few
functions are compiled as inline code
([Faster Int, Frac, Len and Asc](#faster-int-frac-len-and-asc)),
strings are copied less often ([Faster strings](#faster-strings)),
and a branch with the size `.b` in inline assembler is a short branch
([Short branches in inline assembler](#short-branches-in-inline-assembler)).
The code of `For` loops and of `Select` is the port's own as well: it is
faster, and a `Select` can be left without `Pop Select`
([Leaving a Select without Pop Select](#leaving-a-select)).
Another difference is the frames of a program with runtime error checking,
which are not for speed, and the rule that assembler restores a4
([RunErrsOff and RunErrsOn switch only the checks](#runerrsoff-and-runerrson-switch-only-the-checks)).

The libraries add to Blitz Basic 2 in the same way: `LoadShape` loads
animations that the original stopped with a runtime error
([Animations of every interleave in LoadShape](#animations-of-every-interleave-in-loadshape)).
One addition of the libraries changes how existing programs look: a
window with the pens `-1,-1` takes the Workbench's colours on every
Kickstart
([Windows in the Workbench's colours](#windows-in-the-workbenchs-colours)).
Two new functions give the original's long and quick products that do
not fit, for programs that depend on them
([The original's products](#the-originals-products)).
The editor splits and joins lines with Return, Del and Backspace and
scrolls with the mouse wheel ([The editor](#the-editor)). The debugger
module, the window that shows a program stopped with runtime error
checking, is the port's own, with a few additions to the original's
([The debugger module](#the-debugger-module)).
A few fixes of bugs, finally, compile sources that the original refused
([Forms the original refused](#forms-the-original-refused)).

## #__debug: is runtime error checking on?

`#__debug` is a constant that the compiler defines itself. Its value is
−1 when the program is compiled with runtime error checking (the option
**Runtime Error Debugger**) and 0 without it. The original compiler does
not know it and reports "Constant Not Found".

Its use is code that should exist only in a program compiled for
debugging. Put it between `CNIF` and `CEND`:

```basic
CNIF #__debug
  NPrint "only with runtime error checking"
CEND
```

Compiled with runtime error checking, the program prints the line;
compiled without it, the line is not in the program at all.

Some details:

* `#__debug` can be used wherever a constant can: in expressions, in
  `CNIF`, in the definition of other constants and as an operand of the
  inline assembler.
* Its value comes from the option at the start of the compile. A
  `RunErrsOff` in the source does not change it.
* A source that defines `#__debug` itself, with `#__debug=...`, uses its
  own value instead.
* `Stop` keeps its behaviour: without runtime error checking the compiler
  reports "Debugger must be enabled for STOP". A program that is compiled
  both ways can put its `Stop` between `CNIF #__debug` and `CEND`.

The name and the values are those of AmiBlitz3, so a source that uses
`#__debug` means the same with both.

## Faster Int, Frac, Len and Asc

Four functions of the libraries are compiled as a few instructions in
the program, instead of a call of the library, when their argument
allows it. The result is the library's, to the last bit, with and
without runtime error checking; only the executable is different, and
the program is faster:

| Function | Compiled inline when | Cycles per call on an A500, call → inline |
|---|---|---|
| `Int` | the argument is a Quick | 189 → 63 |
| `Frac` | the argument is a Quick and the call is all of the right side of an assignment to a Quick, as in `q2=Frac(q1)` | 1316 → 62 |
| `Len` | the argument is a string variable, an array element or a field of a NewType, as in `Len(a$)`, `Len(s$(i))` and `Len(*p\name)` | 679 → 63 |
| `Asc` | as for `Len`, for example `Asc(a$)` | 745 → 99 |

The cycles of `Len` and `Asc` are those of a variable with 21 characters.
An array element or a field takes a little longer, because the program has
to find it first: `Len(s$(3))` takes 109 cycles. The index can be any
expression, and runtime error checking still checks it. The inline code
does not copy the string, so its time does not depend on the length: `Len`
of a string variable takes 63 cycles with 1000 characters too, where the
call takes 8261.

The library is still called for:

* `Frac` inside a larger expression, a condition or `Print`, or with a
  Float or Long target;
* `Len` and `Asc` of an expression (`Len(a$+b$)`), of the result of a
  function (`Len(Left$(a$,2))`) or of a literal (`Len("abc")`).

## Faster strings

The original builds every string expression in a buffer. For `r$=a$` it
copies `a$` into the buffer and from there into `r$`, and for `If a$=b$` it
copies both strings before it compares them. The port reads a string where
it is when that needs no function call: a literal, a variable, an array
element or a field of a NewType, also through a pointer or in a List. The
results are the same, but the program makes fewer copies and is faster in
these places:

* **Assigning one string** to a variable or a field, as in `r$=a$`,
  `r$="Hello"`, `r$=s$(i)` or `*p\name=a$`: the characters are copied once
  instead of twice.
* **Joining two strings**, as in `r$=a$+b$` or `r$="Name: "+a$`: both parts
  are copied directly into the target.
* **Comparing strings**, as in `If a$=b$` or `While s$(i)<s$(j)`: nothing is
  copied. If one side has to be built first, as in `If a$=UCase$(b$)`, only
  that side goes through the buffer. The left string is also copied when the
  right side calls something that could change it, such as a Function of the
  program.
* **`Case` in a `Select` with a string**, as in `Case "yes"`: the string of
  the `Select` is copied once, the strings of the `Case` lines are not.

With strings of 21 characters on an A500, `r$=a$` takes 459 cycles (1368 in
the original), and `If a$=b$` with two equal strings 746 (2931 in the
original).

Some statements that look similar still build the string in the buffer and
are not faster for this:

* appending, as in `a$=a$+b$`, and every other joining whose target is also
  one of its parts. The whole string is copied each time, so a loop that
  appends to a long string stays slow;
* joining through a pointer, as in `*p\name=a$+b$` or `r$=*p\name+a$`,
  because the pointer may lead to a string that is target and part at once;
* joining three or more strings, or joining with the result of a function,
  as in `r$="No. "+Str$(n)`;
* an assignment to an array element, to the current element of a List or to
  a field of one, as in `s$(i)=a$`.

## Short branches in inline assembler

The inline assembler of Blitz Basic 2 makes every branch (`BRA`, `BSR`,
`BEQ`, `BNE` and the other `Bcc`) a word branch of 4 bytes. It does not
know the size `.s`, which most other assemblers use for a short branch:
`BEQ.s` is a "Syntax Error". The port's compiler takes the sizes on a
branch as other assemblers do:

| Size | `BRA`, `BSR`, `Bcc` | Other instructions |
|---|---|---|
| none | word branch, as before | as before |
| `.s` or `.b` | short branch: 2 bytes | `.s` is the same as `.b` |
| `.w` | word branch | as before |
| `.l` | `Bcc`: word branch, as before; `BRA`, `BSR`: "Illegal Assembler Instruction Size" | as before |

A short branch reaches from 128 bytes back to 126 bytes ahead of the
instruction after it, and its target may come before or after it. A
target further away is the error "Illegal Displacement" at the line of
the branch, and so is the next instruction as target: the 68000 cannot
encode a short branch there.

```basic
MOVEQ #1,d0
l1:
BNE.s l2
MOVEQ #0,d0
l2:
PutReg d0,a.l
NPrint a," ",?l2-?l1
End
```

prints `1 4`: the branch is taken, and the branch and the `MOVEQ` take 4
bytes, where the word branch took 6.

The original accepted `.b` on a `Bcc` and made a word branch of it. With
the port, such a source compiles to a short branch, which does the same
and is 2 bytes shorter; if its target is too far away for a short branch,
the port reports "Illegal Displacement". Use `.w`, or no size, for a
word branch. Of the sources on the Blitz Basic 2 CD, one library source
uses `Bcc.b`; all its branches are in range.

## Animations of every interleave in LoadShape

An IFF ANIM file stores each frame as the differences from an earlier
frame, and the header of each frame says which one: its *interleave*. An
interleave of 1 means the frame before it, a number n means n frames
back, and 0, the default of the ANIM specification, means two frames
back. Most ANIM files use 0, because players show them with two
alternating screens (double buffering).

The original `LoadShape` takes only the interleave 1. Any other value
stops the loading after the first frame with the runtime error "Illegal
ANIM interleave value". The port's `LoadShape` takes every value as the
specification defines it, frame by frame, so such an animation loads
completely, each frame into its own shape. A frame with fewer frames
before it than its interleave asks for, such as the second frame of an
animation with the interleave 0, is made from the first frame, as a
player starts both screens with it. An animation with the interleave 1
loads as before.

The command reference describes `LoadShape` with its limits
([shapeslib](/docs/libraries/commands/shapeslib/#loadshape)).

## Windows in the Workbench's colours

The last two arguments of `Window` are the window's pens: the colours
of its title bar and of its menus. The pens that look right differ
between the Kickstarts, because the Workbench of Kickstart 1.3 has
other colours than that of 2.0 and later: `1,2`, the pens of most
Blitz Basic 2 programs, give the Workbench's look from Kickstart 2.0
on, but a black title bar and black menus with white texts on 1.3.

With the pens `-1,-1` the port gives a window the Workbench's look on
every Kickstart:

* Kickstart 3.0 and later: the pens of the screen's title bar, and the
  menus in the Workbench's new look (as `1,2` on the Workbench).
* Kickstart 1.3 and 2.x: the screen's own pens, which Intuition takes
  for -1: blue on white on 1.3, light texts on a black menu on 2.x, as
  the Workbench's own menus there.

`WindowTags` does the same when its tags give no pens. The menu items
of a program that never uses `MenuColour` get, at `SetMenu`, the
window's detail pen where their colour 1 would be the colour of the
menu itself and could not be seen. A program with the pens `1,2`, and
a program that uses `MenuColour`, looks as before.

The original passes -1 to Intuition on every Kickstart: from 2.0 on a
black menu bar, and with the default item colour 1 black texts on black.
The examples of the release open their windows with `-1,-1`. The command
reference describes the pens with `Window`
([windowslib](/docs/libraries/commands/windowslib/#window)) and
`MenuColour`
([menuslib](/docs/libraries/commands/menuslib/#menucolour)).

## The original's products {#the-originals-products}

The original multiplied longs and quicks wrongly when the product did not
fit: it added part of the lost high bits back into the result. The port
fixed that
([lmullib](/docs/compared-with-original/libraries/commands/lmullib/#old-products)),
which changes the numbers of a program that lets a product overflow on
purpose, such as its own random number generator `seed=seed*69069+1`.
The library `bb2mullib`, new in the port, gives such a program the
original's products back: `LMulBB2(a,b)` for longs and `QMulBB2(a,b)`
for quicks run the original's multiplication routines unchanged and take
about as long as the original's `*`. `seed=LMulBB2(seed,69069)+1` gives
the original's sequence; the `*` operator keeps the port's products.

The command reference describes both
([bb2mullib](/docs/libraries/commands/bb2mullib/)).

## The editor {#the-editor}

The port's editor is TED 1.1, the editor of Blitz Basic 2, and behaves
like it, with two additions: three keys work across lines, and the mouse
wheel scrolls the text. Both are described with the other keys of the
editor in [Typing and moving around](/docs/editor/editing/). It also
draws a short move of the scroll bar faster than the original, and its
!PANIC! lets a program with runtime error checking end cleanly.

### Return, Del and Backspace at the ends of a line {#return-del-backspace}

The original editor works on one line at a time, as its manual describes,
and the port makes three keys work across lines as in most other editors.

**In the original**

* Return opens a new, empty line below the cursor line wherever the
  cursor is; the text behind the cursor stays where it is. Only
  Shift + Return splits the line, and the cursor stays on the upper line.
* Del behind the last character of a line, or in an empty line, does
  nothing visible; the lines below never move up.
* Backspace at the start of a line does nothing.

Lines are joined only with JOIN (Amiga-J).

**With the port**

* Return splits the line at the cursor and puts the cursor at the start
  of the new line; at the start of a line the whole line moves down. At
  the end of a line it opens a new, empty line, as before.
  Shift + Return splits as in the original, the cursor staying on the
  upper line.
* Del behind the last character of a line, or in an empty line, joins
  the next line to it.
* Backspace at the start of a line joins the line to the end of the line
  above.

Del and Backspace join as JOIN does and refuse in the same way: with a
beep when the two lines would be longer than 128 characters together,
and nothing happens on the last or the first line. The editor has no undo, and a held Del or
Backspace goes on joining one line after the other.

Issue: [Return breaks the line at the cursor; Del and Backspace join lines (#1377)](https://github.com/fubar-coder/bb2-c/issues/1377).

### The mouse wheel {#mouse-wheel}

The original editor ignores the wheel of a wheel mouse. In the port, each
notch scrolls the text by three lines, as long as there is text beyond the screen; the
cursor keeps its place on the screen. Notches that arrive while the
editor is still busy are taken together: the text scrolls once by all of
them, so it stops when the wheel stops. The wheel works with a mouse
driver that reports it as NewMouse drivers do, and in an emulator such
as Amiberry with the wheel of the PC's mouse.

Issue: [Home/End/PgUp/PgDn and the mouse wheel (#1378)](https://github.com/fubar-coder/bb2-c/issues/1378).

### Short moves of the scroll bar {#short-scroll-moves}

The original editor draws the whole page of text again whenever the top
line of the screen changes: for every step of the vertical scroll bar's
knob, and when GOTO, a search or TOP and BOTTOM move the text. In the
port, when the text moves by fewer rows than the screen holds, the
editor scrolls it and draws only the rows that come in, so the text
follows the knob faster. A jump of a whole screen or more draws the page
again. What the screen shows afterwards is the same as in the original.

Issue: [The vertical scrollbar redraws the whole text for a move of a few rows (#1386)](https://github.com/fubar-coder/bb2-c/issues/1386).

### !PANIC! lets a program with runtime error checking end itself {#panic-polite-end}

While a program runs from the editor, a requester shows "EXECUTING" with
a !PANIC! button, the way out of a program that does not end.

**In the original**, !PANIC! removes the program at once. Nothing the
program opened is closed: its screens and windows stay, its files stay
locked and its memory stays allocated.

**With the port**, when the program was compiled with runtime error
checking, !PANIC! first asks it to end. The program stops at its next
statement and ends as after Esc in the debugger's window: its screens,
windows and files are closed and its memory is freed, and the editor
goes on as after a normal end. This usually takes a fraction of a
second; while the editor waits, the requester shows "QUITTING!" instead
of "EXECUTING". It works also while the program is stopped in the
debugger.

* A program that does not reach its next statement, because it waits in
  one statement that does not return (`WaitEvent` without an event, a
  long `VWait`), is removed without cleanup after about two seconds, as
  the original removes it.
  A program that has already begun to end is left to finish.
* A second click on !PANIC! while the editor waits removes the program
  at once.
* A program compiled without runtime error checking is removed at once,
  as in the original.
* With the debugger module of the Blitz Basic 2 CD instead of the port's
  own, a program stopped in the debugger does not notice the request and
  is removed after the wait.

Issue: [!PANIC! removes a running program without letting it close its files, screens and windows (#1437)](https://github.com/fubar-coder/bb2-c/issues/1437).

## The debugger module {#the-debugger-module}

The debugger module, the window "Blitz Debugger" that shows a program
run from the editor when it stops, is the port's own. The module of
Blitz Basic 2.1 is not available as a source that may be shipped, so the
port has a module written in C after the original's behaviour, with the
original's gadgets. It adds OVR, which steps over a procedure, a
subroutine or a loop, and a help in its title bar. The page
[The debugger](/docs/editor/debugger/) describes the module, and its
section
[Differences from the original](/docs/editor/debugger/#differences-from-the-original)
lists what a user of the original notices.

## RunErrsOff and RunErrsOn switch only the checks

`RunErrsOff` and `RunErrsOn` turn the runtime checks off and on for the
lines between them
([Directives](/docs/language/directives/)). In the original, they also
changed what a `Gosub` leaves on the stack, so a `Gosub` on one side and
its `Return` on the other did not fit together: a checked `Gosub` with an
unchecked `Return` or `Pop Gosub` left two bytes on the stack, and an
unchecked `Gosub` with a checked `Return` or `Pop Gosub` was the runtime
error "Return without Gosub".

With the port, the directives switch only the checks. A `Gosub` and its
`Return` or `Pop Gosub` can lie on different sides of them, and the
program runs as it would without the directives:

```basic
Goto start
RunErrsOff
.hello
NPrint "in the subroutine"
Return                   ; unchecked
RunErrsOn
.start
Gosub hello              ; checked
NPrint "back"
```

The same holds for the other statements that belong together. In the
original, these also went wrong when a directive stood between them:

* a `Read` of `Data` from the other side got wrong values, or stopped with
  "Data type mismatch";
* a `For` and its `Next` or `Pop For`, and a `Select` and its `Case` or
  `End Select`, left two bytes on the stack or stopped with "Next without
  For" or "End Select/Case/Default without Select";
* after `BLITZ` or `AMIGA` between the directives, a checked command
  further down stopped with "Command only available in BLITZ mode!" or
  "... AMIGA mode!", although the program was in that mode;
* a `Function` or `Statement` that began after `RunErrsOff` and ended after
  `RunErrsOn` crashed the compiler.

With the port, all of them work as they do without the directives. A
library whose first command stands between the directives also keeps its
checks for its commands in the checked lines further down
([Runtime error checking](/docs/compared-with-original/compiled-programs/#runtime-error-checking)).

A program compiled with runtime error checking also has a frame on a4 in
the main program and in every procedure, with
[the lists of the active `Gosub`s and the open `For` loops](/docs/blitz2-internals/gosub-and-loop-lists/),
which a program compiled without it does not have. Assembler that changes a4 must restore it before the next Basic statement
([Assembler and runtime error checking](/docs/language/inline-assembler/#assembler-and-runtime-error-checking)).
The executables compiled with runtime error checking differ from the
original's for this; a program compiled without it has no such frame.

## Error handlers belong to their block {#error-handlers}

The original has one error handler for the whole program. Every `SetErr`
replaces it, every `ClrErr` removes it, and it does not matter where they
stand. In the port a handler belongs to the block or the subroutine its
`SetErr` is written in, and handlers can lie inside one another
([Error handlers: SetErr](/docs/language/program-flow/#error-handlers-seterr);
every case with examples:
[Error handlers in depth](/docs/language/error-handlers/)).
This changes programs that use `SetErr`. "Ends the program" means that the
debugger or a requester shows the error; without runtime error checking the
program crashes instead:

| | Original | Port |
|---|---|---|
| The handler reaches `End SetErr` | The program goes on behind `End SetErr`. | The error goes to the handler around. Without one it ends the program. |
| `ErrFail` in a handler | The error ends the program. | The error goes to the handler around. Without one it ends the program. |
| `ErrFail` elsewhere | The last error ends the program. | A compile error, "ErrFail outside SetErr". |
| The block or the subroutine with the `SetErr` ends | The handler stays. | The handler ends; the one before applies again. |
| The next pass of the loop with the `SetErr` begins | The handler stays. | The handler has ended with its pass; up to the `SetErr` the one outside the loop applies. |
| `ClrErr` | Removes the handler of the program. | Removes only the handler of its own block or subroutine. |
| `SetErr` with nothing in it | The program goes on behind it after an error. | No handler. |
| `Goto` out of a `For` without `Pop For`, in a program with a `SetErr` that is not empty | The loop keeps its values on the stack. | The compiler adds the `Pop For` and warns. The loop is over. |

**What to change.** A program that has one `SetErr` at its start, outside every
block, with a handler that leaves with `End` or `Goto`, usually needs no change.
Only the last of these four points concerns it too. Check the others for all of them:

* **The program goes on behind `End SetErr`.** With the port the
  error ends the program there. Write a `Goto` to a label in that place into the
  handler:

  ```basic
  SetErr
    failed=1
    Goto goon              ; needed with the port
  End SetErr
  goon:
  ```

  A source with this `Goto` does the same with both compilers.
* **The handler is installed in a loop, an `If` or a subroutine, but meant for
  the code behind it.** Write the `SetErr` in front of the loop or the `If`, or
  into the main program instead of the subroutine
  ([One handler for the whole program](/docs/language/program-flow/#one-handler-for-the-whole-program)).
* **A `ClrErr` stands in another block or subroutine than its `SetErr`.** Write
  it into the block of the `SetErr`. blitz2-compiler finds a `ClrErr` in a block
  without a `SetErr` with the
  [warning](/docs/how-blitz2-works/editor-and-compiler/#warnings) `clrerrscope`.
* **The program leaves a `For` loop with `Goto` and jumps back into it, or takes the
  values of the loop off the stack with assembler.** Both go wrong with the `Pop For`
  that the port adds. Jump to the `For` instead of into the loop, and write `Pop For` in
  place of the assembler
  ([A missing Pop For](/docs/language/program-flow/#a-missing-pop-for)).

The port also refuses a few sources that the original compiled: a block that
begins in front of a `SetErr` and ends in its handler ("Block ends inside
SetErr") or begins in the handler and ends behind it ("End SetErr inside
another block"), a `SetErr` in the code of an interrupt ("SetErr not allowed
in SetInt"), and an `ErrFail` that does not stand in a handler ("ErrFail outside
SetErr"). None of the programs on the Blitz Basic 2 CD does this.

That the original kept the handler of a `For` loop and of a subroutine was also
a bug, because the handler then started on a part of the stack that was used
for something else
([Error handlers](/docs/compared-with-original/compiled-programs/#error-handlers)).

A program without `SetErr` is compiled as before.

Issues: [Error handlers belong to their block (#1466)](https://github.com/fubar-coder/bb2-c/issues/1466),
[A handler ends with the pass of its loop, and ErrFail stands only in a handler (#1475)](https://github.com/fubar-coder/bb2-c/issues/1475).

## Defer: clean up at the end of a block {#defer}

`Defer` keeps a call back until the program leaves the block, subroutine or
procedure in which it stands:

```blitzbasic
If WriteFile(0,"RAM:example")
  Defer CloseFile 0
  FileOutput 0
  NPrint "Hello"
  DefaultOutput
EndIf                          ; closes the file
End
```

The call is made on every way out, also by `Goto`, `Return` and `End`, and when a
handler of `SetErr` further out takes an error. What can be deferred, in
which order several `Defer`s run, what it costs, and the limits are on
[Cleaning up with Defer](/docs/language/defer/).

As with `SetErr`, the compiler adds a missing `Pop For` in front of a `Goto` out of a
`For` loop in such a program
([A missing Pop For](/docs/language/program-flow/#a-missing-pop-for)).

The original does not know the word and refuses such a program. A program that
must compile with both cannot use it.

**What to change.** `Defer` is a built-in word of the port, in upper or lower
case. A program that uses it as the name of a variable, a constant, a procedure, a macro, a
field of a NewType or a label gives a "Syntax Error" in the line of the name.
Give it another name. `deferred` and `defer_all` stay names, but
`defer1` does not: a digit does not make it a longer word. In an old source
saved [tokenised](/docs/how-blitz2-works/tokens/), the name is still plain text and compiles
until the editor tokenises its line again, when you leave the line. None of the
programs on the Blitz Basic 2 CD uses the name.

Issue: [Defer: run a statement when its block ends (#1477)](https://github.com/fubar-coder/bb2-c/issues/1477).

## Leaving a Select without Pop Select {#leaving-a-select}

In the port the part of a `Case` or of `Default` can be left with `Goto` or
`Return` alone. The original keeps the value of the `Select` on the stack
until `End Select`, so there the program needs a `Pop Select` first; without
it a `Return` jumps to a wrong address. A source with the `Pop Select`
compiles with both. Only code between `Select` and its first `Case` still
needs it ([Leaving a Select](/docs/language/program-flow/#leaving-a-select)).

## Forms the original refused {#forms-the-original-refused}

A few fixes of bugs give a meaning to a source that the original
refused, as an extension does, and follow the same rule: a source that
the original compiled keeps its meaning. `Frac` of a string is one of
them
([`Frac` of a string](/docs/compared-with-original/libraries/commands/vallib/#frac-string));
the others are below.

The outputs shown were recorded in an emulator. The original is Blitz
Basic 2 built from its published source, with the libraries of the
Blitz Basic 2 CD. An error is shown with the line number the compiler
reported, counted in the program as it is shown here.
### A bit operator with a constant with a fraction {#bit-operator-fraction}

**What happened.** Under a Word, Long or Float type so far the original
made a constant with a fraction a Float, and a Float has no `AND`, `OR`,
`EOR` or `NOT`:

```basic
vw.w=1000 : rw.w=0
rw=vw OR 1.5 : NPrint rw
End
```

stopped with "Illegal Operator for Type" in line 2.

**With the port.** `AND`, `OR`, `EOR` and `NOT` take the whole part of a
constant with a fraction, rounded down, in every type: the program
prints `1001` (1000 OR 1). The same holds for the count of a shift,
`x.w=x LSL 2.0` is 12 for `x=3`, and for the bit number of `BitTst`,
`BitSet`, `BitClr` and `BitChg`. Where a fraction is cut off,
blitz2-compiler gives the warning `constfrac`. A Float variable, and a
number with a point that is a Float, such as `vw OR 0.1`, are still
refused
([Expression type system](/docs/compared-with-original/expressions/type-system/#bit-operators)).

**What to change.** Nothing. A source that must also compile with the
original writes the whole number, `vw OR 1`.

Issue: [The type of an operation depends on the order of its operands and its place in a chain (#1216)](https://github.com/fubar-coder/bb2-c/issues/1216).

### Large constants beside a Quick {#large-constants-beside-a-quick}

**What happened.** A Quick holds numbers from -32768 to just below
32768. The original read a constant beyond that range beside a Quick in
a way that lost its value. A constant with a point became a Float, which
keeps only about seven digits, and a whole constant beyond the Long range
wrapped round or was refused:

```basic
q.q=2
r.l=q*-100000.3
q2.q=0.5
x.q=(q2+100000.3)-100000
q=1
r4.l=q*9999999999
End
```

Without the last two lines, the original made r -200000 and x 0.796875
(the Quick `$0000CC00`). With them, the original refused the program
with "Numeric Over Flow".

**With the port.** Beside a Quick, as an operand of `+`, `-`, `*`, `/`
or `Mod`, of a comparison, or as a `Case` of a `Select` computed in
48.16, such a constant is a 48.16 constant: a Quick with a 48-bit whole
part ([How the port chooses the type](/docs/compared-with-original/expressions/type-system/#rule)).
It keeps its written value. That holds for a constant with a point of
32768 and more (or -32768 and less), and for a whole constant from
2147483648 up to 140737488355327 (2^47-1). In the program above r is
-200001, x is 0.79999 (the Quick `$0000CCCC`) and r4 is 1410065407 (the
low 32 bits of the product). With `q=0.25`, `r.l=q*5368709117` gives
1342177279.

Under a bit operator a constant with a point stays a Float, and
`q AND 40000.5` is refused with "Illegal Operator for Type", as in the
original. Elsewhere a whole constant beyond the Long range is its
written value, or its low 32 bits where a whole number is needed
([A single whole number beyond the Long range](/docs/compared-with-original/expressions/#lone-decimal-beyond-long)).

**What to change.** Nothing. A source that must also compile with the
original keeps such constants away from Quick operands.

Issue: [Read Quick (16.16) and 48.16 constants from their decimal text, without the FFP detour (#1250)](https://github.com/fubar-coder/bb2-c/issues/1250).

### Whole numbers from 5368709120 {#whole-numbers-from-5368709120}

**What happened.** The original read a whole number written in decimal
digit by digit into a Long. A number beyond the Long range wrapped round
without a message, unless a step of the reading overflowed; then the
compile stopped with "Numeric Over Flow". That happens for every number
from 5368709120 to 10000000000, and for some larger ones:

```basic
q3.q=10000000000 : NPrint q3
r4.l=47244640255 : NPrint r4
NPrint 10000000000
End
```

stopped with "Numeric Over Flow" in line 1. Without the two lines with
10000000000 it compiled, and r4 was -1.

**With the port.** A whole number up to 140737488355327 (2^47-1)
compiles. Where no whole number is needed it keeps its written value,
and where one is needed it keeps its low 32 bits, as the original's
wrapped numbers did. The program prints `-7168`, `-1` and `1E+10`.
blitz2-compiler gives the warning `quickwrap` for the first line and
`decwrap` for the second
([A single whole number beyond the Long range](/docs/compared-with-original/expressions/#lone-decimal-beyond-long)).

**What to change.** Nothing. A source that must also compile with the
original writes the number with a point, such as `1e10`, where it means
a Float.

Issues: [A whole-number literal from 2^32 wraps silently (#1248)](https://github.com/fubar-coder/bb2-c/issues/1248),
[A lone decimal literal beyond the Long range outside a comparison takes its low 32 bits silently (NPrint 2147483648) (#1328)](https://github.com/fubar-coder/bb2-c/issues/1328).

### `PlayWait` without a tape number {#playwait-without-tape}

**What happened.** `PlayWait` is meant to wait until the playback of a
tape has finished, and its help shows it without an argument. The
original refused that form:

```basic
LoadTape 0,"tape"
PlayBack 0
PlayWait
NPrint "status ",XStatus
End
```

The original stopped with "Syntax Error" in line 3. It took only
`PlayWait Tape#`, which plays `Tape#` in place of a playback that is
running and waits for its end, and returns at once when no playback
runs.

**With the port.** `PlayWait` without an argument waits until the running
playback has finished, and returns at once when none runs; the program
above prints `status 0` when the tape is over. `PlayWait Tape#` works as
in the original, except that it returns at once for an empty tape, where
the original waited for ever.

**What to change.** Nothing. A source that must also compile with the
original waits with `Repeat : VWait : Until XStatus=0`.

Issue: [PlayWait only restarts a playback that is already running (#99)](https://github.com/fubar-coder/bb2-c/issues/99).

### `InstallFNS` with a number of characters {#installfns-characters}

**What happened.** `InstallFNS(fontnum,address)` of
[rifnslib](/docs/libraries/userlibs/rifnslib/) puts an
FNS font that a program holds in memory into a font slot. The font
does not say how many characters it has, and the original drew a
character behind its last glyph from the memory behind the font. It
took no third argument: the compiler refused `InstallFNS(1,f,100)`.

**With the port.** A character the font has no glyph for is printed as
a space ([Characters an FNS font has no glyph for](/docs/compared-with-original/libraries/userlibs/rifnslib/#fns-missing-glyphs)).
For that the library needs the number of glyphs. The form
`InstallFNS(fontnum,address,characters)` gives it, counted from the
space on; the form without it takes the 91 glyphs, from the space to
`z`, that every known FNS font has.

**What to change.** Nothing for a font that ends at `z`. Give a font
with more characters its number as the third argument; a source that
must also compile with the original loads such a font with `FNSLoad`,
which takes the number from the size of the file.

Issue: [Character codes from 160 on end the text (sign test after CMPI.b #32) (#657)](https://github.com/fubar-coder/bb2-c/issues/657).

### A constant text with `~` behind a macro call {#constant-text-behind-a-macro-call}

**What happened.** Between two tilde characters the compiler computes a
constant and puts the number into the line as text
([Macros](/docs/language/directives/#macros)). When such a constant
stood behind a macro call and a blank, the original took its number for
the rest of the line, and a macro call behind it was not expanded:

```basic
Macro p
Abs(Abs(
End Macro
Macro q
))
End Macro
b.l=!p ~1~!q
NPrint b
End
```

stopped with "Syntax Error" in line 7.

**With the port.** The constant only inserts its number, and the rest of
the line follows it: `!p ~1~!q` is the same as `!p 1!q`, and the program
prints `1`. With the same macros, `b=!p ~2+3~!q + !p ~4~!q` gives `9`.

**What to change.** Nothing. A source that must also compile with the
original puts no macro call behind a constant that follows a macro call
and a blank.

Issue: [A `~constant~` after a macro call and blanks is taken as the rest of the line (#1354)](https://github.com/fubar-coder/bb2-c/issues/1354).

## Warnings

The compiler of the port can warn about a source without refusing it. A
warning never changes the program that is compiled. Two
residents that define the same constant with different values give the
warning "Clash in Residents", where the original said nothing; the value
of the first resident is used, by the original and by the port. This is
the only warning the editor shows. The others concern the type of an
expression, a jump into or out of a `For` loop, or an error handler, and the compiler prints
them only when you compile from the Shell
([Warnings](/docs/how-blitz2-works/editor-and-compiler/#warnings)).

The setting **WARNINGS** in the compiler options turns warnings off,
shows them (the default), or makes every warning an error. It is
described with the other options on the page
[The editor and the compiler](/docs/how-blitz2-works/editor-and-compiler/#warnings);
from the Shell, blitz2-compiler has the options `-w` and `-werr`
([Warnings on the console](/docs/how-blitz2-works/editor-and-compiler/#warnings-on-the-console)).
