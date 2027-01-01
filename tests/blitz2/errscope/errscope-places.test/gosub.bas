; a Gosub: behind the label by the stack pointer
Defer CloseFile 0
Gosub part
End
.part
Defer CloseFile 1
Return
