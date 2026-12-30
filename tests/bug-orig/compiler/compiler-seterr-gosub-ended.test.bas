; compiler-seterr-gosub-ended (#1469) - the handler of a SetErr in a
; subroutine ends with the call: at its Return and at its Pop Gosub.  An
; error behind it goes to the handler that applied before the Gosub.
; (An error without another handler: compiler-seterr-gosub-reported; a loop
; a Gosub enters behind its SetErr: compiler-seterr-gosub-loop.)
; Correct: handler A of the case takes the error, with its own stack.
; Original: errtraplib keeps the handler of the subroutine, which starts on
; the stack of the ended call, in use for something else by then.
DEFTYPE .l
.sg_boom
  Dc.b "Boom",0
  Even
Macro boom                            ; a runtime error, as deep in the stack as
                                      ; one in a routine of a library
  LEA -16(a7),a7:MOVE.l #sg_boom,d0:TRAP #0
End Macro
Statement sg_proc{x}                  ; the error x procedures deep
  If x>1 Then sg_proc{x-1}
  !boom
End Statement
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro
Macro outer                           ; !outer{label}: handler A, goes on at label
  a=0:b=0:v=0:n=0
  !sp{sp0}
  SetErr
    !sp{v}
    a+1
    Goto `1
  End SetErr
End Macro
Macro inner                           ; !inner{label}: handler B of a subroutine
  SetErr
    b+1
    GetReg d0,sp0:MOVE.l d0,a7        ; its stack has gone
    Goto `1
  End SetErr
End Macro

!TestCase{after_return}
  !outer{ar_on}
  Gosub ar_sub
  Gosub ar_other                      ; the stack in use again
  Goto ar_on
.ar_sub
  !inner{ar_on}
  Return
.ar_other
  !boom
  Return
.ar_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{library_error}              ; "Out of Memory!" of memlib
  !outer{le_on}
  Gosub le_sub
  Gosub le_other
  Goto le_on
.le_sub
  !inner{le_on}
  Return
.le_other
  Dim le.l(30000,4000)
  Return
.le_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{same_gosub}                 ; the same Gosub again
  !outer{sg_on}
  While n<2
    Gosub sg_sub
  Wend
  Goto sg_on
.sg_sub
  n+1
  If n=2 Then !boom
  !inner{sg_on}
  Return
.sg_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{on_gosub}
  !outer{og_on}
  n=2
  On n Gosub og_other,og_sub
  Gosub og_other
  Goto og_on
.og_sub
  !inner{og_on}
  Return
.og_other
  !boom
  Return
.og_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{two_calls}                  ; each with a handler
  !outer{tc_on}
  Gosub tc_sub
  Gosub tc_other
  Goto tc_on
.tc_sub
  !inner{tc_on}
  Gosub tc_deeper
  Return
.tc_deeper
  !inner{tc_on}
  Return
.tc_other
  !boom
  Return
.tc_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{procedures}                 ; the error in a procedure of a procedure
  !outer{pr_on}
  Gosub pr_sub
  Gosub pr_other
  Goto pr_on
.pr_sub
  !inner{pr_on}
  Return
.pr_other
  sg_proc{2}
  Return
.pr_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_gosub}
  !outer{pg_on}
  Gosub pg_sub
  Goto pg_on
.pg_sub
  !inner{pg_on}
  Pop Gosub
  Goto pg_out
.pg_other
  !boom
  Return
.pg_out
  Gosub pg_other
.pg_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_two}                    ; a nested subroutine leaves both
  !outer{pt_on}
  Gosub pt_sub
  Goto pt_on
.pt_sub
  !inner{pt_on}
  Gosub pt_deeper
  Return
.pt_deeper
  !inner{pt_on}
  Pop Gosub
  Pop Gosub
  Goto pt_out
.pt_other
  !boom
  Return
.pt_out
  Gosub pt_other
.pt_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{unchecked}                 ; Return and Pop Gosub without a check
  !outer{ro_on}
  Gosub ro_sub
  Gosub ro_pop
  Goto ro_on
  RunErrsOff
.ro_sub
  !inner{ro_on}
  Return
.ro_pop
  !inner{ro_on}
  Pop Gosub
  Goto ro_out
  RunErrsOn
.ro_other
  !boom
  Return
.ro_out
  Gosub ro_other
.ro_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase
