; seterr-errfail-errors (OpenSpec change seterr-pass-scope, #1475) - ErrFail
; stands only between SetErr and End SetErr: the data sources of
; seterr-errfail-errors.test/ each end a compile with one message at its line
; (asserted in seterr-errfail-errors.test.toml), also in a subroutine that only
; a handler calls, a procedure, an interrupt and a program without a SetErr.
; handler compiles.  The case runs a correct form.
; Correct: each compile gives its result.
DEFTYPE .l
.se_boom
  Dc.b "Boom",0
  Even
!TestCase{errfail_in_handler}
  n=0:k=1
  SetErr
    n+10
    Goto se_on
  End SetErr
  If k
    SetErr
      n+1
      ErrFail
      n+100
    End SetErr
    MOVE.l #se_boom,d0:TRAP #0
  EndIf
.se_on
  ClrErr
  !CheckEq{n,11,"handlers"}
!EndTestCase
