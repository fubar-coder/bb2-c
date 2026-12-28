; compiler-redim-shared-array (#1459) - a Shared array dimensioned again in a Statement
; or Function: dodim2 and dimwit choose the base by procmode (in a procedure),
; not by the array's own (varmode), so the sizes and the pointer of a global
; array are stored relative to a4, at a global offset: above the procedure's
; frame, over its return address or the caller's stack.
; Correct: the global array has the new size.
DEFTYPE .l

!TestBatchInit
  Dim g(4)
!EndTestBatchInit

Function redim{x}
  SHARED g()
  Dim g(9)
  g(9)=x
  Function Return g(9)
End Function

!TestCase{again}
  !CheckEq{redim{3},3,"value"}
  !CheckEq{g(9),3,"global"}
!EndTestCase
