; for-checks (#1440) - with runtime error checking Next and Pop For report a
; loop that is not the one on the stack, and a SetErr handler can run loops
; after an error in one.  An error ends the program: one case each.
DEFTYPE .l

!TestCase{sub_without_return}          ; a subroutine runs on into the Next
  For i=1 To 3
    Gosub sw_sub
    Goto sw_next
.sw_sub
    t+1
.sw_next
    !ExpectError{"Next without For"}
  Next
!EndTestCase

!TestCase{jump_into_loop}              ; the loop does not run
  MOVE.l #0,-(a7):MOVE.l #0,-(a7):MOVE.l #0,-(a7):MOVE.l #0,-(a7)
  Goto jl_in
  For i=1 To 3
.jl_in
    !ExpectError{"Next without For"}
  Next
!EndTestCase

!TestCase{pop_for_in_sub}              ; Pop For above the entry of a Gosub
  For i=1 To 3
    Gosub ps_sub
    Goto ps_next
.ps_sub
    !ExpectError{"Next without For"}
    Pop For
    Return
.ps_next
  Next
!EndTestCase

!TestCase{seterr_in_loops}             ; the error comes in two open loops
  h=0:t=0
  MOVE.l a7,d0:PutReg d0,sp0
  SetErr
    h+1
    For k=1 To 3:t=t*10+k:Next
    e=3
    For w.w=e To 1 Step -1:t=t*10+w:Next
    Goto se_out
  End SetErr
  For i=1 To 3
    For j.w=1 To 3
      If i=2 AND j=2
        MOVE.l #0,d0:TRAP #0
      EndIf
    Next
  Next
.se_out
  ClrErr
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{h,1,"handler"}
  !CheckEq{i*10+j,22,"counters"}
  !CheckEq{t,123321,"loops_in_handler"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase
