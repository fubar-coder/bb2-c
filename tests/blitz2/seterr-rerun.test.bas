; seterr-rerun (OpenSpec change seterr-scope, #1466) - a program with
; handlers run twice from the editor with one compile (COMPILE/RUN, then
; RUN, menu item 1): the second run starts without the handlers and the
; blocks of records of the first, whose memory went at its end
; (libs/seterrlib).  child.bas ends with eleven of them registered and
; writes the call its handler ran for to RAM:seterr-run1, the second time to
; RAM:seterr-run2.
; Correct: 12 both times (the call that raised the error had no handler
; yet, that of the call before it ran).
DEFTYPE .l
Function rr_read{n$}
  r=-1
  If ReadFile(0,n$)
    FileInput 0
    r=Val(Edit$(20))
    CloseFile 0
  EndIf
  DefaultInput
  Function Return r
End Function

!TestCase{run_twice}
  !CheckEq{rr_read{"RAM:seterr-run1"},12,"first"}
  !CheckEq{rr_read{"RAM:seterr-run2"},12,"second"}
!EndTestCase
