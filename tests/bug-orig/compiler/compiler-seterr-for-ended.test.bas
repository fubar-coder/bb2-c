; compiler-seterr-for-ended (#1468) - the handler of a SetErr inside a For
; loop ends with the loop: at the exit of its Next and at Pop For.  An error
; behind the loop goes to the handler around it.
; (An error without another handler: compiler-seterr-for-reported.)
; Correct: handler A of the case takes the error, with its own stack.
; Original: errtraplib keeps the handler of the loop, which starts on the
; stack of the ended loop, in use for something else by then.
DEFTYPE .l
.sf_boom
  Dc.b "Boom",0
  Even
Macro boom                            ; a runtime error
  MOVE.l #sf_boom,d0:TRAP #0
End Macro
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro
Macro outer                           ; !outer{label}: handler A, goes on at label
  a=0:b=0:v=0
  !sp{sp0}
  SetErr
    !sp{v}
    a+1
    Goto `1
  End SetErr
End Macro
Macro inner                           ; !inner{label}: handler B of a loop
  SetErr
    b+1
    GetReg d0,sp0:MOVE.l d0,a7        ; the loop's stack has gone
    Goto `1
  End SetErr
End Macro

!TestCase{after_next}
  !outer{nx_on}
  n=3
  For i=1 To n
    !inner{nx_on}
  Next
  For j=1 To n                        ; the stack in use again
    If j=2 Then !boom
  Next
.nx_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{one_pass}
  !outer{op_on}
  For i=1 To 1
    !inner{op_on}
  Next
  !boom
.op_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{no_pass}
  !outer{np_on}
  n=0
  For i=1 To n
    !inner{np_on}
  Next
  !boom
.np_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{next_list}                  ; Next w,i
  !outer{nl_on}
  n=2
  For i=1 To n
    !inner{nl_on}
    For w.w=1 To n Step n
      !inner{nl_on}
  Next w,i
  !boom
.nl_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{next_inner}                 ; the outer loop still runs: its handler
  a=0:b=0:v=0
  n=2
  For i=1 To n
    !sp{sp0}
    SetErr
      !sp{v}
      a+1
      Goto ni_on
    End SetErr
    For j=1 To n
      !inner{ni_on}
    Next
    If i=2 Then !boom
.ni_on
  Next
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_for}
  !outer{pf_on}
  n=3
  For i=1 To n
    !inner{pf_on}
    If i=2
      Pop For
      Goto pf_out
    EndIf
  Next
.pf_out
  !boom
.pf_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_for_first}              ; Pop For in front of the SetErr
  !outer{ff_on}
  n=3
  For i=1 To n
    If i=2
      Pop For
      Goto ff_out
    EndIf
    !inner{ff_on}
  Next
.ff_out
  !boom
.ff_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_two}                    ; two loops, two Pop For
  !outer{pt_on}
  n=2
  For i=1 To n
    !inner{pt_on}
    For j=1 To n
      !inner{pt_on}
      If j=2
        Pop For
        Pop For
        Goto pt_out
      EndIf
    Next
  Next
.pt_out
  !boom
.pt_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase
