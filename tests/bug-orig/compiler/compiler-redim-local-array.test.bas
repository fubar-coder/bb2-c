; compiler-redim-local-array (#1458) - an array dimensioned again in the Statement or
; Function it is local to: dodim2 sets the offset of the sizes to that of the
; first one, but dimwit counts a local offset down before it stores a size, so
; every size lands one long too low: in the variable created next (lv), and
; the index check goes on with the old size ("Array Subscript out of Range").
; Correct: the array has the new size and the other variables stay.
DEFTYPE .l

Function redim{x}
  Dim a(4)
  lv=5
  Dim a(9)
  a(9)=x
  Function Return a(9)*10+lv
End Function

!TestCase{again}
  !CheckEq{redim{3},35,"value"}
!EndTestCase
