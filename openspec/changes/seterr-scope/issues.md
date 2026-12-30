# Issues for the inherited bugs (task 1.6)

A to D are on GitHub. E and F are ready to be created. Every one is a bug of the
original, measured with and without runtime error checking, A to D in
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

## E. [memlib] "Out of Memory!" frees the program's global memory although a SetErr handler takes the error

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

## F. [memlib] A failing global allocation or free in a procedure loses its local memory until the next reboot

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

**Fix.** Restore the list before the error is raised (design D6).
**Tasks:** 5.1, 5.3.

### The cases for E and F

For the fix commits of task 5.3, which give them their numbers (`#E`, `#F`,
`fixed-orig`). Both run as open bugs: the cells of the port and those of the CD's
libraries and compiler show the declared deviations in both modes, before the fix of
#1471 and after it. The header size in `og_alloc` is 8 in the original and 68 in the
port.

`tests/bug-orig/libs/memlib-oom-global-memory.test.bas`:

```blitzbasic
; memlib-oom-global-memory (#E) - "Out of Memory!" that a SetErr handler
; takes: the program goes on, so its global strings and arrays must stay
; allocated.
; Correct: in the handler no global memory has gone, and it does not lie in
; one of exec's free chunks.
; Original: memlib frees all memory of the program before it raises the
; error.  The variables point into free memory, which the next allocation of
; any program overwrites.
DEFTYPE .l
Statement og_deep{n,k,s$}             ; the allocation k fails n calls deep
  u$=s$
  If n>0
    og_deep{n-1,k,u$}
  Else
    If k=1 Then Dim l.l(20000,20000)
    If k=2 Then InitBank 0,$70000000,0
  EndIf
End Statement
; while og_fail is set, the next AllocMem of a list header fails: 8 bytes in
; the original, 68 (eight headers) in the port
.og_task
  Dc.l 0
.og_old
  Dc.l 0
.og_fail
  Dc.l 0
Macro begin
  g$=String$("g",3000):w=0:b=0
  Dim gl.l(500)
  gl(500)=1234
  gsp=&g$:gap=&gl(0)
  og_deep{0,0,g$}
End Macro
Macro handler                         ; !handler{label}: goes on at label
  a=AvailMem_(0)
  SetErr
    b=AvailMem_(0)
    Gosub og_scan
    Goto `1
  End SetErr
End Macro

!TestCase{local_memory}               ; localloc
  Goto lo_go
; gsf, gaf -1: the string, the array lies in a free chunk of exec (MemList);
; no procedure, since a call of one needs memlib
.og_scan
  gsf=0:gaf=0
  h=Peek.l(Peek.l(4)+322)
  While Peek.l(h)
    c=Peek.l(h+16)
    While c
      q=c+Peek.l(c+4)
      If gsp>=c AND gsp<q Then gsf=-1
      If gap>=c AND gap<q Then gaf=-1
      c=Peek.l(c)
    Wend
    h=Peek.l(h)
  Wend
  Return
.lo_go
  !begin
  !handler{og_local}
  og_deep{5,1,"x"}
  w=1
.og_local
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !Check{b<=a,"nothing_freed"}
  !CheckEq{gsf,0,"global_string_free"}
  !CheckEq{gaf,0,"global_array_free"}
  og_deep{12,0,"x"}
  !CheckEq{gl(500),1234,"global_array"}
  !CheckEq{Peek.b(&g$+2999),103,"global_string"}
!EndTestCase

!TestCase{global_memory}              ; globalloc
  !begin
  !handler{og_global}
  og_deep{5,2,"x"}
  w=1
.og_global
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !Check{b<=a,"nothing_freed"}
  !CheckEq{gsf,0,"global_string_free"}
  !CheckEq{gaf,0,"global_array_free"}
  og_deep{12,0,"x"}
  !CheckEq{gl(500),1234,"global_array"}
  !CheckEq{Peek.b(&g$+2999),103,"global_string"}
!EndTestCase

!TestCase{procedure_entry}            ; newmem
  Goto pe_go
.og_alloc
  TST.l og_fail
  BEQ og_alloc2
  MOVE.l a0,-(a7)
  MOVEA.l 276(a6),a0
  CMPA.l og_task,a0
  MOVEA.l (a7)+,a0                    ; keeps the CCR
  BNE og_alloc2
  CMPI.l #8,d0
  BEQ og_alloc1
  CMPI.l #68,d0
  BNE og_alloc2
.og_alloc1
  CLR.l og_fail
  MOVEQ #0,d0
  RTS
.og_alloc2
  MOVE.l og_old,-(a7)
  RTS
.pe_go
  !begin
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVE.l 276(a6),og_task
  CLR.l og_fail
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l #og_alloc,d0
  JSR -420(a6)                        ; SetFunction
  MOVE.l d0,og_old
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
  !handler{og_entry}
  MOVEQ #1,d0:MOVE.l d0,og_fail
  og_deep{12,0,""}                    ; an empty string takes 1 byte
  w=1
.og_entry
  ClrErr
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l og_old,d0
  JSR -420(a6)
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
  !CheckEq{w,0,"abandoned"}
  !Check{b<=a,"nothing_freed"}
  !CheckEq{gsf,0,"global_string_free"}
  !CheckEq{gaf,0,"global_array_free"}
  og_deep{12,0,"x"}
  !CheckEq{gl(500),1234,"global_array"}
  !CheckEq{Peek.b(&g$+2999),103,"global_string"}
!EndTestCase
```

`tests/bug-orig/libs/memlib-oom-global-memory.test.toml`:

```toml
# memlib-oom-global-memory.test.bas: with the CD's libraries the global
# memory is free in the handler, and the program often crashes later
exclude = ["compiler=orig210,libs=clib"]

[matrix]
compiler = ["port", "orig210"]
runtime-errors = ["off", "on"]

[ends."libs=cd,case=local_memory"]
reason = "the original goes on with its global memory freed: whether a later call crashes depends on what lies there"
abnormal = ["any", "check.local_memory.nothing_freed != ok", "check.local_memory.global_string_free != ok", "check.local_memory.global_array_free != ok"]
returns = ["session == done", "rc == 0", "end.case exists", "end.run exists", "requester count == 0", "check.local_memory.nothing_freed == fail", "check.local_memory.global_string_free == fail", "check.local_memory.global_array_free == fail"]

[ends."libs=cd,case=global_memory"]
reason = "the original goes on with its global memory freed: whether a later call crashes depends on what lies there"
abnormal = ["any", "check.global_memory.nothing_freed != ok", "check.global_memory.global_string_free != ok", "check.global_memory.global_array_free != ok"]
returns = ["session == done", "rc == 0", "end.case exists", "end.run exists", "requester count == 0", "check.global_memory.nothing_freed == fail", "check.global_memory.global_string_free == fail", "check.global_memory.global_array_free == fail"]

[ends."libs=cd,case=procedure_entry"]
reason = "the original goes on with its global memory freed: whether a later call crashes depends on what lies there"
abnormal = ["any", "check.procedure_entry.nothing_freed != ok", "check.procedure_entry.global_string_free != ok", "check.procedure_entry.global_array_free != ok"]
returns = ["session == done", "rc == 0", "end.case exists", "end.run exists", "requester count == 0", "check.procedure_entry.nothing_freed == fail", "check.procedure_entry.global_string_free == fail", "check.procedure_entry.global_array_free == fail"]
```

`tests/bug-orig/libs/memlib-global-error-local-lists.test.bas`:

```blitzbasic
; memlib-global-error-local-lists (#F) - a global allocation or free that
; fails in a procedure, the error taken by a SetErr handler: the local
; memory of the procedures it has left.  The program runs through inject
; (track: what the process leaves allocated).
; Correct: the memory is free in the handler, and nothing is left at the end.
; Original: memlib has the global list as the current one when it raises the
; error, and never gets the local lists back: their memory stays allocated
; after the end of the program.
DEFTYPE .l
Statement hl_deep{n,k,s$}
  u$=s$+"x"
  If n>0
    hl_deep{n-1,k,u$}
  Else
    If k=1 Then InitBank 0,$70000000,0
    If k=2 Then LEA $1008,a1:TokeJsr $c003 ; globfree, no block of memlib
  EndIf
End Statement
Macro handler                         ; !handler{label}: goes on at label
  w=0
  hl_deep{5,0,"x"}
  a=AvailMem_(0)
  SetErr
    b=AvailMem_(0)
    Goto `1
  End SetErr
End Macro

!TestCase{global_alloc}
  !handler{hl_alloc}
  hl_deep{5,1,"x"}
  w=1
.hl_alloc
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !Check{b>=a,"handler"}
!EndTestCase

!TestCase{global_free}
  !handler{hl_free}
  hl_deep{5,2,"x"}
  w=1
.hl_free
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
!EndTestCase
```

`tests/bug-orig/libs/memlib-global-error-local-lists.test.toml`:

```toml
# memlib-global-error-local-lists.test.bas: with the CD's libraries the six
# lists and their strings stay allocated
runwrap = "@INJECT@|track"
exclude = ["compiler=orig210,libs=clib"]

[matrix]
compiler = ["port", "orig210"]
runtime-errors = ["off", "on"]

[asserts]
inject = "contains \"track: 0 allocations left, 0 bytes\""

[deviations."libs=cd"]
"check.global_free.handler" = "== fail"
inject = "not contains \"track: 0 allocations left\""
```

## The extension (#1466)

Tasks 2.1 to 2.3 and 3.2 (the ground all of them need), the blocks other than
`For`, `Goto` out of a block, handlers per call in a recursion, `ClrErr` of its own
scope, `End SetErr` and `ErrFail` passing the error on, the empty `SetErr`, further
blocks of records (3.5), the compile errors and warnings (3.9), direct mode (3.8),
SetInt routines (4.4), the libraries of the CD (4.3).

A and B cannot be fixed without the runtime of 3.2. Order of the commits: the
runtime and the extension on blocks, then A, B, C, D, F, E.
