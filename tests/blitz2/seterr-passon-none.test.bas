; seterr-passon-none (OpenSpec change seterr-scope, #1466) - ErrFail and End
; SetErr before the first runtime error of a program: there is none to pass
; on.
; Correct: both do nothing, and the handler is still there.
DEFTYPE .l
!TestCase{no_error}
  a=0:b=0:k=1
  If k Then Goto no_in                ; into the handler
  SetErr
    a+1
.no_in
    b+1
    If a Then Goto no_on
    ErrFail
    b+1
  End SetErr
  b+1
  If b=3
    SetErr
      a+1
      Goto no_on
.no_in2
      ErrFail
    End SetErr
    If k=1 Then k=2:Goto no_in2       ; into this one, once
    MOVE.l #0,d0:TRAP #0
  EndIf
.no_on
  ClrErr
  !CheckEq{a,1,"handler"}
  !CheckEq{b,3,"went_on"}
!EndTestCase
