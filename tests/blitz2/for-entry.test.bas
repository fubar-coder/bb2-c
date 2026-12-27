; for-entry (#1440) - with runtime error checking Next and Pop For belong to one
; loop, the newest entry of the list of open loops, not to any loop of the
; counter's size.  An error ends the program: one case each.
DEFTYPE .l

Statement leave_constant{}             ; the entries left behind end with it
  Shared t
  t=0
  For i=1 To 3
    t+1
    For j=t To 5
      Goto lc_next
    Next
.lc_next
    If t=5 Then Goto lc_end
  Next
.lc_end
  !CheckEq{t,3,"passes"}
  !CheckEq{i,4,"counter"}
End Statement

!TestCase{pop_of_another_loop}         ; counted for j again, but j is gone
  n=3
  For i=1 To n
    For j=1 To 5
      If j=1
        Pop For
      EndIf
      !ExpectError{"Next without For","refused"}
      Pop For
      Goto po_out
    Next
  Next
.po_out
!EndTestCase

!TestCase{left_with_goto}              ; the inner loop is still open at Next
  MOVE.l a7,d0:PutReg d0,sp0
  n=3:t=0
  For i=1 To n
    t+1
    For j=1 To 5
      Goto lg_next
    Next
.lg_next
    If t=2 Then Goto lg_out            ; the original goes on for ever
    !ExpectError{"Next without For","refused"}
  Next
.lg_out
  GetReg d0,sp0:MOVE.l d0,a7
!EndTestCase

!TestCase{left_constant}               ; the same without values on the stack
  leave_constant{}
!EndTestCase
