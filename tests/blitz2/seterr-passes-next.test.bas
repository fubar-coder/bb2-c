; seterr-passes-next (OpenSpec change seterr-pass-scope, #1475) - an error in
; the Next of a loop with a SetErr: the pass has ended in front of it.
; (Errors in the body and in the conditions: seterr-passes.)
; Correct: the check of Next finds a list of loops that does not begin with
; this one ("Next without For"); handler A takes the error, in the first pass
; and in the second.
DEFTYPE .l
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro
Macro run                             ; !run{label,pass}: the list is wrong at
  a=0:b=0:c=0:v=0:k=1                 ; the Next of that pass
  !sp{sp0}
  SetErr
    !sp{v}
    a+1
    Goto `1_on
  End SetErr
  For i=1 To 3 Step k
    c+1
    SetErr
      b+1
      GetReg d0,sp0:MOVE.l d0,a7
      Goto `1_on
    End SetErr
    If c=`2
      CLR.l -8(a4)                    ; the newest loop (docs/blitz2/for-loops.md)
    EndIf
  Next
.`1_on
End Macro

!TestCase{next_1}
  !run{na,1}
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"pass"}
!EndTestCase

!TestCase{next_2}
  !run{nb,2}
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase
