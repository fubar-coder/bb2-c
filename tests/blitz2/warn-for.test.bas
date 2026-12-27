; warn-for (#1440) - one place of each warning of the For loops in the editor
; (spec compiler/warnings): it shows none, no requester; the console prints
; each (compiler-cli/warn_for).  The loop is left with what it has on the
; stack and entered again, which works in the original too.
DEFTYPE .l

!TestCase{out_and_back}
  MOVE.l a7,d0:PutReg d0,sp0
  n=3:t=0
  For i=1 To n
    If i=2 Then Goto wf_out            ; forleave
.wf_in
    t+i
    If t>100
      Pop For                          ; popforstay
    EndIf
  Next
  Goto wf_end
.wf_out
  t+10
  Goto wf_in                           ; forenter
.wf_end
  MOVE.l a7,d0:PutReg d0,sp1
  !CheckEq{t,16,"passes"}
  !CheckEq{i,4,"counter"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase
