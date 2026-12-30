# Issues for the inherited bugs (task 1.6)

All six are on GitHub. Every one is a bug of the original, measured with and without runtime error checking, A to D in
[probes.md](probes.md), E and F below. Each gets one fix commit with its test (`fixed-orig = N`), the
kind-F entry in the deviations and `Fixes #N` (`docs/development.md`, "Fixing an
original bug"). Everything else in this change is an extension and stays with
#1466 (`extension = 1466`).

## A (#1468). [compiler] A SetErr handler installed in a For loop still runs after the loop has ended

Labels: bug, bug-orig, compiler, wrong-result

**Description.** A `SetErr` inside a `For` stores the stack pointer inside the
loop. Nothing removes the handler at the end of the loop. A later error starts it
on the stack of the ended loop, which other code has reused by then.

**Reproduction.** The adapted For probe in `probes.md`. Expected: the error behind
the loops is reported as without a handler. Observed: the handler runs, 12 bytes
(14 with checking) below the main program's stack, and finds the limit and the
index address of the *second* loop.

**Cause.** errtraplib keeps one handler and one stack pointer (`dosettrap`), and
the compiler emits nothing at `Next` or `Pop For`.

**Fix.** The handler ends with its block (design D1, D2).
**Tasks:** 3.1 to 3.4, for `For`; the other blocks belong to the extension.

## B (#1469). [compiler] A SetErr handler installed in a subroutine still runs after its Return

Labels: bug, bug-orig, compiler, crash

**Description.** After the `Return` the handler stays registered with a stack
pointer below the caller's. A later error starts it there, and its `Return` goes to
whatever address lies there by then.

**Reproduction.** The Gosub probe in #1466. Expected: the error is reported as
without a handler. Observed: the handler runs with the return address of the
second Gosub on top of its stack.

**Cause.** As in A; nothing happens at `Return` or `Pop Gosub`.

**Fix.** The test in the Return (design D3, D4).
**Tasks:** 4.1, 4.2.

## C (#1470). [compiler/errtraplib] After a caught error in a Function, strings start behind the unfinished one

Labels: bug, bug-orig, compiler, memory

**Description.** A Function called while a statement builds a string gets the string
work area behind the unfinished string. If an error leaves the Function for a
handler, the shared base is not set back. Every such error makes the usable work
area smaller by the length of the unfinished string, for the rest of the program.

**Reproduction.** The string probe in #1466. Expected: 0. Observed: 3 for the
prefix `"abc"`, 6 for `"abcdef"`, 5 for two nested Functions.

**Cause.** The base is saved on the stack around the call (blitz2.s:10538-10545,
10590-10602) and lost with it.

**Fix.** Recovery writes the start value back (design D7).
**Tasks:** 4.5.

## D (#1471). [errtraplib] The local memory of the procedures a caught error leaves stays allocated until the program ends

Labels: bug, bug-orig, memory

**Description.** An error that a handler takes leaves the procedures without their
end code. Their local strings and arrays stay allocated, and the next procedure
puts its list in front of theirs.

**Reproduction.** The fourth program in `probes.md`. Expected: 0 bytes less free in
the handler. Observed: 5032 (original), 5024 (port) for a local string of 5000
characters; a normal call leaves 0.

**Cause.** `ercont` of errtraplib loads the stack pointer and jumps; nothing calls
memlib's `freelast`.

**Fix.** Recovery frees the local lists before the handler starts (design D6).
**Tasks:** 5.1, 5.2.

## E (#1472). [memlib] "Out of Memory!" frees the program's global memory although a SetErr handler takes the error

Labels: bug, bug-orig, memory, crash

**Description.** When an allocation fails, memlib frees all memory of the program,
the global strings and arrays, the string work area and the memory of the
libraries included, and only then raises the error. A handler that takes the error
goes on with variables that point into free memory. The next allocation of any
program overwrites them, and an assignment to one of them writes into memory that
may belong to somebody else. #1071 kept the header of the global list usable, not
its blocks. Class (a) of D-045: a correct program that catches the error, on a
machine with too little memory.

**Reproduction.**

```blitzbasic
DEFTYPE .l
g$=String$("g",5000)
p=&g$                             ; where the text lies
MOVE.l a6,-(a7):MOVE.l 4,a6:MOVEQ #0,d1:JSR -216(a6):MOVE.l (a7)+,a6:PutReg d0,m0
SetErr
  ClrErr
  MOVE.l a6,-(a7):MOVE.l 4,a6:MOVEQ #0,d1:JSR -216(a6):MOVE.l (a7)+,a6:PutReg d0,m1
  NPrint "more free in the handler: ",m1-m0
  f=0                             ; is it in one of exec's free chunks?
  h=Peek.l(Peek.l(4)+322)
  While Peek.l(h)
    c=Peek.l(h+16)
    While c
      If p>=c AND p<c+Peek.l(c+4) Then f=1
      c=Peek.l(c)
    Wend
    h=Peek.l(h)
  Wend
  NPrint "the text at p begins with ",Chr$(Peek.b(p))
  NPrint "g$ lies in free memory: ",f
  End
End SetErr
InitBank 0,$70000000,0            ; more than any Amiga has
End
```

Expected: 0 bytes more free, and `g$` not in free memory (0). Observed, with and
without runtime error checking:

| | more free in the handler | `g$` lies in free memory |
| --- | --- | --- |
| original (2.10 with the CD's libraries) | 15536 | 1 |
| port's compiler with the CD's libraries | 15536 | 1 |
| port | 15528 | 1 |

The text itself is still there in the handler, since nothing has used the memory
yet. The same happens when the allocation is a local `Dim` or the list of a
procedure at its entry, five and more calls deep. With checking the test program of
these cases ends in a crash on the port (all three), without it only that of the
procedure entry.

**Cause.** `err1` calls `codefinit`, which frees every list from `firstdata` on, in
front of its trap (bblibsrc/memlib; `libs/acidlibs/memlib.c`, `err1`). It does not
know whether a handler will take the error.

**Fix.** `err1` frees nothing while a live handler exists (design D6). Without one
the program ends, and memlib frees all as before.
**Tasks:** 5.1, 5.3.

## F (#1473). [memlib] A failing global allocation or free in a procedure loses its local memory until the next reboot

Labels: bug, bug-orig, memory

**Description.** `globalloc` and `globfree` make the global list the current one
during their work and put the old one back afterwards. When the allocation fails
("Out of Memory!") or the block is unknown ("Unable to Free Memory"), the error is
raised in between and a SetErr handler takes it, the old list never comes back. The
local strings and arrays of all running procedures are on no list any more: they are
not freed in the handler, not by later calls, and not at the end of the program
either. Class (a) of D-045 for the allocation (a correct program on a machine with
too little memory), (b) for the free of a wrong address; neither crashes or
overwrites memory by itself.

**Reproduction.** The program ends, and 80000 bytes are gone until the next reboot
(`Avail` in the Shell before and after):

```blitzbasic
DEFTYPE .l
Statement work{n}
  Dim a.l(20000)
  a(1)=n
  If n Then InitBank 0,$70000000,0
End Statement
MOVE.l a6,-(a7):MOVE.l 4,a6:MOVEQ #0,d1:JSR -216(a6):MOVE.l (a7)+,a6:PutReg d0,m0
SetErr
  ClrErr
  MOVE.l a6,-(a7):MOVE.l 4,a6:MOVEQ #0,d1:JSR -216(a6):MOVE.l (a7)+,a6:PutReg d0,m1
  NPrint "80000 bytes less free in the handler: ",m0-m1>=60000
  End
End SetErr
work{1}
End
```

For `globfree` the line in the procedure is
`If n Then LEA $1008,a1:TokeJsr $c003`. Expected: as much free memory after the
program as before. Observed after the second run of each program, with `AvailMem` of
the program that starts it (the values vary by some hundred bytes, once by 4300,
also in the control, whose procedure raises an error of its own with `TRAP #0`):

| | `InitBank` fails, unchecked / checked | `globfree` fails, unchecked / checked | control |
| --- | --- | --- | --- |
| original (2.10 with the CD's libraries) | 80024 / 75720 | 80072 / 75720 | 0 / -832 |
| port's compiler with the CD's libraries | 80024 / 80040 | 80056 / 79976 | 0 / 48 |
| port | 75808 / 80016 | 75680 / 80016 | -4304 / 48 |

In the handler the 80000 bytes are missing in every row, in the control too: that is
#1471. Its fix frees them only in the control.

**Cause.** The old list is only on the stack while `localloc` or `locfree` raises
the error (bblibsrc/memlib, `globalloc`, `globfree`; the same in
`libs/acidlibs/memlib.c`). In the port the next procedure also takes the entry of the
first hidden list for its own list.

**Fix.** `firstdata` stays on the current list (design D6).
**Tasks:** 5.1, 5.3.

## The extension (#1466)

Tasks 2.1 to 2.3 and 3.2 (the ground all of them need), the blocks other than
`For`, `Goto` out of a block, handlers per call in a recursion, `ClrErr` of its own
scope, `End SetErr` and `ErrFail` passing the error on, the empty `SetErr`, further
blocks of records (3.5), the compile errors and warnings (3.9), direct mode (3.8),
SetInt routines (4.4), the libraries of the CD (4.3).

A and B cannot be fixed without the runtime of 3.2. Order of the commits: the
runtime and the extension on blocks, then A, B, C, D, F, E.
