Screen 0,3
If WriteFile(0,"RAM:polite.tmp")
FileOutput 0
NPrint "abc"
EndIf
Window 0,20,20,200,50,$1000,"READY",1,2
Repeat
VWait
Forever
