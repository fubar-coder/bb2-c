; seterr-rerun.test/child.bas: twelve calls, each with a handler, and an
; error in the last one; its handler writes what it sees and ends the
; program there, with all of them registered
DEFTYPE .l
n$="RAM:seterr-run1"
If Exists(n$) Then n$="RAM:seterr-run2"
Gosub deeper
End
.deeper
  lvl+1
  If lvl=12
    MOVE.l #0,d0:TRAP #0              ; no handler of its own yet
    lvl=100
  EndIf
  SetErr
    r=lvl
    If WriteFile(0,n$)
      FileOutput 0
      NPrint r
      CloseFile 0
    EndIf
    End
  End SetErr
  Gosub deeper
  Return
