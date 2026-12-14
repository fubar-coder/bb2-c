---
title: From source to executable
description: Why a small program becomes an executable of several kilobytes,
  what Make Smallest Code does, what runtime error checking adds, and in which
  type an expression is computed.
sidebar:
  order: 4
---

Before this page you should know the kinds of libraries ([Libraries:
acidlibs, deflibs, userlibs](/docs/how-blitz2-works/libraries/)).

This page follows a program through the compiler. It starts with what you
can see from the outside, the size of the executable and the effect of
the options, then shows how the compiler chooses the type in which an
expression is computed, and ends with the inner layout, for readers who
write libraries.

## Why a small program is several kilobytes

Take this program:

```
a$="Hello"
Print Left$(a$,2)
End
```

Its own code is a few dozen machine instructions, yet the executable is
several kilobytes long. Almost all of it is library code. `Print` brings
its whole library and the libraries that library needs (console output,
the DOS library, floating point for numbers), `Left$` brings the string
library, and the runtime libraries come in for the variables, the memory,
the string handling and the end of the program. Each library is copied
whole, once, however many of its commands you use
([The whole library, not just the command](/docs/how-blitz2-works/libraries/#the-whole-library-not-just-the-command)).

So the size of an executable grows in steps: a little with every line,
and a lot with the first command of a library you have not used before.

## Make Smallest Code

The compiler works on a block of memory whose parts have fixed sizes,
taken from the compiler options (**Object Buffer**, **Libs Buffer** and
the others). With **Make Smallest Code** on, it compiles the program
twice: the first pass shows how much of each part the program really
needs, the second compiles again into parts of exactly that size. Without
it, the unused space of each part would be in the program as well.
CREATE EXECUTABLE always uses it.

If a part is too small for the program, the compiler stops with the
requester "Not Enough Object Memory Available!" and offers three ways
on: make the buffers larger and compile again, use the smallest sizes and
compile again, or cancel.

The built-in sizes are 32768 bytes for the Object Buffer and 98304 for the
Libs Buffer (the original has 16384 and 32768; the port's libraries are
larger). They are enough for the example programs with runtime error
checking and the debugger. A source with its own `.xtra` file keeps the
sizes saved in it.

## What runtime error checking adds

With the option **Runtime Error Debugger** on, the compiler adds three
things to the program:

* **A check point before every statement.** It tells the runtime which
  line and statement is running, so that an error can be reported at the
  right place. It costs a few bytes and an exception on every statement,
  which makes the program noticeably slower.
* **The libraries' check routines.** Each library has an area with checks
  of its arguments (an index out of range, an object that does not exist).
  Without runtime error checking that area is cut off when the library is
  copied; with it, it is copied and called around every command.
* **The runtime error libraries.** Run from the editor, the program gets
  the connection to the debugger; as an executable it gets a small handler
  that shows the error in a requester and ends the program.

The check points contain addresses of the source lines in the editor's
memory. So two executables compiled from the same source with runtime
error checking on are usually not identical byte for byte; without it,
they are.

:::note
Try it: compile the program above with CREATE EXECUTABLE twice, once
with **Runtime Error Debugger** on and once with it off, and compare the
two file sizes in the Shell with `List`.
:::

## The type of an expression

Blitz Basic 2 has five number types: Byte (`.b`), Word (`.w`), Long
(`.l`), Quick (`.q`) and Float (`.f`). Quick is a fixed-point number with
a fraction and a range of about ±32768, and it is the default type: a
variable without a type suffix is a Quick. The compiler decides for every
operation of an expression in which type it is computed. The rules, as
a programmer needs them, are on
[The type of an expression](/docs/language/expressions/#the-type-of-an-expression);
this section shows how the compiler applies them and why.

### The operands decide

The compiler reads the whole expression first, as a tree of operations,
and gives every operation its type from its own two operands: two whole
numbers give a whole number one step wider than the wider of them, an
operation with a Quick is computed as a Quick with a whole part of 48
bits, and an operation with a Float is computed in Float. Only then does
it write the code. The type the result is wanted in, the type of the
variable in an assignment or of a parameter, does not take part in the
calculation: the finished value is converted to it at the end.

The original compiler worked differently. It read an expression from
left to right and kept one type, the type so far, which started with the
type the result was wanted in and rose with each operand of a higher
type. So the same calculation gave other results under another
destination or in another order, and a Quick that came after a Long was
cut to a whole number before it was used. Every difference, with the
original's result and the port's, is on
[Expression type system](/docs/compared-with-original/expressions/type-system/).

### A Quick beyond its range

A Quick holds at most 32767.99998, but a calculation with a Quick often
goes beyond it. The default type makes this common: in a line such as

```basic
adr.l=base+i*4
```

with a Long `base` and a variable `i` without a suffix, `i*4` is an
operation with a Quick, and an address does not fit into the range of a
Quick. The compiler therefore computes every operation with a Quick in
the *48.16* format: a whole part of 48 bits and the 16 bits of fraction
of a Quick, which holds any Long with a fraction. A product or a
quotient is cut down to 1/65536. The result is rounded down once, when
it is stored in a whole-number variable:

```blitzbasic
q=1.5 : l.l=10 : k.l=-10 : w.w=3 : v.w=4
r.l=q*2     : NPrint r   ; 3
r.l=l-q     : NPrint r   ; 8, 8.5 rounded down
r.l=l/q     : NPrint r   ; 6, 6.67 rounded down
r.l=k/q     : NPrint r   ; -7, -6.67 rounded down
x.w=w+v+q*2 : NPrint x   ; 10
x.w=q*2+w+v : NPrint x   ; 10
NPrint q*100000          ; 150000
```

A Float is not rounded on the way either, but a Float and a Quick are
rounded differently when they end up in a whole number: a Float is cut
towards zero (-1.5 gives -1), a Quick is rounded down (-1.5 gives -2). A
program that relies on the original's result, where the Quick was cut
to a whole number first, writes `Int(q)`: `r.l=Int(q)*2` gives 2.

Stored in a Quick variable, a product or quotient of the 48.16 format
that is beyond the Quick range gives the largest or the smallest Quick:
with `q=1.5`, `x.q=q*40000` is 32767.99998. The result of a `+`/`-`
chain wraps around instead, as in the original: the compiler computes
such a chain in 32 bits, so with `q=30000`, `x.q=q+q` is -5536. A whole
value, such as a Long, keeps its low 16 bits as the whole part, as in
the original: with `l.l=100000`, `z.q=l` is -31072.

A value in the 48.16 format takes two of the processor's eight data
registers instead of one, so a deeply nested expression with Quicks can
run out of registers: the compiler then stops with "Expression too
Complex"
([Edge cases](/docs/compared-with-original/expressions/type-system/#edge-cases)).
A multiplication or division in the 48.16 format calls a routine of the
compiler's own small library, which is linked into the program once.

AmiBlitz3 keeps the original's rule. A program that has to give the same
results there computes in a Quick or Float variable first
(`t=q*2 : r.l=t`), or starts the expression with a Float variable.

### The exceptions and their warnings

Some programs written for Blitz Basic 2 rely on the destination in a few
places. The compiler keeps the original's results there, and gives each
such place a warning, because there the destination changes the
calculation:

| Warning | Where | Example |
|---|---|---|
| `divfrac` | A division of whole numbers keeps its fraction under a Quick or Float destination, also inside `+`, `-`, `*` and `/` around it. | `x.q=1/16` is 0.0625 |
| `divquick` | A division of whole numbers beside a Quick keeps its fraction. | `q+w/2` is 2 for `q=0.5`, `w.w=3` |
| `floattop` | Under a Float destination the last operation with a Quick operand is computed in Float. | `f.f=q/100` is 0.20875 for `q=20.875` |
| `shiftfrac` | Under a Quick destination a shift of a whole number is computed with the Quick's fraction bits. | `x.q=1 LSR 7` is 1/128 |
| `shiftwrap` | Under a Quick destination a left shift of a Quick wraps around instead of giving the largest Quick. | `z.q=q LSL 2` is -25536 for `q=10000` |

Five more warnings name a conversion that loses a value:

* `longwrap`, when a Float that the compiler knows while compiling is
  beyond the range of a Long and wraps around as it is stored in one
  (`r.l=3000000000.5`);
* `quickwrap`, when a whole constant loses bits as it is stored in a
  Quick: a number written with `$` or `%` that needs more than 16 bits
  (`fl.q=$10000` is 0), or any other one beyond -32768 to 32767
  (`fl.q=40000` is -25536, and `y.q=1 LSL 16` is 0);
* `datafrac`, when a number with a fraction in `Data.b` loses its
  fraction (`Data.b -1.5` holds -1);
* `constfrac`, when a constant with a fraction is taken by its whole
  part, rounded down, as the count of a shift, an operand of `AND`, `OR`,
  `EOR`, `NOT`, `&` or `|`, or the bit number of `BitTst`, `BitSet`,
  `BitClr` or `BitChg` (`b LSL 1.5` shifts by 1, `b AND 2.5` is
  `b AND 2`). A number such as `2.0`, with nothing to cut, and a
  constant that is shifted, as in `1.5 LSL b`, do not warn;
* `decwrap`, when a whole number written in decimal, or a calculation of
  such numbers, is beyond the range of a Long and keeps only its low 32
  bits where a whole number is needed, as in a Long destination, a named
  constant or the operand of a shift (`l.l=2147483647+1` is -2147483648,
  `r.l=4294967295` is -1, `r.l=1e10` is 1410065408)
  ([A calculation of whole numbers beyond the Long range](/docs/compared-with-original/expressions/#decimal-calc-beyond-long),
  [A single whole number beyond the Long range](/docs/compared-with-original/expressions/#lone-decimal-beyond-long)).

One more warning, `decpattern` ("Decimal constant compared as a bit
pattern"), names a comparison in which `=`, `<>` or a `Case` reads a
whole constant written in decimal as the bit pattern of a Byte (128 to
255), a Word (32768 to 65535) or a Long (2147483648 to 4294967295). With
`w.w=$9000`, `w=36864` is true, because 36864 stands for the word $9000
([A word compared with 32768 to 65535](/docs/compared-with-original/expressions/#word-compare)).
`w=36864.0`, `w=36863.5+0.5` and `l=4294967295` warn the same way.
Written with `$` or `%`, as in `w=$9000`, the comparison does not warn.

For `quickwrap`, a calculation with a number written with `$` or `%`
counts as written with them, and so does a `#` constant whose definition
has such a number, and every constant of a resident: `fl.q=$8000`,
`fl.q=$7FFF+1` and `fl.q=#HIRES` ($8000, from amigalibs.res) are -32768
without a warning, since their 16 bits are all there, while `fl.q=32768`
warns, since 32768 is decimal, and so does `fl.q=$FFFF+1`, which needs
17 bits. A value known
only while the program runs, such as `fl=l` or `y.q=w LSL 4`, does not
warn.

A warning does not stop the compile and does not change the executable.
blitz2-compiler, the compiler for the Shell, prints every place on the
console, with the source, the line, the text and the name of the
warning:

```
1> blitz2:blitz2-compiler -s prog.bb -e RAM:prog
prog.bb:3: warning: Left shift wraps instead of saturating [shiftwrap]
```

The editor does not show these warnings. The options `-w` and `-werr`
of blitz2-compiler choose the warnings that are shown and those that are
errors
([Warnings on the console](/docs/how-blitz2-works/editor-and-compiler/#warnings-on-the-console)); with the setting
**WARNINGS** on ERRORS, a warning is an error in the editor too, and the
compile stops at it.

### Comparisons

A comparison compares the full values of its two sides, each computed
by its own operands, and only the result, -1 for true or 0 for false,
takes the type of the destination. The original compiler computed the
operands in the type so far too, and there it gave wrong answers:

```blitzbasic
q=1.5 : l.l=1
r.l=(q>1)    : NPrint r     ; -1 (the original: 0)
If q>l Then NPrint "q>l"    ; printed
If l<q Then NPrint "l<q"    ; printed (the original: not, the Long l comes first)
```

`If`, `While`, `Until` and `Select` compare in the same way. `Select`
compares its value with each `Case` exactly, as `If` does, so a Word 3
does not match `Case 3.5`
([`Select` and `Case`](/docs/compared-with-original/expressions/type-system/#select)).

### Array indexes

Every index of an array, the first and every later one, is computed by
the same rules and converted to a Long as a Long destination does, so a
Quick in it is rounded down at the end: `a(q*10)` and `b(1,q*10)` with
`q=1.5` are element 15 in the port (the original cut `q` first in the
first index: element 10). In the original a later index was computed as
a Word without runtime error checking, so it could use another element
than the checked program
([#1179](https://github.com/fubar-coder/bb2-c/issues/1179)): with
`y=200`, `g(1,y*200/2)` was element 52768 instead of 20000. In the port
both use the same element. Without runtime error checking an index is
not checked, as in the original: one above 65535 wraps around.

## The layout of the executable

An executable of blitz2 has exactly one hunk, a code hunk, with
everything in it: your program, the libraries and the data. It is the
compiler's block of memory written out as it is, part after part, so its
layout follows the buffers of the compiler options:

```mermaid
flowchart TB
  subgraph H["The code hunk"]
    direction TB
    subgraph P["Program: Object Buffer"]
      direction TB
      J["1. call of the start routines"]
      Y["3. your program"]
      E["4. the end routines,<br/>back to AmigaOS"]
      I["2. the start routines"]
      J ~~~ Y ~~~ E ~~~ I
    end
    L["the library code<br/>Libs Buffer"]
    S["the system data<br/>System Buffer"]
    D["the Data values<br/>Data Buffer"]
    P ~~~ L ~~~ S ~~~ D
  end
```

The libraries lie in the order of their first use; the system data
holds the string literals and tables, and the last part the values of
the `Data` statements. The numbers give the order in which the parts of
the program part run. The program starts
at the top of the hunk with a call of the start routines, which come
back to your first line. When your program ends, at its last line or at
an `End` anywhere, it goes on with the end routines, which return to
AmigaOS. If no library in the program has a start routine, the call is
left out and the hunk starts with your first line.

Around the hunk the file has what AmigaOS needs to load it: the header
in front, and behind the code the table of every place that holds an
address, which AmigaOS corrects when it loads the program. With the
option **Create Debug Info for Executable Files** on, the names of the
labels follow as symbols for a debugger. In AB3 mode the directives
`BSS` and `Chip` can add a hunk of their own each
([Directives](/docs/ab3-compared/directives/)).

## One pass, one block, one hunk

<details>
<summary>The inner layout, for library authors</summary>

**One pass.** The compiler reads the source once, from top to bottom, and
writes machine code as it goes. A label that is used before it is defined
is remembered and filled in when the definition comes. There is no
optimiser across statements.

**One block of memory.** The compiler divides one block of memory into
four parts, each with its own write position:

| Part | Holds | Size from the option |
|---|---|---|
| program | the code of your statements | Object Buffer |
| libraries | the copied library code | Libs Buffer |
| system data | string literals, tables | System Buffer |
| data | the values of `Data` statements | Data Buffer |

Every address in this code is an absolute address inside the block, and
the compiler keeps a list of all places that hold one. That is why RUN
can start the program right in the block, and why writing an executable
is simple: the compiler turns each listed address into an offset from the
start and writes the list as the relocation table of the file.

**One code hunk.** There is no data or BSS hunk. Variables and the string work area are
allocated when the program starts: the first start routine to run is the
one of the variables library, which allocates the memory for all global
variables and points register a5 into it. Global variables are then
addressed relative to a5, the local variables of a procedure relative to
a4, and a3 points into the string work area while strings are built.

**Start and end.** The start routines run in descending order of library
number, the end routines in ascending order. A library whose start
routine returns a value (an AmigaOS library base, a memory pointer) gets
a global variable for it, which its commands use later. `End` in the
middle of a program jumps to the end routines, so the libraries clean up
in every case.

</details>
