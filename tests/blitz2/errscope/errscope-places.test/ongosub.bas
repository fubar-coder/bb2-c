; the same with On..Gosub
x.w=1
Defer CloseFile 0
On x Gosub part,part
End
.part
Defer CloseFile 1
Return
