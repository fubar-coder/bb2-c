# Call frames and the lists of Gosubs and For loops

A program compiled with runtime error checking (the option at the start
of the compile, `chklayout` in `programs/blitz2/src/compile.c`) has a
frame on A4 for the main program, for every Statement and Function and for
every SetInt routine, and in each frame the heads of two lists: the active
Gosubs and the open For loops. The checks of Return and Pop Gosub read the
list of Gosubs, those of Next and Pop For the list of loops (#1440). A debugger that
follows the frames (#1430) is what the layout is for. A program compiled
without runtime error checking has none of this: its code, its stack use
and its executable are as they were without the layout; only a Statement
or Function with a Defer has a frame there too. The directives
`RunErrsOff` and `RunErrsOn` do not change the layout of the program ([What the directives switch](#what-runerrsoff-and-runerrson-switch)).

The requirements: `openspec/specs/compiler/call-frames/spec.md`. The
decisions and the evidence: `design.md` in
`openspec/changes/archive/2026-12-20-compiler-call-frames/`, issue #1439. The
deviation entries are in [deviations.md](deviations.md) and
[extensions.md](extensions.md).

## The frame of a procedure

`Statement` and `Function` start with `LINK a4` and end with `UNLK a4`,
also when they have no parameters and no local variables (`dofunc2` starts
the offset of the locals at -8, below the Defer block if the procedure has
one: `programs/blitz2/src/tokens2.c`; the
`LINK`, `clrloc` and `UNLK` come from `procfixer` and the end of the
procedure as for any procedure with locals). Seen from A4:

| Address | Content |
|---|---|
| `4(a4)` | the return address of the call |
| `(a4)` | the caller's A4 |
| `-4(a4)` | the head of the list of active Gosubs of this invocation; 0 when the procedure starts |
| `-8(a4)` | the head of the list of open For loops of this invocation; 0 when the procedure starts |
| `-12(a4)` and below | in a procedure with a Defer its [Defer block](#defer-blocks); below it the local variables (`clrloc` clears them together with the heads and the block) |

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
`tokens2.c`; 16 in a program with a Defer, which also saves the chain of the
Defer blocks there, [The code](#the-code)), not by `UNLK a4`: when the debugger skips the rest of a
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
(`libs/seterrlib/seterrlib.c`, library 64010, `$D800` to `$D813`), which the
compiler embeds with compilerlib, together with the Defers
([Defer](#defer)), in the [Defer blocks](#defer-blocks) of the calls. The
innermost handler of a call that still runs takes the error: the stack pointer,
A4 and, with runtime error checking, the two heads (`-4(a4)`, `-8(a4)`) are set
back to those of its SetErr, and the handler starts with the message in D0. A
Return in the subroutine that executed SetErr goes on behind its Gosub.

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
Function; it leaves the Defers of the block alone. A SetErr takes the place of
the one before it in the same block and call. A handler that has dealt with its
error leaves with Goto, Return or End; at its End SetErr, or with ErrFail, the
error goes to the handler further out.

A SetErr that contains nothing registers no handler: it is ClrErr, and nothing
at all in a program without another SetErr or a Defer. Such a program and one
without SetErr and Defer contain nothing of seterrlib. The code is in [The
code](#the-code).

`recend`, for End SetErr and ErrFail, removes the handler of its block and
raises its message again. It finds the handler by its address; if it has gone
(ClrErr in the handler), it raises the message of the last error. A handler
that has taken no error (a Goto into it) makes the program go on behind the
statement. The error is a `TRAP #0` with the message in D0, so it is reported
at the place of the End SetErr or ErrFail when no other handler takes it.
Before the first error both do nothing. ErrFail stands only between SetErr and
End SetErr, elsewhere it is the compile error "ErrFail outside SetErr"
(#1475).

The Defers of the calls and blocks that the error leaves run first
([Defer](#defer)). A handler also starts with the base of the string work area
(the library variable of strings1lib) at its value from the start of the
program, and with A3 at the same address. An error that leaves a Function
called in a string expression would leave the base behind the unfinished
string (#1470). seterrlib's init, which runs behind that of strings1lib, keeps
the value; the start code gives it the address of the variable (`seterrargs`,
`libcall.c`), 0 in a program without strings1lib.

Before the handler starts, the local memory of the procedures the error has
left is freed (#1471): `took` of seterrlib calls `release` of memlib, an entry
at 16 of memlib's jump table, with A7 already that of the handler. It frees the
local lists, the newest first, and never the global one. Every list is taken
away before its blocks are freed, so an error raised in the middle goes to the
innermost live handler, with its own message, and the next list follows.
memlib's header has the flag `LIBF_RECOVER` for this entry; `seterrargs` gives
the init of seterrlib the table, 0 without memlib or with the CD's, whose local
memory stays until the program ends.

"Out of Memory!" is raised by memlib's `err1`, which frees all memory of the
program first, global memory included. It frees nothing when a handler will take
the error (#1472) or a Defer waits, whose statement can still need its
strings (#1477): through `setlive`, at 20 of the same table, the init of
seterrlib gives it the routine `live`, which looks for a handler above the stack
pointer as `choose` does. With an errtraplib without `sethook` the innermost
handler counts, live or not, since it takes the error there. In a SetInt routine
the answer is no: no handler takes an error there. memlib's init clears the
pointer.

In a SetInt routine, where the stack pointer lies in the system stack
(`SysStkLower` to `SysStkUpper` of ExecBase), seterrlib changes no block of the
store or of the main program: they are those of the interrupted program. Only
a program with a SetInt tests for it. A SetErr or Defer that the routine
reaches through a Gosub registers nothing there. A Statement or Function
reaches its places by A4 on any stack, so its Defers run. While the program is
in exec's `SuperState()` the system stack is the program's own and a routine is
not recognised: a SetErr or Defer behind a Gosub takes a Defer block, which is
given back after its Return.

A block and a handler lie inside one another: a block that begins in front of a
SetErr and ends in its handler ("Block ends inside SetErr") and one that begins
in the handler and is open at its End SetErr ("End SetErr inside another
block") are compile errors, and so is a SetErr in a SetInt routine ("SetErr not
allowed in SetInt"). Two warnings on the console: `clrerrscope`, a ClrErr in a
block that has no SetErr of its own, before or behind it, and `seterrreturn`, a
Return outside every block right behind the End SetErr of its subroutine.

In a line of the debugger's direct mode (EXC) SetErr is refused with "Illegal
direct mode command" and ErrFail with "ErrFail outside SetErr". ClrErr and the
blocks and Gotos of such a line write no code for handlers or Defers, so they
remove none. Its errors act as in the program. With runtime error checking a
Return there uses `recret`: it is in no subroutine, so it raises "Return
without Gosub". When the line fails, debuglib calls seterrlib (`reccut`,
registered with debuglib's `setcut`, `$D50A`) before it sets the stack pointer
back: the Defer blocks of the calls in the line go without running.

errtraplib asks seterrlib for the handler (`sethook`, `$D206`) before its
trap handler returns, so an error that no handler takes reaches the debugger
with its place and stack. The flag `LIBF_RECOVER` in its header tells the
compiler that it can (`seterrargs`, `libcall.c`). The original's errtraplib
holds one handler only: behind each SetErr and each end of a handler seterrlib
(`rectell`) registers its routine `direct` with it, or clears it when no
handler is left. `direct` starts the innermost handler; the Defers further in
go without running (#1477).

### When no handler takes an error

The error ends the program as in one without a SetErr. Open Defers run first,
except under the debugger, which stops with everything as it was: errtraplib's
hook makes the program go on at `final` of seterrlib, which runs them and raises
the error again at its own `TRAP #0`, with the same stack pointer and the
message in D0 (#1477); the other registers are not kept. With runtime error
checking the debugger stops at it (a run from the editor) or the program shows
a requester with the message (an executable). Without it there is no handler
for the trap but the system's: the program ends in "Software Failure", without
the message.

### Limits

These are not repaired:

* A subroutine with a SetErr that ends with an assembler `RTS` keeps its
  handler, which can then start on stack that is in use again. ClrErr in front
  of the `RTS` avoids it. A call with a Defer or a SetErr that is left by an
  `RTS` of its own is not supported; `AsmExit` is the way out of a procedure.
* On..Goto out of a block leaves its handler registered until a block beside it
  has a SetErr, a block around it ends or the subroutine returns. An assembler
  jump leaves it at least until one of the first or the last of these.
* A Goto behind Pop Gosub ends nothing, and the text behind Pop Gosub acts on
  the Defer block of the caller: a SetErr, ClrErr or block end there can
  replace or remove a handler of the caller that has the same place. The Goto
  should follow at once.
* A Goto out of the part of a Select in front of its first Case without Pop
  Select leaves the value on the stack. Code that finds its Defer block by the
  stack pointer then does not find that of the call.
* On..Goto out of a For with values on the stack leaves them there, with the
  same effect: the Defers of the call can run later or be lost.
* A subroutine that stands in the text of a For with values on the stack, with
  its Gosub or its Return outside that loop: its Defers can be lost, and a Goto
  out of the loop takes the values of the caller's loop from the stack, as a
  Pop For there.
* Inline assembler that jumps out of a block or into another subroutine, or
  runs BASIC code in an interrupt server of its own, can lose Defers.
* A deep recursion needs more stack: 4 bytes and 4 for each Defer of the
  procedure for each call, and the frame.
* `SKP` of the debugger on the end of a block passes its code by: its Defers
  stay in their places and can run at the end of another block or be dropped.
* A second task that runs BASIC code with a Defer (`CreateThread`) shares the
  chain of the procedures; that is not supported.
* A Goto or Gosub to a label inside a handler can pass on an old message at
  the End SetErr. After ClrErr in a handler, a subroutine that traps an error
  of its own replaces the message.
* ClrErr in a line of the debugger does not remove the program's handler.
* A SetInt routine that reaches a SetErr or Defer through a Gosub while the
  main program is in `SuperState()` calls `AllocMem` in an interrupt when all
  Defer blocks of the store are in use.
* With the CD's errtraplib the innermost handler takes every error, so one that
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

What `Defer` does and its limits: [extensions.md](extensions.md), "Defer". Its
runtime is seterrlib, as for [SetErr](#seterr): a program with a Defer gets it.

### Defer blocks

A *call* is a running Statement or Function, a running subroutine behind a
Gosub, or the main program. Each call that can have a Defer or a SetErr has one
**Defer block**: a head and a place for each Defer that can wait in it. The
blocks of the calls by Gosub and of the main program also have the places of the
handlers. A place of a Defer is 4 bytes and holds 0 or the address of the
routine of the Defer, which is its statement and an `rts`. The compiler counts
the places and gives each Defer statement and each handler its own
(`programs/blitz2/src/errscope.c`), so no block grows and nothing is searched
for an entry. A program with a Defer or a SetErr that contains something is
compiled again for this.

| Call | Where its block lies | Head |
|---|---|---|
| Statement, Function | in its frame, below A4, with runtime error checking below the two heads | 4 bytes: the link |
| main program | in the variable area, at A5 | 12 bytes |
| subroutine behind a Gosub | in a store of eight blocks in the variable area; eight more at a time come from `AllocMem` and stay until the program ends | 12 bytes: the block before it, P, the block behind it |

P is the stack pointer of the call: that of its statements outside every For
and Select that has values on the stack. A handler takes 12 bytes: address,
message, stack pointer, and with runtime error checking 20, with the two heads.
The store exists only if a Gosub can run a Defer or a SetErr; its blocks have
the size of the largest one needed. A call by Gosub takes its block at its
first Defer or SetErr.

In a procedure the link is the chain of the Defer blocks in the frames as it was
before: a variable leads to the last place of the innermost one, plus 1. The
link is odd and a routine address is not, so it also marks the end of the
places. The procedure enters the chain at its start and leaves it at its end,
where it first ends the calls of its own subroutines that still run. Where
procedures are left without their end, the chain is put back by the runtime
when a handler takes an error, by the SetInt routine in which the error was (it
saves the chain, with runtime error checking), by `reccut` behind a failed line
of the debugger, and by `direct` with the CD's errtraplib.

**The places** follow the nesting: a block further in has higher ones. "The
last place first" therefore means from the inside out, the last Defer first, and
a place needs no depth, stack pointer or link.

* Blocks beside one another share places.
* A block that can be left without its end has places of its own: one that an
  On..Goto leaves, and, in a procedure or main program with a Pop Gosub, one
  that contains a Gosub.
* Defers outside every block in two subroutines share places unless the
  subroutines are connected by a Goto or On..Goto, or the procedure or main
  program has a Pop Gosub. A *subroutine* begins here at a label directly behind
  a Goto, Return, Statement Return, Function Return, AsmExit or End, if both
  stand outside every block and not in a handler or a SetInt routine.
* A Defer has a fixed place. Where the order of execution can differ from that
  of the source (a Goto leads back over a Defer, the block has a SetErr or can
  be left without its end, or, outside every block, there is a Pop Gosub) it
  takes the first free place of its block instead, and keeps it when it is
  reached again.

At the end of a block, and of each pass of a loop, what its places hold runs,
the last place first; each place is cleared before its statement runs. The end
of a call does the same with all places of the call.

### Reaching a block

Code that no Gosub can run reaches its places directly, at `d(a4)` in a
procedure and at `d(a5)` in the main program: all code in front of the first
label, unless it stands in a loop that contains a label; all code of a
procedure or main program without Gosub, On..Gosub, `?label` and inline
assembler. All other code finds the block of its call by the stack pointer; in
a procedure it first compares that with the level of the procedure itself and
goes on directly when they are equal. A Return without a test can leave the
empty block of its call in the store; each search first gives back the blocks
of calls that have ended.

### The code

Directly, in code that no Gosub can run:

| Statement | Code |
|---|---|
| Defer | `lea routine(pc),a0`, `move.l a0,place`, `bra.w` behind the routine; where it takes the first free place `lea` of the places to `a1`, their number less 1 to D1, `jsr recsrch` (`$D810`) in place of the move |
| SetErr | `lea handler(pc),a0`, `move.l a0,h`, `clr.l h+4`, `move.l a7,h+8`, with runtime error checking the two heads to `h+12` and `h+16`, `jmp` behind the handler |
| ClrErr, empty SetErr | `clr.l h` |
| the end of a block | its handler goes by `clr.l h`; for one Defer `tst.l place`, `beq.s`, and the run with D0 saved; for several `pea place`, `move.w #n,-(a7)`, `jsr recrun` (`$D80F`), `addq.l #6,a7` |

`h` is the place of the handler. In code that a Gosub can run:

| Statement | Code |
|---|---|
| Defer | P to A1, `lea routine(pc),a0`, the place to D0, `jsr recadd` (`$D800`) or, for the first free place, `jsr recfind` (`$D801`), `bra.w` |
| SetErr | P to A1, `lea handler(pc),a0`, the place to D0, `jsr recset` (`$D802`), `jmp` behind the handler |
| the end of a block with one Defer | `move.l #K<<16+place,-(a7)`, `jsr recone` (`$D803`), `addq.l #4,a7`; with K = 0 behind `cmpa.l` of A7 with the newest block's P and `bcs.s`, which pass it by for a call without a block |
| with several | `move.w #n,-(a7)`, `move.l #K<<16+place,-(a7)`, `jsr recblk` (`$D804`), `addq.l #6,a7` |
| ClrErr, empty SetErr, the handler of a block that ends | `move.l #K<<16+place,-(a7)`, `jsr recclh` (`$D805`), `addq.l #4,a7` |

K is the bytes that the For and Select around the statement have on the stack.
Independent of the kind of code:

| Statement | Code |
|---|---|
| the end of a block with blocks left without their end in it, where one of them or the block itself has a handler, in place of the code above | `move.l #n<<16+h,-(a7)`, `move.l #K<<16+place,-(a7)` (K = -1 where the block is reached directly), `jsr recout` (`$D806`), `addq.l #8,a7`; n places |
| End SetErr, ErrFail | `move.l #K<<16+place,-(a7)` (K = -1 where the block is reached directly), `pea handler`, `jsr recend` (`$D807`), `addq.l #8,a7` |
| in front of the code of a handler | a word: -4 times the number of the places up to the last one directly in its block; the places behind are those of the blocks inside it |
| the start of a procedure with a Defer | `move.l` of the chain to the link, `lea` of the last place + 1, `move.l a0` to the chain |
| its end | `jsr recproc` (`$D80C`) if a Gosub of the procedure can run a Defer, its places as at the end of a block, `move.l` of the link to the chain. A string Function moves the base of the string work area behind its result around this (`dblkleave`, `stmts.c`) |
| End, the end of the source, in a program with a Defer | `jsr recall` (`$D80D`), with runtime error checking at the end of the source in front of "End of Program" |
| Ctrl-C | the calls of runerrlib's `ctrlcend` are linked to `recctrlc` (`$D80E`), which runs the open Defers and jumps to `ctrlcend` (`fixjsrs`, `asmlibs.c`) |
| SetInt, End SetInt, with runtime error checking, in a program with a Defer | `subq.l #4,a7`, `jsr recsave` (`$D812`) in front of `gosup`; `jsr recback` (`$D813`), `lea 16(a7),a7` |
| SetErr and the end of a handler with the CD's errtraplib, where written out | `jsr rectell` (`$D811`) behind them |

A block ends for a pass of a loop in front of the Next (for each variable of
`Next i,j`), the Wend, the condition of Until or the Forever; the exit of the
loop has no code. Pop For, Pop While, Pop Repeat, Pop If and Pop Select write
the end of the popped block and of those inside it. A Goto writes the ends of
the blocks it leaves in front of the `jmp`, from the inside out; in a program
with a Defer or a SetErr that contains something it also writes the Pop For
that the source does not have ([for-loops.md](for-loops.md), "Jumps into and
out of loops"). A Goto within a block ends nothing, and neither does On..Goto
or a jump of inline assembler. Behind a Pop Gosub, up to the next Goto, Return,
End, label, For, SetErr or Defer in the same block, a Goto ends nothing, and a Pop of
a block with nothing on the stack ends nothing: what it would find is the
caller's.

### Return and Pop Gosub

A Return or Pop Gosub ends its call. It has a test only where a Gosub can run
a Defer or SetErr at all, and something of the call can wait
(`errscope_waits`), connected subroutines counting as one: a
Defer or SetErr stands in front of it, outside every block or in a block open
around it; a Goto leads back over one; a block of the subroutine that has one
can be left without its end; or the subroutine has a Pop Gosub.

| Statement | Code where something can wait |
|---|---|
| Return with runtime error checking | `jsr recret` (`$D809`), `rts` |
| Return without it | `cmpa.l` of A7 with the newest block's P, `bcc.s` behind the `rts`, `rts`, `jmp recdrop` (`$D808`) |
| Pop Gosub with it | `jsr recpop` (`$D80A`) |
| Pop Gosub without it; both behind `RunErrsOff` or in the text of a For with values on the stack | `move.w #K,-(a7)`, `jsr reccall` (`$D80B`), `addq.l #2,a7` in front of the code of a program without SetErr and Defer; K is 1 higher when `reccall` has to check the entry of the Gosub |

Everywhere else the code is that of a program without Defer and SetErr: without
runtime error checking a Return is an `RTS`. With it a Return calls `recret`
also where a call in the same procedure or main program can run a SetErr or
Defer at all (`errscope_tests`), since `recret`, unlike `gosubret`, keeps A0.
`recret` and `recpop` are `gosubret` and `gosubpop` with the end of the call in
front of what they change; without a Defer to run they keep every register.

`recadd`, `recfind`, `recset` and `recsrch` can change D0, D1, A0 and A1. The
ends of blocks keep every register as long as no Defer runs, else D0, A4 and
A5; the ends of calls then keep only A4 and A5, `recproc` D0 and A3. The
condition codes are lost.

**Running.** The routine of a Defer gets A4 of its call, and A5; it may change
every other register and leaves the stack as it was.

**Without memory** for more blocks nothing is registered: a Defer runs its
statement at once and raises "Out of Memory!", a SetErr raises it.

**At an error** that a handler takes, every call inside that of the handler
runs its places, the innermost call first, and then the call of the handler
those of the blocks inside the block of the handler. A handler goes before the
Defers of its own block run. The places of a statement that has failed are
already cleared, and the others run. An error raised on the way is an error like
any other: a handler is chosen for it and the places that are left go from
there, so the last error is the one that arrives. Only then is the local memory
of the procedures freed and the handler started (`start` of seterrlib).

The routines and the layout of the blocks are in the header comment of
`seterrlib.c`, the decisions and the measured costs in `design.md` in
`openspec/changes/archive/2027-01-02-defer-block-heads/` (#1477). For a 68000 without runtime
error checking, without the deferred statement: a Defer reached directly takes
34 cycles, the end of a block with it 120, a Return with its test and nothing
waiting 42 (an `RTS` takes 16), a call of a procedure with one Defer about 370
more than one without, and an error to its handler about 1500 to 3800.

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
  the end of the procedure that does it). A procedure with parameters or
  locals needs this always, one without them with runtime error checking: an
  `RTS` without the `UNLK` returns with the frame still on the stack. A
  procedure with a Defer must not end with an `RTS` of its own: its Defer
  block would stay in the chain.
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
`tests/blitz2/defer-*`; the places: `tests/blitz2/errscope/` and the host test
`programs/blitz2/tests/host/test_errscope.cpp`.
