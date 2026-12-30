; seterr-string-area.test/nostring.bas: a handler in a program that uses no
; string and so not strings1lib
SetErr
  NPrint 5
  End
End SetErr
MOVEQ #0,d0:TRAP #0
End
