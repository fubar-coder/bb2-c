; runerrs-calls (#1439) - RunErrsOff and RunErrsOn switch the checks of a
; call, not its format: a Gosub on one side of the directive and its Return
; or Pop Gosub on the other fit together, with the stack pointer as before.
; Every case measures a7 around the call and puts it back, so a wrong one
; does not disturb the next check (through d0: PutReg and GetReg save
; registers on the stack themselves).
DEFTYPE .l

!TestCase{same_side}                  ; without a directive
  Goto ss_go
.ss_sub
  hits+1
  Return
.ss_go
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  Gosub ss_sub
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,1,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{checked_gosub}              ; Return in the unchecked section
  Goto cg_go
  RunErrsOff
.cg_sub
  hits+1
  Return
  RunErrsOn
.cg_go
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  Gosub cg_sub
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,1,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{unchecked_gosub}            ; Return in the checked section
  Goto ug_go
.ug_sub
  hits+1
  Return
.ug_go
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  Gosub ug_sub
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,1,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{checked_ongosub}
  Goto co_go
  RunErrsOff
.co_one
  hits+1
  Return
.co_two
  hits+10
  Return
  RunErrsOn
.co_go
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  k=2
  On k Gosub co_one,co_two
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,10,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{unchecked_ongosub}
  Goto uo_go
.uo_one
  hits+1
  Return
.uo_two
  hits+10
  Return
.uo_go
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  k=2
  RunErrsOff
  On k Gosub uo_one,uo_two
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,10,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{checked_gosub_pop}          ; Pop Gosub in the unchecked section
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  Gosub cp_sub
  hits=100                            ; not reached
.cp_back
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,1,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
  Goto cp_end
  RunErrsOff
.cp_sub
  hits+1
  Pop Gosub
  Goto cp_back
  RunErrsOn
.cp_end
!EndTestCase

!TestCase{unchecked_gosub_pop}        ; Pop Gosub in the checked section
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  Gosub up_sub
  RunErrsOn
  hits=100                            ; not reached
.up_back
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,1,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
  Goto up_end
.up_sub
  hits+1
  Pop Gosub
  Goto up_back
.up_end
!EndTestCase

!TestCase{nested}                     ; checked, unchecked, checked
  Goto ne_go
.ne_outer
  hits+1
  RunErrsOff
  Gosub ne_inner
  RunErrsOn
  hits+10
  Return
.ne_inner
  hits+100
  Return
.ne_go
  hits=0
  MOVE.l a7,d0:PutReg d0,sp0
  Gosub ne_outer
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{hits,111,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{unchecked_procedure}        ; the same frame as a checked one
  RunErrsOff
  Statement uncheckedproc{}
    Shared frame
    PutReg a4,frame
  End Statement
  RunErrsOn
  Statement checkedproc{}
    Shared frame
    PutReg a4,frame
  End Statement
  PutReg a4,root
  MOVE.l a7,d0:PutReg d0,sp0
  uncheckedproc{}
  MOVE.l a7,d0:PutReg d0,sp1
  !Check{frame<>root,"unchecked_frame"}
  !CheckEq{sp1-sp0,0,"stack"}
  checkedproc{}
  !Check{frame<>root,"checked_frame"}
!EndTestCase
