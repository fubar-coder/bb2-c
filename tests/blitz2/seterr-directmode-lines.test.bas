; seterr-directmode-lines (OpenSpec change seterr-scope, #1466) - lines of
; the debugger's direct mode in a program that has handlers: ClrErr, blocks
; and a Goto.  The scripted debugger module
; (tests/corpus/amiga/scriptdbug.c) types the lines of
; seterr-directmode-lines.dbgscript.src at the two Stops of the case.  A line
; stands in no block of the program and has no data of the first pass (design
; D7): none of them removes a handler, also not the Goto out of the If.
; Correct: handler B of the If takes the error behind ClrErr and the blocks,
; and once more behind the Goto; behind the If handler A takes it.
DEFTYPE .l
Macro boom
  MOVE.l #0,d0:TRAP #0
End Macro
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro

!TestCase{lines}
  a=0:b=0:k=1:n=0:wrong=0
  !sp{sp0}
  SetErr                              ; A
    a+1
    Goto dl_end
  End SetErr
  If k
    SetErr                            ; B
      b+1
      !sp{v}
      If v<>sp0 Then wrong+1
      If b=1 Then Goto dl_second
      Goto dl_left
    End SetErr
    Stop
    !boom
.dl_second
    Stop
    k=2                               ; not reached: Goto dl_out
  EndIf
.dl_out
  !boom
.dl_left
  !boom
.dl_end
  ClrErr
  !CheckEq{n,1310,"blocks"}
  !CheckEq{k,1,"goto"}
  !CheckEq{b,2,"handler_of_the_block"}
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{wrong,0,"stack"}
!EndTestCase
