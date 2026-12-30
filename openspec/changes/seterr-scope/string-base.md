# The string base slot and what recovery restores (task 1.5)

Measured 2026-12-30 at 0f9af068d; setup, configurations and commands as in
`probes.md`. "Original" is the CD's compiler 2.10 with the CD's libraries,
"port" the port's compiler with its own libraries (`clib`); the port's compiler
with the CD's libraries (`port`) was run with checking and gave the same
numbers as `clib`.

## The slot

* **What it is.** The library variable of strings1lib (library 65235), one long
  at a 16-bit offset from A5. The compiler writes that offset into five code
  templates when it loads the library (`asmlibs.c:1413-1418`; original
  `blitz2.s:5971-5975`): `pusha3` `move.l x(a5),-(a7)`, `pusha32`
  `move.l a3,x(a5)`, `pulla3` `move.l (a7)+,x(a5)`, `geta3` `move.l x(a5),a3`
  (`main.c:243-246`; `blitz2.s:1205-1212`) and `movestdn`.
  In the probes the offset is -32760 (`$8008`) without runtime error checking
  and -32756 (`$800C`) with it, the same for the original and the port; it
  depends on the libraries a program uses, not on the compiler.
* **Start value and who sets it.** The address of the string work buffer. The
  program's start code calls the init of every library; for 65235 it loads the
  buffer size (the compiler option, default 10240) into D0 (`libcall.c:979-980`,
  `:885`; `blitz2.s:11168-11170`, `:11269`), strings1lib's init allocates the
  buffer with memlib's `globalloc` and returns it
  (`libs/acidlibs/strings1lib.c`, `codeinit_c`; original
  `bblibsrc/strings1lib`, `codeinit`), and the start code stores D0 in the slot
  (`libcall.c:1008-1009`; `blitz2.s:11213-11219`). In the executable:
  `move.l #10240,d0 / jsr init / move.l d0,-32760(a5)`. Nothing else in the
  start code writes the slot.
* **How a statement loads A3.** The first string element of a statement calls
  `makesbase` (`eval.c:4765-4780`; `blitz2.s:10305-10323`), which emits the
  token `workstart` ($C601). That token has no code; its flag `#la3` makes the
  compiler emit `move.l x(a5),a3`. Statements of a procedure do the same from
  the same slot: there is one slot for the whole program.
* **Constant?** In the main program, yes: at the start of every statement of
  the main program the slot holds the start value. It is written in two places
  only, both paired within one statement (below). Measured: the slot before the
  `SetErr` minus the slot at the first statement is 0 in all 96 runs of the
  three series below, and after a string function that returned normally the slot in
  the handler is the start value again. The value itself is a heap address
  and differs from run to run; the same in both modes and with the CD's
  libraries is who sets it and when, not the number.

## What a call does to it

A Function called while the statement has got its string base (`sbasegot`),
whatever the Function returns (`eval.c:5240-5297` `procenter`, `procresult`;
original `blitz2.s:10538-10545`, `:10590-10602`):

* before the call: `move.l x(a5),-(a7)` and `move.l a3,x(a5)`. The old base
  goes on the stack, the new base is the end of the string built so far, so the
  callee's statements build their strings behind it;
* after the call: for a string Function `subq #1,a3` (the 0 the callee left
  behind its string), for any other `move.l x(a5),a3`; then
  `move.l (a7)+,x(a5)`.

A string Function called as the first element of a statement first loads A3
from the slot and then does the same: the base "moves" by 0.

If the call does not return, the slot keeps the end of the caller's partial
string, and the old base is lost with the stack. That is the shift of the
probe: the length of the prefix.

**The port's own place.** The port moves the base a second time: in an
assignment to a string whose left side's address code uses the work area
(`tokens2.c:1776-1794` `letaddrstr`, the fix of #1213). An error in that address
code leaves the base behind the right side's string. The original does not move
the base there.

## Values without the restore

One source per variant; `OFF` is the slot's offset of the mode. The handler
reads everything before its first statement:

```blitzbasic
DEFTYPE .l
Function$ failtext{n.l}
  If n<>0
    MOVE.l #$1234,d0 : TRAP #0
  EndIf
  Function Return "ok"
End Function
Function$ outer{n.l}
  Function Return "de"+failtext{n}
End Function
Function failnum{n.l}
  If n<>0
    MOVE.l #$1234,d0 : TRAP #0
  EndIf
  Function Return 7
End Function
Dim s$(3)
d$="z"
MOVE.l OFF(a5),sbase
k=Len("x"+Str$(41))
PutReg a3,p
MOVE.l OFF(a5),d0 : PutReg d0,s1
SetErr
  ; the restore, in the second and third series only
  PutReg d0,msg
  PutReg a3,a3h
  MOVE.l OFF(a5),d0 : PutReg d0,sh
  ClrErr
  k=Len("x"+Str$(41))
  PutReg a3,q
  MOVE.l sbase,d0 : PutReg d0,s0
  NPrint q-p
  NPrint "slot before SetErr - start ",s1-s0
  NPrint "slot in handler - start ",sh-s0
  NPrint "a3 in handler - start ",a3h-s0
  NPrint "d0 in handler ",msg
  End
End SetErr
STATEMENT
MOVE.l #$1234,d0 : TRAP #0
End
sbase:Dc.l 0
```

That every executable uses the assumed offset was checked in its code (all
`move.l d16(a5),a3` of the eight variants have the offset of the mode).

Without the restore; each cell is "`q-p` / slot in the handler minus start / A3
in the handler minus start". Both modes gave the same numbers unless noted:

| `STATEMENT` | original | port |
| --- | --- | --- |
| `a$="abc"+failtext{1}` | 3 / 3 / 3 | 3 / 3 / 3 |
| `a$="abcdef"+failtext{1}` | 6 / 6 / 6 | 6 / 6 / 6 |
| `a$=failtext{1}` | 0 / 0 / 0 | 0 / 0 / 0 |
| `a$="abc"+failtext{0}` (error after the statement) | 0 / 0 / 5 | 0 / 0 / 5 |
| `a$="abc"+outer{1}` (two abandoned string Functions) | 5 / 5 / 5 | 5 / 5 / 5 |
| `a$="abc"+Str$(failnum{1})` (a numeric Function) | 3 / 3 / 3 | 3 / 3 / 3 |
| `a$="abc"+Par$(99)` (error in a library command, checked only) | 0 / 0 / 3 | 0 / 0 / 3 |
| the same unchecked (no error in `Par$`, the trap behind the statement) | 0 / 0 / 4 | 0 / 0 / 4 |
| `s$(Len(failtext{1}))="abcd"+d$` (the port's own place) | 0 / 0 / 0 | 6 / 6 / 6 |

D0 in the handler was `$1234` (4660) in every run, and in the checked `Par$`
runs the pointer to the library's message.

## With the restore

The line inserted as the first of the handler:

```blitzbasic
  MOVE.l sbase,OFF(a5) : MOVE.l sbase,a3
```

All eight variants, original and port, both modes, and the port's compiler with the CD's libraries with checking (40 runs): `q-p` 0, slot 0,
A3 0, D0 unchanged (`$1234`, or the library's message pointer). The four
variants of the issue are among them and print 0.

A third series restored the slot only (`MOVE.l sbase,OFF(a5)`), for the four
variants of the issue, original and port, both modes (16 runs): `q-p` is 0 in
all of them, with A3 at the handler's start still 3, 6, 0 and 5 above the base.
A statement never reads A3 before it has loaded it from the slot.

## The answer

* Recovery writes the **start value** into the slot: the value the start code
  stored there, which is what every statement of the main program finds. It
  must be a value kept from before the error; nothing that is left at the time
  of the error gives it back (the old base was on the abandoned stack).
* **A3** needs no restore for compiled statements (third series). Loading it
  from the slot as well costs one instruction (`geta3`) and gives inline
  assembler at the start of a handler the value it has behind a statement
  without a string result; it is harmless either way.
* Both instructions leave **D0** alone, so the message is still there
  (measured).
* **Nested abandoned Functions** do not change the answer: each adds its
  caller's partial string (3 + 2 = 5), and the start value undoes all of them
  at once. What would be wrong is to take back one level.
* **An error inside a library command** that is using the work area does not
  change it either: a library moves A3, never the slot (0 in both `Par$` rows),
  and the next statement loads A3 again. The restore is not needed there and
  does no harm.
* **Where the value comes from** is a choice the design has to make:
  1. the runtime keeps one long, copied from the slot once at the program's
     start, behind the init of strings1lib; or
  2. every `SetErr` copies the slot into its record (or one long): a `SetErr`
     is a statement of the main program, where the slot holds the start value
     (measured: "slot before SetErr - start" is 0).
  The second form is wrong where a `SetErr` runs while a statement is
  interrupted in the middle of a string expression with a call in progress,
  that is in a subroutine a SetInt routine calls. D7 lets the runtime leave
  the records alone there, which covers it if that includes this copy. (Not
  run.)
* A program that does not use strings1lib has no slot: the restore is emitted
  only when library 65235 is used, which is known after the first pass.

## Proposed wording for D7 (first paragraph)

> A Function that is abandoned while a statement is building a string leaves
> the string base shifted: the caller has put the old base on the stack and set
> the slot to the end of its partial string, and the instruction that takes it
> back is never reached. This holds for every Function called in a string
> expression, also one with a numeric result, and it adds up over nested calls.
> The port has one more such place, the address code of a string assignment's
> left side (#1213). The original and the CD's libraries behave the same in
> both modes, except for that place.
>
> The slot is the library variable of strings1lib. The program's start code
> stores the address of the work buffer in it once, and at the start of every
> statement of the main program it holds that value. Recovery therefore writes
> the start value into the slot before the handler runs, and loads A3 from the
> slot; a statement loads A3 itself, so the second is for inline assembler
> only. The start value is kept by the runtime [from the program's start / at
> each `SetErr`: to decide]. Neither instruction uses D0, which still holds the
> message at the first statement. A program without strings1lib has no slot
> and gets no restore. This is the handler's saved state that
> `string-memory-management` asks for, as long as handlers belong to the main
> program.
