; frames-setint-error (#1439) - a runtime error in a Statement that a SetInt
; routine calls: the rest of the routine is skipped (#1073), so its end runs
; with the A4 of the Statement's frame.  The end takes the routine's root
; frame from the stack by its size and does not use A4.
; Correct: the interrupt returns, and the main program, two Gosubs deep,
; reports the error.
DEFTYPE .l

Statement fail_deep{x}
  Dim a(5)
  y=x
  a(y)=1
End Statement

Statement fail_wrap{x}
  fail_deep{x}
End Statement

!TestCase{error_in_statement}
  Goto es_go
.es_one
  Gosub es_two
  Return
.es_two
  For i=1 To 100 : VWait : Next
  Return
.es_go
  c=0
  SetInt 5
    c+1
    If c=20 Then fail_wrap{c}
  End SetInt
  !ExpectError{"Array Subscript out of Range","message"}
  Gosub es_one
  !Check{0,"not_stopped"}
!EndTestCase
