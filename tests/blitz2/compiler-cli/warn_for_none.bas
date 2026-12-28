; warn_for_none - no warning about the For loops, with runtime error checking
; either: every way out of a loop has its Pop For
  n=3
  For i=1 To n
    For w.w=1 To 3
      If w=2 Then Pop For:Goto nexti
      If i=2
        Pop For
        n=n
        Pop For
        Goto out
      EndIf
    Next
.nexti
  Next
.out
  On n Gosub s1,s2
  Goto over
  For i=1 To 3
.s1
    Return
  Next
.s2
  Return
.over
  NPrint "ok"
  End
