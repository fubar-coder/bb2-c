; compiler-run-after-loaddmod.test/helper.bas: writes v, which only the
; scripted debug module sets (at the first statement), to RAM:loaddmod.txt
DEFTYPE .l
w=v
If WriteFile(0,"RAM:loaddmod.txt")
  FileOutput 0
  NPrint v
  CloseFile 0
EndIf
End
