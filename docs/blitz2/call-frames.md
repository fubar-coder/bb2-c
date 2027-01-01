# Call frames and the lists of Gosubs and For loops

A program compiled with runtime error checking (the option at the start
of the compile, `chklayout` in `programs/blitz2/src/compile.c`) has a
frame on A4 for the main program, for every Statement and Function and for
every SetInt routine, and in each frame the heads of two lists: the active
Gosubs and the open For loops. The checks of Return and Pop Gosub read the
list of Gosubs, those of Next and Pop For the list of loops (#1440). A debugger that
follows the frames (#1430) is what the layout is for. A program compiled
without runtime error checking has none of this: its code, its stack use
and its executable are as they were without the layout. The directives
`RunErrsOff` and `RunErrsOn` do not change the layout of the program ([What the directives switch](#what-runerrsoff-and-runerrson-switch)).

The requirements: `openspec/specs/compiler/call-frames/spec.md`. The
decisions and the evidence: `design.md` in
`openspec/changes/archive/2026-12-20-compiler-call-frames/`, issue #1439. The
deviation entries are in [deviations.md](deviations.md) and
[extensions.md](extensions.md).

## The frame of a procedure

`Statement` and `Function` start with `LINK a4` and end with `UNLK a4`,
also when they have no parameters and no local variables (`dofunc2` starts
the offset of the locals at -8: `programs/blitz2/src/tokens2.c`; the
`LINK`, `clrloc` and `UNLK` come from `procfixer` and the end of the
procedure as for any procedure with locals). Seen from A4:

| Address | Content |
|---|---|
| `4(a4)` | the return address of the call |
| `(a4)` | the caller's A4 |
| `-4(a4)` | the head of the list of active Gosubs of this invocation; 0 when the procedure starts |
| `-8(a4)` | the head of the list of open For loops of this invocation; 0 when the procedure starts |
| `-12(a4)` and below | the local variables (`clrloc` clears them together with the heads) |

String parameters lie on the stack above the return address, from `8(a4)`
on, as without the layout; the other parameters are stored in the area of
the locals. Each call of a procedure, also a recursive
one, has its own heads: a Gosub or a loop of the outer invocation is not
visible in the inner one.

`Statement Return` and `Function Return` leave through `UNLK a4`, which
sets the stack pointer from A4, so a Return inside a subroutine of the
procedure (entries of the list still on the stack) leaves with the stack
balanced.

## The list of active Gosubs

A Gosub (and an On..Gosub that takes a label, behind its range tests)
pushes the old head and makes the address of that long the new head
(`dogosub`, `doongo` in `tokens2.c`):

```
  move.l -4(a4),-(a7)      the previous head, 0 for none
  move.l a7,-4(a4)         the new head
  jsr    label             the return address, in the long below the head
```

An entry is the long the head points to (the previous head, an address
inside the stack or 0); the return address of the Gosub is the long at
entry - 4. A debugger that walks the list reads the newest entry from
`-4(a4)` and the next ones from the entries themselves. An On..Gosub
without a matching label changes neither the stack nor the head.

The checked Return and Pop Gosub are in gosublib
(`libs/gosublib/gosublib.c`, library 64020, `$D700`-`$D702`; the token
numbers `gosubret` and `gosubpop` in `programs/blitz2/src/main.h`). The
compiler embeds it with compilerlib, so it is there whichever library set a
compile loads, the CD's `acidlibs` included (the routine `retchk` of the
CD's runerrlib knows only the word `gS` of the original's Gosub and is no
longer called). Between `RunErrsOff` and `RunErrsOn` the compiler emits
both inline, without the check (`doreturn` in `tokens2.c`, `popreturn` in
`stmts.c`). Every routine of gosublib returns to its caller with `RTS`: a
debugger that runs a library call through with a replaced return address
gets control back behind the `jsr`.

| Statement | Code | Check |
|---|---|---|
| Return | `jsr gosubret` (`$D700`), `rts` | yes |
| Return between `RunErrsOff` and `RunErrsOn` | `move.l 4(sp),-4(a4)`, `move.l (sp)+,(sp)`, `rts` | no |
| Pop Gosub | `jsr gosubpop` (`$D701`) | yes |
| Pop Gosub between `RunErrsOff` and `RunErrsOn` | `move.l 4(sp),-4(a4)`, `addq.l #8,sp` | no |

In the subroutine the return address of the Gosub is at `(sp)` and the
previous head at `4(sp)` when the stack is balanced; the inline code
restores the head from there and removes both longs. `gosubret` does the
same one long further up (its own return address is on top), moves its own
return address over the previous head and returns, so that the `rts` behind
the `jsr` goes on behind the Gosub.

In a program in which a call can run a SetErr both also remove the handlers of
the call that ends: `recret` and `recpop` of seterrlib in place of `gosubret`
and `gosubpop` ([SetErr](#seterr)).

The check: the newest entry of the list is the one on top of the stack
(`lea 8(sp),a0` and `cmpa.l -4(a4),a0` in `gosubret`). If it is not, the
runtime error "Return without Gosub" is raised. That is the case with no
active Gosub, in the main program or in a procedure (also when the word
`$6753`, the old marker, happens to lie on the stack), and when anything is
left on the stack since the Gosub, an open For. The routine takes the
newest entry out of the list and then goes on behind the Gosub (Return) or
at the statement after Pop Gosub, as before. A Return in a procedure whose own list is empty
finds no entry on top, whatever the caller's list holds: the error is
raised.

## The list of open For loops

A For pushes the old head and makes the address of that long the new head
when the loop's values are on the stack (`dofor` in `tokens2.c`):

```
  move.l -8(a4),-(a7)      the previous head, 0 for none
  <the values: S bytes, 0 to 12>
  lea    S(a7),a2
  move.l a2,-8(a4)         the new head
```

An entry is the long the head points to: the previous head, an address
inside the stack or 0. The values of the loop lie in the longs and words
below it; how many there are, only the code of the loop knows. The entry is
in the list from the first comparison to the end of the loop or its Pop For,
which put the previous head back.

Next and Pop For give the address where their loop's entry must be, `S(a7)`,
to `nextchk` of gosublib (`$D702`), which raises "Next without For" unless
the head is that address. Behind `RunErrsOff` the entries are made and
removed without the check. The code and what the check finds:
[for-loops.md](for-loops.md).

The two lists are independent. An open loop inside a subroutine lies on top
of the Gosub's entry, so Return finds that entry not on top of the stack:
"Return without Gosub", as in the original, also for a loop without values.

When a line of EVL or EXC ends with a runtime error, debuglib (`direrr`)
takes the Gosubs and loops of the line out of both lists of the stopped
place.

## The root frame of the main program

The main program has a frame of the same layout, whose saved A4 is 0, so a
walk along the saved A4 values ends there. The start code builds it:
`makeinits` (`programs/blitz2/src/libcall.c`) emits it
(`rootframe`, `libcall.c`) inside the init subroutine, directly after
varslib's init and before the init of every other library. It
changes A4 and no other register, so the later inits find the start's
values. Its cells:

| Address | Content |
|---|---|
| `4(a4)` | the return address of the program, to its caller |
| `(a4)` | 0 |
| `-4(a4)` | the head of the list of Gosubs, 0 |
| `-8(a4)` | the head of the list of open For loops, 0 |

The saved A4 of 0 and the heads are written explicitly (`clr.l`), whatever
A4 holds when the program starts: the frame does not depend on it.

`End` can come from any procedure: the code at `endop` first sets A4 to
the root frame (`lea 8(a7),a4`, `compile.c`), so the libraries'
finits run with the main program's A4, and the end code removes the frame
with `UNLK a4` before it returns to the caller (`compile.c`).
runerrlib's `ctrlcend` (the end after Ctrl-C at a console input or output,
`libs/acidlibs/runerrlib.c`) finds the program's return address above the
frame: when the long at `ostack + 12`, the saved A4, is 0 it is at
`ostack + 16`, else at `ostack + 4`. The code of an original compiler with
the port's libraries has no frame; there the stack size the Shell passes is
at `ostack + 8` and an address the Shell keeps, never 0, at `ostack + 12`
(Kickstart 1.3, 2.04 and 3.1).

A debugger for the code of the inits and finits is not part of this:
dhandlerlib starts last and ends first.

## SetInt routines

A SetInt routine runs on its own, from an interrupt, while any other code
of the program may be running; its Gosubs and loops must not touch the lists
of the interrupted code. It therefore has a root frame of its own
(`setint2`, `programs/blitz2/src/stmts.c`): right after the routine's
register save, `suba.l a4,a4` makes A4 0, `link a4,#-8` pushes it as the
saved A4, and `clr.l -4(a4)` and `clr.l -8(a4)` empty the lists.
Procedures the routine calls make their frames on top of it, as in the main
program. The interrupted code finds its A4 and its lists unchanged, since
the routine's `movem` at its end restores A4.

At `End SetInt` the frame is removed by size (`lea 12(a7),a7`,
`tokens2.c`), not by `UNLK a4`: when the debugger skips the rest of a
routine after a runtime error inside a procedure, A4 is still that
procedure's frame, and `UNLK` would take the stack pointer from it.

This root looks like the main program's (saved A4 of 0, empty heads). It
is a detail of this version that a debugger cannot tell the two apart by
the saved A4; it is no guarantee and may change.

## SetErr

SetErr is allowed in the main program only (`doseterr`,
`programs/blitz2/src/stmts.c`), but it can be executed inside a subroutine
reached by Gosub, and the error can come from a procedure called from a deeper
subroutine. The handlers are therefore kept by seterrlib
(`libs/seterrlib/seterrlib.c`, library 64010, `$D800` to `$D80C`), which the
compiler embeds with compilerlib, together with the Defers ([Defer](#defer))
in one stack, the chain: a record of 32 bytes per registered handler, with the
handler's address, the stack pointer at its SetErr, the number of blocks open
around it in the source and, with runtime error checking, the two heads
(`-4(a4)`, `-8(a4)`). The newest handler that belongs to a call still running
takes the error: the stack pointer, A4 and the heads are set back to the
record's, and the handler starts with the message in D0. A Return in the
subroutine that executed SetErr goes on behind its Gosub.

A handler applies until the end of the block its SetErr is written in: a For,
While or Repeat, a branch of an If or of a Select, or the part of a Select in
front of its first Case (conditional compilation is no block). Outside every
block it applies until the running subroutine ends, in the main program until
the program ends. Then the handler that applied before applies again, and
every call of a recursion has handlers of its own. In the body of a loop it
applies until the end of the pass (#1475): in front of the Next, the Wend, the
condition of Until or the Forever. The condition of a While or Until is
outside the pass, so an error in it goes to the handler outside the loop.
ClrErr removes only the handler of its own block, outside every block that of
the running subroutine or main program, and nothing in a Statement or
Function; it leaves the Defers of the block alone. A handler that has dealt
with its error leaves with Goto, Return or End; at its End SetErr, or with
ErrFail, the error goes to the handler further out.

| Statement | Code |
|---|---|
| SetErr | `moveq #d,d0`, `lea K(a7),a1`, `lea handler(pc),a0`, `jsr recset` (`$D800`), `jmp` behind the handler |
| ClrErr | `move.l #d<<16+K,-(a7)`, `jsr recclr` (`$D801`), `addq.l #4,a7`; in a program with a Defer `recclh` (`$D803`) in place of `recclr` |
| the end of a block, Pop For, Pop While, Pop Repeat, Pop If, Pop Select | the code of ClrErr with `recclr`, if the block or one inside it has a SetErr or Defer; if only one inside it has, a test in front of it: `cmpi.w #d,rectop+8`, `bge.s`, `cmpa.l rectop,a7`, `bls.s` behind the code (`$D807`, 18 bytes) |
| the end of a pass of a loop with a SetErr or Defer directly in its body | the code of ClrErr in front of all that the Next does, for each variable of `Next i,j`, of the branch of the Wend or Forever, and of the condition of Until; nothing at the exit of the loop (`passends`, `loopends`). A loop with one only in a block inside it has the test and the code at its exit |
| Goto out of a block | the code of ClrErr with `recclr` in front of the `jmp`, if a block it leaves has a SetErr or Defer; with the test, if none stands in front of the Goto in one of them itself, or a Pop has removed that block |
| End SetErr, ErrFail | `move.l #d<<16+K,-(a7)` with the d of the SetErr, `pea handler(pc)` (`pea handler` beyond 32 KB), `jsr recend` (`$D802`), `addq.l #8,a7` |
| Return | `jsr recret` (`$D805`), `rts`; without runtime error checking `jmp recdrop` (`$D804`) in place of the `rts`; behind `RunErrsOff` the inline code and `jmp recdrop` in place of its `rts`, in a program with a Defer `jsr reccall` (`$D80A`) in front of the inline code and its `rts` |
| Pop Gosub | `jsr recpop` (`$D806`); without checking and behind `RunErrsOff` the code of a program without SetErr and `jsr recdrop`, in a program with a Defer `jsr reccall` in front of that code instead |

d is the number of blocks open around the statement, K the bytes they keep on
the stack there. Where `move.l #d<<16+K,-(a7)` has d = 0 it is `pea K.w`; a
SetErr with K = 0 has `movea.l a7,a1`, one in more than 127 blocks `move.w
#d,d0`. SetErr changes D0, A0 and A1 (the original's D0 and A0), every other
statement here keeps all registers as long as no Defer runs; the condition
codes are lost. The routines are in the header comment of `seterrlib.c`, their
structure and their costs in the design of the change seterr-scope (D2,
"Measured costs"). A SetErr takes the place of the one before it in the same
block and call, and ClrErr removes only that one. A SetErr that contains
nothing registers no handler: it is ClrErr, and nothing at all in a program
without another SetErr or a Defer. Such a program and one without SetErr and
Defer contain nothing of seterrlib.

Return and Pop Gosub remove the handlers of the call that ends, so the one
that applied before the Gosub applies again. Their stack pointers lie at the
return address of the Gosub or below it, those of outer calls above it.
`recret` and `recpop` are `gosubret` and `gosubpop` with this removal in front
of what they change; they keep every register, A0 too, when no Defer runs.
Only where a call can run a SetErr or a Defer do Return and Pop Gosub get this
code (`errscope_tests`, `errscope.h`): for SetErr in a program with one that
contains something and stands behind a label of the main program, or with a
label in a loop behind such a SetErr anywhere in that loop; for a Defer the
main program and each procedure are looked at on their own. Everywhere else
Return and Pop Gosub are as described above.

A Goto leaves the blocks that are open at it and not at its label. A For that
no Pop For has removed counts as not left, and so do the blocks around it: its
values may still be on the stack. On..Goto and a jump of inline assembler remove
nothing. Behind a Pop Gosub, up to the next Goto, Return, End, label or SetErr
in the same block, neither a Goto nor a Pop of a block with nothing on the
stack removes a handler: those it would find are the caller's.

`recend` removes the handlers as ClrErr in the block of the SetErr would and
raises the message of the record with this handler's address again. If that
record has gone (ClrErr in the handler), it raises the message of the last
error; a record that has taken no error (a Goto into the handler) makes the
program go on behind the statement. The error is a
`TRAP #0` with the message in D0, so it is reported at the place of the End
SetErr or ErrFail when no other handler takes it. Before the first error both
do nothing. ErrFail stands only between SetErr and End SetErr, elsewhere it is the
compile error "ErrFail outside SetErr" (#1475), so a routine for it is not needed.

The Defers of the calls and blocks that the error leaves run first
([Defer](#defer)). A handler also starts with the base of the string work area
(the library variable of strings1lib) at its value from the start of the
program, and with A3 at the same address. An error that leaves a Function
called in a string expression would leave the base behind the unfinished
string (#1470). seterrlib's init, which runs behind that of strings1lib, keeps
the value; the start code gives it the address of the variable (`seterrargs`,
`libcall.c`), 0 in a program without strings1lib.

Before the handler starts, the local memory of the procedures the error has
left is freed (#1471): `start` of seterrlib calls `release` of memlib, an entry
at 16 of memlib's jump table, with A7 already that of the handler. It frees the
local lists, the newest first, and never the global one. Every list is taken
away before its blocks are freed, so an error raised in the middle starts
`start` again, with its own message and the next list. memlib's header has the
flag `LIBF_RECOVER` for this entry; `seterrargs` gives the init of seterrlib the
table, 0 without memlib or with the CD's, whose local memory stays until the
program ends.

"Out of Memory!" is raised by memlib's `err1`, which frees all memory of the
program first, global memory included. It frees nothing when a handler will take
the error (#1472) or a Defer waits, whose statement can still need its
strings (#1477): through `setlive`, at 20 of the same table, the init of
seterrlib gives it the routine `live`, which looks for a handler above the stack
pointer as `choose` does. With an errtraplib without `sethook` the newest handler
counts, live or not, since it takes the error there. In a SetInt routine the
answer is no: no handler takes an error there. memlib's init clears the pointer.

In a SetInt routine, where the stack pointer lies in the system stack
(`SysStkLower` to `SysStkUpper` of ExecBase), no routine of seterrlib changes
the chain: it is that of the interrupted program. A SetErr or Defer that the
routine reaches through a Gosub or a procedure registers nothing there. While
the program is in exec's `SuperState()` the system stack is the program's own
and a routine is not recognised: its SetErr or Defer registers an entry, which
goes at its Return.

A block and a handler lie inside one another: a block that begins in front of a
SetErr and ends in its handler ("Block ends inside SetErr") and one that begins
in the handler and is open at its End SetErr ("End SetErr inside another
block") are compile errors, and so is a SetErr in a SetInt routine ("SetErr not
allowed in SetInt"). Two warnings on the console: `clrerrscope`, a ClrErr in a
block that has no SetErr of its own, before or behind it, and `seterrreturn`, a
Return outside every block right behind the End SetErr of its subroutine.

In a line of the debugger's direct mode (EXC) SetErr is refused with "Illegal
direct mode command" and ErrFail with "ErrFail outside SetErr". ClrErr in such a line is that of the
program's seterrlib, if it has one. The line stands in no block (d = 0, K = 0),
and its stack pointer lies below that of every handler: its ClrErr, its blocks
and its Goto remove none. Its errors act as in the program. A Return
there uses `recret`: it is in no subroutine, so it raises "Return without Gosub".

errtraplib asks seterrlib for the handler (`sethook`, `$D206`) before its
trap handler returns, so an error that no handler takes reaches the debugger
with its place and stack. The flag `LIBF_RECOVER` in its header tells the
compiler that it can (`seterrargs`, `libcall.c`). The original's errtraplib
cannot: SetErr registers seterrlib's routine `direct` with it, which starts the
newest handler; open Defers above it go without running (#1477).

### When no handler takes an error

The error ends the program as in one without a SetErr. Open Defers run first, except under
the debugger, which stops with everything as it was: errtraplib's hook makes the
program go on at `final` of seterrlib, which runs them and raises the error
again at its own `TRAP #0`, with the same stack pointer and the message in D0
(#1477); the other registers are not kept. With runtime error
checking the debugger stops at it (a run from the editor) or the program shows
a requester with the message (an executable). Without it there is no handler
for the trap but the system's: the program ends in "Software Failure", without
the message.

### Limits

These are not repaired:

* A Goto out of a For without Pop For leaves the loop open: ClrErr, SetErr and
  the ends of blocks can then leave handlers from before the loop alone. If a
  SetErr runs there and the loop goes on to its end, its handler stays and can
  start on stack that is in use again. Pop For avoids both (without runtime
  error checking a loop that keeps nothing on the stack has no such effect).
* A subroutine with a SetErr that ends with an assembler `RTS` keeps its
  handler, which can then start on stack that is in use again. ClrErr in front
  of the `RTS` avoids it.
* On..Goto and assembler jumps out of a block leave its handler registered
  until the next SetErr, ClrErr or block end at the same or a lower depth, or
  the Return. So does a Goto behind Pop Gosub for the caller's blocks.
* Behind Pop Gosub the rest of the subroutine's text acts on the caller's
  handlers and Defers: a block end, ClrErr or SetErr there can remove the
  handlers and run the Defers. The Goto should follow at once.
* A Goto out of the part of a Select in front of its first Case leaves the
  value on the stack, as one out of a For does.
* A Goto or Gosub to a label inside a handler can pass on an old message at
  the End SetErr. After ClrErr in a handler, a subroutine that traps an error
  of its own replaces the message.
* A handler that leaves a For of its own with Goto, without Pop For, and then
  reaches its End SetErr can enter itself again.
* ClrErr in a line of the debugger does not remove the program's handler.
* A subroutine whose text stands inside a For counts that loop, which the call
  does not have: ClrErr there can remove a handler of the caller.
* A SetInt routine that reaches a SetErr or Defer through a Gosub while the
  main program is in `SuperState()` with eight or more entries in the chain
  would call `AllocMem` in an interrupt.
* With the CD's errtraplib the newest handler takes every error, so one that
  is no longer live (the cases above) takes an error of the main program too.
  A program with runtime error checking that has the CD's rundebuglib and the
  port's errtraplib runs no handler.

The limits of Defer: [extensions.md](extensions.md), "Defer".

### A subroutine that only installs a handler

Such a handler ends with the subroutine's Return (the warning `seterrreturn`),
as in the pattern of `FAST21.BB2` of the CD. Write the SetErr where it has to
apply, and put what it does behind a label:

```blitzbasic
SetErr
  Goto fatal_error
End SetErr
```

## Defer

What `Defer` does and its limits: [extensions.md](extensions.md), "Defer". It
uses the chain of [SetErr](#seterr), and a program with a Defer is treated as
one with a SetErr: it gets seterrlib.

| Place | Code |
|---|---|
| Defer | `moveq #d,d0`, `lea K(a7),a1`, `lea routine(pc),a0`, `jsr recdef` (`$D808`), `jmp` behind the routine; the routine is the deferred statement and an `rts` (`dodefer`, `stmts.c`) |
| the ends of blocks and passes, Pop, Goto, Return, Pop Gosub | the table of [SetErr](#seterr) |
| the end of a Statement or Function with a Defer | `cmpa.l rectop,a4`, `bls.s` behind the call, `jsr recproc` (`$D809`); a string Function moves the base of the string work area behind its result around the `jsr` (`procends`, `tokens2.c`) |
| End, the end of the source | `jsr recall` (`$D80B`), with runtime error checking at the end of the source in front of "End of Program" |
| Ctrl-C | the calls of runerrlib's `ctrlcend` are linked to `recctrlc` (`$D80C`), which runs the open Defers and jumps to `ctrlcend` (`fixjsrs`, `asmlibs.c`) |

A Statement or Function with a Defer has a frame also without parameters and
local variables, and without runtime error checking: A4 tells the runtime whose
Defers the chain holds.

**The chain.** A Defer is the newest entry of its block, except that it goes in
below the handler of that block: a block has at most one handler, and that is its
newest entry. So every removal takes entries from the top. At the end of a
block the handler goes first, then the Defers run. ClrErr, SetErr and an empty
SetErr replace or remove the handler and keep the Defers of their block. A call
is known by its part of the stack; the entries of one that has ended by an
assembler `RTS` go without running. Eight entries are part of the library,
further ones come in blocks of eight from `AllocMem`, which stay until the
program ends.

**Running.** The routine gets A4 as it was at the Defer, and A5; it may change
every other register and leaves the stack as it was. An exit that runs a Defer
keeps D0, A4 and A5, the end of a procedure also A3; a Return or Pop Gosub keeps
no more, and without a Defer to run changes none. The entry stays in the chain
while its statement runs, with 0 in place of its routine, and what the
statement opens lies above it.

**At an error** the chain is taken off from the top down to the handler that takes
it, or to its end when none does. The Defers among the entries run, the newest first,
with the stack pointer of the error, so the frames and variables they read are
still there; the entry of a Defer whose statement has failed has no routine any
more and only goes. The handler of a block goes before its Defers run, so the one
that takes the error of a Defer stands further out, and the other Defers of that block lie
above it and run too. An error raised on the way is an error like any other: a
handler is chosen for it and the rest of the chain is taken off, so the last error is
the one that arrives. Only then is the local memory of the procedures freed
and the handler started (`start` of seterrlib).

The routines and the layout of a record are in the header comment of
`seterrlib.c`; the decisions and the measured costs in `design.md` in
`openspec/changes/archive/2027-01-01-scope-cleanup/`, for an error in a
deferred statement in `openspec/changes/archive/2027-01-01-defer-error-continues/`, issue #1477.

## What RunErrsOff and RunErrsOn switch

The layout of a program is decided by the option at the start of the
compile, once for the whole program; `RunErrsOff` and `RunErrsOn` switch
only the checks. For the calls these are the stack check in front of a
Gosub and On..Gosub, and the check of Return and Pop Gosub (the inline
code above). A Gosub and its Return can lie on
different sides of the directives, and a procedure defined between them has
the same frame as any other.

The option at the start of the compile also decides which part of a library
is linked: a checked program has the error check area of every library, also
of one first used between the directives (`noerrchk`, `asmlibs.c`; #1446).

Original: `RunErrsOff` also changes what a Gosub leaves on the stack: the
word `gS` is pushed only in a checked section. From a checked Gosub to an
unchecked Return or Pop Gosub that word stays on the stack (a7 is 2 too
low afterwards); from an unchecked Gosub to a checked Return the check
finds no marker and raises "Return without Gosub"; a procedure without
parameters and locals has no frame whatever the directives say. This is an
extension of the port ([extensions.md](extensions.md), "RunErrsOff and
RunErrsOn switch only the checks"); the test `tests/blitz2/runerrs-calls`
(`extension = 1439`) declares the original's values.

## The rule for A4

With runtime error checking A4 belongs to the frame: every Gosub, Return
and Pop Gosub reads and writes `-4(a4)`, every For, Next and Pop For
`-8(a4)`, and every procedure ends with
`UNLK a4`. Code that is not generated by the compiler must therefore have
A4 as it was when the next Basic statement starts, in a procedure and in
the main program:

* **Inline assembler** in the main program or in a procedure that changes
  A4 saves it and restores it before the next Basic statement. Where A4 is
  only used as a register in between this is `MOVE.l a4,-(a7)` before and
  `MOVE.l (a7)+,a4` after. Nothing of this applies to assembler that does
  not change A4. The compiler gives no warning: the usual code saves A4,
  changes it and restores it, and a warning would hit that too. The
  debugger stops at Basic statements only; an assembler line has no trap.
* **A procedure in assembler** that ends with its own `RTS` removes its
  frame first: `UNLK a4` in front of the `RTS` (or `AsmExit`, which jumps to
  the end of the procedure that does it). A procedure with parameters,
  locals or a Defer needs this always, one without them with runtime error
  checking: an `RTS` without the `UNLK` returns with the frame still on the
  stack.
* **Assembler in the main program**: without runtime error checking a
  changed A4 does no harm there, since the main program keeps its variables
  at A5. With it the next Gosub or For writes to `-4(a4)` or `-8(a4)`,
  whatever A4 points to.

Compiled without runtime error checking only the `UNLK a4` of a procedure in
assembler applies.

### Libraries

A library routine must give A4 back as it got it; a routine that does
not leaves the program with the Gosub list at the wrong place. The
compiler itself saves A4 around a library command that has
a parameter in A4 (Window with a BitMap#, `makelsub3` in
`programs/blitz2/src/libcall.c`, #1443; AmigaOS calls with a parameter in
A4 or A5, #958). The cases of a library that does not:

* the original riapplib's `AddAppIcon` passes the tag list in A4 and
  leaves A4 at 0 afterwards (fixed in the port's riapplib, #516:
  [../libs/deviations.md](../libs/deviations.md));
* rishapezlib's `CludgeAcid 1` loads A4 with the value that an earlier
  `CludgeAcid 0` saved: before that A4 is 0
  ([../rwelibs/port/rishapezlib.md](../rwelibs/port/rishapezlib.md)). A
  program that calls `CludgeAcid 1` before `CludgeAcid 0` ends with A4 at 0
  and a Gosub or a For after it writes to the long at address -4 or -8.

In both A4 is the base of the locals and the frame, which the rule of the
libraries already asked for; only with runtime error checking do the
program's Gosub and For depend on it as well.

## Tests

`tests/blitz2/frames-procedures`, `frames-gosub`, `frames-end`,
`frames-ctrlc`, `frames-setint-error`, `frames-setint-seterr` and `runerrs-calls`
(`tests/blitz2/`): the frames with and without parameters and locals,
recursion, the list of Gosubs, Return and Pop Gosub with their errors, End
from a procedure, Ctrl-C, SetInt routines and SetErr, and the directives.
`for-list`: the list of loops, also in procedures, in SetInt routines and with
SetErr. The handlers themselves: `tests/blitz2/seterr-*`; the Defers:
`tests/blitz2/defer-*`.
