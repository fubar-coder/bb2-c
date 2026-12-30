; compiler-seterr-string-rerun.test/child.bas: an error in a Function called
; in a string expression; its handler writes what it finds and ends
DEFTYPE .l
Function$ failing{}
  MOVE.l #0,d0:TRAP #0
  Function Return "ok"
End Function
n$="RAM:seterr-str1"
If Exists(n$) Then n$="RAM:seterr-str2"
k=Len("x"+Str$(41)):PutReg a3,p
SetErr
  k=Len("x"+Str$(41)):PutReg a3,q
  If WriteFile(0,n$)
    FileOutput 0
    NPrint q-p
    CloseFile 0
  EndIf
  End
End SetErr
a$="abc"+failing{}
End
