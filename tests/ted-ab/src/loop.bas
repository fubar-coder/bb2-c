; loop - TED A/B source (55-panic-run): writes loop.txt, opens a console window, then
; waits for ever (a busy loop would starve the editor and the script; a Delay_
; in flight when PANIC removes the process leaves a timer request to a dead task)
If WriteFile(0,"TEDRUN:work/loop.txt")
  FileOutput 0
  NPrint "loop started"
  CloseFile 0
EndIf
; the console window tells the script that the file is written and the program loops
If WriteFile(1,"CON:0/0/200/30/BBMARK")
EndIf
Repeat
  Wait_ $80000000
Forever
