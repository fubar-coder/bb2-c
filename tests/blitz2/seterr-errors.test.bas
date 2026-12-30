; seterr-errors (OpenSpec change seterr-scope, #1466) - compile errors of
; SetErr: the data sources of seterr-errors.test/ each end a compile with one
; message at a line (asserted in seterr-errors.test.toml).  A block that
; begins in front of a SetErr ends in its handler (cross*), one that begins
; in the handler is still open at its End SetErr (open*), a SetErr stands in
; a SetInt routine (setint*).  oneline, closed and behind compile.  The case
; runs a correct form.
; Correct: each compile gives its result.
!TestCase{handler_with_blocks}
  n.l=0 : k.l=1
  If k
    SetErr
      For i.l=1 To 3
        If i=2 Then n+10 Else n+1
      Next
      Goto se_on
    End SetErr
    MOVE.l #0,d0:TRAP #0
  EndIf
.se_on
  ClrErr
  !CheckEq{n,12,"handler"}
!EndTestCase
