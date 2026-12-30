; compiler-seterr-string-rerun (#1470) - as compiler-seterr-string-base, for a
; program run twice from the editor with one compile (COMPILE/RUN, then RUN,
; menu item 1): each run has a string work area of its own.  child.bas
; writes the difference of the starts of a string before the error and in
; the handler to RAM:seterr-str1, the second time to RAM:seterr-str2.
; Correct: 0 both times.
DEFTYPE .l
Function sr_read{n$}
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
  !CheckEq{sr_read{"RAM:seterr-str1"},0,"first"}
  !CheckEq{sr_read{"RAM:seterr-str2"},0,"second"}
!EndTestCase
