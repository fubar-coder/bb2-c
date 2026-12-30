; the bytes on the stack: loops, a Select in front of its first Case, Pops
n.w=3:m.l=4:s$="x"
SetErr:End:End SetErr
For i.l=1 To m Step n
  SetErr:End:End SetErr
  For j.w=1 To n
    SetErr:End:End SetErr
    If j=2
      Pop For
      SetErr:End:End SetErr
      Pop For
      SetErr:End:End SetErr
      Goto out
    End If
    SetErr:End:End SetErr
  Next
  Select n
    SetErr:End:End SetErr
    If n=1
      Pop Select
      SetErr:End:End SetErr
      Pop For:Goto out
    End If
    Case 1
      SetErr:End:End SetErr
    Default
      SetErr:End:End SetErr
  End Select
  Select s$
    SetErr:End:End SetErr
    Case "x"
      SetErr:End:End SetErr
  End Select
Next
.out
