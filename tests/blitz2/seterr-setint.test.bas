; seterr-setint (OpenSpec change seterr-scope, #1466) - a SetInt routine that
; reaches a SetErr and a ClrErr through a Gosub: the handlers belong to the
; interrupted program, so on the system stack (SysStkLower to SysStkUpper of
; ExecBase) both leave them alone (libs/seterrlib).
; Correct: the program's handler takes its error with the stack of its
; SetErr, whether the routine ran a SetErr or a ClrErr last.
DEFTYPE .l
!TestCase{subroutine_of_routine}
  Goto si_go
.si_set
  SetErr
    b+1
    Goto si_on
  End SetErr
  Return
.si_clr
  ClrErr
  Return
.si_go
  ic=0:a=0:b=0:good=0
  SetInt 5
    ic+1
    If how=1 Then Gosub si_set
    If how=2 Then Gosub si_clr
  End SetInt
  For how=1 To 2
    MOVE.l a7,d0:PutReg d0,sp0
    SetErr
      a+1
      MOVE.l a7,d0:PutReg d0,v
      If v=sp0 Then good+1
      Goto si_on
    End SetErr
    n=ic+5
    While ic<n
    Wend
    MOVE.l #0,d0:TRAP #0
.si_on
  Next
  ClrErr
  ClrInt 5
  !CheckEq{a,2,"program_handler"}
  !CheckEq{b,0,"routine_handler"}
  !CheckEq{good,2,"stack"}
!EndTestCase
