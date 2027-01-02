; a child of defer-return.test.bas: the only SetErr stands in front of the first label, so
; no Gosub can run it: Return and Pop Gosub are those of a program without one
DEFTYPE .l
SetErr
  NPrint "handler"
  End
End SetErr
Gosub outer
If Peek.w(?as_ret)=$4e75 Then NPrint "rts"
If Peek.w(?as_pop)=$584f Then NPrint "addq.w #4,a7"
End
.outer
  Gosub inner
.as_ret
  Return
.inner
.as_pop
  Pop Gosub
  Goto back
.back
  Return
